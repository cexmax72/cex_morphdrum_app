// Draws the icon of the program: blocks in relief, from A (orange) to B (cyan). Usage: node icon/genera_icona.js   (needs Microsoft Edge)
const fs = require('fs'), os = require('os'), path = require('path'), { execFileSync } = require('child_process');
const EDGE = 'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe', T = fs.mkdtempSync(path.join(os.tmpdir(), 'mdicon'));
const COL = { o: ['#ffc98f', '#ff9f45', '#b0651f'], p: ['#ffa3c8', '#f25f9c', '#96305a'], c: ['#a6e6fb', '#4cc9f0', '#1f7f9f'] };
// a block standing on (x, y): front w x h, depth d
const block = (x, y, w, h, d, k) => { const [t, f, s] = COL[k], e = d * 0.55; return `<path d="M${x + w} ${y}l${d} ${-e}v${-h}l${-d} ${e}z" fill="${s}"/><path d="M${x} ${y - h}l${d} ${-e}h${w}l${-d} ${e}z" fill="${t}"/><rect x="${x}" y="${y - h}" width="${w}" height="${h}" fill="${f}"/>`; };
const tile = (r, inner) => `<svg xmlns="http://www.w3.org/2000/svg" width="256" height="256" viewBox="0 0 256 256"><defs><linearGradient id="g" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#1d434b"/><stop offset="1" stop-color="#0b1a1e"/></linearGradient></defs><rect x="6" y="6" width="244" height="244" rx="${r}" fill="url(#g)"/>${inner}</svg>`;
const big = tile(52, `<path d="M30 212h166l30 -22" fill="none" stroke="#2f646f" stroke-width="5" stroke-linecap="round" stroke-linejoin="round"/>` + block(36, 206, 40, 70, 24, 'o') + block(94, 206, 40, 108, 24, 'p') + block(152, 206, 40, 146, 24, 'c'));
const small = tile(44, block(28, 220, 48, 78, 20, 'o') + block(92, 220, 48, 124, 20, 'p') + block(156, 220, 48, 170, 20, 'c'));
for (const [n, s] of [['MorphDrum', big], ['MorphDrum_small', small]]) {
	const h = path.join(T, n + '.html'), out = path.join(__dirname, n + '.png'); fs.writeFileSync(h, `<style>body{margin:0}svg{display:block}</style>${s}`);
	const size = n === 'MorphDrum' ? 256 : 128;
	if (size === 128) fs.writeFileSync(h, `<style>body{margin:0}svg{display:block;width:128px;height:128px}</style>${s}`);
	execFileSync(EDGE, ['--headless=new', '--disable-gpu', '--hide-scrollbars', '--default-background-color=00000000', '--user-data-dir=' + path.join(T, 'edge'), `--window-size=${size},${size}`, '--screenshot=' + out, 'file:///' + h.replace(/\\/g, '/')], { stdio: 'ignore' });
	console.log(n + '.png', fs.readFileSync(out).readUInt32BE(16) + 'x' + fs.readFileSync(out).readUInt32BE(20));
}
