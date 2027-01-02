// PC-Tests für die Arduino-unabhängigen Teile der Firmware.
// Bauen & starten:  g++ -std=c++17 -I../xiao-test test_host.cpp -o t && ./t
#include <cassert>
#include <cstdio>
#include <vector>
#include "keymap.h"
#include "bthome.h"
#include "gesture.h"
#include "irencode.h"

struct Ev { char kind; uint8_t key; uint8_t type; uint8_t p1; uint16_t p2; };
static std::vector<Ev> evs;
static void d(uint8_t k, const Action& a) { evs.push_back({ 'D', k, a.type, a.p1, a.p2 }); }
static void u(uint8_t k, const Action& a) { evs.push_back({ 'U', k, a.type, a.p1, a.p2 }); }
static void t(uint8_t k, const Action& a) { evs.push_back({ 'T', k, a.type, a.p1, a.p2 }); }

int main() {
  // --- BTHome ---
  uint8_t ev[HA_BUTTON_COUNT] = { 0 };
  ev[2] = EV_LONG;
  uint8_t buf[32];
  uint8_t n = bthomeBuildButtons(buf, 7, ev, HA_BUTTON_COUNT);
  assert(HA_BUTTON_COUNT == 12 && n == 5 + 2 * HA_BUTTON_COUNT);
  assert(buf[0] == 0xD2 && buf[1] == 0xFC && buf[2] == 0x44);
  assert(buf[3] == 0x00 && buf[4] == 7);
  assert(buf[5] == 0x3A && buf[6] == 0 && buf[9] == 0x3A && buf[10] == EV_LONG);
  // Werbepaket ohne Flags: AD-Kopf (2) + Service-Daten muss <= 31 sein
  assert(2 + n <= 31);
  n = bthomeBuildBattery(buf, 8, 87);
  assert(n == 7 && buf[4] == 8 && buf[5] == 0x01 && buf[6] == 87);

  // --- Keymap ---
  KeyMapEntry m[K_COUNT];
  keymapDefaults(m);
  assert(m[K_HOME].tap.type == A_HID_CONSUMER && m[K_HOME].tap.p2 == 0x0223);
  assert(m[K_VOLUP].tap.type == A_IR_SAMSUNG && m[K_VOLUP].tap.p2 == 0x0707 && m[K_VOLUP].tap.p1 == 0x07);
  assert(m[K_APP1].hold.type == A_HA && m[K_APP1].hold.p1 == 1 && m[K_APP1].hold.p2 == EV_LONG);
  assert(keyByName("guide") == K_GUIDE && keyByName("xyz") == -1);
  assert(!actionValid(act(A_HA, HA_BUTTON_COUNT, 1)) && !actionValid(act(9, 0, 0)));

  GestureEngine g(m, { d, u, t }, 500, 300);

  // Sofortmodus (nur kurz belegt): down beim Drücken, up beim Loslassen
  evs.clear();
  g.press(K_UP, 0); g.tick(1000); g.release(K_UP, 1200);
  assert(evs.size() == 2 && evs[0].kind == 'D' && evs[1].kind == 'U');

  // Gestenmodus: kurz -> nach Ablauf der Doppelklick-Pause
  evs.clear();
  g.press(K_APP1, 0); g.release(K_APP1, 100); g.tick(300);
  assert(evs.empty());
  g.tick(401);
  assert(evs.size() == 1 && evs[0].kind == 'T' && evs[0].p2 == EV_PRESS);

  // doppelt
  evs.clear();
  g.press(K_APP1, 1000); g.release(K_APP1, 1080); g.press(K_APP1, 1200); g.release(K_APP1, 1280); g.tick(2000);
  assert(evs.size() == 1 && evs[0].p2 == EV_DOUBLE);

  // lang (feuert während gehalten, nichts beim Loslassen)
  evs.clear();
  g.press(K_APP1, 3000); g.tick(3499); assert(evs.empty());
  g.tick(3500); assert(evs.size() == 1 && evs[0].p2 == EV_LONG);
  g.release(K_APP1, 4000); g.tick(5000); assert(evs.size() == 1);

  // --- IR-Kodierung ---
  static IrSeq seq;
  irEncodeSamsung(seq, 0x0707, 0x02);
  assert(!seq.overflow);
  // Kopf: 4500 us Markierung = 171 Perioden
  for (int i = 0; i < 171; i++) assert(seq.buf[i] == IR_PWM_MARK);
  assert(seq.buf[171] == IR_PWM_SPACE);
  // Dauer grob: Kopf 9 ms + 32 Bits + Stopp + Ruhe -> 60..90 ms
  double ms = seq.len * 1000.0 / 38000.0;
  assert(ms > 60 && ms < 90);
  // Bits zählen: Anzahl Markierungs-Blöcke = Kopf + 32 + Stopp = 34
  int marks = 0; for (int i = 0; i < seq.len; i++) if (seq.buf[i] == IR_PWM_MARK && (i == 0 || seq.buf[i-1] != IR_PWM_MARK)) marks++;
  assert(marks == 34);
  // Datenwort rekonstruieren (Pause > 1 ms = 1)
  uint32_t data = 0; int bit = -1, run = 0; bool inSpace = false;
  for (int i = 171; i < seq.len; i++) {
    if (seq.buf[i] == IR_PWM_SPACE) { run++; inSpace = true; }
    else if (inSpace) { if (bit >= 0 && bit < 32 && run * 26.3 > 1000) data |= 1UL << bit; bit++; run = 0; inSpace = false; }
  }
  assert(data == (0x0707u | (0x02u << 16) | (0xFDu << 24)));
  irEncodeNec(seq, 0x04, 0x08);
  assert(!seq.overflow && seq.len < IR_SEQ_MAX);

  puts("Alle Tests bestanden.");
  return 0;
}
