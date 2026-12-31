// Sound card, MIDI ports and recording. The song goes on without a sound card: a thread takes its place.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Core.h"

class Audio : private juce::AudioIODeviceCallback, private juce::MidiInputCallback, private juce::Thread, private juce::ChangeListener
{
public:
	juce::AudioDeviceManager dm;
	std::function<void()> onChange;                                                    // the sound card or its settings changed
	std::function<void(const juce::Array<juce::var>&)> onPad;                          // bytes from the Launchpad, on the message thread
	std::function<void(const juce::Array<juce::var>&)> onRoto;                         // bytes from the Roto-Control, on the message thread

	Audio(Core& c, juce::PropertiesFile& p) : juce::Thread("MorphDrum without a sound card"), core(c), prefs(p)
	{
		writing.startThread();
		startThread(juce::Thread::Priority::high);
		dm.addAudioCallback(this);
		dm.addChangeListener(this);
	}
	~Audio() override
	{
		stopRecording(); closeMidi();
		dm.removeChangeListener(this);
		dm.removeAudioCallback(this);
		dm.closeAudioDevice();
		stopThread(2000);
		writing.stopThread(2000);
	}

	// ---------- sound card ----------
	// as it was the last time; a card that does not answer is not replaced with another one in silence
	void open()
	{
		const auto xml = prefs.getXmlValue("audio");
		off = false;
		wanted = xml != nullptr ? xml->getStringAttribute("audioOutputDeviceName", xml->getStringAttribute("audioDeviceName")) : juce::String();
		error = dm.initialise(0, 2, xml.get(), xml == nullptr);
		if (error.isEmpty() && dm.getCurrentAudioDevice() == nullptr) error = "no device";
		changed();
	}
	void setType(const juce::String& t)
	{
		off = false; error.clear();
		dm.setCurrentAudioDeviceType(t, true);
		if (auto* ty = dm.getCurrentDeviceTypeObject()) {
			ty->scanForDevices();
			const auto l = ty->getDeviceNames(false);
			if (l.isEmpty()) { wanted = t; error = "no device of this kind"; dm.closeAudioDevice(); changed(); return; }
			if (dm.getCurrentAudioDevice() == nullptr || !l.contains(dm.getAudioDeviceSetup().outputDeviceName)) {
				// the usual one first; several ASIO drivers can be installed without their card, so the others are tried too
				auto order = l; order.move(std::max(0, ty->getDefaultDeviceIndex(false)), 0);
				const auto tell = onChange; onChange = nullptr;
				juce::String first, why;
				for (auto& n : order) { setDevice(n); if (ok()) break; if (first.isEmpty()) { first = n; why = error; } }
				if (!ok()) { wanted = first; error = why; }
				onChange = tell; changed();
				return;
			}
		}
		keep();
	}
	void setDevice(const juce::String& n)
	{
		auto s = dm.getAudioDeviceSetup();
		s.outputDeviceName = n; s.inputDeviceName = {}; s.useDefaultInputChannels = false; s.inputChannels.clear(); s.useDefaultOutputChannels = true;
		apply(s, n);
	}
	void setPair(int first) { auto s = dm.getAudioDeviceSetup(); s.useDefaultOutputChannels = false; s.outputChannels.clear(); s.outputChannels.setRange(first, 2, true); apply(s, s.outputDeviceName); }
	void setRate(double r) { auto s = dm.getAudioDeviceSetup(); s.sampleRate = r; apply(s, s.outputDeviceName); }
	void setBuffer(int n) { auto s = dm.getAudioDeviceSetup(); s.bufferSize = n; apply(s, s.outputDeviceName); }
	void setOn(bool on)
	{
		if (!on) { off = true; error.clear(); dm.closeAudioDevice(); changed(); return; }
		if (ok()) return;
		if (off && error.isEmpty()) { off = false; dm.restartLastAudioDevice(); if (dm.getCurrentAudioDevice() != nullptr) { changed(); return; } }
		retry();
	}
	void retry()
	{
		off = false;
		if (auto* ty = dm.getCurrentDeviceTypeObject()) ty->scanForDevices();
		if (wanted.isNotEmpty() && dm.getCurrentDeviceTypeObject() != nullptr && dm.getCurrentDeviceTypeObject()->getDeviceNames(false).contains(wanted)) setDevice(wanted);
		else open();
	}
	bool ok() const { auto* d = dm.getCurrentAudioDevice(); return d != nullptr && d->isPlaying() && error.isEmpty(); }
	juce::String chosen() const { return wanted; }
	bool isOff() const { return off; }
	// empty when all is well
	juce::String problem() const
	{
		if (off || ok()) return {};
		const auto n = wanted.isNotEmpty() ? wanted : juce::String("The sound card");
		auto* ty = const_cast<juce::AudioDeviceManager&>(dm).getCurrentDeviceTypeObject();
		if (error == "no device of this kind") return "There is no device for the driver " + n + ".";
		if (ty != nullptr && wanted.isNotEmpty() && !ty->getDeviceNames(false).contains(wanted)) return n + " is not connected. The pattern goes on without sound.";
		return n + " does not start: it may be in use by another program. Close it there, or choose another driver." + (error.isNotEmpty() && error != "no device" ? " (" + error.trim() + ")" : juce::String());
	}
	void tone() { core.push(Core::kTone, 0, 1); }

