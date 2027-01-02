# Insignias de logros, medallas de record y escudo de nivel: python3 insignias.py carpeta_del_codigo . Salida en gfx/, con gfx/logros.t3s
import sys, os, math
from PIL import Image, ImageDraw
OUT = os.path.abspath(sys.argv[1]) + '/gfx'; S = 8; INK = (92, 40, 46); W = (255, 255, 255)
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
TIER = [((206, 128, 70), (140, 74, 30)), ((150, 172, 196), (92, 110, 136)), ((250, 190, 32), (188, 116, 0)), ((150, 78, 208), (88, 34, 140)), ((232, 62, 56), (142, 20, 34))]
def frame(k, c, d, off):
    p = P(); p.poly(shape(k, 15.6, 16.4, 16.5), INK); p.poly(shape(k, 15.2, 15.6, 15.4), INK); p.poly(shape(k, 13.7, 15.6, 15.4), d if not off else mix(d, W, .1))
    inner = 11.4 if k < 3 else 10.8 if k == 3 else 10.2
    if k == 4 and not off: p.poly(shape(k, 12.9, 15.6, 15.4), (255, 206, 60))
    p.disc(15.6, 15.4, inner, mix(c, W, .5) if not off else mix(c, W, .25)); p.disc(15.6, 15.4, inner - 1.1, c)
    if not off: p.arc(15.6, 15.4, inner - 2.6, 196, 250, 1.3, mix(c, W, .65))
    return p
for off in (0, 1):
    for k, (c, d) in enumerate(TIER):
        if off: c, d = (206, 200, 190), (158, 150, 144)
        for s, px in (('g', 96), ('p', 28)): frame(k, c, d, off).save(f'lg_{"x" if off else "m"}{k}{s}', px)
