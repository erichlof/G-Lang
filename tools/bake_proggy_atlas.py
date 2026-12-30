# tools/bake_proggy_atlas.py
# Usage: python tools/bake_proggy_atlas.py path\to\ProggyForever-Regular.ttf third_party\gui_font_atlas.h
import sys
from PIL import Image, ImageDraw, ImageFont

ATLAS_W, ATLAS_H = 512, 512
PAD = 2
GLYPH_W, GLYPH_H = 24, 38
STRIDE_X, STRIDE_Y = GLYPH_W + PAD * 2, GLYPH_H + PAD * 2
FONT_PX = 32

ttf_path, out_header = sys.argv[1], sys.argv[2]
font = ImageFont.truetype(ttf_path, FONT_PX)

atlas = Image.new("L", (ATLAS_W, ATLAS_H), 0)
draw = ImageDraw.Draw(atlas)

# Pack printable ASCII 32..126 into a 16-column grid with 2 px padding on every side
glyphs = []
for code in range(32, 127):
	idx = code - 32
	gx = (idx % 16) * STRIDE_X + PAD
	gy = (idx // 16) * STRIDE_Y + PAD
	cell = Image.new("L", (GLYPH_W, GLYPH_H), 0)
	cd = ImageDraw.Draw(cell)
	cd.text((1, 0), chr(code), fill=255, font=font)
	atlas.paste(cell, (gx, gy))
	adv = float(font.getlength(chr(code))) or 18.0
	glyphs.append((gx, gy, GLYPH_W, GLYPH_H, adv))

# Row 6 (y = 254): 4 microui icons (24x24 each, padded) + 4x4 solid white swatch
icon_y = 6 * STRIDE_Y + PAD
icons = []
for i in range(4):
	ix = i * 32 + PAD
	ic = Image.new("L", (24, 24), 0)
	d = ImageDraw.Draw(ic)
	if i == 0:    # MU_ICON_CLOSE (X)
		d.line([(5, 5), (18, 18)], fill=255, width=3)
		d.line([(18, 5), (5, 18)], fill=255, width=3)
	elif i == 1:  # MU_ICON_CHECK
		d.line([(4, 12), (10, 18), (20, 6)], fill=255, width=3)
	elif i == 2:  # MU_ICON_COLLAPSED (>)
		d.polygon([(7, 4), (19, 12), (7, 20)], fill=255)
	elif i == 3:  # MU_ICON_EXPANDED (v)
		d.polygon([(4, 7), (20, 7), (12, 19)], fill=255)
	atlas.paste(ic, (ix, icon_y))
	icons.append((ix, icon_y, 24, 24, 24.0))

white_x, white_y = 140, icon_y
draw.rectangle([white_x, white_y, white_x + 3, white_y + 3], fill=255)

raw = list(atlas.get_flattened_data())
with open(out_header, "w", encoding="utf-8") as f:
	f.write("#ifndef GLANG_GUI_FONT_ATLAS_H\n#define GLANG_GUI_FONT_ATLAS_H\n\n")
	f.write(f"#define GUI_ATLAS_W {ATLAS_W}\n#define GUI_ATLAS_H {ATLAS_H}\n")
	f.write(f"#define GUI_FONT_H  {GLYPH_H}\n")
	f.write(f"#define GUI_WHITE_X {white_x + 1}\n#define GUI_WHITE_Y {white_y + 1}\n\n")
	f.write("typedef struct { unsigned short x, y; unsigned char w, h; float adv; } gui_glyph_rect;\n\n")
	f.write("static const gui_glyph_rect GUI_GLYPHS[95] = {\n")
	for gx, gy, gw, gh, adv in glyphs:
		f.write(f"    {{ {gx}, {gy}, {gw}, {gh}, {adv:.3f}f }},\n")
	f.write("};\n\n")
	f.write("static const gui_glyph_rect GUI_ICONS[4] = {\n")
	for ix, iy, iw, ih, iadv in icons:
		f.write(f"    {{ {ix}, {iy}, {iw}, {ih}, {iadv:.1f}f }},\n")
	f.write("};\n\n")
	f.write(f"static const unsigned char GUI_ATLAS_ALPHA[{len(raw)}] = {{\n")
	for row in range(0, len(raw), 16):
		chunk = ", ".join(f"{v:3d}" for v in raw[row:row + 16])
		f.write(f"    {chunk},\n")
	f.write("};\n\n#endif\n")
print(f"Wrote {out_header} ({len(raw)} bytes)")
