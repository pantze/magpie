#pragma once
#include <Audio.h>

const float DIV127 = (1.0 / 127.0);
const float DIV64 = (1.0 / 64);

const int NUM_PATCH_SETTINGS = 33;
const int MIDI_CHANNELS = 16;

const uint8_t MAX_OCTAVE = 10;
const float MAX_GLIDE_TIME = 10000;
const float NOTE_MIDI_0 = 8.1757989156434;
const float HALFTONE_TO_DC = (float)1 / (MAX_OCTAVE * 12);

//const float noteFreqs[128] = {8.176, 8.662, 9.177, 9.723, 10.301, 10.913, 11.562, 12.25, 12.978, 13.75, 14.568, 15.434, 16.352, 17.324, 18.354, 19.445, 20.602, 21.827, 23.125, 24.5, 25.957, 27.5, 29.135, 30.868, 32.703, 34.648, 36.708, 38.891, 41.203, 43.654, 46.249, 48.999, 51.913, 55, 58.27, 61.735, 65.406, 69.296, 73.416, 77.782, 82.407, 87.307, 92.499, 97.999, 103.826, 110, 116.541, 123.471, 130.813, 138.591, 146.832, 155.563, 164.814, 174.614, 184.997, 195.998, 207.652, 220, 233.082, 246.942, 261.626, 277.183, 293.665, 311.127, 329.628, 349.228, 369.994, 391.995, 415.305, 440, 466.164, 493.883, 523.251, 554.365, 587.33, 622.254, 659.255, 698.456, 739.989, 783.991, 830.609, 880, 932.328, 987.767, 1046.502, 1108.731, 1174.659, 1244.508, 1318.51, 1396.913, 1479.978, 1567.982, 1661.219, 1760, 1864.655, 1975.533, 2093.005, 2217.461, 2349.318, 2489.016, 2637.02, 2793.826, 2959.955, 3135.963, 3322.438, 3520, 3729.31, 3951.066, 4186.009, 4434.922, 4698.636, 4978.032, 5274.041, 5587.652, 5919.911, 6271.927, 6644.875, 7040, 7458.62, 7902.133, 8372.018, 8869.844, 9397.273, 9956.063, 10548.08, 11175.3, 11839.82, 12543.85};

enum MidiControlMessage : uint8_t {
  // Synth controls (CC 5, 65, and 92 follow common synth/glide conventions;
  // the remaining assignments below are project-specific).
  GlideRate             = 5,   // 0-127 normalized glide rate.
  GlideSwitch           = 65,  // 0-63 off; 64-127 on.
  GlideTypeControl      = 92,  // 0-63 LCR; 64-127 LCT.
  Volume                = 7,   // 0-127 master volume.
  PolyMode              = 90,  // Reserved: 0 Mono; 1 Poly8; 2 Multi8. Not handled by CC input.

  // Sequencer controls (project-specific, primarily used on channel 16).
  SequencerStepSkip     = 109, // 0-63 keep step; 64-127 clear and advance.
  SequencerTrackVolume  = 110, // 0-127 track volume.
  SequencerTempo        = 111, // 0-127 maps to MIN_BPM-MAX_BPM.
  SequencerTrackSelect  = 114, // 0-(TRACK_COUNT-1) selects a track.
  SequencerStepSelect   = 115, // 0-(STEP_COUNT-1) selects a step.
  SequencerNote         = 116, // MIDI note number.
  SequencerVelocity     = 117, // 0-127 step velocity.
  SequencerRecord       = 118, // 0-63 off; 64-127 on.
  DumpPatches           = 119, // Utility: any value dumps patches over serial output.
  SequencerPlayStop     = 120, // 0-63 stop; 64-127 play.
  SequencerTrackMute    = 121, // Bits 0-(TRACK_COUNT-1) select muted tracks.

  // Oscillator settings (project-specific).
  OscMix                = 15,  // 0-127 Oscillator 1 to Oscillator 2 mix.
  NoiseMix              = 16,  // 0-127 oscillator to noise mix.
  Detune                = 17,  // 0-127; 64 center; cubic bipolar +/-1 octave.
  Osc1Shape             = 70,  // 0-127 sine, triangle, sawtooth, square, pulse.
  Osc2Shape             = 71,  // 0-127 sine, triangle, sawtooth, square, pulse.
  PulseWidth            = 72,  // 0-127 oscillator pulse width.

