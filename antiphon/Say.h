// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
// One syllable of Evensong's, told to Throng. Evensong reads the words, cuts them up and knows how they are said, sound by sound. Throng knows a spot on the vowel
// chart and eighteen things a mouth can do. What it can't do it leaves to the other choir, or does the nearest thing: people take an f for a th all the time.
#include "../parts/evensong/Source/Phones.h"
#include "../parts/throng/throng/Letters.h"

namespace an
{
struct Spot { float x, y; char ends = 0; };        // front to back, closed to open, and what it glides to in the end
inline Spot spotOf (int vowel)
{
    using namespace ev;
    switch (vowel)          // the ones of Throng's own Latin were picked by ear (a, e, i, o, u). The rest lie between them, by their two lowest resonances
    {
        case IY: return { .14f, .27f };    case IH: return { .16f, .34f };    case EY: return { .12f, .50f, 'j' }; case EH: return { .11f, .72f };
        case AE: return { .08f, .94f };    case AA: return { .72f, 1.f };     case AO: return { .95f, .84f };      case OW: return { .98f, .56f, 'w' };
        case UH: return { .88f, .22f };    case UW: return { 1.f, 0.f };      case AH: return { .62f, .86f };      case AX: return { .56f, .62f };
        case ER: return { .52f, .52f, 'q' }; case AY: return { .60f, 1.f, 'j' }; case AW: return { .55f, 1.f, 'w' }; case OY: return { .98f, .72f, 'j' };
        case EE: return { .13f, .50f };    case OH: return { 1.f, .50f };     case AAH: return { .55f, 1.f };      case OE: return { .5f, .5f };
        case YY: return { .5f, 0.f };      default: return { .55f, 1.f };
    }
}
inline const char* letterOf (int phone)
{
    using namespace ev;
    switch (phone)
    {
        case W: return "w"; case Y: return "j"; case R: return "q"; case L: return "l"; case M: return "m"; case N: return "n"; case NG: return "N";
        case P: return "p"; case B: return "b"; case T: return "t"; case D: return "d"; case K: return "k"; case G: return "g";
        case F: case TH: return "f"; case V: case DH: return "v"; case S: return "s"; case Z: return "z"; case SH: case ZH: return "S"; case HH: return "h";
        case CH: case JH: return "tS"; case TAP: return "r"; default: return "";
    }
}

// letters: with consonants. roll: how often the tongue strikes in a Latin r. stays: the vowel before goes on, on another note
inline tg::Syllable tell (const ev::Syllable& s, bool letters, int roll, bool stays, const tg::Syllable& last)
{
    if (s.hold && last.x >= 0) { auto same = last; same.on[0] = 0; same.same = true; return same; }
    tg::Syllable t; const auto spot = spotOf (s.vowel); t.x = spot.x; t.y = spot.y; t.same = stays; t.once = true; if (! letters) return t;
    const auto put = [] (char* to, int most, int& n, const char* what) { for (; *what && n < most; ++what) if (n == 0 || ! tg::twins (to[n - 1], *what)) to[n++] = *what; };
    int n = 0; if (! stays) for (int i = 0; i < s.onsets; ++i) put (t.on, 6, n, letterOf (s.onset[i]));
    n = 0; if (spot.ends) { const char glide[2] { spot.ends, 0 }; put (t.off, 3, n, glide); } for (int i = 0; i < s.codas; ++i) if (s.coda[i] != ev::HH) put (t.off, 3, n, letterOf (s.coda[i]));
    if (roll > 1) for (char& c : t.on) if (c == 'r') c = 'R'; t.roll = (float) roll; return t;
}
} // namespace an
