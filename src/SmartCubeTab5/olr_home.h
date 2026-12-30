// ============================================================================
//  olr_home.h  -  IU1OLR
//  Il pezzetto comune da mettere in ogni app del Tab5, per aprirla dalla OLR
//  Home e per tornarci. Lo STESSO firmware funziona anche da solo: se la Home
//  non c'e' queste funzioni non fanno nulla.
//
//  Come si usa
//    #include "olr_home.h"
//    OLR_APP("tabsdr", "TABSdr", "v0.8")      una volta, fuori dalle funzioni:
//                                             id (quello del web flasher), nome, versione
//    olrHomeBegin();                          prima riga di setup()
//    if (olrHome()) ...                       true = siamo dentro la OLR Home: mostra il tasto
//    olrHomeGo();                             torna alla Home
//    olrHomeIcon(gfx, cx, cy, colore, fondo)  disegna la casetta del tasto
//    olrAppRestart();                         al posto di ESP.restart(): riapre questa app
//    olrHomeWifi(i, ssid, pass)               reti WiFi scelte nella Home (i = 0..3)
//
//  Come funziona: la Home avvia l'app scrivendo "otadata" (quale partizione
//  parte). L'app, appena accesa, lo cancella: cosi' al prossimo riavvio, anche
//  per un blocco o un reset, riparte la Home.
// ============================================================================
#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "esp_partition.h"
#include "esp_ota_ops.h"

extern const char OLR_APP_TAG[];
// la scritta che la Home cerca dentro il .bin per riconoscere l'app
#define OLR_APP(id, name, ver) extern const char OLR_APP_TAG[] __attribute__((used)) = "OLRHOME1|" id "|" name "|" ver "|";

static inline bool olrHome() {                                  // siamo in uno degli spazi della OLR Home?
  static int8_t s = -1;
  if (s < 0) {
    const esp_partition_t *h = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, "olrhome");
    const esp_partition_t *r = esp_ota_get_running_partition();
    s = h && r && r->address != h->address;
  }
  return s;
}
static inline void olrHomeBegin() {
  const char *volatile tag = OLR_APP_TAG; (void)tag;             // usa l'indirizzo: cosi' il linker non butta via la scritta
  if (!olrHome()) return;
  const esp_partition_t *o = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_OTA, nullptr);
  if (o) esp_partition_erase_range(o, 0, o->size);               // otadata vuoto = parte la Home
}
static inline void olrDark() {                                   // luce spenta durante il cambio: evita il lampo azzurro
#ifdef __M5UNIFIED_HPP__
  M5.Display.setBrightness(0);
#endif
}
static inline void olrHomeGo() { if (olrHome()) { olrHomeBegin(); olrDark(); delay(50); ESP.restart(); } }
static inline void olrAppRestart() {
  if (olrHome()) esp_ota_set_boot_partition(esp_ota_get_running_partition());
  olrDark(); delay(50); ESP.restart();
}
template <class G, class C> static inline void olrHomeIcon(G &g, int cx, int cy, C col, C bg) {   // colori come li usa l'app (16 o 24 bit)
  g.fillTriangle(cx - 17, cy, cx + 17, cy, cx, cy - 16, col);
  g.fillRect(cx - 11, cy, 23, 14, col); g.fillRect(cx - 3, cy + 5, 7, 9, bg);
}
static inline bool olrHomeWifi(int i, String &ssid, String &pass) {
  if (!olrHome()) return false;
  Preferences p; if (!p.begin("olrhome", true)) return false;
  char k[4] = {'s', (char)('0' + i), 0}; ssid = p.getString(k, ""); k[0] = 'p'; pass = p.getString(k, ""); p.end();
  return ssid.length() > 0;
}
