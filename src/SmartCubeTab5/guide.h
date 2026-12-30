// ============================================================================
//  guide.h  -  SmartCube Tab5  -  IU1OLR
//  L'insegnante: dato il cubo com'e' adesso, dice a che punto si e' e qual e' il
//  prossimo passo, con la formula giusta per quel caso. Due metodi:
//   - a strati (principianti), sette tappe
//   - CFOP: croce, F2L una coppia alla volta, OLL e PLL riconosciuti da solo
//  A strati: primo strato (croce e angoli) con il BIANCO sopra, poi bianco sotto;
//  per girare gli ultimi quattro angoli il bianco torna sopra. CFOP: croce bianca sotto, giallo sempre sopra. C++ puro, provato sul PC da 10000 cubi a caso.
// ============================================================================
#pragma once
#include "cube.h"
#include "algs.h"
#include <string>
#ifndef GUIDE_ALLOC
#define GUIDE_ALLOC(n) malloc(n)
#endif
#ifndef GUIDE_YIELD
#define GUIDE_YIELD()
#endif
enum { MT_LBL, MT_CFOP };
enum { LS_CROSS, LS_CORN, LS_MID, LS_YCROSS, LS_YEDGE, LS_YPOS, LS_YORI, LS_DONE };
enum { CS_CROSS, CS_F2L, CS_OLL, CS_PLL, CS_DONE };
struct GStep {
  int stage = 0, kind = 0;                                      // kind: variante della spiegazione dentro la tappa
  Ori hold; std::string alg, name;
  int pa = -1, pb = -1;                                         // colori del pezzo di cui si parla
};
static const int GW = FU, GY = FD;                              // bianco (croce) e giallo
static Ori guideHold(int k) { Ori o = oriUF(GY, FF); oriRot(o, 'y', k); return o; }
static Ori guideHoldW(int k) { Ori o = oriUF(GW, FF); oriRot(o, 'y', k); return o; }        // bianco sopra: prime due tappe e ultima del metodo a strati
static Cube algTo(Cube c, Ori h, const std::string &a) { algApply(c, h, a.c_str()); return c; }
static const char *const AUF[4] = {"", "U ", "U2 ", "U' "};
static const char *const ADF[4] = {"", "D ", "D2 ", "D' "};
static int algLen(const std::string &a) { int n = 0; bool in = false; for (char ch : a) { if (ch != ' ' && !in) n++; in = ch != ' '; } return n; }

static int lblStage(const Cube &c) {
  if (!crossDone(c, GW)) return LS_CROSS;
  for (int i = 0; i < 8; i++) if (cornHas(i, GW) && !cornHome(c, i)) return LS_CORN;
  if (!f2lDone(c, GW)) return LS_MID;
  uint8_t f[54]; toFacelets(c, f);
  for (int i = 1; i < 9; i += 2) if (f[GY * 9 + i] != GY) return LS_YCROSS;
  if (c == SOLVED) return LS_DONE;
  bool al = false, po = false;
  for (int a = 0; a < 4; a++) { Cube k = c; turn(k, GY, a); bool e = true, p = true; for (int i = 4; i < 8; i++) { if (!edgeHome(k, i)) e = false; if (k.cp[i] != i) p = false; } if (e) { al = true; if (p) po = true; } }
  return !al ? LS_YEDGE : !po ? LS_YPOS : LS_YORI;
}
static int cfopStage(const Cube &c) { return !crossDone(c, GW) ? CS_CROSS : !f2lDone(c, GW) ? CS_F2L : !ollDone(c, GW) ? CS_OLL : c != SOLVED ? CS_PLL : CS_DONE; }

