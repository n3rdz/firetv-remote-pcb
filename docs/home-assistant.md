# Home Assistant

## Empfang

Shelly Plug PM Gen3 → Einstellungen → Geräte & Dienste → Shelly → Plug → Konfigurieren →
**Bluetooth-Scanmodus: Auto**. Am besten bei allen Plugs in TV-Nähe.

## Gerät hinzufügen

Nach dem ersten Tastendruck (`ha 1 press`) erscheint unter **Einstellungen → Geräte & Dienste →
Entdeckt** ein **BTHome**-Gerät. Hinzufügen und sinnvoll umbenennen, z. B. „Fernbedienung Wohnzimmer“.
Pro HA-Taste entsteht eine **Ereignis-Entität** (`event.…_button_1` bis `_button_12`), dazu
`sensor.…_battery`. Alle 12 Tasten-Entitäten erscheinen schon beim ersten Druck.

Tipp: Entitäten nach ihrer Funktion umbenennen, z. B. `event.fernbedienung_mikrofon`.
In Automationen gibt es außerdem **Geräte-Auslöser** („Button 1 long press“) direkt in der Oberfläche.

## Standardzuordnung

| Taste an der Fernbedienung | BTHome-Taste |
|---|---|
| Mikrofon | 1 |
| App 1 – 4 | 2 – 5 |
| Guide | 6 |
| (frei, im Webinterface jeder Taste zuweisbar) | 7 – 12 |

Jede Taste kann `press`, `long_press` und `double_press` senden.

## Beispiel-Automation

```yaml
alias: Fernbedienung – Mikrofontaste
triggers:
  - trigger: state
    entity_id: event.fernbedienung_wohnzimmer_button_1   # an deinen Namen anpassen
conditions:
  - condition: template
    value_template: "{{ trigger.to_state.attributes.event_type in ['press', 'long_press', 'double_press'] }}"
actions:
  - choose:
      - conditions: "{{ trigger.to_state.attributes.event_type == 'press' }}"
        sequence:
          - action: light.toggle
            target:
              entity_id: light.wohnzimmer
      - conditions: "{{ trigger.to_state.attributes.event_type == 'long_press' }}"
        sequence:
          - action: scene.turn_on
            target:
              entity_id: scene.kino
      - conditions: "{{ trigger.to_state.attributes.event_type == 'double_press' }}"
        sequence:
          - action: media_player.volume_mute
            target:
              entity_id: media_player.wohnzimmer
            data:
              is_volume_muted: true
mode: queued
```

Tipp: Eine Automation pro Taste ist am übersichtlichsten. Der Zustand einer Ereignis-Entität ist
ein Zeitstempel und ändert sich bei jedem Druck; deshalb wird auf `event_type` geprüft.
