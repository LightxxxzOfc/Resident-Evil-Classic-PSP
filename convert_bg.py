from PIL import Image, ImageEnhance

games = [
    ("bg_cotm", "assets_raw/bg_cotm.jpeg"),
    ("bg_hod",  "assets_raw/bg_hod.jpeg"),
    ("bg_aos",  "assets_raw/bg_aos.jpeg"),
]

with open("src/assets/backgrounds.h", "w") as out:
    out.write("#ifndef BACKGROUNDS_H\n#define BACKGROUNDS_H\n\n#include <stdint.h>\n\n")
    for name, path in games:
        img = Image.open(path).convert("RGB").resize((480, 272), Image.Resampling.LANCZOS)
        # Escurece 25% para destacar o título oficial e o menu sobre a arte
        img = ImageEnhance.Brightness(img).enhance(0.75)
        out.write(f"static const uint16_t __attribute__((aligned(16))) {name}_tex[512 * 272] = {{\n")
        for y in range(272):
            row = []
            for x in range(512):
                if x < 480:
                    r, g, b = img.getpixel((x, y))
                    val = 0x8000 | ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)
                else:
                    val = 0x8000
                row.append(f"0x{val:04X}")
            out.write("    " + ",".join(row) + ",\n")
        out.write("};\n\n")
    out.write("#endif\n")
print("Texturas 480x272 geradas com sucesso!")
