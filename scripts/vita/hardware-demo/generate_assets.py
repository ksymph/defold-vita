#!/usr/bin/env python3
"""Generate the demo's LiveArea PNGs.

The Vita LiveArea loader only accepts 8-bit indexed, non-interlaced PNGs.
Pillow's P mode with a 256-colour palette produces exactly that.
"""

import math
import os
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.abspath(__file__))
PROJECT = os.path.join(ROOT, "project", "vita")
FONT = os.path.join(ROOT, "..", "..", "..", "engine", "engine", "content",
                    "builtins", "fonts", "vera_mo_bd.ttf")

CYAN = (64, 220, 240, 255)
WHITE = (235, 242, 255, 255)
DIM = (120, 145, 180, 255)
PURPLE = (190, 110, 240, 255)
DARK = (8, 12, 24, 255)


def font(size):
    return ImageFont.truetype(FONT, size)


def gradient(size, top, bottom):
    image = Image.new("RGBA", size)
    draw = ImageDraw.Draw(image)
    width, height = size
    for y in range(height):
        t = y / max(1, height - 1)
        color = tuple(int(top[i] + (bottom[i] - top[i]) * t) for i in range(4))
        draw.line((0, y, width, y), fill=color)
    return image


def finish(image, path):
    indexed = image.convert("RGB").convert(
        "P", palette=Image.Palette.ADAPTIVE, colors=256)
    indexed.save(path, format="PNG", optimize=True)
    print("wrote", path, indexed.size, indexed.mode)


def draw_vita(draw, x, y, scale=1.0):
    """Small Vita silhouette with a screen, sticks, D-pad, and face buttons."""
    def s(value):
        return int(value * scale)

    draw.rounded_rectangle((x, y, x + s(220), y + s(124)),
                           radius=s(14), fill=(18, 28, 52, 255),
                           outline=CYAN, width=max(1, s(3)))
    draw.rounded_rectangle((x + s(14), y + s(12), x + s(206), y + s(112)),
                           radius=s(6), fill=(40, 70, 120, 255))
    draw.rectangle((x + s(22), y + s(20), x + s(198), y + s(104)),
                   fill=(12, 24, 48, 255))

    cx = x + s(30)
    cy = y + s(62)
    draw.ellipse((cx - s(13), cy - s(13), cx + s(13), cy + s(13)),
                 outline=WHITE, width=max(1, s(2)))
    draw.ellipse((cx - s(6), cy - s(6), cx + s(6), cy + s(6)), fill=WHITE)

    dx = x + s(190)
    dy = y + s(62)
    draw.ellipse((dx - s(13), dy - s(13), dx + s(13), dy + s(13)),
                 outline=WHITE, width=max(1, s(2)))
    draw.ellipse((dx - s(6), dy - s(6), dx + s(6), dy + s(6)), fill=PURPLE)

    bx = x + s(170)
    by = y + s(90)
    for ox, oy, color in ((0, -s(12), WHITE), (s(12), 0, CYAN),
                          (0, s(12), PURPLE), (-s(12), 0, WHITE)):
        draw.ellipse((bx + ox - s(4), by + oy - s(4),
                      bx + ox + s(4), by + oy + s(4)), fill=color)

    px = x + s(50)
    py = y + s(90)
    draw.rectangle((px - s(13), py - s(3), px + s(13), py + s(3)), fill=WHITE)
    draw.rectangle((px - s(3), py - s(13), px + s(3), py + s(13)), fill=WHITE)


def make_icon():
    image = gradient((128, 128), (10, 18, 38, 255), (24, 54, 92, 255))
    draw = ImageDraw.Draw(image)
    draw.rounded_rectangle((6, 6, 121, 121), radius=20,
                           outline=CYAN, width=4)
    draw.polygon(((34, 30), (64, 94), (94, 30), (80, 30), (64, 66), (48, 30)),
                 fill=CYAN)
    draw.text((64, 100), "VITA", font=font(20), fill=WHITE, anchor="mm")
    finish(image, os.path.join(PROJECT, "icon0.png"))


def make_background():
    image = gradient((840, 500), (6, 10, 22, 255), (20, 36, 72, 255))
    draw = ImageDraw.Draw(image)

    for i in range(70):
        x = (i * 137) % 840
        y = (i * 83) % 500
        radius = 1 + (i % 3)
        draw.ellipse((x, y, x + radius, y + radius), fill=(80, 120, 170, 255))

    draw.text((52, 110), "VITA", font=font(104), fill=WHITE, anchor="lm")
    draw.text((58, 210), "HARDWARE", font=font(54), fill=CYAN, anchor="lm")
    draw.text((58, 272), "PLAYGROUND", font=font(54), fill=CYAN, anchor="lm")
    draw.text((60, 350), "Defold 2D runtime  |  by ksymph  |  v1.0",
              font=font(20), fill=DIM, anchor="lm")

    draw_vita(draw, 550, 140, 1.25)

    draw.line((52, 390, 788, 390), fill=(40, 80, 130, 255), width=2)
    draw.text((60, 420), "front touch  /  rear touch  /  motion  /  gamepad",
              font=font(18), fill=DIM, anchor="lm")

    finish(image, os.path.join(PROJECT, "bg0.png"))


def make_startup():
    image = gradient((280, 158), (8, 14, 30, 255), (18, 40, 76, 255))
    draw = ImageDraw.Draw(image)
    draw.rounded_rectangle((4, 4, 275, 153), radius=12,
                           outline=CYAN, width=3)
    draw.text((140, 44), "VITA", font=font(44), fill=WHITE, anchor="mm")
    draw.text((140, 88), "HARDWARE PLAYGROUND", font=font(18),
              fill=CYAN, anchor="mm")
    draw_vita(draw, 62, 112, 0.34)
    draw.text((210, 126), "Defold demo", font=font(14), fill=DIM, anchor="mm")
    finish(image, os.path.join(PROJECT, "startup.png"))


if __name__ == "__main__":
    os.makedirs(PROJECT, exist_ok=True)
    make_icon()
    make_background()
    make_startup()
