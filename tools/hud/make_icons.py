"""Icon HUD CS2 (trang, nen trong suot). Moi o 64x64, atlas 512x64.
0 mau, 1 giap, 2 giap+mu, 3 dan (cheo), 4 huy hieu CT, 5 huy hieu T, 6 dau lau, 7 nguoi."""
import sys, math
from PIL import Image, ImageDraw
S = 4; C = 64 * S
img = Image.new('L', (C * 8, C), 0)
d = ImageDraw.Draw(img)
def P(i, pts): return [(i * C + x * S, y * S) for x, y in pts]
def R(i, x0, y0, x1, y1): return [i * C + x0 * S, y0 * S, i * C + x1 * S, y1 * S]
# 0 dau cong
d.rounded_rectangle(R(0, 24, 8, 40, 56), radius=3 * S, fill=255)
d.rounded_rectangle(R(0, 8, 24, 56, 40), radius=3 * S, fill=255)
# 1 khien
shield = [(10, 10), (32, 4), (54, 10), (54, 30), (50, 42), (42, 51), (32, 59), (22, 51), (14, 42), (10, 30)]
d.polygon(P(1, shield), fill=255)
# 2 khien + mu
d.polygon(P(2, [(x, y * 0.62 + 22) for x, y in shield]), fill=255)
d.chord(R(2, 12, 2, 52, 36), 180, 360, fill=255)
d.rectangle(R(2, 8, 18, 56, 22), fill=255)
d.rectangle(R(2, 10, 22, 54, 25), fill=0)
# 3 vien dan nam cheo (kieu CS2)
bullet = Image.new('L', (C, C), 0); bd = ImageDraw.Draw(bullet)
bd.rectangle([26 * S, 22 * S, 38 * S, 56 * S], fill=255)
bd.chord([26 * S, 6 * S, 38 * S, 38 * S], 180, 360, fill=255)
bd.rectangle([26 * S, 46 * S, 38 * S, 48 * S], fill=0)
img.paste(bullet.rotate(-40, resample=Image.BICUBIC), (3 * C, 0))
# 4 huy hieu CT: vong tron + ngoi sao
d.ellipse(R(4, 3, 3, 61, 61), outline=255, width=4 * S)
star = []
for k in range(10):
    a = -math.pi / 2 + k * math.pi / 5; r = 22 if k % 2 == 0 else 9
    star.append((32 + r * math.cos(a), 33 + r * math.sin(a)))
d.polygon(P(4, star), fill=255)
# 5 huy hieu T: vong tron + 2 thanh cheo (dao)
d.ellipse(R(5, 3, 3, 61, 61), outline=255, width=4 * S)
for ang in (45, -45):
    bar = Image.new('L', (C, C), 0); ImageDraw.Draw(bar).rounded_rectangle([29 * S, 12 * S, 35 * S, 52 * S], radius=2 * S, fill=255)
    rot = bar.rotate(ang, resample=Image.BICUBIC)
    img.paste(255, (5 * C, 0), rot)
# 6 dau lau
d.ellipse(R(6, 10, 4, 54, 46), fill=255); d.rectangle(R(6, 20, 36, 44, 58), fill=255)
d.ellipse(R(6, 16, 20, 29, 33), fill=0); d.ellipse(R(6, 35, 20, 48, 33), fill=0)
d.polygon(P(6, [(32, 34), (28, 41), (36, 41)]), fill=0)
for tx in (26, 32, 38): d.rectangle(R(6, tx - 1, 50, tx + 1, 58), fill=0)
# 7 nguoi (so nguoi con song)
d.ellipse(R(7, 22, 4, 42, 24), fill=255)
d.rounded_rectangle(R(7, 16, 28, 48, 60), radius=8 * S, fill=255)
a = img.resize((512, 64), Image.LANCZOS)
out = Image.new('RGBA', (512, 64), (255, 255, 255, 0)); out.putalpha(a)
out.save(sys.argv[1], compression='tga_rle')
