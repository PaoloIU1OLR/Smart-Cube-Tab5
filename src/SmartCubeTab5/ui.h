// ============================================================================
//  ui.h  -  SmartCube Tab5  -  IU1OLR
//  Base dell'interfaccia: pulsanti, cubo animato, stato della sessione.
// ============================================================================
#pragma once
#include "app.h"
#include "draw.h"
#ifndef SC_SIM
#include "olr_home.h"
#else
static bool simHome = false; static bool olrHome() { return simHome; }
template <class G, class C> static void olrHomeIcon(G &g, int cx, int cy, C col, C bg) { g.fillTriangle(cx - 17, cy, cx + 17, cy, cx, cy - 16, col); g.fillRect(cx - 11, cy, 23, 14, col); g.fillRect(cx - 3, cy + 5, 7, 9, bg); }
#endif

enum { PG_HOME, PG_WIZ, PG_TIMER, PG_LEARN, PG_GUIDE, PG_ROUX, PG_CASES, PG_CASE, PG_STATS, PG_SET, PG_MOVES };
enum { B_BACK = 1, B_PILL, B_OLRHOME, B_GO = 10, B_W = 40, B_T = 60, B_G = 80, B_S = 100, B_C = 120, B_FACE = 140, B_L = 160, B_CASE = 200 };
struct Btn { int16_t x, y, w, h; int id; };
struct Rc { int x, y, w, h; };
static int SW = 1280, SH = 720; static bool land = true;
static Rc RA, RB;                                              // riquadro del cubo e riquadro del contenuto
static const int HD = 78;
static std::vector<Btn> btns; static int page = PG_HOME, focusId = 0; static bool dirty = true, dirtyLive = false;
static std::string toastS; static uint32_t toastAt = 0;
static void toast(const char *s) { toastS = s; toastAt = millis(); dirty = true; }

// --- sessione: il cubo vero (se collegato) o quello sullo schermo
struct Session { Cube c; bool linked = false; int batt = -1; bool gyro = false; Quat raw, home; bool haveQ = false; char model[16] = ""; uint32_t moves = 0; };
static Session E;
static Follow fol;
static int anF = -1, anQ = 0; static uint32_t anT = 0;            // ultimo giro di faccia, animato
static Quat vq; static Ori vHold; static float nudge = 0; static int nudF = -1, nudDir = 1, nudQ = 1;
static bool follow3d() { return cfg.follow && E.linked && E.haveQ; }
static M3 isoMat() { return mul(rotAx({0, 0, 1}, -.07f), mul(rotAx({1, 0, 0}, .52f), rotAx({0, 1, 0}, -.66f))); }
static M3 viewMat() {
  if (follow3d()) return mul(isoMat(), quatMat(E.raw));
  return quatMat(vq);
}
static void setHold(const Ori &o, bool now = false) { vHold = o; if (now) vq = matQuat(mul(isoMat(), oriMat(o))); dirtyLive = true; }
static bool animTick() {                                       // true = c'e' ancora movimento
  bool a = false; Quat t = matQuat(mul(isoMat(), oriMat(vHold))); float d = fabsf(vq.x * t.x + vq.y * t.y + vq.z * t.z + vq.w * t.w);
  if (d < .99999f) { vq = qLerp(vq, t, .28f); a = true; }
  if (anF >= 0) { a = true; if (millis() - anT > 130) anF = -1; }
  if (nudF >= 0) a = true;
  return a;
}
static void cubeAnim(int f, int p) { anF = f; anQ = p == 3 ? -1 : p; anT = millis(); dirtyLive = true; }

