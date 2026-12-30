// Erkennung kurz / lang / doppelt je Taste. Reines C++, am PC testbar.
//
// Regeln:
// - Hat eine Taste nur eine "kurz"-Aktion, wird sie sofort ausgelöst:
//   onDown beim Drücken, onUp beim Loslassen (wichtig fürs Scrollen am Fire TV
//   und für Lautstärke halten).
// - Hat sie zusätzlich "lang" und/oder "doppelt", wird gewartet, bis klar ist,
//   was gemeint war; dann kommt genau ein onTap mit der passenden Aktion.
#pragma once
#include <stdint.h>
#include "keymap.h"

struct GestureCallbacks {
  void (*onDown)(uint8_t key, const Action& a);  // Sofortmodus: gedrückt
  void (*onUp)(uint8_t key, const Action& a);    // Sofortmodus: losgelassen
  void (*onTap)(uint8_t key, const Action& a);   // Gestenmodus: einmal auslösen
};

struct KeyState {
  bool     down = false;
  bool     immediate = false;
  bool     holdFired = false;
  uint8_t  clicks = 0;
  uint32_t tDown = 0;
  uint32_t tUp = 0;
};

class GestureEngine {
public:
  GestureEngine(const KeyMapEntry* map, GestureCallbacks cb, uint32_t longMs, uint32_t gapMs)
    : map_(map), cb_(cb), longMs_(longMs), gapMs_(gapMs) {}

  void press(uint8_t k, uint32_t now) {
    KeyState& s = st_[k];
    if (s.down) return;
    s.down = true; s.tDown = now; s.holdFired = false;
    const KeyMapEntry& m = map_[k];
    s.immediate = (m.hold.type == A_NONE && m.dbl.type == A_NONE);
    if (s.immediate) { if (m.tap.type != A_NONE) cb_.onDown(k, m.tap); }
  }

  void release(uint8_t k, uint32_t now) {
    KeyState& s = st_[k];
    if (!s.down) return;
    s.down = false;
    const KeyMapEntry& m = map_[k];
    if (s.immediate) { if (m.tap.type != A_NONE) cb_.onUp(k, m.tap); return; }
    if (s.holdFired) { s.clicks = 0; return; }
    s.clicks++; s.tUp = now;
    if (m.dbl.type == A_NONE) { fire(k, m.tap); s.clicks = 0; }
    else if (s.clicks >= 2)   { fire(k, m.dbl); s.clicks = 0; }
  }

  void tick(uint32_t now) {
    for (uint8_t k = 0; k < K_COUNT; k++) {
      KeyState& s = st_[k];
      const KeyMapEntry& m = map_[k];
      if (s.immediate) continue;
      if (s.down && !s.holdFired && m.hold.type != A_NONE && now - s.tDown >= longMs_) {
        fire(k, m.hold); s.holdFired = true; s.clicks = 0;
      }
      if (!s.down && s.clicks == 1 && now - s.tUp > gapMs_) { fire(k, m.tap); s.clicks = 0; }
    }
  }

  bool isDown(uint8_t k) const { return st_[k].down; }
  bool isImmediateDown(uint8_t k) const { return st_[k].down && st_[k].immediate; }

private:
  void fire(uint8_t k, const Action& a) { if (a.type != A_NONE) cb_.onTap(k, a); }
  const KeyMapEntry* map_;
  GestureCallbacks cb_;
  uint32_t longMs_, gapMs_;
  KeyState st_[K_COUNT];
};
