# Stream Deck Arduino Pro Micro — Implementation Plan

> **For agentic workers:** REQUIRED: Use superpowers:subagent-driven-development (if subagents available) or superpowers:executing-plans to implement this plan. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build a configurable Stream Deck firmware for Arduino Pro Micro with 12-key matrix, 4 potentiometers, HID Keyboard + MIDI output, and serial configuration protocol.

**Architecture:** Modular Arduino sketch with separate compilation units per concern (MIDI output, HID output, EEPROM persistence, key matrix, potentiometers, serial command parser). The main `.ino` file wires modules together in a simple scan-process-serial loop.

**Tech Stack:** Arduino (ATmega32U4), MIDIUSB, HID-Project, Keypad, EEPROM

**Spec:** `docs/superpowers/specs/2026-03-11-stream-deck-arduino-design.md`

---

## File Map

| File | Action | Responsibility |
|------|--------|----------------|
| `stream-deck/config.h` | Create | Pin definitions, constants, EEPROM addresses, data structures, factory defaults |
| `stream-deck/midi_out.h` | Create | MIDI output function declarations |
| `stream-deck/midi_out.cpp` | Create | sendNoteOn, sendNoteOff, sendCC via MIDIUSB |
| `stream-deck/hid_out.h` | Create | HID output function declarations |
| `stream-deck/hid_out.cpp` | Create | pressKey, releaseKey, setVolume via HID-Project |
| `stream-deck/eeprom_manager.h` | Create | EEPROM manager function declarations |
| `stream-deck/eeprom_manager.cpp` | Create | load, save, reset config to/from EEPROM |
| `stream-deck/serial_cmd.h` | Create | Serial command parser declarations |
| `stream-deck/serial_cmd.cpp` | Create | Line buffer, command parsing, SET/GET/RESET handlers |
| `stream-deck/key_matrix.h` | Create | Key matrix function declarations |
| `stream-deck/key_matrix.cpp` | Create | Keypad init, scan, press/release action dispatch |
| `stream-deck/pots.h` | Create | Potentiometer function declarations |
| `stream-deck/pots.cpp` | Create | Analog read, moving average, change detection, action dispatch |
| `stream-deck/stream-deck.ino` | Create | setup(), loop(), wiring all modules |

---

## Chunk 1: Foundation — config.h, midi_out, hid_out

### Task 1: Create config.h with all constants and data structures

**Files:**
- Create: `stream-deck/config.h`

- [ ] **Step 1: Create config.h**

```cpp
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
```

- [ ] **Step 2: Verify it compiles**

Create a minimal `stream-deck.ino` that just includes config.h to verify compilation:

```cpp
#include "config.h"

// Pin array definitions (declared extern in config.h)
const byte ROW_PINS[ROWS] = {6, 7, 8};
const byte COL_PINS[COLS] = {2, 3, 4, 5};
const byte POT_PINS[NUM_POTS] = {A0, A1, A2, A3};

uint8_t midiChannel;
KeyConfig keyConfigs[NUM_KEYS];
PotConfig potConfigs[NUM_POTS];

void setup() {}
void loop() {}
```

Run: Arduino IDE compile (or `arduino-cli compile --fqbn arduino:avr:leonardo stream-deck/`)

Expected: Compiles with no errors.

- [ ] **Step 3: Commit**

```bash
git add stream-deck/config.h stream-deck/stream-deck.ino
git commit -m "feat: add config.h with constants, pin defs, and data structures"
```

---

### Task 2: Create midi_out module

**Files:**
- Create: `stream-deck/midi_out.h`
- Create: `stream-deck/midi_out.cpp`

- [ ] **Step 1: Create midi_out.h**

```cpp
#ifndef MIDI_OUT_H
#define MIDI_OUT_H

#include <Arduino.h>

void midiSendNoteOn(uint8_t channel, uint8_t note, uint8_t velocity);
void midiSendNoteOff(uint8_t channel, uint8_t note);
void midiSendCC(uint8_t channel, uint8_t cc, uint8_t value);

#endif
```

