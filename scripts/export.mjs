import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { execFileSync } from 'node:child_process';

const root = path.resolve(import.meta.dirname, '..');
const worktree = path.join(root, 'worktree');
const patches = path.join(root, 'patches');

const runRaw = (command, args, env) => execFileSync(command, args, { cwd: worktree, env, encoding: 'utf8', maxBuffer: 1 << 28 });
const run = (command, args, env) => runRaw(command, args, env).trim();
const git = (...args) => run('git', args);
const lines = (text) => text ? text.split(/\r?\n/) : [];

const clean = (patch) => patch
	.split(/(?=^diff --git )/m)
	.map((block) => block.includes('\nGIT binary patch')
		? block
		: block.replace(/^index [0-9a-f]+\.\.[0-9a-f]+( \d+)?$/m, 'index 0000000..0000000$1'))
	.join('')
	.replace(/^Subject:.*(?:\n[ \t].*)+/m, (subject) => subject.replace(/\n[ \t]+/g, ' '));

const unapplied = lines(run('stg', ['series', '--unapplied']));
if (unapplied.length) {
	throw new Error(`${unapplied.length} patches are not applied, push them first: the export would drop them`);
}

const base = fs.readFileSync(path.join(root, 'upstream-commit'), 'utf8').trim();
const names = lines(run('stg', ['series', '--applied'])).map((line) => line.slice(2));
const commits = lines(git('rev-list', '--reverse', `${base}..HEAD`));
if (!names.length || names.length !== commits.length) {
	throw new Error(`${names.length} applied patches, ${commits.length} commits above ${base}`);
}

