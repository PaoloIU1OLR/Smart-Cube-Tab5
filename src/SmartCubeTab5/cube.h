// ============================================================================
//  cube.h  -  SmartCube Tab5  -  IU1OLR
//  Il cubo: pezzi, mosse, adesivi, impugnatura e formule. C++ puro, senza
//  schermo ne' Bluetooth: lo stesso file gira anche nelle prove sul PC.
//  Facce: U R F D L B = 0..5   (bianco rosso verde giallo arancio blu)
// ============================================================================
#pragma once
#include <stdint.h>
#include <string.h>
#include <vector>

enum { FU, FR, FF, FD, FL, FB };
static const char FCH[] = "URFDLB";

struct Cube {
  uint8_t cp[8] = {0, 1, 2, 3, 4, 5, 6, 7}, co[8] = {0};
  uint8_t ep[12] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, eo[12] = {0};
  bool operator==(const Cube &o) const { return !memcmp(this, &o, sizeof(Cube)); }
  bool operator!=(const Cube &o) const { return !(*this == o); }
};
static const Cube SOLVED;

static const Cube MOVE_Q[6] = {
  {{3, 0, 1, 2, 4, 5, 6, 7}, {0}, {3, 0, 1, 2, 4, 5, 6, 7, 8, 9, 10, 11}, {0}},
  {{4, 1, 2, 0, 7, 5, 6, 3}, {2, 0, 0, 1, 1, 0, 0, 2}, {8, 1, 2, 3, 11, 5, 6, 7, 4, 9, 10, 0}, {0}},
  {{1, 5, 2, 3, 0, 4, 6, 7}, {1, 2, 0, 0, 2, 1, 0, 0}, {0, 9, 2, 3, 4, 8, 6, 7, 1, 5, 10, 11}, {0, 1, 0, 0, 0, 1, 0, 0, 1, 1, 0, 0}},
  {{0, 1, 2, 3, 5, 6, 7, 4}, {0}, {0, 1, 2, 3, 5, 6, 7, 4, 8, 9, 10, 11}, {0}},
  {{0, 2, 6, 3, 4, 1, 5, 7}, {0, 1, 2, 0, 0, 2, 1, 0}, {0, 1, 10, 3, 4, 5, 9, 7, 8, 2, 6, 11}, {0}},
  {{0, 1, 3, 7, 4, 5, 2, 6}, {0, 0, 1, 2, 0, 0, 2, 1}, {0, 1, 2, 11, 4, 5, 6, 10, 8, 9, 3, 7}, {0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 1}}};

static Cube cubeMul(const Cube &a, const Cube &b) {            // prima a, poi b
  Cube r;
  for (int i = 0; i < 8; i++) { r.cp[i] = a.cp[b.cp[i]]; r.co[i] = (a.co[b.cp[i]] + b.co[i]) % 3; }
  for (int i = 0; i < 12; i++) { r.ep[i] = a.ep[b.ep[i]]; r.eo[i] = (a.eo[b.ep[i]] + b.eo[i]) & 1; }
  return r;
}
static Cube cubeInv(const Cube &a) {
  Cube r;
  for (int i = 0; i < 8; i++) { r.cp[a.cp[i]] = i; r.co[a.cp[i]] = (3 - a.co[i]) % 3; }
  for (int i = 0; i < 12; i++) { r.ep[a.ep[i]] = i; r.eo[a.ep[i]] = a.eo[i]; }
  return r;
}
// p = quarti di giro in senso orario (1, 2, 3 = antiorario)
static void turn(Cube &c, int f, int p) { for (p &= 3; p; p--) c = cubeMul(c, MOVE_Q[f]); }
static bool cubeValid(const Cube &c) {
  int m = 0, s = 0, o = 0;
  for (int i = 0; i < 8; i++) { if (c.cp[i] > 7 || c.co[i] > 2) return false; m |= 1 << c.cp[i]; s += c.co[i]; }
  if (m != 0xFF || s % 3) return false;
  m = 0;
  for (int i = 0; i < 12; i++) { if (c.ep[i] > 11 || c.eo[i] > 1) return false; m |= 1 << c.ep[i]; o += c.eo[i]; }
  if (m != 0xFFF || (o & 1)) return false;
  int inv = 0;
  for (int i = 0; i < 8; i++) for (int j = i + 1; j < 8; j++) inv += c.cp[i] > c.cp[j];
  for (int i = 0; i < 12; i++) for (int j = i + 1; j < 12; j++) inv += c.ep[i] > c.ep[j];
  return !(inv & 1);
}

