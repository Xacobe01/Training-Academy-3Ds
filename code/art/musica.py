"""Compone y sintetiza la musica de la app. Todo es propio: melodias, acordes e instrumentos.

Suena "a DS" porque trabaja como ella: cada instrumento es una muestra corta (aqui sintetizada,
nunca sacada de un juego) comprimida en ADPCM de 4 bits, con un bucle de pocos ciclos, que se toca
mas aguda o mas grave sin suavizar, sin reverberacion y con cada pista colocada a un lado.

Uso: python3 art/musica.py [carpeta_para_escuchar]   (necesita numpy y gcc)
Deja romfs/*.adp y, si se pide, los .wav para oirlos en el ordenador.
"""
import os
import subprocess
import sys
import tempfile
import wave
from concurrent.futures import ProcessPoolExecutor
from functools import lru_cache
from multiprocessing import get_context

import numpy as np

RATE = 32000
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', 'romfs')
rng = np.random.default_rng(7)
STEP = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}


def midi(n):
    s = STEP[n[0]] + n.count('#') - n[1:].count('b')
    return s + 12 * (int(n[-1]) + 1)


def hz(m):
    return 440 * 2 ** ((m - 69) / 12)


CHORDS = {'': (0, 4, 7), 'm': (0, 3, 7), '7': (0, 4, 7, 10), 'm7': (0, 3, 7, 10), 'maj7': (0, 4, 7, 11),
          '6': (0, 4, 7, 9), 'm6': (0, 3, 7, 9), 'dim7': (0, 3, 6, 9)}


def chord(name):
    k = 2 if len(name) > 1 and name[1] in '#b' else 1
    return midi(name[:k] + '3') % 12, CHORDS[name[k:]]


def voicing(name, low=55):
    """El acorde con las notas juntas, a partir de una altura: asi las manos se mueven poco."""
    r, iv = chord(name)
    return sorted(low + (r + i - low) % 12 for i in iv)


# ---------- Muestras ----------
STEPS = [min(32767, int(7 * 1.1 ** i)) for i in range(89)]


