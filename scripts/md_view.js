// md_view.js - MorphDrum for Max, "Relief": the whole window, one [v8ui] per part so that only what moves is drawn again:
// top (transport, files, audio) | hero (the pattern as a relief) | morph | lane (values of the steps) | voice (its knobs) | side (what is played live)
// Coordinates are those of the window, 1280 x 720; ORIGIN moves them to the part.
// The parts read patterns and playhead from the buffers and only send messages to md_engine.js.
// Orange = from A, blue = from B, pink = changed by Mutate.

autowatch = 0;
inlets = 1;
outlets = 1;
mgraphics.init();
mgraphics.relative_coords = 0;
mgraphics.autofill = 0;

// <MODEL>
// ---------- the same choices as sequencer.genexpr: what a step really plays (written from templates/model.js) ----------
const NT = 8, NS = 64, NF = 16, HALF = NT * NS * NF;
const NAMES = ["Kick", "Snare", "Tom", "Metal", "Noise", "Click", "Zap", "Bass"];
const MEV = 8;                                         // cycles before a step draws its mutation again
function hsh(a, b, c, d) { const x = Math.sin(a * 12.9898 + b * 78.233 + c * 37.719 + d * 4.581) * 43758.5453; return x - Math.floor(x); }
// additive meter: groups of steps, from step 1 of the song (the same numbers as in sequencer.genexpr)
const GROUPS = [[], [3, 2, 2], [2, 2, 3], [3, 2], [2, 3], [3, 3, 2], [3, 2, 3], [4, 3], [4, 4, 3], [3, 3, 3, 2]];
function accent(k, g) {
	const l = GROUPS[g] || [], sum = l.reduce((a, b) => a + b, 0);
	if (!sum) return 1;
	let p = ((k % sum) + sum) % sum;
	if (!p) return 1.25;
	for (const n of l) { if (!p) return 1.05; p -= n; if (p < 0) break; }
	return 0.55;
}
// D = the two patterns as in the buffer; q = { mu, mut, seed, len: steps of the cycle, grp: index in GROUPS }; null = silent step
// src: 0 from A, 1 from B, 2 mutated | v: vel prob ratchet pitch decay fm noise cutoff gate
function stepAt(D, t, i, cyc, q) {
	const a = (t * NS + i) * NF, b = a + HALF, oa = D[a] > 0.5, ob = D[b] > 0.5;
	const inB = q.mu > 0.001 + 0.998 * hsh(t + 1, i, 1, q.seed);
	let w = inB ? 1 : 0, on = inB ? ob : oa, src = w, bend = false, vel, prob, rat;
	if (oa && ob) w = q.mu;
	const mix = f => D[a + f] + (D[b + f] - D[a + f]) * w;
	vel = mix(1); prob = mix(2); rat = Math.floor(mix(3) + 0.5);
	const ep = Math.floor(cyc / MEV + hsh(t + 1, i, 2, q.seed)), hm = hsh(t + 1, i, 4 + 16 * ep, q.seed), hk = hsh(t + 1, i, 5 + 16 * ep, q.seed);
	if (on) {
		if (hm < q.mut * 0.6) {
			src = 2;
			if (hk < 0.3) on = false; else if (hk < 0.5) rat = 2 + Math.floor((hk - 0.3) * 14.99); else bend = true;
		}
	} else if (hm < q.mut * 0.12) { on = true; src = 2; vel = 0.35 + 0.35 * hk; prob = 1; rat = 1; bend = true; w = 0; }
	if (!on) return null;
	if (q.grp) vel *= accent(cyc * q.len + i, q.grp);
	const v = [vel, prob, Math.max(1, Math.min(8, rat))];
	for (let j = 0; j < 6; j++) v.push(mix(4 + j) + (bend ? (hsh(t + 1, i, 7 + j + 16 * ep, q.seed) * 2 - 1) * (j ? 0.25 + 0.35 * q.mut : 3 + 9 * q.mut) : 0));
	return { src: src, v: v };
}
function plays(s, t, i, cyc, q) { return s && (s.v[1] >= 0.995 || hsh(t + 1, i, 6 + 16 * cyc, q.seed) < s.v[1]); }
function late(t, i, cyc, slack, seed) { return slack > 0 ? (hsh(t + 1, i, 3 + 16 * cyc, seed) * 2 - 1) * 0.45 * slack : 0; }
// ---------- end of the model ----------
// </MODEL>
// <SOUNDS>
// sound of a voice: name, min, max, exponent of the knob, unit, [gen~] parameter, factor to its unit, first value of the eight voices
const SNDT = [
	["Pitch", 12, 108, 1, "note", "pit", 1, [33, 54, 45, 76, 88, 98, 60, 29]],
	["Sweep", -48, 48, 1, "st", "swp", 1, [30, 7, 12, 0, -12, 24, 36, 0]],
	["Time", 1, 500, 3, "ms", "tim", 1, [28, 18, 45, 20, 60, 6, 70, 10]],
	["Decay", 5, 5000, 3, "ms", "dec", 1, [260, 170, 240, 200, 110, 28, 190, 900]],
	["FM", 0, 100, 1, "%", "fm", 0.01, [10, 25, 20, 30, 40, 20, 45, 12]],
	["Ratio", 0.25, 8, 2, "x", "rto", 1, [1.41, 1.73, 1.5, 1.31, 1.7, 2.1, 0.51, 1]],
	["Noise", 0, 100, 1, "%", "nzz", 0.01, [3, 60, 8, 5, 0, 30, 0, 0]],
	["Cutoff", 60, 20000, 4, "Hz", "cut", 1, [7000, 9500, 6000, 14000, 13000, 16000, 8000, 900]],
	["Gate", 5, 2000, 3, "gate", "gat", 1, [2000, 140, 2000, 90, 60, 2000, 120, 420]],
	["Drive", 0, 100, 1, "%", "drv", 0.01, [35, 25, 20, 10, 20, 0, 30, 40]],
	["Pan", -50, 50, 1, "pan", "pan", 0.02, [0, 0, -15, 20, -25, 30, 10, 0]],
	["Level", -70, 6, 1, "dB", "lev", 1, [-4, -7, -8, -13, -9, -12, -13, -8]]
];
const SND = SNDT.map(q => q[0]), SNDG = SNDT.map(q => q[5]), SNDK = SNDT.map(q => q[6]), SND0 = NAMES.map((n, t) => SNDT.map(q => q[7][t]));
// controls of the whole device: name -> min, max, first value
const CTL = { Morph: [0, 100, 0], Mutate: [0, 100, 15], Slack: [0, 100, 0], Gate: [0, 100, 100], Room: [0, 100, 30], Width: [0, 100, 30], Bars: [0, 6, 4], Steps: [1, 64, 48],
	Rate: [0, 4, 2], Seed: [1, 999, 217], Motion: [0, 2, 0], Ping: [0, 1, 0], When: [0, 1, 0], Burst: [0, 4, 0], Accel: [0, 1, 1], Edit: [0, 2, 2], Level: [-60, 6, -5], Launchpad: [0, 1, 0], Groups: [0, 9, 0] };   // Groups: index in GROUPS of the model
