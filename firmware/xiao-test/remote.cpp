/*
 * Fire TV Remote PCB – Test-Firmware für Seeed XIAO nRF52840
 *
 *  - BLE-Fernbedienung (HID) fürs Fire TV
 *  - BTHome v2 für Home Assistant
 *  - IR senden (Samsung/NEC) und anlernen
 *  - frei belegbare Tasten (kurz/lang/doppelt), gespeichert im Flash
 *  - Konfigurations-Service für das Webinterface (docs/protokoll.md)
 *  - serielle Testbefehle (115200 Baud), "help" zeigt alle
 *
 * Board: "Seeed nRF52 Boards" -> "Seeed XIAO nRF52840" (nicht die mbed-Variante)
 * Bibliotheken: Bluefruit (im Board-Paket), IRremote >= 4.4
 */
#include <Arduino.h>
#include <bluefruit.h>
#include <InternalFileSystem.h>
#include "config.h"
#include "keymap.h"
#include "bthome.h"
#include "gesture.h"
#include "irencode.h"
#include <IRremote.hpp>

using namespace Adafruit_LittleFS_Namespace;

// ---------------------------------------------------------------------------
// Testtasten -> logische Tasten
struct TestButton { uint8_t pin; uint8_t key; bool down; uint32_t tChange; };
TestButton TEST_BUTTONS[] = {
  { PIN_BTN_UP, K_UP, false, 0 },     { PIN_BTN_DOWN, K_DOWN, false, 0 },
  { PIN_BTN_LEFT, K_LEFT, false, 0 }, { PIN_BTN_RIGHT, K_RIGHT, false, 0 },
  { PIN_BTN_OK, K_OK, false, 0 },     { PIN_BTN_BACK, K_BACK, false, 0 },
  { PIN_BTN_HOME, K_HOME, false, 0 }, { PIN_BTN_APP1, K_APP1, false, 0 },
};
const uint8_t TEST_BUTTON_COUNT = sizeof(TEST_BUTTONS) / sizeof(TEST_BUTTONS[0]);

// ---------------------------------------------------------------------------
// BLE
BLEDis bledis;
BLEHidAdafruit blehid;

// Konfigurations-Service, UUID-Basis f7e1XXXX-5c3b-4f8e-9a27-6b1d2c3e4f50
#define CFG_UUID(lo, hi) { 0x50,0x4f,0x3e,0x2c,0x1d,0x6b,0x27,0x9a,0x8e,0x4f,0x3b,0x5c,lo,hi,0xe1,0xf7 }
const uint8_t UUID_CFG_SVC[16]  = CFG_UUID(0x01, 0x00);
const uint8_t UUID_CFG_CMD[16]  = CFG_UUID(0x02, 0x00);
const uint8_t UUID_CFG_RESP[16] = CFG_UUID(0x03, 0x00);
const uint8_t UUID_CFG_INFO[16] = CFG_UUID(0x04, 0x00);
BLEService        cfgSvc(UUID_CFG_SVC);
BLECharacteristic cfgCmd(UUID_CFG_CMD);
BLECharacteristic cfgResp(UUID_CFG_RESP);
BLECharacteristic cfgInfo(UUID_CFG_INFO);

uint16_t hidConn = BLE_CONN_HANDLE_INVALID;   // Verbindung zum Fire TV
uint16_t cfgConn = BLE_CONN_HANDLE_INVALID;   // Verbindung vom Webinterface
bool     configMode = false;
uint32_t configModeUntil = 0;
volatile bool advDirty = true;

// ---------------------------------------------------------------------------
// Zustand
KeyMapEntry keymap[K_COUNT];
uint8_t  bthomePacketId = 0;
uint32_t bthomeUntil = 0;
uint8_t  bthomeBuf[32];
uint8_t  bthomeLen = 0;

bool     irLearning = false;
bool     bleSuspended = false;   // Bluetooth pausiert (IR-Anlernen)
uint32_t learnUntil = 0;
int8_t   irRepeatKey = -1;
Action   irRepeatAction;
uint32_t irLastSend = 0;
uint32_t comboStart = 0;

// ---------------------------------------------------------------------------
// IR senden per PWM-Hardware (EasyDMA): das komplette Telegramm läuft ohne CPU,
// Bluetooth-Interrupts können das Timing nicht mehr stören.
static IrSeq irSeq;
NRF_PWM_Type* const IR_PWM = NRF_PWM3;

