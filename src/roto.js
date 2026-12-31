// roto.js - Melbourne Instruments Roto-Control in MIDI mode: 8 motorised knobs and 8 buttons, two pages (the arrows of the Roto-Control).
// Page 1 = channel 12, page 2 = channel 11; knobs = CC 70-77, buttons = CC 80-87. tools/genera_roto_setup.js writes the setup from these tables.
// The knobs follow the chosen voice, the mouse, the Launchpad and the snapshots; a knob that was just turned by hand is left alone for a while.
const ROTO_PAGES = [["Pitch", "Sweep", "Time", "Decay", "FM", "Ratio", "Noise", "Cutoff"], ["Gate", "Drive", "Pan", "Level", "Morph", "Mutate", "Room", "Width"]];
const ROTO_CH = [12, 11], ROTO_KNOB = 70, ROTO_BTN = 80, ROTO_WAIT = 300, ROTO_STEP = 40;
const ROTO_WHOLE = ["Pitch", "Sweep", "Pan"], ROTO_CENTRE = ["Sweep", "Pan"], ROTO_GLOBAL = ["Morph", "Mutate", "Room", "Width"];
const ROTO = (() => {
	let on = false, now = null, info = null, next = 0, shown = -1, knobs, hand, leds;
	const forget = () => { knobs = ROTO_PAGES.map(() => new Array(8).fill(-1)); hand = ROTO_PAGES.map(() => new Array(8).fill(-1e9)); leds = ROTO_PAGES.map(() => new Array(8).fill(-1)); };
	const cc = (p, n, v) => N.io('roto', 0xB0 | (ROTO_CH[p] - 1), n, v);
	forget();
	// name -> [min, max, exponent], from the tables of the engine
	function table() {
		now = eng.run('() => [sel, S[sel], C]'); info = {};
		eng.run('SNDT').forEach((q, i) => { info[q[0]] = [q[1], q[2], q[3], i]; });
		const c = eng.run('CTL'); ROTO_GLOBAL.forEach(n => { info[n] = [c[n][0], c[n][1], 1, -1]; });
	}
	// 0-127 <-> value. With a centre, 64 is exactly the middle
	function value(n, v) {
		const [lo, hi, ex] = info[n], mid = (lo + hi) / 2;
		const x = ROTO_CENTRE.includes(n) ? (v <= 64 ? lo + (mid - lo) * v / 64 : mid + (hi - mid) * (v - 64) / 63) : lo + (hi - lo) * Math.pow(v / 127, ex);
		return ROTO_WHOLE.includes(n) ? Math.round(x) : Math.round(x * 100) / 100;
	}
	function place(n, x) {
		const [lo, hi, ex] = info[n], mid = (lo + hi) / 2;
		const v = ROTO_CENTRE.includes(n) ? (x <= mid ? 64 * (x - lo) / (mid - lo) : 64 + 63 * (x - mid) / (hi - mid)) : 127 * Math.pow(Math.max(0, (x - lo) / (hi - lo)), 1 / ex);
		return Math.max(0, Math.min(127, Math.round(v)));
	}
	return {
		value, place, table,
		on() { if (!info) table(); on = true; forget(); shown = -1; next = 0; },
		off() { if (on) for (const p of [0, 1]) for (let b = 0; b < 8; b++) cc(p, ROTO_BTN + b, 0); on = false; },
		in(st, n, v) {
			const p = (st & 0xF0) === 0xB0 ? ROTO_CH.indexOf((st & 15) + 1) : -1, k = n - ROTO_KNOB, b = n - ROTO_BTN;
			if (!on || p < 0) return;
			if (k >= 0 && k < 8) {
				hand[p][k] = NOW;
				if (v === knobs[p][k]) return;                                 // the motor arrived where it was sent: the exact value stays
				knobs[p][k] = v;
				const name = ROTO_PAGES[p][k];
				eng.msg(info[name][3] < 0 ? 'control' : 'dial', name, value(name, v));
			} else if (b >= 0 && b < 8) {
				leds[0][b] = leds[1][b] = -1; next = 0;                          // the button changes its own light: say it again
				if (v > 0 && now()[0] !== b) eng.msg('select', b);
			}
		},
		tick(t) {
			if (!on || t < next) return;
			next = t + ROTO_STEP;
			const [sel, S, C] = now();
			if (sel !== shown) { shown = sel; hand.forEach(h => h.fill(-1e9)); }        // another voice: all the knobs move at once
			ROTO_PAGES.forEach((names, p) => names.forEach((n, k) => {
				const i = info[n][3], x = i < 0 ? C[n] : S[i], had = knobs[p][k];
				if (t - hand[p][k] > ROTO_WAIT && (had < 0 || value(n, had) !== x)) { const v = place(n, x); if (v !== had) { knobs[p][k] = v; cc(p, ROTO_KNOB + k, v); } }
				const l = k === sel ? 127 : 0; if (l !== leds[p][k]) { leds[p][k] = l; cc(p, ROTO_BTN + k, l); }
			}));
		}
	};
})();
