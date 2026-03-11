// HID-Project MUST be included before MIDIUSB (PluggableUSB ordering)
#include "hid_out.h"
#include "midi_out.h"
#include "config.h"
#include "eeprom_manager.h"
#include "key_matrix.h"
#include "pots.h"
#include "serial_cmd.h"

// Pin array definitions (declared extern in config.h)
const byte ROW_PINS[ROWS] = {6, 7, 8};
const byte COL_PINS[COLS] = {2, 3, 4, 5};
const byte POT_PINS[NUM_POTS] = {A0, A1, A2, A3};

uint8_t midiChannel;
KeyConfig keyConfigs[NUM_KEYS];
PotConfig potConfigs[NUM_POTS];

void setup() {
  serialCmdInit();
  hidInit();
  eepromLoad();
  keyMatrixInit();
  potsInit();
  Serial.println(F("READY"));
}

void loop() {
  keyMatrixScan();
  potsRead();
  serialCmdProcess();
}
