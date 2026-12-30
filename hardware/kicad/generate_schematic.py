#!/usr/bin/env python3
"""
Erzeugt den KiCad-7-Schaltplan firetv-remote.kicad_sch und die Projektbibliothek remote.kicad_sym.

Verbindungen laufen über Netz-Labels direkt an den Pins (keine Drähte) – übersichtlich und
ohne Geometrie-Fehler. Aufruf:  python3 generate_schematic.py [Pfad zu KiCad-Symbolbibliotheken]
"""
import os, re, sys, uuid, json

HERE = os.path.dirname(os.path.abspath(__file__))
KLIB = sys.argv[1] if len(sys.argv) > 1 else "/usr/share/kicad/symbols"
PROJECT = "firetv-remote"
ROOT_UUID = "6f2b6c1e-1d3a-4c8e-9b7a-2f4e5d6c7b80"

def uid(seed):  # stabile UUIDs, damit Git-Diffs klein bleiben
    return str(uuid.uuid5(uuid.NAMESPACE_URL, f"{PROJECT}/{seed}"))

# ---------------------------------------------------------------------------
# Eigene Symbole
E73_PINS = [  # (Pad, Name, Typ)
    (1, "P1.11", "bidirectional"), (2, "P1.10", "bidirectional"), (3, "P0.03", "bidirectional"),
    (4, "AI4", "bidirectional"), (5, "GND", "power_in"), (6, "P1.13", "bidirectional"),
    (7, "AI0", "bidirectional"), (8, "AI5", "bidirectional"), (9, "AI7", "bidirectional"),
    (10, "AI6", "bidirectional"), (11, "XL1", "bidirectional"), (12, "P0.26", "bidirectional"),
    (13, "XL2", "bidirectional"), (14, "P0.06", "bidirectional"), (15, "AI3", "bidirectional"),
    (16, "P0.08", "bidirectional"), (17, "P1.09", "bidirectional"), (18, "AI2", "bidirectional"),
    (19, "VCC", "power_in"), (20, "P12", "bidirectional"), (21, "GND", "passive"),
    (22, "P0.07", "bidirectional"), (23, "VDH", "power_in"), (24, "GND", "passive"),
    (25, "DCH", "passive"), (26, "RST", "input"), (27, "VBS", "passive"),
    (28, "P15", "bidirectional"), (29, "D-", "bidirectional"), (30, "P17", "bidirectional"),
    (31, "D+", "bidirectional"), (32, "P0.20", "bidirectional"), (33, "P0.13", "bidirectional"),
    (34, "P0.22", "bidirectional"), (35, "P0.24", "bidirectional"), (36, "P1.00", "bidirectional"),
    (37, "SWD", "bidirectional"), (38, "P1.02", "bidirectional"), (39, "SWC", "input"),
    (40, "P1.04", "bidirectional"), (41, "NF1", "bidirectional"), (42, "P1.06", "bidirectional"),
    (43, "NF2", "bidirectional"),
]

def fmt(v):
    s = f"{v:.2f}".rstrip("0").rstrip(".")
    return s if s not in ("-0", "") else "0"

def sym_props(ref, value, fp="", ds="", extra=None, ref_xy=(0, 0), val_xy=(0, -2.54)):
    out = [f'(property "Reference" "{ref}" (at {fmt(ref_xy[0])} {fmt(ref_xy[1])} 0) (effects (font (size 1.27 1.27))))',
           f'(property "Value" "{value}" (at {fmt(val_xy[0])} {fmt(val_xy[1])} 0) (effects (font (size 1.27 1.27))))',
           f'(property "Footprint" "{fp}" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))',
           f'(property "Datasheet" "{ds}" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))']
    for k, v in (extra or {}).items():
        out.append(f'(property "{k}" "{v}" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))')
    return "\n    ".join(out)

