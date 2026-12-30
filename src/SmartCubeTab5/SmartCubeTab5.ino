/*
  SmartCube Tab5 v0.4.1  -  IU1OLR
  Smart cube Bluetooth sul M5Stack Tab5: scramble guidato, cronometro
  automatico, lezioni passo per passo (a strati, CFOP, Roux), casi OLL e PLL.

  Cubi: Rubik's Connected / GoCube, GAN "Gen2" (356 i Carry, i Carry S, 356 i3...).
  Funziona anche senza cubo Bluetooth (tempo col dito, lezioni sul cubo disegnato).

  File
    cube.h    il cubo e le formule      solver.h  strada piu' corta (scramble)
    guide.h   l'insegnante              algs.h    57 OLL e 21 PLL
    engine.h  segue le mosse, tempi     proto.h   messaggi dei cubi
    ble.h     Bluetooth                 app.h     impostazioni, lavori lunghi
    draw.h    disegno e cubo 3D         ui.h pages.h  schermate
    kbd.h     tastiera Tab5             fast_push.h   dalla OLR Suite Tab5
    fonts.h splash_image.h              GENERATI da tools/
    olr_sd.h    scheda SD, uguale in tutte le app Tab5
    olr_home.h  apre dalla OLR OS e ci torna (senza Home non fa nulla)

  Arduino IDE: scheda "M5Tab5" (core M5Stack 3.3.x), Flash 16 MB, PSRAM enabled,
  partizione "Huge APP", USB Mode "Hardware CDC" (le stesse degli altri progetti).
  Librerie: M5Unified, M5GFX, M5Unit-KEYBOARD.
*/
#include <M5Unified.h>
#include <M5UnitUnified.h>
#include <M5UnitUnifiedKEYBOARD.h>                              // va incluso QUI: con il solo __has_include di kbd.h Arduino non collega la libreria e la tastiera resta esclusa
#include "app.h"
#include "ble.h"
#include "pages.h"
#include "kbd.h"
#include "fast_push.h"
#include "splash_image.h"
OLR_APP("smartcube", "SmartCube", FW_VERSION)
SET_LOOP_TASK_STACK_SIZE(24 * 1024);

