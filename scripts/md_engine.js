// md_engine.js - MorphDrum for Max: patterns A and B, sounds of the voices, snapshots, files (object [v8]).
// The sequencer runs in gen~ and reads what this script writes into the buffers (layout: sequencer.genexpr),
// so the timing does not depend on the interface. The state is kept here: the displays and the Launchpad only show it.
//
// Outlets: 0 system (play ticks tempo audio setup open save export midilist port midion) | 1 voices (voice name value)
//          2 sequencer gen~ | 3 room gen~ | 4 displays and Launchpad

autowatch = 0;
inlets = 1;
outlets = 5;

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

const VERSION = 1, DSIZE = 2 * HALF, NSNAP = 16;
const DEF = [0, 0.8, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0];   // on vel prob ratchet, then pitch decay fm noise cutoff gate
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
const NP = SND.length;
const MAC = ["Morph", "Mutate", "Slack", "Gate", "Room", "Width", "Bars", "Steps", "Seed"];   // what a snapshot keeps, with sounds and mutes
const SPB = [2, 3, 4, 6, 8];
const BURST = [[0.25, 0.0625], [0.5, 0.125], [0.25, 0.125], [1 / 6, 1 / 24], [0.0625, 0.25]];
const PATCHER = this.patcher;

let D = new Float64Array(DSIZE), S = SND0.map(s => s.slice()), mute = new Array(NT).fill(0), snaps = new Array(NSNAP).fill(null);
const C = {};
Object.keys(CTL).forEach(k => { C[k] = CTL[k][2]; });
let sel = 0, lane = 0, barLen = 4, ready = false, playing = 0, tempo = 120, dsp = 0, ports = [], port = "", bd = null, bp = null, bs = null, hitN = 0, mN = 0, arm = 0, cur = -1, lastM = -1;

function blank() { for (let i = 0; i < DSIZE; i++) D[i] = DEF[i % NF]; }
blank();
function at(ab, t, i) { return ab * HALF + (t * NS + i) * NF; }
// first patterns of a new device: 48 steps, A on groups of 4, B on groups of 3 and 11
function demo() {
	const P = (ab, t, l, vel) => l.forEach((i, n) => { const b = at(ab, t, i); D[b] = 1; D[b + 1] = vel * (n % 2 ? 0.75 : 1); });
	const even = [], third = [];
	for (let i = 0; i < 48; i += 2) even.push(i);
	for (let i = 0; i < 48; i += 3) third.push(i);
	P(0, 0, [0, 7, 16, 23, 32, 39, 43], 1); P(0, 1, [4, 12, 20, 28, 36, 46], 0.85); P(0, 2, [10, 26, 29, 41], 0.85); P(0, 3, [2, 5, 13, 18, 24, 34, 37], 0.85);
	P(0, 4, [4, 14, 23, 36, 47], 0.85); P(0, 5, even, 0.5); P(0, 6, [15, 31], 0.85); P(0, 7, [0, 16, 35], 0.85);
	P(1, 0, [0, 3, 11, 14, 22, 25, 33, 36, 44], 1); P(1, 1, [8, 19, 30, 41], 0.85); P(1, 2, [5, 6, 7, 16, 27, 38, 39], 0.85); P(1, 3, [1, 12, 23, 34, 45], 0.85);
	P(1, 4, [8, 9, 19, 30, 31, 41], 0.85); P(1, 5, third, 0.6); P(1, 6, [4, 15, 26, 37, 46], 0.85); P(1, 7, [0, 11, 22, 33], 0.85);
	const L = (ab, t, i, f, v) => { const b = at(ab, t, i); if (D[b]) D[b + f] = v; };
	for (let i = 0; i < 48; i++) {
		L(0, 3, i, 4, i * 7 % 5 * 3 - 6); L(1, 3, i, 4, i * 5 % 7 * 2 - 7); L(0, 2, i, 4, i % 3 * 4); L(1, 2, i, 4, -(i % 4) * 3);
		L(0, 4, i, 9, (i % 3 - 1) * 0.4); L(1, 4, i, 8, i % 4 * -0.12); L(1, 1, i, 5, i === 30 ? 0.5 : -0.2); L(1, 6, i, 4, i % 5 * 3 - 6);
	}
	L(1, 7, 22, 4, 5); L(1, 7, 33, 4, -2); L(0, 4, 47, 3, 4); L(1, 1, 41, 3, 3); L(1, 5, 21, 3, 3);
}

