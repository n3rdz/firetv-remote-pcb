# Anforderungen

## Ausgangslage

- Fire TV Stick 4K Max (Gen 1, 2021), Fire OS 7
- Originalfernbedienung: Alexa-Sprachfernbedienung (3. Gen.)
- TV: Samsung UE55J5500, Soundbar: Sonos Arc Ultra
- Home Assistant mit mehreren Shelly Plug PM Gen3 als Bluetooth-Empfänger
- Sprachsteuerung wird **nicht** benötigt – die Mikrofontaste wird frei belegbar

## Hardware

- [ ] Ersatzplatine, mechanisch passend für Originalgehäuse und Gummimatte
- [ ] nRF52840 als fertig zertifiziertes Funkmodul (keine eigene Antennenentwicklung)
- [ ] Alle Tasten direkt am Chip (eigener Pin oder vom Chip gescannte Matrix), keine festen Zuordnungen
- [ ] IR-LED (940 nm) mit MOSFET-Treiber, Sendeleistung vergleichbar mit Original
- [ ] IR-Empfänger (z. B. TSOP38238) zum Anlernen, per GPIO/MOSFET schaltbar (nur im Anlernmodus bestromt)
- [ ] Versorgung aus 2× AAA (ca. 2,0–3,2 V), direkt ohne Spannungsregler
- [ ] Pufferkondensator für IR-Pulse
- [ ] Kontaktflächen für Gummimatte in ENIG (vergoldet)
- [ ] SWD-Programmierpads für das erste Flashen (Raspberry Pi Debug Probe)
- [ ] UART-Pads (TX, RX, GND) für Updates per USB-Seriell-Adapter
- [ ] Testpads (VBAT, VDD, IR-Gate, IR-Empfänger) und einige freie GPIOs auf Pads
- [ ] Bestückungsoptionen: zweiter LED-Widerstand, optionaler 32-kHz-Quarz
- [ ] Rev 0 direkt in Endform (Originalgehäuse), siehe docs/schaltplan.md
- [ ] Status-LED (sofern im Original vorhanden / Platz)
- [ ] Bestückung durch JLCPCB (Bauteile aus deren Bibliothek)

## Firmware

- [ ] BLE-HID-Fernbedienung für Fire TV (Steuerkreuz, OK, Zurück, Home, Menü, Spulen, Play/Pause)
- [ ] BTHome v2 für Home Assistant, 12 HA-Tasten (je kurz/lang/doppelt) + Batteriestand, optional AES-verschlüsselt
- [ ] IR senden: Samsung-Vorlagen + angelernte Codes
- [ ] IR anlernen über den Empfänger
- [ ] Keymap pro Taste: kurz / lang / doppelt, mehrere Aktionen je Taste möglich
- [ ] Tiefschlaf, Aufwachen per Tastendruck
- [ ] Belegung im Flash, bleibt bei Batteriewechsel erhalten
- [ ] Firmware-Update per Bluetooth (DFU)
- [ ] Hardware so auslegen, dass Thread/Matter später per Firmware möglich bliebe

## Webinterface

- [ ] Konfigurationsmodus per Tastenkombination (z. B. Zurück + Home 5 s)
- [ ] Verbindung per Web Bluetooth (Chrome/Edge am PC, Android; iPhone über Bluefy)
- [ ] Pro Taste wählen: Fire TV / IR / Home Assistant, je für kurz/lang/doppelt
- [ ] IR anlernen per Klick
- [ ] Export / Import der Belegung als Datei

## Vorgeschlagene Startbelegung

| Taste | Ziel |
|---|---|
| Steuerkreuz, OK, Zurück, Home, Menü | Fire TV (BLE) |
| Zurückspulen, Play/Pause, Vorspulen | Fire TV (BLE) |
| Ein/Aus, Lautstärke +/−, Stumm | IR (Samsung) |
| Mikrofon, 4 App-Tasten, Guide (falls vorhanden) | Home Assistant (BTHome) |

## Offene Punkte

- [ ] Hat die Fernbedienung eine Guide-Taste?
- [ ] Platinendicke (entscheidet über JLCPCB Economic vs. Standard-Bestückung)
- [ ] Reagiert die Sonos Arc Ultra auf Samsung-Lautstärkecodes?
- [ ] Empfang BTHome über Shelly Plug PM Gen3 verifizieren
