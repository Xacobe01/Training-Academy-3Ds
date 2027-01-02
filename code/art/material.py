# El relieve de los botones de cada tema: de gfx/tN/mat.png a romfs/matN.bin. Uso: python3 art/material.py
# Dos capas de transparencia, la clara y la oscura, para que la app las pinte desde la misma imagen que las formas lisas (cambiar de imagen en cada boton era lo que mas tardaba).
import os
from PIL import Image
D = os.path.dirname(os.path.abspath(__file__)) + '/../'
W, H = 232, 66
for n in range(1, 9):
    p = f'{D}gfx/t{n}/mat.png'
    if not os.path.exists(p): continue
    m = Image.open(p).convert('RGBA')
    def capas(x0, y0, w, h):
        a, b = bytearray(), bytearray()
        for y in range(h):
            for x in range(w):
                r, g, b_, q = m.getpixel((x0 + x, y0 + y))
                L, A = (r + g + b_) / 765, q / 255
                c = A * L
                a.append(round(c * 255)); b.append(round((1 - (1 - A) / (1 - c)) * 255) if c < 1 else 0)
        return bytes(a), bytes(b)
    ta, tb = capas(0, 0, W, H); ra, rb = capas(0, 68, 10, 10)
    open(f'{D}romfs/mat{n}.bin', 'wb').write(ta + tb + ra + rb)
    print(n, 'capa oscura:', 'si' if any(tb) else 'no')