# dibujos blancos del centro
def icon(i):
    p = P(); L = lambda a, w=2.6: p.line(a, w, W)
    def bell(y, half=12, big=6):
        L([(16 - half, y), (16 + half, y)], 2)
        for s in (-1, 1): p.box(16 + s * (half - 4) - 1.8, y - big, 3.6, 2 * big, 1, W); p.box(16 + s * (half - .2) - 1.3, y - big * .62, 2.6, big * 1.24, .8, W)
    if i == 0:
        L([(9, 16), (23, 16)], 3); [p.box(16 + s * 8.5 - 2.4, 8, 4.8, 16, 1.6, W) for s in (-1, 1)]; [p.box(16 + s * 12.6 - 1.4, 11.5, 2.8, 9, 1, W) for s in (-1, 1)]
    if i == 1:
        p.box(5, 7, 22, 20, 3, W); [L([(x, 4.4), (x, 9)], 2.6) for x in (11, 21)]; cut = (0, 0, 0, 0); p.box(7.6, 13, 16.8, 11.4, 1, cut); [p.box(9.2 + j * 5, 15, 3.6, 3, .6, W) for j in range(3)]; [p.box(9.2 + j * 5, 19.8, 3.6, 3, .6, W) for j in range(2)]
    if i == 2: p.disc(16, 19.5, 8.6, W); L([(10.6, 14), (11.6, 6.6), (20.4, 6.6), (21.4, 14)], 3.2); p.disc(16, 19.5, 3, (0, 0, 0, 0))
    if i == 3:
        p.poly([(9, 5), (23, 5), (22, 15), (18.6, 19), (13.4, 19), (10, 15)], W); [p.arc(16 + s * 7.6, 9.6, 3.8, 90 + (90 if s < 0 else -90) - 80, 90 + (90 if s < 0 else -90) + 80, 2, W) for s in (-1, 1)]; L([(16, 18), (16, 24)], 3); p.box(10, 23.6, 12, 3.6, 1.2, W)
    if i == 4: [p.box(5.6 + 11 * a, 5.6 + 11 * b, 9.4, 9.4, 2, W) for a in (0, 1) for b in (0, 1)]
    if i == 5: L([(4, 5.5), (28, 5.5)], 2.6); p.disc(16, 11, 3.3, W); L([(9.5, 6), (11, 14.5), (21, 14.5), (22.5, 6)], 2.6); L([(16, 15), (16, 21)], 5); L([(14.6, 21), (14, 28)], 2.6); L([(17.4, 21), (18, 28)], 2.6)
    if i == 6: p.disc(25, 11, 3.2, W); L([(21.5, 14.2), (4.5, 22.5)], 4); L([(20.5, 15), (21, 24)], 2.6); L([(4.5, 22.5), (4, 25)], 2.4); L([(3, 26.6), (28, 26.6)], 1.6)
    if i == 7: p.disc(16, 18, 9.8, W); p.disc(16, 18, 7, (0, 0, 0, 0)); L([(16, 18), (16, 13)], 2.2); L([(16, 18), (19.4, 19.6)], 2.2); L([(16, 8), (16, 5)], 2.6); L([(13, 4.4), (19, 4.4)], 2.4); L([(24, 9.4), (25.6, 7.8)], 2.4)
    if i == 8: bell(9.5, 12.5, 5.6); L([(11.5, 10), (12.5, 18)], 2.4); L([(20.5, 10), (19.5, 18)], 2.4); p.disc(16, 17.6, 3, W); p.box(5, 21.4, 22, 3.6, 1.2, W); [L([(x, 25), (x, 28)], 2.2) for x in (9, 23)]
    if i == 9: bell(10.5, 12.5, 5); p.disc(16, 5.6, 3, W); L([(16, 11), (14, 18)], 5); L([(13.6, 18.4), (21, 19.6), (18, 27)], 2.8); L([(17.4, 27.4), (21.6, 27.4)], 2.2)
    if i == 10: bell(22, 12.5, 5.6); L([(16, 17), (16, 6)], 3); L([(11.4, 10), (16, 5.4), (20.6, 10)], 3)
    if i == 11: L([(20, 4.5), (28, 15)], 3.6); L([(13.5, 21), (17, 12), (23, 10.5)], 2.8); L([(13.5, 21), (6.6, 15)], 4.6); p.disc(5.4, 10.4, 3, W); L([(3.6, 20.6), (9, 26.4), (18, 26.4)], 2.6)
    if i == 12: L([(5, 3.6), (5, 28.4)], 2.8); L([(5.4, 11), (13, 13.6)], 2.4); L([(5.4, 20), (13, 14.6)], 2.4); p.disc(14, 9.6, 2.9, W); L([(13.6, 14.2), (20, 14.2)], 4.4); L([(20, 14), (28.4, 13)], 2.6); L([(20, 14.6), (28, 16.4)], 2.6)
    if i == 13: p.arc(16, 11.4, 5.8, 190, 400, 3.6, W); L([(20.2, 15.4), (16.2, 18), (16.2, 20.6)], 3.6); p.disc(16.2, 26, 2.3, W)
    star = lambda x, y, r, k=.34, n=4: p.poly([(x + r * (1 if j % 2 == 0 else k) * math.sin(j * math.pi / n), y - r * (1 if j % 2 == 0 else k) * math.cos(j * math.pi / n)) for j in range(2 * n)], W)
    if i == 14: star(14, 17.5, 11); star(24.5, 7.4, 5.6)
    if i == 15:
        p.poly([(16.6, 3), (21.5, 9.5), (24.6, 15.6), (24.4, 21), (21, 26), (16, 28), (11, 26), (7.6, 21), (8, 15), (11, 11.6), (12.6, 14.6), (15, 10.4)], W); p.poly([(16.4, 16), (19.6, 20.6), (19, 24), (16, 25.6), (13, 24), (12.6, 20.8)], (0, 0, 0, 0))
    if i == 16: p.poly([(4.6, 9), (11, 14.6), (16, 5.6), (21, 14.6), (27.4, 9), (25, 22), (7, 22)], W); p.box(7, 23.6, 18, 3.6, 1.2, W); [p.disc(x, y, 2, W) for x, y in ((4.6, 8.6), (16, 5.4), (27.4, 8.6))]
    if i == 17: L([(16, 26), (16, 8)], 4.4); L([(8.4, 14), (16, 6.4), (23.6, 14)], 4.4)
    if i == 18: [L([(7.4, y + 8), (16, y), (24.6, y + 8)], 4.4) for y in (5.4, 15.4)]
    if i == 19: p.arc(16, 13, 5.4, 180, 360, 3, W); L([(10.6, 13), (10.6, 16)], 3); L([(21.4, 13), (21.4, 16)], 3); p.box(7, 14.6, 18, 13, 2.6, W); p.disc(16, 20, 2, (0, 0, 0, 0)); p.box(15, 20, 2, 4.4, .8, (0, 0, 0, 0))
    return p
