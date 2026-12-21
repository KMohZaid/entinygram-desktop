#pragma once

#include <QtCore/QByteArray>
#include <QtCore/QString>

struct FilePrepareResult;

namespace Entiny {

[[nodiscard]] bool CleanMediaMetadata(
	QByteArray &bytes,
	QString &path,
	const QString &name,
	FilePrepareResult &result);

}
