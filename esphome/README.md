# OptoLink – ESPHome-Variante

ESPHome-Nachfolger der PlatformIO-Firmware in `../src`. Gleiche Hardware (D1 mini, IR-Kopf an D2/D1),
Kommunikation mit Home Assistant weiterhin über **MQTT** (mit Discovery, ohne Native API).

## Aufbau

- `optolink.yaml` – Gerätekonfiguration mit allen Datenpunkten der alten Firmware
- `components/vitoconnect/` – Fork von [dannerph/esphome_vitoconnect](https://github.com/dannerph/esphome_vitoconnect)
  (MIT, Stand `4485924`, Jan 2026). Upstream kann nur lesen (`sensor`, `binary_sensor`); hier ergänzt:
  - `number` – schreibbarer Wert, 1 Byte unsigned oder 2 Byte signed, optional `factor`
  - `select` – schreibbares 1-Byte-Enum, `options: {rohwert: label}`
  - `switch` – schreibbares 1-Byte-Flag
  - `text_sensor` – Rohbytes als `hex` oder Fehlerhistorie als `error_entry` / `error_entry_legacy`
    (Fehlertexte aus der alten Firmware übernommen)
  - Hub: `write_datapoint()` und `get_last_data_millis()` (für den Kommunikationsfehler-Sensor)

## Bauen

```bash
pip install esphome            # getestet mit 2026.10.2
cp secrets.yaml.example secrets.yaml   # ausfüllen
esphome compile optolink.yaml
```

## Erstes Flashen ohne Kabel

Die alte Firmware hat ArduinoOTA ohne Passwort. Das ESPHome-Image lässt sich einmalig damit einspielen:

```bash
python3 ~/Library/Caches/esphome/arduino8266/frameworks/*/tools/espota.py \
  -i 192.168.178.142 -p 8266 -f .esphome/build/optolink/.pioenvs/optolink/firmware.bin
```

Danach läuft alles über `esphome run optolink.yaml`. Rollback: das alte Image (`pio run`) per USB flashen.

## Unterschiede zur alten Firmware

| alt (MQTT-Topic) | neu |
|---|---|
| `<prefix>Betriebsart`, `set/Betriebsart` (0–2) | `select` "Betriebsart" |
| `<prefix>Partybetrieb`, `set/Partybetrieb` | `switch` "Partybetrieb" |
| `set/RaumSollTemp`, `set/WarmwasserSollTemp` | `number` |
| `error` (0/1) | `binary_sensor` "Kommunikationsfehler" (90 s ohne Antwort) |
| `Störung` (Impuls) | `event` "Neue Störung" |
| `Störungsmeldung1..10` (`datum#text#code`) | `text_sensor`, lesbarer Text; `format: error_entry_legacy` liefert das alte Format |
| lastError im LittleFS | `globals` mit `restore_value` (Flash) |
