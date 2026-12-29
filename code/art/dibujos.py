# Dibuja los fondos, la mascota y los iconos de la app. Salida en gfx/. Necesita Pillow.
import math, os
from PIL import Image, ImageChops, ImageDraw, ImageFont
S = 4
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'gfx')
INK = (92, 40, 46)
PAPER, PAPER2, DOODLE = (255, 246, 214), (252, 238, 190), (252, 224, 178)

class Pen:
    def __init__(s, w, h, bg=(0, 0, 0, 0)):
        s.im = Image.new('RGBA', (w * S, h * S), bg); s.d = ImageDraw.Draw(s.im); s.size = (w, h)
    def line(s, pts, w, c):
        p = [(x * S, y * S) for x, y in pts]
        s.d.line(p, fill=c, width=round(w * S), joint='curve')
        for x, y in p: s.d.ellipse([x - w * S / 2, y - w * S / 2, x + w * S / 2, y + w * S / 2], fill=c)
    def disc(s, x, y, r, c, ry=None):
        ry = ry or r; s.d.ellipse([(x - r) * S, (y - ry) * S, (x + r) * S, (y + ry) * S], fill=c)
    def box(s, x, y, w, h, r, c): s.d.rounded_rectangle([x * S, y * S, (x + w) * S, (y + h) * S], r * S, fill=c)
    def arc(s, x, y, r, a, b, w, c):
        s.line([(x + r * math.cos(math.radians(t)), y + r * math.sin(math.radians(t))) for t in range(a, b + 1, 6)], w, c)
    def done(s): return s.im.resize(s.size, Image.LANCZOS)

# ---- dibujos de fondo: mancuerna, disco, pesa rusa y barra ----
def doodle(p, k, x, y, a, z=1.0):
    ca, sa = math.cos(a), math.sin(a)
    R = lambda u, v: (x + z * (u * ca - v * sa), y + z * (u * sa + v * ca))
    L = lambda pts, w=3: p.line([R(*q) for q in pts], w, DOODLE)
    C = lambda u, v, r: L([(u + r * math.cos(t / 20 * math.tau), v + r * math.sin(t / 20 * math.tau)) for t in range(21)])
    Q = lambda u, v, w, h: L([(u, v), (u + w, v), (u + w, v + h), (u, v + h), (u, v)])
    if k == 0: L([(-10, 0), (10, 0)]); Q(-18, -11, 8, 22); Q(10, -11, 8, 22); L([(-23, -5), (-23, 5)]); L([(23, -5), (23, 5)])
    if k == 1: C(0, 0, 17); C(0, 0, 5); L([(9, -7), (12, -3)])
    if k == 2: C(0, 5, 13); L([(-8, -6), (-9, -16), (9, -16), (8, -6)])
    if k == 3: L([(-34, 0), (34, 0)]); [L([(s * u, -h), (s * u, h)]) for s in (-1, 1) for u, h in ((17, 14), (23, 10), (28, 6))]

def background(w, h, spots, top):
    p = Pen(w, h, PAPER)
    for y in range(0, h, 4): p.d.rectangle([0, (y + 2) * S, w * S, (y + 4) * S - 1], fill=PAPER2)
    for q in spots: doodle(p, *q)
    B = lambda x, y, ww, hh, c: p.d.rectangle([x * S, y * S, (x + ww) * S - 1, (y + hh) * S - 1], fill=c)
    if top:                                   # cabecera
        B(0, 0, w, 24, (250, 168, 24)); B(0, 24, w, 2, (150, 92, 20))
        for i in range(24):                   # oscurece hacia el centro
            t = i / 24; c = tuple(round(a + (b - a) * t) for a, b in zip((250, 168, 24), (206, 118, 14)))
            B(14 + i, 2, w - 2 * (14 + i), 20, c)
        B(0, 214, w, 26, (226, 190, 40)); B(0, 214, w, 2, (196, 158, 24))
    else:                                     # pie
        B(0, 213, w, 27, (250, 168, 24)); B(0, 213, w, 2, (150, 92, 20)); B(0, 236, w, 4, (222, 138, 18))
    p.done().convert('RGB').save(f'{OUT}/{"arriba" if top else "abajo"}.png')

