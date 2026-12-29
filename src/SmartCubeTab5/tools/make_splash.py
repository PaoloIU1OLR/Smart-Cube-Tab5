# Schermata d'avvio di SmartCube Tab5: cubo a contorno spesso su lavagna, archi e appunti a gesso.
# Disegno originale. Uscita: splash.png e ../splash_image.h (JPEG per drawJpg).
import math, random, os, glob, io
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
random.seed(11); HERE = os.path.dirname(os.path.abspath(__file__)); S = 3; W, H = 1280 * S, 720 * S
G = "/usr/share/fonts/truetype/google-fonts/"
hand = next((f for n in ("CaveatBrush", "PatrickHand", "Kalam", "GloriaHallelujah", "IndieFlower") for f in sorted(glob.glob(G + n + "*"))), "/usr/share/fonts/truetype/dejavu/DejaVuSans-Oblique.ttf")
HF = lambda s: ImageFont.truetype(hand, int(s * S))
TF = lambda s: ImageFont.truetype(G + "Poppins-Bold.ttf", int(s * S))
BG = (22, 22, 23)
rng = np.random.default_rng(3); n = rng.normal(0, 2.0, (180, 320)); n = np.asarray(Image.fromarray((n * 10 + 128).clip(0, 255).astype(np.uint8)).resize((W, H), Image.BICUBIC)).astype(float) / 10 - 12.8
img = Image.fromarray((np.array(BG)[None, None, :] + n[..., None]).clip(0, 255).astype(np.uint8)); d = ImageDraw.Draw(img)
CH = (240, 238, 232)
COL = {"W": ((243, 239, 238), (222, 214, 214), (255, 255, 255)), "R": ((222, 26, 30), (178, 12, 18), (255, 92, 86)), "G": ((40, 176, 66), (24, 136, 46), (112, 222, 118)), "Y": ((255, 208, 34), (232, 172, 12), (255, 238, 140)), "O": ((250, 130, 30), (216, 100, 14), (255, 184, 104)), "B": ((32, 122, 232), (18, 88, 188), (110, 178, 255))}
CX, CY, K, D = 372, 366, 121, 11.0
def rot(ax, t):
    c, s = math.cos(t), math.sin(t)
    return np.array({"x": [[1, 0, 0], [0, c, -s], [0, s, c]], "y": [[c, 0, s], [0, 1, 0], [-s, 0, c]], "z": [[c, -s, 0], [s, c, 0], [0, 0, 1]]}[ax])
VIEW = rot("z", math.radians(-7)) @ rot("x", math.radians(31)) @ rot("y", math.radians(-40))
def prj(p, L): q = VIEW @ L @ np.array(p, float); k = K * D / (D - q[2]); return ((CX + q[0] * k) * S, (CY - q[1] * k) * S)
def shrink(P, f): cx = sum(p[0] for p in P) / len(P); cy = sum(p[1] for p in P) / len(P); return [(cx + (x - cx) * f, cy + (y - cy) * f) for x, y in P]
def front(P): return sum(P[i][0] * P[(i + 1) % 4][1] - P[(i + 1) % 4][0] * P[i][1] for i in range(4)) < 0
def poly(P, fill, w=0, col=None):
    d.polygon(P, fill=fill)
    if w: d.line(P + [P[0], P[1]], fill=col, width=int(w * S), joint="curve")
def rounded(P, r=.13):
    out = []
    for i in range(4):
        a, b, c = P[i - 1], P[i], P[(i + 1) % 4]
        p0 = (b[0] + (a[0] - b[0]) * r, b[1] + (a[1] - b[1]) * r); p1 = (b[0] + (c[0] - b[0]) * r, b[1] + (c[1] - b[1]) * r)
        for t in np.linspace(0, 1, 6): out.append(((1 - t) ** 2 * p0[0] + 2 * t * (1 - t) * b[0] + t * t * p1[0], (1 - t) ** 2 * p0[1] + 2 * t * (1 - t) * b[1] + t * t * p1[1]))
    return out
