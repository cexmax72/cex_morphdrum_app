// MorphDrum as a program: window, files, and the wires between scripts, sound and settings.
// Command line, for tests: --data=<folder> keeps settings and state there instead of %APPDATA%\Cex\MorphDrum.
#ifdef MORPHDRUM_TEST
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#include "Settings.h"
#include "Help.h"

class Main : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
	explicit Main(const juce::File& folder)
		: prefs(folder.getChildFile("settings.xml"), options()), host(core, folder), stage(host), audio(core, prefs), panel(audio, prefs)
	{
		setLookAndFeel(&look);
		addAndMakeVisible(stage);
		addChildComponent(shade); addChildComponent(panel); addChildComponent(help);
		shade.onDown = [this] { showHelp(false); show(false); };
		help.onClose = [this] { showHelp(false); };
		panel.onClose = [this] { show(false); };
		panel.onMidi = [this] { midi(); };
		plugged = juce::MidiDeviceListConnection::make([this] { midi(true); padAt = rotoAt = 0; if (panel.isVisible()) panel.refresh(); });
		panel.onPad = [this](bool on) { host.engine("control", "Launchpad", on ? 1 : 0); };
		host.onAsk = [this](const juce::String& w, double v) { juce::MessageManager::callAsync([s = juce::Component::SafePointer<Main>(this), w, v] { if (s != nullptr) s->ask(w, v); }); };
		host.onLights = [this](const juce::Array<juce::var>& b) { audio.lights(b); };
		audio.onPad = [this](const juce::Array<juce::var>& b) { host.send("pad", "", b); };
		host.onRoto = [this](int st, int n, int v) { audio.toRoto(st, n, v); };
		audio.onRoto = [this](const juce::Array<juce::var>& b) { if (b.size() == 3) host.send("roto", "in", b); };
		panel.onRoto = [this](bool on) { prefs.setValue("roto", on); rotoAt = 0; if (!on) { host.send("roto", "off"); audio.findRoto(false); } panel.refresh(); };
		help.onSave = [this] { saveSetup(); };
		audio.onChange = [this] { state(); if (panel.isVisible()) panel.refresh(); };
		setWantsKeyboardFocus(true);
		setSize(1280, 720);
		host.start();
		const bool first = !prefs.containsKey("audio");
		audio.open();
		midi();
		if (first || audio.problem().isNotEmpty()) show(true);
		startTimer(20);
	}
	~Main() override
	{
		stopTimer();
		audio.onChange = nullptr; audio.onPad = nullptr; audio.onRoto = nullptr;
		audio.stopRecording();
		host.engine("closing");
		host.send("pad", "release");
		host.send("padback", "");
		host.send("roto", "off");
		setLookAndFeel(nullptr);
		prefs.saveIfNeeded();
	}
	juce::PropertiesFile prefs;

	void resized() override
	{
		const float k = std::min((float) getWidth() / Stage::W, (float) getHeight() / Stage::H);
		const auto t = juce::AffineTransform::scale(k).translated((getWidth() - Stage::W * k) / 2, (getHeight() - Stage::H * k) / 2);
		stage.setTransform(t); shade.setTransform(t); panel.setTransform(t); help.setTransform(t);
		shade.setBounds(0, 46, Stage::W, Stage::H - 46);
		centre();
	}
	void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff0b1a1e)); }
	bool keyPressed(const juce::KeyPress& k) override
	{
		if (k == juce::KeyPress::spaceKey) { host.engine("play"); return true; }
		if (k == juce::KeyPress::F1Key) { showHelp(!help.isVisible()); return true; }
		if (k == juce::KeyPress::escapeKey && help.isVisible()) { showHelp(false); return true; }
		if (k == juce::KeyPress::escapeKey && panel.isVisible()) { show(false); return true; }
		if (k == juce::KeyPress('o', juce::ModifierKeys::commandModifier, 0)) { ask("open", 0); return true; }
		if (k == juce::KeyPress('s', juce::ModifierKeys::commandModifier, 0)) { ask("save", 0); return true; }
		return false;
	}
	bool isInterestedInFileDrag(const juce::StringArray& f) override { return f.size() == 1 && f[0].endsWithIgnoreCase(".json"); }
	void filesDropped(const juce::StringArray& f, int, int) override { host.engine("readfile", slashes(f[0])); }

