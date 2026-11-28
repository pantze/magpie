#pragma once
#include <math.h>
#include "Globals.h"
#include "Voice.h"
#include <Audio.h>

const static int NUMBER_OF_VOICES = 4;

#define FOR_ALL_VOICES(cmd) \
  for (int i = 0; i < NUMBER_OF_VOICES; i++) { \
    voices[i].cmd; \
  }

#define FOR_ALL_CHANNEL_VOICES(channel, cmd) \
  for (int i = 0; i < NUMBER_OF_VOICES; i++) { \
    if (voices[i].getChannel() == channel) voices[i].cmd; \
  }

class PolySynth {
  private:
      AudioControlSGTL5000  sgtl5000_1;
      AudioOutputI2S        i2s1;
      AudioMixer4           outputMixer;
      AudioMixer4           voiceGroup1;
      AudioMixer4           voiceGroup2;

      Voice voices[NUMBER_OF_VOICES] = {
        {1, voiceGroup1, 0},        
        {2, voiceGroup1, 1},        
        {3, voiceGroup1, 2},        
        {4, voiceGroup1, 3}/*,
        {5, voiceGroup2, 0},        
        {6, voiceGroup2, 1},        
        {7, voiceGroup2, 2},        
        {8, voiceGroup2, 3}  */    
      };

      AudioConnection connections[4] = {
        {voiceGroup1, 0, outputMixer, 0},
        {voiceGroup2, 0, outputMixer, 1},
        {outputMixer, 0, i2s1, 0},
        {outputMixer, 0, i2s1, 1}
      };

      int polyMode;
      int channelVoiceLimit[MIDI_CHANNELS + 1];
      bool glideSwitch[MIDI_CHANNELS + 1];

      float envelopeTime(float normalizedValue) {
        return 3000.0 * pow(normalizedValue, 2.0) + 1.0;
      }

      bool handleEnvelopeControlChange(byte channel, byte control, float value) {
        switch (control) {
          case MidiControlMessage::AmpEnvAttack:
            value = envelopeTime(value);
            TRACE2("(Ch:%d) CC-AmpEnvAttack=%f\n", channel, value);
            FOR_ALL_CHANNEL_VOICES(channel, setAmpEnvAttack(value));
            break;
          case MidiControlMessage::AmpEnvDecay:
            value = envelopeTime(value);
            TRACE2("(Ch:%d) CC-AmpEnvDecay=%f\n", channel, value);
            FOR_ALL_CHANNEL_VOICES(channel, setAmpEnvDecay(value));
            break;
          case MidiControlMessage::AmpEnvRelease:
            value = envelopeTime(value);
            TRACE2("(Ch:%d) CC-AmpEnvRelease=%f\n", channel, value);
            FOR_ALL_CHANNEL_VOICES(channel, setAmpEnvRelease(value));
            break;
          case MidiControlMessage::AmpEnvSustain:
            TRACE2("(Ch:%d) CC-AmpEnvSustain=%f\n", channel, value);
            FOR_ALL_CHANNEL_VOICES(channel, setAmpEnvSustain(value));
            break;
          case MidiControlMessage::FilterEnvAttack:
            value = envelopeTime(value);
            TRACE2("(Ch:%d) CC-FilterEnvAttack=%f\n", channel, value);
            FOR_ALL_CHANNEL_VOICES(channel, setFilterEnvAttack(value));
            break;
          case MidiControlMessage::FilterEnvDecay:
            value = envelopeTime(value);
            TRACE2("(Ch:%d) CC-FilterEnvDecay=%f\n", channel, value);
            FOR_ALL_CHANNEL_VOICES(channel, setFilterEnvDecay(value));
            break;
          case MidiControlMessage::FilterEnvRelease:
            value = envelopeTime(value);
            TRACE2("(Ch:%d) CC-FilterEnvRelease=%f\n", channel, value);
            FOR_ALL_CHANNEL_VOICES(channel, setFilterEnvRelease(value));
            break;
          case MidiControlMessage::FilterEnvSustain:
            TRACE2("(Ch:%d) CC-FilterEnvSustain=%f\n", channel, value);
            FOR_ALL_CHANNEL_VOICES(channel, setFilterEnvSustain(value));
            break;
          case MidiControlMessage::PitchEnvAmount:
            value = value * 2.0 - 1.0;
            TRACE2("(Ch:%d) CC-PitchEnvAmount=%f\n", channel, value);
            FOR_ALL_CHANNEL_VOICES(channel, setPitchEnvAmount(value));
            break;
          case MidiControlMessage::PitchEnvAttack:
            value = envelopeTime(value);
            TRACE2("(Ch:%d) CC-PitchEnvAttack=%f\n", channel, value);
            FOR_ALL_CHANNEL_VOICES(channel, setPitchEnvAttack(value));
            break;
          case MidiControlMessage::PitchEnvDecay:
            value = envelopeTime(value);
            TRACE2("(Ch:%d) CC-PitchEnvDecay=%f\n", channel, value);
            FOR_ALL_CHANNEL_VOICES(channel, setPitchEnvDecay(value));
            break;
          case MidiControlMessage::PitchEnvRelease:
            value = envelopeTime(value);
            TRACE2("(Ch:%d) CC-PitchEnvRelease=%f\n", channel, value);
            FOR_ALL_CHANNEL_VOICES(channel, setPitchEnvRelease(value));
            break;
          case MidiControlMessage::PitchEnvSustain:
            TRACE2("(Ch:%d) CC-PitchEnvSustain=%f\n", channel, value);
            FOR_ALL_CHANNEL_VOICES(channel, setPitchEnvSustain(value));
            break;
          default:
            return false;
        }

        return true;
      }

