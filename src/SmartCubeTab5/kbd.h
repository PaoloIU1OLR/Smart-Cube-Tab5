// ============================================================================
//  kbd.h  -  SmartCube Tab5  -  IU1OLR
//  Tastiera fisica M5Stack "Tab5 Keyboard" (I2C G0/G1), facoltativa: serve la
//  libreria M5Unit-KEYBOARD, altrimenti questa parte si esclude da sola.
//  Frecce e INVIO: pulsanti    ESC: menu    SPAZIO: tempo, o mossa successiva
//  Senza cubo collegato U R F D L B girano le facce (maiuscola: antiorario).
// ============================================================================
#pragma once
#if __has_include(<M5UnitUnifiedKEYBOARD.h>)
#include <M5UnitUnified.h>
#include <M5UnitUnifiedKEYBOARD.h>
static m5::unit::UnitUnified kbUnits; static m5::unit::UnitTab5Keyboard kbUnit; static bool kbAdded = false, kbOk = false; static uint8_t kbLast = 0;
static void kbdTry() { if (!kbAdded) { Wire.end(); Wire.begin(0, 1, kbUnit.component_config().clock); kbAdded = kbUnits.add(kbUnit, Wire); } if (kbAdded && kbUnits.begin()) { kbUnit.writeMode(m5::unit::tab5_keyboard::Mode::HID); kbOk = true; } }
static void kbdBegin() { kbdTry(); }
static void kbdLoop() {
  static uint32_t t = 0; if (!kbOk) { if (millis() - t > 5000 && ts != TS_RUN) { t = millis(); kbdTry(); } return; }
  kbUnits.update();
  while (!kbUnit.empty()) { const auto ev = kbUnit.oldest(); if (ev.type == m5::unit::tab5_keyboard::EventType::Hid) { uint8_t kc = ev.hid.keycode; if (kc && kc != kbLast) { key(kc, m5::unit::tab5_keyboard::hidUsageToChar(kc, ev.modifier)); } kbLast = kc; } kbUnit.discard(); }
}
#else
static void kbdBegin() {}
static void kbdLoop() {}
#endif
