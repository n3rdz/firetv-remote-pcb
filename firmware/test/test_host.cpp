// PC-Tests für die Arduino-unabhängigen Teile der Firmware.
// Bauen & starten:  g++ -std=c++17 -I../xiao-test test_host.cpp -o t && ./t
#include <cassert>
#include <cstdio>
#include <vector>
#include "keymap.h"
#include "bthome.h"
#include "gesture.h"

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

  puts("Alle Tests bestanden.");
  return 0;
}