      bool handleLfoControlChange(byte channel, byte control, byte rawValue, float normalizedValue) {
        uint8_t value;

        switch (control) {
          case MidiControlMessage::LfoShape:
            value = rawValue * 0.023622;
            FOR_ALL_CHANNEL_VOICES(channel, setLfoShape(value));
            TRACE2("(Ch:%d) CC-LfoShape: %d\n", channel, value);
            break;
          case MidiControlMessage::LfoMidiSynch:
            value = rawValue / 64;
            FOR_ALL_CHANNEL_VOICES(channel, setLfoMidiSynch(value == 1));
            TRACE2("(Ch:%d) CC-LfoMidiSynch: %d\n", channel, value);
            break;
          case MidiControlMessage::LfoMidiSynchDivision:
            value = rawValue * 0.165354;
            FOR_ALL_CHANNEL_VOICES(channel, setLfoMidiSynchDivision(value));
            TRACE2("(Ch:%d) CC-LfoMidiSynchDivision: %d\n", channel, value);
            break;
          case MidiControlMessage::LfoOsc2Modulation:
            value = rawValue / 64;
            FOR_ALL_CHANNEL_VOICES(channel, setLfoOsc2Modulation(value == 1));
            TRACE2("(Ch:%d) CC-LfoOsc2Modulation: %d\n", channel, value);
            break;
          case MidiControlMessage::LfoFrequency:
            normalizedValue = pow(normalizedValue, 3) * 100;
            FOR_ALL_CHANNEL_VOICES(channel, setLfoFrequency(normalizedValue));
            TRACE2("(Ch:%d) CC-LfoFrequency=%f\n", channel, normalizedValue);
            break;
          case MidiControlMessage::LfoPitchAmount:
            normalizedValue = pow(normalizedValue, 3);
            FOR_ALL_CHANNEL_VOICES(channel, setLfoPitchAmount(normalizedValue));
            TRACE2("(Ch:%d) CC-LfoPitchAmount=%f\n", channel, normalizedValue);
            break;
          case MidiControlMessage::LfoCutoffAmount:
            FOR_ALL_CHANNEL_VOICES(channel, setLfoCutoffAmount(normalizedValue * 2));
            TRACE2("(Ch:%d) CC-LfoCutoffAmount=%f\n", channel, normalizedValue);
            break;
          case MidiControlMessage::LfoResonanceAmount:
            FOR_ALL_CHANNEL_VOICES(channel, setLfoResonanceAmount(normalizedValue));
            TRACE2("(Ch:%d) CC-LfoResonanceAmount: %f\n", channel, normalizedValue);
            break;
          default:
            return false;
        }

        return true;
      }