struct TEv { int16_t x, y; };
static QueueHandle_t tq = nullptr; static volatile float imuX = 0, imuY = 0, imuZ = 0;
static void inputTask(void *) {                                 // tocco e giroscopio, sempre pronti anche mentre si disegna
  uint32_t t = 0;
  for (;;) {
    M5.update(); auto d = M5.Touch.getDetail(); if (d.wasPressed()) { TEv e = {(int16_t)d.x, (int16_t)d.y}; xQueueSend(tq, &e, 0); }
    if (millis() - t > 200) { t = millis(); if (M5.Imu.isEnabled()) { float a, b, c; M5.Imu.update(); if (M5.Imu.getAccel(&a, &b, &c)) { imuX = a; imuY = b; imuZ = c; } } }
    vTaskDelay(pdMS_TO_TICKS(8));
  }
}
static void pushAll() { if (!FastPush::push(cv)) cv.pushSprite(0, 0); }
static void pushRc(const Rc &r) { if (r.w > 0 && !FastPush::push(cv, r.x, r.y, r.w, r.h)) { M5.Display.setClipRect(r.x, r.y, r.w, r.h); cv.pushSprite(0, 0); M5.Display.clearClipRect(); } }
static void setRot(int r) { cfg.rot = r; M5.Display.setRotation(r); cv.deleteSprite(); cv.createSprite(M5.Display.width(), M5.Display.height()); layout(); dirty = true; }
static void rotLoop() {                                         // si gira solo se la posizione resta ferma mezzo secondo
  static uint32_t t = 0; static int cand = -1; static uint32_t since = 0; if (!cfg.autoRot || millis() - t < 150) return; t = millis();
  if (page == PG_TIMER && (ts == TS_RUN || ts == TS_INSP)) return;
  float x = imuX, y = imuY; int r = -1; if (fabsf(imuZ) <= .8f) { if (fabsf(x) > fabsf(y) + .25f) r = x > 0 ? 3 : 1; else if (fabsf(y) > fabsf(x) + .25f) r = y > 0 ? 0 : 2; }      // come negli altri progetti Tab5
  if (r < 0 || r == cfg.rot) { cand = -1; return; } if (r != cand) { cand = r; since = millis(); return; } if (millis() - since > 500) { cand = -1; setRot(r); cfgChanged(); }
}
static void splash(const char *s, int pc) {
  cv.fillScreen(RGB(16, 16, 16)); float k = land ? 1.0f : SW / 1280.0f; int y = land ? 0 : (SH - 405) / 2; cv.drawJpg(SPLASH_JPG, sizeof SPLASH_JPG, 0, y, 0, 0, 0, 0, k, k);
  int x = land ? 722 : 60, w = land ? 480 : SW - 120, Y = land ? 560 : y + 450; txt(FW_VERSION, x + w, land ? 474 : Y - 6, fS, C_DIM, textdatum_t::top_right); cv.fillRoundRect(x, Y + 34, w, 10, 5, C_PAN2); cv.fillRoundRect(x, Y + 34, max(10, w * pc / 100), 10, 5, C_YEL); txt(s, x, Y - 4, fS, C_CHALK); pushAll();
}
void setup() {
  olrHomeBegin();                                                // al prossimo riavvio riparte la OLR OS (se c'e')
  auto mc = M5.config(); M5.begin(mc); Serial.begin(115200); cfgLoad();
  M5.Display.setRotation(cfg.rot); cv.setColorDepth(16); cv.setPsram(true); cv.createSprite(M5.Display.width(), M5.Display.height()); layout(); fontsBegin(); scrBright();
  splash(TR("Avvio...", "Starting..."), 20); uint32_t t0 = millis();
  btPrepare(); bt.lastCrash = btCrashed(); if (bt.lastCrash) btMark(false);
  xTaskCreatePinnedToCore(jobTask, "calcoli", 16384, nullptr, 1, nullptr, 0);
  splash(TR("Tastiera...", "Keyboard..."), 60); kbdBegin();
  setHold(Ori(), true); splash(TR("Pronto", "Ready"), 100); while (millis() - t0 < 2200) delay(20);
  tq = xQueueCreate(16, sizeof(TEv)); xTaskCreatePinnedToCore(inputTask, "input", 4096, nullptr, 4, nullptr, 1);
  if (bt.lastCrash) { bt.lastCrash = false; goPage(PG_WIZ); wzGo(WZ_NOBT); }                  // l'ultimo avvio si era fermato accendendo il Bluetooth
  else if (btLoadCube()) { btStart(); btCmd('S', 1); toast(TR("Cerco il tuo cubo: gira una faccia", "Looking for your cube: turn a face")); }
  else { goPage(PG_WIZ); wzGo(WZ_PICK); }
}
void loop() {
  static uint32_t tDraw = 0; static uint8_t st = 255; TEv e; CubeEv c;
  while (btNext(c)) onCube(c);
  while (xQueueReceive(tq, &e, 0) == pdTRUE) { focusId = 0; handle(hitBtn(e.x, e.y)); }
  kbdLoop(); tick(); rotLoop(); cfgLoop(); if (bt.st != st) { st = bt.st; dirty = true; }
  uint32_t now = millis(); bool an = animTick(); if (an) dirtyLive = true;
  if (dirty && now - tDraw >= 25) { dirty = dirtyLive = false; tDraw = now; drawPage(); pushAll(); }
  else if (dirtyLive && now - tDraw >= 33) {                    // solo il cubo e le cifre: molto piu' veloce
    dirtyLive = false; tDraw = now; if (!toastS.empty()) { drawPage(); pushAll(); }
    else { if (hasCube()) { cubeAt(cubeRc); pushRc(cubeRc); } if (page == PG_TIMER && (ts == TS_RUN || ts == TS_INSP)) { timerFace(); pushRc(tRc); } }
  }
  delay(2);
}
