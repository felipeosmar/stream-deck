#include "eeprom_manager.h"
#include "config.h"
#include <EEPROM.h>

// HID keycodes for F13-F24 (HID-Project uses these values)
static const uint8_t F_KEYS[] = {
  0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D,  // F13-F18
  0x6E, 0x6F, 0x70, 0x71, 0x72, 0x73   // F19-F24
};

static void writeDefaults() {
  EEPROM.update(EEPROM_ADDR_MAGIC, EEPROM_MAGIC_BYTE);
  EEPROM.update(EEPROM_ADDR_CHANNEL, 1);

  // Default keys: F13-F24 as hotkeys
  for (uint8_t i = 0; i < NUM_KEYS; i++) {
    uint16_t addr = EEPROM_ADDR_KEYS + (i * KEY_CONFIG_SIZE);
    EEPROM.update(addr + 0, KEY_TYPE_HOTKEY);
    EEPROM.update(addr + 1, MOD_NONE);
    EEPROM.update(addr + 2, F_KEYS[i]);
    EEPROM.update(addr + 3, 0x00);
    EEPROM.update(addr + 4, 0x00);
  }

  // Default pots: MIDI CC 1-4
  for (uint8_t i = 0; i < NUM_POTS; i++) {
    uint16_t addr = EEPROM_ADDR_POTS + (i * POT_CONFIG_SIZE);
    EEPROM.update(addr + 0, POT_TYPE_MIDI_CC);
    EEPROM.update(addr + 1, i + 1);  // CC 1, 2, 3, 4
    EEPROM.update(addr + 2, 0x00);
    EEPROM.update(addr + 3, 0x00);
  }
}

static void loadFromEeprom() {
  midiChannel = EEPROM.read(EEPROM_ADDR_CHANNEL);

  for (uint8_t i = 0; i < NUM_KEYS; i++) {
    uint16_t addr = EEPROM_ADDR_KEYS + (i * KEY_CONFIG_SIZE);
    keyConfigs[i].type     = EEPROM.read(addr + 0);
    keyConfigs[i].modifier = EEPROM.read(addr + 1);
    keyConfigs[i].keycode  = EEPROM.read(addr + 2);
    keyConfigs[i].value    = EEPROM.read(addr + 3);
    keyConfigs[i].reserved = EEPROM.read(addr + 4);
  }

  for (uint8_t i = 0; i < NUM_POTS; i++) {
    uint16_t addr = EEPROM_ADDR_POTS + (i * POT_CONFIG_SIZE);
    potConfigs[i].type      = EEPROM.read(addr + 0);
    potConfigs[i].ccNumber  = EEPROM.read(addr + 1);
    potConfigs[i].reserved1 = EEPROM.read(addr + 2);
    potConfigs[i].reserved2 = EEPROM.read(addr + 3);
  }
}

bool eepromLoad() {
  if (EEPROM.read(EEPROM_ADDR_MAGIC) != EEPROM_MAGIC_BYTE) {
    writeDefaults();
    loadFromEeprom();
    return false;
  }
  loadFromEeprom();
  return true;
}

void eepromSaveChannel() {
  EEPROM.update(EEPROM_ADDR_CHANNEL, midiChannel);
}

void eepromSaveKey(uint8_t index) {
  if (index >= NUM_KEYS) return;
  uint16_t addr = EEPROM_ADDR_KEYS + (index * KEY_CONFIG_SIZE);
  EEPROM.update(addr + 0, keyConfigs[index].type);
  EEPROM.update(addr + 1, keyConfigs[index].modifier);
  EEPROM.update(addr + 2, keyConfigs[index].keycode);
  EEPROM.update(addr + 3, keyConfigs[index].value);
  EEPROM.update(addr + 4, keyConfigs[index].reserved);
}

void eepromSavePot(uint8_t index) {
  if (index >= NUM_POTS) return;
  uint16_t addr = EEPROM_ADDR_POTS + (index * POT_CONFIG_SIZE);
  EEPROM.update(addr + 0, potConfigs[index].type);
  EEPROM.update(addr + 1, potConfigs[index].ccNumber);
  EEPROM.update(addr + 2, potConfigs[index].reserved1);
  EEPROM.update(addr + 3, potConfigs[index].reserved2);
}

void eepromReset() {
  writeDefaults();
  loadFromEeprom();
}