// ---------- writing to the buffers ----------
function pokeVoice(ab, t) { const b = at(ab, t, 0); if (bd) bd.poke(1, b, Array.from(D.subarray(b, b + NS * NF))); }
function pokeAll() { for (let t = 0; t < NT; t++) { pokeVoice(0, t); pokeVoice(1, t); } if (bp) bp.poke(1, 0, mute.concat(new Array(NT).fill(0))); }
function dirty() { outlet(4, "dirty"); }
function sendSound(t, i) { outlet(1, t, SNDG[i], S[t][i] * SNDK[i]); }
function sendSounds() { for (let t = 0; t < NT; t++) for (let i = 0; i < NP; i++) sendSound(t, i); }
function showVoice() { outlet(4, "voice", ...S[sel]); outlet(4, "sel", sel); }
function value(t, i, v) {
	if (S[t][i] === v) return false;
	S[t][i] = v; sendSound(t, i); store();
	return true;
}
function dial(name, v) {                               // a knob of the selected voice
	const i = SND.indexOf(name);
	if (ready && i >= 0 && value(sel, i, Math.max(SNDT[i][1], Math.min(SNDT[i][2], v)))) outlet(4, "voice", ...S[sel]);
}
function pokeMute(t) { if (bp) bp.poke(1, t, mute[t]); store(); outlet(4, "mutes", ...mute); }

// ---------- controls of the whole device ----------
function control(name, v) {                            // from displays, Launchpad and snapshots
	const r = CTL[name];
	if (!r || isNaN(v)) return;
	C[name] = Math.max(r[0], Math.min(r[1], v));
	if (ready) { apply(name); store(); }
}
function apply(name) {
	const v = C[name];
	switch (name) {
		case "Level": outlet(3, "olv", v); break;
		case "Morph": mN = mN % 1000 + 1; lastM = v; outlet(2, "mset", 2 * mN + v / 100); break;
		case "Mutate": outlet(2, "mut", v / 100); break;
		case "Slack": outlet(2, "slk", v / 100); break;
		case "Gate": for (let t = 0; t < NT; t++) outlet(1, t, "mgat", v / 100); outlet(3, "rgt", 40 + 1.4 * v); break;
		case "Room": outlet(3, "rom", v / 100); break;
		case "Width": for (let t = 0; t < NT; t++) outlet(1, t, "wid", v / 100); outlet(3, "wid", v / 100); break;
		case "Bars": outlet(2, "bars", BARS[v]); break;
		case "Steps": outlet(2, "len", v); break;
		case "Rate": outlet(2, "spb", SPB[v]); break;
		case "Seed": outlet(2, "seed", v); break;
		case "Groups": ["ga", "gb", "gc", "gd"].forEach((n, i) => outlet(2, n, GROUPS[v][i] || 0)); break;
		case "Motion": outlet(2, "run", v === 1 ? 1 : v === 2 ? -1 : 0); break;
		case "Ping": outlet(2, "ping", v); break;
		case "When": outlet(2, "mmd", v); break;
		case "Burst": case "Accel": {
			const b = BURST[C.Burst];
			outlet(2, "bra", b[0]); outlet(2, "brb", b[1]); outlet(2, "bac", C.Accel ? 2 : 0);
		}
	}
	outlet(4, "ctl", name, v);
}
// the Morph dial follows the sequencer when it moves by itself; at the end of the way Motion goes back to Hold
const follow = new Task(() => {
	if (!ready || !bs || !C.Motion) return;
	const st = bs.peek(1, 0, 8), m = Math.round(st[2] * 1000) / 10;
	if (!(st[3] > 0.5)) return;
	if (m !== lastM) { lastM = m; C.Morph = m; outlet(4, "ctl", "Morph", m); }
	if (!C.Ping && ((C.Motion === 1 && st[2] >= 1) || (C.Motion === 2 && st[2] <= 0))) control("Motion", 0);
});
follow.interval = 200;
follow.repeat();
function notifydeleted() { follow.cancel(); saver.cancel(); }
function newseed() { control("Seed", 1 + Math.floor(Math.random() * 999)); }