const BARS = [1, 2, 4, 8, 16, 32, 64];
// </SOUNDS>

const ORIGIN = { top: [0, 0], hero: [0, 46], morph: [0, 380], lane: [0, 432], voice: [550, 432], side: [970, 46] };
const hex = c => [1, 3, 5].map(i => parseInt(c.slice(i, i + 2), 16) / 255);
const BG = hex("#0b1a1e"), BAR = hex("#10252a"), TX = hex("#e3f0ee"), DIMT = hex("#86a5a5"), BTN = hex("#1b373d"), DARK = hex("#141414"), TRK = hex("#1f3e44"), CAP = hex("#16303a"), WELL = hex("#0f2328");
const LINE = hex("#1a363c"), WHITE = [1, 1, 1], CA = hex("#ff9f45"), CB = hex("#4cc9f0"), CM = hex("#f25f9c"), COL = [CA, CB, CM], OFFT = hex("#4c6668");
const LANES = ["Vel", "Pitch", "Decay", "FM", "Noise", "Cut", "Gate", "Rat", "Prob"], FIELD = [1, 4, 5, 6, 7, 8, 9, 3, 2], VIDX = [0, 3, 4, 5, 6, 7, 8, 2, 1];
const RANGE = [[0, 1], [-24, 24], [-1, 1], [-1, 1], [-1, 1], [-1, 1], [-1, 1], [1, 8], [0, 1]];
const RATES = ["1/8", "1/8T", "1/16", "1/16T", "1/32"], SPEEDS = ["1/16-1/64", "1/8-1/32", "1/16-1/32", "1/16T-1/64T", "1/64-1/16"], EVO = ["Bars", "Mutate", "Slack", "Gate", "Room", "Width"];
// which controls each part shows
const SHOWS = { top: ["Steps", "Rate", "Seed", "Level", "Launchpad"], hero: ["Edit", "Morph", "Mutate", "Steps", "Seed", "Motion", "Groups"], morph: ["Morph", "Motion"], lane: ["Edit", "Morph", "Mutate", "Steps", "Seed", "Groups"],
	side: ["Bars", "Mutate", "Slack", "Gate", "Room", "Width", "Motion", "Ping", "When", "Burst", "Accel", "Groups"], voice: [] };

