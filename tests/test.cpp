// Checks without window and without audio devices. Usage: morphdrum_test <work folder> [state.json of the Max version]
#include "../src/Host.h"
#include <cstdio>
#include <iostream>
static int bad = 0;
static void ok(bool c, const char* n, const juce::String& d = {}) { printf("%s %s  %s\n", c ? "ok " : "NO ", n, d.toRawUTF8()); fflush(stdout); if (!c) bad++; }
struct Rig {
	Core core; Host host; double now = 1000; int n = 256; std::vector<float> L, R, aL, aR; double nextTick = 0; juce::Array<juce::var> lights; juce::StringArray asks;
	explicit Rig(const juce::File& f) : host(core, f) { host.onLights = [this](const juce::Array<juce::var>& b) { lights = b; if (b.size() > 6 && (int) b[6] == 3) for (int i = 7; i + 2 < b.size(); i += 3) led[(int) b[i + 1]] = (int) b[i + 2]; }; host.onAsk = [this](const juce::String& w, double v) { asks.add(w + " " + juce::String(v)); }; host.start(); run(0.1); }
	std::map<int, int> led;
	void run(double sec, std::function<void(double, double)> before = {}) {
		L.resize((size_t) n); R.resize((size_t) n);
		for (double t = 0; t < sec - 1e-9; t += n / core.rate()) {
			const double next = now + n * 1000.0 / core.rate();
			if (before) before(now, next);
			now = next; core.process(L.data(), R.data(), n, now);
			aL.insert(aL.end(), L.begin(), L.end()); aR.insert(aR.end(), R.begin(), R.end());
			if (now >= nextTick) { nextTick = now + 20; host.tick(now); }
		}
	}
	double hits() { double s = 0; for (int i = 8; i < 16; i++) s += core.shown[i]; return s; }
	void key(int cc, bool down) { host.send("pad", "", { cc == 0 ? 0 : 0xB0, cc, down ? 127 : 0 }); }
	void pad(int note, bool down) { host.send("pad", "", { 0x90, note, down ? 100 : 0 }); }
};
#include "pad_audit.cpp"
int main(int argc, char** argv)
{
	if (argc > 2 && juce::String(argv[1]) == "--pads") return padAudit(juce::File::getCurrentWorkingDirectory().getChildFile(juce::String::fromUTF8(argv[2])));
	if (argc > 3 && juce::String(argv[1]) == "--render") {                            // --render <folder> <rate>: app.wav from the state in the folder
		const auto d = juce::File::getCurrentWorkingDirectory().getChildFile(juce::String::fromUTF8(argv[2])); Rig r(d); r.core.prepare(juce::String(argv[3]).getDoubleValue()); r.host.engine("refresh"); r.run(0.3); r.host.engine("play"); r.run(10.5);
		std::unique_ptr<juce::OutputStream> o; d.getChildFile("app.wav").deleteFile(); o = d.getChildFile("app.wav").createOutputStream(); auto w = juce::WavAudioFormat().createWriterFor(o, juce::AudioFormatWriterOptions().withSampleRate(r.core.rate()).withNumChannels(2).withBitsPerSample(24)); const float* c[2] = { r.aL.data(), r.aR.data() }; w->writeFromFloatArrays(c, 2, (int) r.aL.size()); return 0;
	}
	const juce::File work = juce::File::getCurrentWorkingDirectory().getChildFile(juce::String::fromUTF8(argv[1]));
	work.deleteRecursively(); work.createDirectory();
	{
		Rig r(work.getChildFile("a")); auto& h = r.host;
		ok(h.errors.isEmpty(), "scripts start", h.errors.joinIntoString(" | "));
		h.engine("control", "Morph", 0); h.engine("bpm", 120); h.engine("play"); r.run(0.05); r.aL.clear();
		ok(r.core.playing, "Play"); r.run(5.9);
		// what the model says must play in the first cycle (48 steps = 6 s at 120)
		const double want = h.evaluate("(()=>{let n=0;const q={mu:0,mut:eng.run('C.Mutate')/100,seed:eng.run('C.Seed'),len:48,grp:0};for(let t=0;t<8;t++)for(let i=0;i<48;i++){Q=q;const s=eng.run(`stepAt(D,${t},${i},0,Q)`);if(s){S_=s;if(eng.run(`plays(S_,${t},${i},0,Q)`))n+=s.v[2]}}return n})()");
		ok(std::abs(r.hits() - want) < 1.5, "hits of the first cycle as in the model", juce::String(r.hits()) + " / " + juce::String(want));
		float pk = 0; for (float x : r.aL) { if (!std::isfinite(x)) pk = 99; pk = std::max(pk, std::abs(x)); } ok(pk > 0.1 && pk <= 1, "sound", "peak " + juce::String(pk, 3));
		h.engine("play"); r.run(2); r.aL.clear(); r.run(1); pk = 0; for (float x : r.aL) pk = std::max(pk, std::abs(x)); ok(!r.core.playing && pk < 0.001, "Stop is silent", juce::String(pk, 6));
		const double h0 = r.hits(); juce::ignoreUnused(h0); r.core.midi(0x90, 36, 127, r.now + 2); r.aL.clear(); r.run(0.2); pk = 0; for (float x : r.aL) pk = std::max(pk, std::abs(x)); ok(pk > 0.1, "MIDI note C1 plays the Kick", juce::String(pk, 3));
		h.engine("hold", 1, 1); r.run(1.5); h.engine("hold", 1, 0); ok(r.hits() - h0 > 6, "Burst with the transport stopped", juce::String(r.hits() - h0) + " hits"); r.run(0.5);
		// files
		h.engine("control", "Steps", 37); h.engine("value", 2, 3, 0.77); h.engine("setmute", 5); h.engine("bpm", 133.5);
		const auto j = work.getChildFile("x.json"), m = work.getChildFile("x.mid"); const auto st = h.evaluate("JSON.stringify(eng.run('pack()'))").toString();
		h.engine("writefile", j.getFullPathName().replaceCharacter('\\', '/')); ok(j.loadFileAsString() == st && st.length() > 500, "Save", juce::String(st.length()));
		h.engine("control", "Steps", 20); h.engine("setmute", 5); h.engine("clearvoice"); h.engine("bpm", 90);
		h.engine("readfile", j.getFullPathName().replaceCharacter('\\', '/')); ok(h.evaluate("JSON.stringify(eng.run('pack()'))").toString() == st, "Open gives back the same state");
		h.engine("midifile", m.getFullPathName().replaceCharacter('\\', '/')); juce::MidiFile mf; { juce::FileInputStream in(m); ok(mf.readFrom(in) && mf.getTrack(0)->getNumEvents() > 20, "Export MIDI", juce::String(m.getSize()) + " bytes"); }
		h.engine("readfile", "nothing.json"); r.run(2); ok(work.getChildFile("a/MorphDrum_last.json").existsAsFile(), "state kept beside");
		ok(h.errors.isEmpty(), "no script errors", h.errors.joinIntoString(" | "));
	}
	{ Rig r(work.getChildFile("a")); ok((double) r.host.peek("C.Steps") == 37 && std::abs((double) r.host.peek("tempo") - 133.5) < 1e-6, "opens as it was left"); }
	if (argc > 2) {
		Rig r(work.getChildFile("max")); const auto f = juce::File(juce::String::fromUTF8(argv[2])); r.host.engine("readfile", f.getFullPathName().replaceCharacter('\\', '/'));
		const auto a = juce::JSON::parse(f), b = juce::JSON::parse(r.host.evaluate("JSON.stringify(eng.run('pack()'))").toString());
		ok(juce::JSON::toString(a["steps"]) == juce::JSON::toString(b["steps"]) && juce::JSON::toString(a["sounds"]) == juce::JSON::toString(b["sounds"]) && juce::JSON::toString(a["ctl"]) == juce::JSON::toString(b["ctl"]), "file of the Max version");
	}
	// ---------- MIDI clock with jitter ----------
	for (double bpm : { 93.5, 140.0, 174.0 }) {
		Rig r(work.getChildFile("c" + juce::String((int) bpm))); juce::Random rnd(7);
		r.host.app("{\"clock\":1,\"ok\":1}"); r.core.push(Core::kExternal, 0, 1);
		double next = r.now + 5, per = 60000 / bpm / 24; int pulses = 0; double startAt = 0;
		const auto feed = [&](double, double b) { while (next < b) { if (pulses == 48) r.core.midi(0xFA, 0, 0, next - 0.5); if (pulses == 48) startAt = next; r.core.midi(0xF8, 0, 0, next + (rnd.nextDouble() * 2 - 1) * 1.0); next += per; pulses++; } };
		r.run(48 * per / 1000 + 0.03, feed);
		ok(r.core.playing && std::abs(r.core.clockBpm - bpm) < 1.5, "clock: Start follows", juce::String(r.core.clockBpm.load(), 2) + " BPM for " + juce::String(bpm));
		double worst = 0; int last = -1, jumps = 0; juce::ignoreUnused(last);
		r.n = 32; for (int k = 0; k < 1500 * 4; k++) { const int was = (int) r.core.shown[0] + 48 * (int) r.core.shown[1]; r.run(32 / 48000.0, feed); const int is = (int) r.core.shown[0] + 48 * (int) r.core.shown[1]; if (is != was) { if (is != was + 1) jumps++; if (k > 1000) worst = std::max(worst, std::abs(r.now - 32 / 48.0 - (startAt + is * 60000 / bpm / 4))); } }
		ok(jumps == 0 && worst < 2, "clock: steps in place", "worst " + juce::String(worst, 2) + " ms with 1 ms of jitter, " + juce::String(jumps) + " jumps");
		// another tempo, then silence, then Stop
		const double p2 = per * 0.8; per = p2; r.n = 256; r.run(3, feed); ok(std::abs(r.core.clockBpm - bpm / 0.8) < 1.5, "clock: another tempo", juce::String(r.core.clockBpm.load(), 2));
		const double p0 = r.core.shown[1] * 48 + r.core.shown[0]; r.run(1); const double p1 = r.core.shown[1] * 48 + r.core.shown[0]; ok(p1 - p0 <= 1 && r.core.clockBpm == 0.0, "clock lost: it waits", juce::String(p1 - p0));
		r.core.midi(0xFC, 0, 0, r.now + 1); r.run(0.05); ok(!r.core.playing, "clock: Stop");
	}
	// ---------- recording ----------
	{
		Rig r(work.getChildFile("r")); juce::TimeSliceThread th("rec"); th.startThread();
		for (int mode = 0; mode < 2; mode++) {
			const auto f = work.getChildFile("rec" + juce::String(mode) + ".wav"); std::unique_ptr<juce::OutputStream> out = f.createOutputStream();
			auto w = juce::WavAudioFormat().createWriterFor(out, juce::AudioFormatWriterOptions().withSampleRate(48000).withNumChannels(2).withBitsPerSample(24));
			auto t = std::make_unique<juce::AudioFormatWriter::ThreadedWriter>(w.release(), th, 1 << 17);
			r.host.engine("bpm", 120); r.core.record(t.get(), mode == 1, mode ? 8 : 0); r.run(1); if (mode) ok(r.core.rec == Core::recWait, "Rec waits for Play");
			r.host.engine("play"); const auto at = r.aL.size(); r.run(0.01); r.run(5); if (!mode) r.core.record(nullptr, false, 0); r.run(0.1); t.reset(); r.host.engine("play"); r.run(1);
			juce::WavAudioFormat wf; std::unique_ptr<juce::AudioFormatReader> rd(wf.createReaderFor(f.createInputStream().release(), true));
			juce::AudioBuffer<float> b(2, (int) rd->lengthInSamples); rd->read(&b, 0, b.getNumSamples(), 0, true, true);
			const size_t from = mode ? at : at - 48128; double e = 0; for (int i = 0; i < b.getNumSamples() && from + (size_t) i < r.aL.size(); i++) e = std::max(e, (double) std::abs(b.getSample(0, i) - r.aL[from + (size_t) i]));
			ok(e < 1e-5 && (mode ? std::abs(b.getNumSamples() - 192000) <= 1 : b.getNumSamples() > 280000) && r.core.recLost == 0, mode ? "Rec with Play, 2 bars" : "Rec by hand", juce::String(b.getNumSamples()) + " samples, difference " + juce::String(e, 8));
		}
	}
	// ---------- Launchpad (as MIDI bytes) ----------
	{
		Rig r(work.getChildFile("l")); auto& h = r.host; h.engine("control", "Launchpad", 1); r.run(0.2);
		ok(r.led.size() > 70 && r.led[95] == 13 && r.led[96] == 13, "Launchpad lights", juce::String((int) r.led.size()));
		r.key(96, true); r.run(0.1); r.key(96, false); r.run(0.1); ok((double) h.peek("C.Steps") == 49, "Steps +"); r.key(95, true); r.run(1); r.key(95, false); r.run(0.1); ok((double) h.peek("C.Steps") < 46, "Steps - held goes on", h.peek("C.Steps").toString()); r.run(1.2);
		r.key(91, true); r.key(91, false); r.run(0.1); ok(r.core.playing, "Launchpad Play"); r.pad(14, true); r.run(0.1); ok(std::abs((double) h.peek("C.Morph") - 42.9) < 0.1, "Morph on the last row", h.peek("C.Morph").toString());
		// a yellow key held and a pad = the length, with the times of a hand, in both layouts
		for (int lay = 0; lay < 2; lay++) {
			for (int k : { 69, 95, 96 }) {
				if (lay && k == 69) continue;                                          // layout B has Back there
				h.engine("control", "Steps", 48); r.run(1.5);
				r.key(k, true); r.run(0.7); r.pad(65, true); r.run(0.12); r.pad(65, false); r.run(0.6); const int held = (int) h.peek("C.Steps"); r.key(k, false); r.run(1.5);
				ok(held == 21 && (int) h.peek("C.Steps") == 21, "yellow key held + pad 21", juce::String(k) + " layout " + (lay ? "B" : "A") + ": " + juce::String(held) + ", then " + h.peek("C.Steps").toString());
			}
			r.key(89, true); r.key(89, false); r.run(0.1);
		}
		// what the Launchpad shows after each press: the answer of the engine must reach its script at once
		{
			const auto tap = [&](int n, bool key) { key ? r.key(n, true) : r.pad(n, true); r.run(0.1); key ? r.key(n, false) : r.pad(n, false); r.run(0.1); };
			const auto grid = [&] { juce::String g; for (int y = 8; y > 0; y--) for (int x = 1; x < 9; x++) g << r.led[y * 10 + x] << " "; return g; };
			const auto length = [&](int n) { for (int i = 0; i < 64; i++) if (r.led[(8 - i / 8) * 10 + i % 8 + 1] != (i < n - 1 ? 21 : i == n - 1 ? 3 : 0)) return false; return true; };
			const auto at = [](int i) { return (8 - i / 8) * 10 + i % 8 + 1; };
			if (r.core.playing) tap(91, true);
			h.engine("control", "Morph", 0); h.engine("control", "Mutate", 0); h.engine("control", "Edit", 0); h.engine("control", "Steps", 48); r.run(1.2);
			int bad1 = 0, bad2 = 0, bad3 = 0;
			for (int i = 0; i < 64; i++) { r.key(69, true); r.run(0.06); r.pad(at(i), true); r.run(0.06); r.pad(at(i), false); if (!length(i + 1) || (int) h.peek("C.Steps") != i + 1) bad1++; r.key(69, false); r.run(0.06); if (length(i + 1) && i > 2) bad2++; }
			ok(!bad1 && !bad2, "Length held: 64 pads, number and lights", juce::String(bad1) + " " + juce::String(bad2));
			for (int k : { 95, 96 }) { r.key(k, true); r.run(0.6); for (int i : { 5, 40, 12 }) { r.pad(at(i), true); r.run(0.1); r.pad(at(i), false); r.run(1.2); if (!length(i + 1) || (int) h.peek("C.Steps") != i + 1) bad3++; } r.key(k, false); r.run(0.1); }
			ok(!bad3, "Steps - and + held: pads one after the other, number and lights", juce::String(bad3));
			h.engine("control", "Steps", 64); r.run(1.2); const auto p1 = grid(); tap(69, true); const auto p2 = grid(); const int l2 = r.led[69]; tap(69, true); ok(p1 != p2 && l2 == 45 && grid() == p1, "Length short: second page and back");
			h.engine("control", "Steps", 48); r.run(0.2);
			int b = 0; for (int t = 0; t < 8; t++) { tap(21 + t, false); for (int q = 0; q < 8; q++) b += r.led[21 + q] != (q == t ? 9 : 11); } ok(!b, "row 7 chooses the voice", juce::String(b));
			b = 0; for (int i = 0; i < 48; i++) { const int was = r.led[at(i)]; tap(at(i), false); const int now = r.led[at(i)]; b += (was == 49) == (now == 49); tap(at(i), false); b += r.led[at(i)] != was; } ok(!b, "48 steps on and off in A", juce::String(b));
			b = 0; for (int c : { 21, 3, 49 }) { tap(79, true); b += r.led[79] != c; } ok(!b, "A / B / Live");
			tap(59, true); b = 0; for (int t = 0; t < 8; t++) { const int was = r.led[21 + t]; tap(21 + t, false); b += r.led[21 + t] == was; tap(21 + t, false); b += r.led[21 + t] != was; } ok(!b, "row 7 as mutes"); tap(59, true);
			tap(49, true); b = 0; for (int t = 0; t < 8; t++) { r.pad(21 + t, true); r.run(0.1); b += r.led[21 + t] != 3; r.pad(21 + t, false); r.run(0.1); b += r.led[21 + t] != 5; } ok(!b, "row 7 as bursts"); tap(49, true);
			tap(29, true); const int run = r.led[29]; tap(29, true); ok(run == 21 && r.led[29] == 1, "Run / Hold");
			tap(89, true); ok(r.led[89] == 9, "layout B");
			b = 0; for (int i = 0; i < 16; i++) { tap(at(i), false); b += r.led[at(i)] != 3; } ok(!b, "Morph in 16 places", juce::String(b));
			b = 0; for (int t = 0; t < 8; t++) { r.pad(31 + t, true); r.run(0.1); b += r.led[31 + t] != 3; r.pad(31 + t, false); r.run(0.1); b += r.led[31 + t] != 9; tap(41 + t, false); b += r.led[41 + t] != 7; tap(41 + t, false); b += r.led[41 + t] != 21; } ok(!b, "mutes and bursts", juce::String(b));
			b = 0; for (int i = 48; i < 64; i++) { tap(19, true); b += r.led[19] != 5; tap(at(i), false); b += r.led[at(i)] != 3 || r.led[19] != 1; } ok(!b, "16 snapshots saved", juce::String(b));
			tap(61, false); tap(at(48), false); ok(r.led[at(48)] == 3 && r.led[at(63)] == 45, "snapshot recalled");
			tap(69, true); const int back = r.led[69]; tap(79, true); const int hold = r.led[79]; tap(49, true); ok(back == 49 && hold == 3 && r.led[49] == 1, "Back, Hold, Accel");
			tap(49, true); tap(89, true); ok(r.led[89] == 45, "layout A again");
		}
		h.send("pad", "release"); ok(true, "release"); ok(h.errors.isEmpty(), "no script errors", h.errors.joinIntoString(" | "));
	}
	// ---------- Roto-Control (as MIDI bytes) ----------
	{
		Rig r(work.getChildFile("o")); auto& h = r.host; std::map<int, int> to; int sent = 0; h.onRoto = [&](int st, int n, int v) { to[(st & 15) * 128 + n] = v; sent++; };
		const auto cc = [&](int page, int n, int v) { h.send("roto", "in", { 0xB0 | (11 - page), n, v }); };
		const auto at = [&](int page, int n) { const auto i = to.find((11 - page) * 128 + n); return i == to.end() ? -1 : i->second; };
		const auto num = [&](const char* s) { return (double) h.peek(s); };
		r.run(0.2); cc(0, 70, 100); ok(sent == 0 && num("S[0][0]") == 33, "Roto-Control off: nothing goes in or out");
		h.send("roto", "on"); r.run(0.2); ok(sent == 32 && at(0, 80) == 127 && at(0, 81) == 0 && at(1, 80) == 127, "16 knobs and 16 lights at the start", juce::String(sent));
		sent = 0; r.run(1); ok(sent == 0, "then silence", juce::String(sent));
		const auto names = h.evaluate("JSON.stringify(ROTO_PAGES)");
		int b1 = 0, b2 = 0, b3 = 0;
		for (int p = 0; p < 2; p++) for (int k = 0; k < 8; k++) {
			const juce::String n = h.evaluate("ROTO_PAGES[" + juce::String(p) + "][" + juce::String(k) + "]").toString(); const bool all = p == 1 && k > 3;
			const juce::String what = all ? "C." + n : "S[sel][SND.indexOf('" + n + "')]", lo = all ? "CTL." + n + "[0]" : "SNDT[SND.indexOf('" + n + "')][1]", hi = all ? "CTL." + n + "[1]" : "SNDT[SND.indexOf('" + n + "')][2]";
			cc(p, 70 + k, 1); cc(p, 70 + k, 0); b1 += std::abs((double) h.peek(what) - (double) h.peek(lo)) > 1e-9; cc(p, 70 + k, 127); b1 += std::abs((double) h.peek(what) - (double) h.peek(hi)) > 1e-9;
			double last = -1e9; for (int v = 0; v < 128; v++) { cc(p, 70 + k, v); const double x = h.peek(what); b2 += x < last; last = x; }
			// left alone, a motor may only settle on the nearest value
			to.clear(); cc(p, 70 + k, 90); r.run(0.6); b3 += at(p, 70 + k) >= 0 && std::abs(at(p, 70 + k) - 90) > 1;
		}
		ok(!b1 && !b2 && !b3, "16 knobs from end to end", juce::String(b1) + " " + juce::String(b2) + " " + juce::String(b3));
		cc(0, 71, 64); cc(1, 72, 64); ok(num("S[0][1]") == 0 && num("S[0][10]") == 0, "the centre of Sweep and Pan is 0");
		r.run(0.6); sent = 0; cc(0, 70, 50); r.run(0.2); ok(sent == 0, "a knob in the hand is left alone");
		r.run(0.6); h.engine("dial", "Pitch", 61.3); r.run(0.2); const int pitch = at(0, 70); cc(0, 70, pitch); ok(std::abs(num("S[0][0]") - 61.3) < 1e-9, "the motor that arrives does not round the value of the mouse", juce::String(num("S[0][0]")));
		cc(1, 83, 127); cc(1, 83, 0); r.run(0.1); ok(num("sel") == 3 && at(0, 83) == 127 && at(0, 80) == 0 && at(1, 83) == 127 && at(0, 70) == (int) h.evaluate("ROTO.place('Pitch',eng.run('S[3][0]'))"), "a button chooses the voice, the knobs follow");
		h.engine("select", 6); r.run(0.1); ok(at(0, 86) == 127 && at(0, 83) == 0, "voice chosen in the window: the light follows");
		h.engine("arming", 1); h.engine("snap", 0); const int before = at(0, 73); h.engine("dial", "Decay", 3000); h.engine("control", "Morph", 100); r.run(0.2); const int moved = at(0, 73), morph = at(1, 74); h.engine("snap", 0); r.run(0.2);
		ok(moved != before && at(0, 73) == before && morph == 127 && at(1, 74) != 127, "a snapshot moves the knobs back");
		sent = 0; h.send("roto", "in", { 0xBF, 70, 5 }); h.send("roto", "in", { 0x90, 70, 5 }); r.run(0.1); ok(num("sel") == 6 && sent == 0, "other channels are ignored");
		h.send("roto", "off"); ok(at(0, 86) == 0 && at(1, 86) == 0, "off: lights out"); ok(h.errors.isEmpty(), "no script errors", h.errors.joinIntoString(" | "));
	}
	// ---------- weight ----------
	{
		Rig r(work.getChildFile("w")); r.host.engine("play"); r.run(0.2); const double t0 = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 1875; i++) { r.now += 256 / 48.0; r.core.process(r.L.data(), r.R.data(), 256, r.now); } const double t1 = juce::Time::getMillisecondCounterHiRes();
		ok((t1 - t0) / 100 < 25, "audio", juce::String((t1 - t0) / 100, 2) + " % of one core at 48 kHz");
		r.run(0.2); const double t2 = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 100; i++) { r.now += 20; r.host.send("eng", "dirty"); r.host.tick(r.now); } const double t3 = juce::Time::getMillisecondCounterHiRes(); ok((t3 - t2) / 100 < 15, "scripts, everything drawn again", juce::String((t3 - t2) / 100, 2) + " ms");
	}
	for (double sr : { 48000.0, 96000.0 }) for (int play = 0; play < 2; play++) {
		Rig r(work.getChildFile("w2")); r.core.prepare(sr); if (play) r.host.engine("play"); r.run(3); const auto T = [] { return juce::Time::getMillisecondCounterHiRes(); };
		double a = 0, b = 0; for (int i = 0; i < 500; i++) { const double t = T(); for (int k = 0; k < 4; k++) { r.now += 5; r.core.process(r.L.data(), r.R.data(), 240, r.now); } const double u = T(); r.host.tick(r.now); a += u - t; b += T() - u; }
		printf("    %s at %g: audio %.1f %%, scripts %.1f %%\n", play ? "playing" : "at rest", sr, a / 100, b / 100);
	}
	printf("%s\n", bad ? "SOMETHING FAILED" : "all ok"); return bad;
}
