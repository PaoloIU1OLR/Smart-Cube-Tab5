// ============================================================================
//  solver.h  -  SmartCube Tab5  -  IU1OLR
//  Metodo in due fasi (Kociemba): trova una strada corta, di solito 19-22
//  mosse, fra due stati qualsiasi. Serve per mescolare con uno stato davvero
//  casuale partendo dal cubo com'e', anche se non e' risolto.
//  Tabelle in PSRAM (circa 7 MB), calcolate all'avvio in un task separato.
// ============================================================================
#pragma once
#include "cube.h"
#include <stdlib.h>
#ifndef SOLVER_ALLOC
#define SOLVER_ALLOC(n) malloc(n)
#endif
#ifndef SOLVER_YIELD
#define SOLVER_YIELD()
#endif
namespace TwoPhase {
static uint16_t *mTw, *mFl, *mSl, *mCp, *mE8; static uint8_t *mS4;
static uint8_t *pTS, *pFS, *pCS, *pES;
static volatile bool ready = false; static volatile int progress = 0;
static const uint8_t P2M[10] = {0, 1, 2, 9, 10, 11, 4, 7, 13, 16};               // U U2 U' D D2 D' R2 F2 L2 B2

static int permIdx(const uint8_t *a, int n) { int r = 0; for (int i = 0; i < n; i++) { int k = 0; for (int j = i + 1; j < n; j++) k += a[j] < a[i]; r = r * (n - i) + k; } return r; }
static void idxPerm(int r, uint8_t *a, int n) { for (int i = n - 1; i >= 0; i--) { a[i] = r % (n - i); r /= n - i; for (int j = i + 1; j < n; j++) if (a[j] >= a[i]) a[j]++; } }
static int getTw(const Cube &c) { int r = 0; for (int i = 0; i < 7; i++) r = r * 3 + c.co[i]; return r; }
static int getFl(const Cube &c) { int r = 0; for (int i = 0; i < 11; i++) r = r * 2 + c.eo[i]; return r; }
static int cnk(int n, int k) { if (n < k) return 0; int r = 1; for (int i = 0; i < k; i++) r = r * (n - i) / (i + 1); return r; }
static int getSl(const Cube &c) { int r = 0, k = 4; for (int i = 11; i >= 0; i--) if (c.ep[i] >= 8) r += cnk(i, k--); return 494 - r; }   // 0 = tutti e quattro in mezzo
static void setTw(Cube &c, int v) { int s = 0; for (int i = 6; i >= 0; i--) { c.co[i] = v % 3; s += c.co[i]; v /= 3; } c.co[7] = (3 - s % 3) % 3; }
static void setFl(Cube &c, int v) { int s = 0; for (int i = 10; i >= 0; i--) { c.eo[i] = v & 1; s += c.eo[i]; v >>= 1; } c.eo[11] = s & 1; }
static void setSl(Cube &c, int v) { v = 494 - v; int k = 4, a = 8, b = 0; for (int i = 11; i >= 0; i--) { if (k && v >= cnk(i, k)) { v -= cnk(i, k--); c.ep[i] = a++; } else c.ep[i] = b++; } }
static Cube MV[18];
static void bfs(uint8_t *p, int n1, int n2, const uint16_t *m1, const uint16_t *m2, const uint8_t *m2b, int nm) {
  int n = n1 * n2; memset(p, 255, n); p[0] = 0; int done = 1;
  for (int d = 0; done < n; d++) {
    int was = done;
    for (int i = 0; i < n; i++) {
      if (!(i & 0x3FFF)) SOLVER_YIELD();
      if (p[i] != d) continue;
      int a = i / n2, b = i % n2;
      for (int m = 0; m < nm; m++) { int j = m1[a * nm + m] * n2 + (m2 ? m2[b * nm + m] : m2b[b * nm + m]); if (p[j] == 255) { p[j] = d + 1; done++; } }
    }
    if (done == was) break;
  }
}
static bool init() {
  mTw = (uint16_t *)SOLVER_ALLOC(2187 * 18 * 2); mFl = (uint16_t *)SOLVER_ALLOC(2048 * 18 * 2); mSl = (uint16_t *)SOLVER_ALLOC(495 * 18 * 2);
  mCp = (uint16_t *)SOLVER_ALLOC(40320 * 10 * 2); mE8 = (uint16_t *)SOLVER_ALLOC(40320 * 10 * 2); mS4 = (uint8_t *)SOLVER_ALLOC(24 * 10);
  pTS = (uint8_t *)SOLVER_ALLOC(2187 * 495); pFS = (uint8_t *)SOLVER_ALLOC(2048 * 495); pCS = (uint8_t *)SOLVER_ALLOC(40320 * 24); pES = (uint8_t *)SOLVER_ALLOC(40320 * 24);
  if (!mTw || !mFl || !mSl || !mCp || !mE8 || !mS4 || !pTS || !pFS || !pCS || !pES) return false;
  for (int m = 0; m < 18; m++) { MV[m] = Cube(); turn(MV[m], m / 3, m % 3 + 1); }
  for (int i = 0; i < 2187; i++) { Cube c; setTw(c, i); for (int m = 0; m < 18; m++) mTw[i * 18 + m] = getTw(cubeMul(c, MV[m])); }
  SOLVER_YIELD();
  for (int i = 0; i < 2048; i++) { Cube c; setFl(c, i); for (int m = 0; m < 18; m++) mFl[i * 18 + m] = getFl(cubeMul(c, MV[m])); }
  SOLVER_YIELD();
  for (int i = 0; i < 495; i++) { Cube c; setSl(c, i); for (int m = 0; m < 18; m++) mSl[i * 18 + m] = getSl(cubeMul(c, MV[m])); }
  progress = 10;
  for (int i = 0; i < 40320; i++) {
    uint8_t a[8], b[8]; idxPerm(i, a, 8);
    for (int m = 0; m < 10; m++) {
      const Cube &q = MV[P2M[m]];
      for (int k = 0; k < 8; k++) b[k] = a[q.cp[k]]; mCp[i * 10 + m] = permIdx(b, 8);
      for (int k = 0; k < 8; k++) b[k] = a[q.ep[k]]; mE8[i * 10 + m] = permIdx(b, 8);
    }
    if (!(i & 1023)) { progress = 10 + i * 20 / 40320; SOLVER_YIELD(); }
  }
  for (int i = 0; i < 24; i++) { uint8_t a[4], b[4]; idxPerm(i, a, 4); for (int m = 0; m < 10; m++) { const Cube &q = MV[P2M[m]]; for (int k = 0; k < 4; k++) b[k] = a[q.ep[8 + k] - 8]; mS4[i * 10 + m] = permIdx(b, 4); } }
  progress = 30; bfs(pTS, 2187, 495, mTw, mSl, nullptr, 18);
  progress = 50; bfs(pFS, 2048, 495, mFl, mSl, nullptr, 18);
  progress = 70; bfs(pCS, 40320, 24, mCp, nullptr, mS4, 10);
  progress = 85; bfs(pES, 40320, 24, mE8, nullptr, mS4, 10);
  progress = 100; ready = true; return true;
}
static uint8_t sol[32]; static int solN; static uint32_t nodes, nodeMax; static Cube root;
static bool bad(int prev, int f) { return prev >= 0 && (prev == f || prev == f + 3); }        // niente R R, e L R sempre in un ordine solo
static bool ph2(int cp, int e8, int s4, int d, int left, int prev) {
  if (!left) return !cp && !e8 && !s4;
  for (int m = 0; m < 10; m++) {
    int f = P2M[m] / 3; if (bad(prev, f)) continue;
    int a = mCp[cp * 10 + m], b = mE8[e8 * 10 + m], s = mS4[s4 * 10 + m];
    if (pCS[a * 24 + s] >= left || pES[b * 24 + s] >= left) continue;
    sol[d] = P2M[m]; if (ph2(a, b, s, d + 1, left - 1, f)) return true;
  }
  return false;
}
static bool ph1(int tw, int fl, int sl, int d, int left, int maxLen, int prev) {
  if (!(++nodes & 0xFFF)) SOLVER_YIELD();
  if (!left) {
    Cube c = root; for (int i = 0; i < d; i++) c = cubeMul(c, MV[sol[i]]);
    int cp = permIdx(c.cp, 8), e8 = permIdx(c.ep, 8); uint8_t s[4]; for (int i = 0; i < 4; i++) s[i] = c.ep[8 + i] - 8; int s4 = permIdx(s, 4);
    int lo = pCS[cp * 24 + s4]; if (pES[e8 * 24 + s4] > lo) lo = pES[e8 * 24 + s4];
    int hi = maxLen - d; if (hi > 11) hi = 11;
    for (int n = lo; n <= hi; n++) if (ph2(cp, e8, s4, d, n, prev)) { solN = d + n; return true; }
    return false;
  }
  for (int m = 0; m < 18; m++) {
    int f = m / 3; if (bad(prev, f)) continue;
    int a = mTw[tw * 18 + m], b = mFl[fl * 18 + m], s = mSl[sl * 18 + m];
    if (pTS[a * 495 + s] >= left || pFS[b * 495 + s] >= left) continue;
    sol[d] = m; if (ph1(a, b, s, d + 1, left - 1, maxLen, f)) return true;
    if (nodes > nodeMax) return false;
  }
  return false;
}
// mosse che portano c al cubo risolto; -1 se non ci riesce
static int solve(const Cube &c, FMove *out, int want = 21) {
  if (!ready) return -1;
  if (c == SOLVED) return 0;
  root = c; int tw = getTw(c), fl = getFl(c), sl = getSl(c), lo = pTS[tw * 495 + sl]; if (pFS[fl * 495 + sl] > lo) lo = pFS[fl * 495 + sl];
  for (int maxLen = want; maxLen <= 26; maxLen++) {
    nodes = 0; nodeMax = 400000;
    for (int d = lo; d <= 13 && d <= maxLen; d++) {
      if (ph1(tw, fl, sl, 0, d, maxLen, -1)) { for (int i = 0; i < solN; i++) out[i] = {(uint8_t)(sol[i] / 3), (uint8_t)(sol[i] % 3 + 1)}; return solN; }
      if (nodes > nodeMax) break;
    }
  }
  return -1;
}
static int path(const Cube &from, const Cube &to, FMove *out) { return solve(cubeMul(cubeInv(to), from), out); }
static Cube randomCube(uint32_t (*rnd)()) {
  Cube c;
  for (int i = 7; i > 0; i--) { int j = rnd() % (i + 1); uint8_t t = c.cp[i]; c.cp[i] = c.cp[j]; c.cp[j] = t; }
  for (int i = 11; i > 0; i--) { int j = rnd() % (i + 1); uint8_t t = c.ep[i]; c.ep[i] = c.ep[j]; c.ep[j] = t; }
  setTw(c, rnd() % 2187); setFl(c, rnd() % 2048);
  if (!cubeValid(c)) { uint8_t t = c.ep[0]; c.ep[0] = c.ep[1]; c.ep[1] = t; }                  // parita'
  return c;
}
} // namespace TwoPhase