# ---- entrenador: dibujo propio inspirado en el Mii mas duro de Wii Sports ----
SKIN, SKIN_D, SKIN_L = (190, 98, 56), (156, 74, 42), (226, 140, 92)
BLACK, SHIRT, SHIRT_D, PANTS = (40, 30, 32), (250, 132, 30), (214, 100, 16), (70, 76, 96)
def coach(name, dy=0, eyes='open', arms='rest', mouth='frown'):
    W, H = 132, 142
    p = Pen(W, H); cx, hy = 66, 47 + dy; o = 2.4
    for s in (-1, 1):                          # piernas y zapatillas
        p.line([(cx + s * 8, 112), (cx + s * 9, 130)], 13, INK); p.line([(cx + s * 8, 112), (cx + s * 9, 129)], 13 - 2 * o, PANTS)
        p.box(cx + s * 11 - 11, 127, 22, 11, 5, INK); p.box(cx + s * 11 - 9, 129, 18, 7, 3, (255, 255, 255))
    def limb(pts):                             # manga naranja y antebrazo
        p.line(pts, 11, INK); p.line(pts[1:], 11 - 2 * o, SKIN); p.line(pts[:2], 11 - 2 * o, SHIRT)
    def bell(x, y, r=12):
        p.line([(x - r, y), (x + r, y)], 4, INK)
        for s in (-1, 1): p.box(x + s * r - 4.5, y - 10, 9, 20, 2.5, INK); p.box(x + s * r - 2.5, y - 8, 5, 16, 1, (92, 170, 226))
        p.disc(x, y, 6.5, INK); p.disc(x, y, 6.5 - o, SKIN)
    sh = 92 + dy
    if arms == 'point':                        # brazo que senala el bocadillo
        limb([(cx - 17, sh), (cx - 36, sh + 3), (cx - 52, sh - 3)])
        p.disc(cx - 53, sh - 3, 6.5, INK); p.line([(cx - 53, sh - 4), (cx - 61, sh - 6)], 6.5, INK)
        p.disc(cx - 53, sh - 3, 6.5 - o, SKIN); p.line([(cx - 53, sh - 4), (cx - 61, sh - 6)], 6.5 - 2 * o + 1, SKIN)
    if arms == 'up':
        for s in (-1, 1): limb([(cx + s * 17, sh), (cx + s * 38, sh - 6), (cx + s * 47, 38)]); bell(cx + s * 47, 31)
    elif arms != 'point':
        limb([(cx - 17, sh), (cx - 33, sh + 12), (cx - 22, sh + 23)])
    body = [(cx - 15, 84 + dy), (cx + 15, 84 + dy), (cx + 23, 114), (cx - 23, 114)]
    p.d.polygon([(x * S, y * S) for x, y in body], fill=INK); p.line(body + body[:1], 7, INK)
    inner = [(cx - 14, 86 + dy), (cx + 14, 86 + dy), (cx + 21, 113), (cx - 21, 113)]
    p.d.polygon([(x * S, y * S) for x, y in inner], fill=SHIRT); p.line(inner + inner[:1], 3, SHIRT)
    p.line([(cx - 20, 113), (cx + 20, 113)], 3.4, SHIRT_D)
    if arms in ('rest', 'point'): limb([(cx + 17, sh), (cx + 33, sh + 10), (cx + 40, sh + 2 - dy)]); bell(cx + 41, sh - 2 - dy)
    if arms == 'curl': limb([(cx + 17, sh), (cx + 31, sh + 16), (cx + 48, sh - 3)]); bell(cx + 51, sh - 6, 9)   # codo junto al cuerpo y mancuerna delante del hombro, sin tapar la cara
    if arms == 'down': limb([(cx + 17, sh), (cx + 31, sh + 14), (cx + 41, sh + 30)]); bell(cx + 44, sh + 33, 9)
    # cabeza: craneo ancho arriba y mandibula mas estrecha
    def head(d, c):
        p.disc(cx, hy - 6, 34 - d, c, 36 - d)
        p.box(cx - 32 + d, hy - 8, 64 - 2 * d, 44 - d, 20, c)
    head(0, INK); head(o, SKIN_D)
    m = Pen(W, H); m.disc(cx - 2, hy - 8, 29, (255, 255, 255), 32); m.box(cx - 28, hy - 8, 54, 38, 18, (255, 255, 255))
    p.im.paste(Image.new('RGBA', p.im.size, SKIN + (255,)), (0, 0), m.im.split()[3]); p.d = ImageDraw.Draw(p.im)
    p.disc(cx - 11, hy - 25, 9, SKIN_L, 6)
    for s in (-1, 1):                          # sombra de la barba
        p.line([(cx + s * 28, hy + 8), (cx + s * 25, hy + 22)], 4, (134, 72, 48))
    # perilla: anillo alrededor de la boca y punta en la barbilla
    p.disc(cx, hy + 23, 16, BLACK, 14); p.box(cx - 15, hy + 22, 30, 16, 7, BLACK)
    zig = [(cx - 17, hy + 30), (cx - 12, hy + 41), (cx - 7, hy + 37), (cx, hy + 45), (cx + 7, hy + 37), (cx + 12, hy + 41), (cx + 17, hy + 30)]
    p.d.polygon([(x * S, y * S) for x, y in zig], fill=BLACK)
    p.disc(cx, hy + 22, 11.5, SKIN, 8.5)
    if mouth == 'frown': p.line([(cx - 8, hy + 25), (cx - 4, hy + 21.5), (cx, hy + 22.5), (cx + 4, hy + 21.5), (cx + 8, hy + 25)], 2.4, BLACK)
    elif mouth == 'talk': p.disc(cx, hy + 23, 6.5, BLACK, 5); p.disc(cx, hy + 25.5, 4, (206, 84, 70), 2)
    else:
        p.d.pieslice([(cx - 9) * S, (hy + 10) * S, (cx + 9) * S, (hy + 29) * S], 0, 180, fill=BLACK)
        p.box(cx - 6.5, hy + 19.5, 13, 3.4, 1, (255, 255, 255))
    p.arc(cx, hy + 9, 7.5, 0, 180, 2.4, BLACK); p.disc(cx, hy + 7, 6.6, SKIN); p.disc(cx - 1.5, hy + 5, 2.8, SKIN_L)   # nariz
    for s in (-1, 1):                          # ojos y cejas
        ex, ey = cx + s * 15, hy - 3
        if eyes == 'open':
            p.disc(ex, ey, 8.6, BLACK, 6); p.disc(ex, ey + .8, 6.4, (255, 255, 255), 3.7); p.disc(ex - s * .6, ey, 3.1, BLACK); p.disc(ex + .6, ey - 1.2, 1, (255, 255, 255))
        elif eyes == 'shut': p.line([(ex - 7, ey + 1), (ex + 7, ey + 1)], 3, BLACK)
        else: p.arc(ex, ey + 5, 7, 205, 335, 3, BLACK)
        lift = 4 if eyes == 'happy' else 0
        p.line([(ex - s * 10, ey - 5 - lift), (ex - s * 3, ey - 9 - lift), (ex + s * 10, ey - 6 - lift)], 5, BLACK)
    p.done().save(f'{OUT}/{name}.png')

