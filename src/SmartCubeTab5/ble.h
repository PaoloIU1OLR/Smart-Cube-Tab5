// ============================================================================
//  ble.h  -  SmartCube Tab5  -  IU1OLR
//  Bluetooth del Tab5 (radio nel chip ESP32-C6, via ESP-Hosted) in un task suo:
//  se il C6 non risponde l'interfaccia resta viva e lo dice.
//  NON aggiorna ne' modifica il firmware del C6.
// ============================================================================
#pragma once
#include <BLEDevice.h>
#include <BLEClient.h>
#include <BLEScan.h>
#include "esp32-hal-hosted.h"
#include "proto.h"

enum { BS_OFF, BS_INIT, BS_FAIL, BS_IDLE, BS_SCAN, BS_CONN, BS_LIVE, BS_LOST };
enum { FAM_ANY, FAM_GAN, FAM_GO };
struct Found { char name[28]; uint8_t addr[6], atype, fam, salt[6]; bool hasSalt; int rssi; uint32_t seen; };
struct BleShared {
  volatile uint8_t st = BS_OFF, step = 0, err = 0;              // step: 1 collegamento 2 servizi 3 chiave 4 stato   err: 1 collegamento 2 servizio 3 chiave 4 modello
  volatile uint32_t since = 0; volatile int others = 0; volatile uint32_t hv = 0, cv = 0;
  Found list[8]; volatile int n = 0; char name[28] = ""; volatile uint8_t fam = 0; volatile bool lastCrash = false;
};
static BleShared bt;
static SemaphoreHandle_t btMtx = nullptr;
static QueueHandle_t evQ = nullptr, rawQ = nullptr, cmdQ = nullptr;
struct Raw { uint32_t ms; uint8_t n, d[110]; };
struct BCmd { char c; uint8_t v; };                             // 'S' cerca  'C' collega v  'X' stacca  'R' azzera  'O' orientamento  'L' luci  'Q' chiedi stato
static Found want; static bool haveWant = false, wantAuto = false;

static void btSet(uint8_t s) { bt.st = s; bt.since = millis(); }
static void btSaveCube(const Found *f) { Preferences p; p.begin("smartcube", false); if (f) p.putBytes("cube", f, sizeof(Found)); else p.remove("cube"); p.end(); }
static bool btLoadCube() { Preferences p; p.begin("smartcube", false); size_t n = p.getBytes("cube", &want, sizeof(Found)); p.end(); haveWant = n == sizeof(Found); return haveWant; }
static void btMark(bool on) { Preferences p; p.begin("smartcube", false); p.putBool("btTry", on); p.end(); }
static bool btCrashed() { Preferences p; p.begin("smartcube", false); bool b = p.getBool("btTry", false); p.end(); return b; }