def e73_symbol():
    left = E73_PINS[:22]
    right = E73_PINS[22:]
    h = max(len(left), len(right)) * 2.54
    top = h / 2
    pins = []
    for i, (n, name, t) in enumerate(left):
        y = top - 1.27 - i * 2.54
        pins.append(f'(pin {t} line (at -15.24 {fmt(y)} 0) (length 2.54) (name "{name}" (effects (font (size 1.27 1.27)))) (number "{n}" (effects (font (size 1.27 1.27)))))')
    for i, (n, name, t) in enumerate(right):
        y = top - 1.27 - i * 2.54
        pins.append(f'(pin {t} line (at 15.24 {fmt(y)} 180) (length 2.54) (name "{name}" (effects (font (size 1.27 1.27)))) (number "{n}" (effects (font (size 1.27 1.27)))))')
    return f'''(symbol "E73-2G4M08S1C" (in_bom yes) (on_board yes)
    {sym_props("U", "E73-2G4M08S1C", "remote:E73-2G4M08S1C", "https://www.lcsc.com/product-detail/C356849.html", {"LCSC": "C356849"}, (0, top + 1.27), (0, -top - 1.27))}
    (symbol "E73-2G4M08S1C_0_1" (rectangle (start -12.7 {fmt(top)}) (end 12.7 {fmt(-top)}) (stroke (width 0.254) (type default)) (fill (type background))))
    (symbol "E73-2G4M08S1C_1_1"
      {chr(10).join("      " + p for p in pins)}
    )
  )'''

def tsop_symbol():
    return f'''(symbol "TSOP75338TT" (in_bom yes) (on_board yes)
    {sym_props("U", "TSOP75338TT", "remote:TSOP75338TT", "https://www.lcsc.com/product-detail/C499550.html", {"LCSC": "C499550"}, (0, 6.35), (0, -6.35))}
    (symbol "TSOP75338TT_0_1" (rectangle (start -5.08 5.08) (end 5.08 -5.08) (stroke (width 0.254) (type default)) (fill (type background))))
    (symbol "TSOP75338TT_1_1"
      (pin output line (at 7.62 0 180) (length 2.54) (name "OUT" (effects (font (size 1.27 1.27)))) (number "1" (effects (font (size 1.27 1.27)))))
      (pin power_in line (at 0 7.62 270) (length 2.54) (name "VS" (effects (font (size 1.27 1.27)))) (number "3" (effects (font (size 1.27 1.27)))))
      (pin power_in line (at 0 -7.62 90) (length 2.54) (name "GND" (effects (font (size 1.27 1.27)))) (number "2" (effects (font (size 1.27 1.27)))))
    )
  )'''

CUSTOM = {"E73-2G4M08S1C": e73_symbol(), "TSOP75338TT": tsop_symbol()}

# ---------------------------------------------------------------------------
# KiCad-Bibliotheken lesen
def extract_symbol(libfile, name):
    txt = open(os.path.join(KLIB, libfile + ".kicad_sym"), encoding="utf-8").read()
    m = re.search(r'\(symbol "' + re.escape(name) + r'"', txt)
    if not m:
        raise SystemExit(f"Symbol {name} nicht in {libfile}")
    i, depth = m.start(), 0
    for j in range(i, len(txt)):
        if txt[j] == "(": depth += 1
        elif txt[j] == ")":
            depth -= 1
            if depth == 0:
                body = txt[i:j + 1]
                if "(extends" in body:
                    raise SystemExit(f"{libfile}:{name} ist abgeleitet – Basissymbol verwenden")
                return body
    raise SystemExit("Klammerfehler")

def pins_of(body):
    pins = {}
    for m in re.finditer(r'\(pin \w+ \w+ \(at ([-\d.]+) ([-\d.]+) (\d+)\).*?\(number "([^"]+)"', body, re.S):
        pins[m.group(4)] = (float(m.group(1)), float(m.group(2)), int(m.group(3)))
    return pins

LIB = {}  # lib_id -> (body, pins)
def lib(lib_id):
    if lib_id not in LIB:
        libname, name = lib_id.split(":")
        body = CUSTOM[name] if libname == "remote" else extract_symbol(libname, name)
        LIB[lib_id] = (body, pins_of(body))
    return LIB[lib_id]

# ---------------------------------------------------------------------------
# Schaltplan aufbauen
items, labels, ncs, texts = [], [], [], []

LABEL_ANGLE = {0: 180, 180: 0, 90: 270, 270: 90}
JUSTIFY = {0: "left", 180: "right", 90: "left", 270: "right"}