private:
	struct Shade : juce::Component { std::function<void()> onDown; void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xcc050c0e)); } void mouseDown(const juce::MouseEvent&) override { onDown(); } };
	static juce::PropertiesFile::Options options() { juce::PropertiesFile::Options o; o.millisecondsBeforeSaving = 500; o.storageFormat = juce::PropertiesFile::storeAsXML; return o; }
	static juce::String slashes(const juce::String& s) { return s.replaceCharacter('\\', '/'); }
	void centre() { panel.setTopLeftPosition((Stage::W - panel.getWidth()) / 2, 46 + std::max(10, (Stage::H - 46 - panel.getHeight()) / 2)); }
	void showHelp(bool on)
	{
		if (on) show(false);
		else if (!help.isVisible()) return;
		shade.setVisible(on); help.setVisible(on);
		if (on) help.toFront(true); else grabKeyboardFocus();
	}
	void show(bool on)
	{
		if (on) help.setVisible(false);
		if (on) { panel.refresh(); centre(); }
		shade.setVisible(on); panel.setVisible(on);
		if (on) panel.toFront(true); else grabKeyboardFocus();
	}
	void midi(bool again = false)                                                      // again: something was plugged in or out
	{
		const bool ext = prefs.getBoolValue("external", false);
		if (ext && prefs.getValue("clockFrom").isEmpty()) if (const auto l = Audio::inputs(); !l.isEmpty()) prefs.setValue("clockFrom", l[0].name);
		audio.setMidi(prefs.getValue("notes"), ext ? prefs.getValue("clockFrom") : juce::String(), again);
		core.push(Core::kFollow, 0, prefs.getBoolValue("follow", true) ? 1 : 0);
		core.push(Core::kExternal, 0, ext ? 1 : 0);
		if (!ext) core.push(Core::kTempo, 0, (double) host.peek("tempo"));
		state();
	}
	void ask(const juce::String& w, double v)
	{
		if (w == "audio") { if (v > 0.5) { if (!audio.ok()) audio.setOn(true); } else audio.setOn(false); }
		else if (w == "launchpad") { panel.padWanted = v > 0.5; padAt = 0; if (v < 0.5) { audio.findPad(false); } if (panel.isVisible()) panel.refresh(); }
		else if (w == "app:settings") show(!panel.isVisible());
		else if (w == "app:help") showHelp(!help.isVisible());
		else if (w == "app:clock") { prefs.setValue("external", !prefs.getBoolValue("external", false)); midi(); if (panel.isVisible()) panel.refresh(); }
		else if (w == "app:rec") rec();
		else if (w == "open") choose("Open a MorphDrum file", "*.json", false, "readfile");
		else if (w == "save") choose("Save", "*.json", true, "writefile");
		else if (w == "export") choose("Export MIDI", "*.mid", true, "midifile");
	}
	void choose(const juce::String& title, const juce::String& kind, bool write, const juce::String& then)
	{
		using F = juce::FileBrowserComponent;
		auto dir = juce::File(prefs.getValue("folder"));
		if (!juce::File::isAbsolutePath(prefs.getValue("folder")) || !dir.isDirectory()) dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
		chooser = std::make_unique<juce::FileChooser>(title, write ? dir.getChildFile("MorphDrum" + kind.substring(1)) : dir, kind);
		chooser->launchAsync((write ? F::saveMode | F::warnAboutOverwriting : F::openMode) | F::canSelectFiles, [this, then](const juce::FileChooser& c) {
			const auto f = c.getResult();
			if (f == juce::File()) return;
			prefs.setValue("folder", f.getParentDirectory().getFullPathName());
			host.engine(then, slashes(f.getFullPathName()));
		});
	}
	void saveSetup()
	{
		using F = juce::FileBrowserComponent;
		chooser = std::make_unique<juce::FileChooser>("Save the setup for ROTO-SETUP", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("MorphDrum_roto_setup.json"), "*.json");
		chooser->launchAsync(F::saveMode | F::warnAboutOverwriting | F::canSelectFiles, [this](const juce::FileChooser& c) {
			const auto f = c.getResult();
			if (f != juce::File()) help.saved(f.replaceWithData(BinaryData::roto_setup_json, (size_t) BinaryData::roto_setup_jsonSize) ? "Saved: " + f.getFullPathName() : "Cannot write " + f.getFullPathName());
		});
	}
	void rec()
	{
		if (core.rec == Core::recOff) { const auto e = audio.startRecording(); if (e.isNotEmpty()) host.engine("say", e); } else finish();
		state();
	}
	void finish() { const int lost = core.recLost; const auto f = audio.stopRecording(); if (f != juce::File()) host.engine("say", "saved " + f.getFileName() + (lost ? ", with gaps: the disk was slow" : "")); }
	// what the top bar shows
	void state()
	{
		const bool ext = prefs.getBoolValue("external", false), good = audio.ok();
		juce::String label = audio.isOff() ? "Audio off" : "No audio";
		if (good) {
			auto* d = audio.dm.getCurrentAudioDevice();
			const auto t = d->getTypeName();
			label = (t == "ASIO" ? "ASIO" : t == "DirectSound" ? "DirectS." : "Windows") + juce::String(", ") + juce::String(d->getCurrentSampleRate() / 1000, d->getCurrentSampleRate() == 44100 || d->getCurrentSampleRate() == 88200 ? 1 : 0) + " kHz, " + juce::String(d->getCurrentBufferSizeSamples());
		}
		const int r = core.rec == Core::recWait ? 1 : core.rec == Core::recOn ? 2 : 0;
		const juce::String s = "{\"label\":" + juce::JSON::toString(juce::var(label)) + ",\"bad\":" + (good ? "0" : "1") + ",\"clock\":" + (ext ? "1" : "0") + ",\"ok\":" + (core.clockBpm > 0 ? "1" : "0") + ",\"rec\":" + juce::String(r) + ",\"t\":" + juce::String((int) (core.recSamples / core.rate())) + "}";
		if (s != last) { last = s; host.app(s); }
		if (good != wasGood) { wasGood = good; host.engine("dspon", good ? 1 : 0); }
	}
	double ticking = 0;
	void timerCallback() override
	{
		const double tt = juce::Time::getMillisecondCounterHiRes(); const juce::ScopeGuard sg { [&] { ticking += juce::Time::getMillisecondCounterHiRes() - tt; } };
		const double now = juce::Time::getMillisecondCounterHiRes();
		if (audio.fresh.exchange(false)) host.engine("refresh");
		if (core.rec == Core::recDone) finish();
		if (const double b = core.clockBpm; b > 0 && prefs.getBoolValue("external", false) && now > bpmAt && std::abs(b - shownBpm) > 0.06) { bpmAt = now + 250; shownBpm = b; host.engine("settempo", std::round(b * 10) / 10); }
		state();
		if (panel.padWanted && now > padAt) { padAt = now + 2000; const bool had = audio.padOpen(), found = audio.findPad(true); if (found) host.send("padback", ""); if (found || had != audio.padOpen()) if (panel.isVisible()) panel.refresh(); }
		if (now > rotoAt && prefs.getBoolValue("roto", false)) { rotoAt = now + 2000; const bool had = audio.rotoOpen(), busy = audio.rotoBusy, found = audio.findRoto(true); if (found) host.send("roto", "on"); if (found || had != audio.rotoOpen() || busy != audio.rotoBusy) if (panel.isVisible()) panel.refresh(); }
		host.tick(now);
	}