- [ ] **Step 2: Create midi_out.cpp**

```cpp
#include "midi_out.h"
#include <MIDIUSB.h>

void midiSendNoteOn(uint8_t channel, uint8_t note, uint8_t velocity) {
  midiEventPacket_t event = {0x09, 0x90 | (channel - 1), note, velocity};
  MidiUSB.sendMIDI(event);
  MidiUSB.flush();
}

void midiSendNoteOff(uint8_t channel, uint8_t note) {
  midiEventPacket_t event = {0x08, 0x80 | (channel - 1), note, 0};
  MidiUSB.sendMIDI(event);
  MidiUSB.flush();
}

void midiSendCC(uint8_t channel, uint8_t cc, uint8_t value) {
  midiEventPacket_t event = {0x0B, 0xB0 | (channel - 1), cc, value};
  MidiUSB.sendMIDI(event);
  MidiUSB.flush();
}
```

- [ ] **Step 3: Add include to stream-deck.ino and verify compilation**

Add `#include "midi_out.h"` to `stream-deck.ino`. Compile.

Expected: Compiles with no errors. (Requires MIDIUSB library installed.)

- [ ] **Step 4: Commit**

```bash
git add stream-deck/midi_out.h stream-deck/midi_out.cpp stream-deck/stream-deck.ino
git commit -m "feat: add midi_out module (NoteOn, NoteOff, CC)"
```

---

### Task 3: Create hid_out module

**Files:**
- Create: `stream-deck/hid_out.h`
- Create: `stream-deck/hid_out.cpp`

- [ ] **Step 1: Create hid_out.h**

```cpp
#ifndef HID_OUT_H
#define HID_OUT_H

#include <Arduino.h>

void hidInit();
void hidPressKey(uint8_t modifier, uint8_t keycode);
void hidReleaseKey(uint8_t modifier, uint8_t keycode);
void hidSetVolume(int8_t steps);  // positive = up, negative = down

#endif
```

- [ ] **Step 2: Create hid_out.cpp**

```cpp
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
```

- [ ] **Step 3: Update stream-deck.ino includes and verify compilation**

The `.ino` must include HID-Project BEFORE MIDIUSB (per spec USB integration note):

```cpp
#include "hid_out.h"   // includes HID-Project internally
#include "midi_out.h"  // includes MIDIUSB internally
#include "config.h"
```

Compile.

Expected: Compiles with no errors. (Requires HID-Project library installed.)

- [ ] **Step 4: Commit**

```bash
git add stream-deck/hid_out.h stream-deck/hid_out.cpp stream-deck/stream-deck.ino
git commit -m "feat: add hid_out module (Keyboard, Consumer Control)"
```

---

## Chunk 2: Persistence — eeprom_manager

### Task 4: Create eeprom_manager module

**Files:**
- Create: `stream-deck/eeprom_manager.h`
- Create: `stream-deck/eeprom_manager.cpp`

- [ ] **Step 1: Create eeprom_manager.h**

```cpp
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
```

- [ ] **Step 2: Create eeprom_manager.cpp**

```cpp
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
```

- [ ] **Step 3: Add include to stream-deck.ino and verify compilation**

Add `#include "eeprom_manager.h"` to `stream-deck.ino`. Compile.

Expected: Compiles with no errors.

- [ ] **Step 4: Commit**

```bash
git add stream-deck/eeprom_manager.h stream-deck/eeprom_manager.cpp stream-deck/stream-deck.ino
git commit -m "feat: add eeprom_manager module (load, save, reset)"
```

---

## Chunk 3: Input — key_matrix and pots

### Task 5: Create key_matrix module

**Files:**
- Create: `stream-deck/key_matrix.h`
- Create: `stream-deck/key_matrix.cpp`

- [ ] **Step 1: Create key_matrix.h**

