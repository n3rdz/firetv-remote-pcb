# Fire TV Remote PCB

Ersatzplatine für die **Alexa-Sprachfernbedienung (3. Gen.)** des Fire TV Stick 4K Max (Gen 1).
Passt ins Originalgehäuse samt Gummimatte. Jede Taste ist frei belegbar – als Fire-TV-Taste (BLE),
IR-Befehl (TV/Sonos) oder Home-Assistant-Taste (BTHome). Konfiguration über ein Webinterface.

## Status

Phase 0 – Anforderungen & Testaufbau. Siehe [docs/anforderungen.md](docs/anforderungen.md)
und [docs/roadmap.md](docs/roadmap.md).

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