// ---------- editing ----------
function select(t) { sel = t; if (ready) showVoice(); }
function setlane(v) { lane = v; outlet(4, "lane", v); }
function say(s) { outlet(4, "say", s); }
function canEdit() { if (C.Edit < 2) return true; say("choose A or B to edit"); return false; }
function pokeStep(b) { if (bd) bd.poke(1, b, Array.from(D.subarray(b, b + NF))); store(); dirty(); }
function toggle(t, i) {
	if (!canEdit()) return;
	const b = at(C.Edit, t, i);
	D[b] = D[b] ? 0 : 1;
	if (D[b] && D[b + 1] < 0.02) D[b + 1] = DEF[1];
	pokeStep(b);
}
function edit(t, i, f, v) {                            // one value of a step
	if (!canEdit()) return;
	const b = at(C.Edit, t, i);
	if (f === 1) D[b] = v > 0.02 ? 1 : 0; else if (!D[b]) return;      // drawing velocity also switches steps on and off
	D[b + f] = f === 3 || f === 4 ? Math.round(v) : v;
	pokeStep(b);
}
function asvoice(t, i, f) { edit(t, i, f, DEF[f]); }
function wipe(ab, t) { const b = at(ab, t, 0); for (let i = 0; i < NS * NF; i++) D[b + i] = DEF[i % NF]; }
function done() { pokeVoice(C.Edit, sel); store(); dirty(); }
function clearvoice() { if (canEdit()) { wipe(C.Edit, sel); done(); } }
function randomvoice() {
	if (!canEdit()) return;
	wipe(C.Edit, sel);
	const dens = 0.12 + Math.random() * 0.25;
	for (let i = 0; i < C.Steps; i++) if (Math.random() < dens) {
		const b = at(C.Edit, sel, i), far = () => (Math.random() < 0.35 ? (Math.random() * 2 - 1) * 0.5 : 0);
		D[b] = 1; D[b + 1] = 0.4 + Math.random() * 0.6; D[b + 2] = Math.random() < 0.2 ? 0.6 : 1; D[b + 3] = Math.random() < 0.08 ? 2 + Math.floor(Math.random() * 3) : 1;
		D[b + 4] = Math.round(far() * 14); for (let f = 5; f < 10; f++) D[b + f] = far();
	}
	done();
}
function rotatevoice() {                               // one step later, the last becomes the first
	if (!canEdit()) return;
	const b = at(C.Edit, sel, 0), n = C.Steps * NF, l = Array.from(D.subarray(b, b + n));
	for (let i = 0; i < n; i++) D[b + (i + NF) % n] = l[i];
	done();
}
function copyab() { D.copyWithin(HALF, 0, HALF); for (let t = 0; t < NT; t++) pokeVoice(1, t); store(); dirty(); say("A copied to B"); }
function setmute(t) { mute[t] = mute[t] ? 0 : 1; pokeMute(t); }
function muteall() { const v = mute.some(m => !m) ? 1 : 0; for (let t = 0; t < NT; t++) if (mute[t] !== v) setmute(t); }
function hold(t, v) { if (bp) bp.poke(1, NT + t, v ? 1 : 0); outlet(4, "burst", t, v ? 1 : 0); }
function holdsel(v) { hold(sel, v); }
function note(p, v) {                                  // MIDI notes C1-G1 (36-43) play the voices
	const t = p - 36;
	if (t < 0 || t >= NT || !v) return;
	hitN = hitN % 1000 + 1;
	outlet(1, t, "hit", hitN * 2 + Math.min(0.999, v / 127));
}