// --- adesivi: 9 per faccia nell'ordine U R F D L B, valore = faccia del colore
static const uint8_t CF[8][3] = {{8, 9, 20}, {6, 18, 38}, {0, 36, 47}, {2, 45, 11}, {29, 26, 15}, {27, 44, 24}, {33, 53, 42}, {35, 17, 51}};
static const uint8_t EF[12][2] = {{5, 10}, {7, 19}, {3, 37}, {1, 46}, {32, 16}, {28, 25}, {30, 43}, {34, 52}, {23, 12}, {21, 41}, {50, 39}, {48, 14}};
static void toFacelets(const Cube &c, uint8_t *f) {
  for (int i = 0; i < 6; i++) f[i * 9 + 4] = i;
  for (int i = 0; i < 8; i++) for (int p = 0; p < 3; p++) f[CF[i][(p + c.co[i]) % 3]] = CF[c.cp[i]][p] / 9;
  for (int i = 0; i < 12; i++) for (int p = 0; p < 2; p++) f[EF[i][(p + c.eo[i]) & 1]] = EF[c.ep[i]][p] / 9;
}
static bool fromFacelets(const uint8_t *f, Cube &c) {
  for (int i = 0; i < 8; i++) {
    bool ok = false;
    for (int j = 0; j < 8 && !ok; j++) for (int o = 0; o < 3 && !ok; o++) {
      ok = true; for (int p = 0; p < 3; p++) if (f[CF[i][(p + o) % 3]] != CF[j][p] / 9) ok = false;
      if (ok) { c.cp[i] = j; c.co[i] = o; }
    }
    if (!ok) return false;
  }
  for (int i = 0; i < 12; i++) {
    bool ok = false;
    for (int j = 0; j < 12 && !ok; j++) for (int o = 0; o < 2 && !ok; o++) {
      ok = f[EF[i][o]] == EF[j][0] / 9 && f[EF[i][o ^ 1]] == EF[j][1] / 9;
      if (ok) { c.ep[i] = j; c.eo[i] = o; }
    }
    if (!ok) return false;
  }
  return cubeValid(c);
}

// --- impugnatura: f[posizione] = faccia vera che sta in quella posizione
struct Ori {
  uint8_t f[6] = {0, 1, 2, 3, 4, 5};
  bool operator==(const Ori &o) const { return !memcmp(f, o.f, 6); }
};
static void oriRot(Ori &o, char ax, int p) {
  for (p &= 3; p; p--) {
    Ori n = o;
    if (ax == 'x') { n.f[FU] = o.f[FF]; n.f[FB] = o.f[FU]; n.f[FD] = o.f[FB]; n.f[FF] = o.f[FD]; }
    if (ax == 'y') { n.f[FL] = o.f[FF]; n.f[FB] = o.f[FL]; n.f[FR] = o.f[FB]; n.f[FF] = o.f[FR]; }
    if (ax == 'z') { n.f[FR] = o.f[FU]; n.f[FD] = o.f[FR]; n.f[FL] = o.f[FD]; n.f[FU] = o.f[FL]; }
    o = n;
  }
}
static Ori oriUF(int up, int front) {                          // con questa faccia sopra e questa davanti
  static const char *seq[] = {"", "x", "xx", "xxx", "z", "zzz"};
  for (auto s : seq) for (int k = 0; k < 4; k++) { Ori o; for (const char *p = s; *p; p++) oriRot(o, *p, 1); oriRot(o, 'y', k); if (o.f[FU] == up && o.f[FF] == front) return o; }
  return Ori();
}