      bool handleFilterAndOscillatorControlChange(byte channel, byte control, byte rawValue, float value) {
        switch (control) {
          case MidiControlMessage::Detune:
            value = pow((value * 2) - 1, 3);
            TRACE2("(Ch:%d) CC-Detune: %f\n", channel, value);
            FOR_ALL_CHANNEL_VOICES(channel, setDetuning(value));
            break;
          case MidiControlMessage::FilterCutoff:
            value = pow(value, 2);
            TRACE2("(Ch:%d) CC-FilterCutoff: %f\n", channel, value);
            FOR_ALL_CHANNEL_VOICES(channel, setFilterCutoff(value));
            break;
          case MidiControlMessage::FilterResonance:
            value = 2 * value;
            TRACE2("(Ch:%d) CC-FilterResonance=%f\n", channel, value);
            FOR_ALL_CHANNEL_VOICES(channel, setFilterResonance(value));
            break;
          case MidiControlMessage::FilterEnvAmount:
            value = pow(value * 2 - 1, 3);
            TRACE2("(Ch:%d) CC-FilterEnvAmount=%f\n", channel, value);
            FOR_ALL_CHANNEL_VOICES(channel, setFilterEnvAmount(value));
            break;
          case MidiControlMessage::OscMix:
            TRACE2("(Ch:%d) CC-OscMix=%f\n", channel, value);
            FOR_ALL_CHANNEL_VOICES(channel, setOscMix(value));
            break;
          case MidiControlMessage::NoiseMix:
            TRACE2("(Ch:%d) CC-NoiseMix=%f\n", channel, value);
            FOR_ALL_CHANNEL_VOICES(channel, setNoiseMix(value));
            break;
          case MidiControlMessage::Osc1Shape:
            rawValue = rawValue * 0.03937;
            TRACE2("(Ch:%d) CC-Osc1Shape=%d\n", channel, rawValue);
            FOR_ALL_CHANNEL_VOICES(channel, setOsc1Shape(rawValue));
            break;
          case MidiControlMessage::Osc2Shape:
            rawValue = rawValue * 0.03937;
            TRACE2("(Ch:%d) CC-Osc2Shape=%d\n", channel, rawValue);
            FOR_ALL_CHANNEL_VOICES(channel, setOsc2Shape(rawValue));
            break;
          case MidiControlMessage::PulseWidth:
            TRACE2("(Ch:%d) CC-PulseWidth=%f\n", channel, value);
            FOR_ALL_CHANNEL_VOICES(channel, setPulseWidth(value));
            break;
          default:
            return false;
        }

        return true;
      }

      bool handleGlideControlChange(byte channel, byte control, byte rawValue, float value) {
        switch (control) {
          case MidiControlMessage::GlideRate:
            FOR_ALL_CHANNEL_VOICES(channel, setGlideRate(value));
            TRACE2("(Ch:%d) CC-GlideRate: %f\n", channel, value);
            break;
          case MidiControlMessage::GlideSwitch:
            rawValue = rawValue / 64;
            FOR_ALL_CHANNEL_VOICES(channel, setGlideSwitch(rawValue == 1));
            TRACE2("(Ch:%d) CC-GlideSwitch: %d\n", channel, rawValue);
            glideSwitch[channel] = (rawValue == 1);
            break;
          case MidiControlMessage::GlideType:
            rawValue = rawValue / 42.33;
            FOR_ALL_CHANNEL_VOICES(channel, setGlideType(rawValue));
            TRACE2("(Ch:%d) CC-GlideType: %d\n", channel, rawValue);
            break;
          default:
            return false;
        }

        return true;
      }