// ---------- snapshots: MAC, sounds and mutes (not the patterns) ----------
function arming(v) { arm = v ? 1 : 0; outlet(4, "arm", arm); }
function snap(n) {
	if (arm) {
		snaps[n] = MAC.map(k => C[k]).concat(mute, ...S); cur = n;
		arming(0); store();
	} else if (snaps[n]) {
		const a = snaps[n].slice(); cur = n;
		MAC.forEach((k, i) => { control(k, a[i]); });
		mute = a.slice(MAC.length, MAC.length + NT);
		for (let t = 0; t < NT; t++) S[t] = a.slice(MAC.length + NT + t * NP, MAC.length + NT + (t + 1) * NP);
		sendSounds(); showVoice(); if (bp) bp.poke(1, 0, mute); outlet(4, "mutes", ...mute); store();
	} else say("empty snapshot");
	showSnaps();
}
function showSnaps() { outlet(4, "snaps", cur, ...snaps.map(s => (s ? 1 : 0))); }

// ---------- state in a file: controls, sounds, mutes, snapshots and only the steps that differ from the default ----------
// one integer per step: index 10 bits, on 1, velocity 7, probability 7, ratchet 3, bit 28 = two more follow:
// pitch decay fm noise | cutoff gate, 7 bits each
const q7 = (v, a, b) => Math.max(0, Math.min(126, Math.round((v - a) / (b - a) * 126))), u7 = (q, a, b) => a + (q & 127) / 126 * (b - a);
function pack() {
	const a = [];
	for (let n = 0; n < DSIZE / NF; n++) {
		const b = n * NF;
		let same = true, locks = false;
		for (let f = 0; f < 10; f++) if (D[b + f] !== DEF[f]) { same = false; if (f > 3) locks = true; }
		if (same) continue;
		a.push(n | (D[b] ? 1 << 10 : 0) | q7(D[b + 1], 0, 1) << 11 | q7(D[b + 2], 0, 1) << 18 | (D[b + 3] - 1) << 25 | (locks ? 1 << 28 : 0));
		if (locks) a.push((D[b + 4] + 24) | q7(D[b + 5], -1, 1) << 7 | q7(D[b + 6], -1, 1) << 14 | q7(D[b + 7], -1, 1) << 21, q7(D[b + 8], -1, 1) | q7(D[b + 9], -1, 1) << 7);
	}
	const c = Object.assign({}, C);
	delete c.Launchpad; delete c.Motion;
	return { app: "MorphDrum", version: VERSION, tempo: tempo, ctl: c, sel: sel, lane: lane, port: port, mute: mute, sounds: S, snaps: snaps, steps: a };
}
function okList(l, n) { return Array.isArray(l) && l.length === n && l.every(x => typeof x === "number" && isFinite(x)); }
function unpackAll(q) {                                // false = not a file of ours: nothing changes
	if (!q || q.app !== "MorphDrum" || q.version !== 1 || !okList(q.mute, NT) || !Array.isArray(q.sounds) || q.sounds.length !== NT || !q.sounds.every(l => okList(l, NP)) || !Array.isArray(q.steps)) return false;
	const LS = MAC.length + NT + NT * NP, a = q.steps;
	let o = 0;
	mute = q.mute.map(v => (v ? 1 : 0)); S = q.sounds.map(l => l.slice());
	for (let i = 0; i < NSNAP; i++) snaps[i] = q.snaps && okList(q.snaps[i], LS) ? q.snaps[i] : null;
	Object.keys(q.ctl || {}).forEach(k => { const r = CTL[k]; if (r && typeof q.ctl[k] === "number") C[k] = Math.max(r[0], Math.min(r[1], q.ctl[k])); });
	sel = NAMES[q.sel] ? q.sel : 0; lane = q.lane >= 0 && q.lane < 9 ? q.lane : 0; cur = -1;
	port = typeof q.port === "string" ? q.port : "";
	if (q.tempo >= 20 && q.tempo <= 300) tempo = q.tempo;
	blank();
	while (o < a.length) {
		const x = a[o++], b = (x & 1023) * NF;
		D[b] = x >> 10 & 1; D[b + 1] = u7(x >> 11, 0, 1); D[b + 2] = u7(x >> 18, 0, 1); D[b + 3] = (x >> 25 & 7) + 1;
		if (x >> 28 & 1) {
			const y = a[o++], z = a[o++];
			D[b + 4] = (y & 127) - 24; D[b + 5] = u7(y >> 7, -1, 1); D[b + 6] = u7(y >> 14, -1, 1); D[b + 7] = u7(y >> 21, -1, 1);
			D[b + 8] = u7(z, -1, 1); D[b + 9] = u7(z >> 7, -1, 1);
		}
	}
	return true;
}
function folder() { return String(PATCHER.filepath || "").replace(/[^\/\\]*$/, ""); }
function readState(path) {
	const f = new File(path, "read");
	if (!f.isopen) return false;
	let t = "";
	while (f.position < f.eof) { const x = f.readstring(16000); if (!x) break; t += x; }
	f.close();
	try { return unpackAll(JSON.parse(t)); } catch (e) { return false; }
}
function writeState(path) {
	const f = new File(path, "write", "TEXT"), t = JSON.stringify(pack());
	if (!f.isopen) return false;
	f.eof = 0; f.position = 0;
	for (let i = 0; i < t.length; i += 8000) f.writestring(t.slice(i, i + 8000));
	f.close();
	return true;
}
// the patch opens as it was left: the state goes to a file beside it, one second after the last change
const saver = new Task(() => { const d = folder(); if (d) writeState(d + "MorphDrum_last.json"); });
function store() { if (ready) { saver.cancel(); saver.schedule(1000); } }
// a name typed without its ending must not overwrite a file in silence
function target(path, ext) {
	if (path.toLowerCase().endsWith(ext)) return path;
	const f = new File(path + ext, "read"), there = f.isopen;
	if (there) { f.close(); say(ext + " file already there: choose it, or another name"); return ""; }
	return path + ext;
}
function readfile() {
	if (!readState(arrayfromargs(arguments).join(" "))) { say("not a MorphDrum file"); return; }
	refresh(); outlet(0, "tempo", tempo); store(); say("opened");
}
function writefile() { const p = target(arrayfromargs(arguments).join(" "), ".json"); if (p) say(writeState(p) ? "saved" : "cannot write there"); }