const includeWorktree = process.argv.includes('--include-worktree');
const dirty = runRaw('git', ['status', '--porcelain', '--ignore-submodules', '--untracked-files=all']).trimEnd();
const diffArgs = [
	'--binary', '--full-index', '--no-ext-diff', '--no-textconv',
	'--ignore-submodules=none', '--src-prefix=a/', '--dst-prefix=b/', 'HEAD', '--',
];
const worktreeDiff = includeWorktree ? runRaw('git', ['diff', ...diffArgs]) : '';
if (includeWorktree && lines(dirty).some(line => line[0] !== ' ')) {
	throw new Error('snapshot export requires only unstaged changes to tracked files');
}
const temp = fs.mkdtempSync(path.join(os.tmpdir(), 'entiny-export-'));
try {
	const exported = names.map((name, i) => {
		const match = /^entiny__([A-Za-z0-9_-]+)$/.exec(name);
		if (!match) {
			throw new Error(`unexpected patch name: ${name}`);
		}
		if (run('stg', ['id', name]) !== commits[i]) {
			throw new Error(`${name} is not commit ${i + 1} above the base`);
		}
		const file = git(
			'format-patch', '--binary', '--zero-commit', '--no-signature', '--subject-prefix=',
			'--no-numbered', '--no-thread', '--no-attach', '--no-cover-letter', '--no-notes',
			'--ignore-submodules=none', '--src-prefix=a/', '--dst-prefix=b/',
			'-1', commits[i], '-o', temp);
		const content = Buffer.from(clean(fs.readFileSync(path.resolve(worktree, file), 'latin1')), 'latin1');
		const staged = path.join(temp, `${i}.patch`);
		fs.writeFileSync(staged, content);
		return { entry: `entiny/${match[1]}.patch`, staged, content };
	});

	const env = { ...process.env, GIT_INDEX_FILE: path.join(temp, 'index') };
	run('git', ['read-tree', base], env);
	for (const { staged } of exported) {
		run('git', ['apply', '--cached', '--whitespace=nowarn', staged], env);
	}
	if (run('git', ['write-tree'], env) !== git('rev-parse', 'HEAD^{tree}')) {
		throw new Error('the exported patches do not rebuild the stack, nothing was written');
	}

	if (worktreeDiff) {
		const entry = 'entiny/initial_beta_snapshot.patch';
		if (exported.some(patch => patch.entry === entry)) {
			throw new Error('snapshot name already belongs to a stack patch');
		}
		const author = git('show', '-s', '--format=%an <%ae>', 'HEAD');
		const content = Buffer.from([
			'From 0000000000000000000000000000000000000000 Mon Sep 17 00:00:00 2001',
			`From: ${author}`,
			`Date: ${new Date().toUTCString()}`,
			'Subject: capture the initial beta desktop snapshot',
			'',
			'---',
			worktreeDiff,
		].join('\n'));
		const staged = path.join(temp, 'initial-beta-snapshot.patch');
		fs.writeFileSync(staged, content);
		run('git', ['apply', '--cached', '--whitespace=nowarn', staged], env);
		if (runRaw('git', ['diff', '--cached', ...diffArgs], env) !== worktreeDiff
			|| runRaw('git', ['diff', ...diffArgs]) !== worktreeDiff) {
			throw new Error('the snapshot does not reproduce the current worktree');
		}
		exported.push({ entry, staged, content });
	}

	const libUiDir = path.join(worktree, 'Telegram', 'lib_ui');
	const libUiEntry = 'lib_ui/lib_ui.patch';
	const libUiRaw = execFileSync('git', [
		'diff', '--binary', '--full-index', '--no-ext-diff', '--no-textconv',
		'--src-prefix=a/', '--dst-prefix=b/', 'HEAD',
	], { cwd: libUiDir, encoding: 'utf8', maxBuffer: 1 << 28 });
	let libUiContent = null;
	if (libUiRaw) {
		const pinned = git('ls-files', '-s', 'Telegram/lib_ui').split(/\s+/)[1];
		const head = execFileSync('git', ['rev-parse', 'HEAD'], { cwd: libUiDir, encoding: 'utf8' }).trim();
		if (pinned !== head) {
			throw new Error('lib_ui is not on the commit pinned by the stack, its patch would not apply');
		}
		libUiContent = Buffer.from(clean(libUiRaw));
		const libUiStaged = path.join(temp, 'lib_ui.patch');
		fs.writeFileSync(libUiStaged, libUiContent);
		const libUiEnv = { ...process.env, GIT_INDEX_FILE: path.join(temp, 'lib_ui_index') };
		const inLibUi = (args) => execFileSync('git', args, { cwd: libUiDir, env: libUiEnv, encoding: 'utf8', maxBuffer: 1 << 28 });
		inLibUi(['read-tree', 'HEAD']);
		inLibUi(['apply', '--cached', '--whitespace=nowarn', libUiStaged]);
		if (inLibUi(['diff', '--cached', '--binary', '--full-index', '--no-ext-diff', '--no-textconv', '--src-prefix=a/', '--dst-prefix=b/', 'HEAD']) !== libUiRaw) {
			throw new Error('the lib_ui patch does not reproduce the lib_ui changes');
		}
	}

	if (fs.existsSync(path.join(root, 'STG-LOCK'))) {
		throw new Error('the repository is locked');
	}
	let written = 0;
	for (const { entry, content } of exported) {
		const target = path.join(patches, entry);
		if (fs.existsSync(target) && fs.readFileSync(target).equals(content)) {
			continue;
		}
		fs.mkdirSync(path.dirname(target), { recursive: true });
		fs.writeFileSync(target, content);
		written++;
	}

	const libUiTarget = path.join(patches, libUiEntry);
	if (libUiContent) {
		fs.mkdirSync(path.dirname(libUiTarget), { recursive: true });
		if (!fs.existsSync(libUiTarget) || !fs.readFileSync(libUiTarget).equals(libUiContent)) {
			fs.writeFileSync(libUiTarget, libUiContent);
			written++;
		}
	}

	const keep = new Set(exported.map(({ entry }) => path.join(patches, entry)));
	keep.add(libUiTarget);
	let removed = 0;
	for (const file of fs.readdirSync(patches, { recursive: true })) {
		const target = path.join(patches, file);
		if (target.endsWith('.patch') && !keep.has(target)) {
			fs.unlinkSync(target);
			removed++;
		}
	}

	fs.writeFileSync(path.join(root, 'series'), exported.map(({ entry }) => `${entry}\n`).join(''));
	const verified = worktreeDiff ? 'stack and worktree snapshot' : 'stack';
	console.log(`exported ${exported.length} patches (${written} written, ${removed} removed), rebuilt tree matches the ${verified}`);
} finally {
	fs.rmSync(temp, { recursive: true, force: true });
}

if (dirty && !includeWorktree) {
	console.warn(`warning: uncommitted changes in worktree are not exported:\n${dirty}`);
}