def place(lib_id, ref, value, x, y, nets, fp="", lcsc="", dnp=False, extra=None, note=""):
    body, pins = lib(lib_id)
    props = {"Reference": ref, "Value": value, "Footprint": fp, "Datasheet": ""}
    if lcsc: props["LCSC"] = lcsc
    if note: props["Hinweis"] = note
    props.update(extra or {})
    pl = []
    for k, v in props.items():
        if k == "Reference":   at, hide = (x + 2.54, y - 3.81), ""
        elif k == "Value":     at, hide = (x + 2.54, y + 3.81), ""
        else:                  at, hide = (x, y), " hide"
        pl.append(f'(property "{k}" "{v}" (at {fmt(at[0])} {fmt(at[1])} 0) (effects (font (size 1.27 1.27)) (justify left){hide}))')
    pin_uuids = "\n    ".join(f'(pin "{n}" (uuid {uid(ref + "/pin/" + n)}))' for n in pins)
    items.append(f'''  (symbol (lib_id "{lib_id}") (at {fmt(x)} {fmt(y)} 0) (unit 1)
    (in_bom {"no" if lib_id.startswith("power:") else "yes"}) (on_board {"no" if lib_id.startswith("power:") else "yes"}) (dnp {"yes" if dnp else "no"})
    (uuid {uid(ref)})
    {chr(10).join("    " + p for p in pl).strip()}
    {pin_uuids}
    (instances (project "{PROJECT}" (path "/{ROOT_UUID}" (reference "{ref}") (unit 1))))
  )''')
    for n, (px, py, ang) in pins.items():
        sx, sy = x + px, y - py
        net = nets.get(n)
        if net is None:
            raise SystemExit(f"{ref}: Pin {n} ohne Netz")
        if net == "NC":
            ncs.append(f'  (no_connect (at {fmt(sx)} {fmt(sy)}) (uuid {uid(ref + "/nc/" + n)}))')
        else:
            la = LABEL_ANGLE[ang]
            labels.append(f'  (label "{net}" (at {fmt(sx)} {fmt(sy)} {la}) (fields_autoplaced) (effects (font (size 1.27 1.27)) (justify {JUSTIFY[la]} bottom)) (uuid {uid(ref + "/lbl/" + n)}))')

def text(s, x, y, size=2.0):
    s = s.replace('"', "'")
    texts.append(f'  (text "{s}" (at {fmt(x)} {fmt(y)} 0) (effects (font (size {size} {size}) bold) (justify left bottom)) (uuid {uid("txt/" + s)}))')

R0603, C0603, C0805, C1206 = "Resistor_SMD:R_0603_1608Metric", "Capacitor_SMD:C_0603_1608Metric", "Capacitor_SMD:C_0805_2012Metric", "Capacitor_SMD:C_1206_3216Metric"

# --- Funkmodul -------------------------------------------------------------
KEYS = ["POWER", "MIC", "UP", "DOWN", "LEFT", "RIGHT", "OK", "BACK", "HOME", "MENU", "REWIND",
        "PLAY", "FFWD", "VOLUP", "VOLDN", "MUTE", "APP1", "APP2", "APP3", "APP4", "GUIDE"]
KEY_PADS = ["P1.11", "P1.10", "P0.03", "AI4", "P1.13", "AI0", "AI5", "AI7", "AI6", "P0.26", "AI3",
            "P1.09", "AI2", "P12", "P0.07", "P15", "P17", "P1.00", "P1.02", "P1.04", "P1.06"]
assert len(KEYS) == len(KEY_PADS) == 21
pad_net = {name: "KEY_" + k for name, k in zip(KEY_PADS, KEYS)}
pad_net.update({
    "GND": "GND", "VCC": "VBAT", "VDH": "VBAT", "DCH": "NC", "VBS": "NC", "D-": "NC", "D+": "NC",
    "RST": "RESET", "SWD": "SWDIO", "SWC": "SWCLK",
    "XL1": "XL1", "XL2": "XL2",
    "P0.06": "UART_TX", "P0.08": "UART_RX",
    "P0.13": "IR_TX", "P0.20": "IR_RX", "P0.22": "IR_RX_PWR", "P0.24": "STATUS_LED",
    "NF1": "SPARE1", "NF2": "SPARE2",
})
place("remote:E73-2G4M08S1C", "U1", "E73-2G4M08S1C", 101.6, 139.7,
      {str(n): pad_net[name] for n, name, _ in E73_PINS}, fp="remote:E73-2G4M08S1C", lcsc="C356849",
      note="Pad-Namen laut LCSC-Footprint; Zuordnung zu nRF-Pins vor Firmware-Port im Datenblatt prüfen")
