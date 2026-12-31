// app.js - what Max gives to the scripts of MorphDrum, given here by the program: buffers, tasks, files, drawing, messages.
// md_engine.js, md_view.js and md_launchpad.js are those of the Max version, untouched (tools/aggiorna.js copies them).
// The program calls tick, cmd and setapp; the scripts reach it through N.io(what, ...).
var NOW = 0, A = { label: '', bad: 0, clock: 0, ok: 0, rec: 0, t: 0, lp: 0 };
Date.now = () => NOW;
const buf = { cex_md_dat: new Float32Array(16384), cex_md_par: new Float32Array(32), cex_md_st: new Float32Array(128) }, WHICH = { cex_md_dat: 0, cex_md_par: 1 };
function Buf(n) {
	const b = buf[n], w = WHICH[n];
	this.peek = (c, i, k) => (k === 1 || k === undefined ? b[i] : Array.from(b.subarray(i, i + k)));
	this.poke = (c, i, v) => { const l = Array.isArray(v) ? v : [v]; for (let j = 0; j < l.length; j++) b[i + j] = l[j]; if (w !== undefined) N.io('poke', w, i, l); };
	this.send = () => {};
}
const tasks = new Set();
function Task(f) {
	this.interval = 100; this.f = f;
	this.schedule = ms => { this.due = NOW + ms; this.every = 0; tasks.add(this); };
	this.repeat = () => { this.due = NOW + this.interval; this.every = 1; tasks.add(this); };
	this.cancel = () => { tasks.delete(this); };
}
function File_(path, mode) {
	let t = '', bytes = null;
	const writing = mode === 'write';
	if (!writing) t = N.io('read', path);
	this.isopen = writing ? !!N.io('canwrite', path) : typeof t === 'string';
	if (writing) t = ''; else if (!this.isopen) t = '';
	this.position = 0; this.eof = t.length;
	this.readstring = n => { const s = t.slice(this.position, this.position + n); this.position += s.length; return s; };
	this.writestring = s => { t += s; };
	this.writebytes = l => { bytes = (bytes || []).concat(l); };
	this.close = () => { if (writing && this.isopen) N.io('write', path, bytes || t); this.isopen = false; };
}
function script(src, mg, out, folder, extra) {
	return new Function('mgraphics', 'outlet', 'Buffer', 'Task', 'File', 'arrayfromargs', 'post', 'FOLDER',
		`var messagename = '', autowatch, inlets, outlets, inlet = 0; const FN = new Map();
${src.replace(/this\.patcher/g, '{ filepath: FOLDER }')}
${extra || ''}
return { msg(n, ...a) {
	messagename = n;
	let f = FN.get(n);
	if (f === undefined) { f = null; if (n !== 'anything' && /^[a-z]\\w*$/.test(n)) try { const g = eval(n); if (typeof g === 'function') f = g; } catch (e) {} FN.set(n, f); }
	return f ? f(...a) : anything(...a);
}, run: s => eval(s) };`)(mg, out, Buf, Task, File_, a => Array.from(a), () => {}, folder);
}
// ---------- drawing: every part becomes a list of simple shapes, in the coordinates of the window ----------
const argb = (r, g, b, a) => ((Math.round(Math.min(1, a) * 255) << 24 | Math.round(r * 255) << 16 | Math.round(g * 255) << 8 | Math.round(b * 255)) >>> 0), widths = new Map();
function graphics(part, w, h) {
	let l = [], c = 0, grad = null, z = 1, px = 0, py = 0, size = 12, bold = 0;
	const o = {
		size: [w, h], dirty: true, init() {}, redraw() { o.dirty = true; }, save() {}, restore() {}, translate() {},
		go() { o.dirty = false; l = []; o.paint(); N.io('draw', part, l); },
		set_source_rgba(r, g, b, a) { c = argb(r, g, b, a === undefined ? 1 : a); grad = null; }, set_source(p) { grad = p; }, set_line_width(v) { z = v; },
		rectangle(x, y, w, h) { l.push(13, x, y, w, h); }, rectangle_rounded(x, y, w, h, r) { l.push(14, x, y, w, h, r / 2); },
		move_to(x, y) { px = x; py = y; l.push(10, x, y); }, line_to(x, y) { l.push(11, x, y); }, close_path() { l.push(12); }, arc(x, y, r) { l.push(15, x, y, r); },
		fill() { if (grad) l.push(22, grad.x0, grad.x1, grad.s[0], grad.s[1]); else l.push(20, c); }, stroke() { l.push(21, c, z); },
		select_font_face(n, s, b) { bold = b === 'bold' ? 1 : 0; }, set_font_size(v) { size = v; },
		text_measure(s) { const k = size + (bold ? 'b' : 'n') + s; let v = widths.get(k); if (v === undefined) { if (widths.size > 4000) widths.clear(); v = N.io('measure', String(s), size, bold); widths.set(k, v); } return [v, size]; },
		show_text(s) { l.push(30, String(s), px, py, size, bold, c); },
		pattern_create_linear(x0, y0, x1) { const p = { x0, x1, s: [] }; p.add_color_stop_rgba = (q, r, g, b, a) => p.s.push(argb(r, g, b, a)); return p; }
	};
	return o;
}
// ---------- the top bar of the program; the other five parts are those of the Max version ----------
const TOP = `A => { PARTS.top = () => {
	const app = (...a) => send('app', ...a);
	rect(0, 0, 1280, 46, BAR); text('MorphDrum', 20, 30, 19, TX, 0, true);
	button(142, 10, 54, 26, playing ? 'Stop' : 'Play', playing, () => send('play'));
	button(200, 10, 82, 26, A.rec === 2 ? '' : A.rec === 1 ? 'Waiting' : 'Rec', A.rec, () => app('rec'), CM);
	if (A.rec === 2) text(Math.floor(A.t / 60) + ':' + String(A.t % 60).padStart(2, '0'), 248, 27.5, 13, DARK, 1, true);
	if (A.rec !== 1) disc(A.rec ? 218 : 222, 23, 4.5, A.rec ? DARK : CM);
	text(A.clock && !A.ok ? 'no clock' : tempo.toFixed(1) + ' BPM', 294, 28, 14, A.clock ? (A.ok ? CB : CM) : TX, 0, true);
	if (!A.clock) { let ly = 0, t0 = tempo; zone(286, 6, 88, 34, { down: (x, y) => { ly = y; t0 = tempo; }, drag: (x, y, fine) => { t0 = Math.max(20, Math.min(300, t0 + (ly - y) * (fine ? 0.1 : 0.5))); ly = y; send('bpm', Math.round(t0 * 10) / 10); } }); }
	button(380, 10, 66, 26, A.clock ? 'MIDI clk' : 'Internal', A.clock, () => app('clock'), CB);
	button(462, 10, 70, 26, C.Steps + ' steps', 0, null);
	{ let ly = 0, t0 = 0; zone(462, 10, 70, 26, { down: (x, y) => { ly = y; t0 = C.Steps; }, drag: (x, y) => { t0 = Math.max(1, Math.min(64, t0 + (ly - y) / 5)); ly = y; if (Math.round(t0) !== C.Steps) send('control', 'Steps', Math.round(t0)); }, dbl: () => send('control', 'Steps', 48) }); }
	button(536, 10, 46, 26, RATES[C.Rate], 0, () => send('control', 'Rate', (C.Rate + 1) % 5));
	button(586, 10, 72, 26, 'Seed ' + C.Seed, 0, null);
	{ let ly = 0, t0 = 0, moved = 0; zone(586, 10, 72, 26, { down: (x, y) => { ly = y; t0 = C.Seed; moved = 0; }, drag: (x, y) => { if (Math.abs(y - ly) > 2) moved = 1; if (moved) { t0 = Math.max(1, Math.min(999, t0 + (ly - y) / 3)); ly = y; send('control', 'Seed', Math.round(t0)); } }, up: () => { if (!moved) send('newseed'); } }); }
	button(674, 10, 48, 26, 'Open', 0, () => send('system', 'open'));
	button(726, 10, 46, 26, 'Save', 0, () => send('system', 'save'));
	button(776, 10, 86, 26, 'Export MIDI', 0, () => send('system', 'export'));
	button(878, 10, 78, 26, 'Launchpad', C.Launchpad, () => send('control', 'Launchpad', C.Launchpad ? 0 : 1));
	rect(960, 10, 168, 26, A.bad ? hex('#4a1c30') : BTN, 3); disc(974, 23, 4, A.bad ? CM : CB); text(A.label, 985, 27.5, 13, TX, 0); zone(960, 10, 168, 26, { down: () => app('settings') });
	const px = d => 1142 + 82 * Math.max(0, Math.min(1, (d + 60) / 66)), put = x => send('control', 'Level', Math.round(Math.max(-60, Math.min(6, (x - 1142) / 82 * 66 - 60)) * 10) / 10);
	[0, 1].forEach(i => { rect(1142, 14 + i * 11, 82, 7, TRK, 3); if (meter[i] > -60) rect(1142, 14 + i * 11, Math.max(6, px(meter[i]) - 1142), 7, meter[i] > -0.5 ? CM : CB, 3); });
	rect(px(C.Level) - 2, 9, 4, 28, TX, 2);
	button(1236, 10, 26, 26, '?', 0, () => app('help'));
	zone(1134, 4, 96, 38, { down: put, drag: put, dbl: () => send('control', 'Level', -5) });
}; }`;
const RECT = { top: [1280, 46], hero: [970, 334], morph: [970, 52], lane: [550, 288], voice: [420, 288], side: [310, 674] };
const parts = {}, NAMES_ = Object.keys(RECT);
let eng = null, pad = null, wasOn = -1, nextMeter = 0, padWas = 0;
// an answer of the engine always enters the Launchpad script by its first inlet, also while a pad is being pressed (second inlet)
let pressing = false;
function toPad(m) { if (pressing) pad.run('inlet = 0'); try { pad.msg(...m); } finally { if (pressing) pad.run('inlet = 1'); } }
function all(...m) { for (const p of NAMES_) parts[p].msg(...m); if (pad) toPad(m); if (m[0] === 'ctl' && m[1] === 'Launchpad') N.io('launchpad', m[2]); }
function sys(n, v) {
	if (n === 'tempo') { if (!A.clock) { N.io('tempo', v); eng.msg('settempo', v); } }
	else if (n === 'play' || n === 'ticks' || n === 'audio' || n === 'open' || n === 'save' || n === 'export') N.io(n, v === undefined ? 0 : v);
}
function start(folder, views) {
	const E = N.io('src', 'engine'), V = N.io('src', 'view'), L = N.io('src', 'launchpad');
	eng = script(E, null, (o, n, ...a) => { if (o === 4) all(n, ...a); else if (o === 0) sys(n, ...a); else if (o === 1) N.io('voice', n, a[0], a[1]); else N.io(o === 2 ? 'seq' : 'room', n, a[0]); }, folder);
	for (const p of NAMES_) {
		const g = graphics(p, ...RECT[p]), v = script(V, g, (o, n, ...a) => { if (n === 'app') N.io('app', a[0]); else eng.msg(n, ...a); }, '');
		if (p === 'top') v.run(TOP)(A);
		g.paint = () => v.run('paint')();
		v.g = g; parts[p] = v;
	}
	pad = script(L, null, (o, n, ...a) => { if (o) N.io('lights', n); else eng.msg(n, ...a); }, '');
	const B = ['bufs', 'cex_md_dat', 'cex_md_par', 'cex_md_st'];
	eng.msg(...B); pad.msg(...B);
	for (const p of NAMES_) { parts[p].msg('view', p); parts[p].msg(...B); }
	eng.msg('init'); pad.msg('init');
}
// 50 times a second: what the audio says, the tasks that are due, then only the parts that changed are drawn
function tick(now, st, l, r, on) {
	NOW = now;
	const s = buf.cex_md_st;
	for (let i = 0; i < st.length; i++) s[i] = st[i];
	if (on !== wasOn) { wasOn = on; eng.msg('running', on); }
	if (now >= nextMeter) { nextMeter = now + 50; parts.top.msg('meter', 0, l); parts.top.msg('meter', 1, r); N.io('metered'); }
	for (const t of Array.from(tasks)) if (tasks.has(t) && now >= t.due) { if (t.every) t.due = Math.max(now, t.due + t.interval); else tasks.delete(t); t.f(); }
	ROTO.tick(now);
	for (const p of NAMES_) if (parts[p].g.dirty) parts[p].g.go();
}
function setapp(json) { Object.assign(A, JSON.parse(json)); parts.top.g.redraw(); }
function cmd(where, n, ...a) {
	if (where === 'eng') return eng.msg(n, ...a);
	if (where === 'pad') { pressing = true; pad.run('inlet = 1'); try { for (const b of a) pad.msg('msg_int', b); } finally { pressing = false; pad.run('inlet = 0'); } return; }
	if (where === 'roto') return ROTO[n](...a);
	if (where === 'padback') { pad.run('on = 0; update()'); return; }      // plugged in again: the lights start from nothing
	return parts[where].msg(n, ...a);
}
function peek(what) { return eng.run(what); }
