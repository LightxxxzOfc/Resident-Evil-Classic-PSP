import os
from PIL import Image, ImageFilter, ImageEnhance

os.makedirs("assets", exist_ok=True)
os.makedirs("src/assets", exist_ok=True)

def rgb_to_5551(r, g, b):
    return 0x8000 | ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)

# 1. XMB ICON0.PNG (144x80) e PIC1.PNG (480x272)
title_full = Image.open("assets_raw/title_re.png").convert("RGBA")
pic1 = title_full.convert("RGB").resize((480, 272), Image.Resampling.LANCZOS)
pic1 = ImageEnhance.Sharpness(pic1).enhance(1.15)
pic1.save("assets/PIC1.PNG", "PNG")

tw, th = title_full.size
icon_crop = title_full.crop((int(tw * 0.12), int(th * 0.45), int(tw * 0.88), int(th * 0.85)))
icon0 = icon_crop.convert("RGB").resize((144, 80), Image.Resampling.LANCZOS)
icon0 = ImageEnhance.Sharpness(icon0).enhance(1.2)
icon0.save("assets/ICON0.PNG", "PNG")
print("[OK] ICON0.PNG e PIC1.PNG gerados!")

# 2. Tela de Titulo (512x272) + Faixa Piscante "PRESSIONE START"
t_512 = title_full.resize((512, 272), Image.Resampling.LANCZOS)
t_512 = ImageEnhance.Sharpness(t_512).enhance(1.12)

press_strip = Image.new("RGBA", (512, 48), (0, 0, 0, 0))
px_t = t_512.load()
px_p = press_strip.load()
for y in range(48):
    sy = 216 + y
    edge = min(y / 6.0, (47 - y) / 6.0, 1.0)
    for x in range(512):
        r, g, b, _ = px_t[x, sy]
        lum = max(r, g, b)
        if lum > 45:
            a = int(min(255, (lum - 45) * 1.45) * edge)
            px_p[x, y] = (r, g, b, a)
        px_t[x, sy] = (int(r * 0.18), int(g * 0.15), int(b * 0.15), 255)

with open("src/assets/title_screen.h", "w") as out:
    out.write("#ifndef TITLE_SCREEN_H\n#define TITLE_SCREEN_H\n#include <stdint.h>\n\n")
    out.write("static const uint16_t __attribute__((aligned(64))) title_bg_tex[512 * 272] = {\n")
    rgb_t = t_512.convert("RGB")
    for y in range(272):
        row = [f"0x{rgb_to_5551(*rgb_t.getpixel((x, y))):04X}" for x in range(512)]
        out.write("    " + ",".join(row) + ",\n")
    out.write("};\n\n")

    out.write("static const uint32_t __attribute__((aligned(64))) title_press_tex[512 * 48] = {\n")
    for y in range(48):
        row = []
        for x in range(512):
            r, g, b, a = press_strip.getpixel((x, y))
            val = (a << 24) | (b << 16) | (g << 8) | r
            row.append(f"0x{val:08X}")
        out.write("    " + ",".join(row) + ",\n")
    out.write("};\n#endif\n")
print("[OK] title_screen.h (com PRESSIONE START piscante) gerado!")

# 3. Backgrounds Dinamicos em Tela Cheia (512x272) para RE1, RE2 e RE3
bgs = [
    ("bg_re1", "assets_raw/bg_1.jpg"),
    ("bg_re2", "assets_raw/bg_2.jpg"),
    ("bg_re3", "assets_raw/bg_3.png"),
]

with open("src/assets/backgrounds.h", "w") as out:
    out.write("#ifndef BACKGROUNDS_H\n#define BACKGROUNDS_H\n#include <stdint.h>\n\n")
    for name, path in bgs:
        img = Image.open(path).convert("RGB").resize((512, 272), Image.Resampling.LANCZOS)
        img = img.filter(ImageFilter.UnsharpMask(radius=1.2, percent=130, threshold=2))
        img = ImageEnhance.Contrast(img).enhance(1.08)
        px = img.load()
        for y in range(272):
            for x in range(512):
                r, g, b = px[x, y]
                if x < 260:
                    factor = 0.22 + 0.78 * ((x / 260.0) ** 1.4)
                    r, g, b = int(r * factor), int(g * factor), int(b * factor)
                px[x, y] = (r, g, b)

        out.write(f"static const uint16_t __attribute__((aligned(64))) {name}_tex[512 * 272] = {{\n")
        for y in range(272):
            row = [f"0x{rgb_to_5551(*px[x, y]):04X}" for x in range(512)]
            out.write("    " + ",".join(row) + ",\n")
        out.write("};\n\n")
    out.write("#endif\n")
print("[OK] backgrounds.h (512x272 tela cheia) gerado!")

# 4. Logos Transparentes (256x128 RGBA8888) na ordem certa: RE1, RE2, RE3
logos = [
    ("logo_re1", "assets_raw/logo_3.webp"),
    ("logo_re2", "assets_raw/logo_2.webp"),
    ("logo_re3", "assets_raw/logo_1.webp"),
]

with open("src/assets/logos.h", "w") as out:
    out.write("#ifndef LOGOS_H\n#define LOGOS_H\n#include <stdint.h>\n\n")
    for name, path in logos:
        raw = Image.open(path).convert("RGBA")
        bbox = raw.split()[3].point(lambda p: 255 if p > 15 else 0).getbbox()
        if bbox:
            raw = raw.crop(bbox)
        raw.thumbnail((232, 96), Image.Resampling.LANCZOS)
        canvas = Image.new("RGBA", (256, 128), (0, 0, 0, 0))
        ox = (256 - raw.width) // 2
        oy = (128 - raw.height) // 2
        canvas.paste(raw, (ox, oy))

        out.write(f"static const uint32_t __attribute__((aligned(64))) {name}_tex[256 * 128] = {{\n")
        for y in range(128):
            row = []
            for x in range(256):
                r, g, b, a = canvas.getpixel((x, y))
                val = (a << 24) | (b << 16) | (g << 8) | r
                row.append(f"0x{val:08X}")
            out.write("    " + ",".join(row) + ",\n")
        out.write("};\n\n")
    out.write("#endif\n")
print("[OK] logos.h (RE1, RE2, RE3) gerado!")
