"""Icon HUD CS2 (trang, nen trong suot): 0 mau, 1 giap, 2 giap+mu, 3 dan. Moi o 64x64, atlas 256x64."""
import sys
from PIL import Image, ImageDraw
S = 4; C = 64 * S
img = Image.new('L', (C * 4, C), 0)
d = ImageDraw.Draw(img)
def ox(i, pts): return [(i * C + x * S, y * S) for x, y in pts]
# 0: dau cong (mau)
d.rounded_rectangle([0 * C + 24 * S, 8 * S, 0 * C + 40 * S, 56 * S], radius=3 * S, fill=255)
d.rounded_rectangle([0 * C + 8 * S, 24 * S, 0 * C + 56 * S, 40 * S], radius=3 * S, fill=255)
# 1: khien (giap)
shield = [(10, 10), (32, 4), (54, 10), (54, 30), (50, 42), (42, 51), (32, 59), (22, 51), (14, 42), (10, 30)]
d.polygon(ox(1, shield), fill=255)
# 2: khien + mu bao hiem
d.polygon(ox(2, [(x, y * 0.62 + 22) for x, y in shield]), fill=255)
d.chord([2 * C + 12 * S, 2 * S, 2 * C + 52 * S, 36 * S], 180, 360, fill=255)
d.rectangle([2 * C + 8 * S, 18 * S, 2 * C + 56 * S, 22 * S], fill=255)
d.rectangle([2 * C + 10 * S, 22 * S, 2 * C + 54 * S, 25 * S], fill=0)   # khe ho giua mu va khien
# 3: vien dan
d.rectangle([3 * C + 24 * S, 24 * S, 3 * C + 40 * S, 58 * S], fill=255)
d.chord([3 * C + 24 * S, 6 * S, 3 * C + 40 * S, 42 * S], 180, 360, fill=255)
d.rectangle([3 * C + 22 * S, 52 * S, 3 * C + 42 * S, 58 * S], fill=255)
d.rectangle([3 * C + 24 * S, 46 * S, 3 * C + 40 * S, 48 * S], fill=0)
a = img.resize((256, 64), Image.LANCZOS)
out = Image.new('RGBA', (256, 64), (255, 255, 255, 0)); out.putalpha(a)
out.save(sys.argv[1], compression='tga_rle')