  // Filter settings (project-specific).
  FilterCutoff          = 19,  // 0-127; approximately 0-10000 Hz.
  FilterResonance       = 21,  // 0-127 resonance level.
  FilterEnvAmount       = 22,  // 0-127; cubic bipolar +/-5 octaves.
  FilterEnvAttack       = 23,  // 0-127; 1-3001 ms.
  FilterEnvDecay        = 24,  // 0-127; 1-3001 ms; coupled with Release.
  FilterEnvSustain      = 25,  // 0-127 sustain level.
  FilterEnvRelease      = 26,  // 0-127; 1-3001 ms.

  // Amplifier envelope settings (project-specific).
  AmpEnvAttack          = 28,  // 0-127; 1-3001 ms.
  AmpEnvDecay           = 29,  // 0-127; 1-3001 ms; coupled with Release.
  AmpEnvSustain         = 30,  // 0-127 sustain level.
  AmpEnvRelease         = 31,  // 0-127; 1-3001 ms.

  // Pitch envelope settings (project-specific).
  PitchEnvAmount        = 32,  // 0-127; bipolar pitch envelope amount.
  PitchEnvAttack        = 33,  // 0-127; 1-3001 ms.
  PitchEnvDecay         = 34,  // 0-127; 1-3001 ms.
  PitchEnvSustain       = 35,  // 0-127 sustain level.
  PitchEnvRelease       = 36,  // 0-127; 1-3001 ms.

  // LFO settings (project-specific).
  LfoMode               = 75,  // Reserved: 0 Free; 1 Up; 2 Down. Not handled by CC input.
  LfoShape              = 76,  // 0-127; scaled to sine, triangle, or pulse.
  LfoFrequency          = 3,   // 0-127 cubic curve; 0-100 Hz.
  LfoCutoffAmount       = 12,  // 0-127 cutoff modulation amount.
  LfoPitchAmount        = 13,  // 0-127 cubic pitch modulation amount.
  LfoResonanceAmount    = 14,  // 0-127 resonance modulation amount.
  LfoKeyTrigger         = 82,  // Reserved: 0-63 off; 64-127 on. Not handled by CC input.
  LfoMidiSynchDivision  = 86,  // 0-127 maps to MIDI note divisions.
  LfoMidiSynch          = 87,  // 0-63 off; 64-127 on.
  LfoOsc2Modulation     = 112  // Received: 0-63 off; 64-127 on. Voice setter is not implemented.
};

const MidiControlMessage PatchSettingsCC[NUM_PATCH_SETTINGS] = {
  MidiControlMessage::OscMix,
  MidiControlMessage::NoiseMix,
  MidiControlMessage::Detune,
  MidiControlMessage::FilterCutoff,
  MidiControlMessage::FilterResonance,
  MidiControlMessage::FilterEnvAmount,
  MidiControlMessage::FilterEnvAttack,
  MidiControlMessage::FilterEnvDecay,
  MidiControlMessage::FilterEnvSustain,
  MidiControlMessage::FilterEnvRelease,
  MidiControlMessage::AmpEnvAttack,
  MidiControlMessage::AmpEnvDecay,
  MidiControlMessage::AmpEnvSustain,
  MidiControlMessage::AmpEnvRelease,
  MidiControlMessage::PitchEnvAmount,
  MidiControlMessage::PitchEnvAttack,
  MidiControlMessage::PitchEnvDecay,
  MidiControlMessage::PitchEnvSustain,
  MidiControlMessage::PitchEnvRelease,
  MidiControlMessage::Osc1Shape,
  MidiControlMessage::Osc2Shape,
  MidiControlMessage::PulseWidth,
  MidiControlMessage::LfoMode,
  MidiControlMessage::LfoShape,
  MidiControlMessage::LfoFrequency,
  MidiControlMessage::LfoCutoffAmount,
  MidiControlMessage::LfoPitchAmount,
  MidiControlMessage::LfoResonanceAmount,
  MidiControlMessage::LfoKeyTrigger,
  MidiControlMessage::LfoMidiSynchDivision,
  MidiControlMessage::LfoMidiSynch,
  MidiControlMessage::LfoOsc2Modulation
};

