# Schaltungsentwurf Rev 0 (Endform)

> KiCad-Schaltplan: [hardware/kicad/firetv-remote.pdf](../hardware/kicad/firetv-remote.pdf)

Stand: Entwurf vor den Scans. Kontur, Tastenpads und endgültige Pinzuordnung folgen beim Layout.

## 1. Funkmodul

| | Ebyte E73-2G4M08S1C | Raytac MDBT50Q-1MV2 |
|---|---|---|
| Chip | nRF52840 | nRF52840 |
| Größe | 13 × 18 mm | 10,5 × 15,5 mm |
| Antenne | Keramik | Keramik |
| Lötflächen | 43, seitlich (leicht zu routen) | 61, teils unter dem Modul |
| Funkzulassung | keine CE-Vorzulassung gefunden | vorzertifiziert u. a. CE, FCC |
| JLCPCB/LCSC | C356849, Lagerstand schwankt | C5118826, zuletzt nicht lieferbar |
| Auslieferung | leer, ohne Firmware | leer, ohne Firmware |

**Entscheidung:** E73 für Rev 0 – bei JLCPCB bestückbar und einfach zu routen.
Für ein privat genutztes Einzelstück vertretbar; der Raytac bleibt Option, falls er wieder lieferbar ist.
**Vor der Bestellung Lagerstand prüfen.**

### Pins des E73 (43 Lötflächen)

| Gruppe | Pins | Nutzbar als GPIO |
|---|---|---|
| P0/P1-Pins | P1.11, P1.10, P0.03, P1.13, P0.26, P0.06, P0.08, P1.09, P0.07, P0.20, P0.13, P0.22, P0.24, P1.00, P1.02, P1.04, P1.06 | 17 |
| ohne Port-Präfix | P12, P15, P17 (vermutlich P0.12/0.15/0.17 – im Datenblatt bestätigen) | 3 |
| Analogeingänge | AI0, AI2–AI7 | 7 |
| NFC | NF1, NF2 (als GPIO, wenn NFC per UICR abgeschaltet) | 2 |
| 32-kHz-Quarz | XL1, XL2 (frei, wenn kein Quarz bestückt) | 2 |
| Sonstiges | VCC, VDH, DCH, VBS, 3× GND, RST, SWD, SWC, D−, D+ | – |

**Summe:** 27 sichere GPIOs, bis zu 31 mit NFC- und Quarz-Pins.

### Pin-Budget

| Funktion | Pins |
|---|---|
| 21 Tasten (je ein eigener Pin) | 21 |
| IR-LED (Gate MOSFET) | 1 |
| IR-Empfänger Daten | 1 |
| IR-Empfänger Versorgung | 1 |
| UART TX/RX | 2 |
| Status-LED | 1 |
| **Summe** | **27** |
| Reserve | NFC-Pins (2), Quarz-Pins (2) wenn ohne Quarz |

Passt, aber knapp. Fallback: Tasten als 5 × 5-Matrix (10 statt 21 Pins).

## 2. Teilschaltungen

### Versorgung
- 2× AAA direkt an VCC (2,0–3,2 V), kein Regler. VDH mit VCC verbinden, DCH offen, VBS (USB) an GND bzw. offen
  → Referenzschaltung des E73 im Datenblatt prüfen.
- Puffer: 100 µF (Elko/Polymer oder 2× 47 µF Kerko) + 10 µF + 100 nF nah am Modul.
- Batteriemessung intern über VDD (SAADC), kein Teiler.

### IR senden
```
VBAT ── R_led ── IR-LED ──┐
                          D
GPIO ── 100 Ω ── G   AO3400A
         │                S
       100 kΩ             │
         │                │
        GND ─────────────GND
```
- `R_led` ≈ 6,8 Ω (Spitzenstrom ~200 mA bei 3 V, ~110 mA bei 2,2 V), Bauform 1206.
  Zweiter Footprint parallel für Feinabstimmung.
- 38 kHz kommen in der Endfirmware aus dem **PWM-Peripheriebaustein** (exaktes Timing, kein Bit-Banging).
  IR-Pin daher nicht auf einen der im Datenblatt als „low frequency I/O“ markierten Pins legen.
- LED-Footprint so wählen, dass beide Kandidaten passen, falls Platz am IR-Fenster es erlaubt.

### IR empfangen (Anlernen)
- TSOP75338TT, VS direkt aus einem GPIO (350 µA), 100 nF an VS.
- OUT an GPIO-Eingang (interner Pull-up im Empfänger, optional Pull-up im nRF).
- Arbeitet ab 2,5 V → Anlernen nur mit nicht leeren Batterien.

### Tasten
- Kohlekontakte der Gummimatte: kammförmige Pads (GPIO ↔ GND), Muster aus dem Scan.
- Interner Pull-up, Aufwachen aus dem Tiefschlaf über GPIO-SENSE.

### Programmierung & Test
- SWD-Pads: VCC, SWDIO, SWCLK, RESET, GND (Raster 2,54 mm oder Tag-Connect TC2030).
- UART-Pads: TX, RX, GND – für Updates per USB-Seriell-Adapter nach dem ersten Bootloader-Flash.
- Testpads: VBAT, VDD, IR-Gate, IR-Empfänger-Ausgang.
- Optional: 32,768-kHz-Quarz (3215) + 2× 12 pF an XL1/XL2 – senkt den Ruhestrom etwas. Footprint vorsehen, Bestückung offen.

### Status-LED (optional)
- 0603-LED + 1 kΩ an GPIO, Position je nach Gehäuse.

## 3. Stückliste (Entwurf)

| Ref | Bauteil | LCSC | Hinweis |
|---|---|---|---|
| U1 | Ebyte E73-2G4M08S1C | C356849 | Extended Part |
| U2 | Vishay TSOP75338TT | C499550 | Alternative IRM-H638T/TR2 (C91447) |
| D1 | Vishay VSMB14940 (18°) | C5122797 | Alternative VSMY3940X01 (120°, C962573) |
| Q1 | AO3400A | C344010 | |
| R_led | 6,8 Ω 1206 | Basic | |
| R | 100 Ω, 100 kΩ, 1 kΩ 0402/0603 | Basic | |
| C | 100 µF, 10 µF, 100 nF | Basic/Extended | |
| D2 | Status-LED 0603 | Basic | optional |
| Y1 | 32,768 kHz 3215 + 2× 12 pF | | optional |
| BT | Batteriekontakte | – | aus dem Originalgehäuse übernehmen, Pads nach Scan |

## 4. Offene Punkte

- [ ] E73-Datenblatt: Referenzschaltung VDH/DCH/VBS, „low frequency“-Pins, P12/P15/P17
- [ ] Lagerstand E73 bei JLCPCB zum Bestellzeitpunkt
- [ ] Platz am IR-Fenster → LED-Bauform
- [ ] Platinendicke, Kontur, Tastenpads → Scans