void irHwInit() {
  pinMode(PIN_IR_LED, OUTPUT);
  digitalWrite(PIN_IR_LED, LOW);  // Ruhepegel, wenn die PWM steht
  // High Drive (H0H1): deutlich mehr Strom für die IR-LED als im Standardmodus
  uint32_t pin = g_ADigitalPinMap[PIN_IR_LED];
  NRF_GPIO_Type* port = pin < 32 ? NRF_P0 : NRF_P1;
  port->PIN_CNF[pin & 31] = (GPIO_PIN_CNF_DIR_Output << GPIO_PIN_CNF_DIR_Pos) |
                            (GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos) |
                            (GPIO_PIN_CNF_PULL_Disabled << GPIO_PIN_CNF_PULL_Pos) |
                            (GPIO_PIN_CNF_DRIVE_H0H1 << GPIO_PIN_CNF_DRIVE_Pos);
}

void irHwSend() {
  if (irSeq.overflow || irSeq.len == 0) { Serial.println("! IR-Sequenz zu lang"); return; }
  IR_PWM->PSEL.OUT[0] = g_ADigitalPinMap[PIN_IR_LED];
  IR_PWM->PSEL.OUT[1] = IR_PWM->PSEL.OUT[2] = IR_PWM->PSEL.OUT[3] = 0xFFFFFFFFUL;
  IR_PWM->ENABLE = 1;
  IR_PWM->MODE = PWM_MODE_UPDOWN_Up;
  IR_PWM->PRESCALER = PWM_PRESCALER_PRESCALER_DIV_1;
  IR_PWM->COUNTERTOP = IR_PWM_TOP;
  IR_PWM->LOOP = 0;
  IR_PWM->DECODER = (PWM_DECODER_LOAD_Common << PWM_DECODER_LOAD_Pos) | (PWM_DECODER_MODE_RefreshCount << PWM_DECODER_MODE_Pos);
  IR_PWM->SEQ[0].PTR = (uint32_t)irSeq.buf;
  IR_PWM->SEQ[0].CNT = irSeq.len;
  IR_PWM->SEQ[0].REFRESH = 0;
  IR_PWM->SEQ[0].ENDDELAY = 0;
  IR_PWM->EVENTS_SEQEND[0] = 0;
  IR_PWM->EVENTS_STOPPED = 0;
  IR_PWM->TASKS_SEQSTART[0] = 1;
  uint32_t t0 = millis();
  while (!IR_PWM->EVENTS_SEQEND[0] && millis() - t0 < 200) yield();
  IR_PWM->TASKS_STOP = 1;
  t0 = millis();
  while (!IR_PWM->EVENTS_STOPPED && millis() - t0 < 10) yield();
  IR_PWM->ENABLE = 0;
  IR_PWM->PSEL.OUT[0] = 0xFFFFFFFFUL;
  digitalWrite(PIN_IR_LED, LOW);
}

// ---------------------------------------------------------------------------
// Aktionen ausführen
void irSend(const Action& a) {
  if (a.type == A_IR_SAMSUNG) irEncodeSamsung(irSeq, a.p2, a.p1);
  else if (a.type == A_IR_NEC) irEncodeNec(irSeq, a.p2, a.p1);
  else return;
  irHwSend();
  if (irLearning) IrReceiver.resume();  // eigenes Signal ignorieren
}

void hidDown(const Action& a) {
  if (hidConn == BLE_CONN_HANDLE_INVALID) { Serial.println("! Fire TV nicht verbunden"); return; }
  if (a.type == A_HID_KEY) {
    uint8_t codes[6] = { (uint8_t)a.p2, 0, 0, 0, 0, 0 };
    blehid.keyboardReport(hidConn, 0, codes);
  } else if (a.type == A_HID_CONSUMER) {
    blehid.consumerKeyPress(hidConn, a.p2);
  }
}

void hidUp(const Action& a) {
  if (hidConn == BLE_CONN_HANDLE_INVALID) return;
  if (a.type == A_HID_KEY) blehid.keyRelease(hidConn);
  else if (a.type == A_HID_CONSUMER) blehid.consumerKeyRelease(hidConn);
}

void bthomeSend(uint8_t idx, uint8_t ev) {
  uint8_t events[HA_BUTTON_COUNT] = { 0 };
  events[idx] = ev;
  bthomeLen = bthomeBuildButtons(bthomeBuf, ++bthomePacketId, events, HA_BUTTON_COUNT);
  bthomeUntil = millis() + BTHOME_ADV_MS;
  advDirty = true;
  Serial.printf("> BTHome Taste %u Ereignis 0x%02X (Paket %u)\n", idx + 1, ev, bthomePacketId);
}