	// ---------- MIDI: notes and clock can come from the same port, so the ports are opened once ----------
	static bool forNotes(const juce::String& n) { return !n.containsIgnoreCase("LPMini") && !n.containsIgnoreCase("Launchpad") && !n.contains("MIDIIN2") && !n.containsIgnoreCase("Roto"); }
	static juce::Array<juce::MidiDeviceInfo> inputs() { juce::Array<juce::MidiDeviceInfo> a; for (auto& d : juce::MidiInput::getAvailableDevices()) if (forNotes(d.name)) a.add(d); return a; }
	void setMidi(const juce::String& notes, const juce::String& clock, bool again)               // names; empty = off
	{
		if (!again && notes == noteName && clock == clockName) return;
		ports.clear();
		{ const juce::ScopedLock l(names); noteName = notes; clockName = clock; noteId.clear(); clockId.clear(); }
		juce::StringArray done;
		for (auto& d : juce::MidiInput::getAvailableDevices()) if (d.name.isNotEmpty() && (d.name == notes || d.name == clock) && !done.contains(d.name)) {
			{ const juce::ScopedLock l(names); if (d.name == notes) noteId = d.identifier; if (d.name == clock) clockId = d.identifier; }
			if (auto p = juce::MidiInput::openDevice(d.identifier, this)) { done.add(d.name); p->start(); ports.push_back(std::move(p)); }
		}
	}
	bool midiOpen(const juce::String& n) const { for (auto& p : ports) if (p->getName() == n) return true; return false; }

	// ---------- Launchpad Mini MK3: its second port, as in the Max version ----------
	bool padOpen() const { return padIn != nullptr && padOut != nullptr; }
	// true when it has just been found
	bool findPad(bool want)
	{
		if (!want) { padIn.reset(); padOut.reset(); return false; }
		const auto is = [](const juce::String& n) { return n.containsIgnoreCase("LPMini") || n.containsIgnoreCase("Launchpad Mini"); };
		// the pads speak on the second port (MIDIIN2 / MIDIOUT2 on Windows); the first is for the DAWs: it takes the lights but sends no pads
		const auto rank = [](const juce::String& n) { return n.contains("MIDIIN2") || n.contains("MIDIOUT2") ? 2 : n.containsIgnoreCase("DAW") ? 0 : 1; };
		const auto pick = [&](const juce::Array<juce::MidiDeviceInfo>& l) { juce::MidiDeviceInfo best; int r = -1; for (auto& d : l) if (is(d.name) && rank(d.name) > r) { r = rank(d.name); best = d; } return best; };
		const auto i = pick(juce::MidiInput::getAvailableDevices()), o = pick(juce::MidiOutput::getAvailableDevices());
		if (i.identifier.isEmpty() || o.identifier.isEmpty()) { padIn.reset(); padOut.reset(); return false; }
		if (padOpen() && padIn->getIdentifier() == i.identifier) return false;
		padIn.reset(); padOut.reset();
		{ const juce::ScopedLock l(names); padId = i.identifier; }
		padOut = juce::MidiOutput::openDevice(o.identifier);
		padIn = juce::MidiInput::openDevice(i.identifier, this);
		if (!padOpen()) { padBusy = true; padIn.reset(); padOut.reset(); return false; }
		padBusy = false; padIn->start();
		return true;
	}
	void lights(const juce::Array<juce::var>& l)
	{
		if (padOut == nullptr || l.size() < 3) return;
		juce::MemoryBlock b;
		for (auto& v : l) { const auto c = (juce::uint8) (int) v; b.append(&c, 1); }
		padOut->sendMessageNow(juce::MidiMessage(b.getData(), (int) b.getSize()));
	}
	bool padBusy = false;

