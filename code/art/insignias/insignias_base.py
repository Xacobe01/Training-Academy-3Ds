# Insignias de logros, medallas de record y escudo de nivel: python3 insignias.py carpeta_del_codigo . Salida en gfx/, con gfx/logros.t3s
import sys, os, math
from PIL import Image, ImageDraw
OUT = ''; S = 8; INK = (92, 40, 46); W = (255, 255, 255)
mix = lambda a, b, t: tuple(round(x + (y - x) * t) for x, y in zip(a, b))
class P:   # lienzo de 32 x 32 unidades, sea cual sea la salida
    def __init__(s, w=32, h=32): s.im = Image.new('RGBA', (w * S * 4, h * S * 4)); s.d = ImageDraw.Draw(s.im); s.k = S * 4; s.w, s.h = w, h
    def poly(s, p, c): s.d.polygon([(x * s.k, y * s.k) for x, y in p], fill=c)
    def disc(s, x, y, r, c): s.d.ellipse([(x - r) * s.k, (y - r) * s.k, (x + r) * s.k, (y + r) * s.k], fill=c)
    def box(s, x, y, w, h, r, c): s.d.rounded_rectangle([x * s.k, y * s.k, (x + w) * s.k, (y + h) * s.k], r * s.k, fill=c)
    def line(s, p, w, c):
        s.d.line([(x * s.k, y * s.k) for x, y in p], fill=c, width=round(w * s.k), joint='curve')
        for x, y in p: s.disc(x, y, w / 2, c)
    def arc(s, x, y, r, a, b, w, c): n = max(4, int(abs(b - a) / 6)); s.line([(x + r * math.cos(math.radians(a + (b - a) * i / n)), y + r * math.sin(math.radians(a + (b - a) * i / n))) for i in range(n + 1)], w, c)
    def save(s, name, px): s.im.resize((round(px * s.w / 32), round(px * s.h / 32)), Image.LANCZOS).save(f'{OUT}/{name}.png'); names.append(name + '.png')
names = []
# cada rareza, con su color y tambien con su forma
def shape(kind, r, cx=16, cy=16):
    n = 180; o = []
    for i in range(n):
        a = i / n * math.tau - math.pi / 2
        if kind == 0: q = r
        if kind == 1: k = math.tau / 6; b = (a + math.pi / 2) % k - k / 2; q = min(r * .93 * math.cos(k / 2) / math.cos(b) * 1.08, r)
        if kind == 2: q = r * (.945 + .055 * math.cos(10 * (a + math.pi / 2)))
        if kind == 3: q = r * (.89 + .11 * (1 - abs(((a + math.pi / 2) * 8 / math.tau) % 1 - .5) * 2) * -1 + .11) if 0 else r * (.84 + .16 * abs(((a + math.pi / 2) * 8 / math.tau) % 1 * 2 - 1))
        if kind == 4: q = r * (.8 + .2 * abs(((a + math.pi / 2) * 14 / math.tau) % 1 * 2 - 1))
        o.append((cx + q * math.cos(a), cy + q * math.sin(a)))
    return o