// strada piu' corta per la croce: tutti gli spigoli bianchi, oppure uno in piu' di adesso
static std::string crossPath(const Cube &c, bool all, const Ori &hold, int *piece) {
  static uint32_t *par = nullptr; static uint32_t *q = nullptr; const int N = 24 * 24 * 24 * 24;
  if (!par) { par = (uint32_t *)GUIDE_ALLOC(N * 4); q = (uint32_t *)GUIDE_ALLOC(N * 4); }
  if (!par || !q) return "";
  static uint8_t mv[18][24]; static bool have = false; static const uint8_t E[4] = {0, 1, 2, 3};    // UR UF UL UB: gli spigoli bianchi
  if (!have) { have = true; for (int m = 0; m < 18; m++) { Cube k; turn(k, m / 3, m % 3 + 1); for (int i = 0; i < 12; i++) for (int o = 0; o < 2; o++) mv[m][k.ep[i] * 2 + o] = i * 2 + (o ^ k.eo[i]); } }
  uint8_t s[4]; for (int e = 0; e < 4; e++) for (int i = 0; i < 12; i++) if (c.ep[i] == E[e]) s[e] = i * 2 + c.eo[i];
  auto pk = [](const uint8_t *a) { return ((a[0] * 24 + a[1]) * 24 + a[2]) * 24 + a[3]; };
  auto mask = [](const uint8_t *a) { int m = 0; for (int e = 0; e < 4; e++) if (a[e] == E[e] * 2) m |= 1 << e; return m; };
  int m0 = mask(s); memset(par, 0xFF, N * 4); int h = 0, t = 0, st = pk(s); par[st] = 0x7FFFFFFF; q[t++] = st;
  while (h < t) {
    if (!(h & 1023)) GUIDE_YIELD(); int x = q[h++]; uint8_t a[4]; int y = x; for (int e = 3; e >= 0; e--) { a[e] = y % 24; y /= 24; }
    int mk = mask(a);
    if (all ? mk == 15 : ((mk & m0) == m0 && mk != m0)) {
      if (piece) for (int e = 0; e < 4; e++) if ((mk & ~m0) >> e & 1) { *piece = e; break; }
      std::string r; while (x != st) { uint32_t p = par[x]; char b[4]; moveName(b, oriPos(hold, (p >> 20) / 3), (p >> 20) % 3 + 1); r = r.empty() ? b : std::string(b) + " " + r; x = p & 0xFFFFF; } return r;
    }
    for (int m = 0; m < 18; m++) { uint8_t b[4]; for (int e = 0; e < 4; e++) b[e] = mv[m][a[e]]; int z = pk(b); if (par[z] == 0xFFFFFFFF) { par[z] = (uint32_t)m << 20 | x; q[t++] = z; } }
  }
  return "";
}
static int homeCount(const Cube &c, bool corners) {            // angoli bianchi, oppure spigoli di mezzo, a posto
  int n = 0; if (corners) { for (int i = 0; i < 4; i++) n += cornHome(c, i); } else for (int i = 8; i < 12; i++) n += edgeHome(c, i); return n;
}
static bool lblUp(int stage) { return stage <= LS_CORN || stage >= LS_YORI; }                 // tappe con il bianco sopra
static void lblPlan(const Cube &c, GStep &g) {
  g = GStep(); g.stage = lblStage(c); bool up = lblUp(g.stage); auto H = [&](int k) { return up ? guideHoldW(k) : guideHold(k); }; g.hold = H(0); int best = 999;
  auto take = [&](const std::string &a, int k, int kind) { int l = algLen(a); if (l < best) { best = l; g.alg = a; g.hold = H(k); g.kind = kind; return true; } return false; };
  switch (g.stage) {
    case LS_CROSS: { int e = 0; g.alg = crossPath(c, false, g.hold, &e); g.pa = GW; g.pb = EF[e][1] / 9; break; }
    case LS_CORN: {
      int n0 = homeCount(c, true);
      for (int k = 0; k < 4; k++) for (int a = 0; a < 4; a++) { std::string s = ADF[a]; Cube t = algTo(c, H(k), s);
        for (int r = 1; r <= 5; r++) { s += r > 1 ? " R' D' R D" : "R' D' R D"; t = algTo(t, H(k), "R' D' R D"); if (crossDone(t, GW) && homeCount(t, true) > n0) { if (take(s, k, a ? 1 : 0)) for (int i = 0; i < 4; i++) if (cornHome(t, i) && !cornHome(c, i)) { g.pa = CF[i][1] / 9; g.pb = CF[i][2] / 9; } break; } } }
      if (best == 999) for (int k = 0; k < 4; k++) {           // angolo bianco in alto ma sbagliato: lo si manda giu'
        Ori h = H(k); for (int i = 0; i < 4; i++) if (cornHas(i, h.f[FR]) && cornHas(i, h.f[FF]) && c.cp[i] < 4 && !cornHome(c, i)) take("R' D' R D", k, 2); }
      break; }
    case LS_MID: {
      int n0 = homeCount(c, false); static const char *A[2] = {"U R U' R' U' F' U F", "U' L' U L U F U' F'"};
      static const char *W[2][4] = {{"U R U' R' U' F' U F", "U2 R U' R' U' F' U F", "U' R U' R' U' F' U F", "R U' R' U' F' U F"}, {"U' L' U L U F U' F'", "L' U L U F U' F'", "U L' U L U F U' F'", "U2 L' U L U F U' F'"}};
      for (int k = 0; k < 4; k++) for (int j = 0; j < 2; j++) for (int a = 0; a < 4; a++) { Cube t = algTo(c, guideHold(k), W[j][a]);
        if (homeCount(t, false) > n0 && homeCount(t, true) == 4) { int al = a == 0 ? 0 : 5; if (al + 8 < best) { best = al + 8; g.alg = W[j][a]; g.hold = guideHold(k); g.kind = j; for (int i = 8; i < 12; i++) if (edgeHome(t, i) && !edgeHome(c, i)) { g.pa = EF[i][0] / 9; g.pb = EF[i][1] / 9; } } } }
      if (best == 999) for (int k = 0; k < 4; k++) { Ori h = guideHold(k); for (int i = 8; i < 12; i++) if (edgeHas(i, h.f[FR]) && edgeHas(i, h.f[FF]) && c.ep[i] >= 8 && !edgeHome(c, i)) take(A[0], k, 2); }
      break; }
    case LS_YCROSS: {
      const char *A = "F R U R' U' F'"; auto ok = [&](const Cube &t) { return lblStage(t) > LS_YCROSS; }; int bd = 9;
      for (int k = 0; k < 4 && bd > 1; k++) { Cube t = algTo(c, guideHold(k), A); int d = 9; if (ok(t)) d = 1;
        else for (int k2 = 0; k2 < 4 && d > 2; k2++) { Cube u = algTo(t, guideHold(k2), A); if (ok(u)) d = 2; else for (int k3 = 0; k3 < 4; k3++) if (ok(algTo(u, guideHold(k3), A))) { if (d > 3) d = 3; } }
        if (d < bd) { bd = d; g.alg = A; g.hold = guideHold(k); } }
      g.kind = bd - 1; break; }
    case LS_YEDGE: {
      const char *A = "R U R' U R U2 R'"; int bd = 9;
      auto ok = [&](const Cube &t) { return lblStage(t) > LS_YEDGE; };
      for (int k = 0; k < 4; k++) { Cube t = algTo(c, guideHold(k), A); int d = 9; if (ok(t)) d = 1; else for (int j = 0; j < 4; j++) if (ok(algTo(t, guideHold(j), A))) d = 2; if (d < bd) { bd = d; g.alg = A; g.hold = guideHold(k); } }
      g.kind = bd - 1; break; }
    case LS_YPOS: {
      const char *A = "U R U' L' U R' U' L"; int bd = 9; auto ok = [&](const Cube &t) { return lblStage(t) > LS_YPOS; };
      for (int k = 0; k < 4; k++) { Cube t = algTo(c, guideHold(k), A); int d = 9; if (ok(t)) d = 1; else for (int j = 0; j < 4; j++) if (ok(algTo(t, guideHold(j), A))) d = 2; if (d < bd) { bd = d; g.alg = A; g.hold = guideHold(k); } }
      g.kind = bd - 1; break; }
    case LS_YORI: {                                             // bianco sopra, giallo sotto. Tutta la tappa in una formula sola: a meta' il cubo sembra rotto
      for (int k = 0; k < 4; k++) { Cube t = c; Ori h = H(k); std::string s;
        for (int i = 0; i < 4; i++) {
          uint8_t f[54]; int pos = -1; for (int j = 4; j < 8; j++) if (cornHas(j, h.f[FR]) && cornHas(j, h.f[FF])) pos = j;      // l'angolo in basso, davanti a destra
          for (int n = 0; n < 3; n++) { toFacelets(t, f); if (f[CF[pos][0]] == GY) break; const char *x = "R U R' U' R U R' U'"; t = algTo(t, h, x); s += (s.empty() ? "" : " ") + std::string(x); }
          if (i < 3) { t = algTo(t, h, "D"); s += s.empty() ? "D" : " D"; }
        }
        for (int a = 0; a < 4; a++) if (algTo(t, h, ADF[a]) == SOLVED) {
          s += a ? std::string(" ") + std::string(ADF[a]).substr(0, a == 1 ? 1 : 2) : "";
          int q = 0; for (;;) { size_t p = s.rfind(' '); std::string z = p == std::string::npos ? s : s.substr(p + 1); int n = z == "D" ? 1 : z == "D2" ? 2 : z == "D'" ? 3 : 0; if (!n) break; q += n; s.resize(p == std::string::npos ? 0 : p); }      // i D finali in un colpo solo
          int e = q & 3; if (e) s += (s.empty() ? "" : " ") + std::string(e == 1 ? "D" : e == 2 ? "D2" : "D'");
          if (algTo(c, h, s) == SOLVED) take(s, k, 0);
        } }
      break; }
  }
}
// F2L: si provano combinazioni di inserimenti finche' una coppia in piu' va a posto
static const char *const F2T[6] = {"R U R'", "R U' R'", "R U2 R'", "F' U F", "F' U' F", "F' U2 F"};
static int pairMask(const Cube &c) {                            // coppie finite: spigolo 8..11 col suo angolo bianco
  static const uint8_t CO[4] = {0, 1, 2, 3}; int m = 0; for (int i = 0; i < 4; i++) if (edgeHome(c, 8 + i) && cornHome(c, CO[i])) m |= 1 << i; return m;
}
static bool f2lDfs(const Cube &c, const Ori &h, int m0, int d, int *pick) {
  if (!d) { int m = pairMask(c); return (m & m0) == m0 && m != m0; }
  if (d > 1) GUIDE_YIELD(); static Cube T[4][4][6]; static bool have[4] = {false}; int hi = 0; for (int k = 0; k < 4; k++) if (guideHold(k) == h) hi = k;
  if (!have[hi]) { have[hi] = true; for (int a = 0; a < 4; a++) for (int t = 0; t < 6; t++) T[hi][a][t] = algTo(SOLVED, h, std::string(AUF[a]) + F2T[t]); }
  for (int a = 0; a < 4; a++) for (int t = 0; t < 6; t++) { *pick = a * 6 + t; if (f2lDfs(cubeMul(c, T[hi][a][t]), h, m0, d - 1, pick + 1)) return true; }
  return false;
}
static void cfopPlan(const Cube &c, GStep &g) {
  g = GStep(); g.stage = cfopStage(c); g.hold = guideHold(0); int best = 999;
  if (g.stage == CS_CROSS) { g.alg = crossPath(c, true, g.hold, nullptr); g.pa = GW; return; }
  if (g.stage == CS_F2L) {
    int m0 = pairMask(c);
    for (int d = 1; d <= 3 && best == 999; d++) for (int k = 0; k < 4; k++) { Ori h = guideHold(k); int pk[4];
      if (!f2lDfs(c, h, m0, d, pk)) continue;
      std::string s; for (int i = 0; i < d; i++) { if (i) s += " "; s += AUF[pk[i] / 6]; s += F2T[pk[i] % 6]; }
      if (algLen(s) < best) { best = algLen(s); g.alg = s; g.hold = h; g.pa = h.f[FF]; g.pb = h.f[FR]; } }
    if (best == 999) for (int k = 0; k < 4 && best == 999; k++) {     // il pezzo e' chiuso in un altro posto: lo si libera
      Ori h = guideHold(k); int sl = -1; for (int i = 8; i < 12; i++) if (edgeHas(i, h.f[FR]) && edgeHas(i, h.f[FF])) sl = i;
      if (m0 >> (sl - 8) & 1) continue;
      for (int a = 0; a < 4 && best == 999; a++) for (int t = 0; t < 6; t++) { std::string s = std::string(AUF[a]) + F2T[t]; Cube x = algTo(c, h, s); int pk[4]; bool ok = false;
        if (pairMask(x) != m0) continue;
        for (int j = 0; j < 4 && !ok; j++) for (int d = 1; d <= 3 && !ok; d++) ok = f2lDfs(x, guideHold(j), m0, d, pk);
        if (ok) { best = algLen(s); g.alg = s; g.hold = h; g.kind = 1; g.pa = h.f[FF]; g.pb = h.f[FR]; break; } }
    }
    if (best == 999) {                                           // due pezzi chiusi in posti diversi: se ne libera uno per volta
      auto trapped = [&](const Cube &t, int p) { int n = 0; for (int i = 0; i < 4; i++) if (i != p) { n += t.ep[8 + i] == 8 + p; n += t.cp[i] == p; } return n; };
      for (int want = 0; want < 2 && best == 999; want++) for (int p = 0; p < 4; p++) { if (m0 >> p & 1) continue; int n0 = trapped(c, p); if (!n0) continue;
        for (int k = 0; k < 4; k++) for (int a = 0; a < 4; a++) for (int t = 0; t < 6; t++) { Ori h = guideHold(k); std::string s = std::string(AUF[a]) + F2T[t]; Cube x = algTo(c, h, s);
          if (pairMask(x) == m0 && trapped(x, p) <= want && trapped(x, p) < n0 && algLen(s) < best) { best = algLen(s); g.alg = s; g.hold = h; g.kind = 1; g.pa = EF[8 + p][0] / 9; g.pb = EF[8 + p][1] / 9; } } }
    }
    if (best == 999) for (int k = 0; k < 4; k++) { Ori h = guideHold(k); int pk[4]; if (!f2lDfs(c, h, m0, 4, pk)) continue;
      std::string s; for (int i = 0; i < 4; i++) { if (i) s += " "; s += AUF[pk[i] / 6]; s += F2T[pk[i] % 6]; } if (algLen(s) < best) { best = algLen(s); g.alg = s; g.hold = h; g.pa = h.f[FF]; g.pb = h.f[FR]; } }
    return;
  }
  if (g.stage == CS_OLL) {
    for (int k = 0; k < 4; k++) for (auto &o : OLLS) if (ollDone(algTo(c, guideHold(k), o.alg), GW) && algLen(o.alg) < best) { best = algLen(o.alg); g.alg = o.alg; g.hold = guideHold(k); g.name = o.name; }
    return;
  }
  if (g.stage == CS_PLL) {
    for (int a = 0; a < 4; a++) if (algTo(c, g.hold, AUF[a]) == SOLVED) { g.alg = std::string(AUF[a]).substr(0, a == 1 ? 1 : 2); g.kind = 1; return; }
    for (int k = 0; k < 4; k++) for (auto &p : PLLS) for (int a = 0; a < 4; a++) { int l = algLen(p.alg) + (a ? 1 : 0); if (l >= best) continue; std::string s = std::string(p.alg) + (a ? " " + std::string(AUF[a]).substr(0, a == 1 ? 1 : 2) : ""); if (algTo(c, guideHold(k), s) == SOLVED) { best = l; g.alg = s; g.hold = guideHold(k); g.name = p.name; } }
  }
}
static void guidePlan(int method, const Cube &c, GStep &g) { if (method == MT_LBL) lblPlan(c, g); else cfopPlan(c, g); }

