"""Gulyabani'nin arka görünümünü ön sprite'lardan çizer (çıktılar data/sprites altında hazırdır).
kullanım: python tools/make_back.py <ön sprite klasörü> data/sprites
"""
import math, random, sys
from PIL import Image, ImageDraw

NAVY, SLATE, RED = (4, 5, 28), (30, 47, 58), (84, 13, 19)
HAIR = [(176, 182, 178), (150, 156, 155), (112, 119, 121), (202, 206, 198), (84, 90, 96)]
INK = (3, 2, 6, 255)

def warm(p):  # ten ve ahşap
    r, g, b, a = p
    return a > 127 and r > 45 and g > r * .38 and r > b * 1.18

def cloth(p):  # kaftan renkleri
    r, g, b, a = p
    if a < 128: return False
    return (b > r * 1.15 and r < 75 and b >= 20) or (r > 30 and g < r * .36 and b < r * .6)

def shade(c, k): return tuple(max(0, min(255, int(v * k))) for v in c[:3]) + (255,)

def make(front, name, seed):
    rnd = random.Random(seed)
    src = front.convert("RGBA").transpose(Image.FLIP_LEFT_RIGHT).resize((204, 305), Image.NEAREST)
    W, H = src.size
    s = src.load(); im = src.copy(); p = im.load()
    run = name.startswith("run")
    top = next(y for y in range(H) if any(s[x, y][3] > 127 for x in range(W)))
    tb = top + 36  # sarığın alt kenarı
    xs = [x for y in range(top, tb) for x in range(W) if s[x, y][3] > 127]
    cx, tw = (min(xs) + max(xs)) / 2, max(xs) - min(xs) + 1
    hem = max(y for y in range(H) if sum(cloth(s[x, y]) for x in range(W)) > 20)

    # 1) gövde: öndeki yüz, sakal, el ve baston yerine kaftanın sırtı
    spans = {}
    for y in range(tb, hem + 1):
        c = [x for x in range(W) if cloth(s[x, y])]
        if len(c) > 3: spans[y] = (min(c), max(c))
    ys = sorted(spans)
    for y in ys:  # satırlar arası titremeyi yumuşat
        near = [spans[k] for k in range(y - 3, y + 4) if k in spans]
        L = sorted(a for a, _ in near)[len(near) // 2]; R = sorted(b for _, b in near)[len(near) // 2]
        for x in range(L, R + 1):
            if run and s[x, y][3] < 128: continue  # koşarken bacak arası boşluk kalsın
            u = (x - L) / max(1, R - L)
            band = u * 12 + math.sin(y * .035 + u * 5) * .45 + (u - .5) * (y - tb) * .006
            col = [SLATE, NAVY, RED, NAVY, SLATE, NAVY][int(band) % 6]
            k = .55 + .6 * math.sin(math.pi * min(max(u, .03), .97)) ** .6
            if band % 1 < .13: k *= .7
            k *= rnd.uniform(.93, 1.07)
            if abs(x - cx - math.sin(y * .05) * 1.5) < 1 and y > tb + 70: k *= .35   # sırt dikişi
            p[x, y] = shade(col, k)
        for x in (L, R): p[x, y] = INK
    for x in range(W):  # etek: yırtık pırtık
        if cloth(s[x, hem]) and rnd.random() < .45:
            for d in range(rnd.randint(1, 5)): 
                if hem + 1 + d < H: p[x, hem + 1 + d] = shade(NAVY, 1.1)
    d = ImageDraw.Draw(im)
    # kambur omuz kıvrımları
    for side in (-1, 1):
        d.line([(cx + side * 34, tb + 40), (cx + side * 20, tb + 78), (cx + side * 5, tb + 92)], fill=INK, width=1)

    # 2) ayaklar: topuktan görünüş
    foot = {(x, y) for y in range(hem + 1, H) for x in range(W) if warm(s[x, y])}
    seen = set()
    for q in sorted(foot):
        if q in seen: continue
        stack, blob = [q], []; seen.add(q)
        while stack:
            x, y = stack.pop(); blob.append((x, y))
            for n in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                if n in foot and n not in seen: seen.add(n); stack.append(n)
        bx = [x for x, _ in blob]; by = [y for _, y in blob]
        if len(blob) < 60 or max(bx) - min(bx) < 9: continue  # baston olduğu gibi kalır
        mx, my, rx, ry = (min(bx) + max(bx)) / 2, (min(by) + max(by)) / 2, (max(bx) - min(bx)) / 2 + 1, (max(by) - min(by)) / 2 + 1
        for x, y in blob:
            dx, dy = (x - mx) / rx, (y - my) / ry
            k = 1.0 - .45 * abs(dx) - .15 * max(0, -dy)
            c = (126, 88, 68)
            if dy > .35 and abs(dx) < .55: c = (150, 104, 80)                 # topuk
            if abs(dx) < .09 and dy < .25: c = (160, 118, 92)                 # aşil kirişi
            if dy > .55 and (x * 3 + y) % 7 == 0: c = (70, 42, 32)            # çatlaklar
            p[x, y] = shade(c, k * rnd.uniform(.92, 1.06))
            if any((x + a, y + b) not in foot for a, b in ((1, 0), (-1, 0), (0, 1))): p[x, y] = INK

    if run:  # öndeki toz bulutu arkadan çizilmez
        for y in range(hem - 45, H):
            for x in range(W):
                r, g, b, a = p[x, y]
                if a and r > 105 and g > r * .86 and b > 75: p[x, y] = (0, 0, 0, 0)

    # yere basan ayaklarda parmaklar görünmez: yuvarlak topuk çiz
    flat, seen = [], set()
    for q in sorted(foot):
        if q in seen: continue
        stack, blob = [q], []; seen.add(q)
        while stack:
            x, y = stack.pop(); blob.append((x, y))
            for dx_, dy_ in ((1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (-1, -1), (1, -1), (-1, 1)):
                n = (x + dx_, y + dy_)
                if n in foot and n not in seen: seen.add(n); stack.append(n)
        bx = [x for x, _ in blob]; by = [y for _, y in blob]
        if len(blob) >= 60 and max(bx) - min(bx) >= 9: flat.append((min(bx), max(bx), min(by), max(by)))
    ground = max((b[3] for b in flat), default=0)
    for x0, x1, y0, y1 in flat:
        if y1 < ground - 6: continue  # havadaki ayağın tabanı görünür
        mx, w = (x0 + x1) / 2, (x1 - x0) / 2 + 1
        for y in range(y1 - 11, min(H, y1 + 3)):
            for x in range(max(0, x0 - 2), min(W, x1 + 3)):
                if p[x, y][3] and (warm(p[x, y]) or max(p[x, y][:3]) < 30): p[x, y] = (0, 0, 0, 0)
        fd = ImageDraw.Draw(im)
        fd.polygon([(mx - w * .34, y1 - 13), (mx + w * .34, y1 - 13), (mx + w * .62, y1 - 4), (mx + w * .5, y1 + 1), (mx - w * .5, y1 + 1), (mx - w * .62, y1 - 4)], fill=(112, 76, 58, 255), outline=INK)
        fd.ellipse([mx - w * .42, y1 - 8, mx + w * .42, y1], fill=(142, 97, 74, 255))
        fd.line([(mx, y1 - 13), (mx, y1 - 6)], fill=(164, 120, 94, 255), width=1)
        fd.line([(mx - w * .25, y1 - 1), (mx + w * .1, y1 - 3)], fill=(76, 46, 36, 255), width=1)

    # 3) uzun, dağınık ak saç
    hw = tw * .43
    end = tb + (96 if run else 112)
    left = [(cx - hw, tb - 6), (cx - hw - 8, tb + 34), (cx - hw - 7, tb + 66), (cx - hw + 3, end - 20)]
    right = [(cx + hw - 3, end - 24), (cx + hw + 8, tb + 62), (cx + hw + 8, tb + 30), (cx + hw, tb - 6)]
    jag = []
    n = 11
    for i in range(n + 1):
        u = i / n
        x = left[-1][0] + (right[0][0] - left[-1][0]) * u
        y = end - 22 + math.sin(u * math.pi) * 16 + (rnd.randint(8, 24) if i % 2 else -rnd.randint(0, 8))
        jag.append((x, y))
    poly = left + jag + right
    mask = Image.new("1", im.size, 0); ImageDraw.Draw(mask).polygon(poly, fill=1); m = mask.load()
    for y in range(H):
        for x in range(W):
            if m[x, y]: p[x, y] = HAIR[1] + (255,)
    for _ in range(360):  # saç telleri
        x = rnd.uniform(cx - hw - 6, cx + hw + 6); y = rnd.uniform(tb - 8, end)
        c = rnd.choices(HAIR, weights=(30, 26, 22, 8, 14))[0]
        phase = rnd.random() * 6
        for k in range(rnd.randint(10, 34)):
            xx = int(x + (x - cx) * k * .006 + math.sin(k * .17 + phase) * 1.6); yy = int(y + k)
            if 0 <= xx < W and 0 <= yy < H and m[xx, yy]: p[xx, yy] = c + (255,)
    for y in range(1, H - 1):
        for x in range(1, W - 1):
            if m[x, y]:
                if not (m[x - 1, y] and m[x + 1, y] and m[x, y + 1]): p[x, y] = INK
                else:  # kenarlara doğru gölge
                    k = 1 - .38 * min(1, abs(x - cx) / (hw + 8)) ** 2 - .22 * max(0, (y - tb - 55) / 70)
                    p[x, y] = shade(p[x, y], k)
    for side in (-1, 1):  # kaçak tutamlar
        x0 = cx + side * (hw - 4)
        for j in range(3):
            d.line([(x0 - side * j * 9, end - 14), (x0 - side * j * 7 + side * 3, end + 2 + j * 5), (x0 - side * j * 8, end + 14 + j * 7)], fill=HAIR[2] + (255,), width=1)

    # 4) sarık: arkadan düğüm ve sarkan uç
    turban = src.crop((0, 0, W, tb - 2))
    tp = turban.load()
    for y in range(turban.height):
        for x in range(W):
            r, g, b, a = tp[x, y]
            if a < 128 or warm(tp[x, y]) or r > 135: tp[x, y] = (0, 0, 0, 0)  # yüz parçaları
    im.alpha_composite(turban, (0, 0)); d = ImageDraw.Draw(im)
    d.polygon([(cx - hw + 2, tb - 14), (cx - 12, tb - 4), (cx + 12, tb - 4), (cx + hw - 2, tb - 14), (cx + hw - 5, tb - 1), (cx + 8, tb + 6), (cx - 8, tb + 6), (cx - hw + 5, tb - 1)], fill=(66, 74, 78, 255), outline=INK)
    tail = [(cx - 7, tb + 1), (cx + 7, tb + 1), (cx + 11, tb + 38), (cx + 6, tb + 33), (cx + 4, tb + 50), (cx - 2, tb + 37), (cx - 9, tb + 44)]
    d.polygon(tail, fill=(62, 70, 75, 255), outline=INK)
    for k in range(4): d.line([(cx - 6, tb + 6 + k * 8), (cx + 7, tb + 11 + k * 8)], fill=(92, 101, 104, 255))
    d.ellipse([cx - 8, tb - 6, cx + 8, tb + 7], fill=(80, 89, 93, 255), outline=INK)
    d.arc([cx - 5, tb - 4, cx + 5, tb + 5], 20, 250, fill=INK)

    if run:  # gövdeden kopuk artıkları sil
        seen, parts = set(), []
        for y in range(H):
            for x in range(W):
                if p[x, y][3] and (x, y) not in seen:
                    stack, part = [(x, y)], []; seen.add((x, y))
                    while stack:
                        a, b = stack.pop(); part.append((a, b))
                        for n in ((a + 1, b), (a - 1, b), (a, b + 1), (a, b - 1)):
                            if 0 <= n[0] < W and 0 <= n[1] < H and p[n][3] and n not in seen: seen.add(n); stack.append(n)
                    parts.append(part)
        for part in sorted(parts, key=len)[:-1]:
            if len(part) < 250:
                for q in part: p[q] = (0, 0, 0, 0)
    return im.resize((408, 610), Image.NEAREST)

if __name__ == "__main__":
    src, out = sys.argv[1], sys.argv[2]
    for i, n in enumerate(("idle", "walkleft", "walkright", "runleft", "runright")):
        make(Image.open(f"{src}/{n}.png"), n, 40 + i).save(f"{out}/back_{n}.png", optimize=True)