let part = "", ox = 0, oy = 0, bd = null, bs = null, D = null, st = new Array(16).fill(0), sel = 0, lane = 0, last = "", note = "", hover = null, act = null;
let mute = new Array(NT).fill(0), burst = new Array(NT).fill(0), snaps = new Array(16).fill(0), cur = -1, arm = 0, S = SND0[0].slice();
let tempo = 120, playing = 0, dsp = 0, port = "off", meter = [-99, -99], hits = [], hit0 = null, lift = new Array(NT).fill(null).map(() => [-1, 0]);
const C = {};
Object.keys(CTL).forEach(k => { C[k] = CTL[k][2]; });
const quiet = new Task(() => { note = ""; mgraphics.redraw(); });

function view(p) { part = p; [ox, oy] = ORIGIN[p]; if (part !== "top" && part !== "voice" && part !== "side") timer.repeat(); mgraphics.redraw(); }
function bufs(a, b, c) { bd = new Buffer(a); bs = new Buffer(c); }
function read() { if (bd && (part === "hero" || part === "lane")) D = Float32Array.from([].concat(bd.peek(1, 0, 2 * HALF))); }
function anything() {
	const a = arrayfromargs(arguments), v = a[0], is = p => p.indexOf(part) >= 0;
	let mine = false;
	switch (messagename) {
		case "ctl": if (!(v in C)) return; C[v] = a[1]; mine = SHOWS[part] && SHOWS[part].indexOf(v) >= 0; break;
		case "sel": sel = v; mine = is("hero lane voice"); break;
		case "voice": S = a; mine = is("voice"); break;
		case "lane": lane = v; hover = null; mine = is("lane"); break;
		case "dirty": case "rebind": read(); mine = is("hero lane"); break;
		case "mutes": mute = a; mine = is("hero lane"); break;
		case "burst": burst[v] = a[1]; mine = is("side"); break;
		case "arm": arm = v; mine = is("side"); break;
		case "snaps": cur = v; snaps = a.slice(1); mine = is("side"); break;
		case "tempo": tempo = v; mine = is("top"); break;
		case "playing": playing = v; mine = is("top hero lane morph"); break;
		case "dsp": dsp = v; mine = is("top"); break;
		case "port": port = a.join(" "); mine = is("top"); break;
		case "meter": if (part !== "top") return; { const m = Math.max(-99, 20 * Math.log10(Math.max(1e-5, a[1]))), o = meter[v], n = m > o ? m : Math.max(m, o - 2.5); meter[v] = n < -62 ? -99 : n; mine = Math.abs(meter[v] - o) > 0.2; } break;
		case "say": if (part !== "hero") return; note = a.join(" "); quiet.cancel(); quiet.schedule(3000); mine = true; break;
	}
	if (mine) mgraphics.redraw();
}
// the playhead: the parts that move look at the buffer of the sequencer 25 times a second
const timer = new Task(() => {
	if (!bs) return;
	st = [].concat(bs.peek(1, 0, 16));
	let busy = false;
	if (part === "hero") {
		if (hit0) for (let t = 0; t < NT; t++) if (st[8 + t] !== hit0[t]) lift[t] = [st[0], 1];
		hit0 = st.slice(8, 16);
		for (let t = 0; t < NT; t++) if (lift[t][1] > 0) { busy = true; lift[t][1] = lift[t][1] > 0.08 ? lift[t][1] * 0.8 : 0; }
	}
	const k = part === "morph" ? String(st[3] > 0.5 && Math.round(st[2] * 1000)) : [st[0], st[1], st[3], Math.round(st[6] * 1000)].join(" ");
	if (busy || k !== last) { last = k; mgraphics.redraw(); }
});
timer.interval = 40;
function notifydeleted() { timer.cancel(); quiet.cancel(); }

