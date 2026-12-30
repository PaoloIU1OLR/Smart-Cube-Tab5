// ============================================================================
//  olr_sd.h  -  IU1OLR
//  Scheda SD del Tab5 e reti WiFi scritte sulla SD, uguale in tutte le app.
//  I piedini sono scritti qui: quelli predefiniti di SD.begin() cambiano da un
//  pacchetto Arduino all'altro (e uno di quelli sbagliati e' la linea del touch).
//  Dopo un riavvio la SD resta accesa e a volte non risponde subito: si riprova.
// ============================================================================
#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>

static inline bool olrSdBegin(uint32_t hz = 20000000, int tries = 3) {
  for (int i = 0; i < tries; i++) {
    SPI.begin(43, 39, 44, 42);                                   // SCK, MISO, MOSI, CS
    if (SD.begin(42, SPI, i ? 10000000 : hz)) return true;
    SD.end(); SPI.beginTransaction(SPISettings(400000, MSBFIRST, SPI_MODE0));      // una lettura rimasta a meta' si scarica a vuoto
    pinMode(42, OUTPUT); digitalWrite(42, LOW); for (int k = 0; k < 520; k++) SPI.transfer(0xFF); digitalWrite(42, HIGH); for (int k = 0; k < 20; k++) SPI.transfer(0xFF);
    SPI.endTransaction(); SPI.end(); delay(60 + 120 * i);
  }
  return false;
}
