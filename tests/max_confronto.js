// Compares the sound of the program with MorphDrum for Max: the same state, 10 seconds from each.
// node max_confronto.js prepare <folder>   writes a patch that records itself and closes Max (open it in Max)
// node max_confronto.js compare <folder>   reads max.wav and app.wav (morphdrum_test --render <folder>)
'use strict';
const fs = require('fs'), path = require('path'), X = path.resolve(__dirname, '../../../Max/cex_max_device/MorphDrum');
const [, , what, dir] = process.argv, P = f => path.join(dir, f), fw = s => s.replace(/\\/g, '/');
if (what === 'prepare') {
	fs.mkdirSync(dir, { recursive: true });
	for (const f of ['md_engine.js', 'md_view.js', 'md_launchpad.js']) fs.copyFileSync(path.join(X, f), P(f));
	// no chance and no noise: what is left must be equal
	const q = JSON.parse(fs.readFileSync(path.join(X, 'MorphDrum_last.json'), 'utf8'));
	Object.assign(q.ctl, { Morph: 50, Mutate: 0, Slack: 30, Room: 30, Level: -5, Gate: 100, Groups: 1, Motion: 0 }); q.tempo = 120; q.mute = [0, 0, 0, 0, 1, 0, 0, 0];
	const src = fs.readFileSync(path.join(X, 'md_engine.js'), 'utf8'), names = new Function(src.slice(src.indexOf('const NT = 8'), src.indexOf('// </MODEL>')) + src.slice(src.indexOf('// <SOUNDS>'), src.indexOf('// </SOUNDS>')) + ';return SND')();
	q.sounds.forEach(s => { s[names.indexOf('Noise')] = 0; });
	fs.writeFileSync(P('MorphDrum_last.json'), JSON.stringify(q));
	const p = JSON.parse(fs.readFileSync(path.join(X, 'MorphDrum.maxpat'), 'utf8')), b = p.patcher.boxes, l = p.patcher.lines, id = f => b.find(f).box.id, dac = id(o => /^dac~/.test(o.box.text || '')), room = id(o => o.box.varname === 'room'), eng = id(o => o.box.varname === 'engine');
	p.patcher.lines = l.filter(o => o.patchline.destination[0] !== dac);
	const add = (i, text, cls, ni, no) => b.push({ box: { id: i, maxclass: cls || 'newobj', text, numinlets: ni || 1, numoutlets: no || 1, outlettype: Array(no || 1).fill(''), patching_rect: [20, 1000 + b.length, 200, 22] } }), li = (a, o, c, i) => p.patcher.lines.push({ patchline: { source: [a, o], destination: [c, i] } });
	add('zr', 'sfrecord~ 2', 0, 2, 1); li(room, 0, 'zr', 0); li(room, 1, 'zr', 1);
	add('zl', 'loadbang', 0, 1, 1);
	[[2500, 'open "' + fw(P('max.wav')) + '" wave', 'zr'], [2800, '; dsp start', 0], [4000, '1', 'zr'], [4300, 'play', eng], [14600, '0', 'zr'], [15000, 'play', eng], [15300, '; dsp stop', 0], [19000, '; max quit', 0]].forEach(([t, m, to], i) => { add('zd' + i, 'delay ' + t, 0, 2, 1); add('zm' + i, m, 'message', 2, 1); li('zl', 0, 'zd' + i, 0); li('zd' + i, 0, 'zm' + i, 0); if (to) li('zm' + i, 0, to, 0); });
	const name = 'mdcmp' + Date.now() % 100000 + '.maxpat'; fs.writeFileSync(P(name), JSON.stringify(p)); fs.writeFileSync(P('patch.txt'), name); console.log(name);
} else {
	const wav = f => { const b = fs.readFileSync(P(f)); let o = 12, r = {}; while (o + 8 <= b.length) { const k = b.toString('latin1', o, o + 4), n = b.readUInt32LE(o + 4); if (k === 'fmt ') r = { tag: b.readUInt16LE(o + 8), ch: b.readUInt16LE(o + 10), sr: b.readUInt32LE(o + 12), bits: b.readUInt16LE(o + 22) }; if (k === 'data') { const B = r.bits / 8, m = Math.floor(Math.min(n, b.length - o - 8) / B / r.ch), x = [new Float64Array(m), new Float64Array(m)]; for (let i = 0; i < m; i++) for (let c = 0; c < 2; c++) { const q = o + 8 + (i * r.ch + c) * B; x[c][i] = r.bits === 32 ? b.readFloatLE(q) : r.bits === 24 ? b.readIntLE(q, 3) / 8388608 : b.readInt16LE(q) / 32768; } r.x = x; break; } o += 8 + n + (n & 1); } return r; };
	const a = wav('max.wav'), b = wav('app.wav'); if (a.sr !== b.sr) throw new Error(a.sr + ' / ' + b.sr);
	const first = q => { for (let i = 0; i < q.x[0].length; i++) if (Math.abs(q.x[0][i]) + Math.abs(q.x[1][i]) > 1e-3) return i; }, A = first(a), at = Math.round(1.5 * a.sr); let B = first(b), low = 1e9, lag = 0;
	// Max starts to record a little after the first hit: the place is found on the sound itself
	for (let o = -1500; o <= 1500; o++) { let r = 0; for (let i = 0; i < 9000; i += 2) r += (a.x[0][A + at + i] - (b.x[0][B + at + i + o] || 0)) ** 2; if (r < low) { low = r; lag = o; } }
	B += lag;
	const N = Math.min(a.x[0].length - A, b.x[0].length - B, 10 * a.sr) - 200, W = Math.round(a.sr / 50);
	let worst = 0, sum = 0, n = 0, e = 0, s = 0; const off = {};
	for (let k = Math.round(0.5 * a.sr); k + W < N; k += W) {
		let ea = 0, eb = 0; for (let c = 0; c < 2; c++) for (let i = 0; i < W; i++) { ea += a.x[c][A + k + i] ** 2; eb += b.x[c][B + k + i] ** 2; }
		if (ea / W < 1e-6) continue;
		const d = Math.abs(10 * Math.log10(eb / ea)); worst = Math.max(worst, d); sum += d; n++;
		let best = 1e9, bo = 0; for (let o = -24; o <= 24; o++) { let r = 0; for (let c = 0; c < 2; c++) for (let i = 0; i < W; i++) r += (a.x[c][A + k + i] - b.x[c][B + k + i + o]) ** 2; if (r < best) { best = r; bo = o; } }
		e += best; s += ea; off[bo] = (off[bo] || 0) + 1;
	}
	console.log(`${a.sr} Hz, ${n} pieces of 20 ms: level differs ${(sum / n).toFixed(3)} dB on average, ${worst.toFixed(2)} at most; what differs is ${(10 * Math.log10(e / s)).toFixed(1)} dB against the sound; shift in samples ${JSON.stringify(off)}`);
}
