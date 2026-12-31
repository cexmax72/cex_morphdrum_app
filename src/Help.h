// "Controllers": the help window. The drawings of the Launchpad come from scripts/launchpad_map.json, made from its script;
// the names on the Roto-Control come from scripts/roto_setup.json, the file it is set up with.
#pragma once
#include "Settings.h"
#include "BinaryData.h"

class Help : public juce::Component
{
public:
	std::function<void()> onClose, onSave;
	Help()
	{
		setTitle("Controllers");
		setBounds(40, 56, 1200, 654);
		map = juce::JSON::parse(juce::String::fromUTF8(BinaryData::launchpad_map_json, BinaryData::launchpad_map_jsonSize));
		setup = juce::JSON::parse(juce::String::fromUTF8(BinaryData::roto_setup_json, BinaryData::roto_setup_jsonSize));
		const char* n[] = { "Launchpad: layout A", "Launchpad: layout B", "Launchpad: steps", "Roto-Control" };
		for (int i = 0; i < 4; i++) { auto* b = tabs.add(new juce::TextButton(n[i])); addAndMakeVisible(b); b->setBounds(210 + i * 176, 14, 170, 28); b->onClick = [this, i] { choose(i); }; }
		addAndMakeVisible(close); close.setBounds(1132, 14, 50, 28); close.onClick = [this] { if (onClose) onClose(); };
		addChildComponent(save); save.setBounds(24, 484, 180, 28); save.onClick = [this] { if (onSave) onSave(); };
		choose(0);
	}
	void saved(const juce::String& s) { note = s; repaint(); }
	void choose(int i) { page = i; note.clear(); save.setVisible(i == 3); for (int k = 0; k < 4; k++) tabs[k]->setToggleState(k == i, juce::dontSendNotification); repaint(); }
	void paint(juce::Graphics& g) override
	{
		const auto c = [](juce::uint32 v) { return Look::c(v); };
		const auto r = getLocalBounds().toFloat();
		g.setColour(c(0x0f2328)); g.fillRoundedRectangle(r, 6); g.setColour(c(0x28474e)); g.drawRoundedRectangle(r.reduced(0.5f), 6, 1);
		g.setColour(c(0x4cc9f0)); g.setFont(uiFont(16, true)); g.drawText("Controllers", 18, 14, 180, 28, juce::Justification::centredLeft);
		if (page < 3) drawing(g); else roto(g);
		float y = 62;
		for (auto& l : lines()) {
			if (l.second.isEmpty()) { y += y > 62 ? 8 : 0; g.setColour(c(0xff9f45)); g.setFont(uiFont(14, true)); g.drawText(l.first, 640, (int) y, 530, 22, juce::Justification::centredLeft); y += 25; continue; }
			juce::AttributedString a; a.append(l.second, uiFont(13, false), c(0xe3f0ee)); a.setLineSpacing(1);
			juce::TextLayout t; t.createLayout(a, 408);
			g.setColour(c(0x4cc9f0)); g.setFont(uiFont(13, true)); g.drawText(l.first, 640, (int) y, 128, 18, juce::Justification::centredLeft);
			t.draw(g, { 774, y, 408, t.getHeight() + 4 }); y += std::max(18.0f, t.getHeight()) + 5;
		}
		bottom = y;
		g.setColour(c(0x1a363c)); g.fillRect(0, 616, getWidth(), 1);
		g.setColour(c(0x86a5a5)); g.setFont(uiFont(12.5, false)); g.drawText("Keyboard:  Space  Play / Stop     Ctrl+O  Open     Ctrl+S  Save     F1  this page     Esc  close", 18, 622, 1160, 26, juce::Justification::centredLeft);
	}
	float bottom = 0;                                                                  // where the text ends, for the tests
private:
	void drawing(juce::Graphics& g)
	{
		const float k = 1.08f; const auto& p = map[page];
		const juce::Graphics::ScopedSaveState s(g); g.addTransform(juce::AffineTransform::translation(0, -58).scaled(k).translated(12, 70));
		g.setColour(juce::Colour(0xff0b0f11)); g.fillRoundedRectangle(96, 58, 460, 460, 12);
		if (auto* l = p["cells"].getArray()) for (auto& v : *l) {
			const juce::Rectangle<float> r((float) v[0], (float) v[1], 44, 44);
			g.setColour(Look::c((juce::uint32) (int) v[3])); g.fillRoundedRectangle(r, (int) v[2] ? 22.0f : 6.0f);
			const auto t = juce::StringArray::fromLines(v[4].toString());
			g.setColour((int) v[5] ? juce::Colour(0xff111111) : juce::Colour(0xfff2f2f2)); g.setFont(uiFont(10.5, false));
			for (int i = 0; i < t.size(); i++) g.drawText(t[i], r.withHeight(12).withY(r.getCentreY() - 6 + ((float) i - (float) (t.size() - 1) / 2) * 11.5f).expanded(4, 0), juce::Justification::centred, false);
		}
		if (p["ring"].size() == 2) { g.setColour(juce::Colour(0xffffe14a)); g.drawEllipse((float) p["ring"][0] - 26, (float) p["ring"][1] - 26, 52, 52, 4); }
		if (auto* l = p["names"].getArray()) for (auto& v : *l) { const bool big = (int) v[2] == 1; g.setColour(big ? juce::Colour(0xffe3f0ee) : juce::Colour(0xff86a5a5)); g.setFont(uiFont(big ? 13 : 11, false)); g.drawText(v[3].toString(), juce::Rectangle<float>((float) v[0] - 110, (float) v[1] - 13, 110, 18), juce::Justification::centredRight, false); }
	}
	void roto(juce::Graphics& g)
	{
		const auto c = [](juce::uint32 v) { return Look::c(v); };
		const auto put = [&](const juce::String& s, float x, float y, float w, double size, bool bold, juce::uint32 k) { g.setColour(c(k)); g.setFont(uiFont(size, bold)); g.drawText(s, juce::Rectangle<float>(x, y, w, 18), juce::Justification::centred, true); };
		for (int p = 0; p < 2; p++) {
			const float y = 62.0f + (float) p * 206;
			g.setColour(juce::Colour(0xff0b0f11)); g.fillRoundedRectangle(24, y, 592, 190, 12);
			g.setColour(c(0xff9f45)); g.setFont(uiFont(13, true)); g.drawText(p ? "Page 2" : "Page 1", 40, (int) y + 8, 200, 20, juce::Justification::centredLeft);
			for (int k = 0; k < 8; k++) {
				const float x = 34.0f + (float) k * 72; const bool all = p == 1 && k > 3;
				const juce::Rectangle<float> d(x + 13, y + 42, 46, 46);
				g.setColour(c(0x1b373d)); g.fillEllipse(d); g.setColour(all ? c(0x4cc9f0) : c(0xff9f45)); g.drawEllipse(d, 3); g.fillRect(x + 34.5f, y + 42, 3.0f, 16.0f);
				put(setup["knobs"][p * 8 + k]["controlName"].toString(), x, y + 94, 72, 13, true, 0xe3f0ee);
				g.setColour(k == 0 ? c(0xff9f45) : c(0x1b373d)); g.fillRoundedRectangle(x + 5, y + 134, 62, 30, 4);
				put(setup["buttons"][p * 8 + k]["controlName"].toString(), x + 5, y + 140, 62, 12.5, k == 0, k == 0 ? 0x141414 : 0xe3f0ee);
			}
		}
		if (note.isNotEmpty()) { g.setColour(c(0xe3f0ee)); g.setFont(uiFont(12.5, false)); g.drawFittedText(note, 24, 520, 592, 36, juce::Justification::topLeft, 2); }
	}
	std::vector<std::pair<juce::String, juce::String>> lines() const
	{
		if (page == 3) return {
			{ "Knobs and buttons", "" },
			{ "Buttons", "Choose the voice, on both pages. The one that is lit is the voice in the window." },
			{ "Orange knobs", "The twelve sounds of the chosen voice." },
			{ "Blue knobs", "Morph, Mutate, Room and Width, for all the voices." },
			{ "Arrows < >", "The arrows of the Roto-Control change page." },
			{ "Motors", "The knobs move by themselves when you choose a voice, recall a snapshot or use the mouse." },
			{ "Pitch, Sweep, Pan", "They go in whole numbers. For finer values use the mouse." },
			{ "The first time", "" },
			{ "1. Save", "Save the setup file with the button on the left." },
			{ "2. Choose", "Put the Roto-Control in MIDI mode and choose an empty setup: the import replaces the one in use." },
			{ "3. Import", "In ROTO-SETUP: File > Import. If it asks to overwrite a setup you need, press Cancel and choose another one." },
			{ "4. Switch on", "Close ROTO-SETUP, then switch on Roto-Control in Audio and MIDI. One program at a time can use it." } };
		if (page == 0) return {
			{ "Pads", "" },
			{ "Rows 1 to 6", "The steps of the chosen voice, 48 on a page. Press to switch a step on or off in pattern A or B. In Live they are only shown." },
			{ "Row 7", "Chooses the voice. With the two Row 7 buttons it becomes mutes or bursts." },
			{ "Row 8", "Morph, from A to B in 8 places." },
			{ "Round buttons on the right", "" },
			{ "Layout", "Goes to layout B." },
			{ "A / B / Live", "The pattern you see and write: violet = A, green = B, white = Live." },
			{ "Length / Page", "Hold it and press the last step you want. A short press shows the other page, when there are more than 48 steps." },
			{ "Row 7 Mute", "Row 7 mutes the voices. Press again to choose voices." },
			{ "Row 7 Burst", "Row 7 plays bursts while a pad is held. Press again to choose voices." },
			{ "New seed", "Other variations of the same pattern." },
			{ "Run / Hold", "Morph moves by itself, or stays." },
			{ "Clear", "Empties the chosen voice in pattern A or B." },
			{ "Round buttons on top, both layouts", "" },
			{ "Play", "Play and Stop." }, { "BPM - / +", "One BPM less or more." }, { "Steps - / +", "One step less or more; hold to go on." } };
		if (page == 1) return {
			{ "Pads", "" },
			{ "Rows 1 and 2", "Morph, from A to B in 16 places." },
			{ "Row 3", "Mutate, from 0 to 100 %." },
			{ "Row 4", "Slack, from 0 to 100 %." },
			{ "Row 5", "Mutes the eight voices. Dark red = muted." },
			{ "Row 6", "Bursts of the eight voices, while a pad is held." },
			{ "Rows 7 and 8", "Snapshots 1 to 16. Press to recall. After Store, press to save. White = in use, blue = saved." },
			{ "Round buttons on the right", "" },
			{ "Layout", "Goes to layout A." },
			{ "Hold", "Morph stays where it is." },
			{ "Back", "Morph moves back to A." },
			{ "Bars", "How long the way from A to B is: 1, 2, 4, 8, 16, 32 or 64 bars." },
			{ "Accel", "Bursts get faster while they are held." },
			{ "New seed", "Other variations of the same pattern." },
			{ "Run", "Morph moves to B." },
			{ "Store", "The next snapshot pad saves instead of recalling." },
			{ "Round buttons on top", "" },
			{ "As in layout A", "Play, BPM - / +, Steps - / +." } };
		return {
			{ "With one of the yellow buttons", "" },
			{ "1. Hold", "Hold Length (third on the right, layout A), Steps - or Steps + (on top, both layouts)." },
			{ "2. Press", "The grid becomes a ruler from 1 to 64. Press the pad of the last step you want." },
			{ "3. Release", "The grid goes back to what it showed." },
			{ "One step at a time", "" },
			{ "Steps - / +", "Each press takes away or adds one step. Held, the number goes on by itself until you release or press a pad. The ruler stays for one second after the last change." },
			{ "Good to know", "" },
			{ "Green, white", "Green = the steps that play, white = the last one." },
			{ "All voices", "The number of steps is the same for the eight voices." },
			{ "Nothing is lost", "Steps after the end stay in memory and come back when you make the pattern longer." } };
	}
	juce::var map, setup; int page = 0; juce::String note;
	juce::OwnedArray<juce::TextButton> tabs; juce::TextButton close { "Close" }, save { "Save setup file" };
};