```cpp
#ifndef KEY_MATRIX_H
#define KEY_MATRIX_H

#include <Arduino.h>

void keyMatrixInit();
void keyMatrixScan();

#endif
```

- [ ] **Step 2: Create key_matrix.cpp**

```cpp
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
```

- [ ] **Step 3: Add include to stream-deck.ino and verify compilation**

Add `#include "key_matrix.h"` to `stream-deck.ino`. Compile.

Expected: Compiles with no errors. (Requires Keypad library installed.)

- [ ] **Step 4: Commit**

```bash
git add stream-deck/key_matrix.h stream-deck/key_matrix.cpp stream-deck/stream-deck.ino
git commit -m "feat: add key_matrix module (scan, press/release dispatch)"
```

---

### Task 6: Create pots module

**Files:**
- Create: `stream-deck/pots.h`
- Create: `stream-deck/pots.cpp`

- [ ] **Step 1: Create pots.h**

```cpp
#ifndef POTS_H
#define POTS_H

#include <Arduino.h>

void potsInit();
void potsRead();

#endif
```

- [ ] **Step 2: Create pots.cpp**

```cpp
#include "pots.h"
#include "config.h"
#include "midi_out.h"
#include "hid_out.h"

// Moving average filter buffers
static uint16_t filterBuf[NUM_POTS][POT_FILTER_SIZE];
static uint8_t filterIndex[NUM_POTS];
static uint32_t filterSum[NUM_POTS];
static bool filterReady[NUM_POTS];

// Last sent values (7-bit)
static uint8_t lastValue[NUM_POTS];

// Timing
static unsigned long lastReadTime = 0;
#define POT_READ_INTERVAL 10  // ms

void potsInit() {
  for (uint8_t p = 0; p < NUM_POTS; p++) {
    filterIndex[p] = 0;
    filterSum[p] = 0;
    filterReady[p] = false;
    lastValue[p] = 255;  // invalid, forces first send

    for (uint8_t i = 0; i < POT_FILTER_SIZE; i++) {
      filterBuf[p][i] = 0;
    }

    // Prime the filter with initial readings
    for (uint8_t i = 0; i < POT_FILTER_SIZE; i++) {
      uint16_t reading = analogRead(POT_PINS[p]);
      filterBuf[p][i] = reading;
      filterSum[p] += reading;
    }
    filterReady[p] = true;
    lastValue[p] = (uint8_t)(filterSum[p] / POT_FILTER_SIZE * 127L / 1023L);
  }
}

static uint8_t readFiltered(uint8_t potIndex) {
  uint16_t reading = analogRead(POT_PINS[potIndex]);

  // Subtract oldest, add newest
  filterSum[potIndex] -= filterBuf[potIndex][filterIndex[potIndex]];
  filterBuf[potIndex][filterIndex[potIndex]] = reading;
  filterSum[potIndex] += reading;
  filterIndex[potIndex] = (filterIndex[potIndex] + 1) % POT_FILTER_SIZE;

  // Map average to 0-127
  uint16_t avg = filterSum[potIndex] / POT_FILTER_SIZE;
  return (uint8_t)((uint32_t)avg * 127 / 1023);
}

void potsRead() {
  unsigned long now = millis();
  if (now - lastReadTime < POT_READ_INTERVAL) return;
  lastReadTime = now;

  for (uint8_t p = 0; p < NUM_POTS; p++) {
    uint8_t value = readFiltered(p);

    if (value != lastValue[p]) {
      PotConfig& cfg = potConfigs[p];

      switch (cfg.type) {
        case POT_TYPE_MIDI_CC:
          midiSendCC(midiChannel, cfg.ccNumber, value);
          break;
        case POT_TYPE_VOLUME: {
          int8_t diff = (int8_t)value - (int8_t)lastValue[p];
          hidSetVolume(diff);
          break;
        }
      }

      lastValue[p] = value;
    }
  }
}
```

