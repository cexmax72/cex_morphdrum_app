// "Audio and MIDI": the panel in the middle of the window (proposal 1 of the mockup).
#pragma once
#include "Audio.h"
#include "Stage.h"

struct Look : juce::LookAndFeel_V4
{
	static juce::Colour c(juce::uint32 v) { return juce::Colour(0xff000000 | v); }
	Look()
	{
		setColour(juce::ComboBox::backgroundColourId, c(0x1b373d)); setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack); setColour(juce::ComboBox::textColourId, c(0xe3f0ee)); setColour(juce::ComboBox::arrowColourId, c(0xe3f0ee));
		setColour(juce::ComboBox::focusedOutlineColourId, juce::Colours::white);
		setColour(juce::PopupMenu::backgroundColourId, c(0x16303a)); setColour(juce::PopupMenu::textColourId, c(0xe3f0ee)); setColour(juce::PopupMenu::highlightedBackgroundColourId, c(0xff9f45)); setColour(juce::PopupMenu::highlightedTextColourId, c(0x141414));
		setColour(juce::TextButton::buttonColourId, c(0x1b373d)); setColour(juce::TextButton::buttonOnColourId, c(0xff9f45)); setColour(juce::TextButton::textColourOffId, c(0xe3f0ee)); setColour(juce::TextButton::textColourOnId, c(0x141414));
	}
	juce::Font getComboBoxFont(juce::ComboBox&) override { return uiFont(13, false); }
	juce::Font getPopupMenuFont() override { return uiFont(13, false); }
	juce::Font getTextButtonFont(juce::TextButton& b, int) override { return uiFont(13, b.getToggleState()); }
	void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour& col, bool over, bool down) override
	{
		g.setColour(col.withMultipliedAlpha(b.isEnabled() ? 1.0f : 0.45f).brighter(down ? 0.2f : over ? 0.08f : 0.0f));
		g.fillRoundedRectangle(b.getLocalBounds().toFloat(), 3);
		if (b.hasKeyboardFocus(true)) { g.setColour(juce::Colours::white); g.drawRoundedRectangle(b.getLocalBounds().toFloat().reduced(1), 3, 1.5f); }
	}
	void drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b) override
	{
		g.setColour(b.findColour(juce::ComboBox::backgroundColourId).withMultipliedAlpha(b.isEnabled() ? 1.0f : 0.45f)); g.fillRoundedRectangle(0, 0, (float) w, (float) h, 3);
		juce::Path p; p.startNewSubPath((float) w - 16, (float) h / 2 - 2); p.lineTo((float) w - 12, (float) h / 2 + 2); p.lineTo((float) w - 8, (float) h / 2 - 2);
		g.setColour(c(0xe3f0ee).withAlpha(b.isEnabled() ? 1.0f : 0.4f)); g.strokePath(p, juce::PathStrokeType(1.6f));
		if (b.hasKeyboardFocus(true)) { g.setColour(juce::Colours::white); g.drawRoundedRectangle(1, 1, (float) w - 2, (float) h - 2, 3, 1.5f); }
	}
	void positionComboBoxText(juce::ComboBox& b, juce::Label& l) override { l.setBounds(4, 0, b.getWidth() - 26, b.getHeight()); l.setFont(getComboBoxFont(b)); }
};

class Settings : public juce::Component
{
public:
	std::function<void()> onClose, onMidi;                                             // onMidi: clock or ports changed
	std::function<void(bool)> onPad;
	bool padWanted = false;
	std::function<void(bool)> onRoto;

