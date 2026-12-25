const fs = require('fs');
const path = require('path');
const { execFileSync } = require('child_process');
const { Resvg } = require(process.env.RESVG || '@resvg/resvg-js');

const root = path.resolve(__dirname, '../../..');
const tree = path.join(root, 'worktree/Telegram/Resources');
const stockArt = path.join(tree, 'art');
const assets = path.join(__dirname, 'assets');
const RED = '#F20C3C';
const PATHS = [
  'M4 10a7.31 7.31 0 0 0 10 10Z',
  'm9 15 3-3',
  'M17 13a6 6 0 0 0-6-6',
  'M21 13A10 10 0 0 0 11 3',
];

const glyph = (stroke) => `<g fill="none" stroke="#FFFFFF" stroke-linecap="round" stroke-linejoin="round" stroke-width="${stroke}">`
  + PATHS.map((d) => `<path d="${d}"/>`).join('') + '</g>';

const antenna = (size, stroke) => `<svg xmlns="http://www.w3.org/2000/svg" width="${size}" height="${size}" viewBox="0 0 24 24">${glyph(stroke)}</svg>\n`;

function appIcon({ margin, share, stroke }) {
  const tile = 512 - margin * 2;
  const scale = tile * share / 24;
  const offset = (512 - 24 * scale) / 2;
  return `<svg xmlns="http://www.w3.org/2000/svg" width="512" height="512" viewBox="0 0 512 512">`
    + `<rect x="${margin}" y="${margin}" width="${tile}" height="${tile}" rx="${tile * 0.28}" fill="${RED}"/>`
    + `<g transform="translate(${offset} ${offset}) scale(${scale})">${glyph(stroke)}</g></svg>`;
}

const full = appIcon({ margin: 0, share: 0.66, stroke: 1.8 });
const padded = appIcon({ margin: 24, share: 0.66, stroke: 1.8 });
const small = appIcon({ margin: 0, share: 0.78, stroke: 2.4 });
const pick = (px) => (px <= 32 ? small : px <= 64 ? full : padded);

const render = (svg, px) => new Resvg(svg, { fitTo: { mode: 'width', value: px } }).render();

const stockWidth = (file) => execFileSync('git', ['show', `HEAD:Telegram/Resources/art/${file}`], {
  cwd: path.join(root, 'worktree'),
  maxBuffer: 1 << 26,
}).readUInt32BE(16);

fs.mkdirSync(assets, { recursive: true });
for (const file of fs.readdirSync(stockArt)) {
  if (!/^(icon\d+(@2x)?|icon_round512@2x|logo_256(_no_margin)?)\.png$/.test(file)) continue;
  const px = stockWidth(file);
  const svg = file === 'logo_256_no_margin.png' ? full : file === 'logo_256.png' ? padded : pick(px);
  fs.writeFileSync(path.join(assets, file), render(svg, px).asPng());
}

function dib(px) {
  const rgba = render(pick(px), px).pixels;
  const maskStride = Math.ceil(px / 32) * 4;
  const out = Buffer.alloc(40 + px * px * 4 + maskStride * px);
  out.writeUInt32LE(40, 0);
  out.writeInt32LE(px, 4);
  out.writeInt32LE(px * 2, 8);
  out.writeUInt16LE(1, 12);
  out.writeUInt16LE(32, 14);
  for (let y = 0; y < px; y++) {
    for (let x = 0; x < px; x++) {
      const from = ((px - 1 - y) * px + x) * 4;
      const to = 40 + (y * px + x) * 4;
      const a = rgba[from + 3];
      const straight = (v) => (a ? Math.min(255, Math.round(v * 255 / a)) : 0);
      out[to] = straight(rgba[from + 2]);
      out[to + 1] = straight(rgba[from + 1]);
      out[to + 2] = straight(rgba[from]);
      out[to + 3] = a;
    }
  }
  return out;
}

const sizes = [16, 20, 24, 32, 40, 48, 64, 128, 256];
const images = sizes.map((px) => (px === 256 ? render(padded, px).asPng() : dib(px)));
const header = Buffer.alloc(6 + 16 * sizes.length);
header.writeUInt16LE(1, 2);
header.writeUInt16LE(sizes.length, 4);
let offset = header.length;
sizes.forEach((px, i) => {
  const at = 6 + 16 * i;
  header.writeUInt8(px % 256, at);
  header.writeUInt8(px % 256, at + 1);
  header.writeUInt16LE(1, at + 4);
  header.writeUInt16LE(32, at + 6);
  header.writeUInt32LE(images[i].length, at + 8);
  header.writeUInt32LE(offset, at + 12);
  offset += images[i].length;
});
fs.writeFileSync(path.join(assets, 'icon256.ico'), Buffer.concat([header, ...images]));

const antennaBadge = (size, stroke, badge) => `<svg xmlns="http://www.w3.org/2000/svg" width="${size}" height="${size}" viewBox="0 0 24 24">${glyph(stroke)}${badge}</svg>\n`;

fs.writeFileSync(path.join(tree, 'icons/entiny/antenna.svg'), antenna(24, 1.8));
fs.writeFileSync(path.join(tree, 'icons/tray_monochrome.svg'), antenna(16, 2.4));
fs.writeFileSync(path.join(tree, 'icons/tray_monochrome_attention.svg'), antennaBadge(16, 2.4, '<circle class="error" fill="#f23c34" cx="19.5" cy="19.5" r="3.3"/>'));
fs.writeFileSync(path.join(tree, 'icons/tray_monochrome_mute.svg'), antennaBadge(16, 2.4, '<circle fill="#888888" cx="19.5" cy="19.5" r="3.3"/>'));
fs.writeFileSync(path.join(__dirname, 'logo.svg'), full + '\n');
console.log('brand assets rendered');
