// The sound of MorphDrum: sequencer, eight voices and room (translated from the gen~ code of the Max version),
// with the transport that in Max is [transport]: internal tempo or MIDI clock. No devices, no window here.
#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include "../dsp/Seq.h"
#include "../dsp/Voice.h"
#include "../dsp/Space.h"

// ---------- MIDI clock: 24 pulses a beat, late or early by a few ms, become a steady position (delay-locked loop) ----------
struct ClockIn
{
	double tf = 0, per = 60000.0 / 120 / 24, raw = -1e9; long long n = -1; int warm = 0, off = 0;
	bool alive(double t) const noexcept { return t - raw < 500; }
	double bpm() const noexcept { return 60000.0 / 24 / per; }
	double beats(double t) const noexcept { return ((double) n + gen::clamp((t - tf) / per, -1, 1.5)) / 24; }
	bool stalled(double t) const noexcept { return (t - tf) / per > 1.5; }
	void pulse(double t) noexcept
	{
		n++;
		if (t - raw > 500) { tf = t; warm = 0; off = 0; raw = t; return; }          // the first one, or after a silence
		if (warm == 0) { per = gen::clamp(t - raw, 6, 130); tf = t; warm = 1; raw = t; return; }
		raw = t;
		const double e = t - (tf + per);
		off = std::abs(e) > 0.35 * per ? off + 1 : 0;
		if (off > 2) { warm = 1; off = 0; }                                           // another tempo: learn it again
		const double w = std::max(0.07, 1.0 / (warm + 1));
		warm++;
		tf += per + std::min(1.0, 1.414 * w) * e;
		per = gen::clamp(per + w * w * e, 6, 130);
	}
};

class Core
{
public:
	enum Kind { kSeq, kVoice, kRoom, kDat, kPar, kTempo, kRewind, kPlay, kExternal, kFollow, kTone };
	enum Rec { recOff, recWait, recOn, recDone };
	static constexpr int NT = 8, NDAT = 16384;

	Core() : fifo(1 << 17), cmds(1 << 17), dat(NDAT, 0.0f), par(32, 0.0f), st(128, 0.0f)
	{
		seq.bind_dat({ dat.data(), NDAT, 1 }); seq.bind_par({ par.data(), 32, 1 }); seq.bind_st({ st.data(), 128, 1 });
		for (int t = 0; t < NT; t++) { voice[t].bind_st({ st.data(), 128, 1 }); voice[t].set(Voice::p_trk, t); voice[t].set(Voice::p_typ, t); voice[t].seedNoise(77u + (juce::uint32) t); }
		for (auto& a : shown) a = 0.0f;
		prepare(48000);
	}

	// ---------- from the message thread ----------
	void push(int kind, int idx, double v)
	{
		const auto w = fifo.write(1);
		if (w.blockSize1 > 0) cmds[(size_t) w.startIndex1] = { kind, idx, v };
		else if (w.blockSize2 > 0) cmds[(size_t) w.startIndex2] = { kind, idx, v };
		else lost++;
	}
	static int seqParam(const juce::String& s) { static const char* n[] = { "bt","play","bar","spb","len","mset","run","bars","ping","mmd","mut","mev","slk","seed","bra","brb","bac","ga","gb","gc","gd","lon","ls","ll" }; return find(n, s); }
	static int voiceParam(const juce::String& s) { static const char* n[] = { "trk","typ","pit","swp","tim","dec","fm","rto","nzz","cut","gat","drv","pan","wid","lev","mgat","hit" }; return find(n, s); }
	static int roomParam(const juce::String& s) { static const char* n[] = { "rom","siz","rgt","wid","olv" }; return find(n, s); }

	// ---------- from the MIDI threads. t: milliseconds of Time::getMillisecondCounterHiRes ----------
	void midi(int status, int a, int b, double t)
	{
		const juce::SpinLock::ScopedLockType l(midiLock);
		const auto w = midiFifo.write(1);
		if (w.blockSize1 > 0) midiEv[(size_t) w.startIndex1] = { status, a, b, t };
		else if (w.blockSize2 > 0) midiEv[(size_t) w.startIndex2] = { status, a, b, t };
	}

