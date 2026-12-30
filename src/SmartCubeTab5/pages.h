// ============================================================================
//  pages.h  -  SmartCube Tab5  -  IU1OLR
//  Le schermate: menu, collegamento guidato, cronometro, lezioni, casi, tempi.
// ============================================================================
#pragma once
#include "ui.h"

static void goPage(int p);
static void cubeCmd(char c, uint8_t v = 0) { btCmd(c, v); }

// ---------------------------------------------------------------- collegamento
enum { WZ_PICK, WZ_PREP, WZ_FIND, WZ_LINK, WZ_CHECK, WZ_RESET, WZ_NOBT, WZ_FAILC };
static int wz = WZ_PICK, wzFam = FAM_ANY; static uint32_t wzAt = 0; static int wzTry = 0;
static void wzGo(int s) { wz = s; wzAt = millis(); focusId = 0; dirty = true; }
static void wzFind() { btStart(); btCmd('S', 0); wzGo(WZ_FIND); }
static void steps3(const char *const *s, int n, int x, int y, int w) { for (int i = 0; i < n; i++) { cv.fillCircle(x + 24, y + 20, 23, C_YEL); txt(std::to_string(i + 1), x + 24, y + 22, fM, C_BLACK, textdatum_t::middle_center); y = wrap(s[i], x + 64, y + 2, w - 64, fM, C_CHALK, 40) + 22; } }
static void drawWiz() {
  header(TR("Collega il cubo", "Connect the cube")); Rc r = {16, HD + 8, SW - 32, SH - HD - 24}; int x = r.x + 28, w = r.w - 56, y = r.y + 6, by = r.y + r.h - 84;
  switch (wz) {
    case WZ_PICK: {
      y = wrap(TR("Che cubo hai? Ti guido passo passo.", "Which cube do you have? I will guide you step by step."), x, y, w, fM, C_CHALK, 40) + 18;
      const char *t[4] = {"Rubik's Connected / GoCube", "GAN", TR("Non lo so: cerca tutto", "Not sure: search for all"), TR("Uso l'app senza cubo Bluetooth", "Use the app without a Bluetooth cube")};
      const char *d[4] = {TR("Rubik's Connected, GoCube, GoCube Edge", "Rubik's Connected, GoCube, GoCube Edge"), "356 i Carry, i Carry S, 356 i3, 12 ui, Mini ui, Monster Go 3Ai", TR("Riconosco io la marca dal segnale", "I will tell the brand from its signal"), TR("Scramble a schermo, tempo col dito o la barra spazio, lezioni su un cubo disegnato", "Scramble on screen, timing by touch or space bar, lessons on a drawn cube")};
      int n = 4, h = land ? 112 : 170, g = 18; if (land) { int cw = (w - g) / 2; h = 190; for (int i = 0; i < n; i++) { int X = x + (i & 1) * (cw + g), Y = y + (i >> 1) * (h + g); panel(X, Y, cw, h, i == 3 ? C_LINE : C_YEL); if (focusId == B_W + i) cv.drawRoundRect(X - 4, Y - 4, cw + 8, h + 8, 24, C_CHALK); txt(t[i], X + 26, Y + 24, txtW(t[i], fM) < cw - 50 ? fM : fS, C_CHALK); wrap(d[i], X + 26, Y + 78, cw - 52, fS, C_DIM, 32); btns.push_back({(int16_t)X, (int16_t)Y, (int16_t)cw, (int16_t)h, B_W + i}); } }
      else for (int i = 0; i < n; i++) { int Y = y + i * (h + g); panel(x, Y, w, h, i == 3 ? C_LINE : C_YEL); if (focusId == B_W + i) cv.drawRoundRect(x - 4, Y - 4, w + 8, h + 8, 24, C_CHALK); txt(t[i], x + 26, Y + 22, txtW(t[i], fM) < w - 50 ? fM : fS, C_CHALK); wrap(d[i], x + 26, Y + 74, w - 52, fS, C_DIM, 32); btns.push_back({(int16_t)x, (int16_t)Y, (int16_t)w, (int16_t)h, B_W + i}); }
      break; }
    case WZ_PREP: {
      txt(wzFam == FAM_GAN ? "GAN" : wzFam == FAM_GO ? "Rubik's Connected / GoCube" : TR("Qualsiasi cubo", "Any cube"), x, y, fB, C_YEL); y += 70;
      const char *g[3] = {TR("Chiudi l'app del cubo sul telefono (Cube Station), o spegni il Bluetooth del telefono: il cubo parla con uno solo alla volta.", "Close the cube app on your phone (Cube Station), or turn the phone's Bluetooth off: the cube talks to one device at a time."), TR("Sveglia il cubo: gira una faccia qualsiasi avanti e indietro. Se \xC3\xA8 rimasto fermo a lungo, caricalo prima per qualche minuto.", "Wake the cube up: turn any face back and forth. If it has been idle for long, charge it for a few minutes first."), TR("Tienilo vicino al Tab5, a meno di un metro, e tocca Cerca.", "Keep it close to the Tab5, within one metre, and touch Search.")};
      const char *k[3] = {TR("Chiudi l'app del cubo sul telefono (Rubik's Connected o GoCube), o spegni il Bluetooth del telefono: il cubo parla con uno solo alla volta.", "Close the cube app on your phone (Rubik's Connected or GoCube), or turn the phone's Bluetooth off: the cube talks to one device at a time."), TR("Sveglia il cubo: gira una faccia qualsiasi. Di solito si illumina dall'interno. Se resta spento, mettilo in carica.", "Wake the cube up: turn any face. It normally lights up from inside. If it stays dark, charge it."), g[2]};
      const char *a[3] = {TR("Chiudi l'app del cubo sul telefono, o spegni il Bluetooth del telefono.", "Close the cube app on your phone, or turn the phone's Bluetooth off."), TR("Sveglia il cubo girando una faccia qualsiasi.", "Wake the cube up by turning any face."), g[2]};
      steps3(wzFam == FAM_GAN ? g : wzFam == FAM_GO ? k : a, 3, x, y, w);
      btn(x, by, 220, 76, B_W + 10, TR("Indietro", "Back")); btn(x + w - 380, by, 380, 76, B_W + 11, TR("\xC3\x88 sveglio: cerca", "It is awake: search"), 1); break; }
    case WZ_FIND: {
      uint32_t s = (millis() - wzAt) / 1000; int cx = land ? r.x + 170 : r.x + r.w / 2, cy = land ? r.y + 200 : r.y + 170; float ph = (millis() % 1500) / 1500.0f;
      for (int k = 0; k < 3; k++) { float q = ph + k / 3.0f; if (q > 1) q -= 1; int R = 40 + q * 110; uint8_t v = 230 * (1 - q); for (int z = 0; z < 4; z++) cv.drawCircle(cx, cy, R + z, RGB(v, v * 21 / 25, v / 6)); }
      cv.fillRoundRect(cx - 26, cy - 26, 52, 52, 10, STK[5]); cv.drawRoundRect(cx - 27, cy - 27, 54, 54, 10, C_CHALK);
      int lx = land ? r.x + 360 : x, ly = land ? y : cy + 175, lw = land ? r.w - 390 : w; txt(bt.st == BS_INIT ? TR("Accendo il Bluetooth...", "Turning Bluetooth on...") : TR("Cerco il cubo... gira una faccia", "Searching... turn a face"), lx, ly, fM, C_CHALK); ly += 56;
      int shown = 0; for (int i = 0; i < bt.n; i++) { Found &f = bt.list[i]; if (wzFam && f.fam != wzFam) continue; int bars = f.rssi > -55 ? 4 : f.rssi > -67 ? 3 : f.rssi > -79 ? 2 : 1;
        btn(lx, ly, lw, 84, B_W + 20 + i, "", 1); txt(f.name[0] ? f.name : "Cube", lx + 28, ly + 43, fM, C_BLACK, textdatum_t::middle_left); for (int b = 0; b < 4; b++) cv.fillRect(lx + lw - 90 + b * 16, ly + 58 - b * 10, 11, 10 + b * 10, b < bars ? C_BLACK : RGB(210, 170, 20)); ly += 96; shown++; }
      if (!shown) {
        const char *tip = s < 6 ? TR("Di solito bastano pochi secondi.", "It usually takes a few seconds.") : s < 16 ? TR("Ancora niente. Gira di nuovo una faccia: dopo poco il cubo si riaddormenta. Controlla che l'app sul telefono sia chiusa davvero.", "Nothing yet. Turn a face again: the cube falls asleep quickly. Check that the phone app is really closed.") : TR("Non lo trovo. Prova cos\xC3\xAC:\n- metti il cubo in carica qualche minuto, poi scollegalo\n- spegni il Bluetooth del telefono\n- avvicinalo a una spanna dal Tab5\n- torna indietro e scegli \"cerca tutto\"", "I cannot find it. Try this:\n- charge the cube for a few minutes, then unplug it\n- turn off the phone's Bluetooth\n- bring it within a hand span of the Tab5\n- go back and choose \"search for all\"");
        ly = wrap(tip, lx, ly, lw, fM, C_DIM, 42) + 14; if (s >= 6 && bt.st == BS_SCAN) { char b[90]; snprintf(b, sizeof b, bt.others ? TR("Il Bluetooth del Tab5 funziona: segnali di altri dispositivi %d", "The Tab5's Bluetooth works: signals from other devices %d") : TR("Finora nessun segnale Bluetooth ricevuto", "No Bluetooth signal received so far"), (int)bt.others); wrap(b, lx, ly, lw, fS, bt.others ? C_GRN : C_RED, 32); } }
      btn(x, by, 220, 76, B_W + 10, TR("Indietro", "Back")); if (s >= 16) btn(x + w - 380, by, 380, 76, B_W + 3, TR("Uso senza cubo", "Use without a cube")); break; }
    case WZ_LINK: {
      txt(bt.name, x, y, fB, C_YEL); y += 80; const char *t[4] = {TR("Collegamento radio", "Radio link"), TR("Riconosco il modello", "Recognising the model"), TR("Apro la cifratura", "Opening the encryption"), TR("Leggo lo stato del cubo", "Reading the cube state")};
      for (int i = 0; i < 4; i++) { if (i == 2 && bt.fam != FAM_GAN) continue; bool ok = bt.step > i + 1, now = bt.step == i + 1; if (ok) cv.fillCircle(x + 22, y + 20, 18, C_GRN); else for (int z = 0; z < 3; z++) cv.drawCircle(x + 22, y + 20, 18 - z, now ? C_YEL : C_LINE); txt(t[i], x + 62, y + 21, fM, now ? C_YEL : ok ? C_CHALK : C_DIM, textdatum_t::middle_left); y += 64; }
      wrap(TR("Tienilo vicino e, se serve, gira ancora una faccia per tenerlo sveglio.", "Keep it close and, if needed, turn a face again to keep it awake."), x, y + 16, w, fM, C_DIM, 42); break; }
    case WZ_CHECK: {
      cubeAt(RA); int bx = RB.x + 10, bw = RB.w - 20; int yy = RB.y; txt(TR("Collegato!", "Connected!"), bx, yy, fB, C_GRN); yy += 66;
      yy = wrap(TR("Tieni il cubo con il BIANCO sopra e il VERDE davanti, poi gira qualche faccia: il disegno deve muoversi insieme a te.", "Hold the cube with WHITE on top and GREEN in front, then turn some faces: the drawing must move with you."), bx, yy, bw, fM, C_CHALK, 42) + 16;
      yy = wrap(TR("Il cubo che hai in mano \xC3\xA8 uguale a quello disegnato?", "Does the cube in your hands match the drawing?"), bx, yy, bw, fM, C_YEL, 42) + 16;
      int b2 = RB.y + RB.h - 84; btn(bx, b2, (bw - 20) / 2, 80, B_W + 12, TR("No, \xC3\xA8 diverso", "No, it differs")); btn(bx + (bw + 20) / 2, b2, (bw - 20) / 2, 80, B_W + 13, TR("S\xC3\xAC, \xC3\xA8 uguale", "Yes, it matches"), 2); break; }
    case WZ_RESET: {
      const char *t[3] = {TR("Risolvi il cubo che hai in mano, come ti viene (anche con un'altra app o un video: serve solo questa volta).", "Solve the cube in your hands, any way you can (another app or a video is fine: it is needed only this once)."), TR("Appoggialo fermo sul tavolo, con tutte le facce di un colore solo.", "Put it still on the table, with every face showing one colour."), TR("Tocca Azzera: il cubo impara che adesso \xC3\xA8 risolto.", "Touch Reset: the cube learns that it is now solved.")};
      txt(TR("Rimettiamoli d'accordo", "Let's get them to agree"), x, y, fB, C_YEL); y += 72; steps3(t, 3, x, y, w); btn(x, by, 220, 76, B_W + 14, TR("Indietro", "Back")); btn(x + w - 420, by, 420, 76, B_W + 15, TR("\xC3\x88 risolto: Azzera", "It is solved: Reset"), 1); break; }
    case WZ_NOBT: {
      txt(TR("Il Bluetooth non risponde", "Bluetooth does not answer"), x, y, fB, C_RED); y += 70;
      y = wrap(TR("Non dipende dal cubo: \xC3\xA8 il chip radio del Tab5 (ESP32-C6) che non risponde ai comandi Bluetooth. Il WiFi pu\xC3\xB2 funzionare lo stesso. Di solito il firmware del C6 \xC3\xA8 di una versione che non va d'accordo con questa app.", "It is not the cube: the Tab5's radio chip (ESP32-C6) does not answer Bluetooth commands. WiFi may still work. Usually the C6 firmware version does not get along with this app."), x, y, w, fM, C_CHALK, 42) + 14;
      char b[120]; uint32_t h = bt.hv, c = bt.cv; if (!h) { uint32_t p, q, z; hostedGetHostVersion(&p, &q, &z); h = p << 16 | q << 8 | z; hostedGetSlaveVersion(&p, &q, &z); c = p << 16 | q << 8 | z; }
      snprintf(b, sizeof b, TR("App: %u.%u.%u     Chip C6: %s%u.%u.%u", "App: %u.%u.%u     C6 chip: %s%u.%u.%u"), (unsigned)(h >> 16), (unsigned)(h >> 8 & 255), (unsigned)(h & 255), c ? "" : TR("non dichiarato ", "not reported "), (unsigned)(c >> 16), (unsigned)(c >> 8 & 255), (unsigned)(c & 255)); txt(b, x, y, fM, C_YEL); y += 56;
      wrap(TR("Prova a spegnere del tutto il Tab5 e a riaccenderlo. Se non basta, fotografa questa schermata: da questi numeri si capisce cosa fare. Questa app non modifica il C6. Intanto lezioni, scramble e cronometro funzionano anche senza cubo.", "Try switching the Tab5 fully off and on. If that is not enough, take a photo of this screen: these numbers tell what to do. This app does not modify the C6. Meanwhile lessons, scrambles and the timer also work without a cube."), x, y, w, fM, C_DIM, 42);
      btn(x, by, land ? 330 : 240, 76, B_W + 16, TR("Riavvia e riprova", "Restart and retry")); btn(x + w - 370, by, 370, 76, B_W + 3, TR("Uso senza cubo", "Use without a cube"), 1); break; }
    case WZ_FAILC: {
      txt(TR("Trovato, ma non si collega", "Found, but it does not connect"), x, y, fB, C_RED); y += 72; const char *m;
      switch (bt.err) { case 4: m = TR("Questo GAN usa un protocollo pi\xC3\xB9 recente (Gen3 o Gen4), che questa versione non legge ancora.", "This GAN uses a newer protocol (Gen3 or Gen4) that this version does not read yet."); break;
        case 3: m = TR("Il collegamento c'\xC3\xA8, ma non riesco a decifrare i dati: la chiave dipende dall'indirizzo del cubo. Spegni e riaccendi il cubo, poi cercalo di nuovo.", "The link works, but the data cannot be decrypted: the key depends on the cube's address. Switch the cube off and on, then search again."); break;
        case 2: m = TR("Il cubo risponde, ma non trovo il servizio che mi aspetto. Riprova; se succede ancora, scegli l'altra marca o \"cerca tutto\".", "The cube answers, but the expected service is missing. Try again; if it happens again, choose the other brand or \"search for all\"."); break;
        default: m = TR("Il cubo si \xC3\xA8 addormentato o \xC3\xA8 gi\xC3\xA0 collegato a un altro dispositivo. Chiudi l'app sul telefono, gira una faccia e riprova subito.", "The cube fell asleep or is already connected to another device. Close the phone app, turn a face and try again right away."); }
      wrap(m, x, y, w, fM, C_CHALK, 42); btn(x, by, 280, 76, B_W + 10, TR("Indietro", "Back")); btn(x + w - 380, by, 380, 76, B_W + 11, TR("Riprova", "Try again"), 1); break; }
  }
}
static void wizTick() {
  if (page != PG_WIZ) return;
  if ((wz == WZ_FIND || wz == WZ_LINK) && (btStuck() || bt.st == BS_FAIL || (bt.st == BS_INIT && bt.lastCrash))) { wzGo(WZ_NOBT); return; }
  if (wz == WZ_FIND) {
    static uint32_t t = 0; if (millis() - t > 80) { t = millis(); dirty = true; }
    if (bt.st == BS_CONN) wzGo(WZ_LINK);
    if (bt.st == BS_SCAN && millis() - wzAt > 3500) { int k = -1, m = 0; for (int i = 0; i < bt.n; i++) if (!wzFam || bt.list[i].fam == wzFam) { k = i; m++; } if (m == 1) { btCmd('C', k); wzGo(WZ_LINK); } }      // uno solo: si collega da se'
  } else if (wz == WZ_LINK) {
    static uint8_t s = 0; if (s != bt.step) { s = bt.step; dirty = true; }
    if (bt.st == BS_LOST) wzGo(WZ_FAILC); else if (bt.st == BS_LIVE && E.linked) { nudF = -1; setHold(Ori(), true); wzGo(WZ_CHECK); beep(1200, 120); }
  }
}
static void wizHandle(int id) {
  int k = id - B_W;
  if (k == 0 || k == 1 || k == 2) { wzFam = k == 0 ? FAM_GO : k == 1 ? FAM_GAN : FAM_ANY; wzGo(WZ_PREP); }
  else if (k == 3) { if (bt.st != BS_OFF && bt.st != BS_INIT) btCmd('X'); goPage(PG_HOME); toast(TR("Modo senza cubo: si pu\xC3\xB2 collegare quando vuoi", "No-cube mode: you can connect one any time")); }
  else if (k == 10) { if (bt.st != BS_OFF && bt.st != BS_INIT) btCmd('X'); wzGo(wz == WZ_PREP ? WZ_PICK : WZ_PREP); }
  else if (k == 11) wzFind();
  else if (k == 12) wzGo(WZ_RESET);
  else if (k == 13) { goPage(PG_HOME); toast(TR("Tutto pronto: buon divertimento!", "All set: have fun!")); }
  else if (k == 14) wzGo(WZ_CHECK);
  else if (k == 15) { btCmd('R'); E.c = SOLVED; wzGo(WZ_CHECK); }
#ifndef SC_SIM
  else if (k == 16) { btMark(false); cfgNow(); olrAppRestart(); }
#endif
  else if (k >= 20 && k < 28) { btCmd('C', k - 20); wzGo(WZ_LINK); }
}

