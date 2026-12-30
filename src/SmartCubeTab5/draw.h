// ============================================================================
//  draw.h  -  SmartCube Tab5  -  IU1OLR
//  Disegno: caratteri, riquadri stile lavagna, cubo 3D (anche con uno strato a
//  meta' giro) e faccia vista dall'alto per i casi OLL / PLL.
// ============================================================================
#pragma once
#include <math.h>
#include "cube.h"
#include "fonts.h"
#ifndef SC_SIM
static M5Canvas cv(&M5.Display);
#endif
#define RGB(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))
static const uint16_t C_BG = RGB(24, 24, 24), C_PAN = RGB(40, 40, 40), C_PAN2 = RGB(56, 56, 56), C_CHALK = RGB(238, 236, 230), C_DIM = RGB(150, 149, 145), C_LINE = RGB(84, 84, 86),
  C_YEL = RGB(255, 210, 40), C_GRN = RGB(60, 200, 90), C_RED = RGB(235, 64, 52), C_BLU = RGB(60, 140, 255), C_BLACK = RGB(4, 4, 4);
static const uint16_t STK[7] = {RGB(244, 240, 238), RGB(226, 24, 28), RGB(38, 178, 62), RGB(255, 210, 36), RGB(255, 132, 26), RGB(30, 118, 236), RGB(70, 70, 72)};
static const uint16_t STKH[7] = {RGB(255, 255, 255), RGB(255, 110, 100), RGB(130, 232, 130), RGB(255, 238, 140), RGB(255, 186, 110), RGB(120, 180, 255), RGB(92, 92, 94)};
static lgfx::VLWfont fS, fM, fB, fA, fT; static lgfx::PointerWrapper wS, wM, wB, wA, wT;
static void fontsBegin() { wS.set(vlwS, sizeof vlwS); fS.loadFont(&wS); wM.set(vlwM, sizeof vlwM); fM.loadFont(&wM); wB.set(vlwB, sizeof vlwB); fB.loadFont(&wB); wA.set(vlwA, sizeof vlwA); fA.loadFont(&wA); wT.set(vlwT, sizeof vlwT); fT.loadFont(&wT); }
typedef lgfx::VLWfont Fnt;
static int txtW(const char *s, Fnt &f) { cv.setFont(&f); return cv.textWidth(s); }
static void txt(const char *s, int x, int y, Fnt &f, uint16_t c, textdatum_t d = textdatum_t::top_left) { cv.setFont(&f); cv.setTextDatum(d); cv.setTextColor(c); cv.drawString(s, x, y); }
static void txt(const std::string &s, int x, int y, Fnt &f, uint16_t c, textdatum_t d = textdatum_t::top_left) { txt(s.c_str(), x, y, f, c, d); }
// testo a capo; torna la y dopo l'ultima riga (draw = false: misura soltanto)
static int wrap(const char *s, int x, int y, int w, Fnt &f, uint16_t c, int lh, bool draw = true) {
  std::string line, word; const char *p = s;
  auto flush = [&]() { if (draw && !line.empty()) txt(line, x, y, f, c); y += lh; line.clear(); };
  for (;; p++) {
    if (*p && *p != ' ' && *p != '\n') { word += *p; continue; }
    std::string t = line.empty() ? word : line + " " + word;
    if (!line.empty() && txtW(t.c_str(), f) > w) { flush(); line = word; } else line = t;
    word.clear(); if (*p == '\n') flush(); if (!*p) break;
  }
  if (!line.empty()) flush();
  return y;
}