uint32_t lastBatteryReport = 0;
void bthomeSendBattery() {
  if (bthomeUntil) return;  // laufendes Tastenereignis nicht überschreiben
  bthomeLen = bthomeBuildBattery(bthomeBuf, ++bthomePacketId, 100 /* TODO Batterie messen */);
  bthomeUntil = millis() + BTHOME_ADV_MS;
  advDirty = true;
  lastBatteryReport = millis();
}

void runTap(const Action& a) {
  switch (a.type) {
    case A_HID_KEY: case A_HID_CONSUMER: hidDown(a); delay(30); hidUp(a); break;
    case A_IR_SAMSUNG: case A_IR_NEC: irSend(a); break;
    case A_HA: bthomeSend(a.p1, (uint8_t)a.p2); break;
  }
}

void cbDown(uint8_t key, const Action& a) {
  if (a.type == A_HID_KEY || a.type == A_HID_CONSUMER) hidDown(a);
  else if (a.type == A_IR_SAMSUNG || a.type == A_IR_NEC) {
    irSend(a); irRepeatKey = key; irRepeatAction = a; irLastSend = millis();
  } else if (a.type == A_HA) bthomeSend(a.p1, (uint8_t)a.p2);
}
void cbUp(uint8_t key, const Action& a) {
  if (a.type == A_HID_KEY || a.type == A_HID_CONSUMER) hidUp(a);
  if (irRepeatKey == key) irRepeatKey = -1;
}
void cbTap(uint8_t key, const Action& a) { (void)key; runTap(a); }

GestureEngine gestures(keymap, { cbDown, cbUp, cbTap }, LONG_PRESS_MS, DOUBLE_GAP_MS);

// ---------------------------------------------------------------------------
// Flash
const char* KEYMAP_FILE = "/keymap.bin";
const uint8_t KEYMAP_MAGIC[4] = { 'K', 'M', 1, K_COUNT };

bool keymapLoad() {
  File f(InternalFS);
  if (!f.open(KEYMAP_FILE, FILE_O_READ)) return false;
  uint8_t hdr[4];
  KeyMapEntry tmp[K_COUNT];
  bool ok = f.read(hdr, 4) == 4 && memcmp(hdr, KEYMAP_MAGIC, 4) == 0 &&
            f.read((uint8_t*)tmp, sizeof(tmp)) == (int)sizeof(tmp);
  f.close();
  if (!ok) return false;
  for (int i = 0; i < K_COUNT; i++)
    if (!actionValid(tmp[i].tap) || !actionValid(tmp[i].hold) || !actionValid(tmp[i].dbl)) return false;
  memcpy(keymap, tmp, sizeof(tmp));
  return true;
}

bool keymapSave() {
  InternalFS.remove(KEYMAP_FILE);
  File f(InternalFS);
  if (!f.open(KEYMAP_FILE, FILE_O_WRITE)) return false;
  bool ok = f.write(KEYMAP_MAGIC, 4) == 4 &&
            f.write((const uint8_t*)keymap, sizeof(keymap)) == sizeof(keymap);
  f.close();
  return ok;
}

// ---------------------------------------------------------------------------
// BTHome-Werbung direkt über den SoftDevice.
// Grund: Bluefruit (BLEAdvertising::_start) merkt sich die Datenlänge in einer
// static-Struktur nur beim ersten Start – spätere, andere Pakete würden abgeschnitten.
static uint8_t rawAdv[BLE_GAP_ADV_SET_DATA_SIZE_MAX];
static uint8_t rawScanRsp[BLE_GAP_ADV_SET_DATA_SIZE_MAX];
static ble_gap_adv_data_t rawAdvData;