// ---------------------------------------------------------------- cronometro
enum { TS_WAIT, TS_SCR, TS_READY, TS_INSP, TS_RUN, TS_DONE };
static int ts = TS_WAIT; static Cube tTarget, tStart; static uint32_t tInsp = 0, tRun = 0; static std::vector<TMove> tm_; static Solve tLast; static std::string tScr; static bool tMan = false, tArmed = false; static int tBeep = 0; static Split tSp;
static void scrAsk() { if (!E.linked) E.c = SOLVED; jobAsk(JB_PATH, E.c, tTarget); ts = TS_WAIT; fol.clear(); nudF = -1; dirty = true; }
static void newScramble() { tTarget = TwoPhase::randomCube(rnd32); tMan = !E.linked; scrAsk(); setHold(Ori()); }
static void timerReady() { if (cfg.inspect) { ts = TS_INSP; tInsp = millis(); tBeep = 0; } else ts = TS_READY; nudF = -1; dirty = true; }
static void finishSolve(uint32_t ms) {
  tLast.ms = ms; tLast.moves = tm_.size(); std::vector<FMove> v; for (auto &m : tm_) v.push_back(m.m); tSp = Split(); memset(tLast.ph, 0, sizeof tLast.ph);
  if (v.size()) { tSp = phaseSplit(tStart, v); uint32_t p = 0; bool ok = true; for (int i = 0; i < 4; i++) ok &= tSp.at[i] >= 0; if (ok) for (int i = 0; i < 4; i++) { uint32_t t = tSp.at[i] ? solveTime(tm_, tSp.at[i] - 1) : 0; if (i == 3) t = ms; if (t < p) t = p; tLast.ph[i] = t - p; p = t; } }
  solves.push_back(tLast); solvesSave(); csvAdd(tLast, tScr); ts = TS_DONE; dirty = true; beep(1500, 120); if (cfg.leds && E.linked) btCmd('L');
}
static void startRun(uint32_t ms) { tLast = Solve(); if (ts == TS_INSP) { uint32_t d = ms - tInsp; tLast.pen = d > 17000 ? 2 : d > 15000 ? 1 : 0; } tm_.clear(); tStart = tMan ? tTarget : E.c; tRun = ms; ts = TS_RUN; dirty = true; }
static uint32_t bestOf() { uint32_t b = 0; for (auto &s : solves) { uint32_t t = solveMs(s); if (t != 0xFFFFFFFF && (!b || t < b)) b = t; } return b; }
static Rc tRc;
static void timerFace() {                                      // solo le cifre
  Rc r = tRc; cv.fillRect(r.x, r.y, r.w, r.h, C_BG); int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
  if (ts == TS_INSP) { int s = (int)(millis() - tInsp) / 1000; int l = 15 - s; char b[8]; if (l > 0) snprintf(b, 8, "%d", l); else strcpy(b, l > -2 ? "+2" : "DNF"); if (l > 0 || l <= -2) txt(b, cx, cy, fT, l > 7 ? C_CHALK : l > 3 ? C_YEL : C_RED, textdatum_t::middle_center); else txt("+2", cx, cy, fA, C_RED, textdatum_t::middle_center); }
  else { uint32_t t = ts == TS_RUN ? millis() - tRun : ts == TS_DONE ? tLast.ms : 0; std::string s = ts == TS_DONE && tLast.pen == 2 ? "DNF" : fmtMs(ts == TS_DONE ? solveMs(tLast) : t); if (ts == TS_RUN) s.pop_back(); if (tArmed) s = "0.00"; txt(s, cx, cy, fT, tArmed ? C_GRN : ts == TS_RUN ? C_YEL : ts == TS_DONE ? C_GRN : C_LINE, textdatum_t::middle_center); }
}
static void statRow(int x, int y, int w) {
  const char *n[4] = {TR("Migliore", "Best"), TR("Media 5", "Avg 5"), TR("Media 12", "Avg 12"), TR("Risolti", "Solves")}; std::string v[4] = {fmtMs(bestOf(), true), fmtMs(avgOf(solves, 5), true), fmtMs(avgOf(solves, 12), true), std::to_string(solves.size())};
  for (int i = 0; i < 4; i++) { int c = x + w * (2 * i + 1) / 8; txt(n[i], c, y, fS, C_DIM, textdatum_t::top_center); txt(v[i], c, y + 32, fM, C_CHALK, textdatum_t::top_center); }
}
static void drawTimer() {
  bool run = ts == TS_RUN; noHome = run; header(TR("Cronometro", "Timer")); noHome = false; cubeAt({RA.x, RA.y, RA.w, RA.h - 84}); if (!run) holdHint(RA.x, RA.y + RA.h - 74, RA.w); else { char b[50]; float s = (millis() - tRun) / 1000.0f; snprintf(b, 50, TR("%d mosse", "%d moves"), (int)tm_.size()); (void)s; if (!tMan) txt(b, RA.x + RA.w / 2, RA.y + RA.h - 60, fM, C_DIM, textdatum_t::top_center); }
  int x = RB.x + 6, w = RB.w - 12, y = RB.y, by = RB.y + RB.h - 78, sy = by - 92; const char *msg = ""; uint16_t mc = C_DIM; std::string dyn;
  if (ts == TS_WAIT) { if (!TwoPhase::ready) { char b[80]; snprintf(b, 80, TR("Preparo il calcolatore di scramble... %d%%", "Preparing the scramble engine... %d%%"), (int)TwoPhase::progress); dyn = b; } else dyn = TR("Calcolo uno scramble...", "Computing a scramble..."); wrap(dyn.c_str(), x, y, w, fM, C_DIM, 40); y += 60; }
  if ((ts == TS_SCR || (tMan && (ts == TS_READY || ts == TS_INSP))) && fol.tr.size()) { int H = sy - y - 60 - 150; y = tokens(fol, x, y, w, H > 240 ? 240 : H < 120 ? 120 : H, true) + 2;
    if (tMan) msg = TR("Mescola il cubo cos\xC3\xAC, poi tocca qui o premi SPAZIO", "Scramble your cube like this, then touch here or press SPACE"); else if (fol.off()) { dyn = std::string(TR("Ops: torna indietro con  ", "Oops: go back with  ")) + fol.undo(); msg = dyn.c_str(); mc = C_RED; } else { dyn = moveWords(fol.tr[fol.i].t); msg = dyn.c_str(); mc = C_YEL; } }
  if (ts == TS_READY) msg = tMan ? TR("Tocca per partire", "Touch to start") : TR("Mescolato! Il tempo parte alla prima mossa", "Scrambled! Time starts at your first move"); if (ts == TS_INSP) msg = tMan ? TR("Ispezione: tocca per partire", "Inspection: touch to start") : TR("Ispezione: guarda il cubo, parte alla prima mossa", "Inspection: study the cube, time starts at your first move"); if (ts == TS_READY || ts == TS_INSP) mc = C_GRN;
  if (ts == TS_RUN) msg = tMan ? TR("Tocca per fermare", "Touch to stop") : ""; if (ts == TS_DONE) { if (!tMan && tLast.moves) { char b[100]; snprintf(b, 100, TR("%d mosse   %.1f al secondo", "%d moves   %.1f per second"), tLast.moves, tLast.ms ? tLast.moves * 1000.0 / tLast.ms : 0.0); dyn = b; msg = dyn.c_str(); } else msg = TR("Fatto!", "Done!"); mc = C_CHALK; }
  y = wrap(msg, x, y + 6, w, fM, mc, 40) + 4; if (ts == TS_DONE && tLast.ph[0] + tLast.ph[1] + tLast.ph[2] + tLast.ph[3]) {
    const char *n[4] = {TR("Croce", "Cross"), "F2L", "OLL", "PLL"}; static const uint16_t pc[4] = {STK[0], STK[5], STK[3], STK[2]}; int bx = x; for (int i = 0; i < 4; i++) { int bw = (int)((uint64_t)tLast.ph[i] * w / (tLast.ms ? tLast.ms : 1)); if (bx + bw > x + w) bw = x + w - bx; if (bw > 2) cv.fillRect(bx, y + 6, bw - 2, 18, pc[i]); bx += bw; cv.fillRect(x + w * i / 4, y + 42, 16, 16, pc[i]); txt(std::string(n[i]) + " " + fmtMs(tLast.ph[i]), x + w * i / 4 + 22, y + 34, fS, C_CHALK); } y += 74; }
  tRc = {x, y, w, sy - y - 6}; if (tRc.h < 60) tRc.h = 60; timerFace(); if (!run) statRow(x, sy, w);
  if (tMan && ts != TS_WAIT && ts != TS_DONE) btns.push_back({(int16_t)RB.x, (int16_t)RB.y, (int16_t)RB.w, (int16_t)(RB.h - 84), B_T + 9});
  int g = 12, bw = (w - 3 * g) / 4; if (run) { btn(x, by, 240, 74, B_T + 5, TR("Annulla", "Cancel")); }
  else { btn(x, by, bw * 2 + g, 74, B_T, ts == TS_DONE ? TR("Prossimo scramble", "Next scramble") : TR("Altro scramble", "New scramble"), ts == TS_DONE ? 1 : 0); bool d = ts == TS_DONE; btn(x + 2 * (bw + g), by, bw, 74, B_T + 1, tLast.pen == 1 && d ? TR("Togli +2", "Undo +2") : "+2", d ? 0 : 4); btn(x + 3 * (bw + g), by, bw, 74, B_T + 3, TR("Elimina", "Delete"), d ? 0 : 4); }
}
static void timerTick() {
  if (page != PG_TIMER) return;
  if (ts == TS_WAIT) { static int pr = -1; if (!TwoPhase::ready) { if (pr != TwoPhase::progress / 5) { pr = TwoPhase::progress / 5; dirty = true; } }
    if (jobReady() && job.kind == JB_PATH) { if (jobN < 0) { newScramble(); return; } if (!tMan && job.a != E.c) { scrAsk(); return; } fol.start(E.c, Ori(), jobMv, jobN); tScr = fol.alg(); if (tMan) { E.c = tTarget; } ts = TS_SCR; if (!tMan) setNudge(); if (!fol.tr.size()) newScramble(); dirty = true; } }
  if (ts == TS_INSP) { int s = (millis() - tInsp) / 1000; static int ls = -1; if (s != ls) { ls = s; dirtyLive = true; if (s == 8 || s == 12) beep(s == 8 ? 900 : 1300, 150); } }
  if (ts == TS_RUN) dirtyLive = true;
}
static void timerTap() { uint32_t t = millis(); if (!tMan) return; if (ts == TS_SCR) timerReady(); else if (ts == TS_READY || ts == TS_INSP) startRun(t); else if (ts == TS_RUN) { uint32_t d = t - tRun; if (d > 300) { finishSolve(d); E.c = SOLVED; } } else if (ts == TS_DONE) newScramble(); }
static void timerMove(int f, int p, uint32_t ms, uint32_t cms) {
  if (tMan) return;
  if (ts == TS_SCR) { bool off0 = fol.off(); fol.move(E.c, f, p, ms); if (fol.done()) { beep(1000, 120); timerReady(); } else { if (fol.off() && !off0) beep(300, 120); setNudge(); if (fol.dev.size() > 4) { toast(TR("Ricalcolo lo scramble da qui", "Recomputing the scramble from here")); scrAsk(); } } }
  else if (ts == TS_READY || ts == TS_INSP) { E.c = cubeMul(E.c, cubeInv(MOVE_Q[f])); if (p == 3) turn(E.c, f, 2); startRun(ms); turn(E.c, f, p); tm_.push_back({{(uint8_t)f, (uint8_t)p}, ms, cms}); }
  else if (ts == TS_RUN) { tm_.push_back({{(uint8_t)f, (uint8_t)p}, ms, cms}); if (E.c == SOLVED) finishSolve(solveTime(tm_, tm_.size() - 1)); }
  dirty = true;
}

