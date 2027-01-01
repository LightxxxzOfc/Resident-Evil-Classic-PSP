from PIL import Image

cards = [
    ("card_cotm", "assets_raw/hd_cotm.jpg", True),
    ("card_hod",  "assets_raw/hd_hod.jpg",  False),
    ("card_aos",  "assets_raw/hd_aos.jpg",  False),
]

logos = [
    ("logo_cotm", "assets_raw/logo_cotm.jpeg", "white_jpeg",   (214, 80)),
    ("logo_hod",  "assets_raw/logo_hod.webp",  "native_alpha", (250, 96)),
    ("logo_aos",  "assets_raw/logo_aos.webp",  "native_alpha", (250, 96)),
]

with open("src/assets/backgrounds.h", "w") as out:
    out.write("#ifndef BACKGROUNDS_H\n#define BACKGROUNDS_H\n\n#include <stdint.h>\n\n")
    for name, path, crop_nathan in cards:
        img = Image.open(path).convert("RGB")
        if crop_nathan:
            w, h = img.size
            img = img.crop((0, 0, int(w * 0.54), h))
        img = img.resize((256, 256), Image.Resampling.LANCZOS)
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
    for name, path, mode, max_size in logos:
        raw = Image.open(path).convert("RGBA")
        if mode == "white_jpeg":
            w, h = raw.size
            px = raw.load()
            for y in range(h):
                for x in range(w):
                    r, g, b, _ = px[x, y]
                    lum = (r + g + b) / 3.0
                    sat = max(r, g, b) - min(r, g, b)
                    if lum > 190 and sat < 45:
                        alpha = 0
                    elif lum > 165 and sat < 45:
                        alpha = int(((190 - lum) / 25.0) * 255)
                    else:
                        alpha = 255
                    px[x, y] = (r, g, b, alpha)

        alpha_mask = raw.split()[3].point(lambda p: 255 if p > 25 else 0)
        bbox = alpha_mask.getbbox()
        if bbox:
            raw = raw.crop(bbox)

        raw.thumbnail(max_size, Image.Resampling.LANCZOS)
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

print("Logos AoS e HoD ampliados em 20%!")
