// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Window.h"
#include "an_view.h"
#define fam fam_of_evensong
#include "../parts/evensong/Source/PluginEditor.h"
#undef fam

namespace an
{
static const tfui::Palette kPalette { evui::col::bg, evui::col::panel, evui::col::line, evui::col::text, evui::col::muted, evui::col::accent, evui::col::cool };

struct alignas (256) ViewSettings
{
    float eye[4], ahead[4], right[4], up[4]; float lens, time, frame; uint32_t count; float all, turnE, turnT, spare;
    struct { float at[4], tint[4]; } lamp[Nave::kMost];
};
static_assert (Nave::kMost == 52, "an_view.hlsl counts them as well");

// ------------------------------------------------------------------ both choirs
Nave::Nave (Processor& p, std::function<void (int)> open)
    : tfui::Frame (p, kPalette, "ANTIPHON", ".antiphon", p.stats, [&p] { return "Evensong and Throng, " + juce::String (juce::roundToInt (p.getLatencySamples() * 1000.0 / juce::jmax (1.0, p.getSampleRate()))) + " ms behind the keys"; }),
      proc (p), words (p.evensong, [this] (const juce::String& s) { news = s; newsUntil = juce::Time::getMillisecondCounter() + 7000; }), board (p.keys, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    const int y = kH - kSill + 26; int x = 6; const auto knob = [&] (const char* id, const char* word, int w, const char* tip) { put<tfui::Knob> ({ x, y, w, 100 }, id, word, tip); x += w; };
    heading ("Both of them", 14, 200);
    knob ("between", "Who you hear", 78, "Evensong on the left, Throng on the right. In the middle both are as loud as they are by themselves");
    knob ("apart", "Apart", 48, "0: both all over the place. 100%: they face each other, Evensong on your left and Throng on your right");
    knob ("roll", "Roll r", 48, "How often the tongue strikes in Throng's Latin r. 1 is a single tap, 3 rolls, 5 shows off");
    knob ("level", "Level", 48, "How loud all of it is");
    x += 8; put<tfui::Choice> ({ x, y - 2, 208, 28 }, "who", "", "Together, or in turns: a chord each, a word each, or question and answer, where a rest hands over to the other choir. High and low: each has a part of the keyboard. The words go on, whoever sings them");
    put<tfui::Choice> ({ x, y + 25, 208, 28 }, "split", "", "The lowest key that counts as high. Only for the two choices that share out the keyboard");
    put<tfui::Toggle> ({ x, y + 53, 208, 24 }, "letters", "Throng says the consonants too", "Off: Throng only sings the vowels, and what you understand comes from Evensong. When Sing ahead is off this is always so, or the vowels would not meet");
    const int soundsAt = x + 230, each = (kW - soundsAt - 10) / 2;
    heading ("Evensong's sound", soundsAt, each); furnish (left, p.evensong, "Evensong", ".evpreset", p.evensong.userPresetName, soundsAt, each - 14, [open] { open (1); });
    heading ("Throng's sound", soundsAt + each, each); furnish (right, p.throng, "Throng", ".throng", p.throng.userPresetName, soundsAt + each, each - 14, [open] { open (2); });
    // another sound for Evensong is only that here: the words are for both of them
    left.box.onPick = [this, was = left.box.onPick] (int id) { auto& e = proc.evensong; const bool keeps = std::exchange (e.keepWords, true), sound = std::exchange (e.soundOnly, true); was (id); e.keepWords = keeps; e.soundOnly = sound; };
    const auto step = [this] (int by) { auto& e = proc.evensong; const bool keeps = std::exchange (e.keepWords, true), sound = std::exchange (e.soundOnly, true); left.menu->step (by); e.keepWords = keeps; e.soundOnly = sound; }; left.before.onClick = [step] { step (-1); }; left.after.onClick = [step] { step (1); };

    addPlay (p.player.on, p.player.which, [&p] { juce::StringArray a; for (auto& f : p.player.phrases) a.add (f.name); return a; }(), "Plays something by itself, so you have both hands free. It follows the tempo of your song, and never ends up in an export");
    addWav (p.wavs);
    put<tfui::Toggle> ({ 772, 59, 96, 22 }, "ahead", "Sing ahead", "For a song that is written down, and on by default: they know what comes, so the consonants begin before the beat and the vowels of both choirs land on it. It costs a third of a second, which your program makes up for. Switch it off to play by hand: then Throng leaves the consonants to Evensong");
    words.setLookAndFeel (&look1); slip.setLookAndFeel (&look1); addAndMakeVisible (words); words.setBounds (8, kH - kSill - 100, kW - 16, 92); addChildComponent (slip); slip.setBounds (0, 0, kW, kH); words.onAsk = [this] (evui::Slip::Question q) { slip.ask (std::move (q)); slip.toFront (false); };

    board.setAvailableRange (24, 96); board.setKeyWidth ((float) (kW - 32) / 43.f); board.setScrollButtonsVisible (false); board.setMidiChannel (1); board.setVelocity (0.7f, true); board.setOctaveForMiddleC (5); using K = juce::MidiKeyboardComponent;
    for (auto [id, c] : std::initializer_list<std::pair<int, juce::Colour>> { { K::whiteNoteColourId, juce::Colour (0xffd9d2c4) }, { K::blackNoteColourId, juce::Colour (0xff16131d) }, { K::keyDownOverlayColourId, pal.warm.withAlpha (0.8f) }, { K::mouseOverKeyOverlayColourId, pal.warm.withAlpha (0.3f) }, { K::keySeparatorLineColourId, juce::Colour (0xff6e6678) }, { K::shadowColourId, juce::Colours::transparentBlack }, { K::textLabelColourId, juce::Colour (0xff5b5368) } }) board.setColour (id, c);
    board.setWantsKeyboardFocus (false); addAndMakeVisible (board); board.setBounds (16, kH - 46, kW - 32, 38);

    canvas.down = [this] (const juce::MouseEvent&) { yaw0 = yaw; tilt0 = tilt; }; canvas.twice = [this] { yaw = 0; tilt = 0; };
    canvas.drag = [this] (const juce::MouseEvent& e) { yaw = juce::jlimit (-0.7f, 0.7f, yaw0 - (float) e.getDistanceFromDragStartX() * 0.002f); tilt = juce::jlimit (-0.25f, 0.6f, tilt0 + (float) e.getDistanceFromDragStartY() * 0.002f); };
    canvas.over = [this] (juce::Graphics& g) { over (g); }; canvas.missing = proc.throng.trouble; tick(); if ((gpu = tf::Gpu::get()) != nullptr) canvas.begin (gpu, *this);
}
Nave::~Nave() { canvas.end(); words.setLookAndFeel (nullptr); slip.setLookAndFeel (nullptr); left.menu.reset(); right.menu.reset(); }
void Nave::resized() { tfui::Frame::resized(); }

void Nave::furnish (Sound& s, juce::AudioProcessor& p, const char* who, const char* ext, juce::String& user, int x, int w, std::function<void()> open)
{
    const int y = kH - kSill + 30; for (juce::Component* c : { (juce::Component*) &s.box, (juce::Component*) &s.before, (juce::Component*) &s.after, (juce::Component*) &s.all, (juce::Component*) &s.about }) addAndMakeVisible (c);
    s.menu = std::make_unique<fam::PresetMenu> (p, s.box, *this, who, ext, user, fam::PresetMenu::Look { kPalette.ink, kPalette.sill, kPalette.text, kPalette.muted, kPalette.warm });
    s.before.setBounds (x, y, 22, 25); s.box.setBounds (x + 25, y, w - 50, 25); s.after.setBounds (x + w - 22, y, 22, 25); s.about.setBounds (x - 4, y + 27, w + 8, 34); s.all.setBounds (x, y + 66, w, 24); s.all.setButtonText (juce::String ("All of ") + who + "'s knobs"); s.all.onClick = std::move (open); s.all.setTooltip (juce::String (who) + "'s own window. Everything in it works here as well");
    s.before.onClick = [&s] { s.menu->step (-1); }; s.after.onClick = [&s] { s.menu->step (1); }; s.box.setTooltip (juce::String ("The sounds that ") + who + " comes with, and the ones you saved there"); s.about.setFont (tfui::font (12.f)); s.about.setColour (juce::Label::textColourId, kPalette.muted); s.about.setJustificationType (juce::Justification::topLeft); s.about.setInterceptsMouseClicks (false, false); s.about.setMinimumHorizontalScale (0.9f);
}
void Nave::tick()
{
    canvas.missing = proc.throng.trouble; words.sync(); left.menu->sync(); right.menu->sync(); left.about.setText (proc.evensong.about(), juce::dontSendNotification); right.about.setText (proc.throng.userPresetName.isEmpty() ? proc.throng.presetAbout() : "", juce::dontSendNotification);
    const auto s = proc.loudE + proc.loudT > 0.003f ? proc.sung() : juce::String(); if (s != said) { if (s.isNotEmpty()) sinceSaid = 0; said = s; } sinceSaid += 1 / 15.f; canvas.repaint();
}
void Nave::over (juce::Graphics& g)
{
    // the syllable, under the window
    if (said.isNotEmpty()) { const float a = juce::jlimit (0.f, 1.f, 0.35f + 0.65f * std::exp (-sinceSaid * 1.6f)); g.setFont (evui::serif (46.f)); g.setColour (juce::Colour (0xff0a0911).withAlpha (0.45f * a)); g.drawText (said, juce::Rectangle<int> (0, 324, kW, 62).translated (2, 2), juce::Justification::centred); g.setColour (pal.text.withAlpha (a)); g.drawText (said, 0, 324, kW, 62, juce::Justification::centred); }
    const int who = (int) proc.value (pWho); const bool turns = who >= EveryChord && who <= EveryRest; const float e = ! turns || proc.side == 0 ? 0.85f : 0.35f, t = ! turns || proc.side == 1 ? 0.85f : 0.35f; g.setFont (evui::serif (19.f)); g.setColour (pal.warm.withAlpha (e)); g.drawText ("Evensong", 22, 384, 200, 24, juce::Justification::centredLeft); g.setColour (pal.cool.withAlpha (t)); g.drawText ("Throng", kW - 222, 384, 200, 24, juce::Justification::centredRight);
    if (juce::Time::getMillisecondCounter() < newsUntil) { g.setFont (tfui::font (13.f)); g.setColour (pal.text.withAlpha (0.8f)); g.drawText (news, 230, 398, kW - 460, 20, juce::Justification::centred); }
}

uint64_t Nave::settingsBytes() const { return sizeof (ViewSettings); }
void Nave::band (tf::Recorder& r, const tf::Buffer& to, uint32_t w, uint32_t y, uint32_t rows)
{
    if (! kView && gpu != nullptr) kView = gpu->kernel (g_an_view, sizeof (g_an_view));
    if (! kView) return;
    r.use (kView); r.write (0, to); r.number (0, y); r.number (1, rows); r.number (2, w); r.number (3, (uint32_t) canvas.painter->size().y); r.run ((w + 7) / 8, (rows + 7) / 8);
}
bool Nave::begin (void* to, int, int, double dt)
{
    clock = std::fmod (clock + dt, 4000.0); frames = (frames + 1) % 4096; auto& s = *static_cast<ViewSettings*> (to); std::memset (&s, 0, sizeof (s)); const float soon = 1 - std::exp (-(float) dt * 14.f), slow = 1 - std::exp (-(float) dt * 3.f); bool moving = false; float sum = 0;
    const auto put = [&] (int k, float x, float y, float z, float loud, float r, float g, float b, float size)
    {
        auto& now = bright[(size_t) k]; now += (juce::jlimit (0.f, 1.3f, loud) - now) * soon; moving = moving || now > 0.004f; sum += now * size; auto& l = s.lamp[k]; l.at[0] = x; l.at[1] = y; l.at[2] = z; l.at[3] = now * size * 4; l.tint[0] = r; l.tint[1] = g; l.tint[2] = b; l.tint[3] = size;
    };
    auto& e = proc.evensong.engine(); for (int k = 0; k < 8; ++k) put (k, k & 1 ? -2.62f : -2.1f, 1.7f + (float) k * 0.92f, k & 1 ? 1.62f : 1.36f, std::sqrt (std::max (0.f, e.watch[(size_t) k].level.load())) * proc.shownE(), 1.f, 0.66f, 0.30f, 0.155f);
    // Throng's stand four deep, and the first ones to sing stand in front
    for (int k = 0; k < tg::kMost; ++k)
    {
        const int row = k % 4, col = k / 4; const auto& v = proc.throng.engine.seen[(size_t) k]; const bool him = v.body.load() == 1; const float jig = 0.09f * std::sin ((float) k * 2.7f);
        put (8 + k, 2.0f + (float) row * 0.34f, 1.35f + (float) col * 0.66f + (row & 1 ? 0.33f : 0.f) + jig, 1.26f + (float) row * 0.17f, v.on ? v.loud * proc.shownT() : 0.f, him ? 1.f : 0.38f, him ? 0.42f : 0.62f, him ? 0.20f : 1.f, 0.085f);
    }
    s.count = kMost; const float all = juce::jlimit (0.f, 1.f, sum * 0.75f); moving = moving || std::abs (all - glow) > 0.002f; glow += (all - glow) * slow; s.all = glow;
    const float a = yaw, t = 0.085f + tilt, dir[3] { std::sin (a) * std::cos (t), std::cos (a) * std::cos (t), std::sin (t) }; s.lens = 0.95f; s.eye[0] = 0; s.eye[1] = -1.6f; s.eye[2] = 1.95f; for (int k = 0; k < 3; ++k) s.ahead[k] = dir[k];
    s.right[0] = std::cos (a); s.right[1] = -std::sin (a); s.up[0] = -std::sin (a) * std::sin (t); s.up[1] = -std::cos (a) * std::sin (t); s.up[2] = std::cos (t); s.time = (float) clock; s.frame = (float) frames;
    const std::array<float, 2> looks { a, t }; moving = moving || looks != drawn; drawn = looks; still = ! moving; return true;
}

// ------------------------------------------------------------------ the window around the three pages
static juce::PropertiesFile::Options settingsFile() { juce::PropertiesFile::Options o; o.applicationName = o.folderName = "Antiphon"; o.filenameSuffix = ".settings"; o.osxLibrarySubFolder = "Application Support"; o.millisecondsBeforeSaving = 800; return o; }
Editor::Editor (Processor& p) : AudioProcessorEditor (&p), proc (p), look (kPalette), settings (settingsFile())
{
    setLookAndFeel (&look); EvensongEditor::remembers = false; const char* const names[3] { "Both choirs", "Evensong", "Throng" }; const char* const tips[3] { "The words, who sings when, and which sound each choir has", "Everything Evensong can do. Its Play lets it sing alone", "Everything Throng can do. Its Play lets it sing alone. The words come from Evensong" };
    for (int k = 0; k < 3; ++k) { auto& t = tabs[(size_t) k]; t.setButtonText (names[k]); t.setTooltip (tips[k]); t.setWantsKeyboardFocus (false); t.setClickingTogglesState (false); t.onClick = [this, k] { open (k); }; addAndMakeVisible (t); }
    open (0); setResizable (true, true); setResizeLimits (kW, kH, 3840, 2160); setSize (juce::jlimit (kW, 3840, remembers ? settings.getIntValue ("width", kW) : kW), juce::jlimit (kH, 2160, remembers ? settings.getIntValue ("height", kH) : kH)); ready = true;
}
Editor::~Editor() { nave.reset(); throng.reset(); evensong.reset(); setLookAndFeel (nullptr); }
void Editor::open (int k)
{
    if (k == page) return; page = k; nave.reset(); throng.reset(); evensong.reset();                  // one picture at a time: the card has singing to do
    if (k == 0) { nave = std::make_unique<Nave> (proc, [safe = juce::Component::SafePointer<Editor> (this)] (int to) { juce::MessageManager::callAsync ([safe, to] { if (safe != nullptr) safe->open (to); }); }); addAndMakeVisible (*nave); }
    else if (k == 1) { evensong.reset (proc.evensong.createEditorIfNeeded()); addAndMakeVisible (*evensong); }
    else { throng = std::make_unique<tg::Editor> (proc.throng); addAndMakeVisible (*throng); for (auto* c : throng->getChildren()) if (auto* b = dynamic_cast<juce::MidiKeyboardComponent*> (c)) b->setOctaveForMiddleC (5); }       // one name for every key, whichever page
    for (int i = 0; i < 3; ++i) tabs[(size_t) i].setToggleState (i == k, juce::dontSendNotification); resized();
}
void Editor::paint (juce::Graphics& g) { g.fillAll (kPalette.ink); g.setColour (kPalette.sill); g.fillRect (0, 0, getWidth(), kBar); g.setColour (kPalette.line); g.drawHorizontalLine (kBar - 1, 0.f, (float) getWidth()); }
void Editor::resized()
{
    for (int k = 0; k < 3; ++k) tabs[(size_t) k].setBounds (10 + k * 116, 3, 112, kBar - 6); const auto r = getLocalBounds().withTrimmedTop (kBar);
    if (evensong != nullptr) evensong->setBounds (r);
    if (juce::Component* c = nave != nullptr ? (juce::Component*) nave.get() : (juce::Component*) throng.get())          // these two have one size, and are stretched
    {
        const float s = juce::jmin ((float) r.getWidth() / (float) c->getWidth(), (float) r.getHeight() / (float) c->getHeight()); c->setTransform (juce::AffineTransform::scale (s).translated ((float) r.getX() + 0.5f * ((float) r.getWidth() - s * (float) c->getWidth()), (float) r.getY() + 0.5f * ((float) r.getHeight() - s * (float) c->getHeight())));
    }
    if (ready && remembers) { settings.setValue ("width", getWidth()); settings.setValue ("height", getHeight()); }
}
} // namespace an
