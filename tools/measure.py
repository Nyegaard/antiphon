"""When does the vowel of every syllable begin, in each choir? For what `Together stems` made.
   python tools/measure.py out/stems 0 [4live ...]      0 ms: on the note. Needs numpy, scipy, soundfile"""
import sys, numpy as np, soundfile as sf
from scipy.signal import butter, sosfiltfilt
folder, *names = sys.argv[1:]
def curve(x, sr):
    a = sosfiltfilt(butter(3, [500, 3000], 'band', fs=sr, output='sos'), x); w = np.hanning(int(.02 * sr)); return 10 * np.log10(np.convolve(a * a, w / w.sum(), 'same') + 1e-12)
for name in names:
    lines = [l.split() for l in open(f'{folder}/{name}-notes.txt', encoding='utf-8')]; found = {}
    for who in 'ET':
        x, sr = sf.read(f'{folder}/{name}-{who}.wav'); c = curve(x.mean(1), sr); out = []
        for at, hold, *_ in lines:
            t, hold = float(at), float(hold); q = lambda u: max(0, int((t + u) * sr)); body = c[q(min(.22, hold * .4)):q(min(.6, hold * .8))]
            if len(body) == 0 or np.median(body) < -60: out.append(np.nan); continue
            top = np.median(body); a = q(-.2); z = q(min(.24, hold * .4)); low = np.where(c[a:z] < top - 7)[0]          # backwards from the held vowel: the last moment that isn't one yet
            out.append(((a + low[-1] + 1) / sr - t) * 1000 if len(low) else np.nan)       # nan: it never gets quieter in between, so there is nothing to measure
        found[who] = np.array(out)
    e, t = found['E'], found['T']; gap = t - e; ok = ~np.isnan(gap)
    print(f'{name:8} ' + '  '.join(f'{l[2]} {a:+.0f}/{b:+.0f}' for l, a, b in zip(lines, e, t)))
    med = lambda v: float(np.nanmedian(v)) if np.any(~np.isnan(v)) else float('nan')
    print(f'{"":8} middle: Evensong {med(e):+.0f} ms, Throng {med(t):+.0f} ms; apart by {med(np.abs(gap)):.0f} ms, at most {np.nanmax(np.abs(gap)) if ok.any() else float("nan"):.0f} ({ok.sum()} of {len(gap)} syllables could be measured)')
