#pragma once

#include <Audio.h>
#include "ControlMapper.h"
#include "Globals.h"
#include "Utils.h"
#include "Voice.h"
#include "VoiceAllocator.h"

const static int NUMBER_OF_VOICES = 4;

#define FOR_ALL_VOICES(cmd) \
  for (int i = 0; i < NUMBER_OF_VOICES; i++) { \
    voices[i].cmd; \
  }

class PolySynth {
  private:
    AudioControlSGTL5000 sgtl5000_1;
    AudioOutputI2S i2s1;
    AudioMixer4 outputMixer;
    AudioMixer4 voiceGroup1;
    AudioMixer4 voiceGroup2;

    Voice voices[NUMBER_OF_VOICES] = {
      {1, voiceGroup1, 0},
      {2, voiceGroup1, 1},
      {3, voiceGroup1, 2},
      {4, voiceGroup1, 3}
    };

    AudioConnection connections[4] = {
      {voiceGroup1, 0, outputMixer, 0},
      {voiceGroup2, 0, outputMixer, 1},
      {outputMixer, 0, i2s1, 0},
      {outputMixer, 0, i2s1, 1}
    };

    VoiceAllocator voiceAllocator;
    ControlMapper controlMapper;
    float channelVolumes[MIDI_CHANNELS + 1];

  public:
    PolySynth()
      : voiceAllocator(voices, NUMBER_OF_VOICES),
        controlMapper(voices, NUMBER_OF_VOICES, sgtl5000_1, voiceAllocator) {
      for (int channel = 0; channel <= MIDI_CHANNELS; channel++)
        channelVolumes[channel] = 1.0f;
    }

    void setup(uint8_t channel) {
      sgtl5000_1.enable();
      sgtl5000_1.volume(0.5);

      FOR_ALL_VOICES(setup());
      FOR_ALL_VOICES(setFilterCutoff(3000.0));
      for (int i = 0; i < NUMBER_OF_VOICES; i++)
        voiceGroup1.gain(i, channelVolumes[voices[i].getChannel()]);
    }

    void update() {
      FOR_ALL_VOICES(update());
    }

    void setMode(uint8_t value, uint8_t channel) {
      voiceAllocator.setMode(value, channel);
      for (int i = 0; i < NUMBER_OF_VOICES; i++)
        voiceGroup1.gain(i, channelVolumes[voices[i].getChannel()]);
    }

    bool channelActive(uint8_t channel) {
      return voiceAllocator.channelActive(channel);
    }

    Voice* allocateVoice(uint8_t channel) {
      return voiceAllocator.allocateVoice(channel);
    }

    void releaseVoice(Voice* voice) {
      voiceAllocator.releaseVoice(voice);
    }

    void setChannelVolume(uint8_t channel, float volume) {
      if (channel < 1 || channel > MIDI_CHANNELS)
        return;

      channelVolumes[channel] = volume;
      for (int i = 0; i < NUMBER_OF_VOICES; i++) {
        if (voices[i].getChannel() == channel)
          voiceGroup1.gain(i, volume);
      }
    }

    float getChannelVolume(uint8_t channel) const {
      return channel >= 1 && channel <= MIDI_CHANNELS ? channelVolumes[channel] : 0.0f;
    }

    void setPulseDuration(float value) {
      FOR_ALL_VOICES(setMidiPulseDuration(value));
    }

    void handlePitchBend(byte channel, int pitch) {
      //TRACE2("HandlePitchBend(%d, %d)\n", channel, pitch)
    }

    void handleControlChange(byte channel, byte control, byte value) {
      controlMapper.handleControlChange(channel, control, value);
    }
};
