// ============================================================================
//  app.h  -  SmartCube Tab5  -  IU1OLR
//  Versione, lingua, impostazioni, tempi salvati, lavori lunghi in un task.
// ============================================================================
#pragma once
#define FW_NAME    "SmartCube Tab5"
#define FW_VERSION "v0.4.1"
#define CSV_PATH   "/smartcube_tempi.csv"
#ifndef SC_SIM
#include <Arduino.h>
#include <Preferences.h>
#include <SD.h>
#include <SPI.h>
#include <M5Unified.h>
#include "olr_sd.h"
#define GUIDE_ALLOC(n) heap_caps_malloc(n, MALLOC_CAP_SPIRAM)
#define SOLVER_ALLOC(n) heap_caps_malloc(n, MALLOC_CAP_SPIRAM)
static void scYield() { static uint32_t t = 0; if (millis() - t > 40) { t = millis(); vTaskDelay(1); } }
#define SOLVER_YIELD() scYield()
#define GUIDE_YIELD() scYield()
static uint32_t rnd32() { return esp_random(); }
#endif
#include "cube.h"
#include "guide.h"
#include "solver.h"
#include "engine.h"

static bool langEn = false;
#define TR(it, en) (langEn ? (en) : (it))

struct Config {
  uint32_t magic = 0x53435431; uint8_t lang = 0, bright = 190, vol = 110, autoRot = 1, rot = 3, inspect = 1, follow = 0, leds = 1, seenHelp = 0, pad[7] = {0};
};
static Config cfg;
static std::vector<Solve> solves;                              // gli ultimi 200, dal piu' vecchio
static bool sdOk = false;

#ifndef SC_SIM
static uint32_t cfgAt = 0;
static void cfgChanged() { cfgAt = millis() | 1; }
static void cfgLoop() { if (cfgAt && millis() - cfgAt > 1500) { cfgAt = 0; Preferences p; p.begin("smartcube", false); p.putBytes("cfg", &cfg, sizeof cfg); p.end(); } }
static void cfgNow() { if (cfgAt) { cfgAt = 0; Preferences p; p.begin("smartcube", false); p.putBytes("cfg", &cfg, sizeof cfg); p.end(); } }      // prima di uscire verso la OLR Home
static void cfgLoad() {
  Preferences p; p.begin("smartcube", false); Config c; if (p.getBytes("cfg", &c, sizeof c) == sizeof c && c.magic == cfg.magic) cfg = c;
  size_t n = p.getBytesLength("solves"); if (n && n % sizeof(Solve) == 0) { solves.resize(n / sizeof(Solve)); p.getBytes("solves", solves.data(), n); } p.end(); langEn = cfg.lang;
  sdOk = olrSdBegin();
}
static void solvesSave() {
  if (solves.size() > 100) solves.erase(solves.begin(), solves.end() - 100);
  Preferences p; p.begin("smartcube", false); if (solves.empty()) p.remove("solves"); else p.putBytes("solves", solves.data(), solves.size() * sizeof(Solve)); p.end();
}
static void csvAdd(const Solve &s, const std::string &scr) {
  if (!sdOk) return; bool nw = !SD.exists(CSV_PATH); File f = SD.open(CSV_PATH, FILE_APPEND); if (!f) return;
  if (nw) f.print("tempo_s;penalita;mosse;croce_s;f2l_s;oll_s;pll_s;mescolata\n");
  f.printf("%.3f;%s;%u;%.3f;%.3f;%.3f;%.3f;%s\n", s.ms / 1000.0, s.pen == 2 ? "DNF" : s.pen ? "+2" : "", s.moves, s.ph[0] / 1000.0, s.ph[1] / 1000.0, s.ph[2] / 1000.0, s.ph[3] / 1000.0, scr.c_str()); f.close();
}
static void scrBright() { M5.Display.setBrightness(cfg.bright); M5.Speaker.setVolume(cfg.vol); }
static void beep(int hz, int ms) { if (cfg.vol) M5.Speaker.tone(hz, ms); }
#endif

// --- lavori lunghi (tabelle, mescolate, piani della guida) fuori dall'interfaccia
enum { JB_NONE, JB_PATH, JB_PLAN };
struct Job { int kind = 0, method = 0, id = 0; Cube a, b; };
static Job job; static volatile int jobId = 0, jobDone = 0; static volatile bool jobNew = false;
static FMove jobMv[32]; static volatile int jobN = 0; static GStep jobPlan;
static void jobRun() {                                          // esegue la richiesta corrente
  jobNew = false; __sync_synchronize(); Job j = job;            // in quest'ordine: una richiesta arrivata adesso non si perde
  if (j.kind == JB_PATH) { FMove m[32]; int n = TwoPhase::path(j.a, j.b, m); if (j.id == jobId) { memcpy(jobMv, m, sizeof m); jobN = n; jobDone = j.id; } }
  if (j.kind == JB_PLAN) { GStep g; guidePlan(j.method, j.a, g); if (j.id == jobId) { jobPlan = g; jobDone = j.id; } }
}
static void jobAsk(int kind, const Cube &a, const Cube &b, int method = 0) { job.kind = kind; job.a = a; job.b = b; job.method = method; job.id = jobId = jobId + 1; __sync_synchronize(); jobNew = true; }
static bool jobReady() { return jobId && jobDone == jobId; }
#ifndef SC_SIM
static void jobTask(void *) {
  GStep w; guidePlan(MT_LBL, SOLVED, w);
  TwoPhase::init();
  for (;;) { if (jobNew) jobRun(); else delay(10); }
}
#endif
