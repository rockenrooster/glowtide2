"""Side-by-side review sheet of screenshots, scaled to one height.

    python -I -B tools/montage.py out.png a.png b.png [c.png ...] [--height 900]
"""
import sys

from PIL import Image

args = [a for a in sys.argv[1:] if not a.startswith('--')]
height = 900
if '--height' in sys.argv:
    height = int(sys.argv[sys.argv.index('--height') + 1])
    args = [a for a in args if a != str(height)]
out, paths = args[0], args[1:]
imgs = [Image.open(p).convert('RGB') for p in paths]
imgs = [im.resize((int(im.width * height / im.height), height), Image.LANCZOS) for im in imgs]
sheet = Image.new('RGB', (sum(im.width for im in imgs) + 8 * (len(imgs) - 1), height), (20, 20, 30))
x = 0
for im in imgs:
    sheet.paste(im, (x, 0))
    x += im.width + 8
sheet.save(out)
print(out, sheet.size)
