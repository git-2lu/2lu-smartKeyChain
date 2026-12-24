#!/usr/bin/env python3
# tools/gif_to_kgif.py
import os
import sys
import struct
from PIL import Image, ImageOps

OUT_DIR = "data/gifs"
SCREEN_W = 128
SCREEN_H = 64
MAX_FRAMES = 40  # Safety cap (~40 KB max per GIF)

def pack_1bit_frame(img: Image.Image) -> bytes:
    """Packs a 1-bit PIL Image into row-major MSB-first bytes for Adafruit_GFX."""
    img = img.convert("1")
    w, h = img.size
    row_bytes = (w + 7) // 8
    buf = bytearray(row_bytes * h)
    pixels = img.load()

    for y in range(h):
        for x in range(w):
            if pixels[x, y] != 0:  # White pixel -> 1
                buf[y * row_bytes + (x // 8)] |= (0x80 >> (x % 8))
    return bytes(buf)

def convert_gif(input_path: str, out_name: str = None, dither: bool = False):
    os.makedirs(OUT_DIR, exist_ok=True)
    im = Image.open(input_path)

    total_frames = getattr(im, "n_frames", 1)
    step = max(1, total_frames // MAX_FRAMES) if total_frames > MAX_FRAMES else 1
    delay_ms = im.info.get("duration", 80) * step
    delay_ms = max(20, min(5000, int(delay_ms)))

    packed_frames = []
    for i in range(0, total_frames, step):
        im.seek(i)
        rgba = im.convert("RGBA")

        # Composite transparent pixels onto a solid black background
        bg = Image.new("RGBA", rgba.size, (0, 0, 0, 255))
        composited = Image.alpha_composite(bg, rgba).convert("L")

        # Fit inside 128x64 while preserving aspect ratio (centered on black canvas)
        fitted = ImageOps.contain(composited, (SCREEN_W, SCREEN_H), Image.Resampling.LANCZOS)
        canvas = Image.new("L", (SCREEN_W, SCREEN_H), 0)
        offset_x = (SCREEN_W - fitted.width) // 2
        offset_y = (SCREEN_H - fitted.height) // 2
        canvas.paste(fitted, (offset_x, offset_y))

        if dither:
            mono = canvas.convert("1")  # Floyd-Steinberg dithering (good for photos/gradients)
        else:
            mono = canvas.point(lambda p: 255 if p > 128 else 0, "1")  # Crisp threshold (best for pixel art)

        packed_frames.append(pack_1bit_frame(mono))

    if not out_name:
        base = os.path.splitext(os.path.basename(input_path))[0]
        # Clean filename to alphanumeric/underscore (max 20 chars)
        clean = "".join(c if c.isalnum() or c in "_-" else "_" for c in base)[:20]
        out_name = f"{clean}.kgif"

    out_path = os.path.join(OUT_DIR, out_name)
    # 10-byte KGIF header: 'K','G','I','F', w, h, frameCount, delayMs (uint16), reserved
    header = struct.pack("<4sBBBHB", b"KGIF", SCREEN_W, SCREEN_H, len(packed_frames), delay_ms, 0)

    with open(out_path, "wb") as f:
        f.write(header)
        for frame in packed_frames:
            f.write(frame)

    size_kb = os.path.getsize(out_path) / 1024
    print(f"Converted '{input_path}' -> '{out_path}' ({len(packed_frames)} frames, {delay_ms}ms delay, {size_kb:.1f} KB)")

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Usage: python tools/gif_to_kgif.py <input.gif> [output_name.kgif] [--dither]")
        sys.exit(1)

    in_file = sys.argv[1]
    dither_flag = "--dither" in sys.argv
    out_file = next((arg for arg in sys.argv[2:] if not arg.startswith("--")), None)
    convert_gif(in_file, out_file, dither=dither_flag)
