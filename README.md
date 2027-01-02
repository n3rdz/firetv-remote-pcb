# Fire TV Remote PCB

Ersatzplatine für die **Alexa-Sprachfernbedienung (3. Gen.)** des Fire TV Stick 4K Max (Gen 1).
Passt ins Originalgehäuse samt Gummimatte. Jede Taste ist frei belegbar – als Fire-TV-Taste (BLE),
IR-Befehl (TV/Sonos) oder Home-Assistant-Taste (BTHome). Konfiguration über ein Webinterface.

## Status

Phase 0/1 – Test-Firmware und Webinterface fertig, warten auf Testaufbau und Scans.

| Dokument | Inhalt |
|---|---|
| [docs/anforderungen.md](docs/anforderungen.md) | Anforderungen |
| [docs/roadmap.md](docs/roadmap.md) | Phasen und Stand |
| [docs/protokoll.md](docs/protokoll.md) | Keymap-, BTHome- und Konfigurationsprotokoll |
| [docs/hardware-konzept.md](docs/hardware-konzept.md) | Hardware-Konzept und Bauteilkandidaten |
| [docs/schaltplan.md](docs/schaltplan.md) | Schaltungsentwurf Rev 0, Modulwahl, Stückliste |
| [hardware/kicad/firetv-remote.pdf](hardware/kicad/firetv-remote.pdf) | KiCad-Schaltplan Rev 0 (Entwurf) |
| [docs/home-assistant.md](docs/home-assistant.md) | Einrichtung und Beispiel-Automation |
| [firmware/README.md](firmware/README.md) | Testaufbau, Verdrahtung, Flashen, Testplan |
| [docs/testprotokoll.md](docs/testprotokoll.md) | Vorlage für die Testergebnisse |

**Schnellstart:** `firmware/bin/xiao-test-0.1.2.uf2` auf den XIAO ziehen, `webconfig/index.html` in Chrome öffnen.

## Struktur

| Ordner | Inhalt |
|---|---|
| `docs/` | Anforderungen, Roadmap, Messdaten, Scans |
| `hardware/` | KiCad-Projekt, Gerber, Stückliste, Bestückungsdaten |
| `firmware/` | Firmware für den nRF52840 |
| `webconfig/` | Webinterface zur Tastenbelegung (Web Bluetooth) |

## Systemüberblick

```
 Fernbedienung (nRF52840)
   ├─ BLE-Fernbedienung ──────────► Fire TV 4K Max
   ├─ IR-LED ─────────────────────► Samsung TV / Sonos Arc Ultra
   └─ BTHome v2 (BLE-Werbepakete) ─► Shelly Plug PM Gen3 (BT-Scanner „Auto“) ─► Home Assistant
```
