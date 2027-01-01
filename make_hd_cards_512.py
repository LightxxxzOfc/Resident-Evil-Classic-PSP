from PIL import Image, ImageFilter, ImageEnhance

cards = [
    ("card_cotm", "assets_raw/hd_cotm.jpg", True),
    ("card_hod",  "assets_raw/hd_hod.jpg",  False),
    ("card_aos",  "assets_raw/hd_aos.jpg",  False),
]
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]
lut = [[min(31, int(c * 31 / 255 + (b + 0.5) / 16)) for c in range(256)] for b in range(16)]

with open("src/assets/backgrounds.h", "w") as out:
    out.write("#ifndef BACKGROUNDS_H\n#define BACKGROUNDS_H\n#include <stdint.h>\n\n")
    for name, path, crop_nathan in cards:
        img = Image.open(path).convert("RGB")
        if crop_nathan:
            w, h = img.size
            img = img.crop((0, 0, int(w * 0.54), h))
        img = img.resize((256, 256), Image.Resampling.LANCZOS)
        img = img.filter(ImageFilter.UnsharpMask(radius=1.0, percent=135, threshold=2))
        img = ImageEnhance.Contrast(img).enhance(1.06)
        out.write(f"static const uint16_t __attribute__((aligned(64))) {name}_tex[256 * 256] = {{\n")
        vals = []
        for i, (r, g, b) in enumerate(img.getdata()):
            x, y = i % 256, i // 256
            t = lut[BAYER[y & 3][x & 3]]
            c = 0x8000 | (t[b] << 10) | (t[g] << 5) | t[r]
            vals.append(f"0x{c:04X}")
        for i in range(0, len(vals), 16):
            out.write("    " + ",".join(vals[i:i+16]) + ",\n")
        out.write("};\n\n")
    out.write("#endif\n")
print("BLOCO 1 OK")