// ---------------------------------------------------------------- lezioni guidate
enum { GP_ASK, GP_MIX, GP_PLAN, GP_STEP };
static int gMeth = MT_LBL, gp = GP_ASK, gDone = 0; static GStep gs; static bool gPraise = false; static int gFlip = 0; static int gUp = -1;       // gFlip: 1 = il cubo va capovolto adesso, 2 = solo come tenerlo; gUp: colore che stava sopra
static Ori gHold() { return gMeth == MT_LBL && lblUp(lblStage(E.c)) ? guideHoldW(0) : guideHold(0); }
static void gPlan() { jobAsk(JB_PLAN, E.c, SOLVED, gMeth); gp = GP_PLAN; fol.clear(); nudF = -1; dirty = true; }
static void guideOpen(int m) { gMeth = m; gPraise = false; gFlip = 0; gUp = -1; fol.clear(); nudF = -1; setHold(gHold()); goPage(PG_GUIDE); if (E.c == SOLVED) { gp = GP_ASK; } else gPlan(); }
static const char *gStageName(int m, int s) {
  static const char *a[2][7] = {{"Croce bianca", "Angoli bianchi", "Secondo strato", "Croce gialla", "Spigoli gialli", "Angoli al loro posto", "Angoli girati"}, {"White cross", "White corners", "Second layer", "Yellow cross", "Yellow edges", "Corners in place", "Corners twisted"}};
  static const char *b[2][4] = {{"Croce", "F2L", "OLL", "PLL"}, {"Cross", "F2L", "OLL", "PLL"}}; return m == MT_LBL ? a[langEn][s] : b[langEn][s];
}
static std::string gText() {
  std::string s; const char *A = gs.pa >= 0 ? faceLow(gs.pa) : "", *B = gs.pb >= 0 ? faceLow(gs.pb) : "";
  if (gMeth == MT_LBL) switch (gs.stage) {
    case LS_CROSS: s = TR("Tieni il bianco sopra: portiamo in alto i quattro spigoli bianchi, ognuno sopra il centro del suo colore. Ora tocca allo spigolo bianco e @B.", "Keep white on top: we bring the four white edges up, each one above the centre of its colour. Now the white and @B edge."); break;
    case LS_CORN: s = gs.kind == 2 ? TR("Questo angolo bianco \xC3\xA8 gi\xC3\xA0 in alto ma nel posto sbagliato: prima lo mandiamo gi\xC3\xB9.", "This white corner is already on top but in the wrong place: first we send it down.") : TR("Angolo bianco, @A e @B. Si gira la faccia sotto finch\xC3\xA9 l'angolo sta proprio sotto al suo posto, poi si ripete R' D' R D finch\xC3\xA9 sale con il bianco in alto.", "White, @A and @B corner. Turn the bottom until it sits right under its place, then repeat R' D' R D until it comes up with white on top."); break;
    case LS_MID: s = gs.kind == 2 ? TR("Lo spigolo che ci serve \xC3\xA8 gi\xC3\xA0 nello strato di mezzo, ma sbagliato: lo mandiamo su, poi lo rimettiamo giusto.", "The edge we need is already in the middle layer, but wrong: we send it up, then put it back correctly.") : gs.kind == 0 ? TR("Spigolo @A e @B: dallo strato sopra scende a DESTRA. Si allontana dal suo posto, poi rientra insieme al suo angolo.", "@A and @B edge: from the top layer it drops to the RIGHT. It moves away from its place, then comes back with its corner.") : TR("Spigolo @A e @B: dallo strato sopra scende a SINISTRA. \xC3\x88 la stessa idea allo specchio.", "@A and @B edge: from the top layer it drops to the LEFT. The same idea, mirrored."); break;
    case LS_YCROSS: s = TR("Ora il giallo: vogliamo una croce sopra, senza badare agli angoli. Dal punto alla L, poi alla riga, poi alla croce: la formula \xC3\xA8 sempre la stessa. Ripetizioni che mancano: ", "Now yellow: we want a cross on top, ignoring the corners. From dot to L, then line, then cross: always the same formula. Repetitions left: "); s += std::to_string(gs.kind + 1) + "."; break;
    case LS_YEDGE: s = TR("Gli spigoli gialli devono combaciare con i centri di lato. Questa formula ne fa girare tre in tondo. Ripetizioni che mancano: ", "The yellow edges must match the side centres. This formula cycles three of them. Repetitions left: "); s += std::to_string(gs.kind + 1) + "."; break;
    case LS_YPOS: s = TR("Mettiamo ogni angolo giallo nel suo posto, anche se \xC3\xA8 girato male. La formula ne scambia tre e lascia fermo quello davanti a destra. Ripetizioni che mancano: ", "We put every yellow corner in its place, even if twisted. The formula cycles three and leaves the front-right one alone. Repetitions left: "); s += std::to_string(gs.kind + 1) + "."; break;
    case LS_YORI: s = TR("Ultimi quattro angoli, con il bianco di nuovo in alto. Si ripete R U R' U' finch\xC3\xA9 l'angolo in basso davanti a destra ha il giallo sotto, poi si gira SOLO la faccia sotto per portare l'angolo dopo. A met\xC3\xA0 il cubo sembra rovinato: \xC3\xA8 normale, si aggiusta alla fine.", "Last four corners, with white back on top. Repeat R U R' U' until the bottom front-right corner has yellow facing down, then turn ONLY the bottom face to bring the next corner. Halfway the cube looks broken: that is normal, it fixes itself at the end."); break; }
  else switch (gs.stage) {
    case CS_CROSS: s = TR("Croce bianca in una volta sola: questa \xC3\xA8 la strada pi\xC3\xB9 corta. Prima di partire, prova a vedere tutte le mosse a occhi chiusi.", "White cross in one go: this is the shortest way. Before starting, try to picture every move with your eyes closed."); break;
    case CS_F2L: s = gs.kind ? TR("La coppia @A e @B ha un pezzo chiuso in un posto sbagliato: prima lo liberiamo.", "The @A and @B pair has a piece stuck in the wrong place: first we free it.") : TR("Coppia @A e @B: l'angolo bianco e il suo spigolo si uniscono sopra e scendono insieme.", "@A and @B pair: the white corner and its edge join on top and drop in together."); break;
    case CS_OLL: s = std::string(TR("Riconosciuto: ", "Recognised: ")) + gs.name + TR(". Con questa formula tutta la faccia sopra diventa gialla.", ". This formula turns the whole top face yellow."); break;
    case CS_PLL: s = gs.kind ? TR("Manca solo un giro della faccia sopra!", "Just one turn of the top face left!") : std::string(TR("Riconosciuto: PLL ", "Recognised: PLL ")) + gs.name + TR(". Rimette in ordine i pezzi gialli e il cubo \xC3\xA8 finito.", ". It sorts the yellow pieces and the cube is done."); break; }
  s = repl(repl(s, "@A", A), "@B", B); if (s.size() && s[0] >= 'a' && s[0] <= 'z') s[0] -= 32; return s;
}
static void drawFollowBox(int x, int y, int w, int maxH) {        // formula, consiglio, eventuale correzione
  int ye = tokens(fol, x, y, w, maxH - 96, true); std::string h; uint16_t c = C_YEL;
  if (fol.off()) { h = std::string(TR("Ops: torna indietro con  ", "Oops: go back with  ")) + fol.undo(); c = C_RED; } else if (fol.i < (int)fol.tr.size()) h = moveWords(fol.tr[fol.i].t);
  wrap(h.c_str(), x, ye + 8, w, fM, c, 40);
}
static void drawGuide() {
  header(gMeth == MT_LBL ? TR("Metodo a strati", "Layer method") : TR("Metodo CFOP", "CFOP method")); cubeAt({RA.x, RA.y, RA.w, RA.h - 84}); holdHint(RA.x, RA.y + RA.h - 74, RA.w);
  int x = RB.x + 6, w = RB.w - 12, y = RB.y, by = RB.y + RB.h - 78, n = gMeth == MT_LBL ? 7 : 4, cur = gp == GP_STEP ? gs.stage : gp == GP_PLAN ? (gMeth == MT_LBL ? lblStage(E.c) : cfopStage(E.c)) : -1;
  for (int i = 0; i < n; i++) { int bx = x + i * w / n; cv.fillRoundRect(bx, y, w / n - 8, 14, 7, i < cur ? C_GRN : i == cur ? C_YEL : C_PAN2); } y += 28;
  if (gp == GP_ASK) {
    txt(gPraise ? TR("Cubo risolto! Bravo!", "Cube solved! Well done!") : TR("Il cubo \xC3\xA8 risolto", "The cube is solved"), x, y, fB, C_GRN); y += 68;
    wrap(gPraise ? TR("Rifallo: dopo qualche volta le mani si ricordano da sole. Vuoi mescolare e ricominciare?", "Do it again: after a few times your hands remember on their own. Scramble and start over?") : TR("Prima lo mescoliamo insieme, poi ti accompagno passo per passo fino alla fine. Se sbagli una mossa ti dico come tornare indietro.", "First we scramble it together, then I walk you through every step to the end. If you make a wrong move I tell you how to go back."), x, y, w, fM, C_CHALK, 42);
    btn(x, by, 420, 76, B_G, TR("Mescola e inizia", "Scramble and start"), 1); return; }
  if (gp == GP_PLAN || (gp == GP_MIX && !fol.on)) { char b[90]; if (gp == GP_MIX && !TwoPhase::ready) snprintf(b, 90, TR("Preparo il calcolatore... %d%%", "Preparing the engine... %d%%"), (int)TwoPhase::progress); else snprintf(b, 90, "%s", TR("Guardo il cubo...", "Looking at the cube...")); txt(b, x, y + 20, fM, C_DIM); return; }
  if (gp == GP_MIX) { txt(TR("Mescoliamo", "Let's scramble"), x, y, fB, C_CHALK); y += 64; drawFollowBox(x, y, w, by - y - 10); }
  else { char b[70]; snprintf(b, 70, "%d. %s", gs.stage + 1, gStageName(gMeth, gs.stage)); txt(b, x, y, fB, C_CHALK); y += 62; if (gFlip) { std::string f = repl(repl(gFlip == 1 ? TR("Capovolgi il cubo: ora tieni il @U sopra e il @F davanti.", "Flip the cube over: now hold @U on top and @F in front.") : TR("Tieni il @U sopra e il @F davanti.", "Hold @U on top and @F in front."), "@U", faceName(gs.hold.f[FU])), "@F", faceName(gs.hold.f[FF])); y = wrap(f.c_str(), x, y, w, fM, C_YEL, 40) + 8; } std::string g = gText(); bool big = wrap(g.c_str(), 0, y, w, fM, 0, 40, false) + 74 * (fol.tr.size() > 11 ? 2 : 1) + 112 < by; y = wrap(g.c_str(), x, y, w, big ? fM : fS, C_CHALK, big ? 40 : 33) + 12; drawFollowBox(x, y, w, by - y - 6); }
  if (!E.linked) { btn(x, by, 330, 76, B_G + 1, TR("Fai la mossa", "Do the move"), 1); btn(x + 346, by, 270, 76, B_G + 2, TR("Fai tutto", "Do them all")); } else if (gp == GP_STEP) { btn(x, by, 330, 76, B_G + 3, TR("Riparti da qui", "Restart from here"), fol.off() ? 1 : 0); if (land) txt(TR("Aspetto la tua mossa sul cubo", "Waiting for your move on the cube"), x + 350, by + 38, fS, C_DIM, textdatum_t::middle_left); }
}
static void gStepDone() { if (gp == GP_MIX) { gUp = GW; setHold(gHold()); gPlan(); return; } if (E.c == SOLVED) { gp = GP_ASK; gPraise = true; nudF = -1; beep(1500, 200); if (cfg.leds && E.linked) btCmd('L'); dirty = true; } else { beep(1100, 80); gPlan(); } }
static bool autoRun = false; static uint32_t autoAt = 0;
static void virtStep() {                                       // cubo sullo schermo: esegue il passo scritto
  if (E.linked || !fol.on || fol.done()) return; Tok t = fol.tr[fol.i].t; for (int k = 0; k < t.n; k++) { turn(E.c, t.f[k], t.p[k]); cubeAnim(t.f[k], t.p[k]); fol.move(E.c, t.f[k], t.p[k], millis()); }
}
static void guideTick() {
  if (page != PG_GUIDE) return;
  if (gp == GP_PLAN && jobReady() && job.kind == JB_PLAN) { if (job.a != E.c) { gPlan(); return; } gs = jobPlan; if (gs.alg.empty()) { gp = GP_ASK; dirty = true; return; } gFlip = gUp == gs.hold.f[FU] ? 0 : gUp >= 0 && gMeth == MT_LBL ? 1 : 2; gUp = gs.hold.f[FU]; fol.start(E.c, gs.hold, gs.alg); setHold(fol.hold()); gp = GP_STEP; setNudge(); dirty = true; }
  if (gp == GP_MIX && !fol.on) { static int pr = -1; if (pr != TwoPhase::progress) { pr = TwoPhase::progress; dirty = true; } if (jobReady() && job.kind == JB_PATH) { if (jobN <= 0 || job.a != E.c) { jobAsk(JB_PATH, E.c, tTarget); return; } fol.start(E.c, Ori(), jobMv, jobN); setNudge(); dirty = true; } }
}
static void folMove(int f, int p, uint32_t ms) { bool o = fol.off(); fol.move(E.c, f, p, ms); if (fol.off() && !o) beep(300, 120); setNudge(); setHold(fol.hold()); dirty = true; }
static void guideMove(int f, int p, uint32_t ms) { if (gp != GP_MIX && gp != GP_STEP) { if (gp == GP_ASK && E.c != SOLVED) { dirty = true; } return; } folMove(f, p, ms); if (fol.done()) gStepDone(); else if (gp == GP_STEP && E.c == SOLVED) gStepDone(); }

