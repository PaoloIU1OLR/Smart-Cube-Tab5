// ============================================================================
//  engine.h  -  SmartCube Tab5  -  IU1OLR
//  Il cubo "vivo" e chi segue una formula mossa per mossa: riconosce i mezzi
//  giri, le mosse in ordine diverso (R L = L R) e, se si sbaglia, dice come
//  tornare in riga.
// ============================================================================
#pragma once
#include "cube.h"
#include "guide.h"
#include <string>

struct Follow {
  Track tr; Ori o0; Cube c0; int i = 0; std::vector<FMove> dev; bool on = false; uint32_t t0 = 0, t1 = 0; int errs = 0; bool wasOff = false;
  void clear() { tr.clear(); dev.clear(); on = false; i = 0; }
  void start(const Cube &c, const Ori &o, const std::string &alg) { clear(); c0 = c; o0 = o; Cube k = c; Ori q = o; trackAdd(tr, k, q, alg.c_str()); on = !tr.empty(); t0 = t1 = 0; errs = 0; wasOff = false; skip(); }
  void start(const Cube &c, const Ori &o, const FMove *m, int n) { std::string s; char b[4]; for (int j = 0; j < n; j++) { moveName(b, oriPos(o, m[j].f), m[j].p); if (j) s += " "; s += b; } start(c, o, s); }
  void skip() { while (i < (int)tr.size() && !tr[i].t.n) i++; }            // girare il cubo in mano non da' mosse
  bool done() const { return on && i >= (int)tr.size(); }
  const Ori &hold() const { return i ? tr[i - 1].o : o0; }
  const Cube &at(int k) const { return k ? tr[k - 1].c : c0; }
  void move(const Cube &c, int f, int p, uint32_t ms) {
    if (!on || done()) return;
    if (!t0) t0 = ms;
    int n = tr.size(), hit = -1;
    for (int k = i + 1; k <= n && k <= i + 6 && hit < 0; k++) if (tr[k - 1].t.n && at(k) == c) hit = k;
    if (at(i) == c) hit = i;
    for (int k = i - 1; k >= 0 && hit < 0; k--) if (at(k) == c) hit = k;
    if (hit >= 0) { i = hit; dev.clear(); wasOff = false; skip(); if (done()) t1 = ms; return; }
    devAdd(dev, f, p);
    if (off() && !wasOff) { errs++; wasOff = true; }
  }
  bool half() const {                                           // dev e' solo una parte del passo giusto?
    if (i >= (int)tr.size()) return false; const Tok &t = tr[i].t; if (dev.empty()) return true;
    if (t.n == 1 && dev.size() == 1 && i + 1 < (int)tr.size()) { const Tok &u = tr[i + 1].t; if (u.n == 1 && u.f[0] % 3 == t.f[0] % 3 && u.f[0] == dev[0].f && (u.p[0] == dev[0].p || u.p[0] == 2)) return true; }      // L e R si possono fare in qualsiasi ordine
    if (dev.size() > t.n) return false;
    for (auto &d : dev) { bool ok = false; for (int k = 0; k < t.n; k++) if (t.f[k] == d.f && (t.p[k] == d.p || t.p[k] == 2)) ok = true; if (!ok) return false; }
    return true;
  }
  bool off() const { return on && !dev.empty() && !half(); }
  std::string undo() const { std::string s; char b[4]; for (int k = (int)dev.size() - 1; k >= 0; k--) { moveName(b, oriPos(hold(), dev[k].f), (4 - dev[k].p) & 3); if (!s.empty()) s += " "; s += b; } return s; }
  std::string alg() const { std::string s; for (auto &t : tr) { if (!s.empty()) s += " "; s += t.t.s; } return s; }
};

struct TMove { FMove m; uint32_t ms, cms; };
struct Solve { uint32_t ms = 0; uint8_t pen = 0; uint16_t moves = 0; uint32_t ph[4] = {0}; };        // pen: 0, 1 = +2, 2 = DNF;  ph: durata di croce, F2L, OLL, PLL
static uint32_t solveMs(const Solve &s) { return s.pen == 2 ? 0xFFFFFFFF : s.ms + (s.pen == 1 ? 2000 : 0); }
// media senza il migliore e il peggiore, come nelle gare; 0 = non ci sono abbastanza tempi, 0xFFFFFFFF = DNF
static uint32_t avgOf(const std::vector<Solve> &v, int n, int end = -1) {
  if (end < 0) end = v.size(); if (end < n) return 0;
  uint64_t s = 0; uint32_t mn = 0xFFFFFFFF, mx = 0; int dnf = 0;
  for (int i = end - n; i < end; i++) { uint32_t t = solveMs(v[i]); if (t == 0xFFFFFFFF) dnf++; else { s += t; if (t > mx) mx = t; } if (t < mn) mn = t; }
  if (dnf > 1) return 0xFFFFFFFF;
  s -= mn; if (!dnf) s -= mx; return (uint32_t)(s / (n - 2));
}
// tempo dal cubo al tempo del Tab5: retta dei minimi quadrati (l'orologio del cubo non e' preciso)
static uint32_t solveTime(const std::vector<TMove> &v, size_t to) {
  if (v.empty() || to >= v.size()) return 0; uint32_t loc = v[to].ms - v[0].ms;
  if (v.size() < 8 || !v.back().cms || v.back().cms == v[0].cms) return loc;
  double sx = 0, sy = 0, xx = 0, xy = 0, n = v.size(); for (auto &m : v) { double x = (double)m.cms - v[0].cms, y = (double)m.ms - v[0].ms; sx += x; sy += y; xx += x * x; xy += x * y; }
  double k = (n * xy - sx * sy) / (n * xx - sx * sx), r = k * ((double)v[to].cms - v[0].cms);
  return k > 0.9 && k < 1.1 && r >= 0 ? (uint32_t)(r + 0.5) : loc;
}
