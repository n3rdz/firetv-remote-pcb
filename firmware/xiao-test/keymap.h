// Tastenbelegung: Datenmodell, Standardbelegung, Namen.
// Reines C++ ohne Arduino-Abhängigkeiten, damit es auch am PC getestet werden kann.
#pragma once
#include <stdint.h>
#include <string.h>

// Logische Tasten der Alexa-Sprachfernbedienung (3. Gen.)
enum KeyId : uint8_t {
  K_POWER, K_MIC, K_UP, K_DOWN, K_LEFT, K_RIGHT, K_OK, K_BACK, K_HOME, K_MENU,
  K_REW, K_PLAY, K_FF, K_VOLUP, K_VOLDN, K_MUTE, K_APP1, K_APP2, K_APP3, K_APP4,
  K_GUIDE, K_COUNT
};

static const char* const KEY_NAMES[K_COUNT] = {
  "power", "mic", "up", "down", "left", "right", "ok", "back", "home", "menu",
  "rewind", "play_pause", "fast_forward", "vol_up", "vol_down", "mute",
  "app1", "app2", "app3", "app4", "guide"
};

// Aktionstypen (Binärformat, siehe docs/protokoll.md)
enum ActionType : uint8_t {
  A_NONE        = 0,
  A_HID_KEY     = 1,  // p2 = HID-Tastatur-Code (Usage Page 0x07)
  A_HID_CONSUMER= 2,  // p2 = HID-Consumer-Usage (Usage Page 0x0C)
  A_IR_SAMSUNG  = 3,  // p2 = Adresse (16 Bit), p1 = Befehl
  A_IR_NEC      = 4,  // p2 = Adresse (16 Bit), p1 = Befehl
  A_HA          = 5,  // p1 = HA-Tastenindex (0..), p2 = BTHome-Ereigniscode
};

// BTHome-Ereigniscodes (Objekt 0x3A)
enum BtHomeEvent : uint8_t {
  EV_NONE = 0x00, EV_PRESS = 0x01, EV_DOUBLE = 0x02, EV_TRIPLE = 0x03,
  EV_LONG = 0x04, EV_LONG_DOUBLE = 0x05, EV_LONG_TRIPLE = 0x06, EV_HOLD = 0x80
};

// HID-Codes, die Fire OS versteht
namespace hid {
  // Tastatur
  const uint16_t UP = 0x52, DOWN = 0x51, LEFT = 0x50, RIGHT = 0x4F, ENTER = 0x28;
  // Consumer
  const uint16_t AC_HOME = 0x0223, AC_BACK = 0x0224, MENU = 0x0040;
  const uint16_t PLAY_PAUSE = 0x00CD, FAST_FORWARD = 0x00B3, REWIND = 0x00B4;
  const uint16_t VOL_UP = 0x00E9, VOL_DOWN = 0x00EA, MUTE = 0x00E2;
}

// Samsung-TV (UE55J5500): Adresse 0x0707
namespace samsung {
  const uint16_t ADDR = 0x0707;
  const uint8_t POWER = 0x02, VOL_UP = 0x07, VOL_DOWN = 0x0B, MUTE = 0x0F;
}

#pragma pack(push, 1)
struct Action {
  uint8_t  type;
  uint8_t  p1;
  uint16_t p2;
};
struct KeyMapEntry {
  Action tap;    // kurz
  Action hold;   // lang
  Action dbl;    // doppelt
};
#pragma pack(pop)

static_assert(sizeof(Action) == 4, "Action muss 4 Byte groß sein");
static_assert(sizeof(KeyMapEntry) == 12, "KeyMapEntry muss 12 Byte groß sein");

static const uint8_t HA_BUTTON_COUNT = 12; // Anzahl BTHome-Tasten in HA (Grenze: 31-Byte-Werbepaket)

inline Action act(uint8_t type, uint8_t p1, uint16_t p2) { Action a; a.type = type; a.p1 = p1; a.p2 = p2; return a; }
inline Action none() { return act(A_NONE, 0, 0); }
inline Action ftvKey(uint16_t code) { return act(A_HID_KEY, 0, code); }
inline Action ftvCons(uint16_t usage) { return act(A_HID_CONSUMER, 0, usage); }
inline Action irSamsung(uint8_t cmd) { return act(A_IR_SAMSUNG, cmd, samsung::ADDR); }
inline Action ha(uint8_t idx, uint8_t ev) { return act(A_HA, idx, ev); }

inline void keymapDefaults(KeyMapEntry* m) {
  for (int i = 0; i < K_COUNT; i++) { m[i].tap = none(); m[i].hold = none(); m[i].dbl = none(); }
  m[K_UP].tap    = ftvKey(hid::UP);
  m[K_DOWN].tap  = ftvKey(hid::DOWN);
  m[K_LEFT].tap  = ftvKey(hid::LEFT);
  m[K_RIGHT].tap = ftvKey(hid::RIGHT);
  m[K_OK].tap    = ftvKey(hid::ENTER);
  m[K_BACK].tap  = ftvCons(hid::AC_BACK);
  m[K_HOME].tap  = ftvCons(hid::AC_HOME);
  m[K_MENU].tap  = ftvCons(hid::MENU);
  m[K_REW].tap   = ftvCons(hid::REWIND);
  m[K_PLAY].tap  = ftvCons(hid::PLAY_PAUSE);
  m[K_FF].tap    = ftvCons(hid::FAST_FORWARD);
  m[K_POWER].tap = irSamsung(samsung::POWER);
  m[K_VOLUP].tap = irSamsung(samsung::VOL_UP);
  m[K_VOLDN].tap = irSamsung(samsung::VOL_DOWN);
  m[K_MUTE].tap  = irSamsung(samsung::MUTE);
  // HA-Tasten: kurz / lang / doppelt auf denselben Tastenindex
  const KeyId haKeys[] = { K_MIC, K_APP1, K_APP2, K_APP3, K_APP4, K_GUIDE };
  for (uint8_t i = 0; i < sizeof(haKeys); i++) {
    m[haKeys[i]].tap  = ha(i, EV_PRESS);
    m[haKeys[i]].hold = ha(i, EV_LONG);
    m[haKeys[i]].dbl  = ha(i, EV_DOUBLE);
  }
}

inline int keyByName(const char* name) {
  for (int i = 0; i < K_COUNT; i++) if (strcmp(name, KEY_NAMES[i]) == 0) return i;
  return -1;
}

// Plausibilitätsprüfung für Daten aus Flash oder vom Webinterface
inline bool actionValid(const Action& a) {
  if (a.type > A_HA) return false;
  if (a.type == A_HA && a.p1 >= HA_BUTTON_COUNT) return false;
  return true;
}
