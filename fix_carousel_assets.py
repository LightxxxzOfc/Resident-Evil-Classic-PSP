from PIL import Image

cards = [
    ("card_cotm", "assets_raw/bg_cotm.jpeg"),
    ("card_hod",  "assets_raw/bg_hod.jpeg"),
    ("card_aos",  "assets_raw/bg_aos.jpeg"),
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
        # 1. Remove o fundo na imagem original ANTES de redimensionar
        raw = Image.open(path).convert("RGBA")
        w, h = raw.size
        px = raw.load()
        for y in range(h):
            for x in range(w):
                r, g, b, a = px[x, y]
                if mode == "white":
                    # Qualquer pixel esbranquiçado/acinzentado claro vira transparente
                    if r > 185 and g > 185 and b > 185 and max(r,g,b) - min(r,g,b) < 35:
                        px[x, y] = (0, 0, 0, 0)
                else:
                    # Qualquer pixel preto/cinza escuro vira transparente no Aria of Sorrow
                    if r < 55 and g < 55 and b < 55:
                        px[x, y] = (0, 0, 0, 0)

        # 2. Recorta a caixa exata onde existe desenho (tira bordas vazias)
        bbox = raw.getbbox()
        if bbox:
            raw = raw.crop(bbox)

        # 3. Redimensiona grande e legível (até 238x96) dentro da textura 256x128
        raw.thumbnail((238, 96), Image.Resampling.NEAREST)
        canvas = Image.new("RGBA", (256, 128), (0, 0, 0, 0))
        ox = (256 - raw.width) // 2
        oy = (128 - raw.height) // 2
        canvas.paste(raw, (ox, oy))

        out.write(f"static const uint16_t __attribute__((aligned(64))) {name}_tex[256 * 128] = {{\n")
        for y in range(128):
            row = []
            for x in range(256):
                r, g, b, a = canvas.getpixel((x, y))
                alpha = 1 if a > 128 else 0
                val = (alpha << 15) | ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)
                row.append(f"0x{val:04X}")
            out.write("    " + ",".join(row) + ",\n")
        out.write("};\n\n")
    out.write("#endif\n")

print("Cards e Logos recortados sem fundo gerados com sucesso!")