- [ ] **Step 3: Add include to stream-deck.ino and verify compilation**

Add `#include "pots.h"` to `stream-deck.ino`. Compile.

Expected: Compiles with no errors.

- [ ] **Step 4: Commit**

```bash
git add stream-deck/pots.h stream-deck/pots.cpp stream-deck/stream-deck.ino
git commit -m "feat: add pots module (moving average filter, MIDI CC and volume)"
```

---

## Chunk 4: Serial Command Parser

### Task 7: Create serial_cmd module

**Files:**
- Create: `stream-deck/serial_cmd.h`
- Create: `stream-deck/serial_cmd.cpp`

- [ ] **Step 1: Create serial_cmd.h**

```cpp
#ifndef SERIAL_CMD_H
#define SERIAL_CMD_H

#include <Arduino.h>

void serialCmdInit();
void serialCmdProcess();

#endif
```

- [ ] **Step 2: Create serial_cmd.cpp — line buffer and tokenizer**

```cpp
#include "serial_cmd.h"
#include "config.h"
#include "eeprom_manager.h"

static char lineBuf[SERIAL_BUF_SIZE];
static uint8_t linePos = 0;

// Max tokens in a command (e.g. "SET KEY 0 HOTKEY CTRL+SHIFT F13" = 6 tokens)
#define MAX_TOKENS 8
static char* tokens[MAX_TOKENS];
static uint8_t tokenCount;

static void tokenize(char* line) {
  tokenCount = 0;
  char* tok = strtok(line, " ");
  while (tok != NULL && tokenCount < MAX_TOKENS) {
    tokens[tokenCount++] = tok;
    tok = strtok(NULL, " ");
  }
}

// --- Keycode lookup table ---
struct KeycodeName {
  const char* name;
  uint8_t code;
};

static const KeycodeName KEYCODE_TABLE[] = {
  {"F1",  0x3A}, {"F2",  0x3B}, {"F3",  0x3C}, {"F4",  0x3D},
  {"F5",  0x3E}, {"F6",  0x3F}, {"F7",  0x40}, {"F8",  0x41},
  {"F9",  0x42}, {"F10", 0x43}, {"F11", 0x44}, {"F12", 0x45},
  {"F13", 0x68}, {"F14", 0x69}, {"F15", 0x6A}, {"F16", 0x6B},
  {"F17", 0x6C}, {"F18", 0x6D}, {"F19", 0x6E}, {"F20", 0x6F},
  {"F21", 0x70}, {"F22", 0x71}, {"F23", 0x72}, {"F24", 0x73},
  {"A", 0x04}, {"B", 0x05}, {"C", 0x06}, {"D", 0x07}, {"E", 0x08},
  {"F", 0x09}, {"G", 0x0A}, {"H", 0x0B}, {"I", 0x0C}, {"J", 0x0D},
  {"K", 0x0E}, {"L", 0x0F}, {"M", 0x10}, {"N", 0x11}, {"O", 0x12},
  {"P", 0x13}, {"Q", 0x14}, {"R", 0x15}, {"S", 0x16}, {"T", 0x17},
  {"U", 0x18}, {"V", 0x19}, {"W", 0x1A}, {"X", 0x1B}, {"Y", 0x1C},
  {"Z", 0x1D},
  {"1", 0x1E}, {"2", 0x1F}, {"3", 0x20}, {"4", 0x21}, {"5", 0x22},
  {"6", 0x23}, {"7", 0x24}, {"8", 0x25}, {"9", 0x26}, {"0", 0x27},
  {"ENTER", 0x28}, {"ESC", 0x29}, {"SPACE", 0x2C}, {"TAB", 0x2B},
  {"UP", 0x52}, {"DOWN", 0x51}, {"LEFT", 0x50}, {"RIGHT", 0x4F},
  {NULL, 0}
};

static bool lookupKeycode(const char* name, uint8_t* code) {
  for (uint8_t i = 0; KEYCODE_TABLE[i].name != NULL; i++) {
    if (strcasecmp(name, KEYCODE_TABLE[i].name) == 0) {
      *code = KEYCODE_TABLE[i].code;
      return true;
    }
  }
  return false;
}

// --- Keycode reverse lookup (code -> name) ---
static const char* keycodeName(uint8_t code) {
  for (uint8_t i = 0; KEYCODE_TABLE[i].name != NULL; i++) {
    if (KEYCODE_TABLE[i].code == code) return KEYCODE_TABLE[i].name;
  }
  return "?";
}

// --- Modifier parsing ---
static bool parseModifier(const char* str, uint8_t* mod) {
  *mod = MOD_NONE;
  if (strcasecmp(str, "NONE") == 0) return true;

  char buf[32];
  strncpy(buf, str, sizeof(buf) - 1);
  buf[sizeof(buf) - 1] = '\0';

  char* part = strtok(buf, "+");
  while (part != NULL) {
    if (strcasecmp(part, "CTRL") == 0)       *mod |= MOD_CTRL;
    else if (strcasecmp(part, "SHIFT") == 0) *mod |= MOD_SHIFT;
    else if (strcasecmp(part, "ALT") == 0)   *mod |= MOD_ALT;
    else if (strcasecmp(part, "GUI") == 0)   *mod |= MOD_GUI;
    else return false;
    part = strtok(NULL, "+");
  }
  return true;
}

// --- Modifier reverse lookup (bitmask -> string) ---
static void modifierName(uint8_t mod, char* buf, size_t bufSize) {
  buf[0] = '\0';
  if (mod == MOD_NONE) { strncpy(buf, "NONE", bufSize); return; }
  bool first = true;
  if (mod & MOD_CTRL)  { strncat(buf, first ? "CTRL" : "+CTRL", bufSize - strlen(buf) - 1);   first = false; }
  if (mod & MOD_SHIFT) { strncat(buf, first ? "SHIFT" : "+SHIFT", bufSize - strlen(buf) - 1); first = false; }
  if (mod & MOD_ALT)   { strncat(buf, first ? "ALT" : "+ALT", bufSize - strlen(buf) - 1);     first = false; }
  if (mod & MOD_GUI)   { strncat(buf, first ? "GUI" : "+GUI", bufSize - strlen(buf) - 1);     first = false; }
}

// --- Command handlers ---

static void handleSetKey() {
  // SET KEY <n> HOTKEY <mod> <keycode>
  // SET KEY <n> MIDI NOTE <note> <vel>
  // SET KEY <n> MIDI CC <cc> <value>
  if (tokenCount < 5) { Serial.println(F("ERR MISSING_PARAMS")); return; }

  uint8_t index = atoi(tokens[2]);
  if (index >= NUM_KEYS) { Serial.println(F("ERR KEY_OUT_OF_RANGE")); return; }

  if (strcasecmp(tokens[3], "HOTKEY") == 0) {
    if (tokenCount < 6) { Serial.println(F("ERR MISSING_PARAMS")); return; }
    uint8_t mod;
    if (!parseModifier(tokens[4], &mod)) { Serial.println(F("ERR INVALID_MODIFIER")); return; }
    uint8_t keycode;
    if (!lookupKeycode(tokens[5], &keycode)) { Serial.println(F("ERR INVALID_KEYCODE")); return; }

    keyConfigs[index].type     = KEY_TYPE_HOTKEY;
    keyConfigs[index].modifier = mod;
    keyConfigs[index].keycode  = keycode;
    keyConfigs[index].value    = 0x00;
    keyConfigs[index].reserved = 0x00;
    eepromSaveKey(index);
    Serial.println(F("OK"));

  } else if (strcasecmp(tokens[3], "MIDI") == 0) {
    if (tokenCount < 6) { Serial.println(F("ERR MISSING_PARAMS")); return; }

    if (strcasecmp(tokens[4], "NOTE") == 0) {
      if (tokenCount < 7) { Serial.println(F("ERR MISSING_PARAMS")); return; }
      keyConfigs[index].type     = KEY_TYPE_MIDI_NOTE;
      keyConfigs[index].modifier = 0x00;
      keyConfigs[index].keycode  = atoi(tokens[5]);
      keyConfigs[index].value    = atoi(tokens[6]);
      keyConfigs[index].reserved = 0x00;
      eepromSaveKey(index);
      Serial.println(F("OK"));

    } else if (strcasecmp(tokens[4], "CC") == 0) {
      if (tokenCount < 7) { Serial.println(F("ERR MISSING_PARAMS")); return; }
      keyConfigs[index].type     = KEY_TYPE_MIDI_CC;
      keyConfigs[index].modifier = 0x00;
      keyConfigs[index].keycode  = atoi(tokens[5]);
      keyConfigs[index].value    = atoi(tokens[6]);
      keyConfigs[index].reserved = 0x00;
      eepromSaveKey(index);
      Serial.println(F("OK"));

    } else {
      Serial.println(F("ERR UNKNOWN_CMD"));
    }
  } else {
    Serial.println(F("ERR UNKNOWN_CMD"));
  }
}

static void handleSetPot() {
  // SET POT <n> MIDI CC <cc>
  // SET POT <n> VOLUME
  if (tokenCount < 4) { Serial.println(F("ERR MISSING_PARAMS")); return; }

  uint8_t index = atoi(tokens[2]);
  if (index >= NUM_POTS) { Serial.println(F("ERR POT_OUT_OF_RANGE")); return; }

  if (strcasecmp(tokens[3], "VOLUME") == 0) {
    potConfigs[index].type     = POT_TYPE_VOLUME;
    potConfigs[index].ccNumber = 0x00;
    eepromSavePot(index);
    Serial.println(F("OK"));

  } else if (strcasecmp(tokens[3], "MIDI") == 0) {
    if (tokenCount < 6) { Serial.println(F("ERR MISSING_PARAMS")); return; }
    if (strcasecmp(tokens[4], "CC") != 0) { Serial.println(F("ERR UNKNOWN_CMD")); return; }
    potConfigs[index].type     = POT_TYPE_MIDI_CC;
    potConfigs[index].ccNumber = atoi(tokens[5]);
    eepromSavePot(index);
    Serial.println(F("OK"));

  } else {
    Serial.println(F("ERR UNKNOWN_CMD"));
  }
}

static void handleSetChannel() {
  // SET CHANNEL <n>
  if (tokenCount < 3) { Serial.println(F("ERR MISSING_PARAMS")); return; }
  uint8_t ch = atoi(tokens[2]);
  if (ch < 1 || ch > 16) { Serial.println(F("ERR CHANNEL_OUT_OF_RANGE")); return; }
  midiChannel = ch;
  eepromSaveChannel();
  Serial.println(F("OK"));
}

static void printKeyConfig(uint8_t index) {
  KeyConfig& cfg = keyConfigs[index];
  Serial.print(F("KEY "));
  Serial.print(index);
  Serial.print(' ');

  switch (cfg.type) {
    case KEY_TYPE_HOTKEY: {
      char modBuf[20];
      modifierName(cfg.modifier, modBuf, sizeof(modBuf));
      Serial.print(F("HOTKEY "));
      Serial.print(modBuf);
      Serial.print(' ');
      Serial.println(keycodeName(cfg.keycode));
      break;
    }
    case KEY_TYPE_MIDI_NOTE:
      Serial.print(F("MIDI NOTE "));
      Serial.print(cfg.keycode);
      Serial.print(' ');
      Serial.println(cfg.value);
      break;
    case KEY_TYPE_MIDI_CC:
      Serial.print(F("MIDI CC "));
      Serial.print(cfg.keycode);
      Serial.print(' ');
      Serial.println(cfg.value);
      break;
    default:
      Serial.println(F("UNKNOWN"));
      break;
  }
}

static void printPotConfig(uint8_t index) {
  PotConfig& cfg = potConfigs[index];
  Serial.print(F("POT "));
  Serial.print(index);
  Serial.print(' ');

  switch (cfg.type) {
    case POT_TYPE_MIDI_CC:
      Serial.print(F("MIDI CC "));
      Serial.println(cfg.ccNumber);
      break;
    case POT_TYPE_VOLUME:
      Serial.println(F("VOLUME"));
      break;
    default:
      Serial.println(F("UNKNOWN"));
      break;
  }
}

static void handleGet() {
  // GET KEY <n> | GET POT <n> | GET CHANNEL | GET ALL
  if (tokenCount < 2) { Serial.println(F("ERR MISSING_PARAMS")); return; }

  if (strcasecmp(tokens[1], "KEY") == 0) {
    if (tokenCount < 3) { Serial.println(F("ERR MISSING_PARAMS")); return; }
    uint8_t index = atoi(tokens[2]);
    if (index >= NUM_KEYS) { Serial.println(F("ERR KEY_OUT_OF_RANGE")); return; }
    printKeyConfig(index);
    Serial.println(F("OK"));

  } else if (strcasecmp(tokens[1], "POT") == 0) {
    if (tokenCount < 3) { Serial.println(F("ERR MISSING_PARAMS")); return; }
    uint8_t index = atoi(tokens[2]);
    if (index >= NUM_POTS) { Serial.println(F("ERR POT_OUT_OF_RANGE")); return; }
    printPotConfig(index);
    Serial.println(F("OK"));

  } else if (strcasecmp(tokens[1], "CHANNEL") == 0) {
    Serial.print(F("CHANNEL "));
    Serial.println(midiChannel);
    Serial.println(F("OK"));

  } else if (strcasecmp(tokens[1], "ALL") == 0) {
    Serial.print(F("CHANNEL "));
    Serial.println(midiChannel);
    for (uint8_t i = 0; i < NUM_KEYS; i++) printKeyConfig(i);
    for (uint8_t i = 0; i < NUM_POTS; i++) printPotConfig(i);
    Serial.println(F("OK"));

  } else {
    Serial.println(F("ERR UNKNOWN_CMD"));
  }
}

static void processLine() {
  tokenize(lineBuf);
  if (tokenCount == 0) return;

  if (strcasecmp(tokens[0], "SET") == 0) {
    if (tokenCount < 2) { Serial.println(F("ERR MISSING_PARAMS")); return; }
    if (strcasecmp(tokens[1], "KEY") == 0)          handleSetKey();
    else if (strcasecmp(tokens[1], "POT") == 0)     handleSetPot();
    else if (strcasecmp(tokens[1], "CHANNEL") == 0) handleSetChannel();
    else Serial.println(F("ERR UNKNOWN_CMD"));

  } else if (strcasecmp(tokens[0], "GET") == 0) {
    handleGet();

  } else if (strcasecmp(tokens[0], "RESET") == 0) {
    eepromReset();
    Serial.println(F("OK RESET"));

  } else {
    Serial.println(F("ERR UNKNOWN_CMD"));
  }
}

void serialCmdInit() {
  Serial.begin(SERIAL_BAUD);
  linePos = 0;
}

void serialCmdProcess() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (linePos > 0) {
        lineBuf[linePos] = '\0';
        processLine();
        linePos = 0;
      }
    } else {
      if (linePos < SERIAL_BUF_SIZE - 1) {
        lineBuf[linePos++] = c;
      }
    }
  }
}
```

