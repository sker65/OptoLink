#include "vitoconnect_text_sensor.h"
#include <cstdio>

namespace esphome {
namespace vitoconnect {

// BCD byte -> two characters
static void bcd(char *out, uint8_t b) {
  out[0] = '0' + ((b >> 4) & 0x0F);
  out[1] = '0' + (b & 0x0F);
}

void OPTOLINKTextSensor::decode(uint8_t *data, uint8_t length, Datapoint *dp) {
  if (length < _length) return;

  if (this->format_ == TextFormat::FORMAT_HEX) {
    char buf[2 * 9 + 1] = {0};
    for (uint8_t i = 0; i < _length && i < 9; i++) snprintf(buf + 2 * i, 3, "%02X", data[i]);
    this->publish_state(buf);
    return;
  }

  // Error history entry, 9 bytes:
  // [0] code, [1..2] year (BCD, e.g. 20 26), [3] month, [4] day, [5] weekday, [6] hour, [7] minute, [8] second
  this->error_code_ = data[0];
  char yyyy[5] = {0}, mm[3] = {0}, dd[3] = {0}, hh[3] = {0}, mi[3] = {0}, ss[3] = {0};
  bcd(yyyy, data[1]);
  bcd(yyyy + 2, data[2]);
  bcd(mm, data[3]);
  bcd(dd, data[4]);
  bcd(hh, data[6]);
  bcd(mi, data[7]);
  bcd(ss, data[8]);

  std::string out;
  char code[3];
  snprintf(code, sizeof(code), "%02X", data[0]);
  if (this->format_ == TextFormat::FORMAT_ERROR_ENTRY_LEGACY) {
    // identical to the payload of the old PlatformIO firmware
    out = std::string(dd) + "." + mm + "." + (yyyy + 2) + " " + hh + ":" + mi + ":" + ss + " Uhr#" +
          error_message(data[0]) + "#" + code;
  } else {
    out = std::string(error_message(data[0])) + " (0x" + code + ") – " + dd + "." + mm + "." + yyyy + " " + hh +
          ":" + mi + ":" + ss;
  }
  this->publish_state(out);
}

const char *OPTOLINKTextSensor::error_message(uint8_t code) {
  // Vitodens / Vitotronic error codes (decimal), taken from the old OptoLink firmware.
  switch (code) {
    case 0: return "Regelbetrieb (kein Fehler)";
    case 15: return "Wartung (für Reset Codieradresse 24 auf 0 stellen)";
    case 16: return "Kurzschluss Außentemperatursensor";
    case 24: return "Unterbrechung Außentemperatursensor";
    case 32: return "Kurzschluss Vorlauftemperatursensor";
    case 33: return "Kurzschluss Rücklauftemperatursensor";
    case 40: return "Unterbrechung Außentemperatursensor";
    case 41: return "Unterbrechung Rücklauftemperatursensor";
    case 48: return "Kurzschluss Kesseltemperatursensor";
    case 56: return "Unterbrechung Kesseltemperatursensor";
    case 64: return "Kurzschluss Vorlauftemperatursensor M2";
    case 66: return "Unterbrechung Vorlauftemperatursensor M2";
    case 80: return "Kurzschluss Speichertemperatursensor";
    case 88: return "Unterbrechung Speichertemperatursensor";
    case 146: return "Solar: Kurzschluss Kollektortemperatursensor";
    case 147: return "Solar: Kurzschluss Sensor S3";
    case 148: return "Solar: Kurzschluss Speichertemperatursensor";
    case 154: return "Solar: Unterbrechung Kollektortemperatursensor";
    case 155: return "Solar: Unterbrechung Sensor S3";
    case 156: return "Solar: Unterbrechung Speichertemperatursensor";
    case 158: return "Solar: Zu geringer oder kein Volumenstrom im Solarkreis oder Temperaturwächter hat ausgelöst";
    case 159: return "Solar: Fehlermeldung Solarteil (siehe Solarregler)";
    case 167: return "Bedienteil defekt";
    case 176: return "Kurzschluss Abgastemperatursensor";
    case 177: return "Kommunikationsfehler Bedieneinheit";
    case 180: return "Interner Fehler (Elektronik)";
    case 181: return "Interner Fehler (Elektronik)";
    case 182: return "Ungültige Hardwarekennung (Elektronik)";
    case 183: return "Interner Fehler (Kesselkodierstecker)";
    case 184: return "Unterbrechung Abgastemperatursensor";
    case 185: return "Interner Fehler (Dateneingabe wiederholen)";
    case 186: return "Kommunikationsfehler Erweiterungssatz für Mischerkreis M2";
    case 188: return "Kommunikationsfehler Fernbedienung Vitorol, Heizkreis M1";
    case 189: return "Kommunikationsfehler Fernbedienung Vitorol, Heizkreis M2";
    case 190: return "Falsche Codierung Fernbedienung Vitorol";
    case 193: return "Externe Sicherheitseinrichtung (Kessel kühlt aus)";
    case 194: return "Kommunikationsfehler Solarregelung";
    case 197: return "Kommunikationsfehler drehzahlgeregelte Heizkreispumpe, Heizkreis M1";
    case 198: return "Kommunikationsfehler drehzahlgeregelte Heizkreispumpe, Heizkreis M2";
    case 199: return "Falsche Codierung der Heizkreispumpe";
    case 201: return "Störmeldeeingang am Schaltmodul-V aktiv";
    case 205: return "Kommunikationsfehler Vitocom 100 (KM-BUS)";
    case 206: return "Kommunikationsfehler Schaltmodul-V";
    case 207: return "Kommunikationsfehler LON Modul";
    case 209: return "Brennerstörung";
    case 212: return "Sicherheitstemperaturbegrenzer hat ausgelöst oder Störmeldemodul nicht richtig gesteckt";
    case 218: return "Kurzschluss Raumtemperatursensor, Heizkreis M1";
    case 219: return "Kurzschluss Raumtemperatursensor, Heizkreis M2";
    case 221: return "Unterbrechung Raumtemperatursensor, Heizkreis M1";
    case 222: return "Unterbrechung Raumtemperatursensor, Heizkreis M2";
    case 228: return "Fehler Versorgungsspannung";
    case 229: return "Interner Fehler (Ionisationselektrode)";
    case 230: return "Abgas- / Zuluftsystem verstopft";
    case 240: return "Interner Fehler (Regelung tauschen)";
    case 241: return "Abgastemperaturbegrenzer ausgelöst";
    case 242: return "Temperaturbegrenzer ausgelöst";
    case 243: return "Flammensigal beim Brennerstart bereits vorhanden";
    case 244: return "Flammensigal nicht vorhanden";
    case 247: return "Differenzdrucksensor defekt";
    case 248: return "Brennstoffventil schließt zu spät";
    case 249: return "Gebläsedrehzahl beim Brennerstart zu niedrig";
    case 250: return "Gebläsestillstand nicht erreicht";
    case 253: return "Fehler Gasfeurungsautomat";
    case 254: return "Starkes Störfeld (EMV) in der Nähe oder Elektronik defekt";
    case 255: return "Starkes Störfeld (EMV) in der Nähe oder interner Fehler";
    default: return "Unbekannter Fehler";
  }
}

}  // namespace vitoconnect
}  // namespace esphome
