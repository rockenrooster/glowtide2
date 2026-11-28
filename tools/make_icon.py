"""GLOWTIDE 2's app icon: a golden flood climbing a causeway toward a dark mountain with dawn burning behind it, and a
rose 2. Android adaptive icon layers and legacy PNGs, and the browser build's icons.

    python -I -B tools/make_icon.py

Writes android/app/src/main/res/mipmap-*/ (ic_launcher.png, ic_launcher_foreground.png, ic_launcher_background.png),
mipmap-anydpi-v26/ic_launcher.xml, web/icon-180.png, icon-192.png, icon-512.png and captures/icon_512.png for review.
"""
import os

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RES = os.path.join(ROOT, "android", "app", "src", "main", "res")
FONT = os.path.join(ROOT, "assets", "font", "Roboto-Black.ttf")
S = 1024  # working size of a 108 dp layer

SKY = [(0.0, (26, 12, 58)), (0.42, (92, 40, 110)), (0.62, (210, 96, 86)), (0.74, (60, 30, 80)), (1.0, (14, 10, 34))]
GOLD, GOLD_HI = (255, 198, 84), (255, 244, 200)
ROSE, ROSE_DARK = (255, 96, 214), (90, 20, 70)


def lerp(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))


def gradient():
    img = Image.new("RGB", (S, S))
    px = img.load()
    for y in range(S):
        t = y / (S - 1)
        for (p0, c0), (p1, c1) in zip(SKY, SKY[1:]):
            if p0 <= t <= p1:
                c = lerp(c0, c1, (t - p0) / (p1 - p0))
                break
        for x in range(S):
            px[x, y] = c
    return img


def background():
    img = gradient().convert("RGBA")
    # dawn burning behind the mountain
    glow = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    ImageDraw.Draw(glow).ellipse([S * 0.2, S * 0.28, S * 0.8, S * 0.78], fill=(255, 150, 90, 210))
    img = Image.alpha_composite(img, glow.filter(ImageFilter.GaussianBlur(S * 0.09)))
    d = ImageDraw.Draw(img)
    # the mountain: a dark massif with a peak and shoulders, a rim of light, glowing veins
    m = [(S * 0.06, S * 0.66), (S * 0.24, S * 0.5), (S * 0.33, S * 0.53), (S * 0.45, S * 0.3), (S * 0.5, S * 0.26),
         (S * 0.56, S * 0.32), (S * 0.66, S * 0.5), (S * 0.76, S * 0.46), (S * 0.94, S * 0.66)]
    rim = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    ImageDraw.Draw(rim).polygon(m, fill=(255, 210, 150, 255))
    img = Image.alpha_composite(img, rim.filter(ImageFilter.GaussianBlur(S * 0.008)))
    d = ImageDraw.Draw(img)
    d.polygon([(x, y + S * 0.008) for x, y in m], fill=(40, 22, 58))
    for a, b in [((0.5, 0.3), (0.47, 0.42)), ((0.47, 0.42), (0.52, 0.52)), ((0.33, 0.55), (0.38, 0.62))]:
        d.line([(a[0] * S, a[1] * S), (b[0] * S, b[1] * S)], fill=(190, 140, 255), width=int(S * 0.008))
    # the causeway converging on the mountain
    d.polygon([(S * 0.18, S), (S * 0.82, S), (S * 0.56, S * 0.66), (S * 0.44, S * 0.66)], fill=(46, 30, 76))
    d.line([(S * 0.18, S), (S * 0.44, S * 0.66)], fill=(255, 170, 90), width=int(S * 0.008))
    d.line([(S * 0.82, S), (S * 0.56, S * 0.66)], fill=(255, 170, 90), width=int(S * 0.008))
    return img