// ---------- drawing ----------
const G = mgraphics;
function rgb(c, a) { G.set_source_rgba(c[0], c[1], c[2], a === undefined ? 1 : a); }
function rect(x, y, w, h, c, r, a) { rgb(c, a); if (r) G.rectangle_rounded(x, y, w, h, 2 * r, 2 * r); else G.rectangle(x, y, w, h); G.fill(); }
function line(x, y, u, w, c, z) { rgb(c); G.set_line_width(z || 1); G.move_to(x, y); G.line_to(u, w); G.stroke(); }
function disc(x, y, r, c, a) { rgb(c, a); G.arc(x, y, r, 0, 2 * Math.PI); G.fill(); }
function text(s, x, y, size, c, al, bold) {            // al: 0 left, 1 middle, 2 right
	G.select_font_face("Segoe UI", "normal", bold ? "bold" : "normal"); G.set_font_size(size); rgb(c);
	const w = al ? G.text_measure(s)[0] : 0; G.move_to(x - w * al / 2, y); G.show_text(s);
}
function poly(p, c, k, a) { G.set_source_rgba(Math.min(1, c[0] * k), Math.min(1, c[1] * k), Math.min(1, c[2] * k), a); G.move_to(p[0][0], p[0][1]); for (let i = 1; i < p.length; i++) G.line_to(p[i][0], p[i][1]); G.close_path(); G.fill(); }
// a place that answers to the mouse: { down(x, y), drag(x, y, fine), up(), dbl() }
function zone(x, y, w, h, z) { hits.push(Object.assign(z, { x: x, y: y, w: w, h: h })); }
function send() { outlet(0, ...arguments); }
function button(x, y, w, h, s, on, down, c, up) {
	rect(x, y, w, h, on ? c || CA : BTN, 3);
	text(s, x + w / 2, y + h / 2 + 4.5, 13, on ? DARK : TX, 1, on);
	if (down) zone(x, y, w, h, { down: down, up: up });
}
const NOTES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"];
const sg = v => (v > 0 ? "+" : "") + v;
function show(v, u) {
	switch (u) {
		case "note": v = Math.round(v); return NOTES[v % 12] + (Math.floor(v / 12) - 2);
		case "st": return sg(Math.round(v)) + " st";
		case "gate": if (v >= 1999) return "off";
		case "ms": return v >= 1000 ? (v / 1000).toFixed(2) + " s" : v.toFixed(v < 10 ? 1 : 0) + " ms";
		case "%": return Math.round(v) + " %";
		case "x": return v.toFixed(2);
		case "Hz": return v >= 1000 ? (v / 1000).toFixed(1) + " kHz" : Math.round(v) + " Hz";
		case "pan": v = Math.round(v); return v ? Math.abs(v) + (v < 0 ? " L" : " R") : "C";
		case "dB": return v <= -60 ? "off" : v.toFixed(1) + " dB";
		case "bars": return BARS[Math.round(v)] + (v ? " bars" : " bar");
	}
	return String(v);
}
// q: name, min, max, exponent, unit | v value | first: value of the double click | put(value)
function knob(x, y, r, q, v, first, c, put) {
	const [name, a, b, ex, unit] = q, n = Math.pow(Math.max(0, Math.min(1, (v - a) / (b - a))), 1 / ex), ang = t => Math.PI * (0.75 + 1.5 * t), zero = a < 0 && unit !== "dB" ? 0.5 : 0;
	text(name, x, y - r - 9, 12, DIMT, 1);
	disc(x, y + 2, r, TRK); disc(x, y, r - 2, CAP);
	for (let i = 0; i <= 10; i++) {
		const t = i / 10, lit = zero ? (t >= Math.min(n, 0.5) - 0.01 && t <= Math.max(n, 0.5) + 0.01) : t <= n + 0.001, k = ang(t);
		line(x + Math.cos(k) * (r + 2), y + Math.sin(k) * (r + 2), x + Math.cos(k) * (r + 5), y + Math.sin(k) * (r + 5), lit ? c : TRK, 2);
	}
	line(x + Math.cos(ang(n)) * 5, y + Math.sin(ang(n)) * 5, x + Math.cos(ang(n)) * (r - 4), y + Math.sin(ang(n)) * (r - 4), c, 3.5);
	text(show(v, unit), x, y + r + 17, 12, TX, 1, true);
	let p = n, ly = 0;
	zone(x - r - 8, y - r - 8, 2 * r + 16, 2 * r + 28, {
		down: (mx, my) => { ly = my; }, dbl: () => put(first),
		drag: (mx, my, fine) => {
			p = Math.max(0, Math.min(1, p + (ly - my) / (fine ? 1200 : 170))); ly = my;
			let w = a + (b - a) * Math.pow(p, ex);
			if (unit === "note" || unit === "pan" || unit === "bars") w = Math.round(w);
			put(w);
		}
	});
}
function live() { return C.Edit === 2; }
function morphNow() { return st[3] > 0.5 ? st[6] : C.Morph / 100; }
function step(t, i, q) {                               // what is shown: the edited pattern, or what plays
	if (live()) return stepAt(D, t, i, st[3] > 0.5 ? st[1] : 0, q);
	const b = C.Edit * HALF + (t * NS + i) * NF;
	return D[b] > 0.5 ? { src: C.Edit, v: [D[b + 1], D[b + 2], D[b + 3], D[b + 4], D[b + 5], D[b + 6], D[b + 7], D[b + 8], D[b + 9]] } : null;
}
function place() { return { mu: morphNow(), mut: C.Mutate / 100, seed: C.Seed, len: C.Steps, grp: C.Groups }; }