- [ ] **Step 3: Add include to stream-deck.ino and verify compilation**

Add `#include "serial_cmd.h"` to `stream-deck.ino`. Compile.

Expected: Compiles with no errors.

- [ ] **Step 4: Commit**

```bash
git add stream-deck/serial_cmd.h stream-deck/serial_cmd.cpp stream-deck/stream-deck.ino
git commit -m "feat: add serial_cmd module (SET/GET/RESET command parser)"
```

---

## Chunk 5: Main Sketch — Wire Everything Together

### Task 8: Complete stream-deck.ino

**Files:**
- Modify: `stream-deck/stream-deck.ino`

- [ ] **Step 1: Write the complete stream-deck.ino**

```cpp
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

// Global config variables (declared extern in config.h)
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
```

- [ ] **Step 2: Verify full project compiles**

Run: Arduino IDE compile (or `arduino-cli compile --fqbn arduino:avr:leonardo stream-deck/`)

Expected: Compiles with no errors and no warnings about unused variables.

- [ ] **Step 3: Commit**

```bash
git add stream-deck/stream-deck.ino
git commit -m "feat: wire up all modules in main sketch (setup + loop)"
```

---

### Task 9: Hardware integration test

This task is manual — upload to the Arduino Pro Micro and verify via Serial Monitor.