	// ---------- recording: the writer belongs to the message thread, which takes it back when rec is recDone or recOff ----------
	void record(juce::AudioFormatWriter::ThreadedWriter* w, bool withPlay, double beats)
	{
		const juce::SpinLock::ScopedLockType l(lock);
		writer = w; recWithPlay = withPlay; recLimit = beats; recBeats = 0; recSamples = 0; recLost = 0;
		rec = w == nullptr ? recOff : withPlay && !playing ? recWait : recOn;
	}

	void prepare(double rate)
	{
		const juce::SpinLock::ScopedLockType l(lock);
		sr = rate;
		drain();
		seq.prepare(sr); room.prepare(sr);
		for (auto& v : voice) { v.set(Voice::p_hit, 0); v.prepare(sr); }
	}

	// one block; now = the time at which it is asked for. What arrived during the last block is played in this one, at its place
	void process(float* L, float* R, int n, double now)
	{
		const juce::ScopedNoDenormals nd;
		const juce::SpinLock::ScopedLockType l(lock);
		drain();
		const double ms = 1000.0 / sr, t0 = now - n * ms;
		int ne = 0, e = 0;
		Ev ev[256];
		{
			const auto r = midiFifo.read(std::min(256, midiFifo.getNumReady()));
			r.forEach([&](int i) { ev[ne++] = midiEv[(size_t) i]; });
		}
		int a = rec == recOn ? 0 : -1, b = n;
		float pl = 0, pr = 0;
		for (int i = 0; i < n; i++) {
			const double t = t0 + i * ms;
			while (e < ne && (ev[e].t <= t || i == n - 1)) event(ev[e++]);
			// where the song is
			double inc = tempo / 60 / sr;
			if (external) {
				const bool ok = clock.alive(t);
				inc = ok ? clock.bpm() / 60 / sr : 0;
				if (playing) {
					if (!ok || clock.stalled(t)) inc = 0;
					else {
						const double err = clock.beats(t) - pos;
						if (std::abs(err) > 0.5) { pos = std::max(0.0, pos + err); }
						else inc = gen::clamp(inc + err / (0.05 * sr), 0.2 * inc, 3 * inc);
					}
				}
			}
			if (playing && rec == recWait) { rec = recOn; a = i; }
			const double at = playing ? pos : idle;
			double in[1] = { at - std::floor(at) }, o[10], s[2] = { 0, 0 }, q[2];
			seq.set(Seq::p_bt, at); seq.set(Seq::p_play, playing ? 1 : 0);
			seq.tick(in, o);
			for (int v = 0; v < NT; v++) { double g[1] = { o[v] }; voice[v].tick(g, q); s[0] += q[0]; s[1] += q[1]; }
			room.tick(s, q);
			L[i] = (float) q[0]; R[i] = (float) q[1];
			pl = std::max(pl, std::abs(L[i])); pr = std::max(pr, std::abs(R[i]));
			if (playing) pos += inc; else idle += tempo / 60 / sr;
			if (rec == recOn && b == n) {
				recBeats += external ? inc : tempo / 60 / sr;
				if ((recLimit > 0 && recBeats >= recLimit - 1e-9) || (recWithPlay && !playing)) { b = i + 1; rec = recDone; }
			}
		}
		if (a >= 0 && writer != nullptr) {
			const float* ch[2] = { L + a, R + a };
			if (!writer->write(ch, b - a)) recLost++;
			recSamples += b - a;
		}
		if (tone > 0) for (int i = 0; i < n && tone > 0; i++, tone--) {                // the test tone is heard, not recorded
			const float x = (float) (0.2 * std::sin(tone * 440.0 * juce::MathConstants<double>::twoPi / sr) * std::min(1.0, std::min((double) tone, toneLen - tone) / (0.01 * sr)));
			L[i] += x; R[i] += x; pl = std::max(pl, std::abs(L[i])); pr = std::max(pr, std::abs(R[i]));
		}
		for (int i = playing ? 0 : 2; i < 16; i++) shown[i].store(st[(size_t) i], std::memory_order_relaxed);
		if (pl > peak[0]) peak[0] = pl;
		if (pr > peak[1]) peak[1] = pr;
		clockBpm = external && clock.alive(now) ? clock.bpm() : 0.0;
	}

