#!/usr/bin/env python3
"""Programmsymbol von GeoArrows: geknickte Pfeile auf hellem Grund, einer
(gruen) ist gerade auf dem Weg hinaus - wie im Spiel. Punkt fuer Punkt in
den 16 GEOS-Farben gezeichnet.

Erzeugt GeoArrow/gaicon.goh (gross 64x40, normal 48x30, klein 32x20,
Werkzeug 15x15 - alle 4 Bit mit Maske), icon/geoarrows-64x40.pcx zum
Nachbearbeiten im Icon-Editor und icon/vorschau.png.
Aufruf:  python3 tools/make_icon.py"""
import os
from PIL import Image

here = os.path.dirname(os.path.abspath(__file__))
GEOS = [(0,0,0),(0,0,170),(0,170,0),(0,170,170),(170,0,0),(170,0,170),(170,85,0),
        (170,170,170),(85,85,85),(85,85,255),(85,255,85),(85,255,255),(255,85,85),
        (255,85,255),(255,255,85),(255,255,255)]
T = -1
BLACK, GREEN, BROWN, LGRAY, DGRAY, WHITE = 0, 2, 6, 7, 8, 15

# Pfeile auf einem Raster von 10 x 6 Zellen: (Zeile, Spalte) Schwanz ... Spitze
ARROWS = [
    ([(0, 0), (1, 0), (2, 0), (2, 1), (2, 2), (1, 2), (0, 2), (0, 3)], BLACK),
    ([(5, 0), (5, 1), (5, 2), (5, 3), (4, 3), (3, 3)], BLACK),
    ([(1, 5), (1, 6), (2, 6), (3, 6), (3, 5), (4, 5), (5, 5), (5, 6), (5, 7)], BLACK),
    ([(0, 9), (0, 8), (1, 8), (2, 8), (3, 8)], BLACK),
    ([(4, 1), (3, 1), (3, 0)], GREEN),
]
SMALL = [
    ([(2, 0), (2, 1), (1, 1), (0, 1), (0, 2)], BLACK),
]


def icon(W, H, tool=False):
    img = [[T] * W for _ in range(H)]

    def rect(x0, y0, x1, y1, c):
        for y in range(max(0, y0), min(H, y1)):
            for x in range(max(0, x0), min(W, x1)):
                img[y][x] = c

    if tool:
        cells, cols, rows = SMALL, 3, 3
    else:
        cells, cols, rows = ARROWS, 10, 6
    C = min((W - 2) // cols, (H - 2) // rows)
    ox = (W - C * cols) // 2
    oy = (H - C * rows) // 2
    th = 2 if C >= 6 else 1
    # heller Grund mit Rahmen
    rect(ox - 1, oy - 1, ox + C * cols + 1, oy + C * rows + 1, WHITE)
    if not tool:
        rect(ox - 1, oy - 1, ox + C * cols + 1, oy, DGRAY)
        rect(ox - 1, oy + C * rows, ox + C * cols + 1, oy + C * rows + 1, DGRAY)
        rect(ox - 1, oy - 1, ox, oy + C * rows + 1, DGRAY)
        rect(ox + C * cols, oy - 1, ox + C * cols + 1, oy + C * rows + 1, DGRAY)

    def cx(c): return ox + c * C + C // 2

    def cy(r): return oy + r * C + C // 2

    for path, col in cells:
        for (r0, c0), (r1, c1) in zip(path, path[1:]):
            rect(min(cx(c0), cx(c1)) - (th - 1), min(cy(r0), cy(r1)) - (th - 1),
                 max(cx(c0), cx(c1)) + 1, max(cy(r0), cy(r1)) + 1, col)
        (r0, c0), (r1, c1) = path[-2], path[-1]
        dr, dc = r1 - r0, c1 - c0
        x, y = cx(c1), cy(r1)
        n = max(3, C * 2 // 3)
        for t in range(n):              # Spitze, nach vorn schmaler
            h = n - 1 - t
            t -= n // 3
            if dc:
                xx = x + dc * t
                rect(xx, y - h, xx + 1, y + h + 1, col)
            else:
                yy = y + dr * t
                rect(x - h, yy, x + h + 1, yy + 1, col)
    return img


SIZES = [
    ('GALargeIconMoniker', 'large', 'icon', 64, 40),
    ('GASmallIconMoniker', 'standard', 'icon', 48, 30),
    ('GATinyIconMoniker', 'tiny', 'icon', 32, 20),
    ('GAMiniIconMoniker', 'tiny', 'tool', 15, 15),
]


def bitmap(img):
    W = len(img[0])
    out = []
    for row in img:
        for x in range(0, W, 8):
            b = 0
            for k in range(8):
                if x + k < W and row[x + k] != T:
                    b |= 0x80 >> k
            out.append(b)
        for x in range(0, W, 2):
            a = max(row[x], 0)
            b = max(row[x + 1], 0) if x + 1 < W else 0
            out.append((a << 4) | b)
    return out


def fmt(d):
    return ',\n'.join('\t\t' + ', '.join('0x%02x' % v for v in d[i:i + 16])
                      for i in range(0, len(d), 16))


def to_image(img, bg):
    W, H = len(img[0]), len(img)
    im = Image.new('RGB', (W, H), bg)
    for y in range(H):
        for x in range(W):
            if img[y][x] != T:
                im.putpixel((x, y), GEOS[img[y][x]])
    return im


parts = ['/* Erzeugt von tools/make_icon.py - GeoArrows-Symbol (Pfeile auf hellem Grund) */\n\n']
imgs = []
for name, size, style, W, H in SIZES:
    img = icon(W, H, tool=(style == 'tool'))
    imgs.append(img)
    d = bitmap(img)
    parts.append('@visMoniker %s = {\n    size = %s;\n    style = %s;\n    aspectRatio = normal;\n'
                 '    color = color4;\n    cachedSize = %d, %d;\n    gstring {\n'
                 '\tGSDrawBitmapAtCP(%d),\n\tBitmap(%d, %d, BMC_UNCOMPACTED, (BMF_4BIT | BMT_MASK)),\n'
                 '%s,\n\tGSEndString()\n    }\n}\n\n' % (name, size, style, W, H, len(d) + 6, W, H, fmt(d)))
with open(os.path.join(here, '..', 'GeoArrow', 'gaicon.goh'), 'w') as f:
    f.write(''.join(parts))

pal = Image.new('P', (64, 40))
flat = []
for c in GEOS:
    flat += list(c)
pal.putpalette(flat + [0] * (768 - len(flat)))
pal.putdata([7 if v == T else v for row in imgs[0] for v in row])
pal.save(os.path.join(here, '..', 'icon', 'geoarrows-64x40.pcx'))

row = []
for bg in ((255, 255, 255), (170, 170, 170)):
    ims = [to_image(i, bg).resize((len(i[0]) * 4, len(i) * 4), Image.NEAREST) for i in imgs]
    w = sum(i.width for i in ims) + 20 * len(ims)
    canvas = Image.new('RGB', (w, 170), bg)
    x = 10
    for i in ims:
        canvas.paste(i, (x, 5))
        x += i.width + 20
    row.append(canvas)
prev = Image.new('RGB', (row[0].width, 340))
prev.paste(row[0], (0, 0))
prev.paste(row[1], (0, 170))
prev.save(os.path.join(here, '..', 'icon', 'vorschau.png'))
print('gaicon.goh, geoarrows-64x40.pcx und vorschau.png geschrieben')
