// ============================================================================
//  proto.h  -  SmartCube Tab5  -  IU1OLR
//  I due protocolli, senza Bluetooth: cifratura e messaggi. Provabile sul PC.
//   - GAN "Gen2" (356 i Carry, i Carry S, 356 i3, 12 ui, Mini ui, Monster Go 3Ai)
//     dalla libreria gan-web-bluetooth di Andy Fedotov (licenza MIT)
//   - GoCube / Rubik's Connected
//     dalla documentazione gocube-protocol di O. Petersson (licenza MIT)
// ============================================================================
#pragma once
#include "cube.h"
#include <stdlib.h>

// --- AES-128, un blocco (piccolo e senza tabelle: qui bastano pochi blocchi al secondo)
struct Aes {
  uint8_t rk[176];
  static uint8_t xt(uint8_t x) { return (x << 1) ^ ((x >> 7) * 0x1B); }
  static uint8_t mul(uint8_t a, uint8_t b) { uint8_t r = 0; while (b) { if (b & 1) r ^= a; a = xt(a); b >>= 1; } return r; }
  static uint8_t *sb() { static uint8_t s[512]; static bool ok = false;
    if (!ok) { uint8_t p = 1, q = 1; do { p = p ^ (p << 1) ^ ((p & 0x80) ? 0x1B : 0); q ^= q << 1; q ^= q << 2; q ^= q << 4; if (q & 0x80) q ^= 0x09;
        auto rl = [](uint8_t x, int n) { return (uint8_t)((x << n) | (x >> (8 - n))); }; s[p] = q ^ rl(q, 1) ^ rl(q, 2) ^ rl(q, 3) ^ rl(q, 4) ^ 0x63; } while (p != 1); s[0] = 0x63; for (int i = 0; i < 256; i++) s[256 + s[i]] = i; ok = true; }
    return s; }
  void key(const uint8_t *k) { uint8_t *S = sb(); memcpy(rk, k, 16); uint8_t rc = 1;
    for (int i = 16; i < 176; i += 4) { uint8_t t[4]; memcpy(t, rk + i - 4, 4); if (!(i % 16)) { uint8_t a = t[0]; t[0] = S[t[1]] ^ rc; t[1] = S[t[2]]; t[2] = S[t[3]]; t[3] = S[a]; rc = xt(rc); } for (int j = 0; j < 4; j++) rk[i + j] = rk[i - 16 + j] ^ t[j]; } }
  void enc(uint8_t *b) const { uint8_t *S = sb(); for (int i = 0; i < 16; i++) b[i] ^= rk[i];
    for (int r = 1; r <= 10; r++) { uint8_t t[16]; for (int c = 0; c < 4; c++) for (int j = 0; j < 4; j++) t[c * 4 + j] = S[b[((c + j) & 3) * 4 + j]];
      for (int c = 0; c < 4; c++) { uint8_t *a = t + c * 4; if (r < 10) { uint8_t x = a[0] ^ a[1] ^ a[2] ^ a[3], a0 = a[0]; for (int j = 0; j < 4; j++) b[c * 4 + j] = a[j] ^ x ^ xt(a[j] ^ (j < 3 ? a[j + 1] : a0)); } else memcpy(b + c * 4, a, 4); }
      for (int i = 0; i < 16; i++) b[i] ^= rk[r * 16 + i]; } }
  void dec(uint8_t *b) const { uint8_t *S = sb() + 256; for (int i = 0; i < 16; i++) b[i] ^= rk[160 + i];
    for (int r = 9; r >= 0; r--) { uint8_t t[16]; for (int c = 0; c < 4; c++) for (int j = 0; j < 4; j++) t[((c + j) & 3) * 4 + j] = S[b[c * 4 + j]]; for (int i = 0; i < 16; i++) t[i] ^= rk[r * 16 + i];
      if (r) for (int c = 0; c < 4; c++) { uint8_t *a = t + c * 4; for (int j = 0; j < 4; j++) b[c * 4 + j] = mul(a[j], 14) ^ mul(a[(j + 1) & 3], 11) ^ mul(a[(j + 2) & 3], 13) ^ mul(a[(j + 3) & 3], 9); } else memcpy(b, t, 16); } }
};

// --- quello che arriva dal cubo, uguale per tutte le marche
enum { CE_NONE, CE_MOVE, CE_STATE, CE_BATT, CE_QUAT, CE_HW, CE_BADSTATE, CE_LINK, CE_LOST };
struct CubeEv { uint8_t type = 0, f = 0, p = 0; uint32_t ms = 0, cms = 0; int v = 0; Cube c; float q[4] = {0}; char s[16] = ""; };