// --- geometria: posizione e normale di ogni adesivo
struct V3 { float x, y, z; };
static const V3 AX[6] = {{0, 1, 0}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0}, {-1, 0, 0}, {0, 0, -1}};
static V3 stkPos(int i) { int f = i / 9; float r = i % 9 / 3 - 1, c = i % 3 - 1; switch (f) { case FU: return {c, 1, r}; case FR: return {1, -r, -c}; case FF: return {c, -r, 1}; case FD: return {c, -1, -r}; case FL: return {-1, -r, c}; default: return {-c, -r, -1}; } }
struct M3 { float m[9]; V3 operator*(const V3 &v) const { return {m[0] * v.x + m[1] * v.y + m[2] * v.z, m[3] * v.x + m[4] * v.y + m[5] * v.z, m[6] * v.x + m[7] * v.y + m[8] * v.z}; } };
static M3 mul(const M3 &a, const M3 &b) { M3 r; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r.m[i * 3 + j] = a.m[i * 3] * b.m[j] + a.m[i * 3 + 1] * b.m[3 + j] + a.m[i * 3 + 2] * b.m[6 + j]; return r; }
static M3 rotAx(V3 a, float t) { float c = cosf(t), s = sinf(t), k = 1 - c; return {{c + a.x * a.x * k, a.x * a.y * k - a.z * s, a.x * a.z * k + a.y * s, a.y * a.x * k + a.z * s, c + a.y * a.y * k, a.y * a.z * k - a.x * s, a.z * a.x * k - a.y * s, a.z * a.y * k + a.x * s, c + a.z * a.z * k}}; }
static M3 oriMat(const Ori &o) {                                // dal cubo vero a come lo si tiene
  M3 r = {{0}}; for (int p = 0; p < 3; p++) { V3 a = AX[o.f[p]], h = AX[p]; float A[3] = {a.x, a.y, a.z}, H[3] = {h.x, h.y, h.z}; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r.m[i * 3 + j] += H[i] * A[j]; } return r;
}
struct Quat { float x = 0, y = 0, z = 0, w = 1; };
static M3 quatMat(const Quat &q) { float x = q.x, y = q.y, z = q.z, w = q.w; return {{1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w), 2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w), 2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)}}; }
static Quat matQuat(const M3 &a) { const float *m = a.m; Quat q; float t = m[0] + m[4] + m[8]; if (t > 0) { float s = sqrtf(t + 1) * 2; q = {(m[7] - m[5]) / s, (m[2] - m[6]) / s, (m[3] - m[1]) / s, s / 4}; } else if (m[0] > m[4] && m[0] > m[8]) { float s = sqrtf(1 + m[0] - m[4] - m[8]) * 2; q = {s / 4, (m[1] + m[3]) / s, (m[2] + m[6]) / s, (m[7] - m[5]) / s}; } else if (m[4] > m[8]) { float s = sqrtf(1 + m[4] - m[0] - m[8]) * 2; q = {(m[1] + m[3]) / s, s / 4, (m[5] + m[7]) / s, (m[2] - m[6]) / s}; } else { float s = sqrtf(1 + m[8] - m[0] - m[4]) * 2; q = {(m[2] + m[6]) / s, (m[5] + m[7]) / s, s / 4, (m[3] - m[1]) / s}; } return q; }
static Quat qMul(const Quat &a, const Quat &b) { return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z}; }
static Quat qNorm(Quat q) { float n = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w); if (n < 1e-6f) return Quat(); return {q.x / n, q.y / n, q.z / n, q.w / n}; }
static Quat qLerp(const Quat &a, Quat b, float t) { if (a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0) b = {-b.x, -b.y, -b.z, -b.w}; return qNorm({a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t}); }

