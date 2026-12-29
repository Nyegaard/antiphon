// How the two choirs sing together. The real plugin, played by a pretend host.
//   Together stems <folder> <preset> [secs] [rate] [block] [live]    the preset's own phrase: Evensong, Throng, and both of them mixed
//   Together words                                            does everybody get the right syllable, in every way of taking turns?
//   Together saved                                            projects come back the same, with every knob of both choirs
//   Together pages <folder>                                   pictures of the three pages while it plays
//   Together load <preset> [secs] [block]                     in real time: how long the audio thread and the card are busy
//   Together levels                                           how loud each preset is, and what each choir has in it
#include "../antiphon/Window.h"
#include "../parts/throng/tools/Music.h"
#include <avrt.h>
#pragma comment (lib, "avrt.lib")
using P = an::Processor;
static void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
static bool say (bool fine, const juce::String& what) { std::printf ("%s %s\n", fine ? "ok   " : "FAIL ", what.toRawUTF8()); std::fflush (stdout); return fine; }

struct Song : juce::AudioPlayHead
{
    double bpm = 100, beat = 0; bool runs = true;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (bpm); i.setPpqPosition (beat); i.setIsPlaying (runs); return i; }
};
struct Key { double at, len; int key; float vel; };
static std::vector<Key> phrase (P& p, int which) { std::vector<Key> v; for (auto& n : p.player.phrases[(size_t) which].notes) v.push_back ({ n.at, n.len, n.key, n.vel }); return v; }

// plays, and takes away the delay the plugin tells of
static tool::Sound play (P& p, const std::vector<Key>& keys, double secs, double rate = 48000, int block = 512, double bpm = 100, double lead = 0.5, std::function<void (double)> each = {}, bool offline = true)
{
    Song song; song.bpm = bpm; p.setPlayHead (&song); p.setNonRealtime (offline); p.setPlayConfigDetails (0, 2, rate, block); p.prepareToPlay (rate, block); pump (5); const int late = p.getLatencySamples(); const double per = 60 / bpm * rate;
    struct E { juce::int64 at; int key; float vel; }; std::vector<E> all; for (auto& k : keys) { all.push_back ({ std::llround (lead * rate + k.at * per), k.key, k.vel }); all.push_back ({ std::llround (lead * rate + (k.at + k.len) * per), k.key, 0 }); } std::stable_sort (all.begin(), all.end(), [] (const E& a, const E& b) { return a.at != b.at ? a.at < b.at : a.vel < b.vel; });
    tool::Sound out; out.sr = rate; juce::AudioBuffer<float> b (2, block); size_t next = 0; const auto end = (juce::int64) ((secs + lead) * rate) + late;
    for (juce::int64 at = 0; at < end; at += block)
    {
        song.beat = (double) at / per; juce::MidiBuffer m; for (; next < all.size() && all[next].at < at + block; ++next) m.addEvent (all[next].vel > 0 ? juce::MidiMessage::noteOn (1, all[next].key, all[next].vel) : juce::MidiMessage::noteOff (1, all[next].key), (int) (all[next].at - at));
        p.processBlock (b, m); if (each) each ((double) at / rate - lead); for (int i = 0; i < block; ++i) if (at + i >= late) { out.l.push_back (b.getSample (0, i)); out.r.push_back (b.getSample (1, i)); }
    }
    p.setPlayHead (nullptr); return out;
}
// ITU-R BS.1770, with both gates
static double loudness (const tool::Sound& s)
{
    struct Bi { double b0, b1, b2, a1, a2, x1 = 0, x2 = 0, y1 = 0, y2 = 0; double run (double x) { const double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y; } };
    std::vector<double> e (s.size() + 1, 0.); for (const auto* c : { &s.l, &s.r }) { Bi a { 1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585 }, b { 1, -2, 1, -1.99004745483398, 0.99007225036621 }; for (size_t i = 0; i < s.size(); ++i) { const double y = b.run (a.run ((*c)[i])); e[i + 1] += y * y; } }
    for (size_t i = 1; i < e.size(); ++i) e[i] += e[i - 1]; std::vector<double> m; const size_t w = 19200, h = 4800; for (size_t i = 0; i + w < e.size(); i += h) m.push_back ((e[i + w] - e[i]) / (double) w);
    double gate = std::pow (10, (-70 + 0.691) / 10); double r = 0; for (int go = 0; go < 2; ++go) { double sum = 0; int n = 0; for (double x : m) if (x > gate) { sum += x; ++n; } r = n ? sum / n : 1e-12; gate = std::max (gate, r * 0.1); } return -0.691 + 10 * std::log10 (r);
}
static void png (juce::Component& c, const juce::File& f) { f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (c.createComponentSnapshot (c.getLocalBounds(), true, 1.f), o); }