# ---- iconos blancos de 26x26 ----
def icons():
    W = (255, 255, 255)
    p = Pen(26, 26); p.box(4, 3, 18, 20, 3, W); [p.line([(9, y), (18, y)], 1.6, (72, 52, 168)) for y in (8, 12, 16)]; p.line([(6.5, 3), (6.5, 23)], 1, (72, 52, 168)); p.done().save(f'{OUT}/i_diario.png')
    p = Pen(26, 26); p.box(3, 5, 20, 18, 3, W); [p.line([(x, 3), (x, 7)], 2.4, W) for x in (8, 18)]; [p.box(6 + 5.2 * i, 11 + 5.5 * j, 3.6, 3.6, .8, (40, 122, 70)) for i in range(3) for j in range(2)]; p.done().save(f'{OUT}/i_semana.png')
    p = Pen(26, 26); p.line([(3, 20), (9, 13), (14, 16), (22, 6)], 3, W); p.line([(16, 5.5), (22.5, 5.5), (22.5, 12)], 3, W); p.done().save(f'{OUT}/i_progreso.png')
    p = Pen(26, 26); p.disc(13, 21, 2.4, W); [p.arc(13, 21, q, 225, 315, 2.8, W) for q in (8, 14)]; p.done().save(f'{OUT}/i_sync.png')
    p = Pen(26, 26); p.box(2, 7, 22, 13, 6, W); G = (24, 124, 168); p.line([(5.5, 13.5), (11.5, 13.5)], 2.2, G); p.line([(8.5, 10.5), (8.5, 16.5)], 2.2, G); p.disc(16, 15, 1.6, G); p.disc(20, 12, 1.6, G); p.done().save(f'{OUT}/i_juego.png')
    p = Pen(16, 16); p.line([(3, 8.5), (6.5, 12), (13, 4.5)], 3, W); p.done().save(f'{OUT}/i_ok.png')

