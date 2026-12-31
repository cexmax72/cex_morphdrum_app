// The window of MorphDrum: it draws the lists made by the scripts and gives them the mouse. 1280 x 720, any size with the same shape.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Host.h"

inline juce::Font uiFont(double size, bool bold) { return juce::Font(juce::FontOptions("Segoe UI", bold ? "Bold" : "Regular", 12.0f).withPointHeight((float) size)); }

class Stage : public juce::Component
{
public:
	explicit Stage(Host& h) : host(h)
	{
		setOpaque(true);
		setSize(W, H);
		host.onDraw = [this](const juce::String& p, const juce::Array<juce::var>& l) { set(p, l); };
		host.onMeasure = [](const juce::String& s, double size, bool bold) { return (double) juce::GlyphArrangement::getStringWidth(uiFont(size, bold), s); };
	}
	static constexpr int W = 1280, H = 720;

	double painting = 0; int paints = 0;
	void paint(juce::Graphics& g) override
	{
		const double t0 = juce::Time::getMillisecondCounterHiRes();
		const juce::ScopeGuard sg { [&] { painting += juce::Time::getMillisecondCounterHiRes() - t0; paints++; } };
		g.fillAll(juce::Colour(0xff0b1a1e));
		for (auto& p : parts) {
			if (!g.clipRegionIntersects(p.r)) continue;
			const juce::Graphics::ScopedSaveState s(g);
			g.reduceClipRegion(p.r);
			for (auto& d : p.list) switch (d.kind) {
				case 20: g.setColour(d.c); g.fillPath(d.path); break;
				case 21: g.setColour(d.c); g.strokePath(d.path, juce::PathStrokeType(d.z)); break;
				case 22: g.setGradientFill(juce::ColourGradient(d.c, d.x0, 0, d.c2, d.x1, 0, false)); g.fillPath(d.path); break;
				case 30: g.setColour(d.c); d.text.draw(g); break;
			}
		}
	}
	void mouseDown(const juce::MouseEvent& e) override { if (!e.mods.isLeftButtonDown()) return; for (auto& p : parts) if (p.r.contains(e.getPosition())) { act = p.name; mouse("onclick", e, 1); return; } }
	void mouseDrag(const juce::MouseEvent& e) override { if (act.isNotEmpty()) mouse("ondrag", e, 1); }
	void mouseUp(const juce::MouseEvent& e) override { if (act.isNotEmpty()) mouse("ondrag", e, 0); act.clear(); }
	void mouseDoubleClick(const juce::MouseEvent& e) override { for (auto& p : parts) if (p.r.contains(e.getPosition())) { const auto was = act; act = p.name; mouse("ondblclick", e, 1); act = was; return; } }

private:
	struct Shape { int kind; juce::Colour c, c2; float z = 1, x0 = 0, x1 = 0; juce::Path path; juce::GlyphArrangement text; };
	struct Part { juce::String name; juce::Rectangle<int> r; std::vector<Shape> list; };

	void mouse(const char* what, const juce::MouseEvent& e, int but)
	{
		for (auto& p : parts) if (p.name == act) {
			const auto q = e.position - p.r.getPosition().toFloat();
			host.send(act, what, { (double) q.x, (double) q.y, but, 0, e.mods.isShiftDown() ? 1 : 0 });
			return;
		}
	}
	static juce::Colour colour(const juce::var& v) { return juce::Colour((juce::uint32) (juce::int64) (double) v); }
	void set(const juce::String& name, const juce::Array<juce::var>& l)
	{
		for (auto& p : parts) if (p.name == name) {
			p.list.clear();
			juce::Path path;
			int i = 0;
			const auto f = [&](int k) { return (float) (double) l.getReference(i + k); };
			const auto shape = [&](int kind) -> Shape& { p.list.push_back({ kind }); auto& s = p.list.back(); s.path.swapWithPath(path); path.clear(); return s; };
			while (i < l.size()) {
				const int op = (int) l.getReference(i);
				static constexpr int len[] = { 3, 3, 1, 5, 6, 4 };
				const int n = op >= 10 && op <= 15 ? len[op - 10] : op == 20 ? 2 : op == 21 ? 3 : op == 22 ? 5 : op == 30 ? 7 : 0;
				if (n == 0 || i + n > l.size()) break;
				switch (op) {
					case 10: path.startNewSubPath(f(1), f(2)); break;
					case 11: path.lineTo(f(1), f(2)); break;
					case 12: path.closeSubPath(); break;
					case 13: path.addRectangle(f(1), f(2), f(3), f(4)); break;
					case 14: path.addRoundedRectangle(f(1), f(2), std::max(0.0f, f(3)), std::max(0.0f, f(4)), std::min(f(5), std::min(std::max(0.0f, f(3)), std::max(0.0f, f(4))) / 2)); break;
					case 15: path.addEllipse(f(1) - f(3), f(2) - f(3), 2 * f(3), 2 * f(3)); break;
					case 20: shape(20).c = colour(l.getReference(i + 1)); break;
					case 21: { auto& s = shape(21); s.c = colour(l.getReference(i + 1)); s.z = f(2); break; }
					case 22: { auto& s = shape(22); s.x0 = f(1); s.x1 = f(2); s.c = colour(l.getReference(i + 3)); s.c2 = colour(l.getReference(i + 4)); break; }
					case 30: { auto& s = shape(30); s.path.clear(); s.c = colour(l.getReference(i + 6)); s.text.addLineOfText(uiFont(f(4), f(5) > 0.5f), l.getReference(i + 1).toString(), f(2), f(3)); break; }
				}
				i += n;
			}
			repaint(p.r);
			return;
		}
	}
	Host& host;
	juce::String act;
	Part parts[6] { { "top", { 0, 0, 1280, 46 } }, { "hero", { 0, 46, 970, 334 } }, { "morph", { 0, 380, 970, 52 } }, { "lane", { 0, 432, 550, 288 } }, { "voice", { 550, 432, 420, 288 } }, { "side", { 970, 46, 310, 674 } } };
};
