// IR-Kodierung für die PWM-Hardware: Jeder Eintrag der Sequenz ist genau eine
// Trägerperiode (38 kHz). Markierung = Tastverhältnis ~1/3, Pause = aus.
// Reines C++, am PC testbar.
#pragma once
#include <stdint.h>

static const uint16_t IR_PWM_TOP   = 421;                 // 16 MHz / 421 = 38,0 kHz
static const uint16_t IR_PWM_MARK  = 140 | 0x8000;        // Bit 15: Ausgang high, solange Zähler < Wert
static const uint16_t IR_PWM_SPACE = 0   | 0x8000;        // immer low
static const uint16_t IR_SEQ_MAX   = 3600;                // reicht für ein volles NEC-/Samsung-Telegramm

struct IrSeq {
  uint16_t buf[IR_SEQ_MAX];
  uint16_t len = 0;
  bool overflow = false;

  void reset() { len = 0; overflow = false; }
  void add(bool mark, uint32_t us) {
    uint32_t n = (us * 38 + 500) / 1000;  // Anzahl Trägerperioden, gerundet
    while (n--) {
      if (len >= IR_SEQ_MAX) { overflow = true; return; }
      buf[len++] = mark ? IR_PWM_MARK : IR_PWM_SPACE;
    }
  }
  // Pulsdistanz-Kodierung, LSB zuerst (NEC & Samsung)
  void bits(uint32_t data, uint8_t count, uint32_t markUs, uint32_t oneUs, uint32_t zeroUs) {
    for (uint8_t i = 0; i < count; i++) {
      add(true, markUs);
      add(false, (data >> i) & 1 ? oneUs : zeroUs);
    }
  }
};

// Samsung32: 4500/4500 Kopf, Adresse 16 Bit, Befehl 8 Bit, invertierter Befehl 8 Bit
inline void irEncodeSamsung(IrSeq& s, uint16_t address, uint8_t command) {
  s.reset();
  s.add(true, 4500); s.add(false, 4500);
  uint32_t data = (uint32_t)address | ((uint32_t)command << 16) | ((uint32_t)(uint8_t)~command << 24);
  s.bits(data, 32, 560, 1690, 560);
  s.add(true, 560);
  s.add(false, 2000);  // Ruhe am Ende
}

// NEC: 9000/4500 Kopf; Adresse 8 Bit + invertiert (oder 16 Bit erweitert), Befehl + invertiert
inline void irEncodeNec(IrSeq& s, uint16_t address, uint8_t command) {
  s.reset();
  s.add(true, 9000); s.add(false, 4500);
  uint32_t addr = address > 0xFF ? address : (uint32_t)(address | ((uint8_t)~address << 8));
  uint32_t data = addr | ((uint32_t)command << 16) | ((uint32_t)(uint8_t)~command << 24);
  s.bits(data, 32, 560, 1690, 560);
  s.add(true, 560);
  s.add(false, 2000);
}