// ---------- start ----------
function bufs(a, b, c) { bd = new Buffer(a); bp = new Buffer(b); bs = new Buffer(c); }
function refresh() {
	pokeAll(); sendSounds(); showVoice();
	outlet(4, "mutes", ...mute); showSnaps(); arming(0); outlet(4, "lane", lane); dirty();
	Object.keys(C).forEach(apply);
	outlet(4, "tempo", tempo); showPort();
}
function init() {
	if (!bd) return;
	bd.send("sizeinsamps", DSIZE, 1); bp.send("sizeinsamps", 32, 1); bs.send("sizeinsamps", 128, 1);
	if (!readState(folder() + "MorphDrum_last.json")) demo();
	ready = true;
	outlet(4, "rebind");
	refresh();
	outlet(2, "bar", barLen);
	outlet(0, "tempo", tempo);
	outlet(4, "dsp", dsp); outlet(4, "playing", playing);
}
function closing() { for (let t = 0; t < NT; t++) hold(t, 0); if (ready) { saver.cancel(); const d = folder(); if (d) writeState(d + "MorphDrum_last.json"); } }

// ---------- transport of Max: shared with every other patch, so it is only followed ----------
function play() {                                      // Play starts from the first step
	if (!playing) { if (!dsp) outlet(0, "audio", 1); outlet(0, "ticks", 0); }
	outlet(0, "play", playing ? 0 : 1);
}
function running(v) { playing = v ? 1 : 0; outlet(4, "playing", playing); }
function bpm(v) { outlet(0, "tempo", Math.max(20, Math.min(300, v))); }
function settempo(v) { if (Math.abs(v - tempo) < 0.001) return; tempo = v; outlet(4, "tempo", v); store(); }
function dspon(v) { dsp = v ? 1 : 0; outlet(4, "dsp", dsp); }
function audio() { outlet(0, "audio", dsp ? 0 : 1); }
function system(n) { outlet(0, n); }                   // setup open save export

