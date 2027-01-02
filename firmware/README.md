# Firmware

## Testaufbau: Seeed XIAO nRF52840

### Einkaufsliste

| Teil | Hinweis |
|---|---|
| Seeed XIAO nRF52840 | die normale Version, nicht „Sense“ nötig |
| IR-Sender- und IR-Empfänger-Modul (38 kHz, Arduino-Set, Pins DAT/VCC/GND) | Reichweite ohne Treiber ca. 1–2 m, zum Testen ausreichend |
| Raspberry Pi Debug Probe | erst für die eigene Platine nötig |
| Steckbrücken | optional – Tasten lassen sich auch mit einer Brücke gegen GND auslösen |

### Verdrahtung

| XIAO | an |
|---|---|
| D0 | IR-Sender DAT |
| D1 | IR-Empfänger DAT |
| 3V3 | IR-Sender VCC und IR-Empfänger VCC (Empfänger-Modul hat eine Kontroll-LED, daher nicht an D2) |
| GND | GND beider Module |
| D3 … D10 | Tasten: Brücke gegen GND = Druck (Hoch, Runter, Links, Rechts, OK, Zurück, Home, App1) |

Achtung: Die Pin-Reihenfolge ist auf den Modulen unterschiedlich – nach Beschriftung verdrahten.

### Flashen ohne eigene Toolchain

1. XIAO per USB-C anschließen, **zweimal schnell Reset** drücken → Laufwerk `XIAO-SENSE`/`XIAO-BOOT` erscheint.
2. `bin/xiao-test-0.1.3.uf2` auf das Laufwerk ziehen. Fertig.

### Selbst bauen (Arduino-IDE)

1. Boardverwalter-URL hinzufügen: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. Paket **„Seeed nRF52 Boards“** installieren (nicht „mbed-enabled“), Board **Seeed XIAO nRF52840**.
3. Bibliothek **IRremote** (≥ 4.4) installieren.
4. Ordner `xiao-test` öffnen und hochladen. Der Code liegt in `remote.cpp`.

### Testplan

Seriellen Monitor mit 115200 Baud öffnen, `help` eingeben.

1. **Fire TV koppeln:** Fire TV → Einstellungen → Controller & Bluetooth-Geräte → Andere Bluetooth-Geräte →
   Bluetooth-Gerät hinzufügen → „n3rdz Remote“. Blaue LED leuchtet, wenn verbunden.
2. **Navigation:** `key up`, `key ok`, `key back`, `key home`, `key menu`, `key play_pause`, `hold down 1500`
3. **Home Assistant:** `battery`, `ha 1 press`, `ha 12 press`, `ha 1 long`, `ha 1 double` → in HA erscheint ein **BTHome**-Gerät
   (Einstellungen → Geräte & Dienste → Entdeckt). Danach siehe `docs/home-assistant.md`.
4. **IR:** `key vol_up`, `key mute`, `key power` → reagiert der Samsung-TV? Reagiert die Sonos auf die Lautstärke?
5. **IR anlernen:** `learn on`, Original-Fernbedienung (Sonos/TV) auf den Empfänger richten, Ausgabe notieren, `learn off`.
6. **Gesten mit Tastern:** App1 kurz / lang / doppelt drücken.
7. **Webinterface:** Zurück + Home 5 s halten (oder `config on`), dann `webconfig/index.html` in Chrome öffnen.

Ergebnisse bitte in `docs/testprotokoll.md` festhalten.

## Aufbau des Codes

| Datei | Inhalt |
|---|---|
| `xiao-test/remote.cpp` | Hauptprogramm: BLE, IR, Advertising, Konfig-Service, serielle Befehle |
| `xiao-test/keymap.h` | Datenmodell und Standardbelegung (PC-testbar) |
| `xiao-test/gesture.h` | Erkennung kurz/lang/doppelt (PC-testbar) |
| `xiao-test/bthome.h` | BTHome-v2-Pakete (PC-testbar) |
| `xiao-test/config.h` | Pins und Zeiten |
| `test/test_host.cpp` | PC-Tests: `g++ -std=c++17 -I../xiao-test test_host.cpp -o t && ./t` |

## Bekannte Grenzen des Testaufbaus

- Kein Tiefschlaf und keine Batteriemessung (kommt mit der eigenen Platine).
- IR-Senden läuft über die PWM-Hardware (exaktes 38-kHz-Timing, unabhängig von Bluetooth).
- IR-Anlernen misst per Software; seriell (`learn on`) pausiert Bluetooth dafür bis zu 30 s. Über das Webinterface ist Anlernen noch unzuverlässig (DMA-Aufzeichnung geplant).
- Die Konfig-Kennungen sind im Konfigmodus ohne Kopplung beschreibbar.
