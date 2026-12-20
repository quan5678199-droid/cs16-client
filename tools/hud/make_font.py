"""Tao atlas font cho HUD CS2: gfx/cs2hud/font.tga + cs2hud_font.h (thong so glyph)."""
import sys
from PIL import Image, ImageDraw, ImageFont
TTF, OUT_TGA, OUT_H = sys.argv[1:4]
SIZE = 56                      # px, ve to roi thu nho khi hien thi cho net
CELL_W, CELL_H, COLS = 64, 72, 16
chars = [chr(c) for c in range(32, 127)]
font = ImageFont.truetype(TTF, SIZE)
asc, desc = font.getmetrics()
rows = (len(chars) + COLS - 1) // COLS
W, H = CELL_W * COLS, 512
assert CELL_H * rows <= H
img = Image.new('RGBA', (W, H), (255, 255, 255, 0))
mask = Image.new('L', (W, H), 0)
d = ImageDraw.Draw(mask)
glyphs = []
for i, ch in enumerate(chars):
    cx, cy = (i % COLS) * CELL_W, (i // COLS) * CELL_H
    adv = font.getlength(ch)
    l, t, r, b = font.getbbox(ch)            # so voi goc ve (top cua ascent)
    ox = 2 - l if l < 2 else 0              # khong de glyph tran ra trai o
    d.text((cx + ox, cy + 2), ch, font=font, fill=255)
    gx0, gx1 = cx + ox + l, cx + ox + r
    glyphs.append((cx, cy, CELL_W, CELL_H, ox, adv))
img.putalpha(mask)
img.save(OUT_TGA, compression='tga_rle')
with open(OUT_H, 'w') as f:
    f.write('// tu dong sinh boi tools/hud/make_font.py - font Barlow Semi Condensed (SIL OFL 1.1)\n#pragma once\n')
    f.write('#define CS2FONT_TEX_W %d\n#define CS2FONT_TEX_H %d\n#define CS2FONT_SIZE %d\n#define CS2FONT_ASCENT %d\n#define CS2FONT_CELL_W %d\n#define CS2FONT_CELL_H %d\n' % (W, H, SIZE, asc, CELL_W, CELL_H))
    f.write('struct cs2glyph_t { short x, y, ox; float adv; };\n')
    f.write('static const cs2glyph_t g_CS2Glyphs[95] = {\n')
    for ch, (x, y, w, h, ox, adv) in zip(chars, glyphs):
        f.write('\t{ %d, %d, %d, %.2ff }, // %r\n' % (x, y, ox, adv, ch))
    f.write('};\n')
    l, t, r, b = font.getbbox('0')
    f.write('#define CS2FONT_DIGIT_TOP %d   // dinh chu so trong o (px, da tinh le 2px)\n#define CS2FONT_DIGIT_BOTTOM %d\n' % (t + 2, b + 2))
print('ok', W, H, 'asc', asc, 'desc', desc)
