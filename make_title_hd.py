from PIL import Image, ImageDraw, ImageFilter, ImageEnhance, ImageFont
import os

W, H = 512, 272
canvas = Image.new("RGBA", (W, H), (9, 8, 12, 255))

art_path = "assets_raw/hd_cotm.jpg" if os.path.exists("assets_raw/hd_cotm.jpg") else "assets_raw/bg_cotm.jpeg"
art = Image.open(art_path).convert("RGBA").resize((280, 272), Image.Resampling.LANCZOS)
art = ImageEnhance.Contrast(art).enhance(1.15)

mask = Image.new("L", (280, 272), 255)
md = ImageDraw.Draw(mask)
for x in range(145, 280):
    a = int(255 * (1.0 - (x - 145) / 135.0) ** 1.5)
    md.line([(x, 0), (x, 272)], fill=max(0, min(255, a)))
canvas.paste(art, (0, 0), mask)

glow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
ImageDraw.Draw(glow).ellipse((228, 36, 284, 92), fill=(255, 215, 90, 90))
glow = glow.filter(ImageFilter.GaussianBlur(5))
canvas = Image.alpha_composite(canvas, glow)

moon = Image.new("RGBA", (W, H), (0, 0, 0, 0))
ImageDraw.Draw(moon).ellipse((238, 46, 274, 82), fill=(255, 232, 145, 255))
canvas = Image.alpha_composite(canvas, moon)

castle = Image.new("RGBA", (W, H), (0, 0, 0, 0))
kd = ImageDraw.Draw(castle)
c_col = (5, 5, 8, 250)
kd.rectangle((215, 162, 365, 272), fill=c_col)
kd.polygon([(232, 162), (242, 102), (252, 162)], fill=c_col)
kd.polygon([(237, 102), (242, 78), (247, 102)], fill=c_col)
kd.polygon([(295, 162), (308, 72), (321, 162)], fill=c_col)
kd.polygon([(302, 72), (308, 46), (314, 72)], fill=c_col)
kd.polygon([(334, 162), (344, 110), (354, 162)], fill=c_col)
kd.rectangle((250, 126, 298, 134), fill=c_col)
canvas = Image.alpha_composite(canvas, castle)

td = ImageDraw.Draw(canvas)
try:
    f_big = ImageFont.truetype("/system/fonts/NotoSerif-Bold.ttf", 34)
    f_mid = ImageFont.truetype("/system/fonts/NotoSerif-Bold.ttf", 19)
    f_sub = ImageFont.truetype("/system/fonts/NotoSans-Bold.ttf", 13)
except Exception:
    f_big = f_mid = f_sub = ImageFont.load_default()

tx, ty = 248, 66
for dx, dy in [(-1,-1),(1,-1),(-1,1),(1,1),(0,2)]:
    td.text((tx+dx, ty+dy), "Castlevania", font=f_big, fill=(20, 5, 5, 255))
td.text((tx, ty), "Castlevania", font=f_big, fill=(215, 32, 38, 255))

td.line([(260, 108), (446, 108)], fill=(212, 175, 95, 255), width=1)
td.text((302, 112), "ADVANCE", font=f_mid, fill=(242, 206, 118, 255))
td.text((294, 133), "COLLECTION", font=f_sub, fill=(240, 244, 255, 255))
td.line([(260, 151), (446, 151)], fill=(212, 175, 95, 255), width=1)

out_rgb = canvas.convert("RGB")
pixels = list(out_rgb.getdata())
with open("src/assets/title_screen.h", "w") as f:
    f.write("#ifndef TITLE_SCREEN_H\n#define TITLE_SCREEN_H\n#include <stdint.h>\n")
    f.write("static const uint16_t __attribute__((aligned(64))) title_bg_tex[512 * 272] = {\n")
    vals = [f"0x{(0x8000 | ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)):04X}" for (r, g, b) in pixels]
    for i in range(0, len(vals), 16):
        f.write("    " + ",".join(vals[i:i+16]) + ",\n")
    f.write("};\n#endif\n")
print("TITLE SCREEN FIEL OK")
