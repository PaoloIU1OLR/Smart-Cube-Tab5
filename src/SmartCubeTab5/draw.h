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

static void quad(const float *px, const float *py, uint16_t c) { cv.fillTriangle(px[0], py[0], px[1], py[1], px[2], py[2], c); cv.fillTriangle(px[0], py[0], px[2], py[2], px[3], py[3], c); }
// R: dal cubo a chi guarda (z verso di noi); lf/ang: faccia che sta girando e di quanto; mark: maschera di adesivi da tenere accesi (altri spenti)
static void drawCube(const Cube &c, int cx, int cy, float sz, const M3 &R, int lf = -1, float ang = 0, const uint8_t *paint = nullptr) {
  uint8_t f[54]; if (paint) memcpy(f, paint, 54); else toFacelets(c, f);
  const float D = 9.0f, K = sz * D / 4.75f;
  auto prj = [&](V3 v, float &x, float &y) { float k = K / (D - v.z); x = cx + v.x * k; y = cy - v.y * k; };
  V3 a = lf >= 0 ? AX[lf] : AX[0]; M3 T = lf >= 0 ? mul(R, rotAx(a, -ang)) : R; V3 av = R * a;
  auto dot = [](V3 p, V3 q) { return p.x * q.x + p.y * q.y + p.z * q.z; };
  auto cross = [](V3 p, V3 q) { return V3{p.y * q.z - p.z * q.y, p.z * q.x - p.x * q.z, p.x * q.y - p.y * q.x}; };
  auto face = [&](const M3 &Q, V3 o, V3 n, V3 u, V3 v, float h, float hv, uint16_t col, bool shine, int s) {
    V3 q[4] = {{o.x - u.x * h - v.x * hv, o.y - u.y * h - v.y * hv, o.z - u.z * h - v.z * hv}, {o.x + u.x * h - v.x * hv, o.y + u.y * h - v.y * hv, o.z + u.z * h - v.z * hv}, {o.x + u.x * h + v.x * hv, o.y + u.y * h + v.y * hv, o.z + u.z * h + v.z * hv}, {o.x - u.x * h + v.x * hv, o.y - u.y * h + v.y * hv, o.z - u.z * h + v.z * hv}};
    float X[4], Y[4]; for (int i = 0; i < 4; i++) prj(Q * q[i], X[i], Y[i]);
    if ((X[1] - X[0]) * (Y[2] - Y[0]) - (Y[1] - Y[0]) * (X[2] - X[0]) >= 0) return;            // di spalle
    quad(X, Y, col);
    if (shine) { auto L = [&](int i, int j, float t) { return X[i] + (X[j] - X[i]) * t; }; auto M = [&](int i, int j, float t) { return Y[i] + (Y[j] - Y[i]) * t; };      // riflesso da disegno a mano
      float x1 = L(3, 2, .16f) + (X[0] - X[3]) * .15f, y1 = M(3, 2, .16f) + (Y[0] - Y[3]) * .15f, x2 = L(3, 2, .62f) + (X[0] - X[3]) * .15f, y2 = M(3, 2, .62f) + (Y[0] - Y[3]) * .15f; cv.drawWideLine(x1, y1, x2, y2, sz / 150, STKH[s]); }
  };
  const float B = 1.5f;
  auto slab = [&](const M3 &Q, float lo, float hi) {            // fetta di cubo fra due piani lungo l'asse "a"
    for (int k = 0; k < 6; k++) { V3 n = AX[k]; float dn = dot(n, a); V3 u = AX[(k + 1) % 6], v = cross(n, u);
      if (fabsf(dn) > .5f) { float t = dn > 0 ? hi : lo; face(Q, {a.x * t, a.y * t, a.z * t}, n, u, v, B, B, C_BLACK, false, 0); }
      else { V3 al = a, ot = cross(n, al); float m = (lo + hi) / 2, h = (hi - lo) / 2; face(Q, {n.x * B + a.x * m, n.y * B + a.y * m, n.z * B + a.z * m}, n, ot, al, B, h, C_BLACK, false, 0); } }
    for (int i = 0; i < 54; i++) { V3 p = stkPos(i), n = AX[i / 9]; float t = dot(p, a); if (fabsf(dot(n, a)) < .5f ? (t < lo || t > hi) : (dot(n, a) > 0 ? hi < 1.4f : lo > -1.4f)) continue;
      V3 u = AX[(i / 9 + 1) % 6], v = cross(n, u); V3 o = {p.x + n.x * .505f, p.y + n.y * .505f, p.z + n.z * .505f}; if (cross(n, u).y < -.5f || (i / 9 == FU && v.z > 0)) { v = {-v.x, -v.y, -v.z}; u = {-u.x, -u.y, -u.z}; }
      face(Q, o, n, u, v, .43f, .43f, STK[f[i]], true, f[i]); }
  };
  if (lf < 0 || fabsf(ang) < .001f) { slab(R, -B, B); return; }
  if (av.z * (D) - 0 > 0.5f * 1.0f) { slab(R, -B, .5f); slab(T, .5f, B); } else { slab(T, .5f, B); slab(R, -B, .5f); }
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