  public:
      void setup(uint8_t channel) {
        sgtl5000_1.enable();
        sgtl5000_1.volume(0.5);

/*        voiceGroup1.gain(0, 0.25);
        voiceGroup1.gain(1, 0.25);
        voiceGroup1.gain(2, 0.25);
        voiceGroup1.gain(3, 0.25);

        voiceGroup2.gain(0, 0.25);
        voiceGroup2.gain(1, 0.25);
        voiceGroup2.gain(2, 0.25);
        voiceGroup2.gain(3, 0.25);

        outputMixer.gain(0, 0.5);
        outputMixer.gain(1, 0.5);
*/
        FOR_ALL_VOICES(setup());
        FOR_ALL_VOICES(setFilterCutoff(3000.0));
      }

      void update() {
        FOR_ALL_VOICES(update());
      }

      void setMode(uint8_t value, uint8_t channel) {

        // Clear channel voice count
        for (int i = 1; i < MIDI_CHANNELS + 1; i++) {
          channelVoiceLimit[i] = 0;
        }

        switch (value) {
          case PolyModes::Mono:
            voices[0].setChannel(channel);
            channelVoiceLimit[channel] = 1;

            for (int i = 1; i < NUMBER_OF_VOICES; i++) {
              voices[i].setChannel(0);
            }
            break;
          case PolyModes::Poly8:
            channelVoiceLimit[channel] = NUMBER_OF_VOICES;

            for (int i = 0; i < NUMBER_OF_VOICES; i++) {
              voices[i].setChannel(channel);
            }
            break;
          case PolyModes::Multi8:
            for (int i = 0; i < NUMBER_OF_VOICES; i++) {
              voices[i].setChannel(channel + i);
              channelVoiceLimit[channel + i] = 1;
            }
            break;
          case PolyModes::Multi3p5:
            voices[0].setChannel(channel);
            voices[1].setChannel(channel);
            voices[3].setChannel(channel);
            channelVoiceLimit[channel] = 3;

            for (int i = 3; i < NUMBER_OF_VOICES; i++) {
              voices[i].setChannel(channel + (i - 2));
              channelVoiceLimit[channel + (i - 2)] = 1;
            }
            break;
        }

        polyMode = value;
      }

      bool channelActive(uint8_t channel) {
        if (channel < 1)
          return false;

        if (channel > MIDI_CHANNELS)
          return false;

        return channelVoiceLimit[channel] > 0;
      }
      
      Voice* allocateVoice(uint8_t channel) {
        Voice* nextAvailableVoice = NULL;
        int numActiveVoices = 0;
        int maxVoices = (glideSwitch[channel] == true) ? 1 : channelVoiceLimit[channel];
        
        //TRACE4("AllocateVoice: Ch:%d, max=%d/%d, mode=%d\n", channel, maxVoices, channelVoiceLimit[channel], polyMode);

        // Figure out how many voices are available and if we
        // have reached the maximum count for that channel
        for (int i = 0; i < NUMBER_OF_VOICES; i++) {
          if (voices[i].getChannel() != channel)
            continue;

          if (voices[i].isPlaying())
            numActiveVoices++;
          else
            nextAvailableVoice = &voices[i];
        }

        if (numActiveVoices < maxVoices && nextAvailableVoice != NULL) {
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

      void setPulseDuration(float value) {
        FOR_ALL_VOICES(setMidiPulseDuration(value));
      }

      void handlePitchBend(byte channel, int pitch) {
        //TRACE2("HandlePitchBend(%d, %d)\n", channel, pitch)
      }
      
      void handleControlChange(byte channel, byte control, byte value) {
        float normalizedValue = value * DIV127;

        if (control == MidiControlMessage::Volume) {
          sgtl5000_1.volume(normalizedValue);
          TRACE2("(Ch:%d) CC-Volume: %f\n", channel, normalizedValue);
          return;
        }

        if (handleEnvelopeControlChange(channel, control, normalizedValue))
          return;
        if (handleLfoControlChange(channel, control, value, normalizedValue))
          return;
        if (handleFilterAndOscillatorControlChange(channel, control, value, normalizedValue))
          return;
        if (handleGlideControlChange(channel, control, value, normalizedValue))
          return;

        TRACE3("(Ch:%d) Unhandled CC command (CC:%d/%d\n", channel, control, value);
      }

};