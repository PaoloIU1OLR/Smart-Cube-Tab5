# Caratteri con contorni morbidi (formato VLW) da Poppins (licenza OFL): genera ../fonts.h
import struct, os
from PIL import Image, ImageDraw, ImageFont
P = "/usr/share/fonts/truetype/google-fonts/Poppins-%s.ttf"
TXT = "".join(chr(c) for c in range(33, 127)) + "\u00a0\u00b0\u00b7\u00c0\u00c8\u00c9\u00cc\u00d2\u00d9\u00e0\u00e8\u00e9\u00ec\u00f2\u00f9\u2013\u2019\u2026"
def vlw(face, px, chars):
    f = ImageFont.truetype(P % face, px); g = b""; bm = b""; asc = desc = 0; chars = sorted(set(chars))
    for ch in chars:
        l, t, r, b = f.getbbox(ch, anchor="ls"); w, h = max(0, r - l), max(0, b - t); adv = round(f.getlength(ch))
        if w and h:
            im = Image.new("L", (w, h)); ImageDraw.Draw(im).text((-l, -t), ch, font=f, fill=255, anchor="ls"); bm += im.tobytes()
        else: w = h = 0
        assert w < 256 and adv < 256 and h < 256
        g += struct.pack(">7i", ord(ch), h, w, adv, -t if h else 0, l if w else 0, 0)
    a = -f.getbbox("d", anchor="ls")[1]; d = f.getbbox("p", anchor="ls")[3]
    return struct.pack(">6i", len(chars), 11, px, 0, a, d) + g + bm
out = "// GENERATO da tools/make_fonts.py - Poppins (Indian Type Foundry), licenza SIL Open Font 1.1\n#pragma once\n#include <stdint.h>\n"
for name, face, px, chars in [("vlwS", "Medium", 24, TXT), ("vlwM", "Medium", 31, TXT), ("vlwB", "SemiBold" if os.path.exists(P % "SemiBold") else "Bold", 42, TXT), ("vlwA", "Bold", 54, "URFDLBMESurfdlbxyzw2'0123456789.:+-DNF ?!"), ("vlwT", "Bold", 150, "0123456789.:-DNF")]:
    d = vlw(face, px, chars); out += "static const uint8_t %s[%d] = {" % (name, len(d)) + ",".join(map(str, d)) + "};\n"; print(name, len(d))
open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "fonts.h"), "w").write(out)
