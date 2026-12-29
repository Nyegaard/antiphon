// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
// Three pages: both choirs together, and each one's own window, whole, for everything else that can be turned
#include "Plugin.h"
// words that Windows took for itself, and that Evensong uses for other things
#undef near
#undef far
#undef small
#define fam fam_of_evensong
#include "../parts/evensong/Source/Panels.h"
#undef fam

namespace an
{
class Nave : public tfui::Frame, private tf::Artist
{
public:
    Nave (Processor&, std::function<void (int)> open);
    ~Nave() override;
    void resized() override;
    static constexpr int kMost = 8 + tg::kMost;

private:
    int jobs() const override { return 0; }
    uint64_t settingsBytes() const override;
    bool begin (void*, int, int, double) override;
    bool changed() override { return false; }
    bool calm() const override { return still; }
    void job (tf::Recorder&, int, tf::Line&, int) override {}
    void band (tf::Recorder&, const tf::Buffer&, uint32_t, uint32_t, uint32_t) override;
    void tick() override;
    void forget() override { kView = {}; gpu.reset(); }
    void over (juce::Graphics&);

    Processor& proc; std::shared_ptr<tf::Gpu> gpu; tf::Kernel kView;
    evui::Look look1; evui::WordsPanel words; evui::Slip slip; juce::MidiKeyboardComponent board;
    // the sound each of them has: their own presets, and yours
    struct Sound { fam::PresetBox box; std::unique_ptr<fam::PresetMenu> menu; juce::TextButton before { "<" }, after { ">" }, all; juce::Label about; }; Sound left, right;
    void furnish (Sound&, juce::AudioProcessor&, const char* name, const char* ext, juce::String& user, int x, int page, std::function<void()> open);
    std::array<float, kMost> bright {}; double clock = 0; int frames = 0; bool still = false; float glow = 0, glowE = 0, glowT = 0;
    std::atomic<float> yaw { 0 }, tilt { 0 }; float yaw0 = 0, tilt0 = 0; std::array<float, 2> drawn {};
    juce::String said, saidBefore; float sinceSaid = 9; juce::String news; juce::uint32 newsUntil = 0;
};

class Editor : public juce::AudioProcessorEditor
{
public:
    explicit Editor (Processor&);
    ~Editor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void open (int page);                                         // 0 both, 1 Evensong, 2 Throng
    float pictureMs() const { return nave != nullptr ? nave->pictureMs() : 0.f; }
    static inline bool remembers = true;                          // the size of the window. Off in the tests
    static constexpr int kBar = 30, kW = 1100, kH = 720 + kBar;
private:
    Processor& proc; tfui::Look look; int page = -1; bool ready = false;
    std::array<juce::TextButton, 3> tabs; std::unique_ptr<Nave> nave; std::unique_ptr<juce::AudioProcessorEditor> evensong; std::unique_ptr<tg::Editor> throng;
    juce::PropertiesFile settings;
};
} // namespace an