// --- poligoni convessi con i bordi morbidi, scritti direttamente nella memoria dello schermo virtuale
struct Pt { float x, y; };
static int clX0 = 0, clY0 = 0, clX1 = 0, clY1 = 0;              // riquadro in cui si puo' disegnare
static inline uint16_t mix565(uint16_t d, uint16_t s, int a) {  // a: 0..32
  uint32_t D = (d | (uint32_t)d << 16) & 0x07E0F81F, S = (s | (uint32_t)s << 16) & 0x07E0F81F; D = (D + (((S - D) * a) >> 5)) & 0x07E0F81F; return D | D >> 16;
}
static inline void hfill(uint16_t *p, int n, uint16_t cs) {     // riempie a coppie di pixel
  if (n > 0 && ((uintptr_t)p & 2)) { *p++ = cs; n--; } uint32_t c2 = cs | (uint32_t)cs << 16, *q = (uint32_t *)p; for (; n >= 8; n -= 8, q += 4) { q[0] = c2; q[1] = c2; q[2] = c2; q[3] = c2; } for (; n >= 2; n -= 2) *q++ = c2; if (n) *(uint16_t *)q = cs;
}
static void aaPoly(const Pt *p, int n, uint16_t c) {            // ogni lato si percorre una volta sola, su 4 righe sottili per ogni riga di schermo
  static float L[1284 * 4], R[1284 * 4]; uint16_t *buf = (uint16_t *)cv.getBuffer(); const int W = cv.width(); if (!buf || n < 3) return;
  float y0 = 1e9f, y1 = -1e9f; for (int i = 0; i < n; i++) { if (p[i].y < y0) y0 = p[i].y; if (p[i].y > y1) y1 = p[i].y; }
  int a = (int)floorf(y0), b = (int)ceilf(y1); if (a < clY0) a = clY0; if (b > clY1) b = clY1; if (a >= b) return; const int m = (b - a) * 4;
  for (int i = 0; i < m; i++) { L[i] = 1e9f; R[i] = -1e9f; }
  for (int i = 0; i < n; i++) { Pt u = p[i], v = p[i + 1 == n ? 0 : i + 1]; if (u.y == v.y) continue; if (u.y > v.y) { Pt t = u; u = v; v = t; }
    int s0 = (int)ceilf((u.y - a) * 4 - .5f), s1 = (int)ceilf((v.y - a) * 4 - .5f); if (s0 < 0) s0 = 0; if (s1 > m) s1 = m; float k = (v.x - u.x) / (v.y - u.y), x = u.x + (a + (s0 + .5f) * .25f - u.y) * k; k *= .25f;
    for (int s = s0; s < s1; s++, x += k) { if (x < L[s]) L[s] = x; if (x > R[s]) R[s] = x; } }
  const uint16_t cs = __builtin_bswap16(c);
  for (int y = a; y < b; y++) {
    const float *l = L + (y - a) * 4, *r = R + (y - a) * 4; float ml = 1e9f, Ml = -1e9f, mr = 1e9f, Mr = -1e9f; int k = 0;
    for (int s = 0; s < 4; s++) if (r[s] > l[s]) { k++; if (l[s] < ml) ml = l[s]; if (l[s] > Ml) Ml = l[s]; if (r[s] < mr) mr = r[s]; if (r[s] > Mr) Mr = r[s]; }
    if (!k) continue;
    int xa = (int)floorf(ml), xb = (int)ceilf(Mr), fa = (int)ceilf(Ml), fb = (int)floorf(mr); if (xa < clX0) xa = clX0; if (xb > clX1) xb = clX1; if (fa < xa) fa = xa; if (fb > xb) fb = xb; if (k < 4 || fb < fa) fa = fb = xb; uint16_t *row = buf + y * W;
    auto edge = [&](int x, int e) { for (; x < e; x++) { float v = 0; for (int s = 0; s < 4; s++) { float q = l[s] > x ? l[s] : (float)x, z = r[s] < x + 1 ? r[s] : (float)(x + 1); if (z > q) v += z - q; } int al = (int)(v * 8 + .5f); if (al >= 32) row[x] = cs; else if (al > 0) row[x] = __builtin_bswap16(mix565(__builtin_bswap16(row[x]), c, al)); } };
    edge(xa, fa); hfill(row + fa, fb - fa, cs); edge(fb, xb);
  }
}
static int roundQ(const Pt *q, float r, Pt *o) {                // quadrilatero con gli angoli arrotondati
  int n = 0; for (int i = 0; i < 4; i++) { Pt a = q[(i + 3) & 3], b = q[i], c = q[(i + 1) & 3], u = {b.x + (a.x - b.x) * r, b.y + (a.y - b.y) * r}, v = {b.x + (c.x - b.x) * r, b.y + (c.y - b.y) * r};
    for (int k = 0; k <= 4; k++) { float t = k / 4.0f, s = 1 - t; o[n++] = {s * s * u.x + 2 * t * s * b.x + t * t * v.x, s * s * u.y + 2 * t * s * b.y + t * t * v.y}; } } return n;
}
static void stroke(const Pt *p, int n, float w0, float w1, uint16_t c) {      // linea spessa che cambia larghezza da w0 a w1
  for (int i = 0; i + 1 < n; i++) { float t0 = (float)i / (n - 1), t1 = (float)(i + 1) / (n - 1), a = (w0 + (w1 - w0) * t0) / 2, b = (w0 + (w1 - w0) * t1) / 2, dx = p[i + 1].x - p[i].x, dy = p[i + 1].y - p[i].y, l = sqrtf(dx * dx + dy * dy); if (l < .01f) continue; dx /= l; dy /= l;
    float e = .6f; Pt q[4] = {{p[i].x - dy * a - dx * e, p[i].y + dx * a - dy * e}, {p[i + 1].x - dy * b + dx * e, p[i + 1].y + dx * b + dy * e}, {p[i + 1].x + dy * b + dx * e, p[i + 1].y - dx * b + dy * e}, {p[i].x + dy * a - dx * e, p[i].y - dx * a - dy * e}}; aaPoly(q, 4, c); }
}
static const uint16_t STKD[7] = {RGB(206, 198, 198), RGB(158, 10, 16), RGB(20, 124, 42), RGB(224, 160, 8), RGB(206, 92, 12), RGB(16, 78, 176), RGB(50, 50, 52)};
static V3 vcross(V3 p, V3 q) { return {p.y * q.z - p.z * q.y, p.z * q.x - p.x * q.z, p.x * q.y - p.y * q.x}; }
static float vdot(V3 p, V3 q) { return p.x * q.x + p.y * q.y + p.z * q.z; }
static const float CAM = 9.0f;
static Pt project(V3 v, int cx, int cy, float sz) { float k = sz * CAM / 4.75f / (CAM - v.z); return {cx + v.x * k, cy - v.y * k}; }
// R: dal cubo a chi guarda (z verso di noi); lf/ang: faccia che sta girando e di quanto
static void drawCube(const Cube &c, int cx, int cy, float sz, const M3 &R, int lf = -1, float ang = 0, const uint8_t *paint = nullptr, bool lite = false) {
  uint8_t f[54]; if (paint) memcpy(f, paint, 54); else toFacelets(c, f);
  V3 a = lf >= 0 ? AX[lf] : AX[0]; M3 T = lf >= 0 ? mul(R, rotAx(a, -ang)) : R; V3 av = R * a; const float B = 1.53f;
  auto corners = [&](const M3 &Q, V3 o, V3 u, V3 v, float h, float hv, Pt *P) { static const int8_t S[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}; for (int i = 0; i < 4; i++) { float x = S[i][0] * h, y = S[i][1] * hv; P[i] = project(Q * V3{o.x + u.x * x + v.x * y, o.y + u.y * x + v.y * y, o.z + u.z * x + v.z * y}, cx, cy, sz); } return (P[1].x - P[0].x) * (P[2].y - P[0].y) - (P[1].y - P[0].y) * (P[2].x - P[0].x) < 0; };
  auto slab = [&](const M3 &Q, float lo, float hi) {            // fetta di cubo fra due piani lungo l'asse "a"
    for (int k = 0; k < 6; k++) { V3 n = AX[k]; float dn = vdot(n, a); Pt P[4]; bool vis;
      if (fabsf(dn) > .5f) { float t = dn > 0 ? hi : lo; V3 u = AX[(k + 1) % 6]; vis = corners(Q, {a.x * t, a.y * t, a.z * t}, u, vcross(n, u), B, B, P); }
      else { V3 ot = vcross(n, a); float m = (lo + hi) / 2, h = (hi - lo) / 2; vis = corners(Q, {n.x * B + a.x * m, n.y * B + a.y * m, n.z * B + a.z * m}, ot, a, B, h, P); }
      if (!vis) continue; aaPoly(P, 4, C_BLACK); Pt E[5] = {P[0], P[1], P[2], P[3], P[0]}; stroke(E, 5, sz / 62, sz / 62, C_BLACK); }                 // contorno spesso, come disegnato a pennarello
    for (int i = 0; i < 54; i++) { V3 p = stkPos(i), n = AX[i / 9]; float t = vdot(p, a); if (fabsf(vdot(n, a)) < .5f ? (t < lo || t > hi) : (vdot(n, a) > 0 ? hi < 1.4f : lo > -1.4f)) continue;
      V3 u = AX[(i / 9 + 1) % 6], v = vcross(n, u), o = {p.x + n.x * .535f, p.y + n.y * .535f, p.z + n.z * .535f}; Pt P[4], O[24]; if (!corners(Q, o, u, v, .425f, .425f, P)) continue;
      int tl = 0; float bs = 1e9f; for (int k = 0; k < 4; k++) { float s = P[k].x * .55f + P[k].y; if (s < bs) { bs = s; tl = k; } } Pt q[4]; bool cw = (P[(tl + 1) & 3].x > P[(tl + 3) & 3].x); for (int k = 0; k < 4; k++) q[k] = P[cw ? (tl + k) & 3 : (tl + 4 - k) & 3];      // q: alto-sinistra, poi in senso orario sullo schermo
      int s = f[i]; aaPoly(O, roundQ(q, .16f, O), STKD[s]);
      Pt m[4]; for (int k = 0; k < 4; k++) m[k] = {q[k].x + (q[0].x - q[k].x) * .075f, q[k].y + (q[0].y - q[k].y) * .075f}; aaPoly(O, roundQ(m, .16f, O), STK[s]);                 // colore pieno, con l'ombra che resta in basso a destra
      auto in = [&](float x, float y) { Pt A = {m[0].x + (m[1].x - m[0].x) * x, m[0].y + (m[1].y - m[0].y) * x}, Z = {m[3].x + (m[2].x - m[3].x) * x, m[3].y + (m[2].y - m[3].y) * x}; return Pt{A.x + (Z.x - A.x) * y, A.y + (Z.y - A.y) * y}; };
      if (lite) continue; Pt g[7] = {in(.36f, .13f), in(.76f, .13f), in(.84f, .15f), in(.87f, .22f), in(.87f, .30f), in(.87f, .42f), in(.87f, .52f)}; float w = sz / 120; stroke(g, 7, w, w, STKH[s]); }      // riflesso ad angolo
  };
  if (lf < 0 || fabsf(ang) < .001f) { slab(R, -B, B); return; }
  if (av.z * CAM > .5f) { slab(R, -B, .5f); slab(T, .5f, B); } else { slab(T, .5f, B); slab(R, -B, .5f); }
}
// freccia bianca che gira attorno allo strato da muovere. q: quarti di giro (-1, 1, 2); ph: 0..1, avanza un poco insieme alla faccia
static void drawArrow(int cx, int cy, float sz, const M3 &R, int lf, int q, float ph) {
  V3 a = AX[lf], av = R * a, w = {0, 0, 1}; M3 I = {{R.m[0], R.m[3], R.m[6], R.m[1], R.m[4], R.m[7], R.m[2], R.m[5], R.m[8]}}; V3 e = I * w; float d = vdot(e, a); V3 x = {e.x - a.x * d, e.y - a.y * d, e.z - a.z * d}; float l = sqrtf(vdot(x, x)); if (l < .05f) x = AX[(lf + 1) % 6]; else x = {x.x / l, x.y / l, x.z / l}; V3 y = vcross(a, x); (void)av;
  const float rad = 2.38f, span = q == 2 ? 2.5f : 1.75f; float dir = q < 0 ? 1 : -1, off = dir * (ph - .5f) * .35f; const int N = 26; Pt P[N + 1];      // visto da fuori, orario = angolo che cala
  auto at = [&](float t, float r, float h) { float an = dir * (t - .5f) * span + off, c = cosf(an) * r, s = sinf(an) * r; return project(R * V3{x.x * c + y.x * s + a.x * h, x.y * c + y.y * s + a.y * h, x.z * c + y.z * s + a.z * h}, cx, cy, sz); };
  float W = sz / 38, o = sz / 80, hl = sz / 11.5f, hw = sz / 15; for (int i = 0; i <= N; i++) P[i] = at((float)i / N, rad, 1);
  // la punta si disegna sullo schermo, sempre della stessa misura: si legge anche se l'arco e' visto di taglio
  auto back = [&](Pt t, float len, int &i) { for (; i > 0; i--) { float dx = t.x - P[i].x, dy = t.y - P[i].y; if (dx * dx + dy * dy >= len * len) break; } return P[i]; };
  int i1 = N, i2; Pt t1 = P[N], b1 = back(t1, hl, i1); i2 = i1; Pt t2 = b1, b2 = q == 2 ? back(t2, hl, i2) : b1; int n = (q == 2 ? i2 : i1) + 1;
  auto head = [&](Pt t, Pt k, float g, uint16_t c) { float dx = t.x - k.x, dy = t.y - k.y, L = sqrtf(dx * dx + dy * dy); if (L < .1f) return; dx /= L; dy /= L; Pt h[3] = {{t.x + dx * g * 2.4f, t.y + dy * g * 2.4f}, {t.x - dx * (hl + g) - dy * (hw + g * 1.7f), t.y - dy * (hl + g) + dx * (hw + g * 1.7f)}, {t.x - dx * (hl + g) + dy * (hw + g * 1.7f), t.y - dy * (hl + g) - dx * (hw + g * 1.7f)}}; aaPoly(h, 3, c); };
  stroke(P, n, W * .3f + o * 2, W + o * 2, C_BLACK); head(t1, b1, o, C_BLACK); if (q == 2) head(t2, b2, o, C_BLACK);
  stroke(P, n, W * .3f, W, C_CHALK); if (q == 2) head(t2, b2, 0, C_CHALK); head(t1, b1, 0, C_CHALK);
}
// adesivi come li vede chi tiene il cubo con questa impugnatura
static void heldFacelets(const Cube &c, const Ori &h, uint8_t *out) {
  uint8_t f[54]; toFacelets(c, f); M3 m = oriMat(h);
  for (int i = 0; i < 54; i++) { V3 p = m * stkPos(i), n = m * AX[i / 9]; for (int j = 0; j < 54; j++) { V3 q = stkPos(j), k = AX[j / 9]; if (fabsf(p.x - q.x) + fabsf(p.y - q.y) + fabsf(p.z - q.z) + fabsf(n.x - k.x) + fabsf(n.y - k.y) + fabsf(n.z - k.z) < .1f) { out[j] = f[i]; break; } } }
}
static void drawTop(const Cube &c, int x, int y, int s, bool oll) {      // strato giallo visto dall'alto, con i bordi laterali
  uint8_t f[54]; heldFacelets(c, guideHold(0), f); int u = s / 4, g = s > 150 ? 4 : 2, b = u / 3; int x0 = x + (s - 3 * u) / 2, y0 = y + (s - 3 * u) / 2;
  auto col = [&](int i) { return oll && f[i] != GY ? STK[6] : STK[f[i]]; };
  cv.fillRoundRect(x0 - g, y0 - g, 3 * u + 2 * g, 3 * u + 2 * g, 4, C_BLACK);
  for (int i = 0; i < 9; i++) cv.fillRoundRect(x0 + i % 3 * u + g / 2, y0 + i / 3 * u + g / 2, u - g, u - g, 4, col(i));
  for (int i = 0; i < 3; i++) { if (oll && f[FB * 9 + 2 - i] != GY) {} else cv.fillRoundRect(x0 + i * u + g, y0 - b - g * 2, u - 2 * g, b, 2, col(FB * 9 + 2 - i)); if (oll && f[FF * 9 + i] != GY) {} else cv.fillRoundRect(x0 + i * u + g, y0 + 3 * u + g * 2, u - 2 * g, b, 2, col(FF * 9 + i));
    if (oll && f[FL * 9 + i] != GY) {} else cv.fillRoundRect(x0 - b - g * 2, y0 + i * u + g, b, u - 2 * g, 2, col(FL * 9 + i)); if (oll && f[FR * 9 + 2 - i] != GY) {} else cv.fillRoundRect(x0 + 3 * u + g * 2, y0 + i * u + g, b, u - 2 * g, 2, col(FR * 9 + 2 - i)); }
}