def sticker(P, c):
    m, dk, hi = COL[c]; d.polygon(rounded(shrink(P, .90)), fill=(5, 5, 5)); q = shrink(P, .82); d.polygon(rounded(q), fill=dk); u = shrink(P, .82)
    cx = sum(p[0] for p in u) / 4; t = [(x * .93 + u[0][0] * .07, y * .93 + u[0][1] * .07) for x, y in u]; d.polygon(rounded(t), fill=m)
    L = lambda i, j, a: (q[i][0] + (q[j][0] - q[i][0]) * a, q[i][1] + (q[j][1] - q[i][1]) * a)
    def ins(p, k=.17): cx = sum(a[0] for a in q) / 4; cy = sum(a[1] for a in q) / 4; return (p[0] + (cx - p[0]) * k * 1.4, p[1] + (cy - p[1]) * k * 1.4)
    d.line([ins(L(1, 0, .72)), ins(L(1, 0, .18)), ins(L(1, 2, .10)), ins(L(1, 2, .5))], fill=hi, width=int(4.5 * S), joint="curve")
B = 1.5
def layer(y0, y1, ang, tops, fr, rt, lf=None):
    L = rot("y", math.radians(ang)); faces = []
    c = [(-B, B), (B, B), (B, -B), (-B, -B)]                      # x, z: davanti-sx, davanti-dx, dietro-dx, dietro-sx
    for i, name in enumerate("FRBL"):
        a, b = c[i], c[(i + 1) % 4]; faces.append((name, [(a[0], y1, a[1]), (b[0], y1, b[1]), (b[0], y0, b[1]), (a[0], y0, a[1])], a, b))
    hull = [prj(p, L) for x, z in c for p in ((x, y0, z), (x, y1, z))]
    vis = []
    for nm, q, a, b in faces:
        P = [prj(p, L) for p in q]
        if not front(P[::-1]): continue
        vis.append((np.mean([(VIEW @ L @ np.array(p))[2] for p in q]), nm, P, a, b))
    top = [prj((x, y1, z), L) for x, z in (c[3], c[2], c[1], c[0])]
    body = [(top, 1)] + [(P, 1) for _, _, P, _, _ in vis]
    for P, _ in body: poly(P, (5, 5, 5), 15, (5, 5, 5))
    if tops:
        for r in range(3):
            for k in range(3):
                x0, x1 = -B + k, -B + k + 1; z0, z1 = -B + r, -B + r + 1; sticker([prj((x0, y1, z0), L), prj((x1, y1, z0), L), prj((x1, y1, z1), L), prj((x0, y1, z1), L)], tops[r][k])
    src = {"F": fr, "R": rt, "L": lf or fr, "B": rt}
    for _, nm, P, a, b in sorted(vis, key=lambda v: v[0]):
        for k in range(3):
            t0, t1 = k / 3, (k + 1) / 3; m = lambda t, y: prj((a[0] + (b[0] - a[0]) * t, y, a[1] + (b[1] - a[1]) * t), L)
            sticker([m(t0, y1), m(t1, y1), m(t1, y0), m(t0, y0)], src[nm][k])
def chalk(pts, w, col=CH, jit=1.2):
    for k in range(3):
        o = [(x * S + random.gauss(0, jit * S * .4), y * S + random.gauss(0, jit * S * .4)) for x, y in pts]; d.line(o, fill=tuple(int(v * (1 - .16 * k)) for v in col), width=max(1, int((w - k * .7) * S)), joint="curve")
def arc(cx, cy, rx, ry, a0, a1, tilt, w, arrow=True, taper=True):
    P = []; n = 90; ct, st = math.cos(math.radians(tilt)), math.sin(math.radians(tilt))
    for i in range(n + 1): a = math.radians(a0 + (a1 - a0) * i / n); x, y = rx * math.cos(a), ry * math.sin(a); P.append((cx + x * ct - y * st, cy + x * st + y * ct))
    for i in range(n): k = (.25 + .75 * math.sin(math.pi * min(1, (i + 6) / n) ** .8)) if taper else 1; d.line([(P[i][0] * S, P[i][1] * S), (P[i + 1][0] * S, P[i + 1][1] * S)], fill=CH, width=int(max(1.5, w * k) * S)); r = max(1.5, w * k) * S / 2; d.ellipse([P[i][0] * S - r, P[i][1] * S - r, P[i][0] * S + r, P[i][1] * S + r], fill=CH)
    if arrow: ah(P[-4], P[-1], w * 2.6)
