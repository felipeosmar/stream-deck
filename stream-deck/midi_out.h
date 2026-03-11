#ifndef MIDI_OUT_H
#define MIDI_OUT_H

#include <Arduino.h>

void midiSendNoteOn(uint8_t channel, uint8_t note, uint8_t velocity);
void midiSendNoteOff(uint8_t channel, uint8_t note);
void midiSendCC(uint8_t channel, uint8_t cc, uint8_t value);

#endif
