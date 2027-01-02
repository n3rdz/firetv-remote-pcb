// Hardware- und Verhaltenseinstellungen für den Testaufbau (Seeed XIAO nRF52840)
#pragma once

#define FW_VERSION       "0.1.3"
#define DEVICE_NAME      "n3rdz Remote"

// --- Pins Testaufbau -------------------------------------------------------
// IR-LED: für kurze Distanz direkt über 100 Ohm an den Pin, für volle
// Reichweite über einen N-MOSFET/NPN (siehe firmware/README.md)
#define PIN_IR_LED       D0
#define PIN_IR_RECV      D1   // Ausgang IR-Empfänger (TSOP38238 / VS1838B)
#define PIN_IR_PWR       D2   // Versorgung IR-Empfänger (nur im Anlernmodus an)

// Testtasten gegen GND (interner Pull-up). Zuordnung zu logischen Tasten
// steht in xiao-test.ino (TEST_BUTTONS).
#define PIN_BTN_UP       D3
#define PIN_BTN_DOWN     D4
#define PIN_BTN_LEFT     D5
#define PIN_BTN_RIGHT    D6
#define PIN_BTN_OK       D7
#define PIN_BTN_BACK     D8
#define PIN_BTN_HOME     D9
#define PIN_BTN_APP1     D10

// --- Verhalten ------------------------------------------------------------
#define LONG_PRESS_MS    500   // ab hier gilt ein Druck als "lang"
#define DOUBLE_GAP_MS    300   // max. Pause zwischen zwei Klicks für "doppelt"
#define IR_REPEAT_MS     110   // Wiederholrate IR bei gehaltener Taste
#define BTHOME_ADV_MS    1000  // so lange wird ein BTHome-Ereignis gesendet
#define BATTERY_REPORT_MS 3600000UL // Batteriestand stündlich an HA
#define CONFIG_COMBO_MS  5000  // Zurück + Home so lange halten => Konfigmodus
#define CONFIG_MODE_MS   300000 // Konfigmodus endet nach 5 min automatisch