for i in range(20):
    for s, px in (('g', 50), ('p', 15)): icon(i).save(f'lg_i{i}{s}', px)
# medallas de record: peso mas alto (oro, cinta roja) y repeticiones (oro, cinta azul)
for n, (c, d) in (('peso', ((222, 58, 44), (150, 26, 26))), ('reps', ((36, 124, 206), (16, 72, 140)))):
    p = P(32, 40)
    for s in (-1, 1):
        q = [(16 + s * 1, 0), (16 + s * 10.5, 0), (16 + s * 5.5, 17), (16 - s * 3.5, 17)]; p.poly([(x, y) for x, y in q], INK); q = [(16 + s * 2.2, 1), (16 + s * 9, 1), (16 + s * 4.6, 16), (16 - s * 2.4, 16)]; p.poly(q, d if s < 0 else c)
        p.poly([(16 + s * 4.7, 1), (16 + s * 6.5, 1), (16 + s * 2, 16), (16 + s * .2, 16)], W if s > 0 else mix(d, W, .6))
    p.poly(shape(2, 14, 16.5, 26), INK); p.poly(shape(2, 13.6, 16, 25.2), INK); p.poly(shape(2, 12.4, 16, 25.2), (196, 120, 0)); p.disc(16, 25.2, 10.6, (255, 232, 130)); p.disc(16, 25.2, 9.7, (252, 192, 36)); p.arc(16, 25.2, 8.2, 195, 250, 1, (255, 246, 196))
    q = icon(2 if n == 'peso' else 17).im.resize((round(15.5 * p.k), round(15.5 * p.k)), Image.LANCZOS) if n == 'peso' else None
    if q is None:   # dos flechas en circulo: una repeticion mas
        q = P(); q.arc(16, 16, 10, 200, 330, 4, W); q.arc(16, 16, 10, 20, 150, 4, W)
        q.poly([(28.4, 5.6), (27.6, 16.4), (18.6, 11.4)], W); q.poly([(3.6, 26.4), (4.4, 15.6), (13.4, 20.6)], W); q = q.im.resize((round(14 * p.k), round(14 * p.k)), Image.LANCZOS)
    ink = Image.new('RGBA', q.size, INK + (255,)); ink.putalpha(q.getchannel('A')); p.im.alpha_composite(ink, (round(16 * p.k - q.width / 2), round(25.2 * p.k - q.height / 2)))
    p.save('lg_' + n, 96)
# medallas de rango, en tres tamaños; una por clave, en el orden de RANGOS
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rangos
for k in rangos.RANGOS:
    p = rangos.P(); rangos.dibuja(p, k)
    for s, px in (('g', 92), ('m', 50), ('p', 27)): p.im.resize((px, px), Image.LANCZOS).save(f'{OUT}/lg_r_{k}{s}.png'); names.append(f'lg_r_{k}{s}.png')
for q in (1, 2):
    p = rangos.P(); rangos.corona(p, q)
    for s, px in (('g', 132), ('m', 84)): p.im.resize((px, px), Image.LANCZOS).save(f'{OUT}/lg_c{q}{s}.png'); names.append(f'lg_c{q}{s}.png')
open(f'{OUT}/logros.t3s', 'w').write('--atlas -f rgba8888 -z auto\n' + '\n'.join(names) + '\n')
