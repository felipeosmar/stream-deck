#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// --- Matrix dimensions ---
#define ROWS 3
#define COLS 4
#define NUM_KEYS (ROWS * COLS)  // 12

// --- Matrix pins (defined in stream-deck.ino) ---
extern const byte ROW_PINS[ROWS];   // D6, D7, D8
extern const byte COL_PINS[COLS];   // D2, D3, D4, D5

// --- Potentiometer pins (defined in stream-deck.ino) ---
#define NUM_POTS 4
extern const byte POT_PINS[NUM_POTS];  // A0, A1, A2, A3

// --- Moving average filter ---
#define POT_FILTER_SIZE 8

// --- EEPROM layout ---
#define EEPROM_MAGIC_BYTE   0x5D
#define EEPROM_ADDR_MAGIC   0
#define EEPROM_ADDR_CHANNEL 1
#define EEPROM_ADDR_KEYS    2    // 12 keys * 5 bytes = 60 bytes (2-61)
#define EEPROM_ADDR_POTS    62   // 4 pots * 4 bytes = 16 bytes (62-77)
#define KEY_CONFIG_SIZE     5
#define POT_CONFIG_SIZE     4

// --- Key types ---
#define KEY_TYPE_HOTKEY     0x01
#define KEY_TYPE_MIDI_NOTE  0x02
#define KEY_TYPE_MIDI_CC    0x03

// --- Pot types ---
#define POT_TYPE_MIDI_CC    0x01
#define POT_TYPE_VOLUME     0x02

// --- Modifier bitmask (matches HID-Project) ---
#define MOD_NONE  0x00
#define MOD_CTRL  0x01
#define MOD_SHIFT 0x02
#define MOD_ALT   0x04
#define MOD_GUI   0x08

// --- Data structures ---
struct KeyConfig {
  uint8_t type;       // KEY_TYPE_HOTKEY, KEY_TYPE_MIDI_NOTE, KEY_TYPE_MIDI_CC
  uint8_t modifier;   // Modifier bitmask (hotkey only)
  uint8_t keycode;    // HID keycode / MIDI note / CC number
  uint8_t value;      // Velocity / CC value (MIDI) or 0x00 (hotkey)
  uint8_t reserved;
};

struct PotConfig {
  uint8_t type;       // POT_TYPE_MIDI_CC, POT_TYPE_VOLUME
  uint8_t ccNumber;   // CC number (MIDI) or 0x00 (volume)
  uint8_t reserved1;
  uint8_t reserved2;
};

// --- Global config (loaded into RAM from EEPROM) ---
extern uint8_t midiChannel;            // 1-16
extern KeyConfig keyConfigs[NUM_KEYS]; // 12 keys
extern PotConfig potConfigs[NUM_POTS]; // 4 pots

// --- Serial ---
#define SERIAL_BAUD 115200
#define SERIAL_BUF_SIZE 64

#endif
