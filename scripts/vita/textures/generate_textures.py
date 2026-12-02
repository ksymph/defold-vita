#!/usr/bin/env python3
"""Generate the Phase 4 texture-comparison images.

The three textures cover the Vita texture paths:
- smooth_rgba: square RGBA, expected to transcode to PVRTC4.
- detail_rgb: square RGB, expected to transcode to ETC1.
- ui/ui_rgba: square RGBA under a ui/ path, expected to stay uncompressed.
"""

import math
import os

from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.abspath(__file__))
PROJECT = os.path.join(ROOT, "project", "main")
FONT = os.path.join(ROOT, "..", "..", "..", "engine", "engine", "content",
                    "builtins", "fonts", "vera_mo_bd.ttf")


def font(size):
    return ImageFont.truetype(FONT, size)


def make_smooth():
    size = 256
    image = Image.new("RGBA", (size, size))
    draw = ImageDraw.Draw(image)

    for y in range(size):
        t = y / (size - 1)
        r = int(12 + 60 * t)
        g = int(30 + 150 * (1.0 - t))
        b = int(80 + 120 * t)
        draw.line((0, y, size, y), fill=(r, g, b, 255))

    # Soft radial highlights exercise PVRTC's smooth-gradient behavior.
    for cx, cy, radius, color in (
            (74, 76, 58, (255, 190, 60, 230)),
            (184, 92, 46, (80, 230, 255, 210)),
            (120, 186, 64, (240, 90, 200, 190))):
        for r in range(radius, 0, -1):
            a = int(color[3] * (1.0 - r / radius))
            draw.ellipse((cx - r, cy - r, cx + r, cy + r),
                         fill=(color[0], color[1], color[2], a))

    # A soft alpha ramp makes transparent PVRTC behavior visible.
    for x in range(size):
        alpha = int(255 * (1.0 - x / (size - 1)))
        draw.line((x, 226, x, 250), fill=(240, 245, 255, alpha))

    draw.text((128, 24), "SMOOTH RGBA", font=font(20), fill=(255, 255, 255, 255),
              anchor="mm")
    draw.text((128, 232), "alpha ramp", font=font(14), fill=(20, 26, 40, 255),
              anchor="mm")
    image.save(os.path.join(PROJECT, "smooth_rgba.png"), format="PNG", optimize=True)
    print("wrote smooth_rgba.png", image.size, image.mode)


def make_detail():
    os.makedirs(os.path.join(PROJECT, "opaque"), exist_ok=True)
    size = 256
    image = Image.new("RGB", (size, size), (18, 22, 34))
    draw = ImageDraw.Draw(image)

    # High-frequency checkerboard: the worst case for any block compressor.
    cell = 8
    for y in range(0, size, cell):
        for x in range(0, size, cell):
            if ((x // cell) + (y // cell)) % 2 == 0:
                draw.rectangle((x, y, x + cell - 1, y + cell - 1),
                               fill=(235, 240, 255))

    # Fine diagonal lines and a colour grid.
    for i in range(0, size, 4):
        draw.line((i, 0, 0, i), fill=(30, 200, 140), width=1)
    for i, color in enumerate(((255, 80, 80), (80, 255, 120), (90, 120, 255),
                               (255, 220, 70), (220, 90, 255), (70, 220, 255))):
        draw.rectangle((10 + i * 39, 190, 42 + i * 39, 222), fill=color)

    draw.text((128, 120), "DETAIL RGB", font=font(26), fill=(255, 255, 255),
              anchor="mm")
    draw.text((128, 154), "8px checker + 1px lines", font=font(12),
              fill=(255, 255, 255), anchor="mm")
    image.save(os.path.join(PROJECT, "opaque", "detail_rgb.png"),
               format="PNG", optimize=True)
    print("wrote opaque/detail_rgb.png", image.size, image.mode)


def make_ui():
    os.makedirs(os.path.join(PROJECT, "ui"), exist_ok=True)
    size = 256
    image = Image.new("RGBA", (size, size), (10, 14, 26, 255))
    draw = ImageDraw.Draw(image)

    draw.rounded_rectangle((6, 6, 249, 249), radius=10,
                           outline=(70, 200, 240, 255), width=2)
    draw.rectangle((18, 18, 237, 62), fill=(24, 34, 58, 255))
    draw.text((128, 40), "UI 256x256", font=font(26), fill=(240, 246, 255, 255),
              anchor="mm")

    # Thin rules and small text: the detail that PVRTC would blur.
    for i in range(4):
        y = 88 + i * 30
        draw.line((20, y, 235, y), fill=(90, 120, 170, 255), width=1)
        draw.text((24, y + 6), f"row {i + 1}: crisp 12px text",
                  font=font(12), fill=(200, 214, 236, 255), anchor="lm")
        draw.ellipse((214, y + 2, 228, y + 16), fill=(80, 220, 180, 255))

    draw.text((128, 226), "must stay uncompressed", font=font(14),
              fill=(255, 210, 90, 255), anchor="mm")
    image.save(os.path.join(PROJECT, "ui", "ui_rgba.png"), format="PNG", optimize=True)
    print("wrote ui/ui_rgba.png", image.size, image.mode)


if __name__ == "__main__":
    make_smooth()
    make_detail()
    make_ui()
