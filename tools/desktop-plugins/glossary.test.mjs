import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { readFileSync } from 'node:fs';
import { test } from 'node:test';
import { fileURLToPath } from 'node:url';
import { MAX_PACKAGE_BYTES, MAX_PLAIN_BYTES, validateGlossary } from './glossary.mjs';
import { validateDesktopManifest } from './validate.mjs';

const sample = readFileSync(new URL('./glossary.example.json', import.meta.url));
const fixture = JSON.parse(sample);
const encode = (data) => Buffer.from(JSON.stringify(data));
const parse = (data) => validateGlossary(encode(data));
const replace = (index, value) => fixture.with(index, value);
const terms = (pairs) => replace(5, pairs);
const entry = fileURLToPath(new URL('./glossary.mjs', import.meta.url));
const invoke = (input, ...args) => spawnSync(process.execPath, [entry, ...args], {
	input, encoding: 'utf-8', timeout: 10000,
});

test('example previews only data; canonical glossary keeps order and text', () => {
	const { preview, plain } = validateGlossary(sample);
	assert.deepEqual(preview, {
		status: 'data-only', executable: false, platform: 'windows-x64',
		id: 'example.desktop-uk', version: '1.0.0', name: 'Desktop terms in Ukrainian',
		terms: fixture[5],
	});
	assert.equal(plain, [
		'entinyGram = entinyGram', 'Telegram = Telegram', 'Chat folders = Папки чатів',
		'Unread chats = Непрочитані чати', 'Notifications = Сповіщення', 'Drafts = Чернетки',
	].join('\n'));
	assert.throws(() => validateDesktopManifest(sample));
});

test('requires a separate exact v1 tuple, platform, id and release version', () => {
	for (const invalid of [
		fixture.slice(0, -1), [...fixture, 'entrypoint'], { ...fixture },
		{ format: 'entinygram.desktop.metadata-preview.v1' }, null,
		replace(0, 'entinygram.desktop.glossary.v2'), replace(0, 'android'),
		replace(1, 'android-x64'), replace(1, 'windows-arm64'),
		replace(2, 'a.' + 'a'.repeat(79)), replace(2, 'com.foo\n'),
		replace(2, ['com.foo']), replace(2, 'com-foo'), replace(2, 'Com.foo'),
		replace(2, 'com..foo'), replace(2, '../com.foo'), replace(2, 'com.foo-'),
		replace(3, '01.2.3'), replace(3, '1.2.00'), replace(3, '1.0.0-beta'),
		replace(3, '1000000.0.0'), replace(3, ['1.0.0']), replace(3, '1.0.0\n'),
	]) {
		assert.throws(() => parse(invalid));
	}
	assert.equal(parse(replace(2, 'a.' + 'b'.repeat(78))).preview.id.length, 80);
	assert.equal(parse(replace(3, '0.999999.0')).preview.version, '0.999999.0');
});

test('rejects malformed JSON, BOM, non-UTF-8, archives, scripts and partial input', () => {
	for (const invalid of [
		Buffer.from(''), Buffer.from('PK\x03\x04'), Buffer.from('MZ'), Buffer.from('export {}'),
		Buffer.from([0xc0, 0xaf]), Buffer.from('\uFEFF' + sample), Buffer.from(sample + '\n[]'),
		Buffer.from(JSON.stringify(fixture).replace('Telegram', '\\x41')),
		sample.subarray(0, 50), Buffer.from('['.repeat(5000) + ']'.repeat(5000)),
	]) {
		assert.throws(() => validateGlossary(invalid));
	}
	const exact = Buffer.concat([sample, Buffer.alloc(MAX_PACKAGE_BYTES - sample.length, 32)]);
	assert.equal(validateGlossary(exact).preview.status, 'data-only');
	assert.throws(() => validateGlossary(Buffer.concat([exact, Buffer.from(' ')])), /bytes/);
});

test('validates every label and pair as bounded Unicode literal text', () => {
	for (const value of [
		'', null, false, {}, 1, ['word'], 'x'.repeat(65), '😀'.repeat(33),
		' x', 'x\u00a0', 'x\u3000', 'x\tz', 'x\nz', 'x\rz', 'x\u0085z',
		'x\u2028z', 'x\u2029z', 'x\ufeffz', 'x\ud800z', 'x\udfffz', 'x\u200dz',
		'x\ue123z', 'x\u{F0000}z', 'x\u202ez', 'x\u2066z', 'x\u00adz', 'x\u{e0001}z',
		...[...'=@#:/\\'].map((c) => 'a' + c + 'b'),
	]) {
		for (const invalid of [replace(4, value), terms([[value, 'b']]), terms([['a', value]])]) {
			assert.throws(() => parse(invalid), /name or term/);
		}
	}
	const pairs = [['😀'.repeat(32), '☀'], ['café', 'Світ'], ['Café', 'Привет'], ['A B', 'A B']];
	assert.deepEqual(parse(terms(pairs)).preview.terms, pairs);
});

test('requires nonempty, unambiguous, exact pairs including escaped source keys', () => {
	for (const pairs of [
		null, [], {}, 'source = target', [['a']], [['a', 'b', 'c']], [{ source: 'a', replacement: 'b' }],
		[['a', 'b'], ['a', 'b']], [['a', 'a'], ['a', 'c']],
		Array.from({ length: 65 }, (_, i) => [String(i), 'b']),
	]) {
		assert.throws(() => parse(terms(pairs)));
	}
	const escaped = JSON.stringify(terms([['key', 'a'], ['other', 'b']])).replace('other', 'k\\u0065y');
	assert.throws(() => validateGlossary(Buffer.from(escaped)), /Duplicate/);
});

test('enforces 8 KiB after conversion, not just the JSON input size', () => {
	const pairs = Array.from({ length: 64 }, (_, i) =>
		[String(i).padStart(60, '0'), 'a'.repeat(64)]);
	pairs[0][1] = 'é' + 'a'.repeat(63);
	assert.equal(Buffer.byteLength(parse(terms(pairs)).plain), MAX_PLAIN_BYTES);
	pairs[0][1] = '☀' + 'a'.repeat(63);
	assert.ok(encode(terms(pairs)).length < MAX_PACKAGE_BYTES);
	assert.throws(() => parse(terms(pairs)), /8192/);
});

test('CLI previews or exports explicit text, rejects paths, never echoes invalid content', () => {
	const expected = validateGlossary(sample);
	const json = invoke(sample);
	assert.equal(json.status, 0, json.stderr);
	assert.deepEqual(JSON.parse(json.stdout), expected.preview);
	const plain = invoke(sample, '--plain');
	assert.equal(plain.status, 0, plain.stderr);
	assert.equal(plain.stdout, expected.plain);
	assert.equal(plain.stderr, '');
	for (const args of [['file.json'], ['--plain', 'file.json']]) {
		const result = invoke(sample, ...args);
		assert.equal(result.status, 2);
		assert.equal(result.stdout, '');
	}
	for (const invalid of [
		Buffer.from('not-json sensitive'), encode(terms([['safe', 'safe'], ['sensitive', 'x\n']])),
		Buffer.alloc(MAX_PACKAGE_BYTES + 1, 65),
	]) {
		const result = invoke(invalid, '--plain');
		assert.equal(result.status, 1);
		assert.equal(result.stdout, '');
		assert.doesNotMatch(result.stderr, /sensitive|safe/);
	}
});
