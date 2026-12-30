# Hardware-Konzept (vor den Scans)

> Weiter ausgearbeitet in [schaltplan.md](schaltplan.md) – dort stehen Modulwahl, Teilschaltungen und Stückliste.

Alles hier ist vorläufig. Kontur, Tastenpositionen, Platinendicke und Bauhöhen kommen aus den Scans.

## Blockschaltbild

```
 2× AAA ──┬── VDD (2,0–3,2 V, ohne Regler) ──► nRF52840-Modul
          │                                     │  GPIO × 21 ◄── Tastenpads (Kohle-Kontakte, ENIG)
          │                                     │  GPIO ──► MOSFET ──► IR-LED 940 nm
          └── Puffer-Elko/-Kerko                │  GPIO ──► Versorgung IR-Empfänger (38 kHz)
                                                │  GPIO ◄── IR-Empfänger OUT
                                                │  SWD  ◄── Programmierpads
                                                └  (Status-LED, optional)
```

## Entscheidungen

| Thema | Entscheidung | Begründung |
|---|---|---|
| Funk | fertig zertifiziertes nRF52840-Modul mit Chip-Antenne | keine eigene HF-Entwicklung, CE-konform |
| Tasten | jede Taste an einen eigenen GPIO (keine Matrix), falls das Modul genug Pins hat | Aufwachen aus dem Tiefschlaf direkt per Pin, einfachste Firmware; sonst 5×5-Matrix |
| Versorgung | direkt aus 2× AAA | nRF52840 läuft ab 1,7 V; Batteriemessung intern über VDD, kein Teiler nötig |
| IR-Senden | N-MOSFET (z. B. AO3400A) + Strombegrenzung, LED-Spitzenstrom ~100–200 mA gepulst | Reichweite wie Original |
| Puffer | 100–220 µF + 10 µF nahe LED | IR-Pulse belasten die Batterien sonst stark |
| IR-Empfänger | SMD-Typ 38 kHz, Versorgung per GPIO geschaltet | im Alltag 0 µA |
| Oberfläche | ENIG | dauerhafter Kontakt der Kohlepunkte |
| Programmierung | SWD-Pads (SWDIO, SWCLK, GND, VDD, RESET) | Bootloader einmalig per SWD, danach Updates per Bluetooth |

## Bauteil-Kandidaten (Verfügbarkeit bei JLCPCB/LCSC beim Entwurf prüfen)

| Funktion | Kandidaten |
|---|---|
| nRF52840-Modul | Raytac MDBT50Q-1MV2 · Ebyte E73-2G4M08S1C · Minew MS88SF2 |
| MOSFET | AO3400A |
| IR-LED | 940 nm, SMD oder bedrahtet wie im Original (Position IR-Fenster) |
| IR-Empfänger | Vishay TSOP-Serie oder Everlight IRM-Serie (SMD, 38 kHz) |

## GPIO-Bedarf

21 Tasten + IR-LED + IR-Empfänger (Daten + Versorgung) + optional LED ≈ **25 GPIOs**.
Die genannten Module bieten mehr als 30 – Einzelanschluss aller Tasten ist damit realistisch.

## Was du zusätzlich brauchst

Ein **SWD-Programmer** für das erste Flashen des Bootloaders, z. B. Raspberry Pi Debug Probe oder
ein J-Link EDU Mini. Danach laufen Updates per Bluetooth.

## Offen bis zu den Scans

- Platinendicke → JLCPCB Economic oder Standard
- Kontur, Löcher, Clips, Batteriekontakte
- Lage und Form der Tastenpads (Muster der Kohlepunkte)
- Platz für Modul, Puffer-Elko und IR-Bauteile
