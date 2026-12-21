"""Draws the lock screen's picture (FramedVI 2.0.0): scripts/phone_wallpaper_lock_screen/atlas.png
(1024 x 1024).

Everything in it is drawn here (no game files): the lock screen's background (left, 512 x 896),
128 px cells on the right for the weather icons and the lock screen's signs, and the clock's
digits along the bottom (y 896..1024), drawn from Roboto Medium (Apache License 2.0; Dear ImGui
ships it as misc/fonts/Roboto-Medium.ttf). phone_wallpaper_lock_screen.luau names the cells by number
(CELLS below, same order) and takes the digits' places from the line this prints (DIGITS).

    python -I -B src/tools/make_atlas.py --ttf <Roboto-Medium.ttf> [out.png] [preview.png]
"""
import math
import sys
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

SIZE = 1024
CELL = 128
SS = 4  # each cell is drawn 4x and scaled down, for smooth edges
C = CELL * SS  # 512: a cell's drawing size

# Cell order (index: name): the 4 x 7 block right of the background (x 512..1024, y 0..896),
# at most 28. The row under it (y 896..1024) holds the clock's digits.
CELLS = [
    "sun", "moon", "partly_day", "partly_night",
    "cloud", "overcast", "drizzle", "rain",
    "heavy_rain", "thunder", "fog", "haze",
    "hail", "wind", "hurricane", "showers_day",
    "showers_night", "unlock", "bell", "lock",
]

SUN = (255, 200, 61)
SUN_EDGE = (255, 170, 30)
MOON = (244, 236, 205)
CLOUD_TOP = (255, 255, 255)
CLOUD_BOTTOM = (205, 214, 228)
DARK_TOP = (168, 178, 194)
DARK_BOTTOM = (112, 122, 140)
RAIN = (90, 180, 255)
BOLT = (255, 214, 64)
FOG = (205, 213, 224)
WHITE = (255, 255, 255)


def cell_origin(i):
    if i < 28:
        return 512 + (i % 4) * CELL, (i // 4) * CELL
    j = i - 28
    return j * CELL, 896


def mask():
    return Image.new("L", (C, C), 0)


def fill(canvas, m, top, bottom=None):
    """Paints colour through mask m, a vertical gradient when bottom is given."""
    if bottom is None:
        layer = Image.new("RGBA", (C, C), top + (255,))
    else:
        layer = Image.new("RGBA", (C, C))
        d = ImageDraw.Draw(layer)
        for y in range(C):
            t = y / (C - 1)
            col = tuple(int(top[k] + (bottom[k] - top[k]) * t) for k in range(3))
            d.line([(0, y), (C, y)], fill=col + (255,))
    alpha = ImageChops.multiply(layer.getchannel("A"), m)
    layer.putalpha(alpha)
    canvas.alpha_composite(layer)


def circle(d, cx, cy, r, val=255):
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=val)


def cloud_mask(dx=0, dy=0, s=1.0):
    m = mask()
    d = ImageDraw.Draw(m)
    def p(x, y):
        return dx + 256 + (x - 256) * s, dy + 256 + (y - 256) * s
    for (x, y, r) in ((250, 250, 112), (160, 300, 80), (352, 292, 92)):
        cx, cy = p(x, y)
        circle(d, cx, cy, r * s)
    x0, y0 = p(88, 300)
    x1, y1 = p(436, 382)
    d.rounded_rectangle([x0, y0, x1, y1], radius=80 * s, fill=255)
    return m


