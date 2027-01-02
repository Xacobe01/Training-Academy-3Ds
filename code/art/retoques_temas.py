# Retoques de dos fondos de los temas, tras el repaso de QA (1.1): python3 art/retoques_temas.py, una sola vez sobre los de bloque-3.
# Calistenia: cabecera mas oscura y sin nubes. En casa: la franja de abajo, mas clara y con las vetas casi borradas.
import os
from PIL import Image, ImageDraw
G = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'gfx')
im = Image.open(f'{G}/arriba3.png').convert('RGB'); S = 4
h = Image.new('RGB', (400 * S, 24 * S)); d = ImageDraw.Draw(h)
a, b = (48, 118, 186), (36, 104, 172)
for y in range(24 * S): d.line([(0, y), (400 * S, y)], fill=tuple(round(p + (q - p) * y / (24 * S)) for p, q in zip(a, b)))
d.rounded_rectangle([66 * S, 3 * S, 334 * S - 1, 21 * S - 1], 9 * S, fill=(24, 84, 150))
im.paste(h.resize((400, 24), Image.LANCZOS), (0, 0)); im.save(f'{G}/arriba3.png')
im = Image.open(f'{G}/arriba4.png').convert('RGB'); p = im.load()
for y in range(216, 240):
    for x in range(400): p[x, y] = tuple(round(n + (v - o) * .25) for v, o, n in zip(p[x, y], (206, 156, 104), (216, 170, 120)))
im.save(f'{G}/arriba4.png')
