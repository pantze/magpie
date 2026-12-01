# Magpie

Teensy 4.1 polyphonic synthesizer with a four-track, 16-step internal sequencer.

## Audio path

Each `Voice` builds its graph from Teensy Audio Library `AudioConnection`s.
The diagram shows the per-voice signal and modulation paths, followed by the
shared output routing:

```mermaid
flowchart LR
  subgraph Voice["Per voice (repeated four times)"]
    note["Note pitch DC"] -->|"input 0"| osc1Freq["Oscillator 1 frequency mixer"]
    tune1["Oscillator 1 tune DC"] -->|"input 1"| osc1Freq
    pitchEnv["Pitch envelope"] -->|"input 2"| osc1Freq
    pitchLfo["Pitch LFO"] -->|"input 3"| osc1Freq
    osc1Freq -->|"frequency"| osc1["Oscillator 1"]

    note -->|"input 0"| osc2Freq["Oscillator 2 frequency mixer"]
    tune2["Oscillator 2 tune DC"] -->|"input 1"| osc2Freq
    pitchEnv -->|"input 2"| osc2Freq
    pitchLfo -->|"input 3"| osc2Freq
    osc2Freq -->|"frequency"| osc2["Oscillator 2"]
    pulse["Pulse width DC"] -->|"input 1"| osc1
    pulse -->|"input 1"| osc2

    osc1 -->|"input 0"| oscMix["Oscillator / noise mixer"]
    osc2 -->|"input 1"| oscMix
    noise["Pink noise"] -->|"input 3"| oscMix

    filterEnvSrc["Filter envelope DC"] --> filterEnv["Filter envelope"]
    filterEnv -->|"input 0"| cutoffMix["Filter frequency mixer"]
    cutoff["Base filter cutoff DC"] -->|"input 1"| cutoffMix
    cutoffLfo["Cutoff LFO"] -->|"input 2"| cutoffMix

    oscMix -->|"audio, input 0"| filter["Ladder filter"]
    cutoffMix -->|"cutoff, input 1"| filter
    resonanceLfo["Resonance LFO"] -->|"resonance, input 2"| filter

    filter --> ampEnv["Amp envelope"]
    ampEnv --> velocity["Velocity gain"]
    velocity --> voiceOut["Voice output"]

  end

  voiceOut -->|"four voice outputs"| voiceMixer["Voice mixer"]
  voiceMixer -->|"input 0"| outputMixer["Output mixer"]
  unused["Voice group 2 (no voice connections)"] -->|"input 1"| outputMixer
  outputMixer --> i2s["I2S audio output (left and right)"]
```

The frequency mixers combine note pitch with tuning, pitch-envelope, and
pitch-LFO signals. The filter frequency mixer combines the base cutoff,
filter-envelope, and cutoff-LFO signals. The resonance LFO feeds the filter's
resonance input directly. CCs control the LFO waveform, frequency, and
modulation depths; the graph itself is wired during `Voice` construction and
is not rebuilt when those settings change. Only `voiceMixer` is currently fed
by the four voices; the `Voice group 2` input is connected to the output mixer
but has no voice connections.

## MIDI

The synth receives MIDI from both the DIN input (`Serial1`) and USB MIDI. MIDI
output is currently sent over USB MIDI only. The sequencer plays its notes
internally; it does not transmit note events.

The synth starts in four-voice multi mode on channels 1–4. Incoming note,
program-change, and synth control-change messages are acted on only for active
synth channels. Channel 16 is reserved for sequencer editing and feedback.

### Incoming channel messages

| Message | Behavior |
| --- | --- |
| Note On | Plays notes 6–107 on active channels. |
| Note Off | Releases matching notes on active channels. |
| Program Change | Loads one of 16 patches (programs 0–15) for that channel. |
| Pitch Bend | Received on active channels, but currently has no effect. |
| Control Change | See the supported CC table below. |

### Supported Control Change messages

Unless noted otherwise, CC input values are 0–127. Normalized values below are
the input divided by 127. These controls affect the selected channel's voice;
Volume controls the audio output.

