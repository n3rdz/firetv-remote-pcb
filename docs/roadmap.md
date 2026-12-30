# Roadmap

## Phase 0 – Grundlagen
- [x] Anforderungen festlegen
- [x] Empfang: Shelly Plug PM Gen3, Bluetooth-Scanmodus „Auto“ in HA
- [ ] Scans: Platine (beide Seiten) + Gummimatte von unten, 600 dpi, mit Lineal → `docs/scans/`
- [ ] Messungen: Platinendicke, Außenmaße, Löcher/Clips, Batteriekontakte, IR-Fenster → `docs/messungen.md`
- [ ] Testaufbau bestellen: Seeed XIAO nRF52840, IR-LED 940 nm, IR-Empfänger (TSOP38238/VS1838B)

## Phase 1 – Testaufbau (XIAO)
- [x] Test-Firmware 0.1.0 (BLE-HID, BTHome, IR senden/anlernen, Keymap, Konfig-Service)
- [x] Webinterface-Prototyp
- [x] Hardware-Konzept, Protokoll-Doku, HA-Beispiele
- [ ] Pairing als BLE-Fernbedienung am Fire TV 4K Max
- [ ] Steuerkreuz / OK / Zurück / Home / Menü / Medientasten testen
- [ ] BTHome-Pakete kommen über Shelly in HA an
- [ ] IR: Samsung-Codes senden, Sonos-Reaktion prüfen, Codes anlernen

## Phase 2 – Hardware (Rev 0 = Endform)
- [x] Funkmodul gewählt: Ebyte E73-2G4M08S1C (docs/schaltplan.md)
- [x] Schaltungsentwurf und Stückliste (Entwurf)
- [x] Debug Probe, XIAO und IR-Testmodule bestellt
- [x] Schaltplan KiCad (Entwurf, hardware/kicad/firetv-remote.pdf)
- [ ] Schaltplan-Review mit P.
- [ ] Platinenkontur und Tastenpads aus Scans
- [ ] Layout, Gerber, Stückliste, Bestückungsdaten
- [ ] Bestellung bei JLCPCB

## Phase 3 – Firmware & Webinterface
- [x] Keymap-Engine, Flash-Speicher
- [ ] DFU-Update per Bluetooth
- [x] Konfigurations-GATT-Service (Prototyp)
- [x] Webinterface (Prototyp)
- [ ] Absicherung des Konfig-Service
- [ ] Tiefschlaf + Batteriemessung