// --- Roux: quali blocchi ci sono, comunque si tenga il cubo (0..4 tappe fatte)
static int rouxStage(const Cube &c, Ori *how) {
  int best = 0;
  if (c == SOLVED) { if (how) *how = Ori(); return 4; }
  for (int d = 0; d < 6; d++) for (int l = 0; l < 6; l++) if (l % 3 != d % 3) {
    auto block = [&](int side) { for (int i = 0; i < 12; i++) if (edgeHas(i, side) && !edgeHas(i, (d + 3) % 6) && !edgeHome(c, i)) return false; for (int i = 0; i < 8; i++) if (cornHas(i, side) && cornHas(i, d) && !cornHome(c, i)) return false; return true; };
    if (!block(l)) continue; int s = 1;
    if (block((l + 3) % 6)) { s = 2; int u = (d + 3) % 6;
      for (int a = 0; a < 4; a++) { Cube k = c; turn(k, u, a); bool ok = true; for (int i = 0; i < 8; i++) if (cornHas(i, u) && !cornHome(k, i)) ok = false; if (ok) s = 3; } }
    if (s > best) { best = s; if (how) for (int f = 0; f < 6; f++) if (f % 3 != d % 3 && f % 3 != l % 3) { Ori o = oriUF((d + 3) % 6, f); if (o.f[FL] == l) *how = o; } }
  }
  return best;
}

// --- tempi delle fasi CFOP di una risoluzione: la croce si riconosce da qualsiasi colore
struct Split { int face = -1; int at[4] = {-1, -1, -1, -1}; };       // indice della mossa in cui finiscono croce, F2L, OLL, PLL
static Split phaseSplit(const Cube &start, const std::vector<FMove> &mv) {
  Split b; int bf = 1 << 30;
  for (int d = 0; d < 6; d++) {
    Cube c = start; Split s; s.face = d;
    for (int i = 0; i <= (int)mv.size(); i++) {
      if (i) turn(c, mv[i - 1].f, mv[i - 1].p);
      if (s.at[0] < 0 && crossDone(c, d)) s.at[0] = i;
      if (s.at[1] < 0 && f2lDone(c, d)) s.at[1] = i;
      if (s.at[1] >= 0 && s.at[2] < 0 && ollDone(c, d)) s.at[2] = i;
      if (c == SOLVED && s.at[3] < 0) s.at[3] = i;
    }
    if (s.at[1] >= 0 && s.at[1] < bf) { bf = s.at[1]; b = s; }
  }
  return b;
}
