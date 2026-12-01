#pragma once
#include <Audio.h>
#include "Globals.h"
#include "VoiceLfo.h"

class Voice {
  public:
    // Osc
    AudioSynthWaveformDc        dcNoteFreq;
    AudioSynthWaveformDc        dcOscTune1;
    AudioSynthWaveformDc        dcOscTune2;
    AudioSynthWaveformDc        dcPulseWidth;
    AudioSynthWaveformModulated osc1;
    AudioSynthWaveformModulated osc2;

    // Pitch mod
    AudioSynthWaveformDc        dcPitchEnvelope;
    VoiceLfo                    pitchLfo;
    AudioEffectEnvelope         pitchEnvelope;

    // Mixer 
    AudioSynthNoisePink         noise;
    AudioMixer4                 oscFreqControl1;
    AudioMixer4                 oscFreqControl2;
    AudioMixer4                 oscMixer;

    // Filter
    AudioFilterLadder           filter;
    AudioMixer4                 filterFreqControl;
    AudioSynthWaveformDc        dcFilterEnvelope;
    AudioEffectEnvelope         filterEnvelope;
    AudioSynthWaveformDc        dcFilterFreq;
    VoiceLfo                    cutoffLfo;
    VoiceLfo                    resonanceLfo;

    // Amp
    AudioEffectEnvelope         ampEnvelope;
    AudioAmplifier              velocityControl;

    AudioConnection connections[24] = {
      {dcNoteFreq, 0, oscFreqControl1, 0},
      {dcNoteFreq, 0, oscFreqControl2, 0},

      {dcOscTune1, 0, oscFreqControl1, 1},
      {dcOscTune2, 0, oscFreqControl2, 1},

      {dcPitchEnvelope, pitchEnvelope},
      {pitchEnvelope, 0, oscFreqControl1, 2},
      {pitchEnvelope, 0, oscFreqControl2, 2},

      {pitchLfo, 0, oscFreqControl1, 3},
      {pitchLfo, 0, oscFreqControl2, 3},

      {oscFreqControl1, 0, osc1, 0},
      {oscFreqControl2, 0, osc2, 0},
      {dcPulseWidth, 0, osc1, 1},
      {dcPulseWidth, 0, osc2, 1},

      {osc1, 0, oscMixer, 0},
      {osc2, 0, oscMixer, 1},
      {noise, 0, oscMixer, 3},

      {dcFilterEnvelope, 0, filterEnvelope, 0},
      {filterEnvelope, 0, filterFreqControl, 0},
      {dcFilterFreq, 0, filterFreqControl, 1},
      {cutoffLfo, 0, filterFreqControl, 2},

      {oscMixer, 0, filter, 0},
      {filterFreqControl, 0, filter, 1},
      {resonanceLfo, 0, filter, 2},
      {filter, 0, ampEnvelope, 0}      
    };

    AudioConnection velocityConnection;
    AudioConnection patchCable;

    int voiceId;
    uint8_t channel = 1;
    uint8_t currentNote = 0;
    bool lfoMidiSynch = false;
    bool lfoKeyTrigger = false;
    // Measured interval between incoming MIDI Clock pulses, in milliseconds.
    float midiPulseDuration = 20.75;
    uint8_t lfoMidiSynchDivision = 0;
    uint8_t lfoShape = 0;
    LfoModes lfoMode = LfoModes::Free;

    float oscMix = 0.5;
    float noiseMix = 0.0;
    float glide = 0;
    bool glideEngage = false;
    GlideType glideType = GlideType::LinearConstantTime;
    uint8_t lastPlayedNote = 0;
    unsigned long lastUpdate;

    void setWaveform(AudioSynthWaveformModulated& wf, byte type) {
      uint8_t waveform;
      float amplitude;

      switch (type) {
        case 0: waveform = WAVEFORM_SINE; amplitude = 1.0; break;
        case 1: waveform = WAVEFORM_TRIANGLE; amplitude = 1.0; break;
        case 2: waveform = WAVEFORM_SAWTOOTH; amplitude = 0.5; break;
        case 3: waveform = WAVEFORM_SQUARE; amplitude = 0.5; break;
        case 4: waveform = WAVEFORM_PULSE; amplitude = 0.5; break;
        default: return;
      }      

      wf.begin(waveform);
      wf.amplitude(amplitude);
    }

