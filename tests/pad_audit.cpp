// Presses every control of the Launchpad and prints what changes. Usage: morphdrum_test --pads <folder> [state.json]
// included by test.cpp
static juce::String snapOf(Host& h)
{
	juce::StringArray a;
	for (auto k : { "Morph", "Mutate", "Slack", "Bars", "Steps", "Seed", "Edit", "Motion", "Accel" }) a.add(juce::String(k) + "=" + h.peek(juce::String("C.") + k).toString());
	return a.joinIntoString(" ");
}
static juce::String diffOf(const juce::String& a, const juce::String& b)
{
	const auto x = juce::StringArray::fromTokens(a, " ", ""), y = juce::StringArray::fromTokens(b, " ", ""); juce::StringArray o;
	for (int i = 0; i < x.size(); i++) if (x[i] != y[i]) o.add(x[i] + " > " + y[i].fromFirstOccurrenceOf("=", false, false));
	return o.joinIntoString(", ");
}
static int padAudit(const juce::File& f)
{
	const auto js = [](Host& h, const char* s) { return h.evaluate(s).toString(); };
	const char* extra = "JSON.stringify([pad.run('sel+\" lay\"+layoutNow+\" row\"+row+\" page\"+page+\" ruler\"+ruler+\" arm\"+arm+\" cur\"+cur+\" mute\"+mute.join(\"\")+\" burst\"+burst.join(\"\")')])";
	for (int play = 0; play < 2; play++) for (int lay = 0; lay < 2; lay++) for (int edit = 0; edit < 3; edit += lay ? 9 : 1) {
		Rig r(f); auto& h = r.host; h.engine("control", "Launchpad", 1); h.engine("control", "Edit", edit); r.run(0.2); if (play) h.engine("play");
		if (lay) { r.key(89, true); r.key(89, false); } r.run(0.3);
		printf("== layout %s, Edit %d, %s: %s\n", lay ? "B" : "A", edit, play ? "playing" : "stopped", js(h, extra).toRawUTF8());
		auto one = [&](int n, bool key) {
			const auto a = snapOf(h), x = js(h, extra), d = js(h, "eng.run('String(D.reduce((s,v,i)=>(s*31+v*1000+i)%1e9,7))')"); const auto l = r.led; const bool pl = r.core.playing; const auto t = h.peek("tempo").toString();
			key ? r.key(n, true) : r.pad(n, true); r.run(0.12); const auto mid = js(h, extra); const auto lm = r.led[n];
			key ? r.key(n, false) : r.pad(n, false); r.run(0.12);
			const auto y = js(h, extra), t2 = h.peek("tempo").toString(); juce::String s = diffOf(a, snapOf(h));
			if (x != mid) s << " | held " << mid; if (y != x) s << " | after " << y; if (js(h, "eng.run('String(D.reduce((s,v,i)=>(s*31+v*1000+i)%1e9,7))')") != d) s << " | PATTERN"; if (pl != r.core.playing) s << " | play " << (int) r.core.playing; if (t != t2) s << " | bpm " << t2;
			printf("%s %d  led %d/%d/%d  %s\n", key ? "key" : "pad", n, l.count(n) ? l.at(n) : -1, lm, r.led[n], s.isEmpty() ? "-- nothing" : s.toRawUTF8()); r.run(1.1);
		};
		for (int y = 8; y >= 1; y--) for (int x : { 1, 2, 5, 8 }) one(y * 10 + x, false);
		for (int k : { 91, 92, 93, 94, 95, 96, 97, 98, 79, 69, 59, 49, 39, 29, 19, 89 }) one(k, true);
		if (h.errors.size()) printf("ERRORS %s\n", h.errors.joinIntoString(" | ").toRawUTF8());
		if (lay) break;
	}
	return 0;
}
