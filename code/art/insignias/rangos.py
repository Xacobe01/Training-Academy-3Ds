# Medallas redondas de rango, sin numero ni aro de progreso (los pone la app): dibuja(p, clave) en un lienzo P de 32x32
import math, random
from insignias_base import P, shape, mix, INK, W
def ring(n, f, r, cx=16, cy=16): return [(cx + r * f(a) * math.sin(a), cy - r * f(a) * math.cos(a)) for a in (i * math.tau / n for i in range(n))]
def leaf(p, a, r, l, c, side):   # hoja de laurel sobre el borde
    x, y = 16 + r * math.sin(a), 16 - r * math.cos(a); t = a + side * 0.55; ux, uy = math.sin(t), -math.cos(t); vx, vy = -uy, ux
    for g, q in ((.9, INK), (0, c)):
        L = l + g; w = l * .36 + g; p.poly([(x - ux * g, y - uy * g), (x + ux * L * .35 + vx * w, y + uy * L * .35 + vy * w), (x + ux * L, y + uy * L), (x + ux * L * .35 - vx * w, y + uy * L * .35 - vy * w)], q)
def laurel(p, n, c, r=13.2, l=5):
    for s in (-1, 1):
        for i in range(n): leaf(p, math.pi - s * (.55 + i * .44), r, l, c, -s * -1 if s > 0 else s * 1 if 0 else (1 if s < 0 else -1))
def base(p, pts, edge, face, r=11.2, hi=.55):
    p.poly([(x + .5, y + .9) for x, y in grow(pts, 1.1)], INK); p.poly(grow(pts, 1.1), INK); p.poly(pts, edge); p.disc(16, 16, r, mix(edge, INK, .45)); p.disc(16, 16, r - .7, face); p.arc(16, 16, r - 2.2, 200, 252, 1.3, mix(face, W, hi))