| CC | Control | Mapping / behavior |
| ---: | --- | --- |
| 3 | LFO frequency | Cubic curve, 0–100 Hz. |
| 5 | Glide time | 1–10,001 ms; LCR uses this duration for a 127-semitone interval and scales proportionally, LCT uses it for every interval. |
| 7 | Volume | Normalized audio output level. |
| 12 | LFO cutoff amount | Normalized value × 2. |
| 13 | LFO pitch amount | Cubic curve, 0–1. |
| 14 | LFO resonance amount | Normalized value. |
| 15 | Oscillator mix | Normalized value. |
| 16 | Noise mix | Normalized value. |
| 17 | Detune | Cubic curve centered at CC 64. |
| 19 | Filter cutoff | Squared normalized value. |
| 21 | Filter resonance | Normalized value × 2. |
| 22 | Filter envelope amount | Cubic curve centered at CC 64. |
| 23, 24, 26 | Filter envelope attack, decay, release | `1 + 3000 × normalized²` ms. |
| 25 | Filter envelope sustain | Normalized value. |
| 28, 29, 31 | Amp envelope attack, decay, release | `1 + 3000 × normalized²` ms. |
| 30 | Amp envelope sustain | Normalized value. |
| 32 | Pitch envelope amount | Linear mapping from -1 to 1. |
| 33, 34, 36 | Pitch envelope attack, decay, release | `1 + 3000 × normalized²` ms. |
| 35 | Pitch envelope sustain | Normalized value. |
| 65 | Glide switch | Values 0–63 off; 64–127 on. |
| 70, 71 | Oscillator 1/2 waveform | Scaled to waveform 0–4: sine, triangle, sawtooth, square, pulse. |
| 72 | Pulse width | Normalized value. |
| 75 | LFO mode | 0–42: free-running waveform selected by CC 76; 43–84: repeating rising ramp; 85–127: repeating falling ramp. |
| 76 | LFO waveform | Scaled to 0–2: sine, triangle, pulse. Used in Free mode. |
| 82 | LFO key trigger | 0–63 leaves the phase running; 64–127 resets it on each Note On. |
| 86 | LFO MIDI-sync division | Scaled to 0–20. |
| 87 | LFO MIDI sync | Values 0–63 off; 64–127 on. |
| 90 | Poly mode | `0` selects Mono, `1` selects Poly8, and `2` selects Multi8. Active voices are released when the mode changes. |
| 92 | Glide type | 0–63 selects Linear Constant Rate (longer intervals glide longer); 64–127 selects Linear Constant Time (all intervals take the same time). Defaults to LCT. |
| 112 | LFO-to-oscillator-2 modulation | Received, but the voice setter is currently unimplemented. |
| 119 | Dump patches | Prints patch data to the serial console; it is not a MIDI dump. |

### Using glide

Send these CCs on the MIDI channel whose notes should glide:

1. Set CC 65 to 64–127 to enable glide.
2. Set CC 5 to choose the glide time: 0 is about 1 ms; 127 is about 10 seconds.
3. Optionally set CC 92 to choose the type: 0–63 is Linear Constant Rate
   (larger pitch intervals take longer); 64–127 is Linear Constant Time
   (every interval takes the same time). The default is LCT.
4. Play successive notes on that channel. The first note starts immediately;
   later notes glide from the previous note.

Glide allows only one active voice on the channel. Enabling it on a polyphonic
channel therefore makes that channel monophonic; release any currently held
notes before enabling it.

### Sequencer editing (channel 16)

Send these control changes over USB MIDI or DIN MIDI. Track and step values are
zero-based; track 0 maps to synth channel 1, through track 3 on channel 4.

| CC | Function | Values / behavior |
| ---: | --- | --- |
| 109 | Insert rest / advance | In record mode, 64–127 clears the selected step and advances; 0–63 does nothing. |
| 110 | Set selected track volume | Normalized track output level, 0–127. |
| 111 | Sequencer tempo | Channel 16 only. Maps CC 0–127 linearly to 40–240 BPM. |
| 114 | Select track | 0–3. |
| 115 | Select step | 0–15. |
| 116 | Set note | 0 clears the step; 1–127 sets its MIDI note. |
| 117 | Set velocity | 0–127 for the selected step; velocity 0 silences that step. |
| 118 | Record mode | 0–63 off; 64–127 on. |
| 120 | Play/stop | 0–63 stops and releases the sequencer; 64–127 resumes playback. |
| 121 | Track mute mask | Bitmask of muted tracks: bit 0 mutes track 1, bit 1 track 2, bit 2 track 3, and bit 3 track 4. Value 0 unmutes all tracks. |

In record mode, a Note On on any MIDI channel writes its note and velocity to
the selected track's selected step, then advances the selection. Notes on
active synth channels are also played live for audition. Note Off messages are
ignored, so recorded notes have the sequencer's fixed one-step gate length.
CC 109 clears the selected step and advances to enter a rest.
Recorded steps are reported back over USB MIDI as CCs 114 (track), 115 (written
step), 116 (note), and 117 (velocity), all on channel 16. A final CC 115 reports
the next selected step.
Pattern persistence is not stored on the device; a Pure Data patch can restore
its pattern by sending the step-selection, note, and velocity CCs.

### MIDI transport and clock

| Message | Behavior |
| --- | --- |
| Start | Restarts the internal sequencer at step 1. |
| Continue | Resumes the sequencer. |
| Stop | Stops the sequencer and releases its notes. |
| Clock | Updates the LFO MIDI-sync timing when received. It does not clock the sequencer. |

The sequencer runs from its internal clock, initially at 120 BPM. CC 111 on
channel 16 changes its tempo from 40 to 240 BPM. The current step interval is
not rescheduled; the new tempo applies to the interval after the next step
boundary. Incoming MIDI Clock messages do not clock the sequencer. Its four
tracks advance together every sixteenth note.

### USB MIDI output

| Message | Behavior |
| --- | --- |
| Control Change 113, channel 16 | Reports the active sequencer step as a zero-based value, 0–15. Sent at startup and when the step changes. |
| Control Changes 114–117, channel 16 | After a Note On is recorded, report the track (114), written step (115), note (116), and velocity (117). They are sent in that order, followed by a second CC 115 containing the next selected step. |
| Control Change messages | Patch settings are sent when a patch is loaded, on that patch's channel. |

In Pure Data, receive the step indicator with `ctlin 113 16`; add 1 to display
steps numbered 1–16. CC 113 is the playhead; CCs 114–117 are edit commands on
input and recorded-step feedback on output.

The USB MIDI SysEx callback is registered but currently ignores messages.
Patch-bank SysEx helpers exist, but no current MIDI command invokes them.