def crunch(x):
    """Ida y vuelta por un ADPCM de 4 bits: el grano de las muestras de la DS."""
    out, p, i = np.empty(len(x)), 0, 20
    for k, v in enumerate((np.clip(x, -1, 1) * 32767).astype(int).tolist()):
        s = STEPS[i]
        d = v - p
        n = min(7, abs(d) * 4 // s)
        p = max(-32767, min(32767, p + (1 if d >= 0 else -1) * (s * (2 * n + 1) >> 3)))
        i = max(0, min(88, i + (-1, -1, -1, -1, 2, 4, 6, 8)[n]))
        out[k] = p
    return out / 32767


def band(x, lo, hi, soft=.25):
    """Filtro por frecuencias, con bordes suaves."""
    f = np.fft.rfftfreq(2 * len(x), 1 / RATE) + 1e-6
    g = 1 / (1 + (lo / f) ** (1 / soft)) / (1 + (f / hi) ** (1 / soft))
    return np.fft.irfft(np.fft.rfft(x, 2 * len(x)) * g)[:len(x)]


def body(x, peaks):
    """Caja de resonancia: realces (frecuencia, ganancia, anchura en octavas)."""
    f = np.fft.rfftfreq(2 * len(x), 1 / RATE) + 1e-6
    g = 1 + sum(a * np.exp(-(np.log2(f / c) / w) ** 2) for c, a, w in peaks)
    return np.fft.irfft(np.fft.rfft(x, 2 * len(x)) * g)[:len(x)]


def norm(x, peak=.9):
    return x * peak / np.abs(x).max()


def noise(n):
    return rng.standard_normal(n)


def fade(x, a=.001, r=.01):
    a, r = int(a * RATE), int(r * RATE)
    x = x.copy()
    x[:a] *= np.linspace(0, 1, a)
    x[-r:] *= np.linspace(1, 0, r)
    return x


def string(f, secs, bright, pos, damp):
    """Cuerda pulsada: una vuelta de ruido que se va apagando. Devuelve muestra, bucle y afinacion."""
    n = int(RATE / f - .5)
    e = band(noise(n * 4), 40, bright)[n:2 * n]
    e -= e.mean()
    k = max(1, int(n * pos))
    e = e - np.roll(e, k)  # donde se pulsa la cuerda
    y = np.zeros(int(secs * RATE) + 4 * n)
    y[:n] = e / np.abs(e).max()
    for s in range(n, len(y), n):
        m = min(n, len(y) - s)
        prev = np.concatenate([[y[s - n - 1] if s > n else 0], y[s - n:s]])
        y[s:s + m] = (damp * prev[1:] + (1 - damp) * prev[:-1])[:m]
    return y, n + (1 - damp)


def loop_end(x, period):
    """Bucle de ciclos enteros al final, fundido para que no chasquee. Devuelve (x, inicio, frecuencia)."""
    k = max(range(1, 13), key=lambda k: (-round(abs(period * k - round(period * k)), 3), k))
    n = int(round(period * k))
    s = len(x) - n
    w = np.linspace(0, 1, n)
    x = x.copy()
    x[s:] = x[s:] * (1 - w) + x[s - n:s] * w
    return x, s, RATE / period


def wave_of(f, amps, seed=1):
    """Onda exacta de ciclos enteros con esos armonicos. amps(k, frecuencia) da la fuerza de cada uno."""
    k = 4
    n = int(round(RATE * k / f))
    fr = RATE * k / n
    ph = np.random.default_rng(seed).uniform(0, 2 * np.pi, 64)
    t = np.arange(n) / RATE
    return sum(amps(h, fr * h) * np.sin(2 * np.pi * fr * h * t + ph[h % 64])
               for h in range(1, 60) if fr * h < 13500), n, fr


def peaks(f, *ps):
    return sum(a * np.exp(-(np.log2(f / c) / w) ** 2) for c, a, w in ps)


def held(f, soft, full, attack, breath, secs=.3, seed=1):
    """Instrumento de soplo o lengueta: entra apagado y con aire, se abre y se queda en bucle."""
    a, n, fr = wave_of(f, soft, seed)
    b, _, _ = wave_of(f, full, seed)
    a, b = a / np.abs(b).max(), b / np.abs(b).max()
    reps = max(2, int(np.ceil(secs * RATE / n)))
    t = np.arange(n * reps) / RATE
    w = np.clip(t / attack, 0, 1) ** 1.3
    air = band(noise(len(t)), *breath[:2]) * breath[2] * np.exp(-t * 28)
    x = (np.tile(a, reps) * (1 - w) + np.tile(b, reps) * w) * np.clip(t / (attack * .5), 0, 1) + air
    x[-n:] = b
    return x, len(x) - n, fr


def modes(f, secs, ms, click):
    """Laminas: unos pocos modos de vibracion que se apagan y el golpe de la baqueta."""
    t = np.arange(int(secs * RATE)) / RATE
    x = sum(a * np.sin(2 * np.pi * f * r * t) * np.exp(-t * d) for r, a, d in ms if f * r < 14000)
    return fade(x + band(noise(len(t)), *click[:2]) * click[2] * np.exp(-t * click[3]), .0005, .03), None, f


# Cada instrumento: (muestra segun la nota, caida dB/s, final dB/s, zona en semitonos).
def nylon(f):
    y, p = string(f, .42, 3800, .22, .5)
    y = body(y, [(115, 1.2, .35), (230, 1., .3), (480, .6, .4), (2600, .5, .5)])
    y[:200] += band(noise(200), 900, 5000) * .25 * np.exp(-np.arange(200) / 50)
    return loop_end(y, p)


def upright(f):
    y, p = string(f, .5, 1300, .3, .6)
    t = np.arange(len(y)) / RATE
    y = body(y, [(95, 1.6, .5), (190, 1.5, .4), (700, .9, .5)])
    y = y / np.abs(y).max() + band(noise(len(y)), 60, 400) * .5 * np.exp(-t * 60) + band(noise(len(y)), 1200, 4000) * .12 * np.exp(-t * 150)
    return loop_end(y, p)


def slap(f):
    y, p = string(f, .4, 6500, .12, .72)
    t = np.arange(len(y)) / RATE
    y = body(y, [(90, 2.2, .6), (200, 1.2, .5), (2800, 1.4, .5)])
    y = y / np.abs(y).max() + band(noise(len(y)), 1800, 8000) * .3 * np.exp(-t * 180)
    return loop_end(np.tanh(1.8 * y), p)


def clav(f):
    y, p = string(f, .3, 9000, .1, .8)
    y = body(band(y, 180, 9000), [(1100, 1.4, .5), (2700, 1.2, .4)])
    return loop_end(np.tanh(1.5 * y / np.abs(y).max()), p)


def melodica(f):
    full = lambda k, h: k ** -.55 * (.35 + peaks(h, (850, 1., .5), (2300, 1.1, .45), (4200, .5, .4)))
    return held(f, lambda k, h: k ** -1.5 * .5, full, .05, (1500, 7000, .05), seed=3)


def whistle(f):
    return held(f, lambda k, h: .8 * (k == 1), lambda k, h: {1: 1, 2: .09, 3: .035}.get(k, 0), .04, (f * .8, f * 2.6, .22), seed=5)


def trumpet(f):
    full = lambda k, h: k ** -.35 * (.25 + peaks(h, (650, .5, .5), (1250, 1., .6), (2700, .5, .5))) * (h < 9000)
    return held(f, lambda k, h: k ** -2.2 * .5, full, .035, (900, 5000, .07), seed=8)


def mutet(f):
    full = lambda k, h: k ** -.2 * (.22 + peaks(h, (750, .5, .5), (1700, 1., .4), (3400, .5, .35)))
    return held(f, lambda k, h: k ** -1.6 * .2, full, .03, (1500, 6000, .06), seed=9)


def strings(f):
    full = lambda k, h: k ** -.9 * (.5 + peaks(h, (500, .5, .5), (1600, .5, .6), (3200, .35, .5)))
    return held(f, lambda k, h: k ** -1.4 * .5, full, .14, (2000, 8000, .02), .35, 11)


def organ(f):
    return held(f, lambda k, h: 0, lambda k, h: {1: 1, 2: .8, 3: .65, 4: .3, 6: .22, 8: .28}.get(k, 0), .006, (2000, 7000, .2), .12, 13)


def rhodes(f):
    k = 4
    n = int(round(RATE * k / f))
    f = RATE * k / n
    t = np.arange(max(2, int(np.ceil(.45 * RATE / n))) * n) / RATE
    x = np.sin(2 * np.pi * f * t + (.5 + 1. * np.exp(-t * 9)) * np.sin(2 * np.pi * f * t))
    x += .22 * np.sin(2 * np.pi * f * 14 * t) * np.exp(-t * 26) * (f * 14 < 13000) + .1 * np.sin(2 * np.pi * f * 4 * t) * np.exp(-t * 14)
    x[-n:] = np.sin(2 * np.pi * f * t[:n] + .5 * np.sin(2 * np.pi * f * t[:n]))
    return fade(x, .001, 1 / RATE), len(x) - n, f


def marimba(f):
    return modes(f, .5, [(1, 1, 8), (3.93, .38, 22), (9.4, .16, 50)], (500, 4000, .35, 300))


def xylo(f):
    return modes(f, .4, [(1, 1, 13), (3, .55, 24), (6.1, .3, 45)], (2000, 9000, .4, 380))


def glock(f):
    return modes(f, .9, [(1, 1, 4.5), (2.76, .35, 9), (5.4, .2, 18)], (4000, 12000, .15, 400))


INST = {  # caida, final, separacion entre muestras, vibrato en semitonos
    nylon: (16, 160, 7, 0), upright: (9, 230, 7, 0), slap: (14, 380, 7, 0), clav: (30, 420, 7, 0), melodica: (0, 260, 7, .16),
    whistle: (0, 200, 9, .28), trumpet: (0, 300, 7, .12), mutet: (0, 300, 7, .16), strings: (0, 110, 9, .08), organ: (0, 420, 9, .06),
    rhodes: (13, 130, 7, 0), marimba: (0, 90, 7, 0), xylo: (0, 90, 7, 0), glock: (0, 60, 9, 0)}


@lru_cache(None)
def sample(inst, root):
    x, s, f = inst(hz(root))
    return crunch(norm(x)), s, f


def play(inst, m, d, slide=None, rnd=0.0):
    """Toca la muestra mas cercana a otra velocidad, saltando muestras sin suavizar, como la DS."""
    decay, rel, zone, vib = INST[inst]
    x, s, f = sample(inst, 60 + zone * int(round((m - 60) / zone)))
    t = np.arange(int((d + 48 / rel) * RATE)) / RATE
    bend = vib * np.sin(2 * np.pi * 5.6 * t) * np.clip((t - .22) * 5, 0, 1) + rnd
    if slide is not None:
        bend += (slide - m) * np.clip(1 - t / .07, 0, 1)
    pos = np.cumsum(2 ** (bend / 12)) * hz(m) / f
    if s is None:
        ok = pos < len(x)
        y = np.where(ok, x[np.minimum(pos, len(x) - 1).astype(int)], 0)
    else:
        n = len(x) - s
        y = x[np.where(pos < len(x), pos, s + (pos - s) % n).astype(int)]
    return y * 10 ** (-(decay * t + rel * np.clip(t - d, 0, None)) / 20) * np.minimum(1, (len(t) - np.arange(len(t))) / 64)


# ---------- Bateria ----------
def hit(secs, tone, nz, drive=1.5):
    """tone: (Hz, golpe extra Hz, bajada, fuerza, caida); nz: (desde, hasta, fuerza, caida)."""
    t = np.arange(int(secs * RATE)) / RATE
    x = np.zeros(len(t))
    for f, up, k, a, d in tone:
        x += a * np.sin(2 * np.pi * (f * t + up * (1 - np.exp(-t * k)) / k)) * np.exp(-t * d)
    for lo, hi, a, d in nz:
        n = band(noise(len(t)), lo, hi)
        x += a * n / n.std() * np.exp(-t * d) * .35
    return crunch(norm(fade(np.tanh(drive * x), .0004, .012), .95))


def metal(secs, d, lo):
    """Platillo: seis tonos sin relacion entre ellos y ruido."""
    t = np.arange(int(secs * RATE)) / RATE
    x = sum(np.sign(np.sin(2 * np.pi * f * t)) for f in (2110, 3230, 3890, 4570, 5630, 6710))
    x = band(x + noise(len(t)) * 2.2, lo, 13500)
    return crunch(norm(fade(x * np.exp(-t * d), .0004, .02)))


def clap():
    x = np.zeros(int(.2 * RATE))
    for k in range(4):  # varias palmas casi a la vez
        h = hit(.15, [], [(850, 4200, 1, 30 if k == 3 else 110)], 1.2)
        x[k * 300:k * 300 + len(h)] += h
    return norm(x)


DRUMS = {
    'kick': lambda: hit(.2, [(52, 150, 38, 1.2, 17)], [(1500, 6000, .5, 260), (100, 700, .25, 70)], 1.9),
    'snare': lambda: hit(.19, [(185, 70, 60, .9, 32), (330, 40, 60, .4, 42)], [(1100, 7500, .85, 24), (300, 1500, .4, 45)], 1.7),
    'brush': lambda: hit(.16, [(210, 20, 50, .25, 40)], [(1500, 8000, .7, 26)], 1),
    'rim': lambda: hit(.06, [(480, 0, 1, .7, 75), (1720, 0, 1, .8, 95)], [(1500, 6000, .4, 220)], 1.6),
    'clap': clap,
    'tom': lambda: hit(.26, [(120, 90, 26, 1.1, 14)], [(500, 3000, .25, 80)], 1.6),
    'conga': lambda: hit(.2, [(330, 60, 70, 1., 22), (520, 0, 1, .25, 45)], [(700, 3500, .4, 130)], 1.4),
    'congab': lambda: hit(.24, [(215, 40, 60, 1., 17), (350, 0, 1, .2, 40)], [(500, 2500, .4, 130)], 1.4),
    'hat': lambda: metal(.05, 75, 6500),
    'ohat': lambda: metal(.26, 13, 6000),
    'crash': lambda: metal(1.1, 4, 3800),
    'shaker': lambda: crunch(norm(band(noise(2600), 5000, 12000) * np.sin(np.pi * np.linspace(0, 1, 2600) ** .7))),
    'tamb': lambda: metal(.12, 34, 7800),
    'wood': lambda: hit(.07, [(1050, 0, 1, 1, 60), (1680, 0, 1, .4, 80)], [(1500, 5000, .3, 300)], 1.3),
    'cow': lambda: hit(.16, [(562, 0, 1, .8, 22), (845, 0, 1, .8, 22), (1690, 0, 1, .3, 40)], [], 2),
}


@lru_cache(None)
def drum(name):
    return DRUMS[name]()


# ---------- Partitura ----------
class Song:
    def __init__(self, bpm, bars, swing=.5):
        # el compas dura un multiplo de 14 muestras, que es lo que mide un bloque de ADPCM
        self.bar = int(round(RATE * 240 / bpm / 14)) * 14
        self.n, self.bars, self.swing = self.bar * bars, bars, swing
        self.x = np.zeros((self.n, 2))

    def at(self, bar, beat):
        """Con swing se retrasa la segunda corchea de cada tiempo."""
        i, f = divmod(beat, 1)
        if self.swing != .5:
            f = f * 2 * self.swing if f <= .5 else self.swing + (f - .5) * 2 * (1 - self.swing)
        return int(self.bar * (bar + (i + f) / 4))

    def put(self, bar, beat, s, vol, pan=0.0):
        """pan de -1 (izquierda) a 1. Lo que se sale por el final vuelve a entrar por el principio."""
        p = self.at(bar, beat) % self.n
        a = (np.clip(pan * 1.7, -1, 1) + 1) * np.pi / 4  # muy abierto, como en la DS
        s = s[:, None] * (np.cos(a) * vol, np.sin(a) * vol)
        while len(s):
            k = min(len(s), self.n - p)
            self.x[p:p + k] += s[:k]
            s, p = s[k:], 0

    def note(self, bar, beat, inst, m, d, vol, pan=0.0, slide=None):
        """d en tiempos."""
        self.put(bar, beat, play(inst, m, d * self.bar / RATE / 4, slide, rng.normal(0, .015)), vol * rng.uniform(.93, 1.05), pan)

    def line(self, bar, text, inst, vol, pan=0.0, shift=0, echo=0.0):
        """Compases separados por |; en cada uno, nota:tiempos. r silencio.
        Detras de la nota: ' corta, > fuerte, ~ llega resbalando desde la anterior."""
        for b, m in enumerate(text.split('|')):
            beat, last = 0, None
            for tok in m.split():
                n, d = tok.split(':')
                d = float(d)
                mark = n.lstrip("ABCDEFGr#b0123456789")
                n = n[:len(n) - len(mark)]
                if n != 'r':
                    k = midi(n) + shift
                    v = vol * (1.22 if '>' in mark else 1 if beat % 1 == 0 else .88)
                    l = d * (.45 if "'" in mark else .9)
                    self.note(bar + b, beat, inst, k, l, v, pan, last if '~' in mark else None)
                    if echo:  # el eco de la DS: otra pista igual, mas floja y al otro lado
                        self.note(bar + b, beat + .75, inst, k, l * .8, v * echo, -pan or .7)
                    last = k
                beat += d
            assert abs(beat - 4) < 1e-6, (b + 1, m, beat)

    def beat(self, bar, pattern, name, vol, pan=0.0):
        """X acento, x golpe, o flojo, - fantasma, . nada; cada simbolo es una parte igual del compas."""
        for i, c in enumerate(pattern):
            if c != '.':
                self.put(bar, i * 4 / len(pattern), drum(name), vol * {'X': 1.25, 'x': 1, 'o': .55, '-': .25}[c] * rng.uniform(.92, 1.06), pan)


def each(chords):
    """(compas, tiempo, duracion, acorde): dos acordes en un compas se escriben 'F,G'."""
    for b, m in enumerate(chords.split()):
        cs = m.split(',')
        for i, c in enumerate(cs):
            yield b, i * 4 / len(cs), 4 / len(cs), c


def low(c, base=36):
    r, iv = chord(c)
    m = base + (r - base) % 12
    return m, m + iv[2] - (12 if iv[2] + m - base > 14 else 0)


def titulo():
    """Pantalla de inicio: paseo con melodica, guitarra a contratiempo y silbido."""
    s = Song(120, 16, .58)
    ch = 'C6 A7 Dm7 G7 C6 A7 Dm7,G7 C6 F6 Fm6 C6 A7 D7 D7 G7 G7'
    a = ("G5:.75 E5:.25 C5':.5 E5':.5 G5':.5 A5':.5 G5:1 | E5:.75 C#5:.25 A4':.5 C#5':.5 E5>:1 r:1 |"
         "F5:.75 D5:.25 A4':.5 D5':.5 F5':.5 G5':.5 F5:1 | D5':.5 B4':.5 G4':.5 A4':.5 B4>:1 r:1 |"
         "G5:.75 E5:.25 C5':.5 E5':.5 G5':.5 A5':.5 C6>~:1 | Bb5:.75 A5:.25 G5':.5 E5':.5 C#5:1 r:1 |"
         "D5':.5 F5':.5 A5:.5 F5':.5 G5':.5 F5':.5 D5':.5 B4':.5 | C5':.5 r:.5 G5'>:.5 r:.5 C5'>:1 r:1")
    b = ("C6:1.5 A5:.5 F5:1 A5~:1 | C6:1.5 Ab5:.5 F5:1 D5:1 | E5:.5 G5:.5 C6~:1 B5:.5 C6:.5 G5:1 | A5:.5 G5:.5 E5:1 C#5:1 r:1 |"
         "F#5:.5 A5:.5 C6:1 D6~:.5 C6:.5 A5:1 | F#5:1.5 E5:.5 D5:1 r:1 | G5':.5 G5':.5 r:.5 B5:.5 D6~:1 B5:1 | G5'>:.5 F5':.5 E5':.5 D5':.5 B4'>:1 r:1")
    s.line(0, a, melodica, .37, -.35)
    s.line(4, '|'.join(a.split('|')[4:]), xylo, .3, .55, 12)
    s.line(8, b, whistle, .27, .1, 12, .16)
    s.line(12, '|'.join(b.split('|')[4:]), marimba, .34, -.5)
    for bar, at, d, c in each(ch):
        r, f = low(c, 33)
        stop = bar in (7, 15)
        s.note(bar, at, upright, r, .8, .62)
        if d == 4:
            s.note(bar, 2, upright, f, .8 if not stop else .4, .56)
            if not stop:  # nota de paso hacia el compas siguiente
                nx = low(ch.split()[(bar + 1) % 16].split(',')[0], 33)[0]
                s.note(bar, 3.5, upright, nx + (1 if nx < f else -1), .4, .42)
        else:
            s.note(bar, at + 1, upright, f, .7, .5)
        for k in range(int(at) + 1, int(at + d), 2):
            if stop and k == 3:
                continue
            for i, m in enumerate(voicing(c, 55)):
                s.note(bar, k + i * .012, nylon, m, .22, .25, .5)
            if bar % 2:
                for m in voicing(c, 55)[1:]:
                    s.note(bar, k + .5, nylon, m, .12, .15, .5)
    for b in range(16):
        s.beat(b, 'x...x...' if b not in (7, 15) else 'x.x.x...', 'kick', .46)
        s.beat(b, {7: '..x...XX', 15: '..x.xxXX'}.get(b, '..x...x.'), 'snare' if b >= 8 or b == 7 else 'brush', .34)
        s.beat(b, 'x.o.x.oo' if b < 8 else 'xoxoxoxo', 'hat', .15, -.55)
        s.beat(b, '...x..x.' if b % 2 else '...x....', 'wood', .13, .75)
    s.beat(8, 'x.......', 'crash', .16, -.4)
    s.beat(15, '......xx', 'cow', .13, .6)
    return s, None


def rutinas():
    """Menus: bossa tranquila, con guitarra de nailon y piano electrico."""
    s = Song(98, 16)
    ch = 'Fmaj7 D7 Gm7 C7 Fmaj7 D7 Gm7,C7 Fmaj7 Bbmaj7 Bbm6 Am7 D7 Gm7 C7 Am7,D7 Gm7,C7'
    a = ("A5:1.5 G5:.5 E5:1 C5:1 | F#5:1.5 E5:.5 C5:1 A4:1 | Bb4:.5 D5:.5 F5:1.5 D5:.5 G5:1 | E5:2.5 r:.5 C5:.5 D5:.5 |"
         "E5:.5 F5:.5 A5:1.5 G5:.5 C6:1 | A5:1.5 F#5:.5 D5:1 r:1 | Bb5:1 A5:.5 G5:.5 E5:1 D5:.5 E5:.5 | F5:2.5 r:1.5")
    b = ("D6:2 C6~:.5 A5:.5 F5:1 | Db6:2 Bb5~:.5 G5:.5 F5:1 | C6:1.5 A5:.5 G5:1 E5:1 | F#5:1 A5:1 C6~:1 r:1")
    c = ("Bb5:1.5 A5:.5 G5:1 D5:1 | E5:1 G5:1 Bb5:1.5 A5:.5 | G5:1 E5:1 F#5:1 A5:1 | Bb4:.5 D5:.5 G5:1 E5:1 r:1")
    s.line(0, a, rhodes, .34, -.35, 0, .22)
    s.line(8, b, whistle, .2, .15, 12, .18)
    s.line(8, b, rhodes, .13, -.3)
    s.line(12, c, rhodes, .32, -.35, 0, .22)
    s.line(12, c, glock, .12, .6, 12)
    for bar, at, d, c in each(ch):
        r, f = low(c, 33)
        for t, m, l, v in ([(0, r, 1.3, .6), (1.5, f, .45, .42), (2, f, 1.3, .56), (3.5, r, .45, .42)] if d == 4 else [(0, r, 1.3, .6), (1.5, f, .45, .42)]):
            s.note(bar, at + t, upright, m, l, v)
        v = voicing(c, 53)
        pat = ((0, 1), (1, .4), (1.5, .4), (2.5, .9), (3.5, .4)) if bar % 2 == 0 else ((.5, .4), (1, .9), (2, .4), (2.5, .4), (3.5, .4))
        for t, l in pat:
            if at <= t < at + d:
                for i, m in enumerate(v):
                    s.note(bar, t + i * .014, nylon, m, l, .23, .55 - i * .1)
    for b in range(16):
        s.beat(b, 'x..ox..ox..ox..o', 'kick', .24)
        s.beat(b, 'x..x..x...x..x..' if b % 2 == 0 else '..x..x..x..x..x.', 'rim', .15, -.5)
        s.beat(b, 'xoooxoooxoooxooo', 'shaker', .09, .7)
        if b % 4 == 3:
            s.beat(b, '..........o.x.xo', 'conga', .17, -.7)
            s.beat(b, '.............x..', 'congab', .17, -.7)
    return s, None


def entreno():
    """Entreno activo: funk con bajo golpeado, clavinete y metales."""
    s = Song(126, 32)
    ch = 'Am7 Am7 D7 D7 Am7 Am7 F,G E7 ' * 2 + 'F G Em7 Am7 F G C E7 Dm7 Dm7 Am7 Am7 F F G E7'
    a = ("r:.5 E5':.25 G5':.25 A5:.5 G5':.5 E5':.5 D5:.25 E5':.25 C5':.5 A4':.5 | r:.5 C5':.25 D5':.25 E5:.5 D5':.5 C5':.5 A4>:.5 r:1 |"
         "r:.5 A4':.25 C5':.25 D5:.5 F#5':.5 E5':.5 D5':.5 C5':.5 A4':.5 | C5:.75 D5:.25 A4>:1 r:2 |"
         "r:.5 E5':.25 G5':.25 A5:.5 C6'>:.5 B5':.5 A5:.25 G5':.25 E5':.5 G5':.5 | A5>:1 G5':.5 E5':.5 C5':.5 D5':.5 r:1 |"
         "C5':.5 F5':.5 A5:.5 F5':.5 D5':.5 G5':.5 B5:.5 G5':.5 | G#5>:.75 E5:.25 B4':.5 D5':.5 E5:1 r:1")
    b = ("A5>:1.5 G5:.5 F5':.5 C5':.5 F5:1 | B5>:1.5 A5:.5 G5':.5 D5':.5 G5:1 | G5:.75 A5:.25 B5:1 D6>:1 B5:1 | C6>:1.5 B5:.5 A5:1 r:1 |"
         "A5'>:.5 A5':.5 r:.5 C6:.5 A5':.5 F5':.5 C5:1 | B5'>:.5 B5':.5 r:.5 D6:.5 B5':.5 G5':.5 D5:1 | E5':.5 G5':.5 C6>:1 B5':.5 G5':.5 E5:1 | G#5':.5 B5':.5 D6>:1 E5':.5 r:1.5")
    c = ("F5:3 E5':.5 D5':.5 | A5:2 F5:1 D5:1 | E5:3 D5':.5 C5':.5 | G5:2 E5:1 r:1 | F5:1.5 G5:.5 A5:2 | C6:2 A5:1 F5:1 | B5:2 D6:2 | G#5:1 B5:1 E6>:1 r:1")
    s.line(0, a, mutet, .5, -.3)
    s.line(8, a, trumpet, .4, -.3)
    s.line(8, a, organ, .16, .35)
    for pan in (-.45, .45):  # dos metales, cada uno a un lado
        s.line(16, b, trumpet, .29, pan)
    s.line(16, b, trumpet, .17, 0, -12)
    s.line(24, c, organ, .32, -.1, 0, .2)
    s.line(28, '|'.join(c.split('|')[4:]), trumpet, .24, .3)
    for bar, at, d, name in each(ch):
        r = low(name, 33)[0]
        sev = 10 if name.endswith('7') else 7
        calm = 24 <= bar < 28
        riff = [(0, 0, .45, 1), (.75, 0, .18, .7), (1.5, 12, .2, .95), (1.75, 0, .18, .55), (2.25, 0, .2, .75), (2.5, sev, .4, .8), (3, 12, .2, .95), (3.5, 7, .2, .7), (3.75, sev, .18, .65)]
        if calm:
            riff = [(0, 0, 1.2, .9), (1.5, 12, .3, .8), (2.5, 7, .8, .7), (3.5, sev, .3, .7)]
        for t, i, l, v in riff:
            if t < d:
                s.note(bar, at + t, slap, r + i, l, .5 * v)
        v = voicing(name, 60)
        for k, c1 in enumerate('x-ox-xo-x-ox-ox-'):
            if at <= k / 4 < at + d and c1 != '-':
                for m in v[-3:]:
                    s.note(bar, k / 4, clav, m, .13, (.22 if c1 == 'x' else .12) * (.7 if 16 <= bar < 24 else 1), .6)
        if bar % 8 in (1, 3, 5) and bar < 16:  # contestan los metales
            for t in (3, 3.5) if bar % 8 != 3 else (2, 2.75, 3.5):
                for m, p in zip(v[-3:], (-.6, 0, .6)):
                    s.note(bar, t, trumpet, m + 12, .2, .16, p)
        if bar >= 16:
            for m, p in zip(voicing(name, 57)[:3], (-.8, .8, -.8)):
                s.note(bar, at, strings, m, d * .97, .11, p)
    for bar in range(32):
        calm = 24 <= bar < 28
        fill = bar % 8 == 7
        s.beat(bar, 'x.....x...x.....' if calm else 'x..x..x...x..x..' if bar % 2 else 'x.....x.x.x.....', 'kick', .45)
        if not calm:
            s.beat(bar, '....X..-.-..X.xx' if fill else '....X..-.-..X..-', 'snare', .32)
            s.beat(bar, 'x.oox.oox.oox.o.', 'hat', .16, -.45)
            s.beat(bar, '..............x.', 'ohat', .13, -.45)
        else:
            s.beat(bar, '....x.......x...', 'rim', .26, .3)
            s.beat(bar, 'xoxoxoxoxoxoxoxo', 'shaker', .11, -.6)
        if bar >= 16:
            s.beat(bar, '..x...x...x...x.', 'tamb', .1, .7)
        s.beat(bar, 'o..x..x...o.x.x.', 'conga', .13 if not calm else .2, -.75)
        s.beat(bar, '.......xx.......', 'congab', .13 if not calm else .2, -.75)
        if bar in (15, 23, 31):
            s.beat(bar, '........x.xx....', 'tom', .32, .35)
        if bar in (0, 8, 16, 24, 28):
            s.beat(bar, 'x...............', 'crash', .19, .4)
        if 16 <= bar < 24:
            s.beat(bar, '....x.......x...', 'clap', .22, .2)
    return s, None


def final():
    """Resumen: fanfarria de dos compases y despues un paseo contento."""
    f = Song(114, 2)
    t = "G4':.5 G4':.25 G4':.25 C5:1 E5:1 G5>:1 | F5':.5 F5':.5 A5>:1 G5>:1.8 r:.2"
    for shift, vol, pan in ((0, .24, -.35), (0, .2, .35), (-5, .0, 0), (-12, .13, 0)):
        if vol:
            f.line(0, t, trumpet, vol, pan, shift)
    f.line(0, "E4':.5 E4':.25 E4':.25 G4:1 C5:1 E5:1 | C5':.5 C5':.5 F5:1 D5:1.8 r:.2", trumpet, .15, .6)
    f.line(0, "r:3 G6:.25 C7:.25 E7:.25 G7:.25 | r:1 A6:1 G6:2", glock, .22, .5)
    for bar, at, d, c in each('C F,G7'):
        f.note(bar, at, upright, low(c)[0], d * .8, .6)
        for m, p in zip(voicing(c, 57), (-.8, .8, -.8, .8)):
            f.note(bar, at, strings, m, d * .85, .08, p)
    f.beat(0, 'X.......x...x...', 'kick', .48)
    f.beat(1, 'x...x...X.......', 'kick', .48)
    f.beat(0, 'x.xxX...x...oooo', 'snare', .3)
    f.beat(1, 'x.x.X...X.o.oxxX', 'snare', .3)
    f.beat(0, '............x...', 'crash', .16, -.4)
    f.beat(1, '........x.......', 'crash', .2, .4)
    s = Song(114, 16, .6)
    ch = 'C6 Em7 F6 G7 C6 A7 Dm7,G7 C6 F6 G7 Em7 Am7 Dm7 G7 C6,A7 Dm7,G7'
    a = ("E5:1 G5':.5 E5':.5 C5:1 D5':.5 E5':.5 | G5:1.5 E5':.5 B4:1 r:1 | A5:1 G5':.5 F5':.5 C5:1 F5':.5 A5':.5 | G5:1.5 F5':.5 D5:1 r:1 |"
         "E5:1 G5':.5 E5':.5 C6>~:1 B5':.5 C6':.5 | A5:1.5 G5':.5 E5:1 C#5:1 | D5':.5 F5':.5 A5:1 G5':.5 F5':.5 B4:1 | C5>:2 r:2")
    b = ("A5':.5 C6':.5 A5:1 F5:1 C5:1 | B5':.5 D6':.5 B5:1 G5:1 D5:1 | G5':.5 B5':.5 G5:1 E5:1 D5:1 | C6:1.5 B5':.5 A5:1 E5:1 |"
         "F5:1 A5':.5 F5':.5 D5:1 F5:1 | G5':.5 A5':.5 B5:1 D6>:1 B5:1 | C6:1 G5:1 C#5':.5 E5':.5 A5:1 | F5:1 D5:1 B4:1 r:1")
    s.line(0, a, whistle, .23, .1, 12, .15)
    s.line(0, a, marimba, .38, -.4)
    s.line(8, b, melodica, .31, -.35)
    s.line(8, b, xylo, .22, .55, 12)
    s.line(7, "r:2 G6:.5 C7:.5 E7:1", glock, .18, .6)
    for bar, at, d, c in each(ch):
        r, fifth = low(c, 33)
        for t, n, l, v in ((0, r, .9, .6), (1.5, r, .35, .4), (2, fifth, .9, .56), (3.5, fifth, .35, .4)):
            if t < d:
                s.note(bar, at + t, upright, n if d == 4 or t < 1.5 else fifth, l, v)
        v = voicing(c, 55)
        for k in range(int(at) + 1, int(at + d), 2):
            for i, m in enumerate(v):
                s.note(bar, k + i * .012, nylon, m, .25, .24, .5)
                s.note(bar, k + .5, nylon, m, .12, .08, .5)
        if bar >= 8:
            for m, p in zip(v, (-.8, .8, -.8, .8)):
                s.note(bar, at, strings, m, d * .95, .05, p)
        s.beat(bar, 'x..xx...' if at == 0 else '........', 'kick', .42)
    for bar in range(16):
        s.beat(bar, '..x...x.' if bar % 8 != 7 else '..x.x.xx', 'snare' if bar >= 8 else 'brush', .3)
        s.beat(bar, 'x.oox.oo', 'hat', .15, -.5)
        s.beat(bar, '..x...x.', 'tamb', .09, .7)
    s.beat(8, 'x.......', 'crash', .14, -.4)
    return s, f


def arcade():
    """Menu del modo Arcade: concurso alegre, con xilofono, organo y palmas."""
    s = Song(132, 16)
    ch = 'G F C G G F C D7 Em7 C G D7 Em7 C A7 D7'
    a = ("G5':.5 G5':.5 r:.25 B5':.25 D6':.5 B5':.5 G5':.5 A5:1 | A5':.5 A5':.5 r:.25 C6':.25 F6':.5 C6':.5 A5':.5 F5:1 |"
         "E5':.5 G5':.5 C6:.75 B5':.25 C6':.5 E6':.5 C6:1 | B5':.5 G5':.5 D5':.5 G5':.5 B5>:1 r:1 |"
         "G5':.5 G5':.5 r:.25 B5':.25 D6':.5 B5':.5 G5':.5 A5:1 | A5':.5 A5':.5 r:.25 C6':.25 F6':.5 C6':.5 A5':.5 F5:1 |"
         "E6':.5 D6':.5 C6':.5 G5':.5 E5':.5 G5':.5 C6:1 | D6>:.5 C6':.5 A5':.5 F#5':.5 D5'>:1 r:1")
    b = ("B5:1.5 A5:.5 G5:1 E5:1 | C6:1.5 B5:.5 G5:1 E5:1 | D5:.5 G5:.5 B5:1 D6~:1.5 B5:.5 | A5:2.5 r:.5 F#5:.5 A5:.5 |"
         "B5:1.5 D6:.5 E6~:1 D6:1 | C6:1.5 B5:.5 G5:1 E5:1 | C#6:1 A5:1 E5':.5 G5':.5 A5:1 | D6'>:.5 D6':.5 r:.5 C6':.5 A5':.5 F#5':.5 D5'>:.5 r:.5")
    s.line(0, a, xylo, .42, .3)
    s.line(0, a, organ, .2, -.35)
    s.line(8, b, melodica, .3, -.3, 0, .18)
    s.line(8, b, glock, .1, .55)
    for bar, _, _, c in each(ch):
        r, f = low(c, 31)
        stop = bar in (7, 15)
        for t, n, l, v in ((0, r, .6, 1), (.75, r, .2, .6), (1.5, r + 12, .2, .85), (2, f, .6, .9), (2.75, f, .2, .6), (3.5, r + 12, .2, .8)):
            if not (stop and t > 2):
                s.note(bar, t, slap, n, l, .46 * v)
        for t in (.5, 1.5, 2.5, 3.5):
            if not (stop and t > 2):
                for m in voicing(c, 57)[-3:]:
                    s.note(bar, t, nylon, m, .16, .24, .5)
        if bar >= 8:
            for m, p in zip(voicing(c, 55), (-.8, .8, -.8)):
                s.note(bar, 0, strings, m, 3.8, .06, p)
        s.beat(bar, 'x...x...' if not stop else 'x.x.x...', 'kick', .46)
        s.beat(bar, '..x...x.' if not stop else '..x..xXX', 'snare', .28)
        s.beat(bar, '....x..x....x.x.' if bar < 8 else '....x.......x...', 'clap', .24, .25)
        s.beat(bar, 'xoxoxoxo', 'hat', .15, -.5)
        s.beat(bar, 'x..x..x.' if bar % 2 == 0 else '..x..x..', 'cow', .1, .7)
        s.beat(bar, '..x.x..x' if bar < 8 else 'xooxooxo', 'tamb', .08, -.7)
    for bar in 0, 8:
        s.beat(bar, 'x.......', 'crash', .17, -.4)
    return s, None


def accion():
    """Minijuegos de accion: rapida, con la bateria y los tambores delante."""
    s = Song(156, 24)
    ch = 'Em7 Em7 G A Em7 Em7 C B7 ' * 2 + 'C D Em7 Em7 C D B7 B7'
    a = ("E5'>:.5 r:.5 r:.5 G5':.5 r:.5 E5':.5 A5:.5 G5':.5 | E5'>:.5 r:.5 r:.5 D5':.5 E5:1 r:1 |"
         "G5'>:.5 r:1 B5':.5 r:.5 G5':.5 D6:.5 B5':.5 | A5'>:.5 r:.5 C#6':.5 A5':.5 E5:1 r:1 |"
         "E5'>:.5 r:1 G5':.5 r:.5 E5':.5 A5:.5 G5':.5 | B5'>:.5 A5':.5 G5':.5 E5':.5 D5':.5 E5':.5 r:1 |"
         "C6>:1.5 B5':.5 G5:1 E5:1 | D#5':.5 F#5':.5 A5':.5 B5':.5 D#6>:1 r:1")
    b = ("E5':.5 G5':.5 C6:1 E6:2 | F#5':.5 A5':.5 D6:1 F#6:2 | G6:1.5 F#6':.5 E6:1 B5:1 | B5:1 r:1 E6':.5 E6':.5 r:1 |"
         "E6:1.5 D6':.5 C6:1 G5:1 | F#6:1.5 E6':.5 D6:1 A5:1 | D#6:2 F#6:2 | B5'>:.5 B5':.5 r:.5 B5'>:.5 D#6'>:.5 F#6'>:.5 r:1")
    s.line(0, a, trumpet, .36, -.3)
    s.line(8, a, trumpet, .3, -.45)
    s.line(8, a, trumpet, .22, .45, -12)
    s.line(8, a, organ, .16, .2)
    s.line(16, b, organ, .27, -.25)
    s.line(16, b, trumpet, .28, .3, -12)
    for bar, _, _, c in each(ch):
        r = low(c, 28)[0]
        r += 12 if r < 31 else 0
        sev = 10 if '7' in c else 12
        for t, i, v in ((0, 0, 1), (.5, 0, .7), (1, 12, .9), (1.5, 0, .7), (2, 0, .9), (2.5, sev, .8), (3, 7, .8), (3.5, sev, .8)):
            s.note(bar, t, slap, r + i, .32, .42 * v)
        v = voicing(c, 60)[-3:]
        for k, q in enumerate('x..x..x...x..x..'):
            if q == 'x':
                for m in v:
                    s.note(bar, k / 4, clav, m, .13, .15, .6)
        if bar >= 16:
            for m, p in zip(v, (-.8, .8, -.8)):
                s.note(bar, 0, strings, m, 3.9, .09, p)
        fill, last = bar % 8 == 7, bar == 23
        s.beat(bar, 'x..x..x.x..x....' if not last else 'x...x...x.x.....', 'kick', .5)
        s.beat(bar, '....X..-....X..-' if not fill else '....X..-x.xxXxXx', 'snare', .36)
        s.beat(bar, 'xoxoxoxoxoxoxoxo' if bar >= 16 else 'x.x.x.x.x.x.x.x.', 'hat', .15, -.45)
        s.beat(bar, 'x.xo.xo.x.xo.xox', 'conga', .22, -.75)
        s.beat(bar, '....x......x....', 'congab', .24, .75)
        if bar % 4 == 3 or bar < 2:
            s.beat(bar, 'x...x..xx.x.x...' if bar < 2 else '........x.x.x.xx', 'tom', .32, .4)
        if bar % 8 == 0:
            s.beat(bar, 'x...............', 'crash', .19, .4)
    return s, None


def cabeza():
    """Minijuegos de cabeza y preguntas: ligera, curiosa y con huecos para pensar."""
    s = Song(104, 16, .58)
    ch = 'Bb6 Bdim7 Cm7 F7 Bb6 G7 Cm7,F7 Bb6 Eb6 Ebm6 Dm7 G7 Cm7 C#dim7 Dm7,G7 Cm7,F7'
    a = ("F5':.5 r:.5 G5':.5 F5':.5 D5:1 r:1 | F5':.5 r:.5 Ab5':.5 F5':.5 D5:1 r:1 | Eb5':.5 G5':.5 r:.5 Bb5':.5 G5:1 r:1 | A5':.5 G5':.5 Eb5':.5 C5':.5 F5:1 r:1 |"
         "F5':.5 r:.5 G5':.5 F5':.5 Bb5:1 r:1 | B5':.5 r:.5 G5':.5 F5':.5 D5:1 r:1 | Eb5':.5 G5':.5 Bb5':.5 G5':.5 A5':.5 F5':.5 Eb5':.5 C5':.5 | Bb4':.5 r:.5 F5'>:.5 r:.5 Bb5':.5 r:1.5")
    b = ("G5:2 Bb5':.5 G5':.5 Eb5:1 | Gb5:2 Bb5':.5 Gb5':.5 C5:1 | F5:1.5 A5':.5 F5:1 D5:1 | B4':.5 D5':.5 F5:1 G5:1 r:1 |"
         "Eb5:1.5 G5':.5 Bb5:1 G5:1 | Bb5:1 G5:1 E5:1 r:1 | F5:1 A5:1 G5:1 F5:1 | Eb5':.5 r:.5 G5':.5 r:.5 A5'>:.5 r:1.5")
    s.line(0, a, marimba, .5, -.3)
    s.line(0, a, nylon, .26, .35)
    s.line(8, b, mutet, .22, -.25)
    s.line(8, b, marimba, .22, .4)
    for bar, t, n in ((1, 3, 'D6'), (3, 3, 'C6'), (5, 3, 'F6'), (7, 3, 'Bb6'), (11, 3, 'G6'), (15, 3, 'F6')):  # campanita: una idea
        s.note(bar, t, glock, midi(n), .4, .16, .6)
        s.note(bar, t + .5, glock, midi(n) + (5 if n != 'Bb6' else -5), .4, .16, .6)
    for bar, at, d, c in each(ch):
        r, f = low(c, 34)
        s.note(bar, at, upright, r, .5, .55)
        if d == 4:
            s.note(bar, 2, upright, f, .5, .5)
            s.note(bar, 3.5, upright, r, .3, .32)
        else:
            s.note(bar, at + 1, upright, f, .4, .42)
        for k in range(int(at) + 1, int(at + d), 2):
            if bar in (7, 15) and k == 3:
                continue
            for i, m in enumerate(voicing(c, 55)):
                s.note(bar, k + i * .01, rhodes, m, .22, .11, .45)
        if bar >= 8:
            for m, p in zip(voicing(c, 57), (-.8, .8, -.8, .8)):
                s.note(bar, at, strings, m, d * .95, .045, p)
    for bar in range(16):
        s.beat(bar, 'x...o...x...o...', 'wood', .17, .7)  # tic, tac
        s.beat(bar, 'x.....o.x.......', 'kick', .32)
        s.beat(bar, '....x.......x..-', 'brush' if bar < 8 else 'rim', .2, -.3)
        s.beat(bar, '..x...x...x...x.', 'shaker', .09, -.6)
    return s, None


def crear():
    """Crear rutinas: el plan maestro. Contrabajo que anda, chasquidos y trompeta con sordina, con huecos."""
    s = Song(112, 16, .62)
    ch = 'Dm7 G7 Dm7 G7 Bbmaj7 A7 Dm7 A7 Gm7 C7 Fmaj7 Bbmaj7 Em7 A7 Dm7 A7'
    a = ("D5':.5 F5':.5 A5:1 r:.5 G5':.5 F5:1 | r:1 D5':.5 F5':.5 G5:2 | D5':.5 F5':.5 A5:1 r:.5 C6':.5 A5:1 | r:1 B5':.5 A5':.5 G5:2 |"
         "F5':.5 A5':.5 D6:1 r:.5 C6':.5 A5:1 | r:1 G5':.5 E5':.5 C#5:2 | D5':.5 F5':.5 A5':.5 F5':.5 D5:1 r:1 | r:1 E5':.5 G5':.5 A5>:1 r:1")
    b = ("Bb5:1.5 A5:.5 G5:1 r:1 | E5':.5 G5':.5 Bb5:1 r:2 | A5:1.5 G5:.5 F5:1 r:1 | D5':.5 F5':.5 A5:1 r:2 |"
         "G5:1.5 B5:.5 D6:1 r:1 | C#6:1 A5':.5 G5':.5 E5:1 r:1 | F5':.5 A5':.5 D6:1.5 r:1.5 | r:1 A5':.5 G5':.5 E5>:1 r:1")
    reply = ("r:3 D6':.5 Bb5':.5 | r:2.5 C6':.5 G5':.5 E5':.5 | r:3 C6':.5 A5':.5 | r:2.5 D6':.5 A5':.5 F5':.5 |"
             "r:3 B5':.5 G5':.5 | r:3 C#6':.5 E6':.5 | r:2.5 A5':.5 F5':.5 D5':.5 | r:4")
    s.line(0, a, mutet, .4, -.3)
    s.line(8, b, mutet, .36, -.3)
    s.line(8, reply, marimba, .4, .4)
    s.line(0, a, marimba, .26, .35)
    for bar, _, _, c in each(ch):
        r, f = low(c, 34)
        third = 3 if 'm7' in c else 4
        for t, n, v in ((0, r, 1), (1, r + third, .8), (2, f, .9), (3, r + (10 if 'maj' not in c else 9), .8), (3.5, r + 12, .5)):
            s.note(bar, t, upright, n, .6 if t < 3.5 else .3, .42 * v)
        for t, v in ((1.5, 1), (2.5, .7)):  # respuesta corta del teclado
            for m in voicing(c, 57):
                s.note(bar, t, clav, m, .14, .19 * v, .7)
        if bar >= 8:
            for m, p in zip(voicing(c, 57), (-.8, .8, -.8, .8)):
                s.note(bar, 0, strings, m, 3.8, .05, p)
        s.beat(bar, 'x.....x.x.......', 'kick', .38)
        s.beat(bar, '....x.......x...', 'rim', .3, -.3)
        s.beat(bar, '....x.......x...', 'clap', .1, .3)
        s.beat(bar, 'x.xox.xox.xox.xo', 'hat', .1, .6)
        if bar % 4 == 3:
            s.beat(bar, '..........x.x.xx', 'conga', .2, -.7)
    return s, None


def diario():
    """Diario, calendario y progreso: serena, casi una caja de musica."""
    s = Song(76, 12)
    ch = 'Gmaj7 Em7 Cmaj7 D7 Gmaj7 Bm7 Cmaj7,D7 G6 Cmaj7 Bm7 Am7 D7'
    a = ("B5:2 D6:1 A5:1 | G5:3 r:1 | E5:1 G5:1 B5:1 G5:1 | A5:3 r:1 | B5:2 D6:1 F#6:1 | D6:3 r:1 |"
         "E6:1 C6:1 A5:1 F#5:1 | G5:3 r:1 | G5:1 B5:1 E6:2 | D6:1 B5:1 F#5:2 | E5:1 G5:1 C6:1 A5:1 | F#5:2 r:2")
    s.line(0, a, glock, .32, .3, 0, .2)
    s.line(0, a, nylon, .52, -.2)
    for bar, at, d, c in each(ch):
        r, f = low(c, 34)
        s.note(bar, at, upright, r, d * .6, .32)
        if d == 4:
            s.note(bar, 3, upright, f, .8, .26)
        v = voicing(c, 55)
        for k in range(int(d)):
            s.note(bar, at + k + .5, rhodes, v[(0, 2, 1, 3)[k] % len(v)], .9, .17, .45 if k % 2 else -.55)
        for m, p in zip(v, (-.8, .8, -.8, .8)):
            s.note(bar, at, strings, m, d * .97, .038, p)
    for bar in range(12):
        s.beat(bar, '..o...x...o...x.', 'shaker', .06, -.6)
        s.beat(bar, '........x.......', 'rim', .08, .4)
    return s, None


def presenta():
    """Pantalla intermedia: redoble y anuncio del juego que toca."""
    s = Song(138, 2)
    s.line(0, "D5':.5 D5':.25 D5':.25 G5':.5 B5':.5 D6>:2 | r:4", trumpet, .34, -.3)
    s.line(0, "B4':.5 B4':.25 B4':.25 D5':.5 G5':.5 B5>:2 | r:4", trumpet, .26, .35)
    s.line(0, "r:2 G6:.25 B6:.25 D7:.25 G7:.75 r:.5 | r:4", glock, .2, .5)
    for t, m, d in ((0, 'D2', .4), (1, 'D2', .2), (1.5, 'F#2', .2), (2, 'G2', 1.6)):
        s.note(0, t, upright, midi(m), d, .6)
    for m, p in zip(voicing('G', 57), (-.8, .8, -.8)):
        s.note(0, 2, strings, m, 1.9, .1, p)
    s.beat(0, 'ooxoxoxXX.......', 'snare', .28)
    s.beat(0, 'x.......X.......', 'kick', .5)
    s.beat(0, '........x.......', 'crash', .2, .4)
    return s, 1.75


def resultado():
    """Fin de un minijuego."""
    s = Song(126, 2)
    s.line(0, "G5':.5 E5':.25 G5':.25 C6>:1.5 r:1.5 | r:4", trumpet, .3, -.25)
    s.line(0, "G5':.5 E5':.25 G5':.25 C6>:1.5 r:1.5 | r:4", xylo, .4, .4)
    s.line(0, "r:1 E6:.25 G6:.25 C7:1 r:1.5 | r:4", glock, .18, .6)
    for t, c, d in ((0, 'G7', .4), (1, 'C6', 1.2)):
        s.note(0, t, upright, low(c, 33)[0], d, .6)
        for i, m in enumerate(voicing(c, 55)):
            s.note(0, t + i * .02, nylon, m, d, .24, .5)
    s.beat(0, 'x...x.......', 'kick', .48)
    s.beat(0, 'x.xxX...........', 'snare', .28)
    s.beat(0, '....x...........', 'crash', .14, -.4)
    return s, 1.4


def record():
    """Record en un minijuego: la misma idea, a lo grande."""
    s = Song(132, 3)
    for text, vol, pan in (("Eb5':.5 Eb5':.25 Eb5':.25 Ab5:1 F5':.5 F5':.25 F5':.25 Bb5:1 | G5':.5 G5':.25 G5':.25 E6>:2.5 r:.5 | r:4", .34, -.3),
                           ("C5':.5 C5':.25 C5':.25 Eb5:1 D5':.5 D5':.25 D5':.25 F5:1 | D5':.5 D5':.25 D5':.25 C6>:2.5 r:.5 | r:4", .26, .35),
                           ("Ab4':.5 Ab4':.25 Ab4':.25 C5:1 Bb4':.5 Bb4':.25 Bb4':.25 D5:1 | B4':.5 B4':.25 B4':.25 G5>:2.5 r:.5 | r:4", .2, 0)):
        s.line(0, text, trumpet, vol, pan)
    s.line(1, "r:1 G6:.25 C7:.25 E7:.25 G7:.25 E7:.25 G7:.25 C8:1 r:.5 | r:4", glock, .2, .5)
    for bar, t, c, d in ((0, 0, 'Ab', 1.8), (0, 2, 'Bb', 1.8), (1, 0, 'G', .9), (1, 1, 'C', 2.6)):
        s.note(bar, t, upright, low(c, 33)[0], d, .62)
        for m, p in zip(voicing(c, 57), (-.8, .8, -.8)):
            s.note(bar, t, strings, m, d, .11, p)
    s.beat(0, 'X...x...X...x...', 'kick', .48)
    s.beat(1, 'x...X...........', 'kick', .52)
    s.beat(0, 'x.xxX...x.xxX...', 'snare', .3)
    s.beat(1, 'xxxxX...........', 'snare', .3)
    s.beat(0, 'x...............', 'crash', .16, -.4)
    s.beat(1, '....x...........', 'crash', .22, .4)
    return s, 1.95


def flexiones():
    """Flexiones al compas: 25 compases, 60 s justos, sin repetirse. En el golpe 1 se baja (grave) y en el 3 se sube
    (palmada y campanita): son la guia del juego y no faltan nunca. Un compas de entrada y tres tramos que crecen."""
    s = Song(100, 26)
    ch = 'C C Am7 F G C Am7 Dm7,G7 C Am7 F C G Am7 F D7 G7 C G Am7 F C G F,G C'
    a = ("C5':.5 E5':.5 G5:1 C6':.5 G5':.5 E5:1 | A5':.5 G5':.5 E5:1 C5':.5 E5':.5 A5:1 | F5':.5 A5':.5 C6:1 A5':.5 F5':.5 C5:1 | D5':.5 G5':.5 B5:1 D6:1 r:1 |"
         "C6':.5 G5':.5 E5:1 G5':.5 E5':.5 C5:1 | E5':.5 A5':.5 C6:1 B5':.5 A5':.5 E5:1 | F5:1 A5:1 G5:1 B5:1 | C6:2 r:2")
    b = ("E6:1.5 D6:.5 C6:1 A5:1 | A5:1.5 C6:.5 F5:2 | G5:1.5 A5:.5 C6:1 E6:1 | D6:3 r:1 |"
         "E6:1.5 D6:.5 C6:1 E6:1 | F6:1.5 E6:.5 C6:1 A5:1 | F#5:1 A5:1 C6:1 D6:1 | B5:1 D6:1 G5':.5 A5':.5 B5:1")
    c3 = ("C6':.5 C6':.5 E6:1 G6:1 E6':.5 C6':.5 | B5':.5 D6':.5 G6:1 D6:1 B5:1 | C6':.5 E6':.5 A6:1 G6':.5 E6':.5 C6:1 | A5':.5 C6':.5 F6:1 E6':.5 C6':.5 A5:1 |"
          "C6':.5 C6':.5 E6:1 G6:1 E6':.5 C6':.5 | B5':.5 D6':.5 G6:1 F6':.5 D6':.5 B5:1 | A5:1 C6:1 B5:1 D6:1 | C6>:1 r:1 C6>:2")
    s.line(1, a, marimba, .4, -.3)
    s.line(9, b, melodica, .26, -.3)
    s.line(9, b, marimba, .2, .4)
    s.line(17, c3, trumpet, .3, -.3, -12)
    s.line(17, c3, xylo, .3, .4)
    for bar, at, d, c in each(ch):
        if bar == 0 or bar == 24:
            continue
        part = (bar - 1) // 8
        r, f = low(c, 31)
        for t, n, v in ((0, r, 1), (1.5, r, .6), (2, f, .85), (3.5, r + 12, .6)) if d == 4 else ((0, r, 1), (1.5, f, .6)):
            s.note(bar, at + t, slap if part else upright, n, .45, (.42 if part else .5) * v)
        v = voicing(c, 57)[-3:]
        for k in range(int(d)):
            for m in v:
                s.note(bar, at + k + .5, nylon, m, .18, .18, .5)
        if part:
            for m, p in zip(v, (-.8, .8, -.8)):
                s.note(bar, at, strings, m, d * .95, .05 + .03 * (part - 1), p)
        if part == 2:
            for k in range(int(d * 2)):
                s.note(bar, at + k / 2, organ, v[(0, 2, 1, 2)[k % 4]] + 12, .2, .07, -.55)
    for t, c, d in ((0, 'C', .8), (2, 'C', 2.4)):  # remate
        for inst, vol in ((strings, .12), (organ, .09)):
            for m, p in zip(voicing(c, 57), (-.8, .8, -.8)):
                s.note(24, t, inst, m, d, vol, p)
        s.note(24, t, slap, midi('C2'), d, .5)
    for bar in range(25):
        part = -1 if bar == 0 else (bar - 1) // 8
        last = bar == 24
        # La guia: abajo en el 1, arriba en el 3.
        s.beat(bar, 'X...............', 'kick', .4)
        s.beat(bar, 'x...............', 'tom', .28)
        s.beat(bar, '........X.......', 'clap', .36)
        s.beat(bar, '........x.......', 'snare', .22)
        s.note(bar, 2, glock, midi('G6'), .4, .2, .3)
        if bar == 0:
            s.beat(bar, 'x...x...x...x...', 'wood', .35)
        if part >= 0 and not last:
            s.beat(bar, ('x.o.x.o.x.o.x.o.', 'x.xox.xox.xox.xo', 'xoxoxoxoxoxoxoxo')[part], 'hat', .11 + .02 * part, .5)
            s.beat(bar, '......x...x.....' if part else '..........x.....', 'kick', .26)
        if part >= 1 and not last:
            s.beat(bar, '..x...x...x...x.', 'tamb', .09, -.6)
        if part == 2 and not last:
            s.beat(bar, '..x..x....x..xx.', 'conga', .16, -.7)
        if bar in (8, 16):
            s.beat(bar, '..........o.xxXX', 'snare', .22)
        if bar in (1, 9, 17, 24):
            s.beat(bar, 'x...............' if not last else 'x.......x.......', 'crash', .16, -.4)
    return s, 'una vez'


def medalla():
    """Record en mitad del entreno: redoble y tres acordes que suben, con trompetas y platillo."""
    s = Song(144, 2)
    for text, vol, pan in (("r:.5 C6':.5 D6':.5 E6>:2 r:.5 | r:4", .34, -.3), ("r:.5 A5':.5 B5':.5 G5>:2 r:.5 | r:4", .26, .35), ("r:.5 F5':.5 G5':.5 C5>:2 r:.5 | r:4", .2, 0)):
        s.line(0, text, trumpet, vol, pan)
    s.line(0, "r:1.5 G6:.25 C7:.25 E7:1.5 r:.5 | r:4", glock, .16, .5)
    for t, n, d in ((.5, 'F2', .4), (1, 'G2', .4), (1.5, 'C2', 1.8)):
        s.note(0, t, slap, midi(n), d, .5)
    for m, p in zip(voicing('C', 57), (-.8, .8, -.8)):
        s.note(0, 1.5, strings, m, 1.9, .1, p)
    s.beat(0, 'xXx.x.X.........', 'snare', .3)
    s.beat(0, '..x.x.X.........', 'kick', .5)
    s.beat(0, '......x.........', 'crash', .22, .4)
    return s, .84


def logro():
    """Logro desbloqueado: campanitas que bajan y saltan arriba, con un brillo que se apaga. Nada de metales ni redoble."""
    s = Song(120, 2)
    s.line(0, "C7':.25 G6':.25 E7:2.5 r:1 | r:4", glock, .4, -.2)
    s.line(0, "C6':.25 G5':.25 E6:1 r:2.5 | r:4", marimba, .45, .25)
    for k in range(8):  # brillo
        s.note(0, .75 + k * .25, xylo, midi(('G7', 'E7', 'C8', 'G7')[k % 4]), .2, .17 * .8 ** k, .7 if k % 2 else -.7)
    for i, m in enumerate(voicing('Cmaj7', 57)):
        s.note(0, .5 + i * .03, nylon, m, 2, .26, .5)
        s.note(0, .5, strings, m, 2.2, .06, -.8 if i % 2 else .8)
    s.note(0, .5, upright, midi('C3'), 1.5, .4)
    s.beat(0, '..x.x.x.o.......', 'tamb', .1, .6)
    return s, .8


def logros():
    """Pantalla de logros: la sala de trofeos. Solemne pero alegre; empieza con las tres notas que suben del record y la
    campanita contesta con las del logro."""
    s = Song(104, 16)
    ch = 'C Em7 F G Am7 F Dm7,G7 C F G Em7 Am7 Dm7 G7 C,F G7'
    a = ("C5:.5 D5:.5 E5:2 G5:1 | B5:1.5 A5:.5 G5:2 | A5:1 C6:1 F5:1 A5:1 | G5:2.5 r:.5 G5':.5 A5':.5 |"
         "C6:1.5 B5:.5 A5:1 E5:1 | F5:1 A5:1 C6:2 | D6:1 C6:1 B5:1 D6:1 | C6:3 r:1")
    b = ("A5:1.5 C6:.5 F6:2 | D6:1.5 B5:.5 G5:2 | G5:1 B5:1 E6:1 D6:1 | C6:2 A5:1 r:1 |"
         "F5:1 A5:1 D6:1 C6:1 | B5:1.5 D6:.5 G6:2 | E6:1 G5:1 A5:1 C6:1 | D6:1 B5:1 G5:1 r:1")
    s.line(0, a, trumpet, .25, -.25)
    s.line(0, a, rhodes, .2, .3)
    s.line(8, b, trumpet, .2, -.35, -12)
    s.line(8, b, melodica, .24, .25)
    for bar, t, notes in ((3, 1.5, 'D7 B6 G6'), (7, 1.5, 'C7 G6 E7'), (11, 2, 'C7 A6 E7'), (15, 2.5, 'D7 B6 G7')):
        for k, n in enumerate(notes.split()):
            s.note(bar, t + k * .25, glock, midi(n), .2 if k < 2 else .9, .26, .5)
    for bar, at, d, c in each(ch):
        r, f = low(c, 33)
        s.note(bar, at, upright, r, .9, .44)
        s.note(bar, at + d / 2, upright, f, .7, .34)
        if d == 4:
            s.note(bar, 3.5, upright, r + 12, .3, .24)
        v = voicing(c, 55)
        for k in range(int(d * 2)):  # arpa de guitarra
            s.note(bar, at + k / 2, nylon, v[(0, 1, 2, 3, 2, 1, 2, 3)[k] % len(v)] + (12 if bar >= 8 and k % 4 == 3 else 0), .5, .2, .6 if k % 2 else -.6)
        for m, p in zip(v, (-.8, .8, -.8, .8)):
            s.note(bar, at, strings, m, d * .95, .05 if bar < 8 else .065, p)
    for bar in range(16):
        end = bar % 8 == 7
        s.beat(bar, 'x.......x.......', 'kick', .32)
        s.beat(bar, 'x...............', 'tom', .16, -.3)
        s.beat(bar, '....x..ox.x.x...' if not end else '....x..oxoxoxoXX', 'brush', .17, .2)
        s.beat(bar, '..x...x...x...x.', 'tamb', .07, -.6)
        if bar in (0, 8):
            s.beat(bar, 'x...............', 'crash', .1, .4)
    return s, None


def level(x, rms, peak=.95):
    """Mismo volumen para todas; solo se redondean los golpes que pasan de .7."""
    x = x * (rms / np.sqrt(np.mean(x ** 2)))
    a, k = np.abs(x), .7
    return np.where(a > k, np.sign(x) * (k + (peak - k) * np.tanh((a - k) / (peak - k))), x)


def quiet_start(pcm, intro):
    """El primer bloque del bucle va sin prediccion y hace ruido si la musica suena fuerte. Suena lo mismo si el bucle
    empieza un poco despues y lo saltado va en la entrada: se busca, en los 2 s siguientes, donde menos se note."""
    first = pcm[intro:intro + 2 * RATE // 14 * 14].reshape(-1, 14, 2)
    k = 14 * (int(np.abs(first.astype(int)).max(axis=(1, 2))[RATE // 56:].argmin()) + RATE // 56)
    return np.concatenate([pcm, pcm[intro:intro + k]]), intro + k


def save(name, x, intro, listen):
    """El archivo lleva dos canales ADPCM seguidos, izquierda y derecha."""
    pcm = (np.clip(x, -1, 1) * 32767).astype('<i2')
    if len(x) > 8 * RATE and intro < len(x) / 2:  # lo que suena una vez no lo necesita
        pcm, intro = quiet_start(pcm, intro)
    with tempfile.TemporaryDirectory() as d:
        for c in 0, 1:
            pcm[:, c].tofile(f'{d}/{c}.raw')
            subprocess.run([TOOL, f'{d}/{c}.raw', f'{d}/{c}.adp', str(RATE), str(intro), str(len(pcm) - intro)], check=True)
        with open(f'{OUT}/{name}.adp', 'wb') as f:
            f.write(open(f'{d}/0.adp', 'rb').read() + open(f'{d}/1.adp', 'rb').read())
    if listen:
        with wave.open(f'{listen}/{name}.wav', 'wb') as w:
            w.setparams((2, 2, RATE, 0, 'NONE', ''))
            w.writeframes(pcm.tobytes())


SONGS = titulo, rutinas, entreno, final, arcade, accion, cabeza, presenta, resultado, record, crear, diario, flexiones, medalla, logro, logros
LEVELS = .15, .13, .16, .15, .15, .16, .115, .16, .15, .16, .14, .11, .135, .14, .12, .13


def make(fn, rms, listen):
    global rng
    rng = np.random.default_rng(7)  # cada cancion sale igual aunque se anadan otras
    sample.cache_clear()
    drum.cache_clear()
    s, intro = fn()
    if intro == 'una vez':  # toda la cancion es la entrada y el bucle, silencio
        n, tail = int((s.bar * 25 + RATE) / 14) * 14, RATE // 28 * 14
        s.x[n - RATE // 2:n] *= np.linspace(1, 0, RATE // 2)[:, None]
        s.x[n:] = 0
        s.x = s.x[:n + tail]
        save(fn.__name__, level(s.x, rms), n, listen)
        return
    if isinstance(intro, float):  # melodia corta: suena una vez y dura esos compases
        n = int(s.bar * intro / 14) * 14
        s.x[n - 9600:n] *= np.linspace(1, 0, 9600)[:, None]
        s.x, intro = s.x[:n], None
    x = np.concatenate([intro.x, s.x]) if intro else s.x
    save(fn.__name__, level(x, rms), intro.n if intro else 0, listen)


if __name__ == '__main__':
    listen = sys.argv[1] if len(sys.argv) > 1 else None
    with tempfile.TemporaryDirectory() as tmp:
        TOOL = f'{tmp}/adpcm'
        subprocess.run(['gcc', '-O2', '-std=gnu11', '-o', TOOL, f'{HERE}/adpcm.c', '-lm'], check=True)
        with ProcessPoolExecutor(mp_context=get_context('fork')) as pool:  # una cancion por nucleo
            list(pool.map(make, SONGS, LEVELS, [listen] * len(SONGS)))
