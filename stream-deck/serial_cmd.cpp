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