function paint() {
	if (!part) return;
	hits = [];
	G.save(); G.translate(-ox, -oy);
	PARTS[part]();
	G.restore();
}
const PARTS = {
	top: () => {
		rect(0, 0, 1280, 46, BAR);
		text("MorphDrum", 20, 30, 19, TX, 0, true);
		button(142, 10, 64, 26, playing ? "Stop" : "Play", playing, () => send("play"));
		text(tempo.toFixed(1) + " BPM", 222, 28, 14, TX, 0, true);
		{ let ly = 0, t0 = tempo; zone(214, 6, 92, 34, { down: (x, y) => { ly = y; t0 = tempo; }, drag: (x, y, fine) => { t0 = Math.max(20, Math.min(300, t0 + (ly - y) * (fine ? 0.1 : 0.5))); ly = y; send("bpm", Math.round(t0 * 10) / 10); } }); }
		button(318, 10, 80, 26, C.Steps + " steps", 0, null);
		{ let ly = 0, t0 = 0; zone(318, 10, 80, 26, { down: (x, y) => { ly = y; t0 = C.Steps; }, drag: (x, y) => { t0 = Math.max(1, Math.min(64, t0 + (ly - y) / 5)); ly = y; if (Math.round(t0) !== C.Steps) send("control", "Steps", Math.round(t0)); }, dbl: () => send("control", "Steps", 48) }); }
		button(402, 10, 52, 26, RATES[C.Rate], 0, () => send("control", "Rate", (C.Rate + 1) % 5));
		button(458, 10, 78, 26, "Seed " + C.Seed, 0, null);
		{ let ly = 0, t0 = 0, moved = 0; zone(458, 10, 78, 26, { down: (x, y) => { ly = y; t0 = C.Seed; moved = 0; }, drag: (x, y) => { if (Math.abs(y - ly) > 2) moved = 1; if (moved) { t0 = Math.max(1, Math.min(999, t0 + (ly - y) / 3)); ly = y; send("control", "Seed", Math.round(t0)); } }, up: () => { if (!moved) send("newseed"); } }); }
		button(556, 10, 54, 26, "Open", 0, () => send("system", "open"));
		button(614, 10, 54, 26, "Save", 0, () => send("system", "save"));
		button(672, 10, 90, 26, "Export MIDI", 0, () => send("system", "export"));
		button(782, 10, 150, 26, "MIDI in: " + (port.length > 12 ? port.slice(0, 11) + "…" : port), 0, () => send("nextport"));
		button(936, 10, 82, 26, "Launchpad", C.Launchpad, () => send("control", "Launchpad", C.Launchpad ? 0 : 1));
		button(1022, 10, 58, 26, "Audio", dsp, (x, y, shift) => (shift ? send("system", "setup") : send("audio")));
		const px = d => 1092 + 170 * Math.max(0, Math.min(1, (d + 60) / 66)), put = x => send("control", "Level", Math.round(Math.max(-60, Math.min(6, (x - 1092) / 170 * 66 - 60)) * 10) / 10);
		[0, 1].forEach(i => { rect(1092, 14 + i * 11, 170, 7, TRK, 3); if (meter[i] > -60) rect(1092, 14 + i * 11, Math.max(6, px(meter[i]) - 1092), 7, meter[i] > -0.5 ? CM : CB, 3); });
		rect(px(C.Level) - 2, 9, 4, 28, TX, 2);
		zone(1084, 4, 186, 38, { down: put, drag: put, dbl: () => send("control", "Level", -5) });
	},
	hero: () => {
		rect(0, 46, 970, 334, BG);
		["A", "B", "Live"].forEach((s, i) => button(20 + i * 40, 56, 38, 24, s, C.Edit === i, () => send("control", "Edit", i), COL[i] === CM ? CA : COL[i]));
		[["Copy A > B", "copyab", 86], ["Rand", "randomvoice", 50], ["Clear", "clearvoice", 50], ["Rotate", "rotatevoice", 56], ["Mute all", "muteall", 66]].reduce((x, [s, m, w]) => { button(x, 56, w, 24, s, 0, () => send(m)); return x + w + 4; }, 150);
		text(note || (st[3] > 0.5 ? "step " + (st[0] + 1) + "  cycle " + (st[1] + 1) : live() ? "what plays" : "pattern " + "AB"[C.Edit] + ": click the steps"), 950, 73, 13, note ? CA : DIMT, 2);
		if (!D) return;
		const n = C.Steps, now = st[3] > 0.5 ? st[0] : -1, q = place();
		// i steps, v rows from the back, z height
		const pt = (i, v, z) => { const d = v / 8, k = 0.62 + 0.38 * d; return [505 + (i / n - 0.5) * 870 * k, 122 + d * (d * 0.35 + 0.65) * 246 - z * k]; };
		for (let v = 0; v < NT; v++) poly([pt(0, v + 0.08, 0), pt(n, v + 0.08, 0), pt(n, v + 0.94, 0), pt(0, v + 0.94, 0)], hex(v === sel ? "#1d434b" : "#10272c"), 1, 1);
		for (let i = 4; i < n; i += 4) { const a = pt(i, 0, 0), b = pt(i, 8, 0); line(a[0], a[1], b[0], b[1], hex("#1c3b42")); }
		if (now >= 0) poly([pt(now, 0, 0), pt(now + 1, 0, 0), pt(now + 1, 8, 0), pt(now, 8, 0)], WHITE, 1, 0.16);
		const g = Math.min(0.14, n / 48 * 0.14);
		for (let v = 0; v < NT; v++) {
			for (let i = 0; i < n; i++) {
				const s = step(v, i, q);
				if (!s) continue;
				const k = lift[v][0] === i ? lift[v][1] : 0, z = (8 + 34 * Math.min(1, s.v[0])) * (1 + k * 0.55), c = COL[s.src], u = 1 + 0.5 * k, a = (mute[v] ? 0.25 : 1) * (0.45 + 0.55 * s.v[1]), l = i + g, r = i + 1 - g, b = v + 0.16, e = v + 0.84, x = i < n / 2 ? r : l;
				poly([pt(x, b, 0), pt(x, e, 0), pt(x, e, z), pt(x, b, z)], c, 0.45 * u, a);
				poly([pt(l, e, 0), pt(r, e, 0), pt(r, e, z), pt(l, e, z)], c, 0.68 * u, a);
				poly([pt(l, b, z), pt(r, b, z), pt(r, e, z), pt(l, e, z)], c, u, a);
			}
		}
		for (let v = 0; v < NT; v++) {                 // names and dots after every block, so that none hides them
			const p = pt(0, v + 0.6, 0);
			disc(p[0] - 13, p[1], 4, mute[v] ? OFFT : lift[v][1] > 0 ? WHITE : CB);
			text(NAMES[v], p[0] - 24, p[1] + 4.5, 13, v === sel ? CA : mute[v] ? OFFT : TX, 2, v === sel);
			zone(p[0] - 72, p[1] - 12, 50, 24, { down: () => send("select", v) });
			zone(p[0] - 22, p[1] - 11, 18, 22, { down: () => send("setmute", v) });
		}
		zone(60, 122, 890, 246, { down: (x, y) => {
			for (let v = 0; v < NT; v++) if (y >= pt(0, v, 0)[1] && y < pt(0, v + 1, 0)[1]) {
				const d = (y - pt(0, v, 0)[1]) / (pt(0, v + 1, 0)[1] - pt(0, v, 0)[1]), a = pt(0, v + d, 0)[0], b = pt(n, v + d, 0)[0], i = Math.floor((x - a) / (b - a) * n);
				if (i < 0 || i >= n) return;
				if (v !== sel) send("select", v);
				if (live()) send("say", "choose A or B to write the steps"); else send("toggle", v, i);
				return;
			}
		} });
		hits.unshift(hits.pop());                      // names and dots win over the ground
	},
	morph: () => {
		rect(0, 380, 970, 52, BG);
		const x0 = 20, w = 930, m = st[3] > 0.5 ? st[2] : C.Morph / 100, put = x => send("control", "Morph", Math.round(Math.max(0, Math.min(1, (x - x0) / w)) * 1000) / 10);
		rect(x0, 384, w, 40, WELL, 4);
		const p = G.pattern_create_linear(x0, 0, x0 + w, 0);
		p.add_color_stop_rgba(0, CA[0], CA[1], CA[2], 0.88); p.add_color_stop_rgba(1, CB[0], CB[1], CB[2], 0.88);
		G.set_source(p); G.rectangle_rounded(x0 + 3, 387, Math.max(6, (w - 6) * m), 34, 6, 6); G.fill();
		rect(x0 + w * m - 3, 381, 6, 46, WHITE, 3);
		text("A", x0 + 14, 410, 18, m > 0.03 ? DARK : CA, 0, true); text("B", x0 + w - 14, 410, 18, m > 0.97 ? DARK : CB, 2, true);
		text("Morph " + Math.round(m * 100) + " %", x0 + w / 2, 410, 16, m > 0.55 ? DARK : WHITE, 1, true);
		zone(x0 - 8, 380, w + 16, 48, { down: put, drag: put });
	},
	lane: () => {
		rect(0, 432, 550, 288, BG);
		LANES.forEach((s, i) => button(20 + i * 57.8, 444, 54.8, 24, s, i === lane, () => send("setlane", i)));
		const x0 = 20, y0 = 476, w = 520, h = 208, n = C.Steps, cw = w / n, [a, b] = RANGE[lane], Y = v => y0 + h - 5 - (v - a) / (b - a) * (h - 10), zero = a < 0 ? Y(0) : y0 + h - 5, now = st[3] > 0.5 ? st[0] : -1;
		rect(x0, y0, w, h, WELL, 3);
		for (let i = 4; i < n; i += 4) line(x0 + i * cw, y0 + 4, x0 + i * cw, y0 + h - 4, LINE);
		if (a < 0) line(x0, zero, x0 + w, zero, TRK);
		if (now >= 0 && now < n) rect(x0 + now * cw, y0, cw, h, WHITE, 0, 0.12);
		if (D) { const q = place(); for (let i = 0; i < n; i++) {
			const s = step(sel, i, q);
			if (!s) continue;
			const y = Y(Math.max(a, Math.min(b, s.v[VIDX[lane]])));
			rect(x0 + i * cw + Math.min(2, cw * 0.15), Math.min(y, zero) - 1.5, cw - Math.min(4, cw * 0.3), Math.abs(zero - y) + 3, COL[s.src], 1.5, mute[sel] ? 0.35 : 1);
		} }
		const f = v => (lane === 1 || lane === 7 ? Math.round(v) : v.toFixed(2));
		text(NAMES[sel] + "  " + LANES[lane] + (a < 0 ? ", added to the voice" : ""), x0, 703, 13, CA, 0, true);
		text(hover ? "step " + (hover[0] + 1) + ": " + f(hover[1]) : live() ? "choose A or B to edit" : "double-click = value of the voice", x0 + w, 703, 13, DIMT, 2);
		const at = x => Math.max(0, Math.min(n - 1, Math.floor((x - x0) / cw))), put = (x, y) => {
			let v = a + (b - a) * Math.max(0, Math.min(1, (y0 + h - 5 - y) / (h - 10)));
			if (a < 0 && Math.abs(v) < (b - a) * 0.025) v = 0;
			if (live()) { send("say", "choose A or B to write the steps"); return; }
			hover = [at(x), v]; send("edit", sel, at(x), FIELD[lane], v);
		};
		zone(x0, y0, w, h, { down: put, drag: put, up: () => { hover = null; G.redraw(); }, dbl: x => { if (lane) send("asvoice", sel, at(x), FIELD[lane]); } });
	},
	voice: () => {
		rect(550, 432, 420, 288, BG);
		text(NAMES[sel] + " voice", 560, 461, 15, CA, 0, true);
		SNDT.forEach((q, i) => knob(560 + 97 * (i % 4 + 0.5), 505 + (i >> 2) * 78, 17, q, S[i], SND0[sel][i], CA, v => send("dial", q[0], v)));
	},
	side: () => {
		rect(970, 46, 310, 674, WELL);
		const X = 988;
		text("Evolution", X, 74, 15, CB, 0, true);
		button(X + 206, 58, 68, 22, C.When ? "Cycle" : "Smooth", C.When, () => send("control", "When", C.When ? 0 : 1), CB);
		button(X + 104, 58, 98, 22, C.Groups ? GROUPS[C.Groups].join("+") : "Meter off", C.Groups > 0, () => send("control", "Groups", (C.Groups + 1) % GROUPS.length));   // additive meter
		EVO.forEach((s, i) => knob(X + 44 + (i % 3) * 92, 124 + (i / 3 | 0) * 88, 20, [s, CTL[s][0], CTL[s][1], 1, s === "Bars" ? "bars" : "%"], C[s], CTL[s][2], s === "Mutate" ? CM : CB, v => send("control", s, v)));
		["Hold", "Run", "Back"].forEach((s, i) => button(X + i * 69.5, 258, 65.5, 30, s, C.Motion === i, () => send("control", "Motion", i)));
		button(X + 208.5, 258, 65.5, 30, "A <> B", C.Ping, () => send("control", "Ping", C.Ping ? 0 : 1), CB);
		text("Burst (hold)", X, 321, 13, DIMT, 0);
		button(X + 104, 306, 112, 22, SPEEDS[C.Burst], 0, () => send("control", "Burst", (C.Burst + 1) % 5));
		button(X + 220, 306, 54, 22, "Accel", C.Accel, () => send("control", "Accel", C.Accel ? 0 : 1));
		NAMES.forEach((s, t) => button(X + (t % 4) * 69.5, 334 + (t >> 2) * 71, 65.5, 67, s, burst[t], () => send("hold", t, 1), CM, () => send("hold", t, 0)));
		text("Snapshots", X, 505, 13, DIMT, 0);
		button(X + 206, 490, 68, 22, "Store", arm, () => send("arming", arm ? 0 : 1), CM);
		for (let i = 0; i < 16; i++) {
			const x = X + (i % 4) * 69.5, y = 518 + (i >> 2) * 47;
			button(x, y, 65.5, 43, String(i + 1), i === cur, () => send("snap", i));
			if (snaps[i] && i !== cur) rect(x + 8, y + 36, 49.5, 3, CB, 1);
		}
	}
};

// ---------- mouse ----------
function find(x, y) { for (let i = hits.length - 1; i >= 0; i--) { const h = hits[i]; if (x >= h.x && x < h.x + h.w && y >= h.y && y < h.y + h.h) return h; } return null; }
function onclick(x, y, but, cmd, shift) { x += ox; y += oy; act = find(x, y); if (act && act.down) act.down(x, y, shift); }
function ondrag(x, y, but, cmd, shift) {
	if (!act) return;
	if (!but) { const a = act; act = null; if (a.up) a.up(); } else if (act.drag) act.drag(x + ox, y + oy, shift);
}
function ondblclick(x, y) { const h = find(x + ox, y + oy); if (h && h.dbl) h.dbl(x + ox, y + oy); }