bool startBtHomeAdvertising() {
  uint8_t n = 0;
  rawAdv[n++] = bthomeLen + 1;
  rawAdv[n++] = BLE_GAP_AD_TYPE_SERVICE_DATA;
  memcpy(rawAdv + n, bthomeBuf, bthomeLen); n += bthomeLen;

  const char* name = DEVICE_NAME;
  uint8_t nl = strlen(name), m = 0;
  rawScanRsp[m++] = nl + 1;
  rawScanRsp[m++] = BLE_GAP_AD_TYPE_COMPLETE_LOCAL_NAME;
  memcpy(rawScanRsp + m, name, nl); m += nl;

  rawAdvData.adv_data.p_data = rawAdv;          rawAdvData.adv_data.len = n;
  rawAdvData.scan_rsp_data.p_data = rawScanRsp; rawAdvData.scan_rsp_data.len = m;

  ble_gap_adv_params_t p;
  memset(&p, 0, sizeof(p));
  p.properties.type = BLE_GAP_ADV_TYPE_NONCONNECTABLE_SCANNABLE_UNDIRECTED;
  p.interval = 32;          // 20 ms
  p.duration = 0;           // wir stoppen selbst
  p.filter_policy = BLE_GAP_ADV_FP_ANY;
  p.primary_phy = BLE_GAP_PHY_1MBPS;

  uint8_t hdl = 0;          // einziger Advertising-Set-Handle des SoftDevice (von Bluefruit angelegt)
  uint32_t err = sd_ble_gap_adv_set_configure(&hdl, &rawAdvData, &p);
  if (err == NRF_SUCCESS) err = sd_ble_gap_adv_start(hdl, BLE_CONN_CFG_TAG_DEFAULT);
  if (err != NRF_SUCCESS) { Serial.printf("! BTHome-Werbung fehlgeschlagen (Fehler 0x%lX)\n", (unsigned long)err); return false; }
  return true;
}

// ---------------------------------------------------------------------------
// Advertising: Fire-TV-Kopplung, BTHome-Burst oder Konfigmodus
bool rawAdvRunning = false;

void applyAdvertising() {
  advDirty = false;
  if (bleSuspended) return;
  BLEAdvertising& adv = Bluefruit.Advertising;
  adv.stop();
  if (rawAdvRunning) { sd_ble_gap_adv_stop(0); rawAdvRunning = false; }
  adv.clearData();
  Bluefruit.ScanResponse.clearData();
  adv.restartOnDisconnect(false);

  if (bthomeUntil) {
    // ohne Flags (bei nicht verbindbarer Werbung erlaubt) -> 31 Byte für 12 Tasten
    rawAdvRunning = startBtHomeAdvertising();
    return;
  }

  bool needHid = hidConn == BLE_CONN_HANDLE_INVALID;
  bool needCfg = configMode && cfgConn == BLE_CONN_HANDLE_INVALID;
  if (!needHid && !needCfg) return;

  adv.setType(BLE_GAP_ADV_TYPE_CONNECTABLE_SCANNABLE_UNDIRECTED);
  adv.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
  adv.addTxPower();
  adv.addAppearance(BLE_APPEARANCE_HID_KEYBOARD);
  adv.addService(blehid);
  adv.addName();  // im Werbepaket selbst, damit passive Scanner (Shelly) den Namen sehen
  adv.setInterval(32, 244);
  adv.setFastTimeout(30);
  adv.start(0);
}

void connectCb(uint16_t conn) {
  if (configMode && hidConn != BLE_CONN_HANDLE_INVALID) {
    cfgConn = conn;
    Serial.println("* Webinterface verbunden");
  } else {
    hidConn = conn;
    Serial.println("* Fire TV verbunden");
#ifdef LED_BLUE
    digitalWrite(LED_BLUE, LOW);
#endif
  }
  advDirty = true;
}

void disconnectCb(uint16_t conn, uint8_t reason) {
  if (conn == hidConn) {
    hidConn = BLE_CONN_HANDLE_INVALID;
    Serial.printf("* Fire TV getrennt (0x%02X)\n", reason);
#ifdef LED_BLUE
    digitalWrite(LED_BLUE, HIGH);
#endif
  }
  if (conn == cfgConn) { cfgConn = BLE_CONN_HANDLE_INVALID; Serial.println("* Webinterface getrennt"); }
  advDirty = true;
}

void setConfigMode(bool on) {
  configMode = on;
  configModeUntil = on ? millis() + CONFIG_MODE_MS : 0;
  Serial.println(on ? "* Konfigmodus AN (5 min)" : "* Konfigmodus AUS");
#ifdef LED_GREEN
  digitalWrite(LED_GREEN, on ? LOW : HIGH);
#endif
  if (!on && cfgConn != BLE_CONN_HANDLE_INVALID) Bluefruit.disconnect(cfgConn);
  advDirty = true;
}

