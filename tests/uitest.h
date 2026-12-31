// Presses the real controls of the program, one step every so often, and writes what happens in uitest.txt with pictures beside it.
// The level stays at -60 dB: nobody hears it.
struct UiTest : private juce::Timer
{
	UiTest(Main& m, juce::File f) : w(m), dir(f), t0(juce::Time::getMillisecondCounterHiRes()) { dir.getChildFile("uitest.txt").deleteFile(); w.prefs.setValue("recFolder", dir.getChildFile("rec").getFullPathName()); build(); startTimer(300); }
private:
	Main& w; juce::File dir; double t0; std::vector<std::pair<int, std::function<void()>>> todo; size_t at = 0; double cpu0 = 0, wall0 = 0;
	void log(const juce::String& s) { dir.getChildFile("uitest.txt").appendText(s + "\n"); }
	void ok(bool c, const juce::String& s) { log((c ? "ok  " : "NO  ") + s); }
	static double cpu() { FILETIME a, b, k, u; GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &u); const auto q = [](FILETIME f) { return ((double) f.dwHighDateTime * 4294967296.0 + f.dwLowDateTime) / 1e4; }; return q(k) + q(u); }
	void shot(const char* n) { const auto i = w.createComponentSnapshot(w.getLocalBounds()); juce::File f = dir.getChildFile(juce::String(n) + ".png"); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(i, o); }
	void press(float x, float y, float x2 = -1, float y2 = -1, int clicks = 1)
	{
		if (x2 < 0) { x2 = x; y2 = y; }
		auto src = juce::Desktop::getInstance().getMainMouseSource(); const auto now = juce::Time::getCurrentTime();
		const auto ev = [&](float a, float b, bool dn) { return juce::MouseEvent(src, { a, b }, juce::ModifierKeys(dn ? juce::ModifierKeys::leftButtonModifier : 0), 0.5f, 0, 0, 0, 0, &w.stage, &w.stage, now, { x, y }, now, clicks, x != x2 || y != y2); };
		w.stage.mouseDown(ev(x, y, true)); if (clicks == 2) w.stage.mouseDoubleClick(ev(x, y, true)); if (x != x2 || y != y2) for (int i = 1; i <= 8; i++) w.stage.mouseDrag(ev(x + (x2 - x) * i / 8, y + (y2 - y) * i / 8, true)); w.stage.mouseUp(ev(x2, y2, false));
	}
	double val(const char* s) { return (double) w.host.peek(s); }
	void step(int ms, std::function<void()> f) { todo.push_back({ ms, std::move(f) }); }
	void build();
	void measure(juce::String n) { step(2000, [this] { mark(); }); step(50, [this, n] { log("   program " + n + ": " + load()); }); }
	void timerCallback() override
	{
		if (at >= todo.size()) { stopTimer(); log("scripts: " + (w.host.errors.isEmpty() ? juce::String("no errors") : w.host.errors.joinIntoString(" | "))); log("end"); juce::JUCEApplication::getInstance()->quit(); return; }
		auto& s = todo[at++]; s.second(); startTimer(s.first);
	}
	void mark() { cpu0 = cpu(); wall0 = juce::Time::getMillisecondCounterHiRes(); w.stage.painting = w.ticking = 0; w.stage.paints = 0; }
	juce::String load() { const double d = juce::Time::getMillisecondCounterHiRes() - wall0; return juce::String((cpu() - cpu0) / d * 100, 1) + " % of one core, drawing " + juce::String(w.stage.painting / d * 100, 1) + " (" + juce::String(w.stage.paints / d * 1000, 0) + " a second), scripts " + juce::String(w.ticking / d * 100, 1); }
	juce::String device() { auto* d = w.audio.dm.getCurrentAudioDevice(); return d == nullptr ? juce::String("none, ") + w.audio.problem() : d->getTypeName() + " / " + d->getName() + ", " + juce::String(d->getCurrentSampleRate()) + " Hz, " + juce::String(d->getCurrentBufferSizeSamples()) + ", outputs " + juce::String(d->getOutputChannelNames().size()); }
	double heard0 = 0, steps0 = 0; std::function<void(const juce::Array<juce::var>&)> was;
};
inline void UiTest::build()
{
	step(600, [this] { w.host.engine("control", "Level", -60); w.host.engine("control", "Morph", 50); ok(w.panel.isVisible() == true || !w.audio.problem().isEmpty(), "first start opens the settings; " + device()); for (auto* t : w.audio.dm.getAvailableDeviceTypes()) { t->scanForDevices(); log("   " + t->getTypeName() + ": " + t->getDeviceNames(false).joinIntoString(" | ")); } juce::StringArray in; for (auto& i : Audio::inputs()) in.add(i.name); log("notes from: " + in.joinIntoString(" | ")); w.panel.refresh(); shot("1_settings"); });
	step(300, [this] { w.show(false); });
	step(300, [this] { press(1249, 23); });
	step(300, [this] { ok(w.help.isVisible() && w.shade.isVisible(), "? opens the help"); shot("h1"); w.help.choose(1); shot("h2"); w.help.choose(2); shot("h3"); w.help.choose(3); shot("h4"); log("   help text ends at " + juce::String(w.help.bottom)); w.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey)); ok(!w.help.isVisible() && !w.shade.isVisible(), "Esc closes it"); w.keyPressed(juce::KeyPress(juce::KeyPress::F1Key)); ok(w.help.isVisible(), "F1 opens it"); w.show(true); ok(!w.help.isVisible() && w.panel.isVisible(), "settings take its place"); w.showHelp(true); ok(w.help.isVisible() && !w.panel.isVisible() && w.shade.isVisible(), "and back"); w.help.onClose(); ok(!w.help.isVisible() && !w.shade.isVisible(), "Close"); });
	measure("at rest, at the start");
	step(400, [this] { press(495, 23, 495, 23); press(79, 68); });                         // Edit B
	step(300, [this] { ok(val("C.Edit") == 1, "button B"); press(480, 400, 700, 400); ok(std::abs(val("C.Morph") - 73.1) < 1.5, "Morph by mouse " + juce::String(val("C.Morph"))); const double p0 = val("S[sel][0]"); press(608, 505, 608, 470); ok(val("S[sel][0]") > p0, "knob Pitch by mouse"); press(608, 505, 608, 505, 2); ok(val("S[sel][0]") == p0, "double click gives back the first value"); const double d0 = val("D.reduce((a,x)=>a+x,0)"); press(300, 360); ok(val("D.reduce((a,x)=>a+x,0)") != d0, "step written by mouse"); press(150, 68); press(168, 23); });
	step(2500, [this] { mark(); });
	step(100, [this] { ok(w.core.playing, "Play"); log("program while it plays: " + load()); shot("2_playing"); press(240, 23); });
	step(2300, [this] { ok(w.core.rec == Core::recOn, "Rec"); });
	step(300, [this] { shot("3_rec"); press(240, 23); });
	step(300, [this] { const auto f = w.audio.recFile; ok(w.core.rec == Core::recOff && f.getSize() > 200000, "recorded " + f.getFullPathName() + " " + juce::String(f.getSize())); });
	// Launchpad, the real one if it is there
	step(2500, [this] { press(917, 23); });
	// as if a pad was pressed: from the MIDI thread, through the port that is really open
	step(500, [this] {
		if (!w.audio.padOpen()) return;
		was = w.audio.onPad; w.audio.onPad = [this](const juce::Array<juce::var>& b) { juce::String s; for (auto& v : b) s << v.toString() << " "; log("   pad bytes on the message thread: " + s); was(b); };
		steps0 = val("C.Steps");
		juce::Thread::launch([this] { for (int v : { 127, 0 }) { juce::MidiInputCallback& c = w.audio; c.handleIncomingMidiMessage(w.audio.padIn.get(), juce::MidiMessage(0xB0, 96, v)); juce::Thread::sleep(60); } });
	});
	step(400, [this] { if (w.audio.padOut == nullptr) return; w.audio.raw.clear(); const juce::uint8 q[] = { 0xF0, 0x7E, 0x7F, 0x06, 0x01, 0xF7 }; w.audio.padOut->sendMessageNow(juce::MidiMessage(q, 6)); });
	step(100, [this] { log("   ports " + w.audio.padIn->getName() + " / " + w.audio.padOut->getName() + "; answers: " + w.audio.raw.joinIntoString(" | ")); ok(w.audio.raw.size() > 0, "the real Launchpad answers inside the program"); ok(w.audio.padIn->getName().contains("MIDIIN2") && w.audio.padOut->getName().contains("MIDIOUT2"), "it is the port of the pads"); });
	step(300, [this] { ok(!w.audio.padOpen() || val("C.Steps") == steps0 + 1, "Launchpad: Steps + through the open port, " + juce::String(val("C.Steps")) + "; pad on " + w.host.evaluate("pad.run('on')").toString()); });
	step(300, [this] { log(juce::String("Launchpad: ") + (w.audio.padOpen() ? "open" : w.audio.padBusy ? "busy" : "not found")); shot("4_launchpad"); });
	step(400, [this] { press(917, 23); });
	step(300, [this] { w.panel.roto.onClick(); });
	step(2500, [this] { ok(w.prefs.getBoolValue("roto", false), "Roto-Control switched on in the settings"); log(juce::String("Roto-Control: ") + (w.audio.rotoOpen() ? "open, " + w.audio.rotoIn->getName() + " / " + w.audio.rotoOut->getName() : w.audio.rotoBusy ? "busy" : "not found")); w.show(true); shot("r_settings"); w.show(false); });
	step(100, [this] { if (!w.audio.rotoOpen()) return; juce::Thread::launch([this] { juce::MidiInputCallback& c = w.audio; c.handleIncomingMidiMessage(w.audio.rotoIn.get(), juce::MidiMessage(0xBB, 84, 127)); }); });
	step(400, [this] { ok(!w.audio.rotoOpen() || val("sel") == 4, "a button of the Roto-Control through the open port, voice " + juce::String(val("sel"))); w.host.engine("select", 0); w.panel.roto.onClick(); ok(!w.audio.rotoOpen(), "Roto-Control released"); });
	step(1500, [this] { ok(!w.audio.padOpen(), "Launchpad released"); w.show(true); w.panel.driver.setText("ASIO", juce::sendNotificationSync); ok(w.audio.ok(), "ASIO chosen: it finds the card by itself; " + device()); });
	step(300, [this] { shot("5_asio"); });
	step(1500, [this] { for (auto n : juce::StringArray { "Focusrite USB ASIO" }) { w.audio.setDevice(n); log("ASIO: " + device() + (w.audio.ok() ? "  running" : "  NOT running")); } heard0 = w.core.shown[1] * 48 + w.core.shown[0]; });
	step(1500, [this] { const double h = w.core.shown[1] * 48 + w.core.shown[0]; ok(w.core.playing && std::abs(h - heard0 - 12) <= 2, "the pattern goes on: " + juce::String(h - heard0) + " steps in 1.5 s"); w.panel.refresh(); shot("6_focusrite"); if (w.audio.ok()) w.audio.setBuffer(64); log("buffer 64: " + device()); });
	step(1500, [this] { log("xruns " + juce::String(w.audio.dm.getXRunCount()) + ", load " + juce::String(w.audio.dm.getCpuUsage() * 100, 1) + " %"); if (w.audio.ok()) w.audio.setRate(96000); log("96 kHz: " + device()); });
	step(1500, [this] { ok(w.core.playing, "still playing at the other rate"); w.audio.setType("ASIO"); w.audio.setDevice("Focusrite Thunderbolt ASIO"); log("card that is not there: " + device()); heard0 = w.core.shown[1] * 48 + w.core.shown[0]; });
	step(300, [this] { const double h = w.core.shown[1] * 48 + w.core.shown[0]; ok(h - heard0 > 9, "without a card the pattern goes on: " + juce::String(h - heard0)); w.panel.refresh(); w.centre(); shot("7_problem"); });
	step(1200, [this] { w.audio.setType("Windows Audio"); log("back: " + device()); w.show(false); w.host.engine("play"); });
	step(1500, [] {});
	measure("at rest, after the drivers");
	step(400, [this] { w.audio.setOn(false); });
	measure("at rest, audio off");
	step(1200, [this] { w.audio.setOn(true); w.host.engine("play"); w.show(true); w.prefs.setValue("external", true); w.midi(); w.panel.refresh(); });
	step(300, [this] { shot("8_clock"); w.prefs.setValue("external", false); w.midi(); w.show(false); w.setSize(960, 540); });
	step(300, [this] { shot("9_small"); w.setSize(1280, 720); w.host.engine("play"); });
	measure("at rest, at the end");
	step(1500, [this] { w.audio.setType("ASIO"); w.audio.setDevice("Focusrite USB ASIO"); w.audio.setRate(44100); w.audio.setBuffer(128); log("card as before: " + device()); });
	step(300, [this] { w.audio.setType("Windows Audio"); log("   " + device()); });
}
