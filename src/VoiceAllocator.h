#pragma once

#include "Globals.h"
#include "Utils.h"
#include "Voice.h"

class VoiceAllocator {
  private:
    Voice* voices;
    int voiceCount;
    int channelVoiceLimit[MIDI_CHANNELS + 1] = {};
    bool glideSwitch[MIDI_CHANNELS + 1] = {};

  public:
    VoiceAllocator(Voice* voicePool, int count)
      : voices(voicePool), voiceCount(count) {
    }

    void setMode(uint8_t mode, uint8_t channel) {
      for (int i = 1; i <= MIDI_CHANNELS; i++)
        channelVoiceLimit[i] = 0;

      switch (mode) {
        case PolyModes::Mono:
          voices[0].setChannel(channel);
          channelVoiceLimit[channel] = 1;
          for (int i = 1; i < voiceCount; i++)
            voices[i].setChannel(0);
          break;

        case PolyModes::Poly8:
          channelVoiceLimit[channel] = voiceCount;
          for (int i = 0; i < voiceCount; i++)
            voices[i].setChannel(channel);
          break;

        case PolyModes::Multi8:
          for (int i = 0; i < voiceCount; i++) {
            voices[i].setChannel(channel + i);
            channelVoiceLimit[channel + i] = 1;
          }
          break;

        case PolyModes::Multi3p5:
          voices[0].setChannel(channel);
          voices[1].setChannel(channel);
          voices[3].setChannel(channel);
          channelVoiceLimit[channel] = 3;
          for (int i = 3; i < voiceCount; i++) {
            voices[i].setChannel(channel + (i - 2));
            channelVoiceLimit[channel + (i - 2)] = 1;
          }
          break;
      }
    }

    bool channelActive(uint8_t channel) const {
      if (channel < 1 || channel > MIDI_CHANNELS)
        return false;

      return channelVoiceLimit[channel] > 0;
    }

    Voice* allocateVoice(uint8_t channel) {
      Voice* nextAvailableVoice = NULL;
      int activeVoices = 0;
      int maxVoices = glideSwitch[channel] ? 1 : channelVoiceLimit[channel];

      for (int i = 0; i < voiceCount; i++) {
        if (voices[i].getChannel() != channel)
          continue;

        if (voices[i].isPlaying())
          activeVoices++;
        else
          nextAvailableVoice = &voices[i];
      }

      if (activeVoices < maxVoices && nextAvailableVoice != NULL) {
        nextAvailableVoice->setChannel(channel);
        return nextAvailableVoice;
      }

      TRACE1("(Ch:%d) *** No available voices for channel\n", channel);
      return NULL;
    }

    void releaseVoice(Voice* voice) {
      if (voice == NULL) {
        TRACE("*** ERROR voice is NULL\n");
        return;
      }

      voice->StopPlaying();
    }

    void setGlideSwitch(uint8_t channel, bool enabled) {
      glideSwitch[channel] = enabled;
    }
};
