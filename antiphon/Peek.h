// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
// Evensong's plugin counts syllables along with its engine, and keeps that to itself. Antiphon has to know the count in the middle of a block, so it looks in here.
// Nothing in Evensong is changed for it. If one of these ever gets another name there, this file stops compiling, which is the right moment to hear of it.
#include "../parts/evensong/Source/PluginProcessor.h"

namespace an::peek
{
template <class Tag, typename Tag::Is M> struct Open { friend typename Tag::Is opened (Tag) { return M; } };
#define AN_PEEK(Tag, Class, Type, member) struct Tag { using Is = Type Class::*; friend Is opened (Tag); }; template struct Open<Tag, &Class::member>;
AN_PEEK (Nth, EvensongProcessor, int, nth)                      // the syllable the next key gets, counted from where the words began
AN_PEEK (VerseIs, EvensongProcessor, int, verseIs)
AN_PEEK (KeysDown, EvensongProcessor, int, keysDown)
AN_PEEK (Waits, EvensongProcessor, int, waits)                  // keys that wait a millisecond for another verse
AN_PEEK (GestureAt, EvensongProcessor, double, gestureAt)       // when the last syllable was struck, s
AN_PEEK (LastOff, EvensongProcessor, double, lastOff)
AN_PEEK (Rate, EvensongProcessor, double, sr)
AN_PEEK (Ticks, EvensongProcessor, juce::int64, ticks)
AN_PEEK (Kept, EvensongProcessor, ev::Values, kept)             // the knobs as the audio thread has them
AN_PEEK (Book, ev::Engine, ev::Songbook, book)                  // the words as the audio thread has them
#undef AN_PEEK
struct Gesture { using Is = int (EvensongProcessor::*) (bool); friend Is opened (Gesture); }; template struct Open<Gesture, &EvensongProcessor::gesture>;

template <class Tag, class Whose> decltype (auto) at (Whose& w) { return (w.*opened (Tag {})); }
inline double seconds (EvensongProcessor& p) { return (double) at<Ticks> (p) / at<Rate> (p); }
inline void count (EvensongProcessor& p) { (p.*opened (Gesture {})) (false); }       // a syllable goes by that Evensong doesn't sing
} // namespace an::peek