// ---------------------------------------------------------------- mosse (le lettere)
static void movesOpen() { fol.start(E.c, Ori(), "R R' L L' U U' D D' F F' B B' R2 R2 U2 U2 F2 F2"); setHold(Ori()); setNudge(); goPage(PG_MOVES); }
static void drawMoves() {
  header(TR("Le lettere delle mosse", "Move letters")); cubeAt({RA.x, RA.y, RA.w, RA.h - 84}); holdHint(RA.x, RA.y + RA.h - 74, RA.w); int x = RB.x + 6, w = RB.w - 12, y = RB.y, by = RB.y + RB.h - 78;
  y = wrap(TR("Ogni lettera \xC3\xA8 una faccia: R destra, L sinistra, U sopra, D sotto, F davanti, B dietro. Lettera sola: senso orario, come guardando quella faccia. Con l'apostrofo: antiorario. Con il 2: mezzo giro.", "Each letter is a face: R right, L left, U up, D down, F front, B back. Letter alone: clockwise, as if looking at that face. With an apostrophe: counter-clockwise. With a 2: half turn."), x, y, w, fS, C_CHALK, 33) + 16;
  if (fol.done()) { txt(TR("Le sai tutte!", "You know them all!"), x, y, fB, C_GRN); btn(x, by, 330, 76, B_G + 5, TR("Ricomincia", "Start over")); } else { drawFollowBox(x, y, w, by - y - 6); if (!E.linked) btn(x, by, 330, 76, B_G + 1, TR("Fai la mossa", "Do the move"), 1); }
}