static void btn(int x, int y, int w, int h, int id, const char *s, int st = 0) {       // st: 0 normale 1 giallo 2 verde 3 rosso 4 spento 5 scelto
  static const uint16_t bg[] = {C_PAN2, C_YEL, C_GRN, C_RED, C_PAN, C_PAN2}, fg[] = {C_CHALK, C_BLACK, C_BLACK, C_CHALK, C_LINE, C_YEL}, ed[] = {C_LINE, C_YEL, C_GRN, C_RED, C_PAN2, C_YEL};
  cv.fillRoundRect(x, y, w, h, 16, bg[st]); cv.drawRoundRect(x, y, w, h, 16, ed[st]); cv.drawRoundRect(x + 1, y + 1, w - 2, h - 2, 15, ed[st]);
  if (id && id == focusId) for (int k = 2; k < 6; k++) cv.drawRoundRect(x - k, y - k, w + 2 * k, h + 2 * k, 16 + k, C_CHALK);
  Fnt &f = txtW(s, fM) <= w - 24 ? fM : fS; txt(s, x + w / 2, y + h / 2 + 1, f, fg[st], textdatum_t::middle_center);
  if (id && st != 4) btns.push_back({(int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h, id});
}
static void panel(int x, int y, int w, int h, uint16_t edge = C_LINE) { cv.fillRoundRect(x, y, w, h, 20, C_PAN); cv.drawRoundRect(x, y, w, h, 20, edge); cv.drawRoundRect(x + 1, y + 1, w - 2, h - 2, 19, edge); }
static const char *faceName(int f) { static const char *it[] = {"BIANCO", "ROSSO", "VERDE", "GIALLO", "ARANCIO", "BLU"}, *en[] = {"WHITE", "RED", "GREEN", "YELLOW", "ORANGE", "BLUE"}; return langEn ? en[f] : it[f]; }
static const char *faceLow(int f) { static const char *it[] = {"bianco", "rosso", "verde", "giallo", "arancio", "blu"}, *en[] = {"white", "red", "green", "yellow", "orange", "blue"}; return langEn ? en[f] : it[f]; }
static std::string repl(std::string s, const char *k, const std::string &v) { size_t p; while ((p = s.find(k)) != std::string::npos) s.replace(p, strlen(k), v); return s; }
static std::string fmtMs(uint32_t ms, bool dash = false) { if (ms == 0xFFFFFFFF) return "DNF"; if (!ms && dash) return "-"; char b[20]; uint32_t c = ms / 10; if (c >= 6000) snprintf(b, sizeof b, "%u:%02u.%02u", (unsigned)(c / 6000), (unsigned)(c / 100 % 60), (unsigned)(c % 100)); else snprintf(b, sizeof b, "%u.%02u", (unsigned)(c / 100), (unsigned)(c % 100)); return b; }

static void layout() {
  SW = cv.width(); SH = cv.height(); land = SW > SH;
  if (land) { RA = {16, HD + 8, 452, SH - HD - 24}; RB = {484, HD + 8, SW - 500, SH - HD - 24}; }
  else { RA = {16, HD + 8, SW - 32, 420}; RB = {16, HD + 444, SW - 32, SH - HD - 460}; }
}
static const char *linkText() {
  if (E.linked) return bt.name[0] ? bt.name : "Smart cube";
  if (bt.st == BS_SCAN) return TR("Cerco il cubo...", "Looking for cube..."); if (bt.st == BS_CONN || bt.st == BS_INIT) return TR("Collego...", "Connecting...");
  return TR("Collega il cubo", "Connect cube");
}
static bool noHome = false;                                    // col tempo che corre la casetta si nasconde: un tocco per sbaglio perderebbe la risoluzione
static void header(const char *title, bool back = true) {
  int x = 20; if (olrHome() && !noHome) { btn(16, 12, 66, 58, B_OLRHOME, ""); olrHomeIcon(cv, 49, 42, C_YEL, C_PAN2); x = 98; }      // casetta: torna alla OLR OS
  if (back) { if (x < 90) x = 16; btn(x, 12, 130, 58, B_BACK, TR("Menu", "Menu")); x += 150; }
  std::string s = linkText(); if (E.linked && E.batt >= 0) s += "  " + std::to_string(E.batt) + "%";
  if (txtW(title, fS) + x + 10 > SW - 78 - txtW(s.c_str(), fS)) s = !E.linked ? std::string(TR("Cubo", "Cube")) : E.batt >= 0 ? std::to_string(E.batt) + "%" : std::string("ok");      // poco posto: solo l'essenziale
  int w = txtW(s.c_str(), fS) + 62, bx = SW - 16 - w; cv.fillRoundRect(bx, 16, w, 50, 25, C_PAN2); cv.fillCircle(bx + 26, 41, 9, E.linked ? C_GRN : C_LINE); txt(s, bx + 46, 42, fS, C_CHALK, textdatum_t::middle_left); if (focusId == B_PILL) cv.drawRoundRect(bx - 3, 13, w + 6, 56, 28, C_CHALK);
  btns.push_back({(int16_t)bx, 10, (int16_t)w, 62, B_PILL});
  Fnt &f = txtW(title, fB) < bx - x - 10 ? fB : txtW(title, fM) < bx - x - 8 ? fM : fS; txt(title, x, 42, f, C_CHALK, textdatum_t::middle_left);
}
// cubo dentro un riquadro (cancella solo il riquadro)
static Rc cubeRc = {0, 0, 0, 0}; static float cubeMs = 0;                 // tempo medio per disegnare il cubo
static void cubeAt(Rc r) {
  cubeRc = r; cv.fillRect(r.x, r.y, r.w, r.h, C_BG); int s = (r.w < r.h ? r.w : r.h) * 0.93f;
  int lf = -1; float an = 0; if (anF >= 0) { float t = (millis() - anT) / 130.0f; if (t > 1) t = 1; lf = anF; an = -(1 - t) * anQ * 1.5708f; }
  else if (nudF >= 0 && !E.haveQ) { lf = nudF; an = nudDir * .22f * (1 - cosf(millis() / 260.0f)); }
  else if (nudF >= 0) { lf = nudF; an = nudDir * .22f * (1 - cosf(millis() / 260.0f)); }
  clX0 = r.x; clY0 = r.y; clX1 = r.x + r.w; clY1 = r.y + r.h; uint32_t t0 = millis();
  drawCube(E.c, r.x + r.w / 2, r.y + r.h / 2, s, viewMat(), lf, an, nullptr, anF >= 0 && cubeMs > 45);      // se il Tab5 fatica, durante il giro si saltano i riflessi
  if (anF < 0) cubeMs = (cubeMs * 3 + (millis() - t0) * 1.0f) / 4;
  if (anF < 0 && nudF >= 0) drawArrow(r.x + r.w / 2, r.y + r.h / 2, s, viewMat(), nudF, nudQ, .5f * (1 - cosf(millis() / 260.0f)));
}
static void holdHint(int x, int y, int w) {                     // "tieni: GIALLO sopra, VERDE davanti"
  const char *a = TR("sopra", "on top"), *b = TR("davanti", "in front"); int cx = x + w / 4, dx = w / 2;
  for (int i = 0; i < 2; i++) { int f = vHold.f[i ? FF : FU]; int tw = txtW(faceName(f), fM) + 44, tx = cx + i * dx - tw / 2; cv.fillRoundRect(tx, y, 32, 32, 6, STK[f]); txt(faceName(f), tx + 42, y + 17, fM, C_CHALK, textdatum_t::middle_left); txt(i ? b : a, cx + i * dx, y + 40, fS, C_DIM, textdatum_t::top_center); }
}
// i passi di una formula: fatti in verde, quello di adesso in giallo. Torna la y finale.
static int tokens(const Follow &f, int x, int y, int w, int maxH, bool big) {
  Fnt &fn = big ? fA : fB; int lh = big ? 74 : 60, pad = big ? 12 : 9; int n = f.tr.size(); if (!n) return y;
  std::vector<int> tw(n), row(n), px(n); int cx = 0, r = 0; for (int i = 0; i < n; i++) { tw[i] = txtW(f.tr[i].t.s, fn) + 2 * pad; if (cx && cx + tw[i] > w) { cx = 0; r++; } row[i] = r; px[i] = cx; cx += tw[i] + 6; }
  int rows = maxH / lh; if (rows < 1) rows = 1; int cur = f.i < n ? row[f.i] : r, top = 0; if (r + 1 > rows) { top = cur - (rows > 1 ? 1 : 0); if (top > r + 1 - rows) top = r + 1 - rows; if (top < 0) top = 0; }
  for (int i = 0; i < n; i++) { int q = row[i] - top; if (q < 0 || q >= rows) continue; int X = x + px[i], Y = y + q * lh; bool now = i == f.i, ok = i < f.i;
    if (now) cv.fillRoundRect(X, Y, tw[i], lh - 8, 12, f.off() ? C_RED : C_YEL); else if (!ok) cv.drawRoundRect(X, Y, tw[i], lh - 8, 12, C_LINE);
    txt(f.tr[i].t.s, X + tw[i] / 2, Y + (lh - 8) / 2 + 2, fn, now ? (f.off() ? C_CHALK : C_BLACK) : ok ? C_GRN : C_CHALK, textdatum_t::middle_center); }
  if (top + rows <= r) txt("...", x + w - 34, y + rows * lh - 18, fM, C_DIM);
  int shown = r + 1 < rows ? r + 1 : rows; return y + shown * lh;
}
static std::string moveWords(const Tok &t) {                    // la mossa detta a parole
  if (!t.s[0]) return ""; char c = t.s[0]; bool two = strchr(t.s, '2'), inv = strchr(t.s, '\''), wide = (c >= 'a' && c <= 'z' && strchr("urfdlb", c)) || strchr(t.s, 'w');
  char u = c >= 'a' ? c - 32 : c; std::string s;
  const char *it = "", *en = ""; switch (u) { case 'U': it = wide ? "i due strati in alto" : "la faccia sopra"; en = wide ? "the top two layers" : "the top face"; break; case 'D': it = wide ? "i due strati in basso" : "la faccia sotto"; en = wide ? "the bottom two layers" : "the bottom face"; break;
    case 'R': it = wide ? "i due strati a destra" : "la faccia destra"; en = wide ? "the right two layers" : "the right face"; break; case 'L': it = wide ? "i due strati a sinistra" : "la faccia sinistra"; en = wide ? "the left two layers" : "the left face"; break;
    case 'F': it = wide ? "i due strati davanti" : "la faccia davanti"; en = wide ? "the front two layers" : "the front face"; break; case 'B': it = wide ? "i due strati dietro" : "la faccia dietro"; en = wide ? "the back two layers" : "the back face"; break;
    case 'M': return two ? TR("Strato in mezzo (fra destra e sinistra): mezzo giro", "Middle layer (between right and left): half turn") : inv ? TR("Strato in mezzo (fra destra e sinistra): spingi verso l'alto", "Middle layer (between right and left): push it up") : TR("Strato in mezzo (fra destra e sinistra): tira verso il basso", "Middle layer (between right and left): pull it down"); }
  s = std::string(TR("Gira ", "Turn ")) + TR(it, en); s += two ? TR(": mezzo giro", ": half turn") : inv ? TR(" in senso antiorario", " counter-clockwise") : TR(" in senso orario", " clockwise"); return s;
}
static void setNudge() {                                       // la faccia da girare "fa cenno" sul cubo disegnato
  nudF = -1; if (!fol.on || fol.done()) return; FMove m; if (fol.off()) { m = fol.dev.back(); m.p = (4 - m.p) & 3; } else { const Tok &t = fol.tr[fol.i].t; if (t.n != 1 || (t.s[0] >= 'a') || strchr(t.s, 'w')) return; m = {t.f[0], t.p[0]}; }
  nudF = m.f; nudDir = m.p == 3 ? -1 : 1; nudQ = m.p == 3 ? -1 : m.p;
}
static int hitBtn(int x, int y) { for (int i = (int)btns.size() - 1; i >= 0; i--) if (x >= btns[i].x - 4 && x < btns[i].x + btns[i].w + 4 && y >= btns[i].y - 4 && y < btns[i].y + btns[i].h + 4) return btns[i].id; return 0; }
static void focusMove(int dx, int dy) {
  if (btns.empty()) return; int c = -1; for (int i = 0; i < (int)btns.size(); i++) if (btns[i].id == focusId) c = i;
  if (c < 0) { for (auto &b : btns) if (b.id != B_BACK && b.id != B_PILL) { focusId = b.id; dirty = true; return; } focusId = btns[0].id; dirty = true; return; }
  int cx = btns[c].x + btns[c].w / 2, cy = btns[c].y + btns[c].h / 2, best = 1 << 30, bi = -1;
  for (int i = 0; i < (int)btns.size(); i++) { if (i == c) continue; int x = btns[i].x + btns[i].w / 2 - cx, y = btns[i].y + btns[i].h / 2 - cy; int a = dx ? x * dx : y * dy, b = dx ? abs(y) : abs(x); if (a <= 4) continue; int d = a + b * 3; if (d < best) { best = d; bi = i; } }
  if (bi >= 0) { focusId = btns[bi].id; dirty = true; }
}
