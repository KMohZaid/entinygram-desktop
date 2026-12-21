import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { test } from 'node:test';
import { fileURLToPath } from 'node:url';
import { MAX_MANIFEST_BYTES, validateDesktopManifest } from './validate.mjs';

const fixture = {
	format: 'entinygram.desktop.metadata-preview.v1',
	platform: 'windows-x64',
	id: 'example.2-mode',
	version: '1.2.0-rc.1+sample',
	name: 'Sample',
	description: { en: 'Preview 🖥️', uk: 'Перегляд', ru: 'Просмотр' },
	author: 'Sample author',
};

const encode = (value) => Buffer.from(JSON.stringify(value), 'utf-8');
const parse = (value = fixture) => validateDesktopManifest(encode(value));
const raw = (value) => validateDesktopManifest(Buffer.from(value, 'utf-8'));

test('reports only metadata preview compatibility', () => {
	assert.deepEqual(parse(), {
		status: 'preview-only',
		executable: false,
		preview: {
			platform: fixture.platform,
			id: fixture.id,
			version: fixture.version,
			name: fixture.name,
			description: fixture.description,
			author: fixture.author,
		},
	});
	const name = { en: 'Sample', uk: 'Зразок' };
	assert.deepEqual(parse({ ...fixture, name }).preview.name, name);
});

test('rejects duplicate decoded keys and extra input', () => {
	const serialized = JSON.stringify(fixture);
	assert.throws(() => raw(serialized.replace(
		'"id":', '"\\u0069d":"example.other","id":')), /Duplicate/);
	assert.throws(() => raw(serialized.replace(
		'"uk":', '"uk":"інший", "\\u0075k":')), /Duplicate/);
	assert.throws(() => raw(serialized + '\n{}'), /after/);
	assert.throws(() => raw(serialized.slice(0, -1) + ',}'), /string/);
	assert.throws(() => raw('\ufeff' + serialized), /JSON object/);
});

test('requires bounded UTF-8 and exact field types', () => {
	const serialized = JSON.stringify(fixture);
	const exactLimit = serialized + ' '.repeat(
		MAX_MANIFEST_BYTES - Buffer.byteLength(serialized));
	assert.equal(raw(exactLimit).status, 'preview-only');
	assert.throws(() => raw(exactLimit + ' '), /bytes/);
	assert.throws(() => validateDesktopManifest(Buffer.from([0xc0, 0xaf])), /UTF-8/);
	assert.throws(() => raw(''), /bytes/);
	assert.throws(() => parse({ ...fixture, version: 1 }), /JSON string/);
	assert.throws(() => parse({ ...fixture, name: ['Sample'] }), /JSON string/);
	assert.throws(() => parse({ ...fixture, description: { en: { nested: 'x' } } }),
		/JSON string/);
	assert.throws(() => parse({ ...fixture, id: undefined }), /metadata fields/);
});

test('validates plain text, locale and identifier constraints', () => {
	for (const name of [' x', 'x\n', 'x\u0085y', 'x\u202ey', 'x\ud800y', 'x'.repeat(81)]) {
		assert.throws(() => parse({ ...fixture, name }), /name text/);
	}
	for (const name of [{ uk: 'Без англійської' }, { en: 'Sample', es: 'Muestra' }]) {
		assert.throws(() => parse({ ...fixture, name }), /locales/);
	}
	for (const id of ['../sample', 'https://example.com', 'no-dot', 'Name.sample',
		'example..two', 'example.hello-', 'example.one\n']) {
		assert.throws(() => parse({ ...fixture, id }), /plugin id|id text/);
	}
	for (const version of ['1.02.3', '1.2.3-01', '1.2.3-', 'v1.2.3', '1.2', '1.2.3\n']) {
		assert.throws(() => parse({ ...fixture, version }), /plugin version|version text/);
	}
	assert.equal(parse({ ...fixture, version: '0.1.0+012' }).preview.version, '0.1.0+012');
});

test('requires a Windows x64 preview target, not a runtime claim', () => {
	for (const platform of ['linux-x64', 'windows-arm64', 'android-arm64', 'Windows-x64']) {
		assert.throws(() => parse({ ...fixture, platform }), /metadata target label/);
	}
	assert.throws(() => parse({ ...fixture, platform: undefined }), /metadata fields/);
});

test('rejects Android manifests, executable input and privileges', () => {
	assert.throws(() => parse({ ...fixture, format: 'inugram' }), /Not an entinyGram/);
	for (const key of ['entry', 'entrypoint', 'asset', 'hostApi', 'hostBuild', 'abi',
		'grants', 'permissions', 'url', 'path', 'repository', 'sha256', '__proto__', 'constructor']) {
		assert.throws(() => parse({ ...fixture, [key]: 'example' }), /metadata fields/);
	}
	assert.throws(() => parse({ ...fixture, grants: [] }), /JSON string/);
	assert.throws(() => raw('export default {}'), /JSON object/);
	assert.throws(() => raw('MZ'), /JSON object/);
	assert.throws(() => raw('PK\x03\x04'), /JSON object/);
	assert.throws(() => raw('\x7fELF'), /JSON object/);
});

test('CLI reads stdin and emits a preview-only result, not manifest text', () => {
	const entry = fileURLToPath(new URL('./validate.mjs', import.meta.url));
	const invoke = (input, args = []) => spawnSync(process.execPath, [entry, ...args], {
		input, encoding: 'utf-8', timeout: 10000,
	});
	const good = invoke(encode(fixture));
	assert.equal(good.status, 0, good.stderr);
	assert.equal(good.stderr, '');
	assert.deepEqual(JSON.parse(good.stdout), {
		status: 'preview-only',
		executable: false,
		platform: fixture.platform,
		id: fixture.id,
		version: fixture.version,
	});
	const bad = invoke(Buffer.from('PK\x03\x04'));
	assert.equal(bad.status, 1);
	assert.equal(bad.stdout, '');
	assert.match(bad.stderr, /JSON object/);
	const file = invoke(encode(fixture), ['ignored-path.json']);
	assert.equal(file.status, 2);
	assert.equal(file.stdout, '');
	assert.match(file.stderr, /pipe/);
	const huge = invoke(Buffer.alloc(MAX_MANIFEST_BYTES + 1, 'x'));
	assert.equal(huge.status, 1);
	assert.equal(huge.stdout, '');
	assert.match(huge.stderr, /bytes/);
});