def foreground():
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    # the flood: a stream of light up the causeway, widening as it multiplies
    glow = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.polygon([(S * 0.44, S * 0.92), (S * 0.56, S * 0.92), (S * 0.53, S * 0.6), (S * 0.47, S * 0.6)], fill=(255, 190, 80, 200))
    img = Image.alpha_composite(img, glow.filter(ImageFilter.GaussianBlur(S * 0.03)))
    d = ImageDraw.Draw(img)
    rnd = 11
    for i in range(70):
        rnd = (rnd * 1103515245 + 12345) & 0x7FFFFFFF
        t = (rnd % 1000) / 1000.0
        rnd = (rnd * 1103515245 + 12345) & 0x7FFFFFFF
        u = ((rnd % 1000) / 1000.0 - 0.5)
        y = S * (0.9 - 0.3 * t)
        x = S * (0.5 + u * (0.1 - 0.05 * t))
        r = S * (0.012 - 0.006 * t)
        d.ellipse([x - r, y - r, x + r, y + r], fill=GOLD_HI if i % 3 == 0 else GOLD)
    # a gate across the stream
    d.rectangle([S * 0.4, S * 0.73, S * 0.6, S * 0.745], fill=(120, 240, 255))
    d.rectangle([S * 0.395, S * 0.73, S * 0.41, S * 0.8], fill=(120, 240, 255))
    d.rectangle([S * 0.59, S * 0.73, S * 0.605, S * 0.8], fill=(120, 240, 255))
    # the 2: rose, gold-rimmed, inside the 66 dp safe circle
    font = ImageFont.truetype(FONT, int(S * 0.42))
    text = "2"
    x0, y0, x1, y1 = d.textbbox((0, 0), text, font=font)
    tx, ty = S * 0.66 - (x1 - x0) / 2 - x0, S * 0.36 - (y1 - y0) / 2 - y0
    shadow = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    ImageDraw.Draw(shadow).text((tx + S * 0.012, ty + S * 0.02), text, font=font, fill=(20, 6, 30, 200))
    img = Image.alpha_composite(img, shadow.filter(ImageFilter.GaussianBlur(S * 0.012)))
    d = ImageDraw.Draw(img)
    d.text((tx, ty), text, font=font, fill=ROSE, stroke_width=int(S * 0.022), stroke_fill=GOLD)
    return img


def main():
    bg = background()
    fg = foreground()
    full = Image.alpha_composite(bg, fg)
    os.makedirs(os.path.join(ROOT, "captures"), exist_ok=True)
    full.convert("RGB").resize((512, 512), Image.LANCZOS).save(os.path.join(ROOT, "captures", "icon_512.png"))
    dens = {"mdpi": 1.0, "hdpi": 1.5, "xhdpi": 2.0, "xxhdpi": 3.0, "xxxhdpi": 4.0}
    # Legacy icon: the middle 72 of 108 dp, rounded square.
    crop = full.crop((int(S * 18 / 108), int(S * 18 / 108), int(S * 90 / 108), int(S * 90 / 108)))
    mask = Image.new("L", crop.size, 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, crop.size[0] - 1, crop.size[1] - 1], radius=crop.size[0] // 5, fill=255)
    rounded = crop.copy()
    rounded.putalpha(mask)
    for name, k in dens.items():
        out = os.path.join(RES, "mipmap-" + name)
        os.makedirs(out, exist_ok=True)
        layer = int(round(108 * k))
        bg.convert("RGB").resize((layer, layer), Image.LANCZOS).save(os.path.join(out, "ic_launcher_background.png"))
        fg.resize((layer, layer), Image.LANCZOS).save(os.path.join(out, "ic_launcher_foreground.png"))
        rounded.resize((int(round(48 * k)), int(round(48 * k))), Image.LANCZOS).save(os.path.join(out, "ic_launcher.png"))
    any_dir = os.path.join(RES, "mipmap-anydpi-v26")
    os.makedirs(any_dir, exist_ok=True)
    with open(os.path.join(any_dir, "ic_launcher.xml"), "w", encoding="utf-8") as f:
        f.write('<?xml version="1.0" encoding="utf-8"?>\n'
                '<adaptive-icon xmlns:android="http://schemas.android.com/apk/res/android">\n'
                '    <background android:drawable="@mipmap/ic_launcher_background" />\n'
                '    <foreground android:drawable="@mipmap/ic_launcher_foreground" />\n'
                '</adaptive-icon>\n')
    # the browser build: full-bleed squares (iOS rounds its own corners)
    web = os.path.join(ROOT, "web")
    square = crop.convert("RGB")
    for size in (180, 192, 512):
        square.resize((size, size), Image.LANCZOS).save(os.path.join(web, "icon-%d.png" % size))
    print("icon: written to", RES, "and", web)


if __name__ == "__main__":
    main()
