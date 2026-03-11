#ifndef EEPROM_MANAGER_H
#define EEPROM_MANAGER_H

#include <Arduino.h>

// Returns true if EEPROM had valid config, false if defaults were written
bool eepromLoad();

void eepromSaveChannel();
void eepromSaveKey(uint8_t index);
void eepromSavePot(uint8_t index);
void eepromReset();

#endif
