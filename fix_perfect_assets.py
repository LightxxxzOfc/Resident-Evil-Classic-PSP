from PIL import Image, ImageFilter, ImageEnhance

# Mapeamento corrigido com os arquivos reais da pasta assets_raw
cards = [
    ("card_cotm", "assets_raw/bg_hod.jpeg"),   # Nathan Graves & Dracula
    ("card_hod",  "assets_raw/bg_cotm.jpeg"),  # Juste Belmont
    ("card_aos",  "assets_raw/bg_aos.jpeg"),   # Soma Cruz
]

logos = [
    ("logo_cotm", "assets_raw/logo_cotm.jpeg", "white"),
    ("logo_hod",  "assets_raw/logo_hod.jpeg",  "white"),
    ("logo_aos",  "assets_raw/logo_aos.jpeg",  "black"),
]

with open("src/assets/backgrounds.h", "w") as out:
    out.write("#ifndef BACKGROUNDS_H\n#define BACKGROUNDS_H\n\n#include <stdint.h>\n\n")
    for name, path in cards:
        img = Image.open(path).convert("RGB").resize((256, 256), Image.Resampling.LANCZOS)
        # Melhora nitidez e contraste especialmente na arte do Juste Belmont
        img = img.filter(ImageFilter.UnsharpMask(radius=1.5, percent=160, threshold=2))
        img = ImageEnhance.Contrast(img).enhance(1.12)
        out.write(f"static const uint16_t __attribute__((aligned(64))) {name}_tex[256 * 256] = {{\n")
        for y in range(256):
            row = []
            for x in range(256):
                r, g, b = img.getpixel((x, y))
                val = 0x8000 | ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)
                row.append(f"0x{val:04X}")
            out.write("    " + ",".join(row) + ",\n")
        out.write("};\n\n")
    out.write("#endif\n")

with open("src/assets/logos.h", "w") as out:
    out.write("#ifndef LOGOS_H\n#define LOGOS_H\n\n#include <stdint.h>\n\n")
    for name, path, mode in logos:
        raw = Image.open(path).convert("RGBA")
        w, h = raw.size
        px = raw.load()

        for y in range(h):
            for x in range(w):
                r, g, b, _ = px[x, y]
                if mode == "white":
                    # Distância até o branco puro (255,255,255)
                    dist = ((255 - r)**2 + (255 - g)**2 + (255 - b)**2) ** 0.5
                    if dist < 55:
                        alpha = 0
                    elif dist < 110:
                        alpha = int(((dist - 55) / 55.0) * 255)
                    else:
                        alpha = 255
                else:
                    # Distância até o preto puro (0,0,0) no Aria of Sorrow
                    dist = (r**2 + g**2 + b**2) ** 0.5
                    if dist < 48:
                        alpha = 0
                    elif dist < 95:
                        alpha = int(((dist - 48) / 47.0) * 255)
                    else:
                        alpha = 255
                px[x, y] = (r, g, b, alpha)

        # Recorta apenas a área onde há logo visível (alpha > 20)
        alpha_band = raw.split()[3].point(lambda p: 255 if p > 20 else 0)
        bbox = alpha_band.getbbox()
        if bbox:
            raw = raw.crop(bbox)

        # Redimensiona com filtro suave LANCZOS para zero serrilhado
        raw.thumbnail((236, 92), Image.Resampling.LANCZOS)
        canvas = Image.new("RGBA", (256, 128), (0, 0, 0, 0))
        ox = (256 - raw.width) // 2
        oy = (128 - raw.height) // 2
        canvas.paste(raw, (ox, oy))

        # Salva em RGBA8888 (32-bit com alpha suave real)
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

print("Assets HD e Logos RGBA8888 gerados com sucesso!")
