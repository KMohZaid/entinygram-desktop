import fs from 'node:fs';
import path from 'node:path';

const root = path.resolve(import.meta.dirname, '..');
const sourceDir = path.join(root, 'src/fork/settings/row-descriptions');
const tableFile = path.join(root, 'src/fork/settings/entiny_row_descriptions.cpp');
const files = {
	en: 'worktree/Telegram/Resources/langs/lang.strings',
	uk: 'src/fork/lang/uk.strings',
	ru: 'src/fork/lang/ru.strings',
};
const prefix = 'lng_entiny_desc_';

const rows = new Map();
for (const name of fs.readdirSync(sourceDir).filter((f) => f.endsWith('.json')).sort()) {
	const data = JSON.parse(fs.readFileSync(path.join(sourceDir, name), 'utf8'));
	for (const [id, value] of Object.entries(data)) {
		if (!/^entiny\/[a-z0-9-]+$/.test(id)) {
			throw new Error(`${name}: bad id ${id}`);
		}
		for (const lang of Object.keys(files)) {
			if (typeof value[lang] !== 'string' || !value[lang].trim()) {
				throw new Error(`${name}: ${id} has no ${lang}`);
			}
		}
		if (rows.has(id)) {
			throw new Error(`${name}: duplicate ${id}`);
		}
		rows.set(id, value);
	}
}

const keyOf = (id) => prefix + id.slice('entiny/'.length).replaceAll('-', '_');
const escape = (text) => text.replaceAll('\\', '\\\\').replaceAll('"', '\\"').replaceAll('\n', '\\n');
const ids = [...rows.keys()].sort();

for (const [lang, file] of Object.entries(files)) {
	const full = path.join(root, file);
	const raw = fs.readFileSync(full, 'utf8');
	const eol = raw.includes('\r\n') ? '\r\n' : '\n';
	const kept = raw.split(/\r?\n/).filter((line) => !line.startsWith(`"${prefix}`));
	while (kept.length && kept[kept.length - 1] === '') {
		kept.pop();
	}
	const block = ids.map((id) => `"${keyOf(id)}" = "${escape(rows.get(id)[lang])}";`);
	fs.writeFileSync(full, kept.concat(block).join(eol) + eol);
}

const lines = [
	'#include "entiny/settings/entiny_row_descriptions.h"',
	'',
	'#include "lang/lang_keys.h"',
	'',
	'#include <map>',
	'',
	'namespace Settings {',
	'namespace {',
	'',
	'using Producer = rpl::producer<QString>;',
	'',
	'[[nodiscard]] const std::map<QString, Producer(*)()> &Table() {',
	'	static const auto result = std::map<QString, Producer(*)()>{',
	...ids.map((id) => `		{ u"${id}"_q, [] { return Producer(tr::${keyOf(id)}()); } },`),
	'	};',
	'	return result;',
	'}',
	'',
	'} // namespace',
	'',
	'rpl::producer<QString> EntinyRowDescription(const QString &id) {',
	'	const auto &table = Table();',
	'	const auto i = table.find(id);',
	'	return (i != table.end()) ? i->second() : Producer();',
	'}',
	'',
	'} // namespace Settings',
	'',
];
fs.writeFileSync(tableFile, lines.join('\n'));
console.log(`${ids.length} row descriptions`);
