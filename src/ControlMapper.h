#pragma once

#include <math.h>
#include "Globals.h"
#include "Utils.h"
#include "Voice.h"
#include "VoiceAllocator.h"

class ControlMapper {
  private:
    Voice* voices;
    int voiceCount;
    AudioControlSGTL5000& audioControl;
    VoiceAllocator& voiceAllocator;

    template <typename Value>
    void applyToChannel(uint8_t channel, void (Voice::*setter)(Value), Value value) {
      for (int i = 0; i < voiceCount; i++) {
        if (voices[i].getChannel() == channel)
          (voices[i].*setter)(value);
      }
    }

    float envelopeTime(float normalizedValue) {
      return 3000.0 * pow(normalizedValue, 2.0) + 1.0;
    }

    bool handleEnvelopeControlChange(byte channel, byte control, float value) {
      switch (control) {
        case MidiControlMessage::AmpEnvAttack:
          value = envelopeTime(value);
          TRACE2("(Ch:%d) CC-AmpEnvAttack=%f\n", channel, value);
          applyToChannel(channel, &Voice::setAmpEnvAttack, value);
          break;
        case MidiControlMessage::AmpEnvDecay:
          value = envelopeTime(value);
          TRACE2("(Ch:%d) CC-AmpEnvDecay=%f\n", channel, value);
          applyToChannel(channel, &Voice::setAmpEnvDecay, value);
          break;
        case MidiControlMessage::AmpEnvRelease:
          value = envelopeTime(value);
          TRACE2("(Ch:%d) CC-AmpEnvRelease=%f\n", channel, value);
          applyToChannel(channel, &Voice::setAmpEnvRelease, value);
          break;
        case MidiControlMessage::AmpEnvSustain:
          TRACE2("(Ch:%d) CC-AmpEnvSustain=%f\n", channel, value);
          applyToChannel(channel, &Voice::setAmpEnvSustain, value);
          break;
        case MidiControlMessage::FilterEnvAttack:
          value = envelopeTime(value);
          TRACE2("(Ch:%d) CC-FilterEnvAttack=%f\n", channel, value);
          applyToChannel(channel, &Voice::setFilterEnvAttack, value);
          break;
        case MidiControlMessage::FilterEnvDecay:
          value = envelopeTime(value);
          TRACE2("(Ch:%d) CC-FilterEnvDecay=%f\n", channel, value);
          applyToChannel(channel, &Voice::setFilterEnvDecay, value);
          break;
        case MidiControlMessage::FilterEnvRelease:
          value = envelopeTime(value);
          TRACE2("(Ch:%d) CC-FilterEnvRelease=%f\n", channel, value);
          applyToChannel(channel, &Voice::setFilterEnvRelease, value);
          break;
        case MidiControlMessage::FilterEnvSustain:
          TRACE2("(Ch:%d) CC-FilterEnvSustain=%f\n", channel, value);
          applyToChannel(channel, &Voice::setFilterEnvSustain, value);
          break;
        case MidiControlMessage::PitchEnvAmount:
          value = value * 2.0 - 1.0;
          TRACE2("(Ch:%d) CC-PitchEnvAmount=%f\n", channel, value);
          applyToChannel(channel, &Voice::setPitchEnvAmount, value);
          break;
        case MidiControlMessage::PitchEnvAttack:
          value = envelopeTime(value);
          TRACE2("(Ch:%d) CC-PitchEnvAttack=%f\n", channel, value);
          applyToChannel(channel, &Voice::setPitchEnvAttack, value);
          break;
        case MidiControlMessage::PitchEnvDecay:
          value = envelopeTime(value);
          TRACE2("(Ch:%d) CC-PitchEnvDecay=%f\n", channel, value);
          applyToChannel(channel, &Voice::setPitchEnvDecay, value);
          break;
        case MidiControlMessage::PitchEnvRelease:
          value = envelopeTime(value);
          TRACE2("(Ch:%d) CC-PitchEnvRelease=%f\n", channel, value);
          applyToChannel(channel, &Voice::setPitchEnvRelease, value);
          break;
        case MidiControlMessage::PitchEnvSustain:
          TRACE2("(Ch:%d) CC-PitchEnvSustain=%f\n", channel, value);
          applyToChannel(channel, &Voice::setPitchEnvSustain, value);
          break;
        default:
          return false;
      }

      return true;
    }