    void updateOscMix() {
      oscMixer.gain(0, (1 - oscMix) * (1 - noiseMix));
      oscMixer.gain(1, oscMix * (1 - noiseMix));
      oscMixer.gain(3, noiseMix);

      //TRACE3("Mixer: %f %f %f\n", (1 - oscMix) * (1 - noiseMix), oscMix * (1 - noiseMix), noiseMix);
    }

  public:
    Voice(int id, AudioMixer4& mixer, int pos) : 
      velocityConnection(ampEnvelope, velocityControl),
      patchCable(velocityControl, 0, mixer, pos),
      voiceId(id) {
    }

    void setup() {

      dcOscTune1.amplitude(0.0);
      dcOscTune2.amplitude(0.0);
      dcNoteFreq.amplitude(0.0);
      dcPulseWidth.amplitude(0.0);
      dcPitchEnvelope.amplitude(0.0);
      dcFilterEnvelope.amplitude(0.0);

      osc1.frequencyModulation(MAX_OCTAVE);
      osc1.begin(1, NOTE_MIDI_0, WAVEFORM_BANDLIMIT_SAWTOOTH);
      osc2.frequencyModulation(MAX_OCTAVE);
      osc2.begin(1, NOTE_MIDI_0, WAVEFORM_BANDLIMIT_SAWTOOTH);

      noise.amplitude(1.0);

      pitchLfo.setMode(lfoMode);
      pitchLfo.setWaveform(lfoShape);
      pitchLfo.setAmplitude(0.0);
      pitchLfo.setFrequency(0.0);

      cutoffLfo.setMode(lfoMode);
      cutoffLfo.setWaveform(lfoShape);
      cutoffLfo.setAmplitude(0.0);
      cutoffLfo.setFrequency(0.0);

      resonanceLfo.setMode(lfoMode);
      resonanceLfo.setWaveform(lfoShape);
      resonanceLfo.setAmplitude(0.0);
      resonanceLfo.setFrequency(0.0);

      filterFreqControl.gain(0, 1.0);
      filterFreqControl.gain(1, 1.0);
      filterFreqControl.gain(2, 1.0);

      filter.octaveControl(3.0);

      updateOscMix();

      pitchEnvelope.attack(0.0);
      pitchEnvelope.decay(50.0);
      pitchEnvelope.release(0.0);
      pitchEnvelope.sustain(0.0);

      filterEnvelope.attack(0.0);
      filterEnvelope.decay(50.0);
      filterEnvelope.release(0.0);
      filterEnvelope.sustain(0.0);

      ampEnvelope.attack(10);
      ampEnvelope.decay(0.0);
      ampEnvelope.sustain(1.0);
      ampEnvelope.release(500);
      velocityControl.gain(1.0);
   }

    int id() {
      return voiceId;
    }

    void setChannel(uint8_t value) {
      channel = value;
    }

    uint8_t getChannel() {
      return channel;
    }

    bool isPlaying() {
      return currentNote != 0;
    }

    float glideDurationMs(uint8_t fromNote, uint8_t toNote) const {
      if (!glideEngage || fromNote == 0 || fromNote == toNote)
        return 1.0f;

      const uint8_t interval = fromNote > toNote
        ? fromNote - toNote
        : toNote - fromNote;
      const float intervalScale = glideType == GlideType::LinearConstantRate
        ? interval / 127.0f
        : 1.0f;
      return 1.0f + glide * MAX_GLIDE_TIME * intervalScale;
    }

    void PlayNote(byte note, byte velocity) {
      currentNote = note;
      velocityControl.gain((float)velocity / 127.0f);

      const float duration = glideDurationMs(lastPlayedNote, note);
      float level = ((float)note /*+ 12 * transpose*/) * HALFTONE_TO_DC;

      if (lfoKeyTrigger) {
        AudioNoInterrupts();
        pitchLfo.resetPhase();
        cutoffLfo.resetPhase();
        resonanceLfo.resetPhase();
        AudioInterrupts();
      }

      dcNoteFreq.amplitude(level, duration);
      lastPlayedNote = note;

      pitchEnvelope.noteOn();
      filterEnvelope.noteOn();
      ampEnvelope.noteOn();
    }

    void StopPlaying() {
      ampEnvelope.noteOff();
      filterEnvelope.noteOff();
      pitchEnvelope.noteOff();
      currentNote = 0;
    }

    void update() {
      if (channel == 0)
        return;

      if (millis() - lastUpdate < 500)
        return;

      lastUpdate = millis();
    }

