# VTTRIG Pedal Research & Guitar Rig 6 Behavioral Reference Matrix

> **Purpose:** Catalog the local Native Instruments Guitar Rig 6 installation as a clean-room behavioral benchmark, define the objective measurement methodology per effect family, and track DSP maturity across all VTTRIG modules.
> **Companion Lab Guide:** [DSP_LAB.md](DSP_LAB.md)

---

## 1. Local Guitar Rig 6 Inventory (Verified)

- **Version:** Guitar Rig 6.0.4 (R107) x64
- **Plugin Binary (VST2):** `C:\Program Files\Steinberg\VstPlugins\Native Instruments\Guitar Rig 6.dll` (no VST3 installed)
- **Factory Content:** `C:\Program Files\Common Files\Native Instruments\Guitar Rig 6\` — **116 components**, **1,025 rack presets (`.ngrr`)**, **157 component presets**

### Categorized Component Inventory (116 Components)

| Category | Guitar Rig 6 Components Available Locally |
|---|---|
| **Overdrive / Distortion / Fuzz / Boost** | `Skreamer`, `Cat`, `Distortion`, `Demon`, `Dirt`, `Big Fuzz`, `Fuzz`, `MeZone`, `Mulholland Drive`, `Sledgehammer`, `TransAmp`, `Gain Booster`, `Treble Booster`, `Bite` |
| **Dynamics & Gate** | `Noise Gate`, `Noise Reduction`, `Gater`, `Stomp Compressor`, `Fast Comp`, `Tube Compressor`, `Solid Buscomp`, `Solid Dynamics`, `VC 2A`, `VC 76`, `VC 160`, `Limiter`, `Transient Master`, `Volume Pedal`, `Input Level` |
| **EQ & Filters / Wah** | `Cry Wah`, `Real Wah`, `Wahwah`, `Talk Wah`, `AutoFilter`, `Pro-Filter`, `Peak Filter`, `Formant Filter`, `EQ Graphic`, `EQ Parametric`, `EQ Shelving`, `Custom EQ`, `Solid EQ`, `Filterbank` |
| **Modulation** | `Choral`, `Ensemble`, `Flanger`, `Flair`, `Electric Lady`, `Phaser Nine`, `Phasis`, `Stoned Phaser`, `Tremolo`, `Rotator`, `Ring Modulator`, `Ringmod`, `Stereo Tune`, `Freak` |
| **Delay & Time-Based** | `Tape Echo`, `Delay Man`, `Twin Delay`, `Quad Delay`, `PsycheDelay`, `Traktor Delay`, `Grain Delay`, `Reverse Grain` |
| **Reverb** | `Raum`, `Spring Reverb`, `Studio Reverb`, `Vintage Verb`, `Twang Reverb`, `IceVerb`, `Octaverb`, `RC 24`, `RC 48`, `Reflektor`, `Little Reflektor`, `Traktor Reverb` |
| **Pitch & Synth / Glitch** | `Pitch Pedal`, `Oktaver`, `Harmonic Synthesizer`, `Transpose Stretch`, `Resochord`, `Beat Slicer`, `Beatmasher`, `Digital LoFi` |
| **Amps (Reference Only — VTTRIG uses NAM A2)** | `AC Box`, `Bass Invader`, `Bass Pro`, `Chicago`, `Citrus`, `Cool Plex`, `Fire Breather`, `Gratifier`, `High White`, `Hot Plex`, `Hot Solo`, `Jazz Amp`, `Jump`, `Lead 800`, `Plex`, `Rammfire`, `Tweed Delight`, `Tweedman`, `Ultrasonic`, `Van 51` |
| **Cabinets (Reference Only — VTTRIG uses TONE3000 IRs)** | `Cabinets  Mics`, `Control Room`, `Control Room Pro`, `Matched Cabinet`, `Matched Cabinet Pro` |
| **Modifiers / Routing** | `Analog Sequencer`, `Container`, `Envelope`, `Global FX`, `LFO`, `Step Sequencer` |

---

## 2. Behavioral Measurement Methodology

Every VTTRIG pedal must pass **four objective + perceptual gates** before moving to `Production` maturity:

1. **Static & Nonlinear Transfer Characterization (`sine_*`, `amp_steps_*`, `multitone_*`):**
   - Measure RMS/Peak/Crest Factor, DC offset (< `1e-4`), THD (%), Even vs. Odd harmonic ratio (H2/H4/H6 vs. H3/H5/H7), and aliasing / non-harmonic spur ratio (target `< -70 dBc` on 5 kHz @ -6 dBFS for nonlinear pedals via oversampling/ADAA).
2. **Frequency & Impulse Response (`impulse_0dbfs`, `sweep_log_*`, `noise_pink_*`):**
   - Verify EQ/tone-stack curve, low-cut/high-cut roll-offs, wah sweep Q/resonance, latency lag (samples & ms), and bypass null depth (target `< -120 dB` when bypassed).
3. **Time-Domain & Dynamic Envelope (`amp_steps_*`, `guitar_plucks_bursts`, `silence_2s`):**
   - Verify gate hysteresis/chatter immunity, compressor attack/release & gain-reduction accuracy, delay repeat damping/feedback ceiling, reverb RT60 decay density, and zero self-oscillation / denormal spikes on digital silence.
4. **Loudness-Matched A/B Listening (`guitar-di/` + `analyze_audio.py`):**
   - Match RMS within ±0.1 dB against the paired Guitar Rig 6 reference `.RfxChain` on clean, crunch, high-gain, and ambient DI passages. Verify musical feel, pick-transient preservation, and RT-safety (0 xruns at 48 kHz / 64–256 samples).

---

## 3. VTTRIG Effects Initial Maturity Table

**Maturity Scale:**
- `L0 — Planned`: Spec only, no DSP implementation yet.
- `L1 — Prototype`: Compiles and processes audio; unit/CTest sanity only; unmeasured against reference.
- `L2 — Lab-Measured`: Offline stimuli measured via `dsp-lab/scripts/analyze_audio.py`; known deltas documented.
- `L3 — A/B Tuned`: Loudness-matched A/B tuned against Guitar Rig 6 / hardware reference; aliasing & RT-safety verified.
- `L4 — Production`: Approved on real guitar DI + physical audio interface (48 kHz, 64/128/256 buf, 0 xruns) with final UI contract.

| VTTRIG Module | DSP Header / Engine | Primary GR6 Behavioral Reference(s) | Key Lab Stimuli | Current Maturity | Immediate Research / Lab Priorities |
|---|---|---|---|---|---|
| **VTTGATE** | `vtt_gate.hpp` | `Noise Gate`, `Gater` | `amp_steps`, `guitar_plucks`, `silence_2s` | `L1 — Prototype` | Measure open/close hysteresis, chatter on palm-muted chugs, attack click suppression |
| **VTTCOMP** | `vtt_compressor.hpp` (ButterComp2) | `Stomp Compressor`, `VC 2A`, `VC 76` | `amp_steps`, `guitar_plucks`, `sine_440hz` | `L1 — Prototype` | Plot input/output transfer curve (-36 to -3 dBFS), verify transient preservation & GR meter accuracy |
| **VTTSUSTAIN** | `vtt_sustain.hpp` (Pressure5 mu) | `Stomp Compressor`, `Tube Compressor` | `amp_steps`, `guitar_plucks`, `silence_2s` | `L1 — Prototype` | Measure sustain extension vs. noise-floor lift, soft peak ceiling THD |
| **VTTBOOST** | `vtt_boost.hpp` | `Gain Booster`, `Treble Booster` | `sweep_log`, `sine_1000hz`, `multitone` | `L1 — Prototype` | Verify clean headroom, treble-shelf / mid-push curve, unity bypass null |
| **VTTDRIVE** | `vtt_drive.hpp` (+ NAM A2 drive) | `Skreamer`, `Mulholland Drive` | `sine_440hz_-6dbfs`, `sine_5000hz_-6dbfs`, `sweep_log` | `L1 — Prototype` | Measure mid-hump (~720 Hz), soft-clipping H2/H3 ratio, 5 kHz aliasing floor |
| **VTTDIST** | `vtt_distortion.hpp` | `Distortion`, `Cat`, `Demon` | `sine_440hz_-6dbfs`, `sine_5000hz_-6dbfs`, `multitone` | `L1 — Prototype` | Measure hard-clipping odd-harmonic dominance, tone filter slope, oversampling/ADAA aliasing |
| **VTTFUZZ** | `vtt_fuzz.hpp` | `Big Fuzz`, `Fuzz` | `sine_100hz_-6dbfs`, `sine_440hz_-6dbfs`, `guitar_plucks` | `L1 — Prototype` | Characterize asymmetric bias/sag, octave/even harmonics, low-end bloom vs. mud |
| **VTTWAH** | `vtt_wah.hpp` | `Cry Wah`, `Real Wah`, `Wahwah` | `noise_pink`, `sweep_log`, `guitar_plucks` | `L1 — Prototype` | Map bandpass center freq (350 Hz–2.2 kHz), Q resonance, inductor saturation feel |
| **VTTEQ** | `vtt_eq.hpp` | `EQ Graphic`, `EQ Parametric`, `Solid EQ` | `impulse_0dbfs`, `noise_white`, `sweep_log` | `L1 — Prototype` | Verify exact band center frequencies, Q accuracy, ±dB gain calibration, zero-boost null |
| **VTTCHORUS** | `vtt_chorus.hpp` (DaisySP mono) | `Choral`, `Ensemble` | `sine_1000hz_-18dbfs`, `guitar_plucks`, `noise_pink` | `L1 — Prototype` | Measure LFO rate/depth pitch excursion, comb-filter notch spacing, future stereo width |
| **VTTFLANGER** | `vtt_flanger.hpp` | `Flanger`, `Flair`, `Electric Lady` | `noise_white`, `guitar_plucks`, `impulse_0dbfs` | `L1 — Prototype` | Measure through-zero / short-delay comb sweep (0.5–10 ms), feedback stability ceiling |
| **VTTPHASER** | `vtt_phaser.hpp` | `Phaser Nine`, `Stoned Phaser`, `Phasis` | `noise_white`, `guitar_plucks` | `L1 — Prototype` | Verify 4/6-stage allpass notch depth & sweep range, feedback resonance stability |
| **VTTTREMOLO** | `vtt_tremolo.hpp` | `Tremolo` | `sine_1000hz_-18dbfs`, `guitar_plucks` | `L1 — Prototype` | Measure AM depth, waveform symmetry (sine/triangle/bias), click-free rate modulation |
| **VTTDELAY** | `vtt_delay.hpp` (Classic mono) | `Tape Echo`, `Delay Man`, `Twin Delay` | `impulse_0dbfs`, `guitar_plucks`, `silence_2s` | `L1 — Prototype` | Verify exact sample delay (40–1200 ms), feedback high-cut damping, interpolation click-freeness |
| **VTTREVERB** | `vtt_reverb.hpp` (Room mono) | `Raum`, `Studio Reverb`, `Spring Reverb` | `impulse_0dbfs`, `guitar_plucks`, `silence_2s` | `L1 — Prototype` | Measure actual RT60 from impulse decay, modal density / metallic ringing, future CloudSeed/stereo |
| **VTTAMP** | `NeuralAmpModelerCore` (`.nam` A2) | `Lead 800`, `Twin/Tweed`, `Van 51` *(sanity ref only)* | `sine_440hz`, `amp_steps`, `guitar_plucks` | `L1 — Prototype` | Calibrate input dBu-to-dBFS gain staging against TONE3000 A2-Lite/A2-Full captures |
| **VTTCAB** | Native IR Convolver (`.wav`) | `Control Room Pro` *(sanity ref only)* | `impulse_0dbfs`, `sweep_log`, `noise_pink` | `L1 — Prototype` | Verify partition latency, exact IR magnitude match, 48 kHz resampling outside RT thread |

---

## 4. Next Lab Milestones

1. **Create First 5 Reference `.RfxChain` Presets in REAPER:** `gr6_skreamer_mid`, `gr6_big_fuzz_mid`, `gr6_stomp_comp_mid`, `gr6_tape_echo_350ms`, `gr6_raum_room`.
2. **Wire VTTRIG Offline CLI Render Runner:** Export candidate WAVs from `vttrig_dsp` for the same 16 stimuli into `dsp-lab/candidate-renders/` so every DSP PR automatically produces a loudness-matched Markdown + JSON report in `dsp-lab/measurements/`.
3. **Record Calibrated Guitar DI Set (`dsp-lab/guitar-di/`):** Clean Strat/Tele neck, humbucker crunch, palm-muted high-gain riff, and sustained ambient chords at 48 kHz / 24-bit mono.