// ---------------------------------------------------------------------------
// Konfigurations-Protokoll (docs/protokoll.md)
void respond(const uint8_t* data, uint16_t len) {
  if (cfgConn != BLE_CONN_HANDLE_INVALID) cfgResp.notify(cfgConn, data, len);
}
void respondStatus(uint8_t cmd, uint8_t status) { uint8_t r[3] = { 0x82, cmd, status }; respond(r, 3); }

// Für sauberes Anlernen pausiert Bluetooth (der Funk-Stack stört die Software-Messung).
const uint32_t LEARN_TIMEOUT_MS = 30000;

void suspendBle() {
  bleSuspended = true;
  Bluefruit.Advertising.stop();
  sd_ble_gap_adv_stop(0);
  if (hidConn != BLE_CONN_HANDLE_INVALID) Bluefruit.disconnect(hidConn);
  if (cfgConn != BLE_CONN_HANDLE_INVALID) Bluefruit.disconnect(cfgConn);
  Serial.println("* Bluetooth pausiert (Fire TV verbindet sich danach wieder)");
}
void resumeBle() {
  if (!bleSuspended) return;
  bleSuspended = false;
  advDirty = true;
  Serial.println("* Bluetooth wieder aktiv");
}

void setLearning(bool on, bool pauseBle = false) {
  irLearning = on;
  if (on && pauseBle) { suspendBle(); learnUntil = millis() + LEARN_TIMEOUT_MS; }
  if (on) {
    digitalWrite(PIN_IR_PWR, HIGH);
    delay(50);
    IrReceiver.begin(PIN_IR_RECV);
    Serial.println("* IR-Anlernen AN – Fernbedienung auf den Empfänger richten");
  } else {
    IrReceiver.stop();
    digitalWrite(PIN_IR_PWR, LOW);
    Serial.println("* IR-Anlernen AUS");
    learnUntil = 0;
    resumeBle();
  }
}

void cfgWriteCb(uint16_t conn, BLECharacteristic* chr, uint8_t* d, uint16_t len) {
  (void)chr;
  if (!configMode) return;  // Konfiguration nur im Konfigmodus
  if (conn == hidConn) {  // Webinterface war fälschlich als Fire TV eingeordnet
    hidConn = BLE_CONN_HANDLE_INVALID;
    advDirty = true;      // weiter für das Fire TV werben
  }
  cfgConn = conn;
  if (len < 1) return;
  uint8_t cmd = d[0];
  switch (cmd) {
    case 0x01: {  // SET key slot type p1 p2lo p2hi
      if (len != 7 || d[1] >= K_COUNT || d[2] > 2) { respondStatus(cmd, 1); return; }
      Action a = act(d[3], d[4], (uint16_t)(d[5] | (d[6] << 8)));
      if (!actionValid(a)) { respondStatus(cmd, 1); return; }
      Action* slots[3] = { &keymap[d[1]].tap, &keymap[d[1]].hold, &keymap[d[1]].dbl };
      *slots[d[2]] = a;
      respondStatus(cmd, 0);
      break;
    }
    case 0x02: respondStatus(cmd, keymapSave() ? 0 : 1); break;  // SAVE
    case 0x03: {  // GET key
      if (len != 2 || d[1] >= K_COUNT) { respondStatus(cmd, 1); return; }
      uint8_t r[2 + sizeof(KeyMapEntry)] = { 0x81, d[1] };
      memcpy(r + 2, &keymap[d[1]], sizeof(KeyMapEntry));
      respond(r, sizeof(r));
      break;
    }
    case 0x04: if (len == 2) { setLearning(d[1] != 0); respondStatus(cmd, 0); } break;  // LEARN
    case 0x05: keymapDefaults(keymap); respondStatus(cmd, 0); break;                     // RESET
    case 0x06: {  // TEST key slot
      if (len != 3 || d[1] >= K_COUNT || d[2] > 2) { respondStatus(cmd, 1); return; }
      const Action* slots[3] = { &keymap[d[1]].tap, &keymap[d[1]].hold, &keymap[d[1]].dbl };
      runTap(*slots[d[2]]);
      respondStatus(cmd, 0);
      break;
    }
    default: respondStatus(cmd, 2);
  }
}

// ---------------------------------------------------------------------------
// Serielle Testbefehle
const char* SLOT_NAMES[3] = { "short", "long", "double" };