struct GanLink {
  Aes aes; uint8_t iv[16]; int lastSerial = -1; uint32_t lastMs = 0, cubeMs = 0;
  void setup(const uint8_t *salt, bool moyu = false) {          // salt: i 6 byte del MAC al contrario
    static const uint8_t K[2][16] = {{0x01, 0x02, 0x42, 0x28, 0x31, 0x91, 0x16, 0x07, 0x20, 0x05, 0x18, 0x54, 0x42, 0x11, 0x12, 0x53}, {0x05, 0x12, 0x02, 0x45, 0x02, 0x01, 0x29, 0x56, 0x12, 0x78, 0x12, 0x76, 0x81, 0x01, 0x08, 0x03}};
    static const uint8_t V[2][16] = {{0x11, 0x03, 0x32, 0x28, 0x21, 0x01, 0x76, 0x27, 0x20, 0x95, 0x78, 0x14, 0x32, 0x12, 0x02, 0x43}, {0x01, 0x44, 0x28, 0x06, 0x86, 0x21, 0x22, 0x28, 0x51, 0x05, 0x08, 0x31, 0x82, 0x02, 0x21, 0x06}};
    uint8_t k[16]; memcpy(k, K[moyu], 16); memcpy(iv, V[moyu], 16);
    for (int i = 0; i < 6; i++) { k[i] = (k[i] + salt[i]) % 0xFF; iv[i] = (iv[i] + salt[i]) % 0xFF; }
    aes.key(k); lastSerial = -1; lastMs = cubeMs = 0;
  }
  void encChunk(uint8_t *b) { for (int i = 0; i < 16; i++) b[i] ^= iv[i]; aes.enc(b); }
  void decChunk(uint8_t *b) { aes.dec(b); for (int i = 0; i < 16; i++) b[i] ^= iv[i]; }
  void encrypt(uint8_t *b, int n) { encChunk(b); if (n > 16) encChunk(b + n - 16); }
  void decrypt(uint8_t *b, int n) { if (n > 16) decChunk(b + n - 16); decChunk(b); }
  // comandi da 20 byte, gia' cifrati: 'F' stato, 'H' modello, 'B' batteria, 'R' azzera (cubo risolto)
  void command(char what, uint8_t *b) {
    static const uint8_t RS[20] = {0x0A, 0x05, 0x39, 0x77, 0, 0, 0x01, 0x23, 0x45, 0x67, 0x89, 0xAB};
    memset(b, 0, 20); if (what == 'R') memcpy(b, RS, 20); else b[0] = what == 'F' ? 4 : what == 'H' ? 5 : 9;
    encrypt(b, 20);
  }
  static uint32_t bits(const uint8_t *b, int p, int n) { uint32_t r = 0; for (int i = p; i < p + n; i++) r = r << 1 | ((b[i >> 3] >> (7 - (i & 7))) & 1); return r; }
  template <class F> bool parse(uint8_t *b, int n, uint32_t ms, F out) {      // true = messaggio sensato
    if (n < 16) return false; decrypt(b, n); CubeEv e; e.ms = ms; int ty = bits(b, 0, 4);
    if (ty == 1) { auto q = [&](int p) { uint32_t v = bits(b, p, 16); return (v >> 15 ? -1.0f : 1.0f) * (v & 0x7FFF) / 32767.0f; };
      float w = q(4), x = q(20), y = q(36), z = q(52); e.type = CE_QUAT; e.q[0] = x; e.q[1] = z; e.q[2] = -y; e.q[3] = w; out(e); return true; }     // +X rosso +Y blu +Z bianco -> x destra, y alto, z verso chi guarda
    if (ty == 2) {
      if (lastSerial < 0) return true;
      int ser = bits(b, 4, 8), d = (ser - lastSerial) & 0xFF; bool lost = d > 7; if (d > 7) d = 7; lastSerial = ser;
      for (int i = d - 1; i >= 0; i--) { int f = bits(b, 12 + 5 * i, 4); if (f > 5) return false; uint32_t el = bits(b, 47 + 16 * i, 16); if (!el) el = ms - lastMs; cubeMs += el;
        e.type = CE_MOVE; e.f = f; e.p = bits(b, 16 + 5 * i, 1) ? 3 : 1; e.cms = cubeMs; e.v = lost; out(e); }
      if (d) lastMs = ms;
      return true;
    }
    if (ty == 4) {
      Cube c; int s = 0, o = 0;
      for (int i = 0; i < 7; i++) { c.cp[i] = bits(b, 12 + i * 3, 3); c.co[i] = bits(b, 33 + i * 2, 2); s += c.cp[i]; o += c.co[i]; } if (s > 28) return false; c.cp[7] = 28 - s; c.co[7] = (3 - o % 3) % 3; s = o = 0;
      for (int i = 0; i < 11; i++) { c.ep[i] = bits(b, 47 + i * 4, 4); c.eo[i] = bits(b, 91 + i, 1); s += c.ep[i]; o += c.eo[i]; } if (s > 66) return false; c.ep[11] = 66 - s; c.eo[11] = o & 1;
      if (!cubeValid(c)) return false;
      int ser = bits(b, 4, 8); if (lastSerial < 0) lastSerial = ser; else if (ser != lastSerial) { if (((ser - lastSerial) & 0xFF) > 128) return true; lastSerial = ser; }
      e.type = CE_STATE; e.c = c; out(e); return true;
    }
    if (ty == 5) { e.type = CE_HW; for (int i = 0; i < 8; i++) { char ch = bits(b, 40 + i * 8, 8); e.s[i] = ch >= 32 && ch < 127 ? ch : 0; } e.v = bits(b, 104, 1); out(e); return true; }
    if (ty == 9) { e.type = CE_BATT; e.v = bits(b, 8, 8); if (e.v > 100) e.v = 100; out(e); return true; }
    return ty == 13;
  }
};

