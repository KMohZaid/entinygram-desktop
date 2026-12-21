import { pathToFileURL } from 'node:url';
import { decodeInput, pluginId, readStdin } from './input.mjs';

export const MAX_MANIFEST_BYTES = 8192;
const FORMAT = 'entinygram.desktop.metadata-preview.v1';
const PLATFORM = 'windows-x64';
const fields = ['format', 'platform', 'id', 'version', 'name', 'description', 'author'];
const locales = new Set(['en', 'uk', 'ru']);
const versionPattern = /^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(?:-([0-9A-Za-z-]+(?:\.[0-9A-Za-z-]+)*))?(?:\+[0-9A-Za-z-]+(?:\.[0-9A-Za-z-]+)*)?$/;
const forbiddenText = /[\p{Cc}\p{Cs}\p{Bidi_Control}\u2028\u2029]/u;

function invalid(reason) {
	throw new Error(reason);
}

function parseRecord(source) {
	const whitespace = /[\t\n\r ]*/y;
	const quoted = /"(?:[^"\\\u0000-\u001f]|\\(?:["\\/bfnrt]|u[0-9a-fA-F]{4}))*"/y;
	let offset = 0;

	function skipSpace() {
		whitespace.lastIndex = offset;
		whitespace.exec(source);
		offset = whitespace.lastIndex;
	}

	function take(token) {
		skipSpace();
		if (source[offset] !== token) {
			return false;
		}
		++offset;
		return true;
	}

	function expect(token) {
		if (!take(token)) {
			invalid('Expected a JSON object with string values.');
		}
	}

	function readString() {
		skipSpace();
		quoted.lastIndex = offset;
		const match = quoted.exec(source);
		if (!match) {
			invalid('Expected a JSON string.');
		}
		offset = quoted.lastIndex;
		return JSON.parse(match[0]);
	}

	function readObject(canNest) {
		expect('{');
		const record = new Map();
		if (take('}')) {
			return record;
		}
		do {
			const key = readString();
			if (record.has(key)) {
				invalid('Duplicate JSON key.');
			}
			expect(':');
			skipSpace();
			const nested = canNest && source[offset] === '{';
			record.set(key, nested ? readObject(false) : readString());
		} while (take(','));
		expect('}');
		return record;
	}

	const result = readObject(true);
	skipSpace();
	if (offset !== source.length) {
		invalid('Unexpected data after the JSON object.');
	}
	return result;
}

function plainText(value, field, max) {
	if (typeof value !== 'string' || !value || value.length > max ||
		value.trim() !== value || forbiddenText.test(value)) {
		invalid('Invalid ' + field + ' text.');
	}
	return value;
}

function displayText(value, field, max) {
	if (!(value instanceof Map)) {
		return plainText(value, field, max);
	}
	if (!value.has('en') || [...value.keys()].some((key) => !locales.has(key))) {
		invalid('Invalid ' + field + ' locales; use en, optionally uk and ru.');
	}
	return Object.fromEntries([...value].map(([locale, label]) =>
		[locale, plainText(label, field, max)]));
}

export function validateDesktopManifest(bytes) {
	const record = parseRecord(decodeInput(bytes, MAX_MANIFEST_BYTES));
	if (record.get('format') !== FORMAT) {
		invalid('Not an entinyGram Desktop metadata preview.');
	}
	if (record.size !== fields.length || fields.some((key) => !record.has(key))) {
		invalid('Unexpected or missing metadata fields.');
	}
	if (record.get('platform') !== PLATFORM) {
		invalid('Expected windows-x64 as the metadata target label.');
	}
	const id = pluginId(record.get('id'));
	const version = plainText(record.get('version'), 'version', 64);
	const match = versionPattern.exec(version);
	if (!match || match[4]?.split('.').some((part) => /^0[0-9]+$/.test(part))) {
		invalid('Invalid plugin version.');
	}

	return {
		status: 'preview-only',
		executable: false,
		preview: {
			platform: PLATFORM,
			id,
			version,
			name: displayText(record.get('name'), 'name', 80),
			description: displayText(record.get('description'), 'description', 512),
			author: plainText(record.get('author'), 'author', 80),
		},
	};
}

async function run() {
	if (process.argv.length !== 2 || process.stdin.isTTY) {
		console.error('Usage: pipe the metadata JSON to node validate.mjs.');
		process.exitCode = 2;
		return;
	}
	try {
		const { status, executable, preview } = validateDesktopManifest(
			await readStdin(MAX_MANIFEST_BYTES));
		console.log(JSON.stringify({
			status,
			executable,
			platform: preview.platform,
			id: preview.id,
			version: preview.version,
		}));
	} catch (error) {
		console.error(error.message);
		process.exitCode = 1;
	}
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
	await run();
}
