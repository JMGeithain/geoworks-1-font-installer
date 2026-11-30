# Font-Installer: Symbol aus icon.txt (Pixelbild, erzeugt mit draw_art.py).
# Liefert out[name] = (w, h, farbig, Bild) wie make_icon.py von GeoZeit.
# Palettenindizes der 16 GEOS-Farben; T = durchsichtig.
import os
T = -1
IDX = {'K':0,'B':1,'G':2,'S':7,'D':8,'b':9,'Y':14,'W':15}
here = os.path.dirname(os.path.abspath(__file__))
art = {}; cur = None
for line in open(os.path.join(here, 'icon.txt')):
    line = line.rstrip('\n')
    if line.startswith('['): cur = line[1:-1]; art[cur] = []; continue
    if cur: art[cur].append(line)
def conv(rows):
    return [[T if c == '.' else IDX[c] for c in r] for r in rows]
def shrink(rows, w, h):
    # kleine Schwarzweiß-Symbole für die Listenansicht: Blatt mit A
    img = [[T] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            if x in (1, 10) and 0 <= y < h or y in (0, h - 1) and 1 <= x <= 10: img[y][x] = 0
            elif 1 < x < 10: img[y][x] = 15
    a = ['....', '.KK.', 'K..K', 'KKKK', 'K..K'] if h < 16 else ['.KK.', 'K..K', 'K..K', 'KKKK', 'K..K', 'K..K']
    oy = (h - len(a)) // 2
    for yy, r in enumerate(a):
        for xx, c in enumerate(r):
            if c == 'K': img[oy + yy][4 + xx] = 0
    # Pfeil und Ordner rechts
    for yy in range(h):
        for xx in range(14, w - 2):
            if yy >= h // 2 and (xx in (14, w - 3) or yy in (h // 2, h - 1)): img[yy][xx] = 0
            elif yy > h // 2: img[yy][xx] = 15
    mx = (14 + w - 3) // 2
    for yy in range(1, h // 2 - 1): img[yy][mx] = 0
    for k in range(3):
        if h // 2 - 2 - k >= 0:
            for xx in range(mx - k, mx + k + 1): img[h // 2 - 2 - k + k][xx] = 0
    return img
out = {}
for name in ('c64x40', 'm64x40', 'c48x30', 'm48x30'):
    rows = art[name]
    out[name] = (len(rows[0]), len(rows), name.startswith('c'), conv(rows))
out['m64x18'] = (64, 18, False, shrink(None, 30, 18))
out['m48x14'] = (48, 14, False, shrink(None, 26, 14))
# Breite muss zur Angabe passen
for k in ('m64x18', 'm48x14'):
    w, h, c, img = out[k]
    full = int(k[1:3])
    out[k] = (full, h, c, [r + [T] * (full - len(r)) for r in img])
if __name__ == '__main__':
    from PIL import Image
    PAL = [(0,0,0),(0,0,170),(0,170,0),(0,170,170),(170,0,0),(170,0,170),(170,85,0),(170,170,170),
           (85,85,85),(85,85,255),(85,255,85),(85,255,255),(255,85,85),(255,85,255),(255,255,85),(255,255,255)]
    tiles = []
    for name, (w, h, color, img) in out.items():
        im = Image.new('RGB', (w, h), (200, 200, 200))
        for y in range(h):
            for x in range(w):
                if img[y][x] != T: im.putpixel((x, y), PAL[img[y][x]])
        tiles.append(im.resize((w * 6, h * 6), Image.NEAREST))
    W = sum(t.width for t in tiles) + 20 * len(tiles); H = max(t.height for t in tiles)
    sheet = Image.new('RGB', (W, H), (255, 255, 255)); x = 0
    for t in tiles: sheet.paste(t, (x, 0)); x += t.width + 20
    sheet.save(os.path.join(here, 'preview.png'))