    void updateLfo() {
      if (!lfoMidiSynch)
        return;

      float frequency = 1 / (getPulsePerMidiDivision(lfoMidiSynchDivision) * midiPulseDuration / 1000.0);
      setLfoFrequency(frequency);
    }

    // Updates the MIDI Clock pulse interval and recalculates the synced LFO rate.
    void setMidiPulseDuration(float value) {
      midiPulseDuration = value;
      updateLfo();
    }

    void setDetuning(float value) {
      value = value * (12 * HALFTONE_TO_DC); // +/- 1 octave
      dcOscTune2.amplitude(value);
    }

    void setFilterCutoff(float frequency) {
      dcFilterFreq.amplitude(frequency);
    }

    void setFilterResonance(float resonance) {
      filter.resonance(resonance);
    }

    void setFilterEnvAmount(float amount) {
      dcFilterEnvelope.amplitude(amount);
    }

    void setOscMix(float mix) {
      oscMix = mix;
      updateOscMix();
    }

    void setNoiseMix(float mix) {
      noiseMix = mix;
      updateOscMix();
    }

    void setOsc1Shape(byte type) {
      setWaveform(osc1, type);
    }

    void setOsc2Shape(byte type) {
      setWaveform(osc2, type);
    }

    void setPulseWidth(float value) {
      dcPulseWidth.amplitude(value);
    }

    void setAmpEnvAttack(float value) {
      ampEnvelope.attack(value);
    }

    void setAmpEnvDecay(float value) {
      ampEnvelope.decay(value);
    }
    
    void setAmpEnvSustain(float value) {
      ampEnvelope.sustain(value);
    }

    void setAmpEnvRelease(float value) {
      ampEnvelope.release(value);
    }

    void setFilterEnvAttack(float value) {
      filterEnvelope.attack(value);
    }

    void setFilterEnvDecay(float value) {
      filterEnvelope.decay(value);
    }
    
    void setFilterEnvSustain(float value) {
      filterEnvelope.sustain(value);
    }

    void setFilterEnvRelease(float value) {
      filterEnvelope.release(value);
    }

    void setPitchEnvAmount(float amount) {
      dcPitchEnvelope.amplitude(amount);
    }

    void setPitchEnvAttack(float value) {
      pitchEnvelope.attack(value);
    }

    void setPitchEnvDecay(float value) {
      pitchEnvelope.decay(value);
    }
    
    void setPitchEnvSustain(float value) {
      pitchEnvelope.sustain(value);
    }

    void setPitchEnvRelease(float value) {
      pitchEnvelope.release(value);
    }

    void setLfoShape(uint8_t value) {
      if (value > 2)
        return;

      lfoShape = value;
      pitchLfo.setWaveform(value);
      cutoffLfo.setWaveform(value);
      resonanceLfo.setWaveform(value);
    }

    void setLfoMode(uint8_t value) {
      if (value > LfoModes::Down)
        return;

      lfoMode = static_cast<LfoModes>(value);
      pitchLfo.setMode(lfoMode);
      cutoffLfo.setMode(lfoMode);
      resonanceLfo.setMode(lfoMode);
    }

    void setLfoKeyTrigger(bool value) {
      lfoKeyTrigger = value;
    }

    void setLfoFrequency(float frequency) {
      pitchLfo.setFrequency(frequency);
      cutoffLfo.setFrequency(frequency);
      resonanceLfo.setFrequency(frequency);
    }

    void setLfoPitchAmount(float depth) {
      pitchLfo.setAmplitude(depth * (12 * HALFTONE_TO_DC));
    }

    void setLfoCutoffAmount(float depth) {
      cutoffLfo.setAmplitude(depth);
    }

    void setLfoResonanceAmount(float depth) {
      resonanceLfo.setAmplitude(depth);
    }
    
    void setLfoOsc2Modulation(bool value) {
    }

    void setLfoMidiSynch(bool value) {
      lfoMidiSynch = value;
      updateLfo();
    }

    void setLfoMidiSynchDivision(uint8_t value) {
      lfoMidiSynchDivision = value;
      updateLfo();      
    }

    void setGlideRate(float value) {
      glide = value;
    }

    void setGlideSwitch(bool value) {
      glideEngage = value;
    }

    void setGlideType(uint8_t value) {
      if (value <= GlideType::LinearConstantTime)
        glideType = static_cast<GlideType>(value);
    }
};