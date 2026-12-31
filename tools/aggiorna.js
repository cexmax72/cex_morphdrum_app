// Riprende dalla versione Max di MorphDrum gli script (stato, interfaccia, Launchpad) e il motore audio.
// Uso: node tools/aggiorna.js [cartella di MorphDrum per Max]      node tools/aggiorna.js --check   controlla soltanto
// I file in scripts/ e dsp/Seq.h, Voice.h, Space.h non si modificano a mano.
'use strict';
const fs = require('fs'), path = require('path'), { execFileSync } = require('child_process');
const HERE = path.resolve(__dirname, '..'), a = process.argv.slice(2), check = a.includes('--check');
const MAX = path.resolve(a.find(x => x !== '--check') || path.join(HERE, '../../Max/cex_max_device/MorphDrum'));
let old = 0;
const put = (f, s) => {
	const p = path.join(HERE, f), is = fs.existsSync(p) && fs.readFileSync(p, 'utf8') === s;
	if (is) return;
	old++; console.log((check ? 'diverso: ' : 'aggiornato: ') + f);
	if (!check) fs.writeFileSync(p, s);
};
for (const f of ['md_engine.js', 'md_view.js', 'md_launchpad.js']) put('scripts/' + f, fs.readFileSync(path.join(MAX, f), 'utf8').replace(/\r\n/g, '\n'));
for (const [f, c] of [['sequencer', 'Seq'], ['voice', 'Voice'], ['space', 'Space']]) {
	const t = path.join(require('os').tmpdir(), 'md_' + c + '.h');
	execFileSync(process.execPath, [path.join(__dirname, 'genexpr2cpp.js'), path.join(MAX, 'other', f + '.genexpr'), c, t]);
	put('dsp/' + c + '.h', fs.readFileSync(t, 'utf8').replace(/#include "[^"]*genrt\.h"/, '#include "genrt.h"').replace(/\r\n/g, '\n').replace(/a partire da .*?(\w+\.genexpr)/, 'a partire da $1'));
	fs.unlinkSync(t);
}
// the maps of the help window: the shapes of the drawing made by the Max version (genera_schema_launchpad.js), one list per page
{
	const lines = fs.readFileSync(path.join(MAX, 'docs/img/launchpad.svg'), 'utf8').split('\n').filter(l => / class="t"/.test(l) || / class="b/.test(l)), un = s => s.replace(/&lt;/g, '<').replace(/&amp;/g, '&'), pages = [];
	for (let i = 0; i + 1 < lines.length; i += 2) {
		const x0 = +/<text x="([\d.]+)"/.exec(lines[i])[1] - 104, p = { cells: [], names: [], ring: [] };
		for (const m of lines[i + 1].matchAll(/<rect x="([\d.]+)" y="([\d.]+)" width="44" height="44" rx="([\d.]+)" fill="#(\w+)"\/>|<text x="([\d.]+)" y="([\d.]+)" class="(\w)( k)?">([^<]*)|<circle cx="([\d.]+)" cy="([\d.]+)"/g)) {
			if (m[1]) p.cells.push([m[1] - x0, +m[2], m[3] > 10 ? 1 : 0, parseInt(m[4], 16), '', 0]);
			else if (m[10]) p.ring = [m[10] - x0, +m[11]];
			else if (m[7] === 'b') { const c = p.cells[p.cells.length - 1]; c[4] += (c[4] ? '\n' : '') + un(m[9]); c[5] = m[8] ? 1 : 0; }
			else p.names.push([m[5] - x0, +m[6], m[7] === 'l' ? 1 : 0, un(m[9])]);
		}
		if (p.cells.length !== 80) throw new Error('launchpad.svg: ' + p.cells.length + ' keys in page ' + pages.length);
		pages.push(p);
	}
	if (pages.length !== 3) throw new Error('launchpad.svg: ' + pages.length + ' pages');
	put('scripts/launchpad_map.json', JSON.stringify(pages) + '\n');
}
if (!old) console.log('tutto uguale alla versione Max');
process.exitCode = check && old ? 1 : 0;
