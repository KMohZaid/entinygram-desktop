import { TextDecoder } from 'node:util';

const decoder = new TextDecoder('utf-8', { fatal: true, ignoreBOM: true });
const idPattern = /^[a-z][a-z0-9]*(?:-[a-z0-9]+)*(?:\.[a-z0-9]+(?:-[a-z0-9]+)*)+$/;

export function pluginId(id) {
	if (typeof id !== 'string' || id.length > 80 || !idPattern.test(id)) {
		throw new Error('Invalid plugin id.');
	}
	return id;
}

function sizeError(limit) {
	throw new Error('Expected 1-' + limit + ' bytes of UTF-8 JSON.');
}

export function decodeInput(bytes, limit) {
	if (!(bytes instanceof Uint8Array) || !bytes.length || bytes.length > limit) {
		sizeError(limit);
	}
	try {
		return decoder.decode(bytes);
	} catch {
		throw new Error('Invalid UTF-8.');
	}
}

export async function readStdin(limit) {
	const bytes = Buffer.alloc(limit);
	let size = 0;
	for await (const chunk of process.stdin) {
		if (size + chunk.length > limit) {
			sizeError(limit);
		}
		bytes.set(chunk, size);
		size += chunk.length;
	}
	return bytes.subarray(0, size);
}
