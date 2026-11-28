# Magpie

Teensy 4.1 polyphonic synthesizer with a four-track, 16-step internal sequencer.

## MIDI

The synth receives MIDI from both the DIN input (`Serial1`) and USB MIDI. MIDI
output is currently sent over USB MIDI only. The sequencer plays its notes
internally; it does not transmit note events.

The synth starts in four-voice multi mode on channels 1–4. Incoming note,
program-change, and control-change messages are acted on only for active synth
channels.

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
| 5 | Glide rate | Normalized value. |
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
| 76 | LFO waveform | Scaled to 0–2: sine, triangle, pulse. |
| 86 | LFO MIDI-sync division | Scaled to 0–20. |
| 87 | LFO MIDI sync | Values 0–63 off; 64–127 on. |
| 92 | Glide type | Received, but the voice setter is currently unimplemented. |
| 112 | LFO-to-oscillator-2 modulation | Received, but the voice setter is currently unimplemented. |
| 119 | Dump patches | Prints patch data to the serial console; it is not a MIDI dump. |

CC 75 (LFO mode), CC 82 (LFO key trigger), and CC 90 (poly mode) are defined
in the source but currently have no control-change behavior.

### MIDI transport and clock

| Message | Behavior |
| --- | --- |
| Start | Restarts the internal sequencer at step 1. |
| Continue | Resumes the sequencer. |
| Stop | Stops the sequencer and releases its notes. |
| Clock | Updates the LFO MIDI-sync timing when received. It does not clock the sequencer. |

The sequencer runs from its internal 120 BPM clock, independent of incoming MIDI
Clock messages. Its four tracks advance together every sixteenth note.

### USB MIDI output

| Message | Behavior |
| --- | --- |
| Control Change 113, channel 16 | Reports the active sequencer step as a zero-based value, 0–15. Sent at startup and when the step changes. |
| Control Change messages | Patch settings are sent when a patch is loaded, on that patch's channel. |
| Control Change 0, value 0 | An extra empty patch slot is currently emitted when a patch loads. |

In Pure Data, receive the step indicator with `ctlin 113 16`; add 1 to display
steps numbered 1–16. Channel 16 is reserved for sequencer position feedback in
the default configuration.

The USB MIDI SysEx callback is registered but currently ignores messages.
Patch-bank SysEx helpers exist, but no current MIDI command invokes them.
