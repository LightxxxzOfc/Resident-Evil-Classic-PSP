from PIL import Image, ImageEnhance
from collections import deque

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

def remove_bg_floodfill(img, mode):
    w, h = img.size
    px = img.load()
    visited = [[False]*w for _ in range(h)]
    q = deque()

    def is_bg(r, g, b):
        if mode == "white":
            return r > 205 and g > 205 and b > 205
        else:
            return r < 45 and g < 45 and b < 45

    for x in range(w):
        for y in (0, h - 1):
            r, g, b, _ = px[x, y]
            if is_bg(r, g, b):
                q.append((x, y))
                visited[y][x] = True
    for y in range(h):
        for x in (0, w - 1):
            r, g, b, _ = px[x, y]
            if not visited[y][x] and is_bg(r, g, b):
                q.append((x, y))
                visited[y][x] = True

    while q:
        cx, cy = q.popleft()
        px[cx, cy] = (0, 0, 0, 0)
        for nx, ny in ((cx+1,cy), (cx-1,cy), (cx,cy+1), (cx,cy-1)):
            if 0 <= nx < w and 0 <= ny < h and not visited[ny][nx]:
                r, g, b, _ = px[nx, ny]
                if is_bg(r, g, b):
                    visited[ny][nx] = True
                    q.append((nx, ny))
    return img

with open("src/assets/backgrounds.h", "w") as out:
    out.write("#ifndef BACKGROUNDS_H\n#define BACKGROUNDS_H\n\n#include <stdint.h>\n\n")
    for name, path in cards:
        img = Image.open(path).convert("RGB").resize((256, 160), Image.Resampling.LANCZOS)
        out.write(f"static const uint16_t __attribute__((aligned(16))) {name}_tex[256 * 256] = {{\n")
        for y in range(256):
            row = []
            for x in range(256):
                if y < 160:
                    r, g, b = img.getpixel((x, y))
                    val = 0x8000 | ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)
                else:
                    val = 0x8000
                row.append(f"0x{val:04X}")
            out.write("    " + ",".join(row) + ",\n")
        out.write("};\n\n")
    out.write("#endif\n")

with open("src/assets/logos.h", "w") as out:
    out.write("#ifndef LOGOS_H\n#define LOGOS_H\n\n#include <stdint.h>\n\n")
    for name, path, mode in logos:
        img = Image.open(path).convert("RGBA").resize((256, 128), Image.Resampling.LANCZOS)
        img = remove_bg_floodfill(img, mode)
        out.write(f"static const uint16_t __attribute__((aligned(16))) {name}_tex[256 * 128] = {{\n")
        for y in range(128):
            row = []
            for x in range(256):
                r, g, b, a = img.getpixel((x, y))
                alpha = 1 if a > 128 else 0
                val = (alpha << 15) | ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)
                row.append(f"0x{val:04X}")
            out.write("    " + ",".join(row) + ",\n")
        out.write("};\n\n")
    out.write("#endif\n")

print("Cards e Logos do Carrossel Steam gerados com sucesso!")