class ScanCb : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice d) override {
    String nm = d.haveName() ? d.getName() : String(""); uint8_t fam = 0;
    if (nm.startsWith("GAN") || nm.startsWith("MG") || nm.startsWith("AiCube")) fam = FAM_GAN;
    else if (nm.startsWith("GoCube") || nm.startsWith("Rubik")) fam = FAM_GO;
    else if (d.haveServiceUUID() && d.isAdvertisingService(BLEUUID("6e400001-b5a3-f393-e0a9-e50e24dcca9e"))) { fam = FAM_GO; if (!nm.length()) nm = "GoCube"; }
    BLEAddress a = d.getAddress(); const uint8_t *na = a.getNative();
    if (haveWant && !memcmp(na, want.addr, 6)) { fam = want.fam; if (!nm.length()) nm = want.name; }
    if (!fam) { bt.others = bt.others + 1; return; }
    xSemaphoreTake(btMtx, portMAX_DELAY);
    int i = 0; while (i < bt.n && memcmp(bt.list[i].addr, na, 6)) i++;
    if (i < 8) {
      Found &f = bt.list[i]; if (i == bt.n) { memset(&f, 0, sizeof f); memcpy(f.addr, na, 6); }
      if (nm.length()) { strncpy(f.name, nm.c_str(), 27); f.name[27] = 0; } while (strlen(f.name) && f.name[strlen(f.name) - 1] == ' ') f.name[strlen(f.name) - 1] = 0;
      f.fam = fam; f.atype = d.getAddressType(); f.rssi = d.getRSSI(); f.seen = millis();
      if (d.haveManufacturerData()) { String m = d.getManufacturerData(); if (m.length() >= 11 && (uint8_t)m[0] == 0x01) { for (int k = 0; k < 6; k++) f.salt[k] = m[5 + k]; f.hasSalt = true; } }
      if (i == bt.n) bt.n = i + 1;
    }
    xSemaphoreGive(btMtx);
  }
};
static BLEClient *cl = nullptr; static BLERemoteCharacteristic *chTx = nullptr;
static GanLink gan; static GoLink go; static bool locked = false, gotState = false; static uint32_t lastMove = 0;
static void onNotify(BLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { Raw r; r.ms = millis(); r.n = n > sizeof r.d ? sizeof r.d : n; memcpy(r.d, d, r.n); xQueueSend(rawQ, &r, 0); }
static void evPut(CubeEv &e) { if (e.type == CE_MOVE) lastMove = e.ms; if (e.type == CE_STATE) gotState = true; if (e.type == CE_QUAT) { if (uxQueueSpacesAvailable(evQ) > 40) xQueueSend(evQ, &e, 0); } else xQueueSend(evQ, &e, pdMS_TO_TICKS(50)); }
static bool ganSend(char w) { uint8_t b[20]; gan.command(w, b); return chTx && chTx->writeValue(b, 20, true); }
static bool goSend(uint8_t v) { return chTx && chTx->writeValue(&v, 1, true); }
static bool pump(uint32_t wait) {                               // un messaggio dal cubo; true se aveva senso
  Raw r; if (xQueueReceive(rawQ, &r, pdMS_TO_TICKS(wait)) != pdTRUE) return false;
  if (bt.fam == FAM_GO) return go.feed(r.d, r.n, r.ms, evPut);
  if (locked) return gan.parse(r.d, r.n, r.ms, evPut);
  bool ok = false; GanLink t = gan; t.parse(r.d, r.n, r.ms, [&](CubeEv &e) { if (e.type == CE_STATE) ok = true; });
  if (ok) { locked = true; gan.parse(r.d, r.n, r.ms, evPut); }
  return ok;
}
static void btDrop() { if (cl && cl->isConnected()) { cl->disconnect(); for (int i = 0; i < 20 && cl->isConnected(); i++) delay(50); } chTx = nullptr; }
static bool btConnect(Found f) {
  BLEDevice::getScan()->stop(); delay(100);
  bt.err = 0; bt.step = 1; bt.fam = f.fam; strcpy(bt.name, f.name); btSet(BS_CONN); locked = gotState = false; go.n = 0; xQueueReset(rawQ);
  if (!cl) cl = BLEDevice::createClient();
  ble_addr_t ba; ba.type = f.atype; memcpy(ba.val, f.addr, 6);                 // non BLEAddress(uint8_t *): quello rovescia i byte
  bool ok = false; for (int i = 0; i < 3 && !ok; i++) { ok = cl->connect(BLEAddress(ba), f.atype, 8000); if (!ok) delay(400); }
  if (!ok) { bt.err = 1; return false; }
  bt.step = 2; BLERemoteService *sv = nullptr; BLERemoteCharacteristic *rx = nullptr;
  if (f.fam == FAM_GO) {
    sv = cl->getService(BLEUUID("6e400001-b5a3-f393-e0a9-e50e24dcca9e"));
    if (sv) { chTx = sv->getCharacteristic(BLEUUID("6e400002-b5a3-f393-e0a9-e50e24dcca9e")); rx = sv->getCharacteristic(BLEUUID("6e400003-b5a3-f393-e0a9-e50e24dcca9e")); }
  } else {
    sv = cl->getService(BLEUUID("6e400001-b5a3-f393-e0a9-e50e24dc4179"));
    if (sv) { chTx = sv->getCharacteristic(BLEUUID("28be4a4a-cd67-11e9-a32f-2a2ae2dbcce4")); rx = sv->getCharacteristic(BLEUUID("28be4cb6-cd67-11e9-a32f-2a2ae2dbcce4")); }
    else if (cl->isConnected() && (cl->getService(BLEUUID("8653000a-43e6-47b7-9cb0-5fc21d4ae340")) || cl->getService(BLEUUID("00000010-0000-fff7-fff6-fff5fff4fff0")))) { bt.err = 4; btDrop(); return false; }
  }
  if (!sv || !chTx || !rx || !rx->subscribe(true, onNotify)) { bt.err = 2; btDrop(); return false; }
  if (f.fam == FAM_GAN) {                                       // la chiave dipende dal MAC: si prova quello annunciato, poi l'indirizzo
    bt.step = 3; uint8_t s[3][6]; int n = 0; if (f.hasSalt) memcpy(s[n++], f.salt, 6);
    memcpy(s[n++], f.addr, 6); for (int i = 0; i < 6; i++) s[n][i] = f.addr[5 - i]; n++;
    for (int rnd = 0; rnd < 2 && !locked; rnd++) for (int i = 0; i < n && !locked; i++) {
      gan.setup(s[i], !strncmp(f.name, "AiCube", 6)); xQueueReset(rawQ); ganSend('F'); uint32_t t = millis();
      while (millis() - t < 1500 && !locked && cl->isConnected()) pump(100);
      if (locked) { memcpy(f.salt, s[i], 6); f.hasSalt = true; }
    }
    if (!locked) { bt.err = 3; btDrop(); return false; }
    bt.step = 4; ganSend('H'); ganSend('B');
  } else {
    bt.step = 4;
    for (int i = 0; i < 3 && !gotState; i++) { goSend(0x33); uint32_t t = millis(); while (millis() - t < 1500 && !gotState && cl->isConnected()) pump(100); }
    goSend(0x32); goSend(0x56); goSend(cfg.follow ? 0x38 : 0x37);
  }
  if (!cl->isConnected()) { bt.err = 1; return false; }
  want = f; haveWant = true; wantAuto = true; btSaveCube(&f);
  CubeEv e; e.type = CE_LINK; e.v = gotState; evPut(e); btSet(BS_LIVE); return true;
}
static void btTask(void *) {
  btSet(BS_INIT); btMark(true);
  hostedSetPins(12, 13, 11, 10, 9, 8, 15);                      // CLK CMD D0 D1 D2 D3 RESET del C6 sul Tab5
  bool ok = BLEDevice::init("SmartCube Tab5");                  // se il C6 non risponde puo' non tornare: ci pensa l'interfaccia (btStuck)
  uint32_t a = 0, b = 0, c = 0; hostedGetHostVersion(&a, &b, &c); bt.hv = a << 16 | b << 8 | c; hostedGetSlaveVersion(&a, &b, &c); bt.cv = a << 16 | b << 8 | c;
  btMark(false);
  if (!ok) { btSet(BS_FAIL); vTaskDelete(nullptr); }
  btSet(BS_IDLE); BLEScan *sc = BLEDevice::getScan(); sc->setAdvertisedDeviceCallbacks(new ScanCb(), true); sc->setActiveScan(true); sc->setInterval(100); sc->setWindow(90);
  uint32_t tScan = 0, tPoll = 0, tBatt = 0; bool wasLive = false;
  for (;;) {
    BCmd k;
    if (xQueueReceive(cmdQ, &k, 0) == pdTRUE) {
      if (k.c == 'S') { btDrop(); wasLive = false; wantAuto = k.v; xSemaphoreTake(btMtx, portMAX_DELAY); bt.n = 0; xSemaphoreGive(btMtx); bt.others = 0; btSet(BS_SCAN); tScan = 0; }
      if (k.c == 'C') { xSemaphoreTake(btMtx, portMAX_DELAY); Found f = bt.list[k.v & 7]; xSemaphoreGive(btMtx); if (!btConnect(f)) btSet(BS_LOST); else wasLive = true; }
      if (k.c == 'X') { sc->stop(); wantAuto = false; btDrop(); wasLive = false; btSet(BS_IDLE); }
      if (bt.st == BS_LIVE) {
        if (k.c == 'R') { if (bt.fam == FAM_GO) goSend(0x35); else ganSend('R'); delay(150); if (bt.fam == FAM_GO) goSend(0x33); else { gan.lastSerial = -1; ganSend('F'); } }
        if (k.c == 'Q') { if (bt.fam == FAM_GO) goSend(0x33); else ganSend('F'); }
        if (bt.fam == FAM_GO && k.c == 'O') goSend(k.v ? 0x38 : 0x37);
        if (bt.fam == FAM_GO && k.c == 'L') goSend(0x41);
      }
    }
    if (bt.st == BS_SCAN) {
      if (!sc->isScanning() && millis() - tScan > 300) { tScan = millis(); sc->start(8, nullptr, false); }        // a pezzi di 8 s: le scansioni lunghe via C6 possono fermarsi
      if (wantAuto && haveWant) { int hit = -1; xSemaphoreTake(btMtx, portMAX_DELAY); for (int i = 0; i < bt.n; i++) if (!memcmp(bt.list[i].addr, want.addr, 6)) hit = i; Found f; if (hit >= 0) f = bt.list[hit]; xSemaphoreGive(btMtx);
        if (hit >= 0) { if (!f.hasSalt && want.hasSalt) { memcpy(f.salt, want.salt, 6); f.hasSalt = true; } if (btConnect(f)) wasLive = true; else { bt.n = 0; btSet(BS_SCAN); } } }
      delay(30);
    } else if (bt.st == BS_LIVE) {
      pump(20); while (uxQueueMessagesWaiting(rawQ)) pump(0);
      uint32_t t = millis();
      if (!cl->isConnected()) { wasLive = false; CubeEv e; e.type = CE_LOST; evPut(e); chTx = nullptr; wantAuto = true; bt.n = 0; btSet(BS_SCAN); tScan = 0; continue; }        // si e' addormentato: lo si aspetta
      if (t - tPoll > 5000 && t - lastMove > 1500) { tPoll = t; if (bt.fam == FAM_GO) goSend(0x33); else ganSend('F'); }     // controllo: stato vero contro mosse contate
      if (t - tBatt > 60000) { tBatt = t; if (bt.fam == FAM_GO) goSend(0x32); else ganSend('B'); }
    } else delay(30);
    (void)wasLive;
  }
}
static void btCmd(char c, uint8_t v = 0) { if (!cmdQ) return; BCmd k = {c, v}; xQueueSend(cmdQ, &k, 0); }
static void btStart() {                                         // si accende solo quando serve
  if (bt.st != BS_OFF) return;
  bt.st = BS_INIT; bt.since = millis(); xTaskCreatePinnedToCore(btTask, "cubo", 12288, nullptr, 5, nullptr, 0);
}
static void btPrepare() { btMtx = xSemaphoreCreateMutex(); evQ = xQueueCreate(80, sizeof(CubeEv)); rawQ = xQueueCreate(48, sizeof(Raw)); cmdQ = xQueueCreate(8, sizeof(BCmd)); }
static bool btStuck() { return bt.st == BS_INIT && millis() - bt.since > 12000; }
static bool btNext(CubeEv &e) { return evQ && xQueueReceive(evQ, &e, 0) == pdTRUE; }