# ---- letras del titulo y estrella de la pantalla de inicio ----
def title():
    f = ImageFont.truetype(os.path.join(OUT, '..', 'fonts', 'Fredoka-Negrita.ttf'), 72 * S)
    # TRAINING, ocho letras altas: se dibujan estiradas y el contorno se pone despues, para que sea igual de grueso por todos lados
    W, H, WIDE, TALL = 48, 86, 51, 80                             # la casilla, y el cuerpo de la letra a lo ancho y a lo alto
    def fat(m, r):                                                # engorda la mancha r puntos
        o = m.copy()
        for k in range(48): o = ImageChops.lighter(o, ImageChops.offset(m, round(r * S * math.cos(k * math.pi / 24)), round(r * S * math.sin(k * math.pi / 24))))
        return o
    for name, c, d in (('t', (222, 84, 48), (150, 44, 20)), ('r', (240, 150, 20), (164, 88, 0)), ('a', (46, 146, 84), (20, 88, 46)), ('i2', (90, 70, 200), (48, 34, 128)),
                       ('n', (178, 54, 130), (108, 24, 78)), ('i3', (28, 142, 192), (12, 84, 120)), ('n2', (222, 84, 48), (150, 44, 20)), ('g2', (46, 146, 84), (20, 88, 46))):
        m = Image.new('L', (W * S * 2, H * S)); ImageDraw.Draw(m).text((W * S, H / 2 * S - 2 * S), name[0].upper(), font=f.font_variant(size=TALL * S), fill=255, anchor='mm')
        g = Image.new('L', (W * S, H * S)); m = m.resize((round(m.width * WIDE / TALL), m.height), Image.LANCZOS); g.paste(m, ((g.width - m.width) // 2, 0))
        o = Image.new('RGBA', g.size, (0, 0, 0, 0))
        for dx, dy, fill, r in ((1.6, 3.4, INK, 4.4), (0, 0, INK, 4.4), (0, 0, (255, 255, 255), 2.9), (0, 1.8, d, 0), (0, 0, c, 0)):
            k = ImageChops.offset(fat(g, r) if r else g, round(dx * S), round(dy * S)); o.paste(fill + (255,), (0, 0), k) if fill == INK and dx else o.alpha_composite(Image.merge('RGBA', [Image.new('L', g.size, v) for v in fill] + [k]))
        o.resize((W, H), Image.LANCZOS).save(f'{OUT}/t_{name}.png')
    big = f.font_variant(size=122 * S)                            # cuenta atras
    for name, word, w, c, d in (('n_3', '3', 104, (222, 84, 48), (150, 44, 20)), ('n_2', '2', 104, (240, 150, 20), (164, 88, 0)),
                                ('n_1', '1', 104, (28, 142, 192), (12, 84, 120)), ('n_ya', '¡YA!', 236, (46, 146, 84), (20, 88, 46)),
                                ('n_go', 'GO!', 236, (46, 146, 84), (20, 88, 46))):
        fb = big if w == 104 else f.font_variant(size=98 * S)
        p = Pen(w, 132); x, y = w * S / 2, (64 if w == 104 else 55) * S
        for dx, dy, fill, st in ((3, 6, INK, 8), (0, 0, INK, 8), (0, 0, (255, 255, 255), 5), (0, 3, d, 0), (0, 0, c, 0)):
            p.d.text((x + dx * S, y + dy * S), word, font=fb, fill=fill, anchor='mm', stroke_width=round(st * S), stroke_fill=fill)
        p.done().save(f'{OUT}/{name}.png')
    p = Pen(236, 62); g = f.font_variant(size=40 * S)            # placa de ACADEMY
    p.box(5, 6, 228, 54, 14, INK); p.box(1, 1, 228, 54, 14, INK); p.box(4, 4, 222, 48, 11, (150, 44, 20)); p.box(7, 7, 216, 42, 9, (222, 84, 48))
    x = 115 * S - g.getlength('ACADEMY') / 2 - 6 * 2.2 * S
    for ch in 'ACADEMY':
        p.d.text((x, 27 * S), ch, font=g, fill=(255, 255, 255), anchor='lm'); x += g.getlength(ch) + 4.4 * S
    p.done().save(f'{OUT}/placa.png')
    p = Pen(74, 34); g = f.font_variant(size=23 * S)              # etiqueta de 3DS, bajo la placa; el cuerpo, sin sombra, tiene el centro en 35, 15.5
    p.box(3, 4, 68, 29, 11, INK); p.box(1, 1, 68, 29, 11, INK); p.box(3.6, 3.6, 62.8, 23.8, 8.6, (236, 160, 24)); p.box(3.6, 3.6, 62.8, 21.4, 8.6, (255, 212, 60))
    x = 35 * S - (sum(g.getlength(ch) for ch in '3DS') + 4.8 * S) / 2
    for ch in '3DS':
        p.d.text((x, 14.2 * S), ch, font=g, fill=INK, anchor='lm'); x += g.getlength(ch) + 2.4 * S
    p.done().save(f'{OUT}/etiqueta.png')
    k = Image.open(f'{OUT}/m_a.png').crop((28, 5, 104, 97)); bg = Image.new('RGBA', (76, 92), (0, 0, 0, 0)); bg.alpha_composite(k)   # icono
    ic = Image.new('RGBA', (48 * S, 48 * S), (255, 206, 72, 255)); q = ImageDraw.Draw(ic); c = 24 * S
    for i in range(0, 12, 2): q.pieslice([-c, -c, 3 * c, 3 * c], i * 30, i * 30 + 30, fill=(255, 232, 140))
    k = bg.resize((37 * S, round(37 * S * 92 / 76)), Image.LANCZOS); ic.alpha_composite(k, (round(5.5 * S), 2 * S))
    ic.convert('RGB').resize((48, 48), Image.LANCZOS).save(f'{OUT}/../icon.png')
    p = Pen(28, 28)
    pts = lambda r: [((14 + r * (1 if i % 2 == 0 else .48) * math.sin(i * math.pi / 5)) * S, (15 - r * (1 if i % 2 == 0 else .48) * math.cos(i * math.pi / 5)) * S) for i in range(10)]
    p.d.polygon(pts(13), fill=INK); p.d.polygon(pts(9.4), fill=(255, 224, 60)); p.done().save(f'{OUT}/estrella.png')

background(400, 240, [(1, 40, 62, .2), (0, 128, 52, -.4), (2, 214, 74, .15), (3, 316, 60, .2), (0, 380, 116, 1.0), (2, 28, 150, -.2), (3, 118, 138, -.15), (1, 214, 160, .6), (0, 300, 158, .35), (1, 382, 188, .1), (0, 72, 196, .5), (2, 168, 194, .1)], True)
background(320, 240, [(3, 60, 26, -.15), (1, 158, 30, .3), (2, 246, 32, .2), (0, 30, 96, .6), (1, 300, 98, .1), (3, 176, 104, .2), (2, 96, 128, -.2), (0, 252, 158, -.5), (1, 28, 178, .2), (3, 158, 186, -.1)], False)
coach('m_a'); coach('m_b', 2); coach('m_parpadeo', 0, 'shut'); coach('m_curl', 0, 'open', 'curl'); coach('m_baja', 0, 'open', 'down'); coach('m_bien', 0, 'happy', 'up', 'grin')
coach('m_habla', 0, 'open', 'rest', 'talk'); coach('m_punta', 0, 'open', 'point'); coach('m_puntah', 0, 'open', 'point', 'talk')
icons()
title()
