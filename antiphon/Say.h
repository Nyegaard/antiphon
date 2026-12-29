// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
// One syllable of Evensong's, told to Throng. Evensong reads the words, cuts them up and knows how they are said, sound by sound. Throng knows a spot on the vowel
// chart and eighteen things a mouth can do. What it can't do it leaves to the other choir, or does the nearest thing: people take an f for a th all the time.
#include "../parts/evensong/Source/Phones.h"
#include "../parts/throng/throng/Letters.h"

namespace an
{
struct Spot { float x, y, hx, hy; char ends = 0; };        // front to back, closed to open, his and then hers, and what it glides to in the end
inline Spot spotOf (int vowel)
{
    using namespace ev;
    switch (vowel)
    {
        // The vowels of English, which Evensong asks for only where a text is read as English. The chart is laid out by his mouth and hers, not by what comes out of them, and most of his still sounds like oo or ee when it is
        // three quarters open. So these are the spots whose two lowest resonances lie nearest to those of 19 people singing "Row, row, row your boat" (VocalSet by Wilkins, Seetharaman, Wahl and Pardo, 2018, CC BY 4.0). Those that song hasn't got lie between them
        case IY: return { .14f, .27f, .14f, .27f }; case IH: return { .13f, .78f, .1f, .38f }; case EY: return { .1f, .9f, .12f, .52f, 'j' };
        case EH: return { .2f, 1, .2f, .82f }; case AE: return { .32f, 1, .2f, 1 }; case AA: return { .72f, 1, .72f, 1 };
        case AO: return { .8f, 1, .92f, .8f }; case OW: return { .83f, 1, .87f, .62f, 'w' }; case UH: return { .85f, .6f, .88f, .3f };
        case UW: return { 1, 0, 1, 0 }; case AH: return { .58f, 1, .6f, .82f }; case AX: return { .44f, .84f, .4f, .72f };
        case ER: return { .46f, .84f, .48f, .62f, 'q' }; case AY: return { .52f, 1, .52f, 1, 'j' }; case AW: return { .56f, 1, .52f, 1, 'w' };
        case OY: return { .8f, 1, .92f, .78f, 'j' };
        // those of Latin and the like, as they were picked by ear for Throng itself. IY and UW are the same in both
        case EE: return { .13f, .5f, .13f, .5f }; case OH: return { 1, .5f, 1, .5f }; case AAH: return { .55f, 1, .55f, 1 }; case OE: return { .5f, .5f, .5f, .5f }; case YY: return { .5f, 0, .5f, 0 };
        default: return { .55f, 1, .55f, 1 };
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
    tg::Syllable t; const auto spot = spotOf (s.vowel); t.x = spot.x; t.y = spot.y; t.hx = spot.hx; t.hy = spot.hy; t.flows = s.english; t.same = stays; t.once = true; if (! letters) return t;
    const auto put = [] (char* to, int most, int& n, const char* what) { for (; *what && n < most; ++what) if (n == 0 || ! tg::twins (to[n - 1], *what)) to[n++] = *what; };
    int n = 0; if (! stays) for (int i = 0; i < s.onsets; ++i) put (t.on, 6, n, letterOf (s.onset[i]));
    n = 0; if (spot.ends) { const char glide[2] { spot.ends, 0 }; put (t.off, 3, n, glide); } for (int i = 0; i < s.codas; ++i) if (s.coda[i] != ev::HH) put (t.off, 3, n, letterOf (s.coda[i]));
    if (roll > 1) for (char& c : t.on) if (c == 'r') c = 'R'; t.roll = (float) roll; return t;
}
} // namespace an