- [ ] **Step 1: Upload firmware to Arduino Pro Micro**

Run: Arduino IDE upload (or `arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:leonardo stream-deck/`)

Expected: Upload succeeds. Serial Monitor at 115200 baud shows `READY`.

- [ ] **Step 2: Test serial protocol — GET ALL (factory defaults)**

Send via Serial Monitor: `GET ALL`

Expected output:
```
CHANNEL 1
KEY 0 HOTKEY NONE F13
KEY 1 HOTKEY NONE F14
KEY 2 HOTKEY NONE F15
KEY 3 HOTKEY NONE F16
KEY 4 HOTKEY NONE F17
KEY 5 HOTKEY NONE F18
KEY 6 HOTKEY NONE F19
KEY 7 HOTKEY NONE F20
KEY 8 HOTKEY NONE F21
KEY 9 HOTKEY NONE F22
KEY 10 HOTKEY NONE F23
KEY 11 HOTKEY NONE F24
POT 0 MIDI CC 1
POT 1 MIDI CC 2
POT 2 MIDI CC 3
POT 3 MIDI CC 4
OK
```

- [ ] **Step 3: Test SET commands**

Send: `SET KEY 0 MIDI NOTE 60 127`
Expected: `OK`

Send: `GET KEY 0`
Expected: `KEY 0 MIDI NOTE 60 127` then `OK`

