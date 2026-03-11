#include "hid_out.h"
#include <HID-Project.h>

void hidInit() {
  Keyboard.begin();
  Consumer.begin();
}

void hidPressKey(uint8_t modifier, uint8_t keycode) {
  if (modifier & 0x01) Keyboard.press(KEY_LEFT_CTRL);
  if (modifier & 0x02) Keyboard.press(KEY_LEFT_SHIFT);
  if (modifier & 0x04) Keyboard.press(KEY_LEFT_ALT);
  if (modifier & 0x08) Keyboard.press(KEY_LEFT_GUI);
  Keyboard.press(KeyboardKeycode(keycode));
}

void hidReleaseKey(uint8_t modifier, uint8_t keycode) {
  Keyboard.release(KeyboardKeycode(keycode));
  if (modifier & 0x08) Keyboard.release(KEY_LEFT_GUI);
  if (modifier & 0x04) Keyboard.release(KEY_LEFT_ALT);
  if (modifier & 0x02) Keyboard.release(KEY_LEFT_SHIFT);
  if (modifier & 0x01) Keyboard.release(KEY_LEFT_CTRL);
}

void hidSetVolume(int8_t steps) {
  if (steps > 0) {
    for (int8_t i = 0; i < steps; i++) {
      Consumer.write(MEDIA_VOLUME_UP);
    }
  } else if (steps < 0) {
    for (int8_t i = 0; i > steps; i--) {
      Consumer.write(MEDIA_VOLUME_DOWN);
    }
  }
}
