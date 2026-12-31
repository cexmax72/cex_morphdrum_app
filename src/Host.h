// Runs the scripts of the Max version (state, patterns, files, interface, Launchpad) and connects them to the sound.
// Everything here happens on the message thread. A script never waits for the program: what it asks for goes to onAsk.
#pragma once
#include <juce_javascript/juce_javascript.h>
#include <BinaryData.h>
#include "Core.h"

class Host
{
public:
	// what the program does for the scripts: play and tempo are done here, the rest outside
	std::function<void(const juce::String& what, double value)> onAsk;                  // audio, open, save, export, launchpad, and app:...
	std::function<void(const juce::Array<juce::var>& bytes)> onLights;
	std::function<void(int status, int number, int value)> onRoto;                     // to the Roto-Control
	std::function<void(const juce::String& part, const juce::Array<juce::var>& list)> onDraw;
	std::function<double(const juce::String&, double size, bool bold)> onMeasure;
	juce::StringArray errors;

	Host(Core& c, const juce::File& dataFolder) : core(c), folder(dataFolder)
	{
		folder.createDirectory();
		js.maximumExecutionTime = juce::RelativeTime::seconds(10);
		auto* o = new juce::DynamicObject();
		o->setMethod("io", [this](const juce::var::NativeFunctionArgs& a) { return io(a); });
		js.registerNativeObject("N", o);
		check(js.execute(text(BinaryData::app_js, BinaryData::app_jsSize)), "app.js");
		check(js.execute(text(BinaryData::roto_js, BinaryData::roto_jsSize)), "roto.js");
	}
	void start() { call("start", { folder.getChildFile("MorphDrum.app").getFullPathName().replaceCharacter('\\', '/'), 6 }); }
	void tick(double now)
	{
		juce::Array<juce::var> st;
		for (auto& a : core.shown) st.add((double) a.load(std::memory_order_relaxed));
		call("tick", { now, st, (double) core.peak[0], (double) core.peak[1], core.playing ? 1 : 0 });
	}
	void app(const juce::String& json) { call("setapp", { json }); }
	template <typename... T> juce::var engine(const juce::String& name, T... a)
	{
		juce::Array<juce::var> l;
		(l.add(juce::var(a)), ...);
		return send("eng", name, l);
	}
	juce::var send(const juce::String& where, const juce::String& name, const juce::Array<juce::var>& a = {})
	{
		juce::Array<juce::var> l { where, name };
		l.addArray(a);
		return call("cmd", l);
	}
	juce::var peek(const juce::String& what) { return call("peek", { what }); }
	juce::var evaluate(const juce::String& code) { juce::Result r = juce::Result::ok(); auto v = js.evaluate(code, &r); check(r, "test"); return v; }

private:
	static juce::String text(const char* d, int n) { return juce::String::fromUTF8(d, n); }
	void check(const juce::Result& r, const juce::String& where)
	{
		if (r.wasOk()) return;
		const auto s = where + ": " + r.getErrorMessage();
		if (errors.size() < 50 && !errors.contains(s)) { errors.add(s); folder.getChildFile("errors.txt").appendText(juce::Time::getCurrentTime().toString(true, true) + "  " + s + "\n"); }
	}
	juce::var call(const juce::String& f, const juce::Array<juce::var>& a)
	{
		juce::Result r = juce::Result::ok();
		auto v = js.callFunction(f, juce::var::NativeFunctionArgs({}, a.begin(), a.size()), &r);
		check(r, f + (a.size() > 1 && a[1].isString() ? " " + a[1].toString() : juce::String()));
		return v;
	}
	juce::var io(const juce::var::NativeFunctionArgs& a)
	{
		const int n = a.numArguments;
		if (n < 1) return {};
		const auto what = a.arguments[0].toString();
		const auto num = [&](int i) { return i < n ? (double) a.arguments[i] : 0.0; };
		const auto str = [&](int i) { return i < n ? a.arguments[i].toString() : juce::String(); };
		if (what == "draw") { if (onDraw && n > 2 && a.arguments[2].isArray()) onDraw(str(1), *a.arguments[2].getArray()); }
		else if (what == "measure") return onMeasure ? onMeasure(str(1), num(2), num(3) > 0.5) : num(2) * 0.5 * str(1).length();
		else if (what == "poke") {
			if (n > 3) if (const auto* l = a.arguments[3].getArray()) for (int i = 0; i < l->size(); i++) core.push(num(1) > 0.5 ? Core::kPar : Core::kDat, (int) num(2) + i, (double) l->getReference(i));
		}
		else if (what == "voice") { const int t = (int) num(1), p = Core::voiceParam(str(2)); if (p >= 0 && p != Voice::p_hit) core.push(Core::kVoice, t << 5 | p, num(3)); }
		else if (what == "seq") { const int p = Core::seqParam(str(1)); if (p >= 0) core.push(Core::kSeq, p, num(2)); }
		else if (what == "room") { const int p = Core::roomParam(str(1)); if (p >= 0) core.push(Core::kRoom, p, num(2)); }
		else if (what == "metered") { core.peak[0] = 0.0f; core.peak[1] = 0.0f; }
		else if (what == "tempo") core.push(Core::kTempo, 0, num(1));
		else if (what == "ticks") core.push(Core::kRewind, 0, 0);
		else if (what == "play") core.push(Core::kPlay, 0, num(1));
		else if (what == "lights") { if (onLights && n > 1 && a.arguments[1].isArray()) onLights(*a.arguments[1].getArray()); }
		else if (what == "roto") { if (onRoto) onRoto((int) num(1), (int) num(2), (int) num(3)); }
		else if (what == "src") {
			const auto s = str(1);
			return s == "engine" ? text(BinaryData::md_engine_js, BinaryData::md_engine_jsSize) : s == "view" ? text(BinaryData::md_view_js, BinaryData::md_view_jsSize) : text(BinaryData::md_launchpad_js, BinaryData::md_launchpad_jsSize);
		}
		else if (what == "read") { const juce::File f(path(str(1))); if (f.existsAsFile() && f.getSize() < 20000000) return f.loadFileAsString(); return {}; }
		else if (what == "canwrite") { const juce::File f(path(str(1))); return !f.isDirectory() && f.getParentDirectory().isDirectory() && f.hasWriteAccess(); }
		else if (what == "write") {
			const juce::File f(path(str(1)));
			if (n > 2 && a.arguments[2].isArray()) {
				juce::MemoryOutputStream m;
				for (auto& b : *a.arguments[2].getArray()) m.writeByte((char) (int) b);
				return f.replaceWithData(m.getData(), m.getDataSize());
			}
			return f.replaceWithText(str(2), false, false, nullptr);
		}
		else if (onAsk) onAsk(what == "app" ? "app:" + str(1) : what, num(1));
		return {};
	}
	static juce::String path(const juce::String& s) { return s.replaceCharacter('/', '\\'); }

	Core& core;
	juce::File folder;
	juce::JavascriptEngine js;
};
