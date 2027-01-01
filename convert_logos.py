from PIL import Image

logos = [
    ("logo_cotm", "assets_raw/logo_cotm.jpeg", "white"),
    ("logo_hod",  "assets_raw/logo_hod.jpeg",  "white"),
    ("logo_aos",  "assets_raw/logo_aos.jpeg",  "black"),
]

with open("src/assets/logos.h", "w") as out:
    out.write("#ifndef LOGOS_H\n#define LOGOS_H\n\n#include <stdint.h>\n\n")
    for name, path, bg_mode in logos:
        img = Image.open(path).convert("RGBA").resize((256, 128), Image.Resampling.LANCZOS)
        out.write(f"static const uint16_t __attribute__((aligned(16))) {name}_tex[256 * 128] = {{\n")
        for y in range(128):
            row = []
            for x in range(256):
                r, g, b, a = img.getpixel((x, y))
                if a < 128:
                    alpha = 0
                elif bg_mode == "black" and r < 24 and g < 24 and b < 24:
                    alpha = 0
                elif bg_mode == "white" and r > 230 and g > 230 and b > 230:
                    alpha = 0
                else:
                    alpha = 1
                val = (alpha << 15) | ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)
                row.append(f"0x{val:04X}")
            out.write("    " + ",".join(row) + ",\n")
        out.write("};\n\n")
    out.write("#endif\n")
print("Logos com transparencia gerados com sucesso!")