	Settings(Audio& a, juce::PropertiesFile& p) : audio(a), prefs(p)
	{
		setTitle("Audio and MIDI");
		setSize(820, 512);
		for (auto* b : { &driver, &device, &output, &rate, &buffer, &notes, &clockFrom, &format, &stopAfter }) { addAndMakeVisible(b); b->setScrollWheelEnabled(false); }
		for (auto* b : { &close, &panel, &test, &internal, &external, &follow, &pad, &roto, &folder, &atOnce, &withPlay, &onOff, &again }) addAndMakeVisible(b);
		place(driver, 0, 0, "Driver"); place(device, 0, 1, "Device"); place(output, 0, 2, "Output"); place(rate, 0, 3, "Sample rate"); place(buffer, 0, 4, "Buffer");
		panel.setBounds(130, Y0 + 5 * DY, 126, 28); test.setBounds(261, Y0 + 5 * DY, 126, 28);
		place(notes, 1, 0, "Notes from"); internal.setBounds(523, Y0 + 62, 126, 28); external.setBounds(654, Y0 + 62, 126, 28);
		clockFrom.setBounds(523, Y0 + 98, 257, 28); clockFrom.setTitle("Clock from"); follow.setBounds(523, Y0 + 134, 257, 28); pad.setBounds(523, Y0 + 170, 257, 28); roto.setBounds(523, Y0 + 226, 257, 28); pad.setTitle("Launchpad"); roto.setTitle("Roto-Control");
		folder.setBounds(130, Y1, 257, 28); format.setBounds(130, Y1 + DY, 257, 28); format.setTitle("Format"); atOnce.setBounds(523, Y1, 126, 28); withPlay.setBounds(654, Y1, 126, 28); stopAfter.setBounds(523, Y1 + DY, 257, 28); stopAfter.setTitle("Stop after");
		close.setBounds(732, 14, 50, 28); onOff.setBounds(708, 470, 74, 28); again.setBounds(700, 0, 82, 28);
		format.addItem("WAV, 24 bit", 24); format.addItem("WAV, 16 bit", 16); format.addItem("WAV, 32 bit float", 32);
		stopAfter.addItem("by hand", 1000); for (int n : { 8, 16, 32, 64 }) stopAfter.addItem(juce::String(n) + " bars", n);

		driver.onChange = [this] { audio.setType(driver.getText()); };
		device.onChange = [this] { audio.setDevice(device.getText()); };
		output.onChange = [this] { audio.setPair(output.getSelectedId() - 1); };
		rate.onChange = [this] { audio.setRate(rate.getSelectedId()); };
		buffer.onChange = [this] { audio.setBuffer(buffer.getSelectedId()); };
		panel.onClick = [this] { if (auto* d = audio.dm.getCurrentAudioDevice()) if (d->hasControlPanel() && d->showControlPanel()) { audio.dm.closeAudioDevice(); audio.dm.restartLastAudioDevice(); } refresh(); };
		test.onClick = [this] { audio.tone(); };
		notes.onChange = [this] { prefs.setValue("notes", notes.getSelectedId() > 1 ? notes.getText() : juce::String()); midi(); };
		clockFrom.onChange = [this] { prefs.setValue("clockFrom", clockFrom.getText()); midi(); };
		internal.onClick = [this] { prefs.setValue("external", false); midi(); };
		external.onClick = [this] { prefs.setValue("external", true); midi(); };
		follow.onClick = [this] { prefs.setValue("follow", !prefs.getBoolValue("follow", true)); midi(); };
		pad.onClick = [this] { if (onPad) onPad(!padWanted); };
		roto.onClick = [this] { if (onRoto) onRoto(!prefs.getBoolValue("roto", false)); };
		folder.onClick = [this] {
			chooser = std::make_unique<juce::FileChooser>("Folder of the recordings", audio.recFolder());
			chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this](const juce::FileChooser& f) { if (f.getResult().isDirectory()) { prefs.setValue("recFolder", f.getResult().getFullPathName()); refresh(); } });
		};
		format.onChange = [this] { prefs.setValue("recBits", format.getSelectedId()); };
		atOnce.onClick = [this] { prefs.setValue("recWithPlay", false); refresh(); };
		withPlay.onClick = [this] { prefs.setValue("recWithPlay", true); refresh(); };
		stopAfter.onChange = [this] { prefs.setValue("recBars", stopAfter.getSelectedId() % 1000); };
		close.onClick = [this] { if (onClose) onClose(); };
		onOff.onClick = [this] { audio.setOn(!audio.ok()); refresh(); };
		again.onClick = [this] { audio.retry(); };
	}

	void refresh()
	{
		const auto quiet = juce::dontSendNotification;
		auto& dm = audio.dm;
		const auto s = dm.getAudioDeviceSetup();
		auto* ty = dm.getCurrentDeviceTypeObject();
		auto* d = dm.getCurrentAudioDevice();
		juce::StringArray l;
		for (auto* t : dm.getAvailableDeviceTypes()) l.add(t->getTypeName());
		fill(driver, l, dm.getCurrentAudioDeviceType());
		fill(device, ty != nullptr ? ty->getDeviceNames(false) : juce::StringArray(), d != nullptr ? s.outputDeviceName : audio.chosen());
		output.clear(quiet); rate.clear(quiet); buffer.clear(quiet);
		if (d != nullptr) {
			const int n = d->getOutputChannelNames().size();
			if (n == 1) output.addItem("Out 1 (mono)", 1);
			for (int i = 0; i + 1 < n; i += 2) output.addItem("Out " + juce::String(i + 1) + " + " + juce::String(i + 2) + " (stereo)", i + 1);
			output.setSelectedId(std::max(0, d->getActiveOutputChannels().findNextSetBit(0)) + 1, quiet);
			for (double r : d->getAvailableSampleRates()) rate.addItem(juce::String(r / 1000, r == std::floor(r / 1000) * 1000 ? 0 : r == std::floor(r / 100) * 100 ? 1 : 3) + " kHz", (int) r);
			rate.setSelectedId((int) d->getCurrentSampleRate(), quiet);
			auto sizes = d->getAvailableBufferSizes(); sizes.addIfNotAlreadyThere(d->getCurrentBufferSizeSamples()); sizes.sort();
			for (int b : sizes) buffer.addItem(juce::String(b) + " samples, " + juce::String(b / d->getCurrentSampleRate() * 1000, 1) + " ms", b);
			buffer.setSelectedId(d->getCurrentBufferSizeSamples(), quiet);
		}
		for (auto* b : { &output, &rate, &buffer }) b->setEnabled(d != nullptr);
		panel.setVisible(d != nullptr && d->hasControlPanel()); test.setEnabled(audio.ok());

		const auto was = prefs.getValue("notes"), from = prefs.getValue("clockFrom");
		juce::StringArray in; for (auto& i : Audio::inputs()) in.add(i.name);
		auto withOff = in; withOff.insert(0, "off");
		fill(notes, withOff, was.isEmpty() ? juce::String("off") : was); fill(clockFrom, in, from);
		if (from.isEmpty()) clockFrom.setTextWhenNothingSelected(in.isEmpty() ? "no MIDI input" : "choose a port");
		const bool ext = prefs.getBoolValue("external", false), fol = prefs.getBoolValue("follow", true), wp = prefs.getBoolValue("recWithPlay", false);
		internal.setToggleState(!ext, quiet); external.setToggleState(ext, quiet); clockFrom.setEnabled(ext); follow.setEnabled(ext);
		follow.setToggleState(fol, quiet); follow.setButtonText(fol ? "Follow" : "Ignore");
		pad.setToggleState(padWanted, quiet); pad.setButtonText(padWanted ? "On" : "Off");
		{ const bool r = prefs.getBoolValue("roto", false); roto.setToggleState(r, quiet); roto.setButtonText(r ? "On" : "Off"); }
		{ const auto d2 = audio.recFolder(); folder.setButtonText(d2.getParentDirectory().getFileName() + "\\" + d2.getFileName()); folder.setTooltip(d2.getFullPathName()); }
		format.setSelectedId(prefs.getIntValue("recBits", 24), quiet); stopAfter.setSelectedId(prefs.getIntValue("recBars", 0) == 0 ? 1000 : prefs.getIntValue("recBars", 0), quiet);
		atOnce.setToggleState(!wp, quiet); withPlay.setToggleState(wp, quiet);
		problem = audio.problem();
		onOff.setButtonText(audio.ok() ? "Audio off" : "Audio on");
		again.setVisible(problem.isNotEmpty());
		again.setBounds(700, 512 + 8, 82, 28);
		setSize(820, problem.isEmpty() ? 512 : 568);
		status = audio.ok() ? "Audio on. Buffer " + juce::String(d->getCurrentBufferSizeSamples() / d->getCurrentSampleRate() * 1000, 1) + " ms, latency " + juce::String((d->getCurrentBufferSizeSamples() + d->getOutputLatencyInSamples()) / d->getCurrentSampleRate() * 1000, 1) + " ms." : audio.isOff() ? "Audio off." : "No audio.";
		repaint();
	}

	void paint(juce::Graphics& g) override
	{
		const auto c = [](juce::uint32 v) { return Look::c(v); };
		const auto text = [&](const juce::String& s, float x, float y, double size, bool bold, juce::Colour k) { g.setColour(k); g.setFont(uiFont(size, bold)); g.drawText(s, juce::Rectangle<float>(x, y, 380, 20), juce::Justification::centredLeft, true); };
		const auto r = getLocalBounds().toFloat();
		g.setColour(c(0x0f2328)); g.fillRoundedRectangle(r, 6); g.setColour(c(0x28474e)); g.drawRoundedRectangle(r.reduced(0.5f), 6, 1);
		text("Audio and MIDI", 18, 18, 16, true, c(0x4cc9f0));
		for (auto& h : { std::tuple { "Audio", 18, 54 }, std::tuple { "MIDI", 412, 54 }, std::tuple { "Recording", 18, Y1 - 28 } }) text(std::get<0>(h), (float) std::get<1>(h), (float) std::get<2>(h), 14, true, c(0xff9f45));
		const auto lab = [&](const char* s, int x, int y) { text(s, (float) x, (float) y + 4, 13, false, c(0x86a5a5)); };
		int i = 0; for (auto* s : { "Driver", "Device", "Output", "Sample rate", "Buffer" }) lab(s, 18, Y0 + DY * i++);
		lab("Notes from", 412, Y0); lab("Clock", 412, Y0 + 62); lab("Clock from", 412, Y0 + 98); lab("Start / Stop", 412, Y0 + 134); lab("Launchpad", 412, Y0 + 170); lab("Roto-Control", 412, Y0 + 226);
		lab("Folder", 18, Y1); lab("Format", 18, Y1 + DY); lab("Start", 412, Y1); lab("Stop after", 412, Y1 + DY);
		text("C1 to G1 play the eight voices.", 412, (float) Y0 + 34, 12, false, c(0x86a5a5));
		text(!padWanted ? "Found by itself when it is connected." : audio.padOpen() ? "Launchpad Mini MK3 found." : audio.padBusy ? "In use by another program." : "Not found: it is looked for every two seconds.", 412, (float) Y0 + 201, 12, false, c(0x86a5a5));
		text(!prefs.getBoolValue("roto", false) ? "Eight knobs for the chosen voice. Setup file: ? > Roto-Control." : audio.rotoOpen() ? "Roto-Control found." : audio.rotoBusy ? "In use by another program." : "Not found: it is looked for every two seconds.", 412, (float) Y0 + 257, 12, false, c(0x86a5a5));
		g.setColour(c(0x1a363c)); g.fillRect(0, 456, getWidth(), 1);
		g.setColour(audio.ok() ? c(0x4cc9f0) : c(0xf25f9c)); g.fillEllipse(18, 480, 8, 8);
		text(status, 34, 474, 13, false, c(0xe3f0ee));
		if (problem.isNotEmpty()) {
			g.setColour(c(0x4a1c30)); g.fillRoundedRectangle(18, 512, 784, 44, 3);
			g.setColour(c(0xe3f0ee)); g.setFont(uiFont(12.5, false)); g.drawFittedText(problem, 30, 514, 655, 40, juce::Justification::centredLeft, 2);
		}
	}
