"""Draws the Campfire Box app icon and writes every size the phones want.

    python tools/make_icons.py        (needs Pillow: pip install pillow)

Writes into data/ (upload with: pio run -t uploadfs):
    icons/icon-192.png, icons/icon-512.png   home-screen icon (Android, manifest)
    icons/maskable-512.png                   same art shrunk into the "safe zone"
                                             so Android can crop it to any shape
    icons/apple-touch-icon.png               180x180, iPhone home screen
    favicon.ico                              16/32/48, browser tab

The art is drawn with shapes (no image files), 4x oversized and then scaled
down, which smooths the edges. Tweak the colours below to taste.
"""
import math
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

OUT = Path(__file__).resolve().parent.parent / "data"

NIGHT = (18, 13, 10)        # matches --night in style.css
GLOW = (255, 122, 26)       # --ember
FLAME_OUTER = (255, 106, 20)
FLAME_MID = (255, 170, 40)
FLAME_INNER = (255, 232, 140)
LOG = (122, 74, 42)
LOG_DARK = (74, 44, 24)
SUPERSAMPLE = 4


def teardrop(cx, base_y, width, height, lean=0.0, sharpness=1.6, steps=120):
    """Flame outline: round at the bottom, pointed at the top.

    Classic teardrop curve x = sin(t) * sin(t/2)^m, y = cos(t); the tip
    leans sideways a little so the flames don't look stamped out.
    """
    pts = []
    for i in range(steps):
        t = 2 * math.pi * i / steps
        x = math.sin(t) * abs(math.sin(t / 2)) ** sharpness
        y = math.cos(t)                    # 1 = tip, -1 = bottom
        up = (y + 1) / 2                   # 0 at the bottom, 1 at the tip
        px = cx + x * width / 2 + lean * width * up ** 2
        py = base_y - (y + 1) / 2 * height
        pts.append((px, py))
    return pts


def draw_art(size, scale):
    """The campfire, centred, filling `scale` of the icon's width."""
    s = size * SUPERSAMPLE
    img = Image.new("RGB", (s, s), NIGHT)
    u = s * scale / 100.0                  # 1 unit = 1% of the art's box
    ox = oy = (s - 100 * u) / 2            # top-left of the art's box

    def P(x, y):
        return (ox + x * u, oy + y * u)

    # Warm glow behind the fire.
    glow = Image.new("RGB", (s, s), (0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gx, gy = P(50, 66)
    gd.ellipse([gx - 42 * u, gy - 34 * u, gx + 42 * u, gy + 34 * u], fill=GLOW)
    glow = glow.filter(ImageFilter.GaussianBlur(18 * u))
    img = Image.blend(img, glow, 0.35)
    d = ImageDraw.Draw(img)

    # Two crossed logs.
    for angle in (-17, 17):
        a = math.radians(angle)
        cx, cy = P(50, 84)
        half, thick = 34 * u, 6.5 * u
        dx, dy = math.cos(a) * half, math.sin(a) * half
        d.line([(cx - dx, cy - dy), (cx + dx, cy + dy)], fill=LOG_DARK, width=int(thick * 2 + 2 * u))
        d.line([(cx - dx, cy - dy), (cx + dx, cy + dy)], fill=LOG, width=int(thick * 2))
        for ex, ey in ((cx - dx, cy - dy), (cx + dx, cy + dy)):   # cut ends
            d.ellipse([ex - thick, ey - thick, ex + thick, ey + thick], fill=(196, 139, 89),
                      outline=LOG_DARK, width=int(1.2 * u))

    # Flames: two small side flames, then the big one in three layers.
    base = 80
    for cx, w, h, lean in ((35, 20, 34, -0.35), (65, 20, 30, 0.3)):
        d.polygon([P(*p) for p in teardrop(cx, base, w, h, lean)], fill=FLAME_OUTER)
    d.polygon([P(*p) for p in teardrop(50, base, 38, 70, 0.12)], fill=FLAME_OUTER)
    d.polygon([P(*p) for p in teardrop(50.5, base, 26, 50, 0.08)], fill=FLAME_MID)
    d.polygon([P(*p) for p in teardrop(51, base, 14, 28, 0.05)], fill=FLAME_INNER)

    # A few sparks drifting up.
    for x, y, r in ((24, 30, 1.6), (77, 22, 1.3), (70, 40, 1.0), (30, 14, 1.0)):
        cx, cy = P(x, y)
        d.ellipse([cx - r * u, cy - r * u, cx + r * u, cy + r * u], fill=FLAME_MID)

    return img.resize((size, size), Image.LANCZOS)


def main():
    (OUT / "icons").mkdir(exist_ok=True)
    # "any" icons: the art fills most of the square (phones round the corners).
    for size, name in ((192, "icon-192.png"), (512, "icon-512.png"), (180, "apple-touch-icon.png")):
        draw_art(size, 0.86).save(OUT / "icons" / name, optimize=True)
    # Maskable: Android may crop to a circle, squircle or teardrop; only the
    # middle 80% circle is guaranteed visible, so the art is shrunk to fit.
    draw_art(512, 0.6).save(OUT / "icons" / "maskable-512.png", optimize=True)
    # Favicon: tiny, so the art is drawn big - detail doesn't survive at 16px anyway.
    fav = draw_art(48, 1.0)
    fav.save(OUT / "favicon.ico", sizes=[(16, 16), (32, 32), (48, 48)])

    for p in sorted((OUT / "icons").glob("*.png")) + [OUT / "favicon.ico"]:
        print(f"{p.relative_to(OUT.parent)}  {p.stat().st_size // 1024 or 1} KB")


if __name__ == "__main__":
    main()
