// BTHome v2: Aufbau der Service-Daten (UUID 0xFCD2), unverschlüsselt.
// Spezifikation: https://bthome.io/format/
#pragma once
#include <stdint.h>

// Geräteinfo-Byte: Bit 0 = Verschlüsselung (0), Bit 2 = "trigger based" (1),
// Bits 5-7 = Version 2  =>  0b0100_0100 = 0x44
static const uint8_t BTHOME_DEVICE_INFO = 0x44;

// Tastenpaket: UUID, Geräteinfo, Paket-ID, dann ein 0x3A-Objekt pro HA-Taste
// (EV_NONE außer der gedrückten). Kein Batteriewert, damit 12 Tasten passen:
// Service-Daten 5 + 2*12 = 29 Byte + 2 Byte AD-Kopf = 31 Byte (ohne Flags).
// Rückgabe: Länge in Byte. out muss >= 5 + 2*n Byte groß sein.
inline uint8_t bthomeBuildButtons(uint8_t* out, uint8_t packetId, const uint8_t* events, uint8_t n) {
  uint8_t i = 0;
  out[i++] = 0xD2; out[i++] = 0xFC;        // UUID 0xFCD2
  out[i++] = BTHOME_DEVICE_INFO;
  out[i++] = 0x00; out[i++] = packetId;    // Paket-ID (HA verwirft Duplikate)
  for (uint8_t k = 0; k < n; k++) { out[i++] = 0x3A; out[i++] = events[k]; }
  return i;
}

// Batteriepaket (wird selten gesendet, enthält keine Tastenereignisse)
inline uint8_t bthomeBuildBattery(uint8_t* out, uint8_t packetId, uint8_t batteryPct) {
  uint8_t i = 0;
  out[i++] = 0xD2; out[i++] = 0xFC;
  out[i++] = BTHOME_DEVICE_INFO;
  out[i++] = 0x00; out[i++] = packetId;
  out[i++] = 0x01; out[i++] = batteryPct;  // Batterie in %
  return i;
}