void printAction(const Action& a) {
  switch (a.type) {
    case A_NONE: Serial.print("null"); break;
    case A_HID_KEY: Serial.printf("{\"type\":\"hid_key\",\"code\":%u}", a.p2); break;
    case A_HID_CONSUMER: Serial.printf("{\"type\":\"hid_consumer\",\"code\":%u}", a.p2); break;
    case A_IR_SAMSUNG: Serial.printf("{\"type\":\"ir\",\"protocol\":\"samsung\",\"address\":%u,\"command\":%u}", a.p2, a.p1); break;
    case A_IR_NEC: Serial.printf("{\"type\":\"ir\",\"protocol\":\"nec\",\"address\":%u,\"command\":%u}", a.p2, a.p1); break;
    case A_HA: Serial.printf("{\"type\":\"ha\",\"button\":%u,\"event\":%u}", a.p1 + 1, a.p2); break;
  }
}

void printKeymap() {
  Serial.println("{\"version\":1,\"keys\":{");
  for (int i = 0; i < K_COUNT; i++) {
    Serial.printf("  \"%s\":{\"short\":", KEY_NAMES[i]); printAction(keymap[i].tap);
    Serial.print(",\"long\":");   printAction(keymap[i].hold);
    Serial.print(",\"double\":"); printAction(keymap[i].dbl);
    Serial.println(i < K_COUNT - 1 ? "}," : "}");
  }
  Serial.println("}}");
}

void printAddress() {
  uint8_t mac[6];
  Bluefruit.getAddr(mac);
  Serial.printf("Bluetooth-Adresse: %02X:%02X:%02X:%02X:%02X:%02X\n", mac[5], mac[4], mac[3], mac[2], mac[1], mac[0]);
}

void printHelp() {
  Serial.println(
    "Befehle:\n"
    "  key <name> [short|long|double]  Taste wie belegt auslösen\n"
    "  hold <name> <ms>                 Taste gedrückt halten (z. B. scrollen)\n"
    "  ha <1-12> [press|double|long]    BTHome-Ereignis senden\n"
    "  battery                          Batteriestand an HA senden\n"
    "  ir <adresse> <befehl>            Samsung-IR senden, z. B. ir 0x0707 0x07\n"
    "  nec <adresse> <befehl>           NEC-IR senden\n"
    "  learn on|off                     IR-Anlernen (pausiert Bluetooth bis 30 s)\n"
    "  irtest                           IR senden + mit eigenem Empfänger prüfen\n"
    "  config on|off                    Konfigmodus fürs Webinterface\n"
    "  map                              Belegung als JSON ausgeben\n"
    "  save | defaults                  Belegung speichern / Standard laden\n"
    "  status                           Verbindungsstatus\n"
    "Tasten: power mic up down left right ok back home menu rewind play_pause\n"
    "        fast_forward vol_up vol_down mute app1 app2 app3 app4 guide");
}

uint8_t evByName(const char* s) {
  if (!s || !strcmp(s, "press")) return EV_PRESS;
  if (!strcmp(s, "double")) return EV_DOUBLE;
  if (!strcmp(s, "long")) return EV_LONG;
  return EV_PRESS;
}

// Selbsttest: Samsung-Power senden und mit dem eigenen Empfänger prüfen
void irSelfTest() {
  bool wasLearning = irLearning;
  if (!wasLearning) setLearning(true, true);
  delay(100);
  IrReceiver.resume();
  irEncodeSamsung(irSeq, samsung::ADDR, samsung::POWER);
  irHwSend();
  uint32_t t0 = millis();
  bool got = false;
  while (millis() - t0 < 300) {
    if (IrReceiver.decode()) { got = true; break; }
    yield();
  }
  if (!got) Serial.println("! irtest: nichts empfangen – Verkabelung Sender/Empfänger prüfen");
  else {
    IRData& d = IrReceiver.decodedIRData;
    bool ok = d.protocol == SAMSUNG && (d.address == 0x07 || d.address == 0x0707) && d.command == samsung::POWER;
    Serial.printf(ok ? "> irtest OK: Samsung 0x0707 0x02 korrekt empfangen\n" : "! irtest: falsches Signal empfangen: ");
    if (!ok) IrReceiver.printIRResultShort(&Serial);
    IrReceiver.resume();
  }
  if (!wasLearning) setLearning(false);
}

