"""Aphasia glyph cipher: Polish letters as handwriting broken by a damaged hand.

Each letter = polylines on a 0..1 cell. A fixed per-letter rule (the cipher) breaks it:
  rule 0: last stroke dropped     rule 1: mirrored left-right     rule 2: first stroke doubled
Levels: 0 = intact handwriting, 1 = cipher applied, 2 = cipher + strokes fading out (high insanity).
Outputs Art/Glyphs/: glyph_key.png (decoder sheet, devs only) and atlas_L{0,1,2}.png (8x4 grid, 128px cells).
"""
import math, random
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

OUT = Path(__file__).resolve().parents[2] / "Art" / "Glyphs"
OUT.mkdir(parents=True, exist_ok=True)

def arc(cx, cy, rx, ry, a0, a1, n=14):
    return [(cx + rx * math.cos(math.radians(a0 + (a1 - a0) * i / n)),
             cy + ry * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]

BOWL = arc(.5, .62, .2, .18, 0, 360)
BASE = {  # lowercase cursive-ish skeletons, y down, x-height ~ .44-.80
 "a": [BOWL, [(.7, .44), (.7, .8), (.78, .84)]],
 "b": [[(.3, .15), (.3, .8)], arc(.48, .62, .18, .18, 180, 540)],
 "c": [arc(.52, .62, .2, .18, 40, 320)],
 "d": [arc(.46, .62, .18, .18, 0, 360), [(.64, .15), (.64, .82)]],
 "e": [[(.32, .62), (.7, .62)] + arc(.5, .62, .2, .18, 0, 315)],
 "f": [arc(.58, .3, .14, .14, 0, -180)[::-1] + [(.44, .95)], [(.3, .48), (.66, .48)]],
 "g": [BOWL, [(.7, .44), (.7, .95)] + arc(.5, .95, .2, .1, 0, 160)],
 "h": [[(.3, .15), (.3, .82)], arc(.48, .58, .18, .14, 180, 360) + [(.66, .82)]],
 "i": [[(.5, .45), (.5, .82)], [(.5, .3), (.51, .31)]],
 "j": [[(.56, .45), (.56, .95)] + arc(.42, .95, .14, .08, 0, 150), [(.56, .3), (.57, .31)]],
 "k": [[(.32, .15), (.32, .82)], [(.66, .46), (.34, .64), (.68, .82)]],
 "l": [[(.46, .12), (.46, .76)] + arc(.56, .76, .1, .06, 180, 60)],
 "m": [[(.24, .45), (.24, .82)], arc(.37, .56, .13, .11, 180, 360) + [(.5, .82)], arc(.63, .56, .13, .11, 180, 360) + [(.76, .82)]],
 "n": [[(.3, .45), (.3, .82)], arc(.48, .58, .18, .14, 180, 360) + [(.66, .82)]],
 "o": [arc(.5, .62, .19, .18, -90, 270)],
 "p": [[(.3, .45), (.3, .98)], arc(.48, .62, .18, .18, 180, 540)],
 "r": [[(.36, .45), (.36, .82)], arc(.54, .56, .18, .1, 190, 320)],
 "s": [arc(.5, .53, .15, .09, -20, -270)[::-1] + arc(.5, .71, .15, .09, -90, 160)],
 "t": [[(.46, .25), (.46, .76)] + arc(.56, .76, .1, .06, 180, 60), [(.3, .45), (.66, .45)]],
 "u": [[(.3, .45)] + arc(.48, .66, .18, .16, 180, 0)[::-1][::-1] + [(.66, .45)], [(.66, .45), (.68, .84)]],
 "w": [[(.2, .45), (.33, .82), (.5, .55), (.67, .82), (.8, .45)]],
 "y": [[(.3, .45), (.5, .78)], [(.7, .45), (.4, .98)]],
 "z": [[(.3, .46), (.7, .46), (.3, .82), (.72, .82)]],
}
OGONEK = arc(.72, .9, .07, .07, 270, 90)
ACUTE = [(.48, .3), (.6, .18)]
LETTERS = [("a", "a"), ("ą", "a+O"), ("b", "b"), ("c", "c"), ("ć", "c+A"), ("d", "d"), ("e", "e"), ("ę", "e+O"),
           ("f", "f"), ("g", "g"), ("h", "h"), ("i", "i"), ("j", "j"), ("k", "k"), ("l", "l"), ("ł", "l+S"),
           ("m", "m"), ("n", "n"), ("ń", "n+A"), ("o", "o"), ("ó", "o+A"), ("p", "p"), ("r", "r"), ("s", "s"),
           ("ś", "s+A"), ("t", "t"), ("u", "u"), ("w", "w"), ("y", "y"), ("z", "z"), ("ź", "z+A"), ("ż", "z+D")]

def strokes_for(spec):
    base, _, mark = spec.partition("+")
    s = [list(p) for p in BASE[base]]
    s += {"O": [OGONEK], "A": [ACUTE], "S": [[(.32, .6), (.62, .4)]], "D": [[(.5, .28), (.51, .29)]], "": []}[mark]
    return s

# Alien script: each letter maps to a procedurally built glyph from a non-Latin stroke vocabulary.
def _alien(idx, salt=0):
    r = random.Random(7919 * (idx + 3) + 104729 * salt)
    out = []
    kind = (idx + salt) % 4
    if kind == 0: out.append([(.5, .18), (.5, .88)])                        # spine
    elif kind == 1: out.append(arc(.5, .55, .26, .3, 200, 520, 18))          # open ring
    elif kind == 2: out.append([(.22, .82), (.5, .2), (.78, .82)])           # peak
    else: out.append(arc(.5, .3, .24, .22, 0, 180, 12) + [(.5, .9)])         # canopy + tail
    for _ in range(2 + idx % 3):
        t = r.random()
        cx, cy = r.uniform(.28, .72), r.uniform(.25, .85)
        if t < .3: out.append(arc(cx, cy, .12, .1, r.choice([0, 90, 180, 270]), r.choice([0, 90, 180, 270]) + 200, 10))  # crescent
        elif t < .55: out.append([(cx - .14, cy), (cx + .14, cy + r.uniform(-.08, .08))])  # bar
        elif t < .8: out.append([(cx, cy), (cx + r.uniform(-.15, .15), cy - .14), (cx + r.uniform(-.1, .1), cy - .2)])  # hook
        else: out.append([(cx, cy), (cx + .012, cy + .012)])               # dot
    return out

SALT = {}
def _bits(st):
    im = Image.new("L", (48, 48), 0); dd = ImageDraw.Draw(im)
    for line in st: dd.line([(x * 48, y * 48) for x, y in line], fill=255, width=3)
    return im.tobytes()
def _settle():
    done = []
    for i in range(32):
        for salt in range(200):
            b = _bits(_alien(i, salt))
            if all(sum((x > 0) != (y > 0) for x, y in zip(b, o)) >= 70 for o in done):
                SALT[i] = salt; done.append(b); break
        else:
            raise RuntimeError(f"no unique glyph for {i}")
_settle()

def cipher(idx, strokes):
    return _alien(idx, SALT[idx])

def draw(img, ox, oy, size, strokes, seed, fade=0.0):
    rnd = random.Random(seed)
    d = ImageDraw.Draw(img)
    w = max(2, size // 22)
    for s in strokes:
        pts = [(ox + (x + rnd.uniform(-.012, .012)) * size, oy + (y + rnd.uniform(-.012, .012)) * size) for x, y in s]
        for a, b in zip(pts, pts[1:]):
            if fade and rnd.random() < fade:
                continue  # stroke breaks off
            d.line([a, b], fill=(18, 16, 14, 255), width=w)
            d.ellipse([a[0] - w / 2, a[1] - w / 2, a[0] + w / 2, a[1] + w / 2], fill=(18, 16, 14, 255))

C = 128
for level in (0, 1, 2):
    atlas = Image.new("RGBA", (C * 8, C * 4), (0, 0, 0, 0))
    for i, (ch, spec) in enumerate(LETTERS):
        st = strokes_for(spec) if level == 0 else cipher(i, strokes_for(spec))
        draw(atlas, (i % 8) * C, (i // 8) * C, C, st, seed=i, fade=0.45 if level == 2 else 0.0)
    atlas.save(OUT / f"atlas_L{level}.png")

# Decoder key sheet (for the team, not shipped): letter | intact | cipher
font = ImageFont.truetype("arial.ttf", 22)
key = Image.new("RGBA", (4 * 300, 8 * 110 + 40), (236, 228, 210, 255))
kd = ImageDraw.Draw(key)
kd.text((10, 8), "Undertow script — one alien glyph per Polish letter (decoder key, do not ship)", fill=(60, 50, 40), font=font)
for i, (ch, spec) in enumerate(LETTERS):
    ox, oy = (i // 8) * 300 + 10, (i % 8) * 110 + 40
    kd.text((ox, oy + 36), f"{ch}", fill=(90, 70, 50), font=font)
    draw(key, ox + 70, oy, 100, strokes_for(spec), seed=i)
    draw(key, ox + 180, oy, 100, cipher(i, strokes_for(spec)), seed=i)
key.save(OUT / "glyph_key.png")
print("GLYPHS written", OUT)

# Uniqueness check: every cipher glyph must differ from every other and from its own intact form.
import itertools
def raster(st, seed):
    im = Image.new("L", (48, 48), 0); dd = ImageDraw.Draw(im)
    for line in st: dd.line([(x * 48, y * 48) for x, y in line], fill=255, width=3)
    return im.tobytes()
R = [raster(cipher(i, strokes_for(sp)), i) for i, (_, sp) in enumerate(LETTERS)]
I = [raster(strokes_for(sp), i) for i, (_, sp) in enumerate(LETTERS)]
diff = lambda a, b: sum(1 for x, y in zip(a, b) if (x > 0) != (y > 0))
bad = [(LETTERS[i][0], LETTERS[j][0], diff(R[i], R[j])) for i, j in itertools.combinations(range(32), 2) if diff(R[i], R[j]) < 60]
weak = [(LETTERS[i][0], diff(R[i], I[i])) for i in range(32) if diff(R[i], I[i]) < 60]
print("GLYPHS collisions", bad); print("GLYPHS too-close-to-plain", weak)
