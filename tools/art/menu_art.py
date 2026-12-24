"""Draws the menu's pictures into assets/menu/ and cuts its font out of the variable Archivo of Google Fonts.

The pictures are our own, after the drawing toy the game's OPTIONS and level select are shown in: a red plastic frame with
two white dials round a grey screen with thin lines on it, and the title menu's triangles.

Run: uv run --with pillow --with numpy --with fonttools python tools/art/menu_art.py [Archivo[wdth,wght].ttf]
"""
import math
import random
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

OUT = Path(__file__).resolve().parents[2] / "assets/menu"
SS = 2
# The frame's size and parts, in the hundredths of the window's height that menu.rcss places it by.
WIDTH, HEIGHT = 128, 92
SCREEN = (9, 12.5, 119, 73.5)
DIALS = ((11, 83), (117, 83))
DIAL_RADIUS = 6.4
PER_UNIT = 12
OUTLINE = (24, 16, 120)


def px(value: float) -> int:
    return round(value * PER_UNIT * SS)


def rounded(size, box, radius) -> Image.Image:
    mask = Image.new("L", size)
    ImageDraw.Draw(mask).rounded_rectangle([px(v) for v in box], px(radius), fill=255)
    return mask


def shade(mask: Image.Image, blur: float, dx: float, dy: float) -> np.ndarray:
    """How far a rounded edge faces the upper left, -1 to 1, by the slope of the blurred mask."""
    soft = np.asarray(mask.filter(ImageFilter.GaussianBlur(px(blur))), dtype=np.float32) / 255
    slope_y, slope_x = np.gradient(soft)
    lit = slope_x * dx + slope_y * dy
    return lit / max(1e-6, float(np.abs(lit).max()))


def frame() -> Image.Image:
    size = (px(WIDTH), px(HEIGHT))
    body = rounded(size, (0.3, 0.3, WIDTH - 0.3, HEIGHT - 0.3), 5)
    inner = tuple(v + d for v, d in zip(SCREEN, (-1.6, -1.6, 1.6, 1.6)))
    lip, glass = rounded(size, inner, 3.4), rounded(size, SCREEN, 2.2)

    down = np.linspace(0, 1, size[1], dtype=np.float32)[:, None, None]
    red = np.array((214, 22, 34), np.float32) * (1 - down) + np.array((168, 8, 22), np.float32) * down
    color = np.broadcast_to(red, (size[1], size[0], 3)).copy()
    color += shade(body, 0.7, 0.6, 0.8)[..., None] * 80
    # the dark lip the screen is sunk in
    sunk = np.asarray(lip, dtype=np.float32)[..., None] / 255
    dark = np.array((92, 4, 14), np.float32) - shade(lip, 0.5, 0.6, 0.8)[..., None] * 60
    color = color * (1 - sunk) + dark * sunk
    grey = np.array((150, 151, 154), np.float32) * (1 - down) + np.array((122, 123, 127), np.float32) * down
    seen = np.asarray(glass, dtype=np.float32)[..., None] / 255
    image = Image.fromarray(np.uint8(np.clip(color * (1 - seen) + grey * seen, 0, 255)), "RGB").convert("RGBA")

    # what was drawn and shaken away before
    lines = Image.new("RGBA", size)
    draw = ImageDraw.Draw(lines)
    pen = random.Random(2)
    for _ in range(16):
        x, y = pen.uniform(SCREEN[0], SCREEN[2]), pen.uniform(SCREEN[1], SCREEN[3])
        points = [(px(x), px(y))]
        for turn in range(pen.randrange(4, 9)):
            if turn % 2:
                y = min(SCREEN[3], max(SCREEN[1], y + pen.uniform(-18, 18)))
            else:
                x = min(SCREEN[2], max(SCREEN[0], x + pen.uniform(-26, 26)))
            points.append((px(x), px(y)))
        draw.line(points, fill=(84, 85, 92, 70), width=px(0.14))
    empty = Image.new("RGBA", size)
    image.alpha_composite(Image.composite(lines, empty, glass))
    # the frame's shadow on the glass
    shadow = Image.new("L", size, 255)
    shadow.paste(0, (0, 0), glass)
    shadow = shadow.filter(ImageFilter.GaussianBlur(px(0.9))).point(lambda v: v * 150 // 255)
    image.alpha_composite(Image.composite(Image.merge("RGBA", (*[Image.new("L", size)] * 3, shadow)), empty, glass))

    for x, y in DIALS:
        dial(image, x, y)
    image.putalpha(body)
    return image.resize((size[0] // SS, size[1] // SS), Image.LANCZOS)


def dial(image: Image.Image, x: float, y: float) -> None:
    size = image.size
    under = Image.new("L", size)
    r = DIAL_RADIUS
    ImageDraw.Draw(under).ellipse([px(x - r + 0.5), px(y - r + 1), px(x + r + 0.9), px(y + r + 1.4)], fill=150)
    image.alpha_composite(Image.merge("RGBA", (*[Image.new("L", size)] * 3, under.filter(ImageFilter.GaussianBlur(px(0.7))))))
    draw = ImageDraw.Draw(image)
    teeth = []
    for i in range(360):
        a = math.radians(i)
        at = r - (0.22 if (i // 5) % 2 else 0)
        teeth.append((px(x + at * math.cos(a)), px(y + at * math.sin(a))))
    draw.polygon(teeth, fill=(150, 152, 158, 255))
    for i in range(60):
        t = i / 59
        at, tone = r * 0.9 * (1 - t), round(206 + 44 * math.sin(t * math.pi / 2))
        cx, cy = x - 1.6 * t, y - 1.8 * t
        draw.ellipse([px(cx - at), px(cy - at), px(cx + at), px(cy + at)], fill=(tone, tone, min(255, tone + 3), 255))


def triangle(left: bool) -> Image.Image:
    size, ss = 64, 4
    image = Image.new("RGBA", (size * ss, size * ss))
    draw = ImageDraw.Draw(image)
    for points, fill in (([(5, 3), (61, 32), (5, 61)], OUTLINE), ([(11, 13), (48, 32), (11, 51)], (255, 214, 30))):
        draw.polygon([((size - x if left else x) * ss, y * ss) for x, y in points], fill=(*fill, 255))
    return image.resize((size, size), Image.LANCZOS)


def font(source: str) -> None:
    from fontTools.subset import Options, Subsetter
    from fontTools.ttLib import TTFont
    from fontTools.varLib.instancer import instantiateVariableFont

    face = instantiateVariableFont(TTFont(source), {"wdth": 125, "wght": 850})
    subsetter = Subsetter(Options(layout_features=["kern"], name_IDs=[0, 1, 2, 4, 13, 14]))
    subsetter.populate(unicodes=[*range(0x20, 0x180), 0x2192])
    subsetter.subset(face)
    for record in face["name"].names:
        if record.nameID in (1, 4):
            record.string = "Archivo Expanded"
        elif record.nameID == 2:
            record.string = "Regular"
    # The one face there is, so the menu's styles ask for no weight.
    face["OS/2"].fsSelection = 0x40
    face["OS/2"].usWeightClass = 400
    face["head"].macStyle = 0
    face.save(OUT / "ArchivoExpanded.ttf")


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    frame().save(OUT / "frame.png", optimize=True)
    triangle(True).save(OUT / "arrow_left.png")
    triangle(False).save(OUT / "arrow_right.png")
    if len(sys.argv) > 1:
        font(sys.argv[1])


if __name__ == "__main__":
    main()
