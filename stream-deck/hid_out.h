#ifndef HID_OUT_H
#define HID_OUT_H

#include <Arduino.h>

void hidInit();
void hidPressKey(uint8_t modifier, uint8_t keycode);
void hidReleaseKey(uint8_t modifier, uint8_t keycode);
void hidSetVolume(int8_t steps);  // positive = up, negative = down

#endif
