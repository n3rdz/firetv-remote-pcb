# Testprotokoll XIAO-Testaufbau

Datum: 2027-01-02 · Firmware: 0.1.3/0.1.4

| # | Test | Ergebnis | Notiz |
|---|---|---|---|
| 1 | Fire TV koppelt mit „n3rdz Remote“ | ✅ | ohne PIN, Fire TV 4K Max Gen 1 |
| 2 | Hoch/Runter/Links/Rechts/OK | ✅ | |
| 3 | Zurück / Home / Menü | ✅ | |
| 4 | Play/Pause / Spulen | ✅ | |
| 5 | Halten zum Scrollen (`hold down 1500`) | ✅ | |
| 6 | Nach Neustart der Fernbedienung verbindet sich das Fire TV wieder | ✅ | |
| 7 | BTHome-Gerät erscheint in HA | ✅ | „n3rdz Remote C218“, Adresse DA:1C:BA:0F:C2:18; erst ab 0.1.2 (Bluefruit-Längenfehler behoben) |
| 8 | press / long_press / double_press kommen an | ✅ | |
| 9 | Welcher Shelly empfängt (HA → Bluetooth → Werbung) | ✅ | ESPHome-Proxy im Büro (24:58:7C:5C:99:CE), 8 Adapter online |
| 10 | Samsung-TV: Ein/Aus, Lauter, Leiser, Stumm | ⚠️ | Ein/Aus und Lauter funktionieren ab 0.1.3 (PWM-Hardware), aber nur aus kurzer Distanz: Testmodul ohne Treiber. Volle Reichweite erst mit MOSFET (Platine) |
| 11 | Sonos reagiert auf Samsung-Lautstärke | ✅ | Sonos hängt per HDMI am TV und folgt dessen Lautstärke – Samsung-IR-Codes reichen |
| 12 | IR-Codes angelernt (Gerät, Taste, Protokoll, Adresse, Befehl) | ✅ | Samsung-FB Power: Samsung 0x0707 / 0x02 (Rohdaten 0xFD020707) = Standardbelegung. Anlernen nur mit Bluetooth-Pause zuverlässig |
| 13 | Webinterface verbindet, liest und speichert Belegung | | |
| 14 | IR-Reichweite (m) mit/ohne MOSFET | | |
| 15 | Alle 12 HA-Tasten + Batteriestand kommen an (`ha 12 press`, `battery`) | ✅ | 12 Ereignis-Entitäten + Batterie |
| 16 | Mehr als 12 HA-Tasten: erweiterte Werbung (BT 5) über Shelly empfangbar? | | |
| 17 | Mehr als 12 HA-Tasten: zweite BTHome-Identität neben Fire-TV-Verbindung stabil? | | |

## Erkenntnisse

- **Bluefruit-Werbedaten:** Die Bibliothek merkt sich die Länge der Werbedaten nur beim ersten Start → BTHome wurde abgeschnitten. Lösung (0.1.2): BTHome direkt über den SoftDevice senden.
- **IR und Bluetooth:** Software-Timing (IRremote) wird vom Funk-Stack zerstört. Senden per PWM-Hardware (0.1.3) ist stabil. Anlernen braucht Bluetooth-Pause oder künftig DMA-Aufzeichnung.
- **IR-Leistung:** GPIO direkt an der LED reicht nur für wenige Zentimeter → MOSFET-Treiber auf der Platine ist Pflicht.
- **Lötstellen:** Eine kalte Lötstelle an 3V3 hat beide IR-Module lahmgelegt.