int main (int argc, char** argv)
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    juce::ScopedJuceInitialiser_GUI gui; const juce::String part = argc > 1 ? argv[1] : ""; EvensongProcessor::elsewhere = juce::File::getCurrentWorkingDirectory().getChildFile ("out/elsewhere"); an::Editor::remembers = false;
    const auto here = [&] (int i) { return juce::File::getCurrentWorkingDirectory().getChildFile (argv[i]); };
    if (part == "stems" && argc > 3)
    {
        const auto dir = here (2); dir.createDirectory(); const int preset = atoi (argv[3]); const double most = argc > 4 ? atof (argv[4]) : 20, rate = argc > 5 ? atof (argv[5]) : 48000; const int block = argc > 6 ? atoi (argv[6]) : 512; const bool live = argc > 7; const auto name = juce::String (preset) + (live ? "live" : "") + (rate != 48000 ? juce::String ((int) rate / 1000) : juce::String());
        P p; p.evensong.engine().seed (5); p.setCurrentProgram (preset); if (live) p.set ("ahead", 0); pump (30); const int which = p.player.which; const auto& f = p.player.phrases[(size_t) which]; const double bpm = which == 2 ? 88 : 100, secs = std::min (most, f.beats * 60 / bpm + 3);
        tool::Sound one[2]; for (auto& s : one) s.sr = rate; juce::int64 at = 0; const auto both = play (p, phrase (p, which), secs, rate, block, bpm, 0.5, [&] (double) { const int late = p.getLatencySamples(); for (int i = 0; i < block; ++i, ++at) if (at >= late) for (int k = 0; k < 2; ++k) { one[k].l.push_back (p.alone (k).getSample (0, i)); one[k].r.push_back (p.alone (k).getSample (1, i)); } });
        const auto keep = [&] (const char* what, const tool::Sound& s) { float peak = 0; for (size_t i = 0; i < s.size(); ++i) peak = std::max ({ peak, std::abs (s.l[i]), std::abs (s.r[i]) }); tool::save (dir.getChildFile (name + what + ".wav").getFullPathName().toStdString(), s); std::printf ("%s %s: peak %.2f\n", p.getProgramName (preset).toRawUTF8(), what, peak); }; keep ("-E", one[0]); keep ("-T", one[1]); keep ("-both", both);
        {   // and each of them where they stand in the mix: added up, these two are "both" again. For the page in docs
            const float far1 = p.value (an::pApart), over = 0.5f * far1, stays = 1 - 0.8f * far1, even = 1 / std::sqrt (0.5f * (1 + over * over + stays * stays)); tool::Sound e = one[0], t = one[1];
            for (size_t i = 0; i < e.size(); ++i) { e.l[i] = even * (one[0].l[i] + over * one[0].r[i]); e.r[i] = even * stays * one[0].r[i]; t.l[i] = even * stays * one[1].l[i]; t.r[i] = even * (one[1].r[i] + over * one[1].l[i]); } keep ("-evensong", e); keep ("-throng", t);
        }
        std::printf ("%d samples late%s\n", p.getLatencySamples(), p.throng.trouble.isNotEmpty() ? ", TROUBLE" : "");
        juce::String notes; double last = -1; int n = 0; const auto& syl = p.evensong.syllables (0); for (auto& k : phrase (p, which)) if (k.at > last + 0.01) { last = k.at; const auto& s = syl[(size_t) (n++ % (int) syl.size())]; if (0.5 + k.at * 60 / bpm < secs) notes << juce::String (0.5 + k.at * 60 / bpm, 4) << " " << juce::String (k.len * 60 / bpm, 4) << " " << juce::String::fromUTF8 (s.shown) << " " << (int) s.onsets << "\n"; } dir.getChildFile (name + "-notes.txt").replaceWithText (notes);
    }
    if (part == "words")
    {
        // four chords of two keys (one low, one high), then a rest, then four more
        std::vector<Key> keys; for (int c = 0; c < 8; ++c) for (int k : { 48, 67 }) keys.push_back ({ c + (c >= 4 ? 2. : 0.), .97, k + c % 3, .7f });
        for (int who = 0; who < 6; ++who) for (int block : { 512, 77 })
        {
            P p; p.setCurrentProgram (0); p.set ("who", (float) who); p.evensong.edit ([] (ev::Patch& q) { q.verse[0].text = "mina sanctus vela domi"; q.verse[0].english = false; }); pump (20);
            juce::StringArray heard, told; int lastE = -1; juce::String sides;
            play (p, keys, 7, 48000, block, 100, 0.2, [&] (double)
            {
                for (auto& t : p.throng.told) { juce::String s (t.word.on); s << "(" << juce::String (t.word.x, 2) << ")" << juce::String (t.word.off); told.add (s); sides << (p.side == 0 ? "E" : "T"); }
                auto& e = p.evensong.engine(); if (const int w = e.wordNow.load(); w != lastE) { lastE = w; heard.add (juce::String::fromUTF8 (p.evensong.syllables (0)[(size_t) juce::jmax (0, w)].shown)); }
            });
            std::printf ("%d %-3d  Evensong: %-34s Throng is told: %s  %s\n", who, block, heard.joinIntoString (" ").toRawUTF8(), told.joinIntoString (" ").toRawUTF8(), who > 0 && who < 4 ? sides.toRawUTF8() : "");
            say (told.size() == 8 && told[0].startsWith ("m(") && told[1].startsWith ("n(") && told[2].startsWith ("s(") && told[3].startsWith ("t(") && told[4].startsWith ("v(") && told[5].startsWith ("l(") && told[6].startsWith ("d(") && told[7].startsWith ("m("), "eight syllables, in order");
            const auto want = who == 1 ? "ETETETET" : who == 2 ? "EETTEETT" : "EEEETTTT"; if (who > 0 && who < 4) say (sides == want, juce::String ("turns: ") + want); const auto mine = who == 1 ? "mi sanc ve do" : who == 2 ? "mi na ve la" : who == 3 ? "mi na sanc tus" : "mi na sanc tus ve la do mi"; say (heard.joinIntoString (" ") == mine, juce::String ("Evensong sings: ") + mine);
        }
    }
    if (part == "saved")
    {
        juce::Random r (7);
        for (int round = 0; round < 4; ++round)
        {
            P a, b; a.setCurrentProgram (round * 3); pump (20); for (auto* q : a.getParameters()) if (! q->getName (60).containsIgnoreCase ("solo") && ! q->getName (60).containsIgnoreCase ("mute")) q->setValueNotifyingHost (r.nextFloat()); a.evensong.edit ([] (ev::Patch& q) { q.verse[2].text = "something of my own"; q.verse[2].english = true; q.said.push_back ({ "own", "oh-wen", true }); }); a.player.which = 3; pump (60);
            juce::MemoryBlock m, m2; a.getStateInformation (m); b.setStateInformation (m.getData(), (int) m.getSize()); pump (60); int off = 0; juce::String which; for (int i = 0; i < a.getParameters().size(); ++i) { auto *x = a.getParameters()[i], *y = b.getParameters()[i]; const auto is = [] (juce::AudioProcessorParameter* q) { return q->isBoolean() ? std::round (q->getValue()) : q->getValue(); }; if (std::abs (is (x) - is (y)) > 2e-3f) { ++off; which << x->getName (60) << " " << x->getValue() << "/" << y->getValue() << ", "; } }
            say (off == 0, "all " + juce::String (a.getParameters().size()) + " knobs come back" + (off ? ", but not " + which : juce::String())); say (b.evensong.words (2).text == "something of my own" && b.evensong.own().size() == a.evensong.own().size() && b.player.which == 3, "so do the words");
            const bool h = a.value (an::pAhead) > 0.5f; say (h == (a.evensong.value (ev::Ahead) > 0.5f) && h == (a.throng.value (tg::pAhead) > 0.5f) && h == (b.evensong.value (ev::Ahead) > 0.5f) && h == (b.value (an::pAhead) > 0.5f), "the three switches called Sing ahead agree"); b.getStateInformation (m2); say (std::abs ((int) m.getSize() - (int) m2.getSize()) < 200, "and it is as long the second time: " + juce::String ((int) m.getSize()) + " and " + juce::String ((int) m2.getSize()));
        }
        { P a; pump (20); a.prepareToPlay (48000, 512); const int l1 = a.getLatencySamples(); a.throng.set ("ahead", 0); pump (60); const int l2 = a.getLatencySamples(); say (a.value (an::pAhead) < 0.5f && a.evensong.value (ev::Ahead) < 0.5f && l2 < 2000 && l1 > 15000, "switched off in Throng's window it is off everywhere: " + juce::String (l1) + " samples late, then " + juce::String (l2)); a.setCurrentProgram (4); pump (60); say (a.value (an::pAhead) < 0.5f && a.getLatencySamples() == l2, "and a preset leaves it off"); a.evensong.keepWords = true; const auto was = a.evensong.words (0).text; a.setCurrentProgram (7); say (a.evensong.words (0).text == was, "Keep words keeps the words"); }
    }
    if (part == "stops")
    {
        // stop in the middle of a chord, get ready again: nobody may still be singing. And a take that is kept is what was heard
        P p; p.evensong.engine().seed (5); const auto level = [] (const juce::AudioBuffer<float>& b, int n) { return juce::Decibels::gainToDecibels (std::max (b.getRMSLevel (0, 0, n), b.getRMSLevel (1, 0, n)), -200.f); };
        play (p, { { 0, 9, 50, .8f }, { 0, 9, 57, .8f } }, 3); for (int again = 0; again < 2; ++again) { p.prepareToPlay (48000, 512); juce::AudioBuffer<float> b (2, 512); float e = -200, t = -200, all = -200; for (int i = 0; i < 90; ++i) { juce::MidiBuffer m; p.processBlock (b, m); e = std::max (e, level (p.alone (0), 512)); t = std::max (t, level (p.alone (1), 512)); if (i % 6 == 0 || i < 4) std::printf ("%.0f ", level (p.alone (0), 512)); all = std::max (all, level (b, 512)); } say (all < -90, "after stop and prepare: Evensong " + juce::String (e, 1) + " dB, Throng " + juce::String (t, 1)); }
        {   // Evensong by itself
            EvensongProcessor q; q.engine().seed (5); q.setNonRealtime (true); q.setPlayConfigDetails (0, 2, 48000, 512); q.prepareToPlay (48000, 512); juce::AudioBuffer<float> b (2, 512); for (int i = 0; i < 280; ++i) { juce::MidiBuffer m; if (i == 40) m.addEvent (juce::MidiMessage::noteOn (1, 50, .8f), 0); q.processBlock (b, m); } q.prepareToPlay (48000, 512); juce::String s; for (int i = 0; i < 90; ++i) { juce::MidiBuffer m; q.processBlock (b, m); if (i % 6 == 0 || i < 4) s << juce::String (level (b, 512), 0) << " "; } std::printf ("      Evensong alone, block by block after prepare: %s\n", s.toRawUTF8());
        }
        for (double rate : { 48000., 44100. })
        {
            P q; q.wavs.elsewhere = juce::File::getCurrentWorkingDirectory().getChildFile ("out/wavs"); q.wavs.elsewhere.createDirectory(); const auto all = play (q, { { 0, 1.2, 50, .8f }, { 15, 1.2, 50, .8f } }, 11.5, rate, 512, 100, 0.5, {}, false); q.wavs.begin (tf::Exporter::Take, 0); while (q.wavs.busy()) pump (5); juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatReader> r (w.createReaderFor (q.wavs.latest().createInputStream().release(), true)); if (! say (r != nullptr, "a take")) continue;
            juce::AudioBuffer<float> g (2, (int) r->lengthInSamples); r->read (&g, 0, g.getNumSamples(), 0, true, true); int found = -1; for (int o = 0; o + g.getNumSamples() - 3000 < (int) all.size() && found < 0; ++o) { bool same = true; for (int i = 0; i < 4000 && same; i += 1) same = std::abs (all.l[(size_t) (o + i)] - g.getSample (0, i)) < 3e-7f && std::abs (all.r[(size_t) (o + i)] - g.getSample (1, i)) < 3e-7f; if (same) found = o; }
            double off = 9; if (found >= 0) { off = 0; for (int i = 0; i < g.getNumSamples() - 3000 && found + i < (int) all.size(); ++i) off = std::max (off, (double) std::abs (all.l[(size_t) (found + i)] - g.getSample (0, i))); } say (found >= 0 && off < 3e-7, juce::String (g.getNumSamples() / rate, 2) + " s, begins " + juce::String (((double) found / rate - 0.5 - 9) * 1000, 0) + " ms after the key, and is what was heard, sample for sample");
        }
    }
    if (part == "pages" && argc > 2)
    {
        const auto dir = here (2); dir.createDirectory(); P p; p.setCurrentProgram (argc > 3 ? atoi (argv[3]) : 0); p.setPlayConfigDetails (0, 2, 48000, 512); p.prepareToPlay (48000, 512); an::Editor ed (p); p.player.on = true; if (argc > 4) { ed.addToDesktop (juce::ComponentPeer::windowHasTitleBar | juce::ComponentPeer::windowIgnoresKeyPresses); ed.setTopLeftPosition (60, 40); ed.setVisible (true); } struct A : juce::Thread { P& p; explicit A (P& q) : Thread ("audio"), p (q) {} void run() override { DWORD task = 0; AvSetMmThreadCharacteristicsW (L"Pro Audio", &task); juce::AudioBuffer<float> b (2, 512); double next = tf::nowMs(); while (! threadShouldExit()) { juce::MidiBuffer m; p.processBlock (b, m); next += 512 / 48.; while (tf::nowMs() < next) juce::Thread::sleep (1); } } } audio (p); audio.startThread (juce::Thread::Priority::highest);
        pump (1500); if (argc > 4) { for (int k : { -1, 0, 1, 2 }) { if (k >= 0) ed.open (k); const int was = p.stats.late; int frames = 0; juce::VBlankAttachment beat (&ed, [&frames] { ++frames; }); float e = 0, t = 0; for (int i = 0; i < 24; ++i) { pump (500); e = std::max (e, p.loudE.load()); t = std::max (t, p.loudT.load()); } std::printf ("%d screen refreshes; loudest Evensong %.2f, Throng %.2f; ", frames, e, t); std::printf ("%s for 12 s: %d late\n", k < 0 ? "as opened" : k == 0 ? "both" : k == 1 ? "Evensong" : "Throng", p.stats.late - was); } audio.stopThread (2000); return 0; } pump (1500); std::printf ("%d late before anything is opened\n", p.stats.late.load()); for (int k : { 1, 2, 0, 2, 0, 1, 0 }) { ed.open (k); pump (2600); const int before = p.stats.late; png (ed, dir.getChildFile ("page" + juce::String (k) + ".png")); std::printf ("page %d: %d late, and %d after the snapshot\n", k, before, p.stats.late.load()); } say (p.stats.late == 0, "the card kept up while the pages changed: " + juce::String (p.stats.late.load()) + " late, a picture took " + juce::String (ed.pictureMs(), 2) + " ms"); audio.stopThread (2000);
    }
    if (part == "load" && argc > 2)
    {
        const double secs = argc > 3 ? atof (argv[3]) : 12; const int block = argc > 4 ? atoi (argv[4]) : 512; P p; p.setCurrentProgram (atoi (argv[2])); pump (30); p.setPlayConfigDetails (0, 2, 48000, block); p.prepareToPlay (48000, block); p.player.on = true; std::vector<double> took; DWORD task = 0; AvSetMmThreadCharacteristicsW (L"Pro Audio", &task); juce::AudioBuffer<float> b (2, block); double next = tf::nowMs() + 5;
        for (int i = 0; i < (int) (secs * 48000 / block); ++i) { juce::MidiBuffer m; const double t0 = tf::nowMs(); p.processBlock (b, m); took.push_back (tf::nowMs() - t0); next += block / 48.; while (tf::nowMs() < next) { if (next - tf::nowMs() > 2.5) juce::Thread::sleep (1); else tf::breathe(); } }
        std::sort (took.begin(), took.end()); double sum = 0; for (double t : took) sum += t; float run = 0; int n = 0; for (auto& r : p.stats.run) if (r > 0) { run += r; ++n; } std::printf ("%-24s the processor %4.1f %% of the time (worst block %.1f of %.1f ms), the card %4.1f %%, %d late\n", p.getProgramName (p.getCurrentProgram()).toRawUTF8(), 100 * sum / (double) took.size() / (block / 48.), took.back(), block / 48., 100 * run / (float) juce::jmax (1, n) / p.stats.budget.load(), p.stats.late.load());
    }
    if (part == "levels")
    {
        const int from = argc > 2 ? atoi (argv[2]) : 0, to = argc > 3 ? atoi (argv[3]) : 999; P probe; for (int k = from; k < probe.getNumPrograms() && k <= to; ++k)
        {
            P p; p.evensong.engine().seed (5); p.setCurrentProgram (k); pump (20); const int which = p.player.which; tool::Sound one[2]; double is[3]; const double bpm = which == 2 ? 88 : 100;
            is[2] = loudness (play (p, phrase (p, which), 17, 48000, 512, bpm, 0.5, [&] (double) { for (int i = 0; i < 512; ++i) for (int c = 0; c < 2; ++c) { one[c].l.push_back (p.alone (c).getSample (0, i)); one[c].r.push_back (p.alone (c).getSample (1, i)); } })); for (int c = 0; c < 2; ++c) is[c] = loudness (one[c]);
            std::printf ("%2d %-24s Evensong %6.1f  Throng %6.1f  both %6.1f LUFS\n", k, probe.getProgramName (k).toRawUTF8(), is[0], is[1], is[2]); std::fflush (stdout);
        }
    }
    return 0;
}
