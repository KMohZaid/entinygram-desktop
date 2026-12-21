#include "entiny/media/entiny_media_metadata.h"

#include "base/crc32hash.h"
#include "storage/localimageloader.h"

#include <QtCore/QBuffer>
#include <QtCore/QFileInfo>
#include <QtCore/QTemporaryFile>
#include <QtCore/QtEndian>

namespace Entiny {
namespace {

bool Write(QIODevice &out, const QByteArray &bytes) {
	return out.write(bytes) == bytes.size();
}

bool Copy(QIODevice &in, QIODevice &out, qint64 size, bool clear = false) {
	if (size < 0 || size > in.size() - in.pos()) {
		return false;
	}
	if (clear && !in.seek(in.pos() + size)) {
		return false;
	}
	while (size) {
		const auto count = std::min<qint64>(size, 256 * 1024);
		const auto bytes = clear ? QByteArray(count, 0) : in.read(count);
		if (bytes.size() != count || !Write(out, bytes)) {
			return false;
		}
		size -= count;
	}
	return true;
}

QByteArray Orientation(QByteArray data) {
	if (data.startsWith(QByteArray("Exif\0\0", 6))) {
		data.remove(0, 6);
	}
	const auto little = data.startsWith("II");
	if (data.size() < 8 || (!little && !data.startsWith("MM"))) {
		return {};
	}
	const auto word = [&](qint64 offset) {
		const auto p = data.constData() + offset;
		return little ? qFromLittleEndian<quint16>(p) : qFromBigEndian<quint16>(p);
	};
	const auto p = data.constData() + 4;
	const auto offset = qint64(little
		? qFromLittleEndian<quint32>(p)
		: qFromBigEndian<quint32>(p));
	if (word(2) != 42 || offset + 2 > data.size()) {
		return {};
	}
	const auto count = word(offset);
	for (auto i = 0; i < count; ++i) {
		const auto at = offset + 2 + 12 * i;
		if (at + 12 > data.size()) {
			break;
		}
		if (word(at) == 0x112 && word(at + 2) == 3) {
			const auto value = word(at + 8);
			if (value >= 2 && value <= 8) {
				auto result = QByteArray::fromHex(
					"4d4d002a00000008000101120003000000010000000000000000");
				result[19] = char(value);
				return result;
			}
		}
	}
	return {};
}

bool Jpeg(QIODevice &in, QIODevice &out) {
	if (!Write(out, in.read(2))) {
		return false;
	}
	while (!in.atEnd()) {
		char marker = 0;
		if (!in.getChar(&marker) || uchar(marker) != 0xff) {
			return false;
		}
		do {
			if (!in.getChar(&marker)) {
				return false;
			}
		} while (uchar(marker) == 0xff);
		const auto tag = uchar(marker);
		if (tag == 0xda) {
			return in.pos() < in.size() && Write(out, QByteArray::fromHex("ffda"))
				&& Copy(in, out, in.size() - in.pos());
		}
		const auto bytes = in.read(2);
		if (bytes.size() != 2) {
			return false;
		}
		const auto size = qFromBigEndian<quint16>(bytes.constData()) - 2;
		if (size < 0) {
			return false;
		}
		const auto payload = in.read(size);
		if (payload.size() != size) {
			return false;
		}
		if (tag == 0xe1) {
			const auto tiff = Orientation(payload);
			if (!tiff.isEmpty()
				&& !Write(out, QByteArray::fromHex("ffe10022457869660000") + tiff)) {
				return false;
			}
		} else if ((tag == 0xe0 && payload.startsWith("JFIF"))
			|| (tag == 0xe2 && payload.startsWith("ICC_PROFILE"))
			|| (tag == 0xee && payload.startsWith("Adobe"))
			|| (tag != 0xfe && (tag < 0xe0 || tag > 0xef))) {
			if (!out.putChar(char(0xff)) || !out.putChar(marker)
				|| !Write(out, bytes) || !Write(out, payload)) {
				return false;
			}
		}
	}
	return false;
}

bool Chunks(QIODevice &in, QIODevice &out, bool webp) {
	if (!Copy(in, out, webp ? 12 : 8)) {
		return false;
	}
	auto flagsAt = qint64(0);
	auto flags = char(0);
	auto oriented = false;
	auto image = false;
	while (in.pos() < in.size()) {
		auto header = in.read(8);
		if (header.size() != 8) {
			return false;
		}
		const auto tag = header.mid(webp ? 0 : 4, 4);
		const auto size = qint64(webp
			? qFromLittleEndian<quint32>(header.constData() + 4)
			: qFromBigEndian<quint32>(header.constData()));
		const auto end = in.pos() + size + (webp ? (size & 1) : 4);
		if (end > in.size()) {
			return false;
		}
		if (tag == (webp ? "EXIF" : "eXIf")) {
			const auto tiff = Orientation(in.read(std::min<qint64>(size, 65536)));
			if (!tiff.isEmpty()) {
				oriented = true;
				if (webp) {
					qToLittleEndian<quint32>(tiff.size(), header.data() + 4);
				} else {
					qToBigEndian<quint32>(tiff.size(), header.data());
				}
				auto chunk = header + tiff;
				if (!webp) {
					const auto crc = base::crc32(chunk.constData() + 4, chunk.size() - 4);
					chunk.resize(chunk.size() + 4);
					qToBigEndian<quint32>(crc, chunk.data() + chunk.size() - 4);
				}
				if (!Write(out, chunk)) {
					return false;
				}
			}
		} else if (webp ? tag != "XMP " : (tag != "tEXt" && tag != "zTXt"
			&& tag != "iTXt" && tag != "tIME")) {
			if (webp && tag == "VP8X") {
				const auto features = in.peek(1);
				if (size != 10 || features.isEmpty() || flagsAt) {
					return false;
				}
				flagsAt = out.pos() + 8;
				flags = features.at(0);
			}
			if (!Write(out, header) || !Copy(in, out, end - in.pos())) {
				return false;
			}
			image |= webp
				? (tag == "VP8 " || tag == "VP8L" || tag == "ANMF")
				: (tag == "IDAT");
			if (!webp && tag == "IEND") {
				return image && !size;
			}
		}
		if (!in.seek(end)) {
			return false;
		}
	}
	if (!webp || !image || out.pos() < 12) {
		return false;
	}
	auto length = QByteArray(4, 0);
	qToLittleEndian<quint32>(out.pos() - 8, length.data());
	return out.seek(4) && Write(out, length)
		&& (!flagsAt || (out.seek(flagsAt)
			&& out.putChar(char((flags & ~12) | (oriented ? 8 : 0)))));
}

bool Boxes(QIODevice &in, QIODevice &out, qint64 end, int depth = 0) {
	auto movie = false;
	while (in.pos() < end) {
		const auto start = in.pos();
		auto header = in.read(8);
		if (depth > 12 || header.size() != 8) {
			return false;
		}
		const auto tag = header.mid(4);
		auto size = quint64(qFromBigEndian<quint32>(header.constData()));
		if (!size) {
			size = end - start;
		} else if (size == 1) {
			header += in.read(8);
			if (header.size() != 16) {
				return false;
			}
			size = qFromBigEndian<quint64>(header.constData() + 8);
		}
		if (size < quint64(header.size()) || size > quint64(end - start)) {
			return false;
		}
		const auto next = start + qint64(size);
		const auto clear = tag == "udta" || tag == "meta" || tag == "uuid"
			|| tag == "XMP_" || tag == "\xa9xyz" || tag == "loci"
			|| tag == "free" || tag == "skip";
		if (clear) {
			header.replace(4, 4, "free");
		}
		if (!Write(out, header)) {
			return false;
		}
		if (tag == "moov" || tag == "trak" || tag == "mdia"
			|| tag == "minf" || tag == "stbl" || tag == "edts"
			|| tag == "dinf" || tag == "meco" || tag == "moof" || tag == "traf") {
			movie |= (tag == "moov");
			if (!Boxes(in, out, next, depth + 1)) {
				return false;
			}
		} else if (tag == "mvhd" || tag == "mdhd" || tag == "tkhd") {
			const auto version = in.peek(1);
			const auto count = (version == QByteArray(1, 1)) ? 16 : 8;
			if (version.isEmpty() || uchar(version.at(0)) > 1
				|| next - in.pos() < 4 + count
				|| !Copy(in, out, 4) || !Copy(in, out, count, true)) {
				return false;
			}
		}
		if (!Copy(in, out, next - in.pos(), clear)) {
			return false;
		}
	}
	return depth || movie;
}

}

bool CleanMediaMetadata(
		QByteArray &bytes,
		QString &path,
		const QString &name,
		FilePrepareResult &result) {
	const auto memory = !bytes.isEmpty();
	if (!memory && path.isEmpty()) {
		return true;
	}
	auto source = QFile(path);
	auto buffer = QBuffer(&bytes);
	auto &in = memory ? static_cast<QIODevice&>(buffer) : static_cast<QIODevice&>(source);
	if (!in.open(QIODevice::ReadOnly)) {
		return false;
	}
	const auto head = in.peek(12);
	const auto jpeg = head.startsWith("\xff\xd8");
	const auto png = head.startsWith("\x89PNG\r\n\x1a\n");
	const auto webp = head.startsWith("RIFF") && head.mid(8) == "WEBP";
	const auto ext = QFileInfo(name).suffix().toLower();
	const auto box = head.mid(4, 4);
	const auto brand = head.mid(8);
	const auto videoName = (ext == u"mp4"_q || ext == u"mov"_q);
	const auto videoBrand = (ext != u"m4a"_q && ext != u"m4b"_q
		&& ext != u"heic"_q && ext != u"heif"_q && ext != u"avif"_q)
		&& (brand == "mp41" || brand == "mp42" || brand == "qt  "
			|| brand == "avc1" || brand.startsWith("iso"));
	const auto video = (box == "ftyp" && (videoName || videoBrand))
		|| (videoName && (box == "moov" || box == "mdat"
			|| box == "wide" || box == "free" || box == "skip"));
	if (!jpeg && !png && !webp && !video) {
		return true;
	}
	auto temp = QTemporaryFile();
	auto cleaned = QByteArray();
	auto output = QBuffer(&cleaned);
	auto &out = memory ? static_cast<QIODevice&>(output) : static_cast<QIODevice&>(temp);
	if (!(memory ? output.open(QIODevice::WriteOnly) : temp.open())) {
		return false;
	}
	const auto ok = jpeg ? Jpeg(in, out)
		: video ? Boxes(in, out, in.size())
		: Chunks(in, out, webp);
	if (!ok || (!memory && !temp.flush())) {
		return false;
	}
	in.close();
	out.close();
	if (memory) {
		bytes = std::move(cleaned);
		result.filesize = bytes.size();
	} else {
		path = temp.fileName();
		result.filesize = QFileInfo(path).size();
		result.temporaryPath = std::shared_ptr<const QString>(
			new QString(path),
			[](const QString *file) {
				QFile::remove(*file);
				delete file;
			});
		temp.setAutoRemove(false);
	}
	return true;
}

}