def ah(p, q, L):
    a = math.atan2(q[1] - p[1], q[0] - p[0]); 
    for s in (2.55, -2.55): d.line([(q[0] * S, q[1] * S), ((q[0] + L * 1.6 * math.cos(a + s)) * S, (q[1] + L * 1.6 * math.sin(a + s)) * S)], fill=CH, width=int(max(2, L * .28) * S))
def note(x, y, s, size, rotd=0, col=CH):
    f = HF(size); b = f.getbbox(s); t = Image.new("L", (b[2] + 20 * S, b[3] + 20 * S), 0); ImageDraw.Draw(t).text((8 * S, 4 * S), s, font=f, fill=235); t = t.rotate(rotd, expand=True, resample=Image.BICUBIC); img.paste(Image.new("RGB", t.size, col), (int(x * S), int(y * S)), t)
# costruzione a gesso dietro il cubo: assi e linee tenui
G1 = (120, 119, 116)
for p, q in (((372, 660), (372, 26)), ((60, 520), (690, 206)), ((86, 190), (664, 522))): chalk([p, q], 1.6, G1, .5); ah(p, q, 9)
arc(372, 360, 330, 92, 185, 352, -8, 9, False)
layer(-B, -.5, 0, None, "GOY", "RWB", "BYG"); layer(-.5, .5, 0, ["YYY"] * 3, "WGR", "YRO"); layer(.5, B, 33, ["BWR", "GWO", "YWG"], "ROB", "BGY", "GRW")
arc(372, 346, 336, 100, -2, 172, -8, 11)                          # giro attorno, davanti
arc(372, 350, 120, 318, 262, 118, 6, 6)                           # giro in verticale
for x, y in ((236, 470), (520, 214), (300, 150)): chalk([(x - 16, y + 12), (x + 16, y - 12)], 1.8); chalk([(x - 14, y - 11), (x + 14, y + 11)], 1.4)
# appunti
note(20, 22, "R U R' U'  x 6 = 0", 46, 5)
note(34, 590, "max 20", 46, 7); chalk([(44, 648), (150, 660)], 2.4); note(48, 654, "moves!", 40, 7)
note(700, 34, "43 252 003 274 489 856 000", 46, -3); chalk([(708, 88), (1150, 112)], 2.4); note(880, 104, "1  ( the good one )", 40, -3)
note(596, 606, "f ( cube ) = :-)", 44, 5)
# titolo
t1, t2 = TF(80), TF(80); x0 = 716
d.text((x0 * S, 232 * S), "SMART", font=t1, fill=CH); d.text((x0 * S, 318 * S), "CUBE", font=t1, fill=CH); w = d.textlength("CUBE ", font=t1); d.text((x0 * S + w, 318 * S), "TAB5", font=t2, fill=(255, 208, 34))
chalk([(x0 + 4, 424), (x0 + 170, 419), (x0 + 330, 425), (x0 + 484, 418)], 5)
# Morse "DE IU1OLR"
x, y = x0 + 6, 456
for ch in "-.. .   .. ..- .---- --- .-.. .-.":
    if ch == " ": x += 10; continue
    L = 6 if ch == "." else 20; d.rounded_rectangle([x * S, (y - 3) * S, (x + L) * S, (y + 3) * S], radius=3 * S, fill=(255, 208, 34)); x += L + 6
d.text(((x0 + 6) * S, 472 * S), "DE IU1OLR", font=ImageFont.truetype(G + "Poppins-Medium.ttf", 26 * S), fill=(200, 198, 192))
img = img.resize((1280, 720), Image.LANCZOS); img.save(os.path.join(HERE, "splash.png")); b = io.BytesIO(); img.save(b, "JPEG", quality=88); b = b.getvalue()
open(os.path.join(HERE, "..", "splash_image.h"), "w").write("// GENERATO da tools/make_splash.py\n#pragma once\n#include <stdint.h>\nstatic const uint8_t SPLASH_JPG[%d] = {" % len(b) + ",".join(map(str, b)) + "};\n"); print(len(b), hand)
