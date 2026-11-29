#!/usr/bin/env python3
"""Erzeugt smart-klokje/font_digits.h: kantengeglättete Ziffern-Schrift (VLW, 8 Bit Alpha)
aus Inter SemiBold für die Digitaluhr im Kachel-Design. Je Gerät nur eine Größe, damit der
Flash klein bleibt (nur "0123456789:").

Aufruf: python3 tools/make_vlw.py /pfad/zu/Inter-SemiBold.otf
Inter: SIL Open Font License 1.1, https://rsms.me/inter/
"""
import struct, sys
from PIL import Image, ImageDraw, ImageFont

CHARS = "0123456789:"
SIZES = [("BOARD_ESP32_4848S040C", 100), ("BOARD_WS_S3_TOUCH_LCD_185C", 78), ("", 52)]


def vlw(path, px):
    f = ImageFont.truetype(path, px)
    asc, desc = f.getmetrics()
    glyphs, bitmaps = [], []
    for ch in CHARS:
        x0, y0, x1, y1 = f.getbbox(ch, anchor="ls", features=["tnum"])
        w, h = max(1, x1 - x0), max(1, y1 - y0)
        im = Image.new("L", (w, h), 0)
        ImageDraw.Draw(im).text((-x0, -y0), ch, font=f, fill=255, anchor="ls", features=["tnum"])
        adv = round(f.getlength(ch, features=["tnum"]))
        glyphs.append(struct.pack(">7i", ord(ch), h, w, adv, -y0, x0, 0))
        bitmaps.append(im.tobytes())
    head = struct.pack(">6i", len(CHARS), 11, px, 0, asc, desc)
    return head + b"".join(glyphs) + b"".join(bitmaps)


def main():
    src = sys.argv[1]
    out = ["// Automatisch erzeugt von tools/make_vlw.py – nicht von Hand ändern.",
           "// Inter SemiBold (SIL Open Font License 1.1), nur \"0123456789:\", 8-Bit-Kantenglättung.",
           "#pragma once", "#include <stdint.h>", '#include "board.h"', ""]
    for i, (flag, px) in enumerate(SIZES):
        data = vlw(src, px)
        cond = f"defined({flag})" if flag else None
        out.append(("#if " if i == 0 else "#elif ") + cond if cond else "#else")
        out.append(f"// {px} px, {len(data)} Byte")
        out.append("static const uint8_t FONT_DIGITS[] = {")
        for j in range(0, len(data), 24):
            out.append("  " + ",".join(str(b) for b in data[j:j + 24]) + ",")
        out.append("};")
    out.append("#endif")
    open("smart-klokje/font_digits.h", "w").write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
