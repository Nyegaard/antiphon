// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Window.h"
#include "Say.h"

namespace an
{
static juce::StringArray noteNames() { juce::StringArray a; for (int k = 36; k <= 84; ++k) a.add (juce::MidiMessage::getMidiNoteName (k, true, true, 5)); return a; }        // as FL Studio calls them: middle C is C5

static std::vector<fam::Def> table()
{
    using namespace fam;
    return {
        { "between", "Between the choirs", 0.f, 2.f, 1.f, 0, Between, { "Evensong", "Both", "Throng" } },
        { "who", "Who sings", 0, 0, 0, 0, Choice, { "Everybody together", "In turns: every chord", "In turns: every word", "In turns: after every rest", "High: Evensong, low: Throng", "High: Throng, low: Evensong" } },
        { "split", "High begins at", 0, 0, 24, 0, Choice, noteNames() },
        { "ahead", "Sing ahead", 0.f, 1.f, 1.f, 0, Bool, {}, {}, true },
        { "letters", "Throng's consonants", 0.f, 1.f, 1.f, 0, Bool },
        { "roll", "Throng's r", 1.f, 5.f, 1.f, 0, Int },
        { "apart", "Apart", 0.f, 1.f, 0.35f, 0, Pct },
        { "level", "Level", -30.f, 6.f, 0.f, 0, Db },
    };
}

// ------------------------------------------------------------------ what Play plays
static const std::vector<tf::Phrase>& phrases()
{
    static const std::vector<tf::Phrase> all = []
    {
        std::vector<tf::Phrase> p; const auto chords = [] (const char* name, double turn, std::initializer_list<std::tuple<double, double, std::initializer_list<int>>> c) { tf::Phrase f { name, turn, {} }; for (auto& [at, len, keys] : c) for (int k : keys) f.notes.push_back ({ at, len - 0.015, k, .72f }); return f; };
        p.push_back (chords ("Eight chords", 32, { { 0, 4, { 45, 57, 60, 64 } }, { 4, 4, { 53, 57, 60, 65 } }, { 8, 4, { 48, 55, 60, 64 } }, { 12, 4, { 55, 59, 62, 65 } }, { 16, 4, { 50, 57, 62, 65 } }, { 20, 4, { 45, 57, 60, 64 } }, { 24, 4, { 52, 56, 59, 64 } }, { 28, 4, { 45, 57, 60, 64 } } }));
        p.push_back (chords ("Question and answer", 32, { { 0, 2, { 50, 57, 62, 65 } }, { 2, 1, { 50, 57, 62, 67 } }, { 3, 1, { 53, 57, 60, 69 } }, { 4, 2.5, { 55, 58, 62, 67 } }, { 8, 2, { 50, 57, 62, 65 } }, { 10, 1, { 48, 55, 60, 64 } }, { 11, 1, { 46, 53, 58, 62 } }, { 12, 2.5, { 45, 52, 57, 61 } },
                                                            { 16, 2, { 46, 53, 62, 65 } }, { 18, 1, { 48, 55, 60, 67 } }, { 19, 1, { 53, 57, 60, 69 } }, { 20, 2.5, { 50, 57, 62, 70 } }, { 24, 2, { 43, 55, 58, 67 } }, { 26, 1, { 45, 52, 57, 64 } }, { 27, 1, { 45, 52, 57, 61 } }, { 28, 2.5, { 38, 50, 57, 62 } } }));
        {   // Gruber, 1818. The tune on top, the chord under it. One key press for every syllable
            tf::Phrase f { "Silent night", 72, {} }; struct N { double len; int key; char chord; }; double at = 0;
            for (auto [len, key, chord] : std::initializer_list<N> { { 2, 67, 'C' }, { 1, 67, 'C' }, { 3, 64, 'C' }, { 2, 67, 'C' }, { 1, 67, 'C' }, { 3, 64, 'C' }, { 2, 74, 'G' }, { 1, 74, 'G' }, { 3, 71, 'G' }, { 2, 72, 'C' }, { 1, 72, 'C' }, { 3, 67, 'C' },
                  { 2, 69, 'F' }, { 1, 69, 'F' }, { 2, 72, 'F' }, { 1, 69, 'F' }, { 1.5, 67, 'C' }, { .5, 69, 'C' }, { 1, 67, 'C' }, { 3, 64, 'C' }, { 2, 69, 'F' }, { 1, 69, 'F' }, { 1.5, 72, 'F' }, { .5, 71, 'F' }, { 1, 69, 'F' }, { 1.5, 67, 'C' }, { .5, 69, 'C' }, { 1, 67, 'C' }, { 3, 64, 'C' },
                  { 2, 74, 'G' }, { 1, 74, 'G' }, { 1.5, 77, 'G' }, { .5, 74, 'G' }, { 1, 71, 'G' }, { 6, 72, 'C' }, { 2, 72, 'C' }, { 1, 64, 'C' }, { 1.5, 67, 'G' }, { .5, 65, 'G' }, { 1, 62, 'G' }, { 6, 60, 'C' } })
            {
                const std::array<int, 3> tones = chord == 'C' ? std::array { 0, 4, 7 } : chord == 'G' ? std::array { 7, 11, 2 } : std::array { 5, 9, 0 }; const auto keep = [&] (int k, float v) { f.notes.push_back ({ at, len * 0.985, k, v }); };
                keep (key, .8f); int found = 0; for (int k = key - 2; k > 52 && found < 2; --k) if (std::find (tones.begin(), tones.end(), k % 12) != tones.end()) { keep (k, .66f); ++found; } keep (chord == 'C' ? 48 : chord == 'G' ? 43 : 41, .7f); at += len;
            }
            p.push_back (f);
        }
        { tf::Phrase f { "Two lines", 32, {} }; for (auto [at, len, k] : { std::tuple (0., 1., 57), { 1., 1., 60 }, { 2., 1., 62 }, { 3., 1.5, 60 }, { 5., 1., 57 }, { 6., 1.4, 55 }, { 8., 1., 69 }, { 9., 1., 72 }, { 10., 1., 74 }, { 11., 1.5, 72 }, { 13., 1., 69 }, { 14., 1.4, 67 },
                  { 16., 1., 57 }, { 17., 1., 60 }, { 18., 1., 64 }, { 19., 1.5, 62 }, { 21., 1., 60 }, { 22., 1.4, 57 }, { 24., 1., 74 }, { 25., 1., 72 }, { 26., 1., 71 }, { 27., 1.5, 67 }, { 29., 1., 71 }, { 30., 1.4, 69 } }) f.notes.push_back ({ at, len * .985, k, .75f }); p.push_back (f); }
        p.push_back (chords ("Two long chords", 32, { { 0, 15.8, { 41, 53, 60, 67, 72 } }, { 16, 15.8, { 43, 55, 59, 66, 74 } } }));
        return p;
    }();
    return all;
}

// ------------------------------------------------------------------ the presets
static const std::vector<fam::Preset>& presets()
{
    static const std::vector<fam::Preset> p {
        { "Sanctus", "Both choirs, the same words at the same time. Type your own below", {} },
        { "Question and answer", "One choir asks, the other one answers, from the other side of the church", { { "who", EveryRest }, { "apart", 1 } } },
        { "Back and forth", "Boys on the left, men on the right, a chord each", { { "who", EveryChord }, { "apart", .9 } } },
        { "Boys above, monks below", "Everything from C5 up belongs to the boys", { { "who", HighLow }, { "apart", .25 } } },
        { "Silent night", "In English, a syllable for every note. Sounds that Throng cannot make are left to the others", { { "apart", .4 } } },
        { "Everybody", "Every singer there is. Hold a big chord", { { "apart", .5 } } },
        { "Father and child", "Two people, two lines. From G5 up it is the child", { { "who", HighLow }, { "split", 31 }, { "apart", .45 } } },
        { "Miserere", "Slow and dark, and Throng rolls the r", { { "roll", 3 }, { "apart", .3 } } },
        { "Breath and fog", "No words, only two vowels. Air on one side, a crowd that comes in one by one on the other", { { "letters", 0 }, { "apart", .7 } } },
        { "Angels and giants", "So high there is hardly any voice left in it, over heads two and a half times too big", { { "who", HighLow }, { "split", 21 }, { "apart", .2 } } },
        { "Word for word", "They finish each other's sentences", { { "who", EveryWord }, { "apart", 1 } } },
    };
    return p;
}
static const std::vector<Outfit>& outfits()       // in the same order
{
    static const char* const latin = "sanctus sanctus sanctus dominus deus sabaoth";
    static const std::vector<Outfit> o {
        { "Sanctus", "Sanctus", {}, {}, false, { latin, "kyrie eleison christe eleison", "dona nobis pacem", "amen" }, 0, 1.8, -1.6 },
        { "Evensong", "The choir", {}, { { "hall", .6 }, { "effort", .55 } }, false, { "kyrie eleison christe eleison", "gloria in excelsis deo", "dona nobis pacem", "amen" }, 1, 1.3, -2 },
        { "Choir Boys", "Monks", {}, {}, false, { "gloria in excelsis deo et in terra pax", latin, "dona nobis pacem", "alleluia" }, 0, 1.1, -3.6 },
        { "Choir Boys", "Monks", {}, {}, false, { "kyrie eleison", latin, "dona nobis pacem", "alleluia" }, 0, 2.4, -2.9 },
        { "Evensong", "The choir", {}, { { "hall", .45 }, { "spread", .25 } }, true, { "silent night holy night all is calm all is bright round yon virgin mother and child holy infant so tender and mild sleep in heavenly peace sleep in heavenly peace", "all is calm all is bright", "sleep in heavenly peace", "holy night" }, 2, 1.3, -1.9 },
        { "Every Key a Choir", "Forty-four", {}, {}, false, { "alleluia", "gloria", latin, "amen" }, 0, -0.9, -1.7 },
        { "Child at the Window", "One man", {}, { { "hall", .3 } }, false, { "lulla lullaby lulla lullaby", "la la la lo", "alleluia", "ninna nanna" }, 3, 3.2, 7.3 },
        { "Requiem", "Miserere", {}, {}, false, { "miserere nobis", "requiem aeternam dona eis domine", "dona nobis pacem", "amen" }, 0, 1.0, -1.9 },
        { "Nothing but Breath", "Fog", {}, {}, false, { "u a", "a", "o u", "i u" }, 4, 2.7, -1.6 },
        { "Glass Angels", "Giants", {}, {}, false, { "o a u a", "a", "o", "alleluia" }, 0, 0.6, 5 },
        { "Evensong", "Sanctus", {}, {}, false, { "dona nobis pacem", latin, "gloria in excelsis deo", "kyrie eleison" }, 1, 1.7, -1.6 },
    };
    return o;
}
static int named (juce::AudioProcessor& p, const char* what) { for (int i = 0; i < p.getNumPrograms(); ++i) if (p.getProgramName (i) == what) return i; jassertfalse; return 0; }

// ------------------------------------------------------------------ every knob of both choirs, for the host to move
struct Processor::Relay : public juce::AudioProcessorParameterWithID, private juce::AudioProcessorParameter::Listener
{
    Relay (juce::AudioProcessorParameter& p, const juce::String& id, const juce::String& called) : AudioProcessorParameterWithID (juce::ParameterID { id, 1 }, called), inner (&p) { p.addListener (this); }
    ~Relay() override { leave(); }
    void leave() { if (inner != nullptr) inner->removeListener (this); inner = nullptr; }          // before the choir goes
    float getValue() const override { return inner != nullptr ? inner->getValue() : 0.f; }
    void setValue (float v) override { if (inner == nullptr || std::abs (v - inner->getValue()) < 1e-7f) return; by = juce::Thread::getCurrentThreadId(); inner->setValue (v); inner->sendValueChangedMessageToListeners (v); by = nullptr; }
    float getDefaultValue() const override { return inner != nullptr ? inner->getDefaultValue() : 0.f; }
    int getNumSteps() const override { return inner != nullptr ? inner->getNumSteps() : AudioProcessorParameterWithID::getNumSteps(); }
    bool isDiscrete() const override { return inner != nullptr && inner->isDiscrete(); }
    bool isBoolean() const override { return inner != nullptr && inner->isBoolean(); }
    juce::String getText (float v, int most) const override { return inner != nullptr ? inner->getText (v, most) : juce::String(); }
    float getValueForText (const juce::String& t) const override { return inner != nullptr ? inner->getValueForText (t) : 0.f; }
private:
    void parameterValueChanged (int, float v) override { if (by.load() != juce::Thread::getCurrentThreadId()) sendValueChangedMessageToListeners (v); }        // turned in one of the windows. What came from the host needn't go back
    void parameterGestureChanged (int, bool begins) override { begins ? beginChangeGesture() : endChangeGesture(); }
    juce::AudioProcessorParameter* inner; std::atomic<juce::Thread::ThreadID> by { nullptr };
};

Processor::Processor()
    : fam::Base (BusesProperties().withOutput ("Out", juce::AudioChannelSet::stereo(), true), "Antiphon", table(), presets()),
      player (phrases()), wavs (*this, player.phrases, 6.0, [] { return std::make_unique<Processor>(); })
{
    throng.prompted = true; evensong.setPlayHead (&clockE); throng.setPlayHead (&clockT);
    for (auto* p : evensong.getParameters()) if (auto* w = dynamic_cast<juce::AudioProcessorParameterWithID*> (p); w != nullptr && w->paramID != "ahead" && w->paramID != "midiout") { auto* r = new Relay (*p, "ev_" + w->paramID, "Evensong: " + p->getName (60)); relays.push_back (r); addParameter (r); }
    for (auto* p : throng.getParameters()) if (auto* w = dynamic_cast<juce::AudioProcessorParameterWithID*> (p); w != nullptr && ! juce::StringArray { "ahead", "words", "consonants", "latin", "roll" }.contains (w->paramID)) { auto* r = new Relay (*p, "tg_" + w->paramID, "Throng: " + p->getName (60)); relays.push_back (r); addParameter (r); }
    throng.told.reserve (256); forE.ensureSize (8192); forT.ensureSize (8192); dress (0); aheadNow = true; evensong.dial (ev::Ahead)->put (1); throng.set ("ahead", 1);
    apvts.addParameterListener ("ahead", this); throng.apvts.addParameterListener ("ahead", this); evensong.dial (ev::Ahead)->addListener (this);
}
Processor::~Processor()
{
    evensong.dial (ev::Ahead)->removeListener (this); throng.apvts.removeParameterListener ("ahead", this); apvts.removeParameterListener ("ahead", this); cancelPendingUpdate(); for (auto* r : relays) r->leave();
}

void Processor::agree()
{
    if (std::exchange (agreeing, true)) return;
    const bool a = value (pAhead) > 0.5f, b = evensong.value (ev::Ahead) > 0.5f, c = throng.value (tg::pAhead) > 0.5f, to = a != aheadNow ? a : b != aheadNow ? b : c != aheadNow ? c : aheadNow; aheadNow = to;          // whichever was moved last
    if (a != to) set ("ahead", to ? 1.f : 0.f); if (b != to) evensong.dial (ev::Ahead)->put (to ? 1.f : 0.f); if (c != to) throng.set ("ahead", to ? 1.f : 0.f); agreeing = false;
    const int late = std::max (lateE(), lateT()); early = std::max (evensong.engine().latency(), throng.engine.latency() + throng.engine.early()) - throng.engine.latency(); if (late != getLatencySamples()) setLatencySamples (late);
}

void Processor::dress (int i)
{
    const auto& o = outfits()[(size_t) juce::jlimit (0, (int) outfits().size() - 1, i)]; const bool held = std::exchange (evensong.holdUndo, true);
    evensong.setCurrentProgram (named (evensong, o.evensong)); evensong.userPresetName.clear();
    evensong.edit ([&] (ev::Patch& p)
    {
        for (const auto& [id, v] : o.there) for (size_t k = 0; k < ev::kParams; ++k) if (std::strcmp (ev::defs()[k].id, id) == 0) p.v[k] = (float) v;
        p.v[ev::Volume] = juce::jlimit (-36.f, 12.f, p.v[ev::Volume] + (float) o.louderE);
        if (! evensong.keepWords) for (size_t v = 0; v < ev::kVerses; ++v) { p.verse[v].text = o.words[v]; p.verse[v].english = o.english; }
    }, false);
    evensong.holdUndo = held; throng.setCurrentProgram (named (throng, o.throng)); throng.userPresetName.clear(); for (const auto& [id, v] : o.here) throng.set (id, (float) v); throng.set ("level", throng.value (tg::pLevel) + (float) o.louderT); player.which = o.plays; evensong.jump (0);
}
void Processor::setCurrentProgram (int i) { if (! juce::isPositiveAndBelow (i, getNumPrograms())) return; fam::Base::setCurrentProgram (i); dress (i); }

// ------------------------------------------------------------------ saving. The two choirs save themselves; this puts what they wrote next to its own
void Processor::getStateInformation (juce::MemoryBlock& to)
{
    juce::MemoryBlock own; fam::Base::getStateInformation (own); auto x = getXmlFromBinary (own.getData(), (int) own.getSize()); if (x == nullptr) return; x->setTagName ("ANTIPHON"); x->setAttribute ("plays", player.which.load());
    const auto put = [&x] (const char* which, juce::AudioProcessor& p) { juce::MemoryBlock b; p.getStateInformation (b); if (auto y = getXmlFromBinary (b.getData(), (int) b.getSize())) x->createNewChildElement (which)->addChildElement (y.release()); }; put ("LEFT", evensong); put ("RIGHT", throng); copyXmlToBinary (*x, to);
}
void Processor::setStateInformation (const void* data, int size)
{
    auto x = getXmlFromBinary (data, size); if (x == nullptr || ! x->hasTagName ("ANTIPHON")) return;
    const auto take = [&x] (const char* which, juce::AudioProcessor& p) { if (auto* e = x->getChildByName (which)) { if (auto* y = e->getFirstChildElement()) { juce::MemoryBlock b; copyXmlToBinary (*y, b); p.setStateInformation (b.getData(), (int) b.getSize()); } x->removeChildElement (e, true); } }; take ("LEFT", evensong); take ("RIGHT", throng);
    player.which = juce::jlimit (0, (int) player.phrases.size() - 1, x->getIntAttribute ("plays")); x->removeAttribute ("plays"); x->setTagName (apvts.state.getType().toString()); juce::MemoryBlock own; copyXmlToBinary (*x, own); fam::Base::setStateInformation (own.getData(), (int) own.getSize());
    aheadNow = value (pAhead) > 0.5f; evensong.dial (ev::Ahead)->put (aheadNow ? 1.f : 0.f); throng.set ("ahead", aheadNow ? 1.f : 0.f); agree();
}
std::function<void()> Processor::keepSong()       // one of your own presets is being opened: what belongs to the song stays
{
    const bool was = std::exchange (evensong.soundOnly, true); return [this, was, back = fam::Base::keepSong()] { back(); evensong.soundOnly = was; };
}

// ------------------------------------------------------------------ audio
juce::Optional<juce::AudioPlayHead::PositionInfo> Processor::Offset::getPosition() const
{
    auto p = base; if (! p.hasValue() || from == 0) return p; const double secs = from / rate; const double bpm = p->getBpm().orFallback (120.0);
    if (p->getIsPlaying()) { if (const auto q = p->getPpqPosition()) p->setPpqPosition (*q + secs * bpm / 60); if (const auto s = p->getTimeInSamples()) p->setTimeInSamples (*s + from); if (const auto s = p->getTimeInSeconds()) p->setTimeInSeconds (*s + secs); } return p;
}
void Processor::Delay::run (float* l, float* r, int n, int by)
{
    const int size = (int) ring[0].size(); by = juce::jlimit (0, size - 1, by); float* c[2] { l, r };
    for (int i = 0; i < n; ++i) { for (size_t k = 0; k < 2; ++k) { ring[k][(size_t) at] = c[k][i]; c[k][i] = ring[k][(size_t) ((at - by + size) % size)]; } if (++at == size) at = 0; }
}
void Processor::setNonRealtime (bool yes) noexcept { fam::Base::setNonRealtime (yes); evensong.setNonRealtime (yes); throng.setNonRealtime (yes); }

void Processor::prepareToPlay (double rate, int block)
{
    sr = rate; block = juce::jmax (block, 16); for (juce::AudioProcessor* p : { (juce::AudioProcessor*) &evensong, (juce::AudioProcessor*) &throng }) { p->setNonRealtime (isNonRealtime()); p->setPlayConfigDetails (0, 2, rate, block); p->prepareToPlay (rate, block); }
    if (std::exchange (sang, false))       // Evensong's filters remember the last note through this, and it would ring in the hall. A tenth of a second of nothing, and once more
    {
        juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer none; for (int i = 0; i < (int) (rate * 0.1); i += 512) { b.clear(); clockE.read (nullptr, rate); evensong.processBlock (b, none); none.clear(); } evensong.prepareToPlay (rate, block);
    }
    bufE.setSize (2, block); bufT.setSize (2, block); delayE.clear ((int) (rate * 0.5)); delayT.clear ((int) (rate * 0.5)); has.fill (0); down = 0; lastLet = struckAt = -1e9; now = 0; stale = wasRunning = wasPlaying = false; lastBeat = 0; turn = 1; last = {}; wavs.prepare (rate, isNonRealtime());
    agree(); setLatencySamples (std::max (lateE(), lateT()));
}

static bool isDrum (const juce::MidiMessage& m) { return m.getChannel() == 10 || m.getChannel() == 16; }                                      // as Evensong has it: they nod along, or sing on the kick
static bool isKey (const juce::MidiMessage& m) { return m.isNoteOnOrOff() && ! isDrum (m) && ! (m.getNoteNumber() >= 12 && m.getNoteNumber() < 12 + ev::kVerses); }          // the four lowest C keys turn the page

void Processor::hearNow (int at, int to)
{
    if (to <= at) return; float* p[2] { bufE.getWritePointer (0, at), bufE.getWritePointer (1, at) }; juce::AudioBuffer<float> part (p, 2, to - at); clockE.from = at; evensong.processBlock (part, forE); forE.clear();
}
// Evensong gets the block in pieces that begin where keys go down. After the first sample of each piece it has made up its mind which syllable that was
void Processor::conduct (const juce::MidiBuffer& midi, int n)
{
    using namespace peek; auto& a = evensong; auto& engine = a.engine(); throng.told.clear(); forE.clear(); forT.clear(); int heard = 0;
    const int who = (int) value (pWho), high = 36 + (int) value (pSplit); const auto& kept = at<Kept> (a);
    const bool ahead = value (pAhead) > 0.5f, letters = ahead && value (pLetters) > 0.5f, chants = kept[ev::Chant] > 0.5f, vowels = chants || (int) kept[ev::WordsOn] == ev::OnlyVowels; const int roll = juce::roundToInt (value (pRoll));
    for (auto it = midi.begin(); it != midi.end();)
    {
        const int pos = juce::jlimit (0, n - 1, (*it).samplePosition); auto stop = it; bool struck = false;
        for (; stop != midi.end() && juce::jlimit (0, n - 1, (*stop).samplePosition) == pos; ++stop) if (const auto m = (*stop).getMessage(); isKey (m) && m.isNoteOn()) struck = true;
        if (struck) { hearNow (heard, pos); heard = pos; }
        const double t = (double) (now + pos) / sr; bool asked = false, fresh = false, slur = false, sings = false;
        for (; it != stop; ++it)
        {
            const auto m = (*it).getMessage(); if (! isKey (m)) { forE.addEvent (m, pos - heard); if (! isDrum (m) && ! m.isNoteOnOrOff()) forT.addEvent (m, pos); if (m.isAllNotesOff() || m.isAllSoundOff()) { has.fill (0); down = 0; } continue; }
            const auto k = (size_t) m.getNoteNumber();
            if (m.isNoteOff()) { if (has[k] & 1) forE.addEvent (m, pos - heard); if (has[k] & 2) forT.addEvent (m, pos); if (has[k] != 0) { has[k] = 0; --down; lastLet = t; } continue; }
            if (! asked)       // the first key of this moment: is it a new syllable, and whose?
            {
                asked = true; fresh = t - struckAt >= ev::Engine::kTogether - 0.001; slur = (int) kept[ev::WordsOn] == ev::AfterBreath && (down > 0 || t - lastLet < ev::Engine::kTouching);
                if (fresh) { struckAt = t; if (! slur) { const auto& verse = at<Book> (engine)[(size_t) at<VerseIs> (a)]; const bool begins = verse.count == 0 || ! verse.syllable[(size_t) (std::max (0, at<Nth> (a)) % verse.count)].inside; if (who == EveryChord || (who == EveryWord && begins) || (who == EveryRest && down == 0 && t - lastLet > 0.18)) turn ^= 1; } }
            }
            const int d = who == Everybody ? 3 : who == HighLow ? ((int) k >= high ? 1 : 2) : who == LowHigh ? ((int) k >= high ? 2 : 1) : turn == 0 ? 1 : 2; if (has[k] == 0) ++down; has[k] |= (unsigned char) d;
            if (d & 1) { if (! sings && stale) { const int many = std::max (1, at<Book> (engine)[(size_t) at<VerseIs> (a)].count); engine.jump (std::max (0, at<Nth> (a) - (fresh ? 0 : 1)) % many); stale = false; } sings = true; forE.addEvent (m, 0); }
            if (d & 2) forT.addEvent (m, pos);
        }
        if (! struck) continue;
        side = turn; if (! sings && fresh && ! slur && ! vowels) { count (a); stale = true; }         // the words go on, whoever sings them
        hearNow (pos, pos + 1); heard = pos + 1;
        if (fresh)
        {
            const auto& verse = at<Book> (engine)[(size_t) at<VerseIs> (a)]; const int w = std::max (0, at<Nth> (a) - (at<Waits> (a) > 0 ? 0 : 1)); const auto& s = verse.count > 0 ? verse.syllable[(size_t) (vowels ? 0 : w % verse.count)] : plain;
            last = tell (s, letters && ! vowels, roll, slur, last); throng.told.push_back ({ pos, last });
        }
    }
    hearNow (heard, n);
}

void Processor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals; const int n = b.getNumSamples(); if (n == 0) return; if (n > bufE.getNumSamples()) { bufE.setSize (2, n); bufT.setSize (2, n); }
    player.run (midi, n, sr, getPlayHead(), isNonRealtime()); keys.processNextMidiBuffer (midi, 0, n, true); wavs.notes (midi, getPlayHead(), isNonRealtime());
    clockE.read (getPlayHead(), sr); clockT.read (getPlayHead(), sr);
    { const auto at = tf::beatOf (getPlayHead(), sr); const bool plays = player.on; if ((at.rolling && (! wasRunning || at.at < lastBeat - 0.05)) || (plays && ! wasPlaying)) { turn = 1; struckAt = -1e9; } if (plays && ! wasPlaying) evensong.jump (0); wasRunning = at.rolling; lastBeat = at.at; wasPlaying = plays; }
    bufE.clear(); bufT.clear(); conduct (midi, n); now += n; sang = true;
    { float* p[2] { bufT.getWritePointer (0), bufT.getWritePointer (1) }; juce::AudioBuffer<float> part (p, 2, n); throng.processBlock (part, forT); }
    // both are late, each in its own way: the earlier one waits
    const int e = lateE(), t = lateT(), most = std::max (e, t); auto *el = bufE.getWritePointer (0), *er = bufE.getWritePointer (1), *tl = bufT.getWritePointer (0), *tr = bufT.getWritePointer (1); delayE.run (el, er, n, most - e); delayT.run (tl, tr, n, most - t);
    const float mix = value (pBetween), toE = juce::jmin (1.f, 2 - mix), toT = juce::jmin (1.f, mix), wide = value (pApart), loud = juce::Decibels::decibelsToGain (value (pLevel)); auto *l = b.getWritePointer (0), *r = b.getWritePointer (1); float topE = 0, topT = 0;
    for (int i = 0; i < n; ++i)
    {
        gE += (toE - gE) * 0.002f; gT += (toT - gT) * 0.002f; apart += (wide - apart) * 0.002f; level += (loud - level) * 0.002f;
        // facing each other: Evensong's far side comes over to the left, Throng's to the right. What is left of a room stays where it was
        const float over = 0.5f * apart, stays = 1 - 0.8f * apart, even = 1 / std::sqrt (0.5f * (1 + over * over + stays * stays)); const float a0 = gE * even * (el[i] + over * er[i]), a1 = gE * even * stays * er[i], b0 = gT * even * stays * tl[i], b1 = gT * even * (tr[i] + over * tl[i]);
        topE = std::max (topE, std::abs (a0) + std::abs (a1)); topT = std::max (topT, std::abs (b0) + std::abs (b1));
        const auto roof = [] (float v) { const float x = std::abs (v); return x < 0.7f ? v : std::copysign (0.7f + 0.28f * std::tanh ((x - 0.7f) / 0.28f), v); }; l[i] = roof (level * (a0 + b0)); r[i] = roof (level * (a1 + b1));
    }
    for (int c = 2; c < b.getNumChannels(); ++c) b.clear (c, 0, n); const auto fall = std::exp (-(float) n / (float) (0.25 * sr)); loudE = std::max (topE, loudE * fall); loudT = std::max (topT, loudT * fall); midi.clear(); wavs.keep (b, isNonRealtime());
}

juce::String Processor::sung()
{
    auto& e = evensong.engine(); const int v = juce::jlimit (0, ev::kVerses - 1, e.verseNow.load()), w = e.wordNow.load(); const auto& all = evensong.syllables (v); return juce::isPositiveAndBelow (w, (int) all.size()) ? juce::String::fromUTF8 (all[(size_t) w].shown) : juce::String();
}
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
} // namespace an

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new an::Processor(); }
