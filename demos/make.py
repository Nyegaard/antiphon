"""make.py: plays the presets with Together and puts them on the page in docs: each choir in a file of its own, so that the page can fade from one to the other.
   python demos/make.py [page]      page: only the files for the page, from what was played before. Needs numpy, scipy and soundfile"""
import json, os, subprocess, sys
import numpy as np, soundfile as sf
from scipy.signal import lfilter, resample_poly
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); PLAYED = os.path.join(ROOT, 'out', 'demos'); TO = os.path.join(ROOT, 'docs', 'samples'); os.makedirs(TO, exist_ok=True); os.makedirs(PLAYED, exist_ok=True)
#        preset, file, title, what it says under it, only every n-th syllable is a new one
LIST = [(7, 'miserere', 'Miserere', 'Slow and dark. Throng rolls the r.'),
        (0, 'sanctus', 'Sanctus', 'The same words at the same time, a syllable for every chord.'),
        (3, 'boys-above', 'Boys above, monks below', 'Everything from middle C up belongs to the boys.'),
        (1, 'question', 'Question and answer', 'One choir asks, the other one answers. A rest hands over.'),
        (4, 'silent-night', 'Silent night', 'In English, a syllable for every note.'),
        (9, 'angels', 'Angels and giants', 'Voices that are nearly glass, over heads two and a half times too big.'),
        (2, 'back-and-forth', 'Back and forth', 'Boys on the left, monks on the right, a chord each.'),
        (8, 'breath', 'Breath and fog', 'No words, two vowels. Air on one side, a crowd that comes in one by one on the other.'),
        (5, 'everybody', 'Everybody', 'Every singer there is.')]
def loud(x, sr):
    """LUFS after ITU-R BS.1770, with both gates"""
    b1, a1 = [1.53512485958697, -2.69169618940638, 1.19839281085285], [1, -1.69065929318241, 0.73248077421585]; b2, a2 = [1, -2, 1], [1, -1.99004745483398, 0.99007225036621]
    y = lfilter(b2, a2, lfilter(b1, a1, x, axis=0), axis=0); n = int(.4 * sr); e = np.array([(y[i:i + n] ** 2).mean(0).sum() for i in range(0, len(y) - n, n // 4)]); of = lambda v: -.691 + 10 * np.log10(v.mean() + 1e-15); e = e[-.691 + 10 * np.log10(e + 1e-15) > -70]; return of(e[-.691 + 10 * np.log10(e + 1e-15) > of(e) - 10])
page = []
for preset, name, title, words in LIST:
    if 'page' not in sys.argv: subprocess.run([os.path.join(ROOT, 'build', 'Together_artefacts', 'Release', 'Together.exe'), 'stems', 'out/demos', str(preset), '60'], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
    x = [sf.read(f'{PLAYED}/{preset}-{w}.wav')[0] for w in ('evensong', 'throng')]; sr = 48000; x = [v[int(.3 * sr):] for v in x]; mix = x[0] + x[1]; end = min(len(mix), np.flatnonzero(np.abs(mix).max(1) > 2e-3)[-1] + sr // 2)
    gain = min(10 ** ((-16 - loud(mix, sr)) / 20), .84 / np.abs(resample_poly(mix, 4, 1, axis=0)).max()); shape = []
    for v, who in zip(x, 'et'):
        v = v[:end] * gain; v[-sr:] *= np.linspace(1, 0, sr)[:, None] ** 2; sf.write(f'{TO}/{name}-{who}.mp3', v, sr, format='MP3', subtype='MPEG_LAYER_III', bitrate_mode='CONSTANT', compression_level=.5)
        n = sr // 20; e = np.array([np.sqrt((v[i:i + n] ** 2).mean()) for i in range(0, len(v), n)]); shape.append(np.clip((20 * np.log10(e + 1e-6) + 48) * 99 / 38, 0, 99).astype(int).tolist())          # twenty times a second, -48 to -10 dB
    said = [l.split() for l in open(f'{PLAYED}/{preset}-notes.txt', encoding='utf-8')]
    page.append(dict(id=name, title=title, words=words, secs=round(end / sr, 2), e=''.join('%02d' % k for k in shape[0]), t=''.join('%02d' % k for k in shape[1]), say=[[round(float(l[0]) - .3, 2), l[2]] for l in said])); print(f'{name:16} {end / sr:5.1f} s, {20 * np.log10(gain):+.1f} dB, {sum(os.path.getsize(f"{TO}/{name}-{w}.mp3") for w in "et") // 1024} KB')
json.dump(page, open(os.path.join(TO, 'samples.json'), 'w', encoding='utf-8', newline='\n'), ensure_ascii=False, separators=(',', ':'))