	// ---------- Roto-Control ----------
	bool rotoOpen() const { return rotoIn != nullptr && rotoOut != nullptr; }
	bool findRoto(bool want)                                                           // true when it has just been found
	{
		if (!want) { rotoIn.reset(); rotoOut.reset(); rotoBusy = false; return false; }
		const auto pick = [](const juce::Array<juce::MidiDeviceInfo>& l) { for (auto& d : l) if (d.name.containsIgnoreCase("Roto")) return d; return juce::MidiDeviceInfo(); };
		const auto i = pick(juce::MidiInput::getAvailableDevices()), o = pick(juce::MidiOutput::getAvailableDevices());
		if (i.identifier.isEmpty() || o.identifier.isEmpty()) { rotoIn.reset(); rotoOut.reset(); rotoBusy = false; return false; }
		if (rotoOpen() && rotoIn->getIdentifier() == i.identifier) return false;
		rotoIn.reset(); rotoOut.reset();
		{ const juce::ScopedLock l(names); rotoId = i.identifier; }
		rotoOut = juce::MidiOutput::openDevice(o.identifier);
		rotoIn = juce::MidiInput::openDevice(i.identifier, this);
		rotoBusy = !rotoOpen();
		if (rotoBusy) { rotoIn.reset(); rotoOut.reset(); return false; }
		rotoIn->start();
		return true;
	}
	void toRoto(int st, int n, int v) { if (rotoOut != nullptr) rotoOut->sendMessageNow(juce::MidiMessage(st, n, v)); }
	bool rotoBusy = false;
	void closeMidi() { ports.clear(); padIn.reset(); padOut.reset(); rotoIn.reset(); rotoOut.reset(); }

	// ---------- recording ----------
	juce::File recFolder() const { const auto s = prefs.getValue("recFolder"); return s.isNotEmpty() ? juce::File(s) : juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("MorphDrum"); }
	juce::String startRecording()                                                      // empty = it goes, otherwise why not
	{
		stopRecording();
		const auto dir = recFolder();
		if (!dir.createDirectory()) return "cannot write in " + dir.getFullPathName();
		int n = 1;
		do recFile = dir.getChildFile("MorphDrum_" + juce::String(n++).paddedLeft('0', 2) + ".wav"); while (recFile.exists());
		const int bits = juce::jlimit(16, 32, prefs.getIntValue("recBits", 24));
		std::unique_ptr<juce::OutputStream> out = recFile.createOutputStream();
		if (out == nullptr) return "cannot write in " + dir.getFullPathName();
		auto w = juce::WavAudioFormat().createWriterFor(out, juce::AudioFormatWriterOptions().withSampleRate(core.rate()).withNumChannels(2).withBitsPerSample(bits)
			.withSampleFormat(bits == 32 ? juce::AudioFormatWriterOptions::SampleFormat::floatingPoint : juce::AudioFormatWriterOptions::SampleFormat::integral));
		if (w == nullptr) return "cannot write this kind of file";
		writer = std::make_unique<juce::AudioFormatWriter::ThreadedWriter>(w.release(), writing, 1 << 18);
		core.record(writer.get(), prefs.getBoolValue("recWithPlay", false), 4.0 * prefs.getIntValue("recBars", 0));
		return {};
	}
	juce::File stopRecording()                                                         // the file just written, if there is something in it
	{
		if (writer == nullptr) return {};
		core.record(nullptr, false, 0);
		writer.reset();
		const auto f = recFile;
		if (f.getSize() < 200) { f.deleteFile(); return {}; }
		return f;
	}

private:
	void apply(juce::AudioDeviceManager::AudioDeviceSetup s, const juce::String& n)
	{
		off = false; wanted = n;
		error = dm.setAudioDeviceSetup(s, true);
		if (error.isEmpty() && dm.getCurrentAudioDevice() == nullptr) error = "no device";
		keep();
	}
	void keep() { if (ok()) { wanted = dm.getAudioDeviceSetup().outputDeviceName; if (const auto x = dm.createStateXml()) prefs.setValue("audio", x.get()); } changed(); }
	void changed() { if (onChange) onChange(); }
	void changeListenerCallback(juce::ChangeBroadcaster*) override { changed(); }