text("Funkmodul nRF52840 (Ebyte E73)", 76.2, 106.68)

# --- Versorgung ------------------------------------------------------------
text("Versorgung 2x AAA, ohne Regler", 20.32, 25.4)
place("Device:Battery", "BT1", "2x AAA", 25.4, 40.64, {"1": "VBAT", "2": "GND"}, fp="", note="Kontakte aus Originalgehäuse, Pads nach Scan")
place("Device:C", "C1", "100uF", 40.64, 40.64, {"1": "VBAT", "2": "GND"}, fp=C1206, note="6,3 V X5R oder 2x 47 uF")
place("Device:C", "C2", "10uF", 53.34, 40.64, {"1": "VBAT", "2": "GND"}, fp=C0805)
place("Device:C", "C3", "100nF", 66.04, 40.64, {"1": "VBAT", "2": "GND"}, fp=C0603, note="nah an U1 VCC")
place("power:PWR_FLAG", "#FLG01", "PWR_FLAG", 25.4, 55.88, {"1": "VBAT"})
place("power:PWR_FLAG", "#FLG02", "PWR_FLAG", 40.64, 55.88, {"1": "GND"})

# --- 32-kHz-Quarz (optional) -----------------------------------------------
text("32,768 kHz (optional, DNP)", 20.32, 76.2)
place("Device:Crystal", "Y1", "32.768kHz", 38.1, 88.9, {"1": "XL1", "2": "XL2"}, fp="Crystal:Crystal_SMD_3215-2Pin_3.2x1.5mm", dnp=True)
place("Device:C", "C5", "12pF", 25.4, 101.6, {"1": "XL1", "2": "GND"}, fp=C0603, dnp=True)
place("Device:C", "C6", "12pF", 50.8, 101.6, {"1": "XL2", "2": "GND"}, fp=C0603, dnp=True)

# --- IR senden -------------------------------------------------------------
text("IR senden (MOSFET, ca. 200 mA Spitze)", 165.1, 25.4)
place("Device:R", "R1", "6.8", 170.18, 40.64, {"1": "VBAT", "2": "IR_LED_A"}, fp="Resistor_SMD:R_1206_3216Metric", note="LED-Strom")
place("Device:R", "R2", "6.8", 190.5, 40.64, {"1": "VBAT", "2": "IR_LED_A"}, fp="Resistor_SMD:R_1206_3216Metric", dnp=True, note="parallel zu R1, Feinabstimmung")
place("Device:LED", "D1", "VSMB14940", 218.44, 40.64, {"2": "IR_LED_A", "1": "IR_LED_K"}, fp="", lcsc="C5122797", note="IR 940 nm, Alternative VSMY3940X01 (C962573)")
place("Device:Q_NMOS_GSD", "Q1", "AO3400A", 218.44, 63.5, {"1": "IR_GATE", "2": "GND", "3": "IR_LED_K"}, fp="Package_TO_SOT_SMD:SOT-23", lcsc="C344010")
place("Device:R", "R3", "100", 195.58, 66.04, {"1": "IR_TX", "2": "IR_GATE"}, fp=R0603)
place("Device:R", "R4", "100k", 175.26, 66.04, {"1": "IR_GATE", "2": "GND"}, fp=R0603)

# --- IR empfangen ----------------------------------------------------------
text("IR empfangen / anlernen (schaltbar)", 165.1, 86.36)
place("remote:TSOP75338TT", "U2", "TSOP75338TT", 185.42, 104.14, {"1": "IR_RX", "3": "IR_RX_PWR", "2": "GND"}, fp="remote:TSOP75338TT", lcsc="C499550")
place("Device:C", "C4", "100nF", 170.18, 104.14, {"1": "IR_RX_PWR", "2": "GND"}, fp=C0603)