// --- formule: "R U R' U'", "r2", "M'", "x" ... Ogni passo e' una mossa scritta;
//     muove al massimo due facce vere e puo' cambiare l'impugnatura.
struct Tok { char s[4] = ""; uint8_t n = 0, f[2] = {0}, p[2] = {0}; };
static bool tokApply(const char *s, Ori &o, Tok &t) {          // s: una mossa sola
  t = Tok(); strncpy(t.s, s, 3);
  char c = s[0]; int i = 1, p = 1; bool w = false;
  if (s[i] == 'w') { w = true; i++; }
  if (s[i] == '2') { p = 2; i++; }
  if (s[i] == '\'') { p = (4 - p) & 3; i++; }
  if (c >= 'a' && c <= 'z' && strchr("urfdlb", c)) { w = true; c -= 32; }
  auto add = [&](int pos, int q) { t.f[t.n] = o.f[pos]; t.p[t.n++] = q & 3; };
  const char *q = strchr(FCH, c);
  if (q && !w) { add(q - FCH, p); return true; }
  if (q) {
    static const uint8_t opp[] = {FD, FL, FB, FU, FR, FF};
    add(opp[q - FCH], p);
    switch (c) { case 'R': oriRot(o, 'x', p); break; case 'L': oriRot(o, 'x', 4 - p); break; case 'U': oriRot(o, 'y', p); break;
                 case 'D': oriRot(o, 'y', 4 - p); break; case 'F': oriRot(o, 'z', p); break; case 'B': oriRot(o, 'z', 4 - p); break; }
    return true;
  }
  if (c == 'M') { add(FR, p); add(FL, 4 - p); oriRot(o, 'x', 4 - p); return true; }
  if (c == 'E') { add(FU, p); add(FD, 4 - p); oriRot(o, 'y', 4 - p); return true; }
  if (c == 'S') { add(FF, 4 - p); add(FB, p); oriRot(o, 'z', p); return true; }
  if (c == 'x' || c == 'y' || c == 'z') { oriRot(o, c, p); return true; }
  return false;
}
struct Step { Tok t; Cube c; Ori o; };                          // c, o = come si e' dopo il passo
typedef std::vector<Step> Track;
static bool trackAdd(Track &tr, Cube &c, Ori &o, const char *alg) {
  char b[5]; const char *p = alg;
  while (*p) {
    if (*p == ' ' || *p == '(' || *p == ')') { p++; continue; }
    int n = 0; while (*p && *p != ' ' && *p != ')' && *p != '(' && n < 4) b[n++] = *p++;
    b[n] = 0; Step s; if (!tokApply(b, o, s.t)) return false;
    for (int i = 0; i < s.t.n; i++) turn(c, s.t.f[i], s.t.p[i]);
    s.c = c; s.o = o; tr.push_back(s);
  }
  return true;
}
static void algApply(Cube &c, Ori &o, const char *alg) {       // come sopra senza tenere i passi
  char b[5]; const char *p = alg; Tok t;
  while (*p) {
    if (*p == ' ' || *p == '(' || *p == ')') { p++; continue; }
    int n = 0; while (*p && *p != ' ' && *p != ')' && *p != '(' && n < 4) b[n++] = *p++;
    b[n] = 0; tokApply(b, o, t); for (int i = 0; i < t.n; i++) turn(c, t.f[i], t.p[i]);
  }
}

// --- elenco di mosse di faccia, semplificato (serve per "torna indietro")
struct FMove { uint8_t f, p; };
static void devAdd(std::vector<FMove> &d, int f, int p) {
  int i = (int)d.size() - 1;
  if (i >= 0 && d[i].f != f && d[i].f % 3 == f % 3 && i > 0 && d[i - 1].f == f) i--;   // R L R = R2 L
  if (i >= 0 && d[i].f == f) { d[i].p = (d[i].p + p) & 3; if (!d[i].p) d.erase(d.begin() + i); return; }
  d.push_back({(uint8_t)f, (uint8_t)(p & 3)});
}
static int oriPos(const Ori &o, int face) { for (int i = 0; i < 6; i++) if (o.f[i] == face) return i; return 0; }
static void moveName(char *b, int pos, int p) { b[0] = FCH[pos]; b[1] = p == 2 ? '2' : p == 3 ? '\'' : 0; b[2] = 0; }

// --- a che punto e' il cubo, con la croce sulla faccia "d"
static bool edgeHome(const Cube &c, int i) { return c.ep[i] == i && !c.eo[i]; }
static bool cornHome(const Cube &c, int i) { return c.cp[i] == i && !c.co[i]; }
static bool edgeHas(int i, int f) { return EF[i][0] / 9 == f || EF[i][1] / 9 == f; }
static bool cornHas(int i, int f) { return CF[i][0] / 9 == f || CF[i][1] / 9 == f || CF[i][2] / 9 == f; }
static bool crossDone(const Cube &c, int d) { for (int i = 0; i < 12; i++) if (edgeHas(i, d) && !edgeHome(c, i)) return false; return true; }
static bool f2lDone(const Cube &c, int d) {
  int u = (d + 3) % 6;
  for (int i = 0; i < 12; i++) if (!edgeHas(i, u) && !edgeHome(c, i)) return false;
  for (int i = 0; i < 8; i++) if (!cornHas(i, u) && !cornHome(c, i)) return false;
  return true;
}
static bool faceDone(const Cube &c, int u) { uint8_t f[54]; toFacelets(c, f); for (int i = 0; i < 9; i++) if (f[u * 9 + i] != u) return false; return true; }
static bool ollDone(const Cube &c, int d) { return f2lDone(c, d) && faceDone(c, (d + 3) % 6); }