private:
	static constexpr int Y0 = 82, DY = 36, Y1 = 380;
	void place(juce::ComboBox& b, int col, int row, const char* name) { b.setBounds(col ? 523 : 130, Y0 + row * DY, 257, 28); b.setTitle(name); }
	static void fill(juce::ComboBox& b, const juce::StringArray& l, const juce::String& now)
	{
		b.clear(juce::dontSendNotification);
		int id = 1;
		for (auto& s : l) if (s.isNotEmpty()) b.addItem(s, id++);
		if (now.isNotEmpty() && !l.contains(now)) b.addItem(now, id);                     // chosen before, not here now
		for (int i = 0; i < b.getNumItems(); i++) if (b.getItemText(i) == now) b.setSelectedItemIndex(i, juce::dontSendNotification);
	}
	void midi() { if (onMidi) onMidi(); refresh(); }

	Audio& audio;
	juce::PropertiesFile& prefs;
#ifdef MORPHDRUM_TEST
	friend struct UiTest;
#endif
	juce::String status, problem;
	juce::ComboBox driver, device, output, rate, buffer, notes, clockFrom, format, stopAfter;
	juce::TextButton close { "Close" }, panel { "ASIO panel" }, test { "Test tone" }, internal { "Internal" }, external { "MIDI clock" }, follow { "Follow" }, pad { "Off" }, roto { "Off" }, folder, atOnce { "At once" }, withPlay { "With Play" }, onOff { "Audio off" }, again { "Try again" };
	std::unique_ptr<juce::FileChooser> chooser;
};