# --- Status-LED ------------------------------------------------------------
text("Status-LED (optional)", 165.1, 127.0)
place("Device:R", "R5", "1k", 172.72, 139.7, {"1": "STATUS_LED", "2": "STATUS_LED_A"}, fp=R0603)
place("Device:LED", "D2", "LED", 187.96, 139.7, {"2": "STATUS_LED_A", "1": "GND"}, fp="LED_SMD:LED_0603_1608Metric")

# --- Programmierung, UART, Testpunkte -------------------------------------
text("Programmierung / Updates", 20.32, 172.72)
place("Connector_Generic:Conn_01x05", "J1", "SWD", 27.94, 190.5, {"1": "VBAT", "2": "SWDIO", "3": "SWCLK", "4": "RESET", "5": "GND"},
      fp="Connector_PinHeader_2.54mm:PinHeader_1x05_P2.54mm_Vertical", note="als Lötpads ausführen, nicht bestücken")
place("Connector_Generic:Conn_01x03", "J2", "UART", 27.94, 215.9, {"1": "UART_TX", "2": "UART_RX", "3": "GND"},
      fp="Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical", note="als Lötpads ausführen, nicht bestücken")
text("Testpunkte", 71.12, 172.72)
for i, net in enumerate(["VBAT", "IR_GATE", "IR_RX", "SPARE1", "SPARE2", "GND"]):
    place("Connector:TestPoint", f"TP{i + 1}", net, 73.66 + i * 12.7, 190.5, {"1": net}, fp="TestPoint:TestPoint_Pad_D1.0mm")

# --- Tasten ----------------------------------------------------------------
text("Tasten (Kohlekontakte der Gummimatte, GPIO gegen GND)", 165.1, 167.64)
for i, k in enumerate(KEYS):
    col, row = i % 4, i // 4
    place("Switch:SW_Push", f"SW{i + 1}", k, 177.8 + col * 30.48, 182.88 + row * 12.7, {"1": "KEY_" + k, "2": "GND"},
          fp="", note="Kohlepad, Form nach Scan")

text("Rev 0 Entwurf - Pinzuordnung der Tasten wird beim Layout optimiert", 20.32, 274.32, 1.5)

# ---------------------------------------------------------------------------
lib_symbols = []
for lib_id, (body, _) in LIB.items():
    libname, name = lib_id.split(":")
    lib_symbols.append(body.replace(f'(symbol "{name}"', f'(symbol "{lib_id}"', 1))

sch = f'''(kicad_sch (version 20230121) (generator eeschema)
  (uuid {ROOT_UUID})
  (paper "A3")
  (title_block (title "Fire TV Remote PCB") (date "2026-12-30") (rev "0-Entwurf") (company "n3rdz"))
  (lib_symbols
{chr(10).join(lib_symbols)}
  )
{chr(10).join(texts)}
{chr(10).join(ncs)}
{chr(10).join(labels)}
{chr(10).join(items)}
  (sheet_instances (path "/" (page "1")))
)
'''
open(os.path.join(HERE, f"{PROJECT}.kicad_sch"), "w", encoding="utf-8").write(sch)

# Projektbibliothek + Tabellen
open(os.path.join(HERE, "remote.kicad_sym"), "w", encoding="utf-8").write(
    "(kicad_symbol_lib (version 20220914) (generator generate_schematic)\n  " + CUSTOM["E73-2G4M08S1C"] + "\n  " + CUSTOM["TSOP75338TT"] + "\n)\n")
open(os.path.join(HERE, "sym-lib-table"), "w").write(
    '(sym_lib_table\n  (lib (name "remote")(type "KiCad")(uri "${KIPRJMOD}/remote.kicad_sym")(options "")(descr "Projektsymbole"))\n)\n')
pro = os.path.join(HERE, f"{PROJECT}.kicad_pro")
if not os.path.exists(pro):
    json.dump({"meta": {"filename": f"{PROJECT}.kicad_pro", "version": 1}, "schematic": {}, "boards": [], "sheets": [[ROOT_UUID, ""]]},
              open(pro, "w"), indent=2)
print(f"{len(items)} Bauteile, {len(labels)} Labels, {len(ncs)} unbeschaltete Pins")