// ---------------------------------------------------------------- Roux
static int rxTab = 0;
static void drawRoux() {
  header(TR("Metodo Roux", "Roux method")); Ori h = guideHold(0); int st = rouxStage(E.c, &h); if (st && st < 4) setHold(h); cubeAt({RA.x, RA.y, RA.w, RA.h - 84}); holdHint(RA.x, RA.y + RA.h - 74, RA.w);
  int x = RB.x + 6, w = RB.w - 12, y = RB.y; const char *n[4] = {TR("1. Blocco sinistro", "1. Left block"), TR("2. Blocco destro", "2. Right block"), "3. CMLL", "4. LSE"};
  int bw = (w - 12) / 2; for (int i = 0; i < 4; i++) { int X = x + (i & 1) * (bw + 12), Y = y + (i >> 1) * 74; btn(X, Y, bw, 64, B_S + 10 + i, n[i], i == rxTab ? 5 : 0); if (i < st) cv.fillCircle(X + bw - 26, Y + 32, 10, C_GRN); } y += 160;
  const char *t[4] = {TR("Costruisci un blocco 1x2x3 in basso a sinistra: il centro di sinistra, tre spigoli e due angoli, tutti in accordo. Non c'\xC3\xA8 una formula: si uniscono prima uno spigolo e un angolo, poi si aggiungono gli altri. Obiettivo: meno di 10 mosse.", "Build a 1x2x3 block at the bottom left: the left centre, three edges and two corners, all matching. There is no formula: join one edge and one corner first, then add the others. Goal: under 10 moves."),
    TR("Fai lo stesso blocco a destra, senza rompere il primo: usa solo R, r, U e M. Le due colonne in mezzo restano libere: \xC3\xA8 il segreto del Roux, niente giri del cubo in mano.", "Build the same block on the right without breaking the first: use only R, r, U and M. The two middle columns stay free: that is Roux's secret, no cube rotations."),
    TR("Una formula sola per orientare e mettere a posto i quattro angoli sopra, senza badare agli spigoli. Per cominciare bastano due passi: R U R' U R U2 R' (Sune) per girarli, poi R U R' F' R U R' U' R' F R2 U' R' per scambiarli.", "One formula to orient and place the four top corners, ignoring the edges. To begin, two steps are enough: R U R' U R U2 R' (Sune) to twist them, then R U R' F' R U R' U' R' F R2 U' R' to swap them."),
    TR("Restano sei spigoli e si usano solo M e U. Prima li orienti (M' U M'), poi metti a posto sinistra e destra, infine lo strato in mezzo (M2 U2 M2).", "Six edges are left and only M and U are used. First orient them (M' U M'), then place left and right, finally the middle layer (M2 U2 M2).")};
  y = wrap(t[rxTab], x, y, w, fM, C_CHALK, 41) + 14; const char *s = st >= 4 ? TR("Cubo risolto.", "Cube solved.") : st == 0 ? TR("Sul tuo cubo non vedo ancora un blocco.", "I cannot see a block on your cube yet.") : st == 1 ? TR("Vedo il primo blocco: ottimo!", "I can see the first block: great!") : st == 2 ? TR("Due blocchi fatti: tocca agli angoli.", "Two blocks done: corners next.") : TR("Angoli a posto: restano gli ultimi sei spigoli.", "Corners done: the last six edges are left."); wrap(s, x, y, w, fM, st ? C_GRN : C_DIM, 41);
}