#ifdef MORPHDRUM_TEST
	friend struct UiTest;
#endif
	Look look;
	Core core;
	Host host;
	Stage stage;
	Audio audio;
	Shade shade;
	Settings panel;
	Help help;
	juce::TooltipWindow tips { this };
	std::unique_ptr<juce::FileChooser> chooser;
	juce::MidiDeviceListConnection plugged;
	juce::String last;
	double padAt = 0, rotoAt = 0, bpmAt = 0, shownBpm = 0;
	bool wasGood = false;
};

class Window : public juce::DocumentWindow
{
public:
	explicit Window(const juce::File& folder) : DocumentWindow("MorphDrum", juce::Colour(0xff081316), allButtons), main(folder)
	{
		setUsingNativeTitleBar(true);
		setContentNonOwned(&main, true);
		setResizable(true, false);
		shape.setMinimumSize(800, 450);
		shape.setMaximumSize(5120, 2880);
		setConstrainer(&shape);
		if (!restoreWindowStateFromString(main.prefs.getValue("window"))) centreWithSize(getWidth(), getHeight());
		setVisible(true);
		main.grabKeyboardFocus();
	}
	~Window() override { main.prefs.setValue("window", getWindowStateAsString()); setConstrainer(nullptr); clearContentComponent(); }
	Main& content() { return main; }
	void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
private:
	// the drawing keeps the shape 16:9, whatever the borders of the window measure
	struct Shape : juce::ComponentBoundsConstrainer
	{
		void checkBounds(juce::Rectangle<int>& b, const juce::Rectangle<int>& old, const juce::Rectangle<int>& lim, bool top, bool left, bool bottom, bool right) override
		{
			ComponentBoundsConstrainer::checkBounds(b, old, lim, top, left, bottom, right);
			if (top || bottom) { if (!left && !right) { b.setWidth(b.getHeight() * 16 / 9); return; } }
			if (left || right) { const int h = b.getWidth() * 9 / 16; if (top) b.setTop(b.getBottom() - h); else b.setHeight(h); }
		}
	} shape;
	Main main;
};

#ifdef MORPHDRUM_TEST
#include "../tests/uitest.h"
#endif

class App : public juce::JUCEApplication
{
public:
	const juce::String getApplicationName() override { return "MorphDrum"; }
	const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
	bool moreThanOneInstanceAllowed() override { return false; }
	void initialise(const juce::String& line) override
	{
		auto folder = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Cex/MorphDrum");
		for (auto& a : juce::StringArray::fromTokens(line, true)) if (a.unquoted().startsWith("--data=")) folder = juce::File(a.unquoted().fromFirstOccurrenceOf("=", false, false));
		folder.createDirectory();
		window = std::make_unique<Window>(folder);
#ifdef MORPHDRUM_TEST
		test = std::make_unique<UiTest>(window->content(), folder);
#endif
	}
	void shutdown() override
	{
#ifdef MORPHDRUM_TEST
		test.reset();
#endif
		window.reset();
	}
	void systemRequestedQuit() override { quit(); }
	void anotherInstanceStarted(const juce::String&) override { if (window != nullptr) window->toFront(true); }
private:
	std::unique_ptr<Window> window;
#ifdef MORPHDRUM_TEST
	std::unique_ptr<UiTest> test;
#endif
};
START_JUCE_APPLICATION(App)
