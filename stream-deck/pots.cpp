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