// ---------------------------------------------------------------- casi OLL e PLL
static int csTab = 1, csTop = 0, csSel = 0, csp = 0; static bool csRnd = false, csShow = true; static uint32_t csT0 = 0, csRec = 0, csExe = 0; static int csOk = 0; static uint32_t csBest = 0; static Cube csTarget;
enum { CP_VIEW, CP_WAIT, CP_SET, CP_DO, CP_END };
static int csN() { return csTab ? 21 : 57; }
static const AlgCase &csC(int i) { return csTab ? PLLS[i] : OLLS[i]; }
static Cube caseState(const char *alg) { return cubeInv(algTo(SOLVED, guideHold(0), alg)); }
static int csCols() { return land ? 7 : 4; } static int csRows() { return land ? 3 : 5; }
static void drawCases() {
  header(TR("Casi", "Cases")); int x = 20, y = HD + 6, w = SW - 40; btn(x, y, 200, 62, B_C, "PLL (21)", csTab ? 5 : 0); btn(x + 214, y, 200, 62, B_C + 1, "OLL (57)", csTab ? 0 : 5); btn(SW - 20 - 230, y, 230, 62, B_C + 2, TR("Uno a caso", "Random one"), 1);
  int cols = csCols(), rows = csRows(), per = cols * rows, cw = w / cols, top = y + 78, ch = (SH - top - 8 - (csN() > per ? 76 : 0)) / rows;
  for (int k = 0; k < per && csTop + k < csN(); k++) { int i = csTop + k, X = x + k % cols * cw, Y = top + k / cols * ch; panel(X, Y, cw - 10, ch - 10); if (focusId == B_CASE + i) cv.drawRoundRect(X - 2, Y - 2, cw - 6, ch - 6, 22, C_CHALK); int s = min(cw - 30, ch - 50); drawTop(caseState(csC(i).alg), X + (cw - 10 - s) / 2, Y + 4, s, !csTab); txt(csC(i).name, X + (cw - 10) / 2, Y + ch - 44, fS, C_CHALK, textdatum_t::top_center); btns.push_back({(int16_t)X, (int16_t)Y, (int16_t)(cw - 10), (int16_t)(ch - 10), B_CASE + i}); }
  if (csN() > per) { int by = SH - 76; btn(x, by, 200, 66, B_C + 3, TR("Precedenti", "Previous"), csTop ? 0 : 4); btn(SW - 220, by, 200, 66, B_C + 4, TR("Successivi", "Next"), csTop + per < csN() ? 0 : 4); char b[30]; snprintf(b, 30, "%d-%d / %d", csTop + 1, min(csTop + per, csN()), csN()); txt(b, SW / 2, by + 33, fM, C_DIM, textdatum_t::middle_center); }
}
static void caseOpen(int i, bool rnd) { csSel = i; csRnd = rnd; csShow = !rnd; csp = CP_VIEW; csTarget = caseState(csC(i).alg); fol.clear(); nudF = -1; setHold(guideHold(0)); goPage(PG_CASE); }
static void caseSetup() {
  if (E.c == csTarget) { csp = CP_DO; csT0 = millis(); fol.start(E.c, guideHold(0), csC(csSel).alg); dirty = true; return; }
  if (E.c == SOLVED) { Track tr; Cube c; Ori o = guideHold(0); trackAdd(tr, c, o, csC(csSel).alg); FMove m[64]; int n = 0; for (int i = (int)tr.size() - 1; i >= 0; i--) for (int k = tr[i].t.n - 1; k >= 0; k--) m[n++] = {tr[i].t.f[k], (uint8_t)((4 - tr[i].t.p[k]) & 3)}; fol.start(E.c, guideHold(0), m, n); csp = CP_SET; setNudge(); }
  else { jobAsk(JB_PATH, E.c, csTarget); csp = CP_WAIT; fol.clear(); }
  dirty = true;
}
static bool caseSolved() { if (!csTab) return ollDone(E.c, GW); for (int a = 0; a < 4; a++) { Cube k = E.c; turn(k, GY, a); if (k == SOLVED) return true; } return false; }
static void drawCase() {
  std::string t = csShow ? std::string(csTab ? "PLL " : "") + csC(csSel).name : std::string(TR("Che caso \xC3\xA8?", "Which case is it?")); header(t.c_str()); cubeAt({RA.x, RA.y, RA.w, RA.h - 84}); holdHint(RA.x, RA.y + RA.h - 74, RA.w);
  int x = RB.x + 6, w = RB.w - 12, y = RB.y, by = RB.y + RB.h - 78, s = land ? 190 : 210; bool hide = !csShow && csp != CP_END;
  drawTop(csTarget, x, y, s, !csTab); int tx = x + s + 24, tw = w - s - 24;
  if (csp == CP_VIEW) { wrap(TR("Tocca Prepara: ti dico come portare il tuo cubo in questo caso. Poi misuro quanto ci metti a riconoscerlo e a risolverlo.", "Touch Set up: I tell you how to bring your cube to this case. Then I time how long you take to recognise and solve it."), tx, y, tw, fS, C_CHALK, 34); }
  else if (csp == CP_WAIT) txt(TwoPhase::ready ? TR("Calcolo la strada...", "Finding the way...") : TR("Preparo il calcolatore...", "Preparing the engine..."), tx, y + 60, fM, C_DIM);
  else if (csp == CP_SET) wrap(TR("Prepara il cubo con queste mosse:", "Set up the cube with these moves:"), tx, y + 50, tw, fM, C_CHALK, 40);
  else if (csp == CP_DO) wrap(hide ? TR("Risolvilo! Se non lo ricordi, tocca Mostra.", "Solve it! If you do not remember, touch Show.") : TR("Ora la formula. Il tempo corre.", "Now the formula. The clock is running."), tx, y + 50, tw, fM, C_YEL, 40);
  else { char b[60]; txt(TR("Fatto!", "Done!"), tx, y, fB, C_GRN); snprintf(b, 60, TR("Riconoscere  %.2f s", "Recognise  %.2f s"), csRec / 1000.0); txt(b, tx, y + 62, fM, C_CHALK); snprintf(b, 60, TR("Eseguire  %.2f s", "Execute  %.2f s"), csExe / 1000.0); txt(b, tx, y + 102, fM, C_CHALK); if (csBest) { snprintf(b, 60, TR("Record  %.2f s", "Record  %.2f s"), csBest / 1000.0); txt(b, tx, y + 142, fM, C_YEL); } }
  y += s + 14; if (csp == CP_VIEW || csp == CP_END) { if (csShow || csp == CP_END) { Follow k; k.start(csTarget, guideHold(0), csC(csSel).alg); k.i = -1; k.on = true; int yy = y; { Fnt &fn = fB; int cx = x; for (auto &z : k.tr) { int zw = txtW(z.t.s, fn) + 14; if (cx + zw > x + w) { cx = x; yy += 56; } txt(z.t.s, cx, yy, fn, C_CHALK); cx += zw; } } } }
  else if (csp == CP_SET || (csp == CP_DO && !hide)) drawFollowBox(x, y, w, by - y - 6);
  int bw = (w - 24) / 3; if (csp == CP_VIEW) btn(x, by, bw, 74, B_C + 10, TR("Prepara", "Set up"), 1); else if (csp == CP_END) { btn(x, by, bw, 74, B_C + 10, TR("Ancora", "Again"), csRnd ? 0 : 1); } else if (!E.linked) btn(x, by, bw, 74, B_G + 1, TR("Fai la mossa", "Do the move"), 1);
  if (hide && csp != CP_SET) btn(x + bw + 12, by, bw, 74, B_C + 11, TR("Mostra", "Show")); else if (csp == CP_END) btn(x + bw + 12, by, bw, 74, B_C + 2, TR("Uno a caso", "Random one"), csRnd ? 1 : 0); btn(x + 2 * (bw + 12), by, bw, 74, B_C + 12, TR("Elenco", "List"));
}
static void caseMove(int f, int p, uint32_t ms) {
  if (csp == CP_SET) { folMove(f, p, ms); if (fol.done()) { beep(1000, 120); csp = CP_DO; csT0 = ms; csRec = 0; fol.start(E.c, guideHold(0), csC(csSel).alg); setHold(guideHold(0)); if (csShow) setNudge(); else nudF = -1; dirty = true; } }
  else if (csp == CP_DO) { if (!csRec) csRec = ms - csT0 ? ms - csT0 : 1; if (csShow) folMove(f, p, ms); else fol.move(E.c, f, p, ms); if (caseSolved()) { csExe = ms - csT0 - csRec; uint32_t t = csRec + csExe; if (!csBest || t < csBest) csBest = t; csOk++; csp = CP_END; nudF = -1; setHold(guideHold(0)); beep(1500, 150); } dirty = true; }
}
static void caseTick() { if (page == PG_CASE && csp == CP_WAIT && jobReady() && job.kind == JB_PATH) { if (job.a != E.c) { jobAsk(JB_PATH, E.c, csTarget); return; } fol.start(E.c, guideHold(0), jobMv, jobN); csp = CP_SET; if (!fol.tr.size()) { csp = CP_VIEW; } setNudge(); dirty = true; } }

