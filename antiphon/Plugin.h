// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
// Two choirs, one song. Evensong and Throng are in here whole, each with every knob it has. Antiphon gives them the same notes at the same moment, has Evensong
// read the words and tells Throng which syllable falls where, lets them sing together or in turns, and mixes them.
#include "Peek.h"
#include "../parts/throng/throng/Plugin.h"

namespace an
{
enum Index { pBetween, pWho, pSplit, pAhead, pLetters, pRoll, pApart, pLevel };
enum Who { Everybody, EveryChord, EveryWord, EveryRest, HighLow, LowHigh };

// a preset is more than the knobs of this plugin: which sound each choir has, what is turned there, and what they sing
struct Outfit { const char *evensong, *throng; std::vector<std::pair<const char*, double>> there, here; bool english; const char* words[4]; int plays; double louderE = 0, louderT = 0; };          // dB, so that both choirs weigh the same when the knob between them is in the middle

class Processor : public fam::Base, private juce::AudioProcessorValueTreeState::Listener, private juce::AudioProcessorParameter::Listener, private juce::AsyncUpdater
{
public:
    Processor();
    ~Processor() override;
    void prepareToPlay (double, int) override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void setNonRealtime (bool) noexcept override;
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    bool acceptsMidi() const override { return true; }
    double getTailLengthSeconds() const override { return std::max (evensong.getTailLengthSeconds(), throng.getTailLengthSeconds()); }
    juce::AudioProcessorEditor* createEditor() override;
    void setCurrentProgram (int) override;
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    std::function<void()> keepSong() override;
    juce::String ailing() const override { return throng.ailing(); }
    int pickup() const override { return value (pAhead) > 0.5f ? early.load() : 0; }

    EvensongProcessor evensong; tg::Processor throng;
    tf::Stats& stats { throng.stats };                          // what the card is doing
    tf::Player player; juce::MidiKeyboardState keys; tf::Exporter wavs;
    std::atomic<int> side { 0 };                                // whose turn it is, for the window
    std::atomic<float> loudE { 0 }, loudT { 0 };
    float shownE() const { return juce::jmin (1.f, 2 - value (pBetween)); } float shownT() const { return juce::jmin (1.f, value (pBetween)); }
    const juce::AudioBuffer<float>& alone (int who) const { return who == 0 ? bufE : bufT; }          // what each choir sang in the last block, before the mix. For the checks
    struct {} engine; std::atomic<bool>& ready = throng.ready; juce::String& trouble = throng.trouble;          // under the names every plugin of the family has, for tools/Host.cpp
    juce::String sung();                                        // the syllable being sung, for the window

private:
    struct Relay;
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void parameterValueChanged (int, float) override { triggerAsyncUpdate(); }
    void parameterGestureChanged (int, bool) override {}
    void handleAsyncUpdate() override { agree(); }
    void agree();                                               // the three switches called Sing ahead are one
    void dress (int program);
    int lateE() { return evensong.value (ev::Ahead) > 0.5f ? evensong.engine().latency() : 0; }
    int lateT() { return throng.engine.latency() + throng.pickup(); }

    // the audio thread
    void conduct (const juce::MidiBuffer&, int n);
    void hearNow (int at, int to);                              // Evensong sings from one sample to another
    struct Offset : juce::AudioPlayHead                         // the host's clock, for a block that began a little later
    {
        juce::AudioPlayHead* host = nullptr; juce::Optional<PositionInfo> base; int from = 0; double rate = 48000;
        void read (juce::AudioPlayHead* h, double sr) { host = h; rate = sr; from = 0; base = h != nullptr ? h->getPosition() : juce::Optional<PositionInfo>(); }
        juce::Optional<PositionInfo> getPosition() const override;
    } clockE, clockT;
    juce::AudioBuffer<float> bufE, bufT; juce::MidiBuffer forE, forT;
    std::array<unsigned char, 128> has {};                      // who has each key: 1 Evensong, 2 Throng
    bool stale = false, sang = false, wasRunning = false, wasPlaying = false; double lastBeat = 0, lastLet = -1e9, struckAt = -1e9; juce::int64 now = 0; int down = 0, turn = 1; tg::Syllable last; ev::Syllable plain;       // stale: a syllable went by that Evensong didn't sing
    struct Delay { std::array<std::vector<float>, 2> ring; int at = 0; void clear (int most) { for (auto& r : ring) r.assign ((size_t) most, 0.f); at = 0; } void run (float* l, float* r, int n, int by); } delayE, delayT;
    float gE = 1, gT = 1, apart = 0.35f, level = 1; double sr = 48000;
    std::atomic<int> early { 0 }; bool aheadNow = true; bool agreeing = false;
    std::vector<Relay*> relays;
};
} // namespace an