void handleLine(char* line) {
  char* cmd = strtok(line, " ");
  if (!cmd) return;
  char* a1 = strtok(nullptr, " ");
  char* a2 = strtok(nullptr, " ");

  if (!strcmp(cmd, "help")) printHelp();
  else if (!strcmp(cmd, "key") && a1) {
    int k = keyByName(a1);
    if (k < 0) { Serial.println("! unbekannte Taste"); return; }
    int slot = (!a2 || !strcmp(a2, "short")) ? 0 : !strcmp(a2, "long") ? 1 : 2;
    const Action* s[3] = { &keymap[k].tap, &keymap[k].hold, &keymap[k].dbl };
    Serial.printf("> %s %s: ", KEY_NAMES[k], SLOT_NAMES[slot]); printAction(*s[slot]); Serial.println();
    runTap(*s[slot]);
  }
  else if (!strcmp(cmd, "hold") && a1 && a2) {
    int k = keyByName(a1);
    if (k < 0) { Serial.println("! unbekannte Taste"); return; }
    uint32_t ms = strtoul(a2, nullptr, 10);
    gestures.press(k, millis());
    uint32_t until = millis() + ms;
    while ((int32_t)(millis() - until) < 0) { gestures.tick(millis()); delay(5); }
    gestures.release(k, millis());
  }
  else if (!strcmp(cmd, "ha") && a1) {
    int idx = atoi(a1) - 1;
    if (idx < 0 || idx >= HA_BUTTON_COUNT) { Serial.println("! Taste 1-12"); return; }
    bthomeSend(idx, evByName(a2));
  }
  else if ((!strcmp(cmd, "ir") || !strcmp(cmd, "nec")) && a1 && a2) {
    Action a = act(!strcmp(cmd, "ir") ? A_IR_SAMSUNG : A_IR_NEC,
                   (uint8_t)strtoul(a2, nullptr, 0), (uint16_t)strtoul(a1, nullptr, 0));
    irSend(a);
    Serial.println("> IR gesendet");
  }
  else if (!strcmp(cmd, "irtest")) irSelfTest();
  else if (!strcmp(cmd, "battery")) { bthomeSendBattery(); Serial.println("> Batteriestand gesendet"); }
  else if (!strcmp(cmd, "learn") && a1) {
    if (!strcmp(a1, "on")) { setLearning(true, true); Serial.println("  (endet nach 30 s oder mit 'learn off')"); }
    else setLearning(false);
  }
  else if (!strcmp(cmd, "config") && a1) setConfigMode(!strcmp(a1, "on"));
  else if (!strcmp(cmd, "map")) printKeymap();
  else if (!strcmp(cmd, "save")) Serial.println(keymapSave() ? "> gespeichert" : "! Speichern fehlgeschlagen");
  else if (!strcmp(cmd, "defaults")) { keymapDefaults(keymap); Serial.println("> Standardbelegung geladen (noch nicht gespeichert)"); }
  else if (!strcmp(cmd, "status")) {
    Serial.printf("Firmware %s | Fire TV: %s | Webinterface: %s | Konfigmodus: %s | IR-Anlernen: %s\n",
      FW_VERSION, hidConn != BLE_CONN_HANDLE_INVALID ? "verbunden" : "-",
      cfgConn != BLE_CONN_HANDLE_INVALID ? "verbunden" : "-", configMode ? "an" : "aus", irLearning ? "an" : "aus");
    printAddress();
  }
  else Serial.println("! unbekannter Befehl – 'help' zeigt alle");
}

void pollSerial() {
  static char buf[96];
  static uint8_t n = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {  // CR, LF oder CRLF beenden eine Zeile
      if (n > 0) { buf[n] = 0; handleLine(buf); n = 0; }
      continue;
    }
    else if (n < sizeof(buf) - 1) buf[n++] = c;
  }
}

// ---------------------------------------------------------------------------
void pollButtons(uint32_t now) {
  for (uint8_t i = 0; i < TEST_BUTTON_COUNT; i++) {
    TestButton& b = TEST_BUTTONS[i];
    bool pressed = digitalRead(b.pin) == LOW;
    if (pressed != b.down && now - b.tChange > 20) {  // 20 ms Entprellung
      b.down = pressed; b.tChange = now;
      if (pressed) gestures.press(b.key, now); else gestures.release(b.key, now);
    }
  }
  // Zurück + Home gemeinsam halten -> Konfigmodus
  if (gestures.isDown(K_BACK) && gestures.isDown(K_HOME)) {
    if (!comboStart) comboStart = now;
    else if (now - comboStart >= CONFIG_COMBO_MS && !configMode) setConfigMode(true);
  } else comboStart = 0;
}