// ---------------------------------------------------------------- menu, lezioni, tempi, impostazioni
static void card(Rc r, int id, const char *t, const char *d, uint16_t c) { panel(r.x, r.y, r.w, r.h, id == focusId ? C_CHALK : C_LINE); cv.fillRoundRect(r.x + 14, r.y + 18, 10, r.h - 36, 5, c); Fnt &f = txtW(t, fB) < r.w - 56 ? fB : fM; txt(t, r.x + 42, r.y + 14, f, C_CHALK); wrap(d, r.x + 42, r.y + 68, r.w - 60, fS, C_DIM, 31); btns.push_back({(int16_t)r.x, (int16_t)r.y, (int16_t)r.w, (int16_t)r.h, id}); }
static void drawHome() {
  header(FW_NAME, false); cubeAt(RA); int g = 14, w = (RB.w - g) / 2, h = (RB.h - 2 * g) / 3; struct { const char *t, *d; uint16_t c; } k[6] = {
    {TR("Cronometro", "Timer"), TR("Scramble guidato, ispezione, tempo automatico", "Guided scramble, inspection, automatic timing"), STK[3]}, {TR("Impara", "Learn"), TR("A strati, CFOP, Roux: passo per passo sul tuo cubo", "Layers, CFOP, Roux: step by step on your cube"), STK[2]}, {TR("Risolvi con me", "Solve with me"), TR("Dal cubo com'\xC3\xA8 adesso fino alla fine", "From the cube as it is now to the end"), STK[4]},
    {TR("Casi OLL e PLL", "OLL and PLL"), TR("Allenati: riconoscere ed eseguire", "Practice: recognise and execute"), STK[5]}, {TR("I miei tempi", "My times"), TR("Medie, record, andamento", "Averages, records, trend"), STK[0]}, {TR("Impostazioni", "Settings"), TR("Lingua, suoni, ispezione, schermo", "Language, sounds, inspection, screen"), STK[1]}};
  for (int i = 0; i < 6; i++) card({RB.x + (i & 1) * (w + g), RB.y + (i >> 1) * (h + g), w, h}, B_GO + i, k[i].t, k[i].d, k[i].c);
}
static void drawLearn() {
  header(TR("Impara", "Learn")); int g = 16, n = 4, x = 20, y = HD + 8, W = SW - 40, H = SH - y - 16; struct { const char *t, *d; uint16_t c; } k[4] = {
    {TR("1. Le lettere delle mosse", "1. Move letters"), TR("Da fare per prima, due minuti: cosa vogliono dire R, U', F2. Le provi una per una e il cubo ti dice se \xC3\xA8 giusta.", "Start here, two minutes: what R, U', F2 mean. You try them one by one and the cube tells you if it is right."), STK[0]},
    {TR("2. A strati", "2. Layer by layer"), TR("Per chi comincia. Sette tappe, poche formule corte: alla fine lo risolvi da solo. Il tuo cubo mi dice a che punto sei e io ti do il passo dopo.", "For beginners. Seven stages, a few short formulas: in the end you solve it on your own. Your cube tells me where you are and I give you the next step."), STK[2]},
    {TR("3. CFOP", "3. CFOP"), TR("Per andare veloci. Croce in un colpo, coppie F2L, poi il caso OLL e PLL riconosciuto da solo con la sua formula.", "To get fast. Cross in one go, F2L pairs, then your OLL and PLL case recognised automatically with its formula."), STK[3]},
    {TR("4. Roux", "4. Roux"), TR("Poche mosse e tanta fantasia: due blocchi, angoli, ultimi sei spigoli. Spiegazione delle tappe, e il tuo cubo segna quelle fatte.", "Few moves, lots of freedom: two blocks, corners, last six edges. The stages explained, and your cube ticks off the ones you have done."), STK[5]}};
  int w = land ? (W - g) / 2 : W, h = land ? (H - g) / 2 : (H - 3 * g) / 4; for (int i = 0; i < n; i++) card({x + (land ? (i & 1) * (w + g) : 0), y + (land ? i >> 1 : i) * (h + g), w, h}, B_L + i, k[i].t, k[i].d, k[i].c);
}
static int armDel = 0;
static void drawStats() {
  header(TR("I miei tempi", "My times")); int x = 24, w = SW - 48, y = HD + 10; statRow(x, y, w); y += 92; int by = SH - 88;
  if (solves.empty()) { wrap(TR("Ancora nessun tempo: vai al Cronometro e fai la prima risoluzione!", "No times yet: go to the Timer and do your first solve!"), x + 10, y + 30, w - 20, fM, C_DIM, 42); return; }
  int gh = land ? 190 : 260; panel(x, y, w, gh); int n = min((int)solves.size(), 50), f = solves.size() - n; uint32_t mx = 1, mn = 0xFFFFFFFF; for (int i = f; i < f + n; i++) { uint32_t t = solveMs(solves[i]); if (t == 0xFFFFFFFF) continue; mx = max(mx, t); mn = min(mn, t); } if (mn > mx) mn = 0; uint32_t sp = mx - mn < 1000 ? 1000 : mx - mn;
  auto Y = [&](uint32_t t) { return y + gh - 22 - (int)((uint64_t)(t - mn) * (gh - 44) / sp); }; int px = -1, py = 0, ax = -1, ay = 0; txt(fmtMs(mx), x + 14, y + 8, fS, C_DIM); txt(fmtMs(mn), x + 14, y + gh - 36, fS, C_DIM);
  for (int i = 0; i < n; i++) { int X = x + 130 + (n > 1 ? i * (w - 160) / (n - 1) : 0); uint32_t t = solveMs(solves[f + i]); if (t == 0xFFFFFFFF) continue; if (px >= 0) cv.drawLine(px, py, X, Y(t), C_LINE); px = X; py = Y(t); cv.fillCircle(X, py, 5, C_CHALK); uint32_t a = avgOf(solves, 5, f + i + 1); if (a && a != 0xFFFFFFFF) { int q = constrain(Y(a), y + 6, y + gh - 6); if (ax >= 0) cv.drawWideLine(ax, ay, X, q, 2, C_YEL); ax = X; ay = q; } } if (n >= 6) txt(TR("bianco: tempi   giallo: media 5", "white: times   yellow: average of 5"), x + w - 20, y + 8, fS, C_DIM, textdatum_t::top_right);
  y += gh + 12; uint64_t ph[4] = {0}; int pn = 0; for (auto &s : solves) if (s.ph[0] + s.ph[1] + s.ph[2] + s.ph[3]) { for (int k = 0; k < 4; k++) ph[k] += s.ph[k]; pn++; }
  if (pn) { const char *nm[4] = {TR("Croce", "Cross"), "F2L", "OLL", "PLL"}; txt(TR("Tempo medio per fase:", "Average per phase:"), x, y, fS, C_DIM); int X = x + 290; if (!land) { y += 36; X = x; } for (int k = 0; k < 4; k++) { std::string s = std::string(nm[k]) + " " + fmtMs(ph[k] / pn); txt(s, X, y, fS, C_CHALK); X += txtW(s.c_str(), fS) + 26; } y += 40; }
  int rows = (by - y) / 38, cols = land ? 2 : 1; for (int i = 0; i < rows * cols && i < (int)solves.size(); i++) { Solve &s = solves[solves.size() - 1 - i]; char b[90]; snprintf(b, 90, "%d.  %s%s", (int)solves.size() - i, fmtMs(solveMs(s)).c_str(), s.pen == 1 ? " (+2)" : ""); int X = x + (i / rows) * w / 2; txt(b, X, y + i % rows * 38, fS, C_CHALK); if (s.moves) { snprintf(b, 90, TR("%d mosse", "%d moves"), s.moves); txt(b, X + 260, y + i % rows * 38, fS, C_DIM); } }
  btn(x, by, 380, 74, B_S + 9, armDel ? TR("Sicuro? Tocca ancora", "Sure? Touch again") : TR("Cancella tutti i tempi", "Delete all times"), armDel ? 3 : 0); wrap(sdOk ? TR("Copia completa sulla SD: smartcube_tempi.csv", "Full copy on the SD card: smartcube_tempi.csv") : TR("Senza SD: ultimi 100 tempi", "No SD card: last 100 times"), x + 400, by + (land ? 22 : 6), w - 400, fS, C_DIM, 32);
}
static void drawSet() {
  header(TR("Impostazioni", "Settings")); int x = 24, W = SW - 48, y = HD + 10, cols = land ? 2 : 1, w = (W - (cols - 1) * 16) / cols, h = 86; std::string v[9]; const char *n[9] = {TR("Lingua", "Language"), TR("Luminosit\xC3\xA0", "Brightness"), TR("Volume", "Volume"), TR("Schermo che ruota", "Rotate screen"), TR("Ispezione 15 secondi", "15 second inspection"), TR("Il disegno segue il cubo", "Drawing follows the cube"), TR("Luci del cubo a fine giro", "Cube lights when solved"), TR("Cubo collegato", "Connected cube"), TR("Metti dritto il disegno", "Straighten the drawing")};
  v[0] = langEn ? "English" : "Italiano"; v[1] = std::to_string(cfg.bright * 100 / 255) + "%"; v[2] = cfg.vol ? std::to_string(cfg.vol * 100 / 250) + "%" : TR("muto", "off"); const char *yes = TR("s\xC3\xAC", "yes"), *no = "no"; v[3] = cfg.autoRot ? yes : no; v[4] = cfg.inspect ? yes : no; v[5] = cfg.follow ? yes : no; v[6] = cfg.leds ? yes : no; v[7] = E.linked ? TR("stacca", "disconnect") : TR("collega", "connect"); v[8] = follow3d() ? TR("tocca", "touch") : "-";
  for (int i = 0; i < 9; i++) { int X = x + i % cols * (w + 16), Y = y + i / cols * (h + 10); panel(X, Y, w, h, focusId == B_S + i ? C_CHALK : C_LINE); txt(n[i], X + 24, Y + h / 2 + 1, fM, C_CHALK, textdatum_t::middle_left); txt(v[i], X + w - 24, Y + h / 2 + 1, fM, C_YEL, textdatum_t::middle_right); btns.push_back({(int16_t)X, (int16_t)Y, (int16_t)w, (int16_t)h, B_S + i}); }
  y += (9 + cols - 1) / cols * (h + 10) + 6; char b[200]; uint32_t c = bt.cv; snprintf(b, 200, TR("%s %s - IU1OLR    Bluetooth: %s    Chip C6 %u.%u.%u%s%s", "%s %s - IU1OLR    Bluetooth: %s    C6 chip %u.%u.%u%s%s"), FW_NAME, FW_VERSION, bt.st == BS_OFF ? TR("spento", "off") : bt.st == BS_FAIL || btStuck() ? TR("non risponde", "not answering") : "ok", (unsigned)(c >> 16), (unsigned)(c >> 8 & 255), (unsigned)(c & 255), E.model[0] ? "    " : "", E.model); { int n = strlen(b); snprintf(b + n, sizeof b - n, "    %s %d ms", TR("disegno", "drawing"), (int)(cubeMs + .5f)); } wrap(b, x, y, W, fS, C_DIM, 32);
}

static void goPage(int p) {
  if (page == PG_TIMER && p != PG_TIMER) { ts = TS_WAIT; tArmed = false; } page = p; focusId = 0; autoRun = false; armDel = 0; nudF = -1; dirty = true;
  if (p == PG_HOME || p == PG_LEARN || p == PG_CASES) { fol.clear(); setHold(Ori()); }
  if (p == PG_TIMER) newScramble();
}
static void drawPage() {
  btns.clear(); cv.fillScreen(C_BG);
  switch (page) { case PG_HOME: drawHome(); break; case PG_WIZ: drawWiz(); break; case PG_TIMER: drawTimer(); break; case PG_LEARN: drawLearn(); break; case PG_GUIDE: drawGuide(); break; case PG_ROUX: drawRoux(); break; case PG_CASES: drawCases(); break; case PG_CASE: drawCase(); break; case PG_STATS: drawStats(); break; case PG_SET: drawSet(); break; case PG_MOVES: drawMoves(); break; }
  if (!toastS.empty()) { int w = min(txtW(toastS.c_str(), fM) + 60, SW - 40), x = (SW - w) / 2, y = SH - 96; cv.fillRoundRect(x, y, w, 70, 35, C_CHALK); txt(toastS, SW / 2, y + 36, txtW(toastS.c_str(), fM) < SW - 90 ? fM : fS, C_BLACK, textdatum_t::middle_center); }
}
static bool hasCube() { return page == PG_HOME || page == PG_TIMER || page == PG_GUIDE || page == PG_ROUX || page == PG_CASE || page == PG_MOVES || (page == PG_WIZ && wz == WZ_CHECK); }