	double rate() const noexcept { return sr; }
	std::atomic<float> shown[16];
	std::atomic<float> peak[2] { 0.0f, 0.0f };
	std::atomic<double> clockBpm { 0.0 };          // 0 = no clock
	std::atomic<bool> playing { false };
	std::atomic<int> rec { recOff }, recLost { 0 }, lost { 0 };
	std::atomic<juce::int64> recSamples { 0 };

private:
	struct Cmd { int kind, idx; double v; };
	struct Ev { int s, a, b; double t; };
	template <int N> static int find(const char* const (&n)[N], const juce::String& s) { for (int i = 0; i < N; i++) if (s == n[i]) return i; return -1; }

	void drain()
	{
		const auto r = fifo.read(fifo.getNumReady());
		r.forEach([&](int i) {
			const Cmd& c = cmds[(size_t) i];
			switch (c.kind) {
				case kSeq: seq.set(c.idx, c.v); break;
				case kVoice: if (c.idx >= 0 && (c.idx >> 5) < NT) voice[c.idx >> 5].set(c.idx & 31, c.v); break;
				case kRoom: room.set(c.idx, c.v); break;
				case kDat: if (c.idx >= 0 && c.idx < NDAT) dat[(size_t) c.idx] = (float) c.v; break;
				case kPar: if (c.idx >= 0 && c.idx < 32) par[(size_t) c.idx] = (float) c.v; break;
				case kTempo: tempo = gen::clamp(c.v, 20, 300); break;
				case kRewind: pos = 0; break;
				case kPlay:
					if (c.v < 0.5) { playing = false; pending = false; }
					else if (external) pending = true;                                 // from the next pulse
					else playing = true;
					break;
				case kExternal: if (external != (c.v > 0.5)) { external = c.v > 0.5; if (external && playing) { playing = false; pending = true; } } break;
				case kFollow: follow = c.v > 0.5; break;
				case kTone: toneLen = 0.8 * sr; tone = (int) toneLen; break;
			}
		});
	}
	void event(const Ev& e) noexcept
	{
		if (e.s == 0x90) {                                                              // C1 to G1: the eight voices, at once
			const int t = e.a - 36;
			if (t >= 0 && t < NT && e.b > 0) { hits = hits % 1000 + 1; voice[t].set(Voice::p_hit, hits * 2 + std::min(0.999, e.b / 127.0)); }
		} else if (e.s == 0xF8) {
			clock.pulse(e.t);
			if (external && pending) { pending = false; clock.n = 0; pos = 0; playing = true; }
			else if (external && resume) { resume = false; pos = std::max(0.0, (double) clock.n / 24); playing = true; }
		} else if (external && follow) {
			if (e.s == 0xFA) { pending = true; resume = false; }
			else if (e.s == 0xFB) resume = true;
			else if (e.s == 0xFC) { playing = false; pending = resume = false; }
			else if (e.s == 0xF2) clock.n = 6LL * (e.a | e.b << 7) - 1;               // song position, in sixteenths
		}
	}

	juce::SpinLock lock, midiLock;
	juce::AbstractFifo fifo, midiFifo { 1024 };
	std::vector<Cmd> cmds;
	std::vector<Ev> midiEv { std::vector<Ev>(1024) };
	std::vector<float> dat, par, st;
	Seq seq; Voice voice[NT]; Space room; ClockIn clock;
	double sr = 48000, tempo = 120, pos = 0, idle = 0, toneLen = 1;
	bool external = false, follow = true, pending = false, resume = false;
	int hits = 0, tone = 0;
	juce::AudioFormatWriter::ThreadedWriter* writer = nullptr;
	bool recWithPlay = false; double recLimit = 0, recBeats = 0;
};
