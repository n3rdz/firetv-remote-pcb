# Hardware

| Datei | Inhalt |
|---|---|
| `kicad/firetv-remote.kicad_pro` / `.kicad_sch` | KiCad-7-Projekt, Schaltplan Rev 0 (Entwurf) |
| `kicad/firetv-remote.pdf` | Schaltplan als PDF |
| `kicad/remote.kicad_sym` | Projektsymbole (E73, TSOP75338TT) |
| `kicad/generate_schematic.py` | erzeugt Schaltplan und Symbole – bitte dort ändern, nicht im Editor |

Der Schaltplan verbindet über Netz-Labels direkt an den Pins (keine Drähte).
Neu erzeugen: `python3 kicad/generate_schematic.py`, danach PDF mit
`kicad-cli sch export pdf -o kicad/firetv-remote.pdf kicad/firetv-remote.kicad_sch`.

Geprüft per Netzliste: alle Pins wie vorgesehen verbunden; offen sind nur USB D+/D−, DCH und VBS (bewusst).

**Noch offen bis zum Layout** (siehe `docs/schaltplan.md`): Footprints für E73, TSOP75338TT, IR-LED,
Kohle-Tastenpads und Batteriekontakte; Platinenkontur aus den Scans.