grow = lambda pts, g: [(x + (x - 16) / max(1e-6, math.hypot(x - 16, y - 16)) * g, y + (y - 16) / max(1e-6, math.hypot(x - 16, y - 16)) * g) for x, y in pts]
poly = lambda n, r, rot=0: [(16 + r * math.sin(i * math.tau / n + rot), 16 - r * math.cos(i * math.tau / n + rot)) for i in range(n)]
def dibuja(p, k):
    R = 13.4
    if k == 'madera':
        base(p, ring(90, lambda a: 1 + .018 * math.sin(7 * a) + .014 * math.sin(13 * a), R), (128, 78, 40), (214, 160, 96), 11.6)
        for r in (9.3, 6.9, 4.4): p.arc(16.4, 16.2, r, 0, 360, .55, (184, 126, 68))
        p.line([(16, 27), (15.4, 23)], .6, (150, 96, 50)); p.line([(26.4, 13), (23, 14)], .6, (150, 96, 50))
    if k == 'piedra':
        rnd = random.Random(4); pts = [(16 + R * q * math.sin(a), 16 - R * q * math.cos(a)) for a, q in ((i * math.tau / 9 + rnd.uniform(-.12, .12), rnd.uniform(.95, 1.04)) for i in range(9))]
        base(p, pts, (128, 128, 122), (176, 176, 166), 11)
        for l in ([(8.5, 11), (11, 13), (10.4, 16)], [(22, 23.4), (21, 20.4), (23.6, 18.6)], [(20, 7), (19, 9.4)]): p.line(l, .7, (126, 126, 120))
    if k == 'hierro':
        base(p, ring(90, lambda a: 1, R), (74, 80, 92), (116, 124, 138), 10.4, .4)
        for i in range(8): a = i * math.tau / 8 + .39; p.disc(16 + 11.9 * math.sin(a), 16 - 11.9 * math.cos(a), 1.05, (184, 190, 200))
    if k == 'bronce': base(p, ring(160, lambda a: .965 + .035 * math.cos(16 * a), R + .4), (150, 82, 34), (212, 134, 72))
    if k == 'plata':
        base(p, poly(8, 14, math.pi / 8), (120, 136, 156), (196, 208, 222)); p.poly([(9.4, 20), (20, 9.4), (22.4, 11.8), (11.8, 22.4)], mix((196, 208, 222), W, .45))
    if k == 'oro':
        base(p, ring(160, lambda a: .945 + .055 * math.cos(12 * a), R + 1), (206, 130, 0), (254, 200, 44), 10.4)
        for i in range(12): a = i * math.tau / 12; p.disc(16 + 12.2 * math.sin(a), 16 - 12.2 * math.cos(a), 1.15, (255, 240, 150))
    if k == 'titanio':
        pts = poly(6, 14.4); base(p, pts, (70, 92, 170), (126, 150, 214), 10.6)
        for i, c in enumerate(((104, 196, 220), (92, 120, 214), (150, 96, 206), (206, 110, 176), (150, 96, 206), (92, 120, 214))):
            a, b = pts[i], pts[(i + 1) % 6]; s = .83; p.poly([a, b, (16 + (b[0] - 16) * s, 16 + (b[1] - 16) * s), (16 + (a[0] - 16) * s, 16 + (a[1] - 16) * s)], c)
    if k == 'diamante':
        pts = poly(10, 14); base(p, pts, (40, 150, 196), (120, 220, 240), 10.6)
        for i in range(10): p.poly([pts[i], pts[(i + 1) % 10], poly(10, 10.6, math.pi / 10)[i]], ((170, 240, 250), (70, 186, 220))[i % 2])
        p.disc(16, 16, 9.9, (96, 204, 232)); p.poly([(8.4, 13), (16, 6.6), (23.6, 13), (16, 15)], (170, 238, 250)); p.poly([(8.4, 13), (16, 15), (16, 25.6)], (78, 188, 222)); p.poly([(23.6, 13), (16, 15), (16, 25.6)], (50, 160, 204))
    if k == 'adamantio':
        st = ring(192, lambda a: .8 + .2 * abs((a * 12 / math.tau) % 1 * 2 - 1), 15); base(p, st, (18, 120, 104), (22, 66, 74), 11, .2)
        p.arc(16, 16, 9.7, 0, 360, .9, (80, 240, 190)); [p.poly([(16 + 12.6 * math.sin(a), 16 - 12.6 * math.cos(a)), (16 + 10.9 * math.sin(a + .13), 16 - 10.9 * math.cos(a + .13)), (16 + 10.9 * math.sin(a - .13), 16 - 10.9 * math.cos(a - .13))], (120, 255, 206)) for a in (i * math.tau / 12 for i in range(12))]
    if k == 'heroe':   # escudo griego rojo, con casco
        p.disc(16.4, 16.8, 14.6, INK); p.disc(16, 16, 14.6, INK); p.disc(16, 16, 13.5, (238, 180, 48)); p.disc(16, 16, 12, INK); p.disc(16, 16, 11.5, (190, 34, 40))
        for i in range(16): a = i * math.tau / 16; p.disc(16 + 12.75 * math.sin(a), 16 - 12.75 * math.cos(a), .62, (150, 84, 0))
        for i in range(8):
            a, h = i * math.tau / 8, math.tau / 16; p.poly([(16, 16), (16 + 11.5 * math.sin(a), 16 - 11.5 * math.cos(a)), (16 + 11.5 * math.sin(a + h / 2), 16 - 11.5 * math.cos(a + h / 2)), (16 + 11.5 * math.sin(a + h), 16 - 11.5 * math.cos(a + h))], (220, 62, 54))
        p.disc(16, 16, 8.4, (238, 180, 48)); p.disc(16, 16, 7.5, (160, 24, 34))
    if k == 'semidios':   # marmol con vetas, aro de oro y hojas
        st = ring(200, lambda a: .955 + .045 * math.cos(20 * a), 14.6); p.poly([(x + .4, y + .8) for x, y in grow(st, .9)], INK); p.poly(grow(st, .9), INK); p.poly(st, (250, 196, 50)); p.disc(16, 16, 12, (170, 104, 0)); p.disc(16, 16, 11.4, (240, 240, 246))
        for l in ([(6.5, 12), (10, 13.4), (12, 11), (16, 11.6)], [(25.6, 20), (22, 19), (20.4, 22), (16, 22.6)], [(20, 6), (21.4, 9), (25, 10)]): p.line(l, .6, (186, 190, 214))
        p.disc(16, 16, 8, (88, 168, 224)); p.disc(16, 16, 7.3, (58, 132, 200)); p.arc(16, 16, 5.9, 200, 250, 1, (186, 222, 246))
        for i in range(12): a = i * math.tau / 12 + .26; x, y = 16 + 9.8 * math.sin(a), 16 - 9.8 * math.cos(a); u = a + math.pi / 2 + .5; p.poly([(x - 1.9 * math.sin(u), y + 1.9 * math.cos(u)), (x + .75 * math.cos(u), y + .75 * math.sin(u)), (x + 1.9 * math.sin(u), y - 1.9 * math.cos(u)), (x - .75 * math.cos(u), y - .75 * math.sin(u))], (226, 160, 20))
    if k == 'olimpo':
        st = ring(320, lambda a: .74 + .26 * abs((a * 16 / math.tau) % 1 * 2 - 1), 15.6); p.poly([(x + .4, y + .7) for x, y in grow(st, .8)], INK); p.poly(st, (255, 206, 60)); p.disc(16, 16, 10.9, INK); p.disc(16, 16, 10, (222, 150, 20)); p.disc(16, 16, 9.2, (250, 250, 255)); p.disc(16, 16, 8.2, (120, 84, 206)); p.arc(16, 16, 6.9, 200, 250, 1.1, (204, 186, 250))
        p.poly([(17.6, .6), (11.8, 6), (15.2, 6), (13.8, 10), (20.4, 4.4), (16.9, 4.4)], INK); p.poly([(17, 1.8), (13.4, 5.3), (16.3, 5.3), (15.4, 8), (18.6, 5), (15.9, 5)], (255, 244, 150))
RANGOS = 'madera hierro bronce plata oro titanio adamantio heroe semidios olimpo'.split()
def corona(p, paso):   # laurel, detras del aro: paso II, dos ramas cortas; III, corona entera
    n, da, a0 = (4, .3, .42) if paso == 1 else (8, .3, .42)
    for s in (-1, 1):
        for g, cols in ((.8, (INK, INK)), (0, ((232, 160, 24), (255, 212, 84)))):
            for i in range(n):
                a = math.pi - s * (a0 + i * da); ox, oy = math.sin(a), -math.cos(a); gx, gy = s * oy, -s * ox   # hacia fuera, y a lo largo de la rama hacia arriba
                x, y = 16 + 12.4 * ox, 16 + 12.4 * oy; m = math.hypot(ox * .62 + gx, oy * .62 + gy); ux, uy = (ox * .62 + gx) / m, (oy * .62 + gy) / m; vx, vy = -uy, ux; L = 4.6 - .12 * i
                pts = [(t * L, 1.45 * math.sin(math.pi * t ** .8)) for t in (j / 8 for j in range(9))]
                pts = [(u - g + 2 * g * u / L, w + g) for u, w in pts] + [(u - g + 2 * g * u / L, -w - g) for u, w in pts[::-1]]
                p.poly([(x + ux * u + vx * w, y + uy * u + vy * w) for u, w in pts], cols[i % 2])
