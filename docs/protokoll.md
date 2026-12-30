# Protokolle & Datenformate

## 1. Tastenbelegung (Keymap)

Jede der 21 logischen Tasten hat drei Plätze: **kurz**, **lang**, **doppelt**.

Ist nur „kurz“ belegt, löst die Taste **sofort** aus (Drücken → `down`, Loslassen → `up`).
So funktionieren Scrollen am Fire TV und gehaltene Lautstärke. Sind „lang“ oder „doppelt“
belegt, wartet die Firmware, bis die Geste klar ist (lang ≥ 500 ms, Doppelklick-Pause ≤ 300 ms).

### Tasten

`power mic up down left right ok back home menu rewind play_pause fast_forward
vol_up vol_down mute app1 app2 app3 app4 guide` (Index 0–20 in dieser Reihenfolge)

### Binärformat (Flash & Konfig-Service)

Eine Aktion = 4 Byte, ein Tasteneintrag = 3 Aktionen = 12 Byte.

| Byte | Feld | Bedeutung |
|---|---|---|
| 0 | `type` | 0 keine · 1 HID-Taste · 2 HID-Consumer · 3 IR Samsung · 4 IR NEC · 5 Home Assistant |
| 1 | `p1` | IR: Befehl · HA: Tastenindex (0–11) |
| 2–3 | `p2` (LE) | HID: Code · IR: Adresse · HA: BTHome-Ereignis |

Datei im Flash: `/keymap.bin` = `'K' 'M' 0x01 0x15` + 21 × 12 Byte.

### JSON (Export/Import im Webinterface, `map` im seriellen Monitor)

```json
{
  "version": 1,
  "keys": {
    "home":   { "short": { "type": "hid_consumer", "code": 547 }, "long": null, "double": null },
    "vol_up": { "short": { "type": "ir", "protocol": "samsung", "address": 1799, "command": 7 }, "long": null, "double": null },
    "app1":   { "short": { "type": "ha", "button": 2, "event": 1 },
                "long":  { "type": "ha", "button": 2, "event": 4 },
                "double":{ "type": "ha", "button": 2, "event": 2 } }
  }
}
```

`button` im JSON zählt ab 1 (wie in Home Assistant), intern ab 0.

### Fire-TV-Codes

| Funktion | Typ | Code |
|---|---|---|
| Hoch / Runter / Links / Rechts | HID-Taste | 0x52 / 0x51 / 0x50 / 0x4F |
| OK | HID-Taste | 0x28 (Enter) |
| Zurück | Consumer | 0x0224 (AC Back) |
| Home | Consumer | 0x0223 (AC Home) |
| Menü | Consumer | 0x0040 |
| Play/Pause · Vorspulen · Zurückspulen | Consumer | 0x00CD · 0x00B3 · 0x00B4 |

### Samsung-TV (IR, Adresse 0x0707)

| Ein/Aus | Lauter | Leiser | Stumm |
|---|---|---|---|
| 0x02 | 0x07 | 0x0B | 0x0F |

## 2. BTHome v2

Service-Daten, UUID `0xFCD2`, unverschlüsselt, Geräteinfo `0x44` (Version 2, ereignisbasiert).

Tastenpaket (bei jedem Druck):

```
D2 FC | 44 | 00 <paket-id> | 3A <ev Taste1> | 3A <ev Taste2> | … (12×)
```

Batteriepaket (stündlich):

```
D2 FC | 44 | 00 <paket-id> | 01 <batterie %>
```

Ereignisse: `00` keins · `01` press · `02` double_press · `03` triple_press · `04` long_press ·
`05` long_double_press · `06` long_triple_press · `80` hold_press.

Ein Ereignis wird 1 s lang alle 20 ms gesendet; HA verwirft Wiederholungen anhand der Paket-ID.
Mit 12 Tasten ist das Werbepaket genau 31 Byte groß (Grenze). Dafür entfallen dort die Flags
(bei nicht verbindbarer Werbung erlaubt) und der Batteriewert. Der Gerätename steht in der Scan-Antwort.

Mehr als 12 HA-Tasten bräuchten erweiterte Werbung (Bluetooth 5) oder eine zweite BTHome-Identität –
beides wird im Testaufbau geprüft (siehe `docs/testprotokoll.md`).

## 3. Konfigurations-Service (GATT)

UUID-Basis `f7e1XXXX-5c3b-4f8e-9a27-6b1d2c3e4f50`

| Kennung | UUID | Eigenschaften |
|---|---|---|
| Service | `f7e10001-…` | |
| CMD | `f7e10002-…` | Write / Write without response |
| RESP | `f7e10003-…` | Notify |
| INFO | `f7e10004-…` | Read: `ver_major ver_minor ver_patch key_count ha_count` |

Erreichbar nur im **Konfigmodus**: Zurück + Home 5 s halten (oder seriell `config on`).
Der Modus endet nach 5 Minuten.

### Befehle (CMD)

| Befehl | Bytes | Antwort |
|---|---|---|
| SET | `01 key slot type p1 p2lo p2hi` (slot: 0 kurz, 1 lang, 2 doppelt) | Status |
| SAVE | `02` – Belegung in den Flash schreiben | Status |
| GET | `03 key` | `81 key <12 Byte Eintrag>` |
| LEARN | `04 on/off` | Status; bei Empfang `84 proto cmd addrlo addrhi` (proto 3 Samsung, 4 NEC, 0 unbekannt) |
| RESET | `05` – Standardbelegung laden (ohne Speichern) | Status |
| TEST | `06 key slot` – Aktion einmal ausführen | Status |

Status-Antwort: `82 <befehl> <0 ok · 1 ungültig · 2 unbekannt>`

> Hinweis: Im Testaufbau sind die Konfig-Kennungen ohne Kopplung beschreibbar (nur im
> Konfigmodus erreichbar). Für die finale Platine ist eine Absicherung geplant.
