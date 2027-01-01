import subprocess, os
from PIL import Image, ImageDraw, ImageFont

# Extrai 36 frames suaves (de 1.2s a 6.5s) em 256x144 (leve para a RAM do PSP e 100% fluido como video!)
subprocess.run(["ffmpeg", "-y", "-ss", "1.2", "-t", "5.4", "-i", "/sdcard/Download/video_16x9_sem_barras.mp4",
                "-vf", "fps=6.5,scale=256:144", "vf_%02d.png"],
               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

files = sorted([f for f in os.listdir(".") if f.startswith("vf_") and f.endswith(".png")])
if not files:
    raise RuntimeError("Falha ao extrair frames do video_16x9_sem_barras.mp4")

def patch_2027(img):
    d = ImageDraw.Draw(img)
    # Coordenadas proporcionais para 256x144 onde fica "2021" (logo apos o ©)
    d.rectangle((141, 132, 155, 141), fill=(6, 6, 8, 255))
    try:
        f = ImageFont.truetype("/system/fonts/NotoSans-Bold.ttf", 7)
    except Exception:
        f = ImageFont.load_default()
    d.text((141, 132), "2027", font=f, fill=(210, 215, 220, 255))
    return img

# Cria um frame extra sem o texto "PRESS ANY BUTTON" para piscar suavemente no final
last_im = patch_2027(Image.open(files[-1]).convert("RGBA"))
blink_off = last_im.copy()
blink_off.paste(last_im.crop((132, 107, 228, 119)), (132, 92))
blink_off.save("vf_98_off.png")
last_im.save("vf_99_on.png")

all_files = files + ["vf_98_off.png", "vf_99_on.png"]
with open("src/assets/title_screen.h", "w") as f:
    f.write("#ifndef TITLE_SCREEN_H\n#define TITLE_SCREEN_H\n#include <stdint.h>\n\n")
    f.write(f"#define TITLE_FRAME_COUNT {len(all_files)}\n")
    f.write(f"static const uint16_t __attribute__((aligned(64))) title_frames[{len(all_files)}][256 * 144] = {{\n")
    for idx, path in enumerate(all_files):
        im = Image.open(path).convert("RGBA")
        if idx >= 3 and idx < len(files):
            im = patch_2027(im)
        pixels = list(im.convert("RGB").getdata())
        f.write("    {\n")
        vals = [f"0x{(0x8000 | ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)):04X}" for (r, g, b) in pixels]
        for i in range(0, len(vals), 16):
            f.write("        " + ",".join(vals[i:i+16]) + ",\n")
        f.write("    },\n")
    f.write("};\n#endif\n")

for p in all_files:
    if os.path.exists(p): os.remove(p)
print(f"TITULO FLUIDO OK ({len(all_files)} frames)")