// ---------- MIDI input: one port at a time, never the Launchpad or the Roto-Control ----------
function clear() { ports = []; }
function append() { const n = arrayfromargs(arguments).join(" "); if (!/LPMini|Launchpad|MIDIIN2|Roto/i.test(n)) ports.push(n); }
const picker = new Task(() => { const i = ports.indexOf(port) + 1; port = i < ports.length ? ports[i] : ""; showPort(); store(); if (!ports.length) say("no MIDI input"); });
function nextport() { outlet(0, "midilist"); picker.schedule(60); }
function showPort() { outlet(0, "midion", port ? 1 : 0); if (port) outlet(0, "port", port); outlet(4, "port", port || "off"); }

// ---------- what plays now to a MIDI file ----------
function clipData() {                                  // from the first cycle, with Morph where it is; the clip lasts whole bars
	const spb = SPB[C.Rate], cyc = C.Steps / spb, q = { mu: C.Morph / 100, mut: C.Mutate / 100, seed: C.Seed, len: C.Steps, grp: C.Groups }, notes = [];
	let n = 1;
	while (n < 16 && Math.abs(n * barLen / cyc - Math.round(n * barLen / cyc)) > 1e-6) n++;
	const len = n * barLen;
	for (let t = 0; t < NT; t++) if (!mute[t]) for (let k = 0; k < Math.round(len * spb); k++) {
		const c = Math.floor(k / C.Steps), i = k - c * C.Steps, s = stepAt(D, t, i, c, q);
		if (!plays(s, t, i, c, q)) continue;
		const te = k + late(t, i, c, C.Slack / 100, C.Seed), r = s.v[2];
		for (let j = 0; j < r; j++) {
			const x = (te + j / r) / spb;
			if (x < len) notes.push({ pitch: 36 + t, start_time: Math.max(0, x), duration: 0.9 / r / spb, velocity: Math.max(1, Math.round(Math.min(1, s.v[0]) * Math.pow(0.88, j) * 127)) });
		}
	}
	return { len: len, notes: notes };
}
function chars(s) { const b = []; for (let i = 0; i < s.length; i++) b.push(s.charCodeAt(i) & 127); return b; }
function u32(n) { return [(n >>> 24) & 255, (n >>> 16) & 255, (n >>> 8) & 255, n & 255]; }
function vlq(n) { const b = [n & 127]; while ((n >>= 7) > 0) b.unshift((n & 127) | 128); return b; }
function smf(c) {                                      // Standard MIDI File, format 0, 480 ticks
	const us = Math.round(60000000 / tempo), end = Math.round(c.len * 480), ev = [], title = "MorphDrum";
	c.notes.forEach(q => { const a = Math.round(q.start_time * 480); ev.push([a, 1, 0x90, q.pitch, q.velocity]); ev.push([Math.min(end, a + Math.max(5, Math.round(q.duration * 480))), 0, 0x80, q.pitch, 0]); });
	ev.sort((a, b) => a[0] - b[0] || a[1] - b[1]);
	let t = [0, 0xff, 3, title.length].concat(chars(title), [0, 0xff, 0x51, 3, (us >> 16) & 255, (us >> 8) & 255, us & 255, 0, 0xff, 0x58, 4, 4, 2, 24, 8]), now = 0;
	ev.forEach(q => { t.push(...vlq(q[0] - now), q[2], q[3], q[4]); now = q[0]; });
	t = t.concat(vlq(end - now), [0x80, 0, 0, 0, 0xff, 0x2f, 0]);      // the last note-off keeps the length of the clip
	return chars("MThd").concat(u32(6), [0, 0, 0, 1, 1, 224], chars("MTrk"), u32(t.length), t);
}
function midifile() {
	const c = clipData(), p = target(arrayfromargs(arguments).join(" "), ".mid");
	if (!p) return;
	if (!c.notes.length) { say("nothing to write"); return; }
	const f = new File(p, "write", "Midi"), b = smf(c);
	if (!f.isopen) { say("cannot write there"); return; }
	f.eof = 0; f.position = 0;
	for (let i = 0; i < b.length; i += 4096) f.writebytes(b.slice(i, i + 4096));
	f.close();
	say("MIDI file: " + c.len / 4 + " bars");
}