def shadow_under(canvas, m, strength=70):
    """A soft dark edge under a shape, so white clouds read on a light background too."""
    sh = m.filter(ImageFilter.GaussianBlur(10))
    layer = Image.new("RGBA", (C, C), (20, 30, 50, 0))
    layer.putalpha(sh.point(lambda v: v * strength // 255))
    shifted = Image.new("RGBA", (C, C))
    shifted.paste(layer, (0, 8))
    canvas.alpha_composite(shifted)


def sun(canvas, cx=256, cy=256, r=96, rays=True, scale=1.0):
    r *= scale
    if rays:
        m = mask()
        d = ImageDraw.Draw(m)
        for k in range(8):
            a = math.pi / 4 * k
            x0, y0 = cx + math.cos(a) * (r + 34 * scale), cy + math.sin(a) * (r + 34 * scale)
            x1, y1 = cx + math.cos(a) * (r + 92 * scale), cy + math.sin(a) * (r + 92 * scale)
            w = 30 * scale
            d.line([(x0, y0), (x1, y1)], fill=255, width=int(w))
            circle(d, x0, y0, w / 2)
            circle(d, x1, y1, w / 2)
        fill(canvas, m, SUN)
    m = mask()
    circle(ImageDraw.Draw(m), cx, cy, r)
    glow = m.filter(ImageFilter.GaussianBlur(18))
    g = Image.new("RGBA", (C, C), SUN + (0,))
    g.putalpha(glow.point(lambda v: v * 90 // 255))
    canvas.alpha_composite(g)
    fill(canvas, m, (255, 222, 96), SUN_EDGE)


def moon(canvas, cx=256, cy=256, r=120, scale=1.0):
    r *= scale
    m = mask()
    d = ImageDraw.Draw(m)
    circle(d, cx, cy, r)
    circle(d, cx + r * 0.55, cy - r * 0.42, r * 0.86, 0)
    fill(canvas, m, (255, 246, 214), (226, 214, 176))


def cloud(canvas, dx=0, dy=0, s=1.0, dark=False):
    m = cloud_mask(dx, dy, s)
    shadow_under(canvas, m)
    if dark:
        fill(canvas, m, DARK_TOP, DARK_BOTTOM)
    else:
        fill(canvas, m, CLOUD_TOP, CLOUD_BOTTOM)


def drops(canvas, xs, y0, length, width, colour=RAIN, slant=26):
    m = mask()
    d = ImageDraw.Draw(m)
    for x in xs:
        d.line([(x, y0), (x - slant, y0 + length)], fill=255, width=width)
        circle(d, x, y0, width / 2)
        circle(d, x - slant, y0 + length, width / 2)
    fill(canvas, m, colour)


def bars(canvas, rows, colour=FOG, width=30):
    m = mask()
    d = ImageDraw.Draw(m)
    for (x0, x1, y) in rows:
        d.line([(x0, y), (x1, y)], fill=255, width=width)
        circle(d, x0, y, width / 2)
        circle(d, x1, y, width / 2)
    fill(canvas, m, colour)


def bolt(canvas, dx=0, dy=0):
    m = mask()
    pts = [(286, 300), (210, 412), (262, 412), (230, 500), (330, 370), (274, 370), (312, 300)]
    ImageDraw.Draw(m).polygon([(x + dx, y + dy) for x, y in pts], fill=255)
    fill(canvas, m, BOLT, (255, 170, 0))


def draw_cell(name):
    canvas = Image.new("RGBA", (C, C), (0, 0, 0, 0))
    if name == "sun":
        sun(canvas)
    elif name == "moon":
        moon(canvas)
    elif name in ("partly_day", "partly_night"):
        if name == "partly_day":
            sun(canvas, cx=330, cy=190, r=80, scale=0.9)
        else:
            moon(canvas, cx=330, cy=190, r=96, scale=0.9)
        cloud(canvas, dx=-30, dy=50, s=0.9)
    elif name == "cloud":
        cloud(canvas, dy=10)
    elif name == "overcast":
        cloud(canvas, dx=60, dy=-50, s=0.75, dark=True)
        cloud(canvas, dx=-20, dy=30, s=0.9)
    elif name == "drizzle":
        cloud(canvas, dy=-50, s=0.92)
        m = mask()
        d = ImageDraw.Draw(m)
        for (x, y) in ((180, 400), (250, 440), (320, 400), (215, 480), (290, 485)):
            circle(d, x, y, 14)
        fill(canvas, m, RAIN)
    elif name == "rain":
        cloud(canvas, dy=-60, s=0.92)
        drops(canvas, (200, 268, 336), 372, 92, 22)
    elif name == "heavy_rain":
        cloud(canvas, dy=-70, s=0.95, dark=True)
        drops(canvas, (170, 230, 290, 350), 362, 120, 22)
    elif name == "thunder":
        cloud(canvas, dy=-70, s=0.95, dark=True)
        drops(canvas, (170, 370), 372, 80, 20)
        bolt(canvas, dx=-10, dy=-10)
    elif name == "fog":
        bars(canvas, ((110, 400, 170), (150, 430, 250), (90, 360, 330), (170, 420, 410)))
    elif name == "haze":
        sun(canvas, cx=256, cy=200, r=74, scale=1.0)
        bars(canvas, ((110, 400, 360), (150, 430, 430)), colour=(235, 220, 190))
    elif name == "hail":
        cloud(canvas, dy=-60, s=0.92)
        m = mask()
        d = ImageDraw.Draw(m)
        for (x, y) in ((190, 410), (262, 450), (334, 410)):
            circle(d, x, y, 24)
        fill(canvas, m, (226, 240, 255))
        m2 = mask()
        d2 = ImageDraw.Draw(m2)
        for (x, y) in ((190, 410), (262, 450), (334, 410)):
            d2.ellipse([x - 24, y - 24, x + 24, y + 24], outline=255, width=6)
        fill(canvas, m2, RAIN)
    elif name == "wind":
        m = mask()
        d = ImageDraw.Draw(m)
        w = 28
        d.line([(90, 200), (330, 200)], fill=255, width=w)
        d.arc([290, 120, 410, 200 + 40], start=180, end=90 + 180 + 90, fill=255, width=w)
        d.line([(90, 290), (400, 290)], fill=255, width=w)
        d.arc([360, 210, 460, 290 + 2], start=200, end=450, fill=255, width=w)
        d.line([(120, 380), (300, 380)], fill=255, width=w)
        d.arc([260, 380 - 2, 360, 460], start=-90, end=150, fill=255, width=w)
        for (x, y) in ((90, 200), (90, 290), (120, 380)):
            circle(d, x, y, w / 2)
        fill(canvas, m, FOG)
    elif name == "hurricane":
        m = mask()
        d = ImageDraw.Draw(m)
        w = 34
        d.ellipse([256 - 62, 256 - 62, 256 + 62, 256 + 62], outline=255, width=w)
        # two arms leaving the ring on opposite sides and sweeping round it
        d.arc([256 - 150, 256 - 150, 256 + 150, 256 + 150], start=205, end=320, fill=255, width=w)
        d.arc([256 - 150, 256 - 150, 256 + 150, 256 + 150], start=25, end=140, fill=255, width=w)
        d.line([(256 - 62 + w / 2, 256), (256 - 136, 256 - 64)], fill=255, width=w)
        d.line([(256 + 62 - w / 2, 256), (256 + 136, 256 + 64)], fill=255, width=w)
        fill(canvas, m, (255, 120, 104), (230, 70, 70))
    elif name in ("showers_day", "showers_night"):
        if name == "showers_day":
            sun(canvas, cx=340, cy=170, r=70, scale=0.85)
        else:
            moon(canvas, cx=340, cy=170, r=86, scale=0.85)
        cloud(canvas, dx=-24, dy=-10, s=0.85)
        drops(canvas, (196, 264, 332), 400, 74, 20)
    elif name == "unlock":
        m = mask()
        d = ImageDraw.Draw(m)
        d.ellipse([28, 28, 484, 484], outline=255, width=26)
        w = 40
        d.line([(256, 380), (256, 150)], fill=255, width=w)
        d.line([(256, 140), (160, 236)], fill=255, width=w)
        d.line([(256, 140), (352, 236)], fill=255, width=w)
        for (x, y) in ((256, 380), (160, 236), (352, 236), (256, 140)):
            circle(d, x, y, w / 2)
        fill(canvas, m, WHITE)
    elif name == "bell":
        m = mask()
        d = ImageDraw.Draw(m)
        d.pieslice([126, 96, 386, 356], start=180, end=360, fill=255)
        d.polygon([(126, 226), (386, 226), (420, 390), (92, 390)], fill=255)
        d.rounded_rectangle([70, 372, 442, 410], radius=19, fill=255)
        circle(d, 256, 444, 40)
        circle(d, 256, 92, 26)
        fill(canvas, m, WHITE)
    elif name == "lock":
        m = mask()
        d = ImageDraw.Draw(m)
        d.arc([150, 70, 362, 290], start=180, end=360, fill=255, width=44)
        d.line([(172, 180), (172, 250)], fill=255, width=44)
        d.line([(340, 180), (340, 250)], fill=255, width=44)
        d.rounded_rectangle([110, 230, 402, 450], radius=44, fill=255)
        circle(d, 256, 330, 30, 0)
        d.line([(256, 330), (256, 390)], fill=0, width=26)
        fill(canvas, m, WHITE)
    return canvas.resize((CELL - 8, CELL - 8), Image.LANCZOS)


def background():
    w, h = 512, 896
    img = Image.new("RGBA", (w, h))
    d = ImageDraw.Draw(img)
    stops = [(0.0, (10, 14, 34)), (0.45, (24, 20, 56)), (0.78, (52, 26, 70)), (1.0, (86, 34, 78))]
    for y in range(h):
        t = y / (h - 1)
        for (t0, c0), (t1, c1) in zip(stops, stops[1:]):
            if t0 <= t <= t1:
                u = (t - t0) / (t1 - t0)
                col = tuple(int(c0[k] + (c1[k] - c0[k]) * u) for k in range(3))
                break
        d.line([(0, y), (w, y)], fill=col + (255,))
    # A sunset glow low in the middle and a cool one at the top.
    for (box, colour, alpha, blur) in (
        ((40, 690, 472, 1060), (255, 118, 92), 120, 90),
        ((-120, -260, 360, 200), (70, 90, 200), 70, 110),
    ):
        g = Image.new("L", (w, h), 0)
        ImageDraw.Draw(g).ellipse(box, fill=alpha)
        g = g.filter(ImageFilter.GaussianBlur(blur))
        layer = Image.new("RGBA", (w, h), colour + (0,))
        layer.putalpha(g)
        img.alpha_composite(layer)
    return img


# The clock's digits: white on clear along the bottom row, each in its own slot (its advance
# wide), all on one baseline. DIGIT_SIZE is the font's size in pixels: the digits stand about
# 110 px tall, as large as the lock screen draws them.
DIGIT_SIZE = 152
DIGIT_TOP = 898  # the slots' top in the atlas
DIGIT_BASE = 1012  # the baseline
DIGIT_BOTTOM = 1016  # the slots' bottom


def clock_digits(atlas, ttf):
    font = ImageFont.truetype(str(ttf), DIGIT_SIZE)
    places, x = {}, 6
    for ch in "0123456789:":
        adv = round(font.getlength(ch))
        mask = Image.new("L", (adv + 8, SIZE - 896), 0)
        ImageDraw.Draw(mask).text((4, DIGIT_BASE - 896), ch, fill=255, font=font, anchor="ls")
        glyph = Image.new("RGBA", mask.size, WHITE + (0,))
        glyph.putalpha(mask)
        atlas.alpha_composite(glyph, (x - 4, 896))
        places[ch] = (x, adv)
        x += adv + 8
    assert x <= SIZE, "the digits do not fit the row"
    return places


def main():
    args = sys.argv[1:]
    ttf = None
    if "--ttf" in args:
        i = args.index("--ttf")
        ttf = Path(args[i + 1])
        del args[i:i + 2]
    if ttf is None or not ttf.is_file():
        sys.exit("give --ttf <Roboto-Medium.ttf> (Dear ImGui's misc/fonts has it)")
    out = Path(args[0]) if args else Path("scripts/phone_wallpaper_lock_screen/atlas.png")
    assert len(CELLS) <= 28, "the cells do not fit the block"
    atlas = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    atlas.paste(background(), (0, 0))
    for i, name in enumerate(CELLS):
        x, y = cell_origin(i)
        atlas.alpha_composite(draw_cell(name), (x + 4, y + 4))
    places = clock_digits(atlas, ttf)
    out.parent.mkdir(parents=True, exist_ok=True)
    atlas.save(out, optimize=True)
    print(f"{out}: {SIZE} x {SIZE}, {len(CELLS)} cells, the clock's digits")
    cells = ", ".join(f'["{ch}"] = {{ {x}, {w} }}' for ch, (x, w) in places.items())
    print(f"local DIGITS = {{ top = {DIGIT_TOP}, bottom = {DIGIT_BOTTOM}, base = {DIGIT_BASE}, {cells} }}")
    if len(args) > 1:
        prev = Image.new("RGBA", (SIZE, SIZE), (128, 128, 128, 255))
        d = ImageDraw.Draw(prev)
        for yy in range(0, SIZE, 32):
            for xx in range(0, SIZE, 32):
                if (xx // 32 + yy // 32) % 2:
                    d.rectangle([xx, yy, xx + 31, yy + 31], fill=(160, 160, 160, 255))
        prev.alpha_composite(atlas)
        prev.convert("RGB").save(args[1], quality=90)


if __name__ == "__main__":
    main()
