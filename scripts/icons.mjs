import fs from 'node:fs';
import path from 'node:path';

const root = path.resolve(import.meta.dirname, '..');
const source = path.resolve(root, process.argv[2] ?? 'node_modules/entiny-icons');
const output = path.join(root, 'src/fork/icons');
const names = ['ghost', 'lock', 'hide-clutter', 'message-menu', 'channel', 'github', 'heart', 'home', 'profile-accounts', 'phone', 'privacy', 'network-notifications', 'appearance', 'app-controls', 'proxy', 'ai-translation', 'translator', 'sparkles', 'about', 'saved-messages', 'regex-filter', 'chat-list', 'side-menu', 'plugins'];

const set = JSON.parse(fs.readFileSync(path.join(source, 'icons.json'), 'utf8'));

function spaceArcFlags(d) {
	const number = /[\s,]*([-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?)/y;
	const flag = /[\s,]*([01])/y;
	return d.replace(/([aA])([^a-zA-DF-Z]*)/g, (_, command, body) => {
		const values = [];
		let at = 0;
		while (body.slice(at).replace(/[\s,]/g, '')) {
			const pattern = values.length % 7 === 3 || values.length % 7 === 4 ? flag : number;
			pattern.lastIndex = at;
			const match = pattern.exec(body);
			if (!match) {
				throw new Error(`bad arc: ${command}${body}`);
			}
			values.push(match[1]);
			at = pattern.lastIndex;
		}
		if (values.length % 7) {
			throw new Error(`bad arc: ${command}${body}`);
		}
		return `${command}${values.join(' ')}`;
	});
}

fs.mkdirSync(output, { recursive: true });
for (const name of names) {
	const icon = set.icons[name];
	if (!icon) {
		throw new Error(`entiny-icons has no icon named ${name}`);
	}
	const body = icon.body
		.replaceAll('currentColor', '#FFFFFF')
		.replace(/ d="([^"]*)"/g, (_, d) => ` d="${spaceArcFlags(d)}"`);
	const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 ${set.width} ${set.height}">${body}</svg>\n`;
	fs.writeFileSync(path.join(output, `${name.replaceAll('-', '_')}.svg`), svg);
}
fs.copyFileSync(path.join(source, 'LICENSE'), path.join(output, 'LICENSE'));
console.log(`${names.length} icons written to src/fork/icons`);