struct GoLink {
  uint8_t buf[128]; int n = 0;                                  // un messaggio puo' arrivare spezzato in piu' notifiche
  static bool state(const uint8_t *m, Cube &c) {                // 54 colori: centro e poi 8 in senso orario
    static const uint8_t COL[6] = {FB, FF, FU, FD, FR, FL}, RING[8] = {0, 1, 2, 5, 8, 7, 6, 3}, OFF[6] = {0, 0, 6, 2, 0, 0}; uint8_t f[54];
    for (int a = 0; a < 6; a++) { if (m[a * 9] > 5) return false; f[COL[a] * 9 + 4] = COL[m[a * 9]]; if (m[a * 9] != a) return false; for (int i = 0; i < 8; i++) { int v = m[a * 9 + 1 + i]; if (v > 5) return false; f[COL[a] * 9 + RING[(i + OFF[a]) & 7]] = COL[v]; } }
    return fromFacelets(f, c);
  }
  template <class F> bool feed(const uint8_t *d, int len, uint32_t ms, F out) {
    bool any = false;
    for (int i = 0; i < len; i++) {
      if (!n && d[i] != 0x2A) continue;
      if (n < (int)sizeof(buf)) buf[n++] = d[i];
      if (n < 2) continue; int L = buf[1]; if (L < 4 || L + 2 > (int)sizeof(buf)) { n = 0; continue; }
      if (n < L + 2) continue;
      uint8_t s = 0; for (int k = 0; k < L - 1; k++) s += buf[k];
      if (s == buf[L - 1]) { any = true; one(buf[2], buf + 3, L - 4, ms, out); }
      n = 0;
    }
    return any;
  }
  template <class F> void one(int ty, const uint8_t *m, int len, uint32_t ms, F out) {
    static const uint8_t COL[6] = {FB, FF, FU, FD, FR, FL}; CubeEv e; e.ms = ms;
    if (ty == 1) for (int i = 0; i + 1 < len; i += 2) { if (m[i] > 11) continue; e.type = CE_MOVE; e.f = COL[m[i] >> 1]; e.p = m[i] & 1 ? 3 : 1; out(e); }
    else if (ty == 2 && len >= 54) { if (state(m, e.c)) e.type = CE_STATE; else e.type = CE_BADSTATE; out(e); }
    else if (ty == 3) { char t[64]; int k = len < 63 ? len : 63; memcpy(t, m, k); t[k] = 0; char *p = t; for (int i = 0; i < 4; i++) { e.q[i] = strtol(p, &p, 10) / 16384.0f; if (*p == '#') p++; } e.type = CE_QUAT; out(e); }
    else if (ty == 5 && len >= 1) { e.type = CE_BATT; e.v = m[0] > 100 ? 100 : m[0]; out(e); }
    else if (ty == 8 && len >= 1) { e.type = CE_HW; strcpy(e.s, m[0] ? "Edge" : "GoCube"); e.v = 1; out(e); }
  }
};