Send: `SET POT 3 VOLUME`
Expected: `OK`

Send: `GET POT 3`
Expected: `POT 3 VOLUME` then `OK`

Send: `SET CHANNEL 10`
Expected: `OK`

Send: `GET CHANNEL`
Expected: `CHANNEL 10` then `OK`

- [ ] **Step 4: Test error handling**

Send: `SET KEY 15 HOTKEY NONE F13`
Expected: `ERR KEY_OUT_OF_RANGE`

Send: `SET POT 5 VOLUME`
Expected: `ERR POT_OUT_OF_RANGE`

Send: `BLAH`
Expected: `ERR UNKNOWN_CMD`

- [ ] **Step 5: Test RESET and persistence**

Send: `RESET`
Expected: `OK RESET`

Send: `GET ALL`
Expected: Factory defaults again.

Power cycle the Arduino. After reconnecting Serial Monitor, send `GET ALL` — should show factory defaults (persisted in EEPROM).

- [ ] **Step 6: Test key matrix (with hardware connected)**

Press a key on the matrix. If default hotkey (F13-F24), verify the keypress is registered by the OS (use a key tester website or `xev` on Linux).

- [ ] **Step 7: Test potentiometers (with hardware connected)**

Use a MIDI monitor application (e.g., `amidi`, `MIDI Monitor`, or web MIDI monitor). Turn a potentiometer. Verify CC messages are received on channel 1 with the expected CC number.

- [ ] **Step 8: Commit any fixes from testing**

```bash
git add -A
git commit -m "fix: adjustments from hardware integration testing"
```

(Only if fixes were needed.)
