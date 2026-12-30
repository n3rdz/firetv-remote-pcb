// BTHome v2: Aufbau der Service-Daten (UUID 0xFCD2), unverschlüsselt.
// Spezifikation: https://bthome.io/format/
#pragma once
#include <stdint.h>

// Geräteinfo-Byte: Bit 0 = Verschlüsselung (0), Bit 2 = "trigger based" (1),
// Bits 5-7 = Version 2  =>  0b0100_0100 = 0x44
static const uint8_t BTHOME_DEVICE_INFO = 0x44;

// Schreibt die Service-Daten inkl. UUID (little endian) nach out.
// events: ein Eintrag pro HA-Taste (EV_NONE außer der gedrückten Taste).
// Rückgabe: Länge in Byte. out muss >= 7 + 2*n Byte groß sein.
// Objekte stehen nach ID aufsteigend: 0x00 Paket-ID, 0x01 Batterie, 0x3A Tasten.
inline uint8_t bthomeBuild(uint8_t* out, uint8_t packetId, uint8_t batteryPct,
                           const uint8_t* events, uint8_t n) {
  uint8_t i = 0;
  out[i++] = 0xD2; out[i++] = 0xFC;        // UUID 0xFCD2
  out[i++] = BTHOME_DEVICE_INFO;
  out[i++] = 0x00; out[i++] = packetId;    // Paket-ID (HA verwirft Duplikate)
  out[i++] = 0x01; out[i++] = batteryPct;  // Batterie in %
  for (uint8_t k = 0; k < n; k++) { out[i++] = 0x3A; out[i++] = events[k]; }
  return i;
}