const char* PatchSettingsT[NUM_PATCH_SETTINGS] = {
  "OscMix (0-127 Osc1-Osc2)",
  "NoiseMix (0-127 Osc-Noise)",
  "Detune (0-127 / 64 center +/- 1 octave)",
  "FilterCutoff (0-127 / 0-10000 Hz)",
  "FilterResonance (0-127 level)",
  "FilterEnvAmount (0-127 / +/- 5 octave)",
  "FilterEnvAttack (0-127 / 1-3000 ms)",
  "FilterEnvDecay (0-127 / 1-3000 ms)",
  "FilterEnvSustain (0-127 level)",
  "FilterEnvRelease (0-127 / 1-3000 ms)",
  "AmpEnvAttack (0-127 / 1-3000 ms)",
  "AmpEnvDecay (0-127 / 1-3000 ms)",
  "AmpEnvSustain (0-127 / level)",
  "AmpEnvRelease (0-127 / 1-3000 ms)",
  "PitchEnvAmount (0-127 / bipolar)",
  "PitchEnvAttack (0-127 / 1-3000 ms)",
  "PitchEnvDecay (0-127 / 1-3000 ms)",
  "PitchEnvSustain (0-127 level)",
  "PitchEnvRelease (0-127 / 1-3000 ms)",
  "Osc1Shape (0-25 / Sine, 25-50 / Triangle, 50-75 / Sawtooth, 75-100 / Square, 100-127 Pulse)",
  "Osc2Shape (0-25 / Sine, 25-50 / Triangle, 50-75 / Sawtooth, 75-100 / Square, 100-127 Pulse)",
  "PulseWidth (0-127 / pulse width)",
  "LfoMode (0 / Free, 1 / Up, 2 / Down)",
  "LfoShape (0-25 / Sine, 25-50 / Triangle, 50-75 / Sawtooth, 75-100 / Square, 100-127 / Pulse)",
  "LfoFrequency (0-127 / 0-100 Hz)",
  "LfoCutoffAmount (0-127 / cutoff modulation)",
  "LfoPitchAmount (0-127 / pitch modulation)",
  "LfoResonanceAmount (0-127 / resonance modulation)",
  "LfoKeyTrigger (0-63 / Off, 64-127 / On)",
  "LfoMidiSynchDivision (0-127 / MIDI note division)",
  "LfoMidiSynch (0-63 / Off, 64-127 / On)",
  "LfoOsc2Modulation (0-63 / Off, 64-127 / On)"
};

enum PolyModes : uint8_t {
  Mono          = 0,
  Poly8         = 1,
  Multi8        = 2
};

enum LfoModes : uint8_t {
  Free          = 0,
  Up            = 1,
  Down          = 2
};

enum GlideType : uint8_t {
  LinearConstantRate  = 0, // LCR: duration scales with pitch interval.
  LinearConstantTime  = 1  // LCT: duration is fixed for every interval.
};

struct PatchSetting {
  uint8_t control = 0;
  uint8_t value = 0;
};

struct Patch {
  const char* name;
  PatchSetting settings[NUM_PATCH_SETTINGS];    
};

float getPulsePerMidiDivision(uint8_t value) {
  switch (value) {
    case 20: return 1.5;  break; // 1/64 Note
    case 19: return 1;    break; //	1/32 Note Triplet
    case 18: return 3;    break; //	1/32 Note
    case 17: return 2;    break; //	1/16 Note Triplet
    case 16: return 6;    break; //	1/16 Note
    case 15: return 4;    break; //	1/8 Note Triplet
    case 14: return 9;    break; //	Dotted 1/16 Note
    case 13: return 12;   break; //	1/8 Note
    case 12: return 8;    break; //1/4 Note Triplet
    case 11: return 18;   break; //	Dotted 1/8 Note
    case 10: return 24;   break; //	1/4 Note
    case 9:  return 16;   break; //	1/2 Note Triplet
    case 8:  return 36;   break; //	Dotted 1/4 Note
    case 7:  return 48;   break; //	1/2 Note
    case 6:  return 32;   break; //	Whole Note Triplet
    case 5:  return 60;   break; //	Dotted 1/2 Note
    case 4:  return 96;   break; //	Whole Note
    case 3:  return 144;  break; //	Whole Note + Half Note
    case 2:  return 192;  break; // 2 Whole Notes
    case 1:  return 288;  break; // 3 Whole Notes
    case 0:  return 384;  break; // 4 Whole Notes
    default: return 24;
  }
}

struct Globals {
  uint8_t channel = 1;
};

static Globals global;