static void handle(int id) {
  if (!id) return; beep(2400, 12); dirty = true;
  if (id != B_S + 9) armDel = 0;
  if (id == B_BACK) { if (page == PG_WIZ && (bt.st == BS_SCAN || bt.st == BS_IDLE)) btCmd('X'); goPage(page == PG_CASE ? PG_CASES : PG_HOME); return; }
#ifndef SC_SIM
  if (id == B_OLRHOME) { cfgNow(); btCmd('X'); delay(200); btMark(false); olrHomeGo(); return; }      // stacca il cubo e torna alla OLR OS
#endif
  if (id == B_PILL) { if (E.linked) { goPage(PG_WIZ); setHold(Ori()); wzGo(WZ_CHECK); } else { goPage(PG_WIZ); wzGo(btStuck() || bt.st == BS_FAIL ? WZ_NOBT : WZ_PICK); } return; }
  if (id >= B_CASE) { caseOpen(id - B_CASE, false); return; }
  if (id >= B_L && id < B_L + 4) { if (id == B_L) movesOpen(); else if (id == B_L + 3) { goPage(PG_ROUX); setHold(guideHold(0)); } else guideOpen(id - B_L - 1); return; }
  if (id >= B_W && id < B_W + 30 && page == PG_WIZ) { wizHandle(id); return; }
  if (id >= B_GO && id < B_GO + 6) { int k = id - B_GO; if (k == 2) guideOpen(MT_LBL); else { static const int P[] = {PG_TIMER, PG_LEARN, 0, PG_CASES, PG_STATS, PG_SET}; goPage(P[k]); } return; }
  switch (id) {
    case B_T: newScramble(); return;
    case B_T + 1: if (ts == TS_DONE && solves.size()) { tLast.pen = tLast.pen == 1 ? 0 : 1; solves.back() = tLast; solvesSave(); } return;
    case B_T + 3: if (ts == TS_DONE && solves.size()) { solves.pop_back(); solvesSave(); toast(TR("Tempo eliminato", "Time deleted")); newScramble(); } return;
    case B_T + 5: newScramble(); return;
    case B_T + 9: timerTap(); return;
    case B_G: tTarget = TwoPhase::randomCube(rnd32); jobAsk(JB_PATH, E.c, tTarget); gp = GP_MIX; gPraise = false; fol.clear(); setHold(Ori()); return;
    case B_G + 1: { bool w = fol.on && !fol.done(); virtStep(); setHold(fol.hold()); setNudge(); if (page == PG_GUIDE && w && fol.done()) gStepDone(); if (page == PG_CASE && w) { if (fol.done() && csp == CP_SET) { csp = CP_DO; csT0 = millis(); csRec = 0; fol.start(E.c, guideHold(0), csC(csSel).alg); setHold(guideHold(0)); setNudge(); } else if (csp == CP_DO) { if (!csRec) csRec = max(1u, (unsigned)(millis() - csT0)); if (caseSolved()) { csExe = millis() - csT0 - csRec; csp = CP_END; nudF = -1; } } } return; }
    case B_G + 2: autoRun = !autoRun; return;
    case B_G + 3: gPlan(); return;
    case B_G + 5: movesOpen(); return;
    case B_C: case B_C + 1: csTab = id == B_C; csTop = 0; return;
    case B_C + 2: { int i = rnd32() % csN(); if (i == csSel) i = (i + 1) % csN(); caseOpen(i, true); caseSetup(); return; }
    case B_C + 3: csTop = max(0, csTop - csCols() * csRows()); return;
    case B_C + 4: if (csTop + csCols() * csRows() < csN()) csTop += csCols() * csRows(); return;
    case B_C + 10: csBest = csp == CP_VIEW ? 0 : csBest; caseSetup(); return;
    case B_C + 11: csShow = true; setNudge(); return;
    case B_C + 12: goPage(PG_CASES); return;
  }
  if (id >= B_S + 10 && id < B_S + 14) { rxTab = id - B_S - 10; return; }
  if (id >= B_S && id <= B_S + 9) { switch (id - B_S) {
      case 0: cfg.lang = langEn = !langEn; break; case 1: cfg.bright = cfg.bright >= 250 ? 60 : min(255, cfg.bright + 39); scrBright(); break; case 2: cfg.vol = cfg.vol >= 250 ? 0 : cfg.vol + 50 > 250 ? 250 : (cfg.vol + 50) / 50 * 50; scrBright(); beep(1000, 100); break; case 3: cfg.autoRot = !cfg.autoRot; break; case 4: cfg.inspect = !cfg.inspect; break;
      case 5: cfg.follow = !cfg.follow; btCmd('O', cfg.follow); if (cfg.follow && !E.gyro) toast(TR("Serve un cubo con giroscopio: il 356 i Carry non l'ha", "Needs a cube with a gyroscope: the 356 i Carry has none")); break; case 6: cfg.leds = !cfg.leds; break;
      case 7: if (E.linked) { btCmd('X'); btSaveCube(nullptr); haveWant = false; E.linked = false; E.haveQ = false; } else { goPage(PG_WIZ); wzGo(WZ_PICK); } break; case 8: E.home = Quat(); E.haveQ = false; break;
      case 9: if (!armDel) armDel = 1; else { armDel = 0; solves.clear(); solvesSave(); } return; } cfgChanged(); }
}

// ---------------------------------------------------------------- quello che arriva dal cubo
static void onCube(CubeEv &e) {
  if (e.type == CE_MOVE) { turn(E.c, e.f, e.p); E.moves++; cubeAnim(e.f, e.p); if (page == PG_TIMER) timerMove(e.f, e.p, e.ms, e.cms); else if (page == PG_GUIDE) guideMove(e.f, e.p, e.ms); else if (page == PG_CASE) caseMove(e.f, e.p, e.ms); else if (page == PG_MOVES) folMove(e.f, e.p, e.ms); else if (page == PG_ROUX) dirty = true; }
  else if (e.type == CE_STATE) { if (e.c != E.c) { E.c = e.c; dirty = true;                 // qualche mossa persa per strada: vale lo stato del cubo
      if (page == PG_TIMER && !tMan) { if (ts == TS_SCR || ts == TS_WAIT) scrAsk(); else if (ts == TS_RUN && E.c == SOLVED) finishSolve(e.ms - tRun); } if (page == PG_GUIDE && (gp == GP_STEP || gp == GP_PLAN)) gPlan(); if (page == PG_GUIDE && gp == GP_MIX) { jobAsk(JB_PATH, E.c, tTarget); fol.clear(); } if (page == PG_CASE && (csp == CP_SET || csp == CP_DO)) caseSetup(); if (page == PG_MOVES) movesOpen(); } }
  else if (e.type == CE_BATT) { E.batt = e.v; dirty = true; }
  else if (e.type == CE_HW) { strncpy(E.model, e.s, 15); E.gyro = e.v; }
  else if (e.type == CE_QUAT) { E.gyro = true; Quat q = qNorm({e.q[0], e.q[1], e.q[2], e.q[3]}); if (!E.haveQ) { E.home = {-q.x, -q.y, -q.z, q.w}; E.haveQ = true; E.raw = Quat(); } Quat r = qMul(q, E.home); if (bt.fam == FAM_GO) r.y = -r.y; E.raw = qLerp(E.raw, r, .5f); dirtyLive = true; }
  else if (e.type == CE_LINK) { bool re = page != PG_WIZ; E.linked = true; E.haveQ = false; E.batt = -1; dirty = true; if (!e.v) { E.c = SOLVED; } if (re) toast(TR("Cubo collegato", "Cube connected")); if (page == PG_TIMER) newScramble(); else if (page == PG_GUIDE) { fol.clear(); if (E.c == SOLVED) gp = GP_ASK; else gPlan(); } else if (page == PG_CASE) { csp = CP_VIEW; fol.clear(); } else if (page == PG_MOVES) movesOpen(); }
  else if (e.type == CE_LOST) { E.linked = false; E.haveQ = false; toast(TR("Cubo addormentato: gira una faccia per risvegliarlo", "Cube asleep: turn a face to wake it up")); if (page == PG_TIMER) newScramble(); }
  else if (e.type == CE_BADSTATE) toast(TR("Stato del cubo non leggibile: azzeralo da risolto", "Cube state unreadable: reset it when solved"));
}
static void tick() { static bool said = false; if (!said && page != PG_WIZ && (btStuck() || bt.st == BS_FAIL)) { said = true; toast(TR("Il Bluetooth non risponde: tocca in alto a destra", "Bluetooth does not answer: touch top right")); }
  wizTick(); timerTick(); guideTick(); caseTick(); if (autoRun && millis() - autoAt > 420) { autoAt = millis(); if (E.linked || !(page == PG_GUIDE && (gp == GP_STEP || gp == GP_MIX || gp == GP_PLAN))) autoRun = false; else if (fol.on) { handle(B_G + 1); } } if (!toastS.empty() && millis() - toastAt > 4000) { toastS.clear(); dirty = true; } }

// tastiera: frecce e INVIO sui pulsanti, ESC menu, SPAZIO tempo / mossa; senza cubo le lettere U R F D L B girano le facce (maiuscola = antiorario)
static void key(uint8_t kc, char ch) {
  if (kc == 0x29) { handle(page == PG_HOME ? (olrHome() ? B_OLRHOME : 0) : B_BACK); return; } if (kc == 0x4F) focusMove(1, 0); else if (kc == 0x50) focusMove(-1, 0); else if (kc == 0x51) focusMove(0, 1); else if (kc == 0x52) focusMove(0, -1);
  else if (kc == 0x28) { if (focusId) handle(focusId); }
  else if (ch == ' ') { if (page == PG_TIMER) { if (tMan) timerTap(); else if (ts == TS_DONE) newScramble(); } else if (!E.linked) handle(B_G + 1); }
  else if (!E.linked && ch && strchr("urfdlbURFDLB", ch) && (page == PG_HOME || page == PG_GUIDE || page == PG_MOVES || page == PG_ROUX || page == PG_CASE)) { CubeEv e; e.type = CE_MOVE; bool inv = ch < 'a'; e.f = vHold.f[strchr(FCH, inv ? ch : ch - 32) - FCH]; e.p = inv ? 3 : 1; e.ms = millis(); onCube(e); }
}
