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