void pollIrLearn() {
  if (!irLearning || !IrReceiver.decode()) return;
  IRData& d = IrReceiver.decodedIRData;
  if (!(d.flags & IRDATA_FLAGS_IS_REPEAT)) {
    uint8_t proto = d.protocol == SAMSUNG ? A_IR_SAMSUNG : d.protocol == NEC ? A_IR_NEC : 0;
    uint16_t addr = d.address;
    if (proto == A_IR_SAMSUNG && addr <= 0xFF) addr |= addr << 8;  // IRremote kürzt 0x0707 auf 0x07
    Serial.print("> IR empfangen: ");
    IrReceiver.printIRResultShort(&Serial);
    if (!proto) Serial.println("  (Protokoll wird noch nicht zum Senden unterstützt)");
    else Serial.printf("  -> zum Senden: %s 0x%04X 0x%02X\n", proto == A_IR_SAMSUNG ? "ir" : "nec", addr, d.command);
    uint8_t r[5] = { 0x84, proto, (uint8_t)d.command, (uint8_t)(addr & 0xFF), (uint8_t)(addr >> 8) };
    respond(r, 5);
  }
  IrReceiver.resume();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_IR_PWR, OUTPUT); digitalWrite(PIN_IR_PWR, LOW);
  for (uint8_t i = 0; i < TEST_BUTTON_COUNT; i++) pinMode(TEST_BUTTONS[i].pin, INPUT_PULLUP);
#ifdef LED_BLUE
  pinMode(LED_BLUE, OUTPUT); digitalWrite(LED_BLUE, HIGH);
#endif
#ifdef LED_GREEN
  pinMode(LED_GREEN, OUTPUT); digitalWrite(LED_GREEN, HIGH);
#endif

  InternalFS.begin();
  if (!keymapLoad()) keymapDefaults(keymap);

  irHwInit();

  Bluefruit.begin(2, 0);  // 2 Verbindungen: Fire TV + Webinterface
  Bluefruit.setTxPower(4);
  Bluefruit.setName(DEVICE_NAME);
  Bluefruit.Periph.setConnectCallback(connectCb);
  Bluefruit.Periph.setDisconnectCallback(disconnectCb);
  Bluefruit.Periph.setConnInterval(9, 12);

  bledis.setManufacturer("n3rdz");
  bledis.setModel("Fire TV Remote (XIAO-Test)");
  bledis.setFirmwareRev(FW_VERSION);
  bledis.begin();
  blehid.begin();

  cfgSvc.begin();
  cfgCmd.setProperties(CHR_PROPS_WRITE | CHR_PROPS_WRITE_WO_RESP);
  cfgCmd.setPermission(SECMODE_NO_ACCESS, SECMODE_OPEN);
  cfgCmd.setMaxLen(20);
  cfgCmd.setWriteCallback(cfgWriteCb);
  cfgCmd.begin();
  cfgResp.setProperties(CHR_PROPS_NOTIFY);
  cfgResp.setPermission(SECMODE_OPEN, SECMODE_NO_ACCESS);
  cfgResp.setMaxLen(20);
  cfgResp.begin();
  cfgInfo.setProperties(CHR_PROPS_READ);
  cfgInfo.setPermission(SECMODE_OPEN, SECMODE_NO_ACCESS);
  cfgInfo.setFixedLen(5);
  cfgInfo.begin();
  const uint8_t info[5] = { 0, 1, 4, K_COUNT, HA_BUTTON_COUNT };  // Version 0.1.4
  cfgInfo.write(info, 5);

  applyAdvertising();
  Serial.println("n3rdz Fire TV Remote – Test-Firmware " FW_VERSION " – 'help' für Befehle");
  printAddress();
}

void loop() {
  uint32_t now = millis();
  pollSerial();
  pollButtons(now);
  gestures.tick(now);
  pollIrLearn();

  if (irRepeatKey >= 0 && gestures.isImmediateDown(irRepeatKey) && now - irLastSend >= IR_REPEAT_MS) {
    irSend(irRepeatAction); irLastSend = now;
  }
  if (bthomeUntil && (int32_t)(now - bthomeUntil) >= 0) { bthomeUntil = 0; advDirty = true; }
  if (!bleSuspended && !bthomeUntil && (lastBatteryReport == 0 || now - lastBatteryReport >= BATTERY_REPORT_MS)) bthomeSendBattery();
  if (learnUntil && (int32_t)(now - learnUntil) >= 0) setLearning(false);
  if (configMode && (int32_t)(now - configModeUntil) >= 0) setConfigMode(false);
  if (advDirty) applyAdvertising();
  delay(2);
}