	void audioDeviceAboutToStart(juce::AudioIODevice* d) override { live = true; if (std::abs(core.rate() - d->getCurrentSampleRate()) > 0.5) { core.prepare(d->getCurrentSampleRate()); fresh = true; } }
	void audioDeviceStopped() override { live = false; }
	void audioDeviceError(const juce::String& e) override { juce::MessageManager::callAsync([this, e] { error = e; changed(); }); }
	void audioDeviceIOCallbackWithContext(const float* const*, int, float* const* out, int chans, int n, const juce::AudioIODeviceCallbackContext&) override
	{
		float L[1024], R[1024];
		const double now = juce::Time::getMillisecondCounterHiRes(), ms = 1000 / core.rate();
		for (int at = 0; at < n; at += 1024) {
			const int k = std::min(1024, n - at);
			core.process(L, R, k, now - (n - at - k) * ms);
			for (int i = 0; i < k; i++) {
				if (chans == 1 && out[0] != nullptr) out[0][at + i] = 0.5f * (L[i] + R[i]);
				else { if (chans > 0 && out[0] != nullptr) out[0][at + i] = L[i]; if (chans > 1 && out[1] != nullptr) out[1][at + i] = R[i]; }
			}
		}
		for (int c = 2; c < chans; c++) if (out[c] != nullptr) std::fill(out[c], out[c] + n, 0.0f);
	}
	void run() override                                                                // no sound card: the same work, heard by nobody
	{
		double t = juce::Time::getMillisecondCounterHiRes();
		float L[1024], R[1024];
		while (!threadShouldExit()) {
			wait(5);
			const double now = juce::Time::getMillisecondCounterHiRes();
			if (live) { t = now; continue; }
			int n = (int) (std::min(100.0, now - t) * 0.001 * core.rate());
			if (n < 1) continue;
			const double left = std::max(0.0, now - t - 1000.0 * n / core.rate());
			for (t = left > 50 ? now : now - left; n > 0 && !live; n -= 1024) core.process(L, R, std::min(n, 1024), now);
		}
	}
	void handleIncomingMidiMessage(juce::MidiInput* src, const juce::MidiMessage& m) override
	{
		const double t = juce::Time::getMillisecondCounterHiRes();
		const auto* d = m.getRawData();
		const int n = m.getRawDataSize();
		if (n < 1) return;
#ifdef MORPHDRUM_TEST
		{ const juce::ScopedLock l(names); raw.add((src->getIdentifier() == padId ? "pad: " : "other " + src->getName() + ": ") + juce::String::toHexString(d, n)); }
#endif
		bool notes, clk, pad, roto;
		{ const juce::ScopedLock l(names); const auto id = src->getIdentifier(); pad = id == padId; roto = id == rotoId; notes = id == noteId && !pad; clk = id == clockId && !pad; }
		if (pad || roto) {
			if (n > 3 || d[0] >= 0xF0) return;
			juce::Array<juce::var> b;
			for (int i = 0; i < n; i++) b.add((int) d[i]);
			juce::MessageManager::callAsync([w = juce::WeakReference<Audio>(this), b, roto] { if (w == nullptr) return; auto& f = roto ? w->onRoto : w->onPad; if (f) f(b); });
			return;
		}
		if (notes && m.isNoteOn()) core.midi(0x90, m.getNoteNumber(), m.getVelocity(), t);
		if (clk && (d[0] == 0xF8 || d[0] == 0xFA || d[0] == 0xFB || d[0] == 0xFC || (d[0] == 0xF2 && n > 2))) core.midi(d[0], n > 1 ? d[1] : 0, n > 2 ? d[2] : 0, t);
	}

public:
	std::atomic<bool> fresh { false };                                                 // the sound started again: the scripts send their values once more
	juce::File recFile;
private:
#ifdef MORPHDRUM_TEST
	friend struct UiTest;
	juce::StringArray raw;
#endif
	Core& core;
	juce::PropertiesFile& prefs;
	juce::String error, wanted, noteName, clockName, noteId, clockId, padId, rotoId;
	bool off = false;
	std::atomic<bool> live { false };
	juce::CriticalSection names;
	std::vector<std::unique_ptr<juce::MidiInput>> ports;
	std::unique_ptr<juce::MidiInput> padIn, rotoIn;
	std::unique_ptr<juce::MidiOutput> padOut, rotoOut;
	juce::TimeSliceThread writing { "MorphDrum recording" };
	std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> writer;
	JUCE_DECLARE_WEAK_REFERENCEABLE(Audio)
};
