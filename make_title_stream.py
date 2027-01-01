import os, re, subprocess
from PIL import Image, ImageEnhance, ImageFilter, ImageDraw, ImageFont

VIDEO = "/sdcard/Download/video_16x9_sem_barras.mp4"
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]

for f in os.listdir("."):
    if re.fullmatch(r"vf_(\d+|on)\.png", f): os.remove(f)

subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-ss", "1.2", "-t", "4.6", "-i", VIDEO,
                "-vf", "fps=8,scale=480:272:flags=lanczos", "vf_%03d.png"], check=True)
subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-ss", "6.2", "-i", VIDEO,
                "-frames:v", "1", "-vf", "scale=480:272:flags=lanczos", "vf_on.png"], check=True)

files = sorted(f for f in os.listdir(".") if re.fullmatch(r"vf_\d+\.png", f))

def process_hd(img):
    img = img.filter(ImageFilter.UnsharpMask(radius=1.1, percent=130, threshold=2))
    img = ImageEnhance.Contrast(img).enhance(1.06)
    d = ImageDraw.Draw(img)
    d.rectangle((240, 246, 415, 268), fill=(4, 4, 6))
    return img

intro = [process_hd(Image.open(f).convert("RGB")) for f in files]
base_62 = process_hd(Image.open("vf_on.png").convert("RGB"))

off_clean = base_62.copy()
off_clean.paste(intro[-1].crop((260, 174, 414, 196)), (260, 174))

on_clean = off_clean.copy()
draw = ImageDraw.Draw(on_clean)
try:
    font_p = ImageFont.truetype("/system/fonts/NotoSerif-Bold.ttf", 14)
except Exception:
    font_p = ImageFont.load_default()
txt = "PRESS ANY BUTTON"
tx, ty = 262, 178
for dx in (-2, -1, 0, 1, 2):
    for dy in (-2, -1, 0, 1, 2):
        if dx != 0 or dy != 0:
            draw.text((tx + dx, ty + dy), txt, font=font_p, fill=(0, 0, 0))
draw.text((tx, ty), txt, font=font_p, fill=(255, 255, 255))

def to_5551_256(img):
    # Redimensiona com Lanczos para 256x144 (72KB/frame) com Bayer dithering
    small = img.resize((256, 144), Image.Resampling.LANCZOS)
    lut = [[min(31, int(c * 31 / 255 + (b + 0.5) / 16)) for c in range(256)] for b in range(16)]
    buf = bytearray(256 * 144 * 2)
    for i, (r, g, b) in enumerate(small.getdata()):
        x, y = i % 256, i // 256
        t = lut[BAYER[y & 3][x & 3]]
        c = 0x8000 | (t[b] << 10) | (t[g] << 5) | t[r]
        buf[i * 2] = c & 0xFF
        buf[i * 2 + 1] = c >> 8
    return buf

frames = intro + [off_clean, on_clean]
os.makedirs("audio_psp", exist_ok=True)
with open("audio_psp/title_anim.bin", "wb") as out:
    for img in frames: out.write(to_5551_256(img))

with open("src/assets/title_screen.h", "w") as f:
    f.write(f"#ifndef TITLE_SCREEN_H\n#define TITLE_SCREEN_H\n#define TITLE_FRAME_COUNT {len(frames)}\n#endif\n")

for p in files + ["vf_on.png"]: os.remove(p)
print(f"BLOCO 1 OK ({len(frames)} frames, {os.path.getsize('audio_psp/title_anim.bin')//1024} KB)")
