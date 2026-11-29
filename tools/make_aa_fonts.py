#!/usr/bin/env python3
"""Erzeugt smart-klokje/font_aa.h: kantengeglättete Schriften (4 Bit Alpha, lauflängenkomprimiert)
aus Inter SemiBold, je Gerät nur eine Größe pro Schrift. Kleinere Texte verkleinert die Firmware
beim Zeichnen (Flächenmittel), deshalb bleibt die Schrift auch dann glatt.

  AA_TEXT    Beschriftungen der Buttons: ASCII und ÄÖÜäöüß°€
  AA_DIGITS  große Ziffern "0123456789:" (Kachel-Design, Uhrzeit in der Kopfzeile)

Aufruf: python3 tools/make_aa_fonts.py /pfad/zu/Inter-SemiBold.otf
Inter: SIL Open Font License 1.1, https://rsms.me/inter/

Datenformat je Glyphe: Pixel zeilenweise, je Pixel 4 Bit (0 = leer, 15 = voll), zwei Werte pro
Byte (zuerst das untere Nibble). Folgt auf 0 oder 15 ein weiteres Nibble n, steht das Paar für
n + 1 gleiche Pixel.
"""
import sys
from PIL import Image, ImageDraw, ImageFont

TEXT_CHARS = "".join(chr(c) for c in range(0x20, 0x7F)) + "ÄÖÜäöüß°€"
DIGIT_CHARS = "0123456789:"
# (Build-Flag, Textgröße, Zifferngröße) in Pixeln; das letzte gilt für alle übrigen (240er) Geräte
SIZES = [("BOARD_ESP32_4848S040C", 58, 100), ("BOARD_WS_S3_TOUCH_LCD_185C", 36, 78), ("", 24, 52)]


def encode(q):
    n, i = [], 0
    while i < len(q):
        v = q[i]
        if v in (0, 15):
            j = i
            while j < len(q) and q[j] == v and j - i < 16:
                j += 1
            n += [v, j - i - 1]
            i = j
        else:
            n.append(v)
            i += 1
    if len(n) % 2:
        n.append(0)
    return bytes(n[k] | (n[k + 1] << 4) for k in range(0, len(n), 2))


def build(path, px, chars, name):
    f = ImageFont.truetype(path, px)
    feat = ["tnum"]
    asc, _ = f.getmetrics()
    cap = -f.getbbox("H", anchor="ls")[1]
    glyphs, data, maxpix = [], bytearray(), 0
    for ch in chars:
        x0, y0, x1, y1 = f.getbbox(ch, anchor="ls", features=feat)
        adv = round(f.getlength(ch, features=feat))
        w, h = (x1 - x0, y1 - y0) if ch != " " else (0, 0)
        off = len(data)
        if w > 0 and h > 0:
            im = Image.new("L", (w, h), 0)
            ImageDraw.Draw(im).text((-x0, -y0), ch, font=f, fill=255, anchor="ls", features=feat)
            data += encode([(b * 15 + 127) // 255 for b in im.tobytes()])
            maxpix = max(maxpix, w * h)
        else:
            w = h = x0 = y0 = 0
        assert w < 256 and h < 256 and -128 <= x0 < 128 and -128 <= -y0 < 128 and adv < 256
        glyphs.append((ord(ch), w, h, x0, -y0, adv, off))
    assert len(data) < 65536
    out = [f"// {name}: {px} px, {len(chars)} Zeichen, {len(data) + len(glyphs) * 10} Byte"]
    out.append(f"static const AAGlyph {name}_G[] = {{")
    for k in range(0, len(glyphs), 6):
        out.append("  " + " ".join("{%d,%d,%d,%d,%d,%d,%d}," % g for g in glyphs[k:k + 6]))
    out.append("};")
    out.append(f"static const uint8_t {name}_B[] = {{")
    for k in range(0, len(data), 32):
        out.append("  " + ",".join(str(b) for b in data[k:k + 32]) + ",")
    out.append("};")
    out.append(f"static const AAFont {name} = {{{name}_G, {name}_B, {len(glyphs)}, {px}, {asc}, {cap}}};")
    return out, maxpix, len(data) + len(glyphs) * 10


def main():
    src = sys.argv[1]
    out = ["// Automatisch erzeugt von tools/make_aa_fonts.py – nicht von Hand ändern.",
           "// Inter SemiBold (SIL Open Font License 1.1), 4 Bit Kantenglättung, lauflängenkomprimiert.",
           "#pragma once", '#include "aa_text.h"', '#include "board.h"', ""]
    for i, (flag, tpx, dpx) in enumerate(SIZES):
        out.append((("#if " if i == 0 else "#elif ") + f"defined({flag})") if flag else "#else")
        t, mt, st = build(src, tpx, TEXT_CHARS, "AA_TEXT")
        d, md, sd = build(src, dpx, DIGIT_CHARS, "AA_DIGITS")
        out += t + d
        out.append(f"#define AA_MAXPIX {max(mt, md)}   // größte Glyphe in Pixeln (Dekodierpuffer)")
        print(flag or "240er", f"Text {tpx}px {st} B, Ziffern {dpx}px {sd} B, Puffer {max(mt, md)} B")
    out.append("#endif")
    open("smart-klokje/font_aa.h", "w").write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
