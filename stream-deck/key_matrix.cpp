#include "key_matrix.h"
#include "config.h"
#include "midi_out.h"
#include "hid_out.h"
#include <Keypad.h>

// Keymap: maps row/col to key index 0-11
static char keys[ROWS][COLS] = {
  {0,  1,  2,  3},
  {4,  5,  6,  7},
  {8,  9, 10, 11}
};

static Keypad keypad = Keypad(makeKeymap(keys),
  const_cast<byte*>(ROW_PINS), const_cast<byte*>(COL_PINS), ROWS, COLS);

static void onKeyPressed(uint8_t index) {
  KeyConfig& cfg = keyConfigs[index];
  switch (cfg.type) {
    case KEY_TYPE_HOTKEY:
      hidPressKey(cfg.modifier, cfg.keycode);
      break;
    case KEY_TYPE_MIDI_NOTE:
      midiSendNoteOn(midiChannel, cfg.keycode, cfg.value);
      break;
    case KEY_TYPE_MIDI_CC:
      midiSendCC(midiChannel, cfg.keycode, cfg.value);
      break;
  }
}

static void onKeyReleased(uint8_t index) {
  KeyConfig& cfg = keyConfigs[index];
  switch (cfg.type) {
    case KEY_TYPE_HOTKEY:
      hidReleaseKey(cfg.modifier, cfg.keycode);
      break;
    case KEY_TYPE_MIDI_NOTE:
      midiSendNoteOff(midiChannel, cfg.keycode);
      break;
    case KEY_TYPE_MIDI_CC:
      midiSendCC(midiChannel, cfg.keycode, 0);
      break;
  }
}

void keyMatrixInit() {
  keypad.setDebounceTime(20);
}

void keyMatrixScan() {
  if (keypad.getKeys()) {
    for (uint8_t i = 0; i < LIST_MAX; i++) {
      if (keypad.key[i].stateChanged) {
        uint8_t index = (uint8_t)keypad.key[i].kchar;
        if (keypad.key[i].kstate == PRESSED) {
          onKeyPressed(index);
        } else if (keypad.key[i].kstate == RELEASED) {
          onKeyReleased(index);
        }
      }
    }
  }
}