    bool handleLfoControlChange(byte channel, byte control, byte rawValue, float normalizedValue) {
      uint8_t value;

      switch (control) {
        case MidiControlMessage::LfoMode:
          value = rawValue * 0.023622;
          applyToChannel(channel, &Voice::setLfoMode, value);
          break;
        case MidiControlMessage::LfoShape:
          value = rawValue * 0.023622;
          applyToChannel(channel, &Voice::setLfoShape, value);
          TRACE2("(Ch:%d) CC-LfoShape: %d\n", channel, value);
          break;
        case MidiControlMessage::LfoKeyTrigger:
          applyToChannel(channel, &Voice::setLfoKeyTrigger, rawValue >= 64);
          break;
        case MidiControlMessage::LfoMidiSynch:
          value = rawValue / 64;
          applyToChannel(channel, &Voice::setLfoMidiSynch, value == 1);
          TRACE2("(Ch:%d) CC-LfoMidiSynch: %d\n", channel, value);
          break;
        case MidiControlMessage::LfoMidiSynchDivision:
          value = rawValue * 0.165354;
          applyToChannel(channel, &Voice::setLfoMidiSynchDivision, value);
          TRACE2("(Ch:%d) CC-LfoMidiSynchDivision: %d\n", channel, value);
          break;
        case MidiControlMessage::LfoOsc2Modulation:
          value = rawValue / 64;
          applyToChannel(channel, &Voice::setLfoOsc2Modulation, value == 1);
          TRACE2("(Ch:%d) CC-LfoOsc2Modulation: %d\n", channel, value);
          break;
        case MidiControlMessage::LfoFrequency:
          normalizedValue = pow(normalizedValue, 3) * 100;
          applyToChannel(channel, &Voice::setLfoFrequency, normalizedValue);
          TRACE2("(Ch:%d) CC-LfoFrequency=%f\n", channel, normalizedValue);
          break;
        case MidiControlMessage::LfoPitchAmount:
          normalizedValue = pow(normalizedValue, 3);
          applyToChannel(channel, &Voice::setLfoPitchAmount, normalizedValue);
          TRACE2("(Ch:%d) CC-LfoPitchAmount=%f\n", channel, normalizedValue);
          break;
        case MidiControlMessage::LfoCutoffAmount:
          applyToChannel(channel, &Voice::setLfoCutoffAmount, normalizedValue * 2);
          TRACE2("(Ch:%d) CC-LfoCutoffAmount=%f\n", channel, normalizedValue);
          break;
        case MidiControlMessage::LfoResonanceAmount:
          applyToChannel(channel, &Voice::setLfoResonanceAmount, normalizedValue);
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
          applyToChannel(channel, &Voice::setDetuning, value);
          break;
        case MidiControlMessage::FilterCutoff:
          value = pow(value, 2);
          TRACE2("(Ch:%d) CC-FilterCutoff: %f\n", channel, value);
          applyToChannel(channel, &Voice::setFilterCutoff, value);
          break;
        case MidiControlMessage::FilterResonance:
          value = 2 * value;
          TRACE2("(Ch:%d) CC-FilterResonance=%f\n", channel, value);
          applyToChannel(channel, &Voice::setFilterResonance, value);
          break;
        case MidiControlMessage::FilterEnvAmount:
          value = pow(value * 2 - 1, 3);
          TRACE2("(Ch:%d) CC-FilterEnvAmount=%f\n", channel, value);
          applyToChannel(channel, &Voice::setFilterEnvAmount, value);
          break;
        case MidiControlMessage::OscMix:
          TRACE2("(Ch:%d) CC-OscMix=%f\n", channel, value);
          applyToChannel(channel, &Voice::setOscMix, value);
          break;
        case MidiControlMessage::NoiseMix:
          TRACE2("(Ch:%d) CC-NoiseMix=%f\n", channel, value);
          applyToChannel(channel, &Voice::setNoiseMix, value);
          break;
        case MidiControlMessage::Osc1Shape:
          rawValue = rawValue * 0.03937;
          TRACE2("(Ch:%d) CC-Osc1Shape=%d\n", channel, rawValue);
          applyToChannel(channel, &Voice::setOsc1Shape, rawValue);
          break;
        case MidiControlMessage::Osc2Shape:
          rawValue = rawValue * 0.03937;
          TRACE2("(Ch:%d) CC-Osc2Shape=%d\n", channel, rawValue);
          applyToChannel(channel, &Voice::setOsc2Shape, rawValue);
          break;
        case MidiControlMessage::PulseWidth:
          TRACE2("(Ch:%d) CC-PulseWidth=%f\n", channel, value);
          applyToChannel(channel, &Voice::setPulseWidth, value);
          break;
        default:
          return false;
      }

      return true;
    }

    bool handleGlideControlChange(byte channel, byte control, byte rawValue, float value) {
      switch (control) {
        case MidiControlMessage::GlideRate:
          applyToChannel(channel, &Voice::setGlideRate, value);
          TRACE2("(Ch:%d) CC-GlideRate: %f\n", channel, value);
          break;
        case MidiControlMessage::GlideSwitch:
          rawValue = rawValue / 64;
          applyToChannel(channel, &Voice::setGlideSwitch, rawValue == 1);
          TRACE2("(Ch:%d) CC-GlideSwitch: %d\n", channel, rawValue);
          voiceAllocator.setGlideSwitch(channel, rawValue == 1);
          break;
        case MidiControlMessage::GlideTypeControl:
          rawValue = rawValue >= 64
            ? GlideType::LinearConstantTime
            : GlideType::LinearConstantRate;
          applyToChannel(channel, &Voice::setGlideType, rawValue);
          TRACE2("(Ch:%d) CC-GlideType: %d\n", channel, rawValue);
          break;
        default:
          return false;
      }

      return true;
    }

  public:
    ControlMapper(Voice* voicePool, int count, AudioControlSGTL5000& control, VoiceAllocator& allocator)
      : voices(voicePool),
        voiceCount(count),
        audioControl(control),
        voiceAllocator(allocator) {
    }

    void handleControlChange(byte channel, byte control, byte value) {
      float normalizedValue = value * DIV127;

      if (control == MidiControlMessage::Volume) {
        audioControl.volume(normalizedValue);
        TRACE2("(Ch:%d) CC-Volume: %f\n", channel, normalizedValue);
        return;
      }

      if (control == MidiControlMessage::PolyMode) {
        if (value <= PolyModes::Multi8)
          voiceAllocator.setMode(value, channel);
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
