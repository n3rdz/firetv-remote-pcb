# Firmware

## Testaufbau: Seeed XIAO nRF52840

### Einkaufsliste

| Teil | Hinweis |
|---|---|
| Seeed XIAO nRF52840 | die normale Version, nicht „Sense“ nötig |
| IR-LED 940 nm (z. B. TSAL6200) | + 100 Ω für kurze Distanz, für volle Reichweite zusätzlich N-MOSFET (z. B. 2N7000/AO3400) und ca. 10 Ω |
| IR-Empfänger 38 kHz (TSOP38238 oder VS1838B) | |
| 8 Taster, Steckbrett, Kabel | optional – alles geht auch über den seriellen Monitor |

### Verdrahtung

| XIAO | an |
|---|---|
| D0 | IR-LED Anode über 100 Ω (Kathode an GND) – bzw. Gate des MOSFET |
| D1 | IR-Empfänger OUT |
| D2 | IR-Empfänger VCC (wird nur im Anlernmodus eingeschaltet) |
| GND | IR-Empfänger GND, IR-LED Kathode, alle Taster |
| D3 … D10 | Taster gegen GND: Hoch, Runter, Links, Rechts, OK, Zurück, Home, App1 |

IR-LED mit MOSFET (volle Reichweite): 3V3 → 10 Ω → LED → Drain, Source → GND, Gate ← D0.

### Flashen ohne eigene Toolchain

1. XIAO per USB-C anschließen, **zweimal schnell Reset** drücken → Laufwerk `XIAO-SENSE`/`XIAO-BOOT` erscheint.
2. `bin/xiao-test-0.1.0.uf2` auf das Laufwerk ziehen. Fertig.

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
- IR wird per Software moduliert; bei laufender BLE-Verbindung kann das Timing leicht schwanken.
- Die Konfig-Kennungen sind im Konfigmodus ohne Kopplung beschreibbar.
