import { pathToFileURL } from 'node:url';
import { decodeInput, pluginId, readStdin } from './input.mjs';

export const MAX_PACKAGE_BYTES = 16384;
export const MAX_PLAIN_BYTES = 8192;
const format = 'entinygram.desktop.glossary.v1';
const platform = 'windows-x64';
const versionPattern = /^(?:0|[1-9][0-9]{0,5})(?:\.(?:0|[1-9][0-9]{0,5})){2}$/;
const forbidden = /[\p{Cc}\p{Cf}\p{Co}\p{Cs}\u2028\u2029=@#:/\\]/u;

function checkText(value) {
	if (typeof value !== 'string' || !value || value.length > 64 ||
		value !== value.trim() || forbidden.test(value)) {
		throw new Error('Invalid glossary name or term.');
	}
}

export function validateGlossary(bytes) {
	const source = decodeInput(bytes, MAX_PACKAGE_BYTES);
	let data;
	try {
		data = JSON.parse(source);
	} catch {
		throw new Error('Expected a JSON glossary package.');
	}
	if (!Array.isArray(data) || data.length !== 6 ||
		data[0] !== format || data[1] !== platform) {
		throw new Error('Expected a Windows x64 Desktop glossary v1 package.');
	}
	const [, , id, version, name, terms] = data;
	pluginId(id);
	if (typeof version !== 'string' || !versionPattern.test(version)) {
		throw new Error('Invalid glossary version.');
	}
	checkText(name);
	if (!Array.isArray(terms) || !terms.length || terms.length > 64) {
		throw new Error('Expected 1-64 glossary pairs.');
	}
	const seen = new Set();
	const plain = terms.map((pair) => {
		if (!Array.isArray(pair) || pair.length !== 2) {
			throw new Error('Expected a source and a replacement.');
		}
		const [from, to] = pair;
		checkText(from);
		checkText(to);
		if (seen.has(from)) {
			throw new Error('Duplicate glossary source.');
		}
		seen.add(from);
		return from + ' = ' + to;
	}).join('\n');
	if (Buffer.byteLength(plain) > MAX_PLAIN_BYTES) {
		throw new Error('Glossary text exceeds 8192 bytes.');
	}
	return {
		preview: { status: 'data-only', executable: false, platform, id, version, name, terms },
		plain,
	};
}

async function run() {
	const args = process.argv.slice(2);
	if (process.stdin.isTTY || args.length > 1 || (args.length && args[0] !== '--plain')) {
		console.error('Usage: pipe a glossary package to node glossary.mjs [--plain].');
		process.exitCode = 2;
		return;
	}
	try {
		const { preview, plain } = validateGlossary(await readStdin(MAX_PACKAGE_BYTES));
		if (args[0] === '--plain') {
			process.stdout.write(plain);
		} else {
			console.log(JSON.stringify(preview));
		}
	} catch (error) {
		console.error(error.message);
		process.exitCode = 1;
	}
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
	await run();
}
