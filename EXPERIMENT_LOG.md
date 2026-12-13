# VTTRIG — Experiment Log (Phase III)

## 1. REAPER & Guitar Rig 6 Offline Automation Validation

- **REAPER CLI (`reaper.exe -renderproject`) verified bit-accurately** without modifying user configuration:
  - Dry control (`dsp-lab/reaper/test_dry_guitar_plucks.rpp`) -> `dsp-lab/reference-renders/reaper_dry_guitar_plucks.wav`: `0` samples lag, `-160.00 dB` null depth, `1.00000` correlation.
  - Built-in VST2 (`ReaComp`, `dsp-lab/reaper/test_reacomp_sine1k.rpp`) -> `dsp-lab/reference-renders/reacomp_test_sine1k.wav`: `0` samples lag, `-160.00 dB` null depth.
- **Guitar Rig 6 VST2 (`Guitar Rig 6.dll`, ID `1315513426`) real experimental finding:**
  - Headless `-renderproject` without a user-saved `.RfxChain` binary state chunk hangs/exits without rendering WAV output because GR6 VST2 does not expose individual modules (`Skreamer`, `Cat`, `Big Fuzz`, `Chorus`, `Compressor`, `Noise Gate`) or per-pedal knobs as static VST2 parameters (only unassigned macro slots + opaque NI binary chunk).
  - **Actionable Workflow:** Save isolated `.RfxChain` files once from REAPER GUI under `dsp-lab/reaper/chains/`; `dsp-lab/scripts/reaper_batch_render.py --fx-chain <file>` then batch-renders all 16 stimuli offline.

## 2. Offline Candidate Renders & Quantitative Measurements (64 WAVs)

Built `builds/vttrig_lab_render.exe` (`dsp-lab/scripts/vttrig_lab_render.cpp`) linked with `vttrig_dsp` + `NeuralAmpModelerCore` (`NAM_ENABLE_A2_FAST`), rendering 64 48 kHz 24-bit WAV files in `dsp-lab/candidate-renders/`:

- **Isolated Pedals (`dsp-lab/candidate-renders/isolated/`, 35 WAVs):** `VTTDRIVE`, `VTTDISTORTION`, `VTTFUZZ` parameter sweeps + `VTTCOMP`, `VTTCHORUS`, `VTTGATE`, `VTTDELAY`, `VTTREVERB`.
- **Joint NAM Chains (`dsp-lab/candidate-renders/nam-chains/`, 11 WAVs ready for A/B listening):**
  - `di_guitar_plucks.wav`, `nam_a2_ampcab_direct.wav`, `nam_a2_ampcab_with_vttdrive.wav`, `nam_a2_ampcab_with_vttdist.wav`, `nam_a2_ampcab_with_vttfuzz.wav`, `nam_a2_ampcab_with_vttcomp.wav`, `nam_a2_ampcab_with_vttchorus_post.wav`, `nam_a2_amp_direct.wav`, `nam_a2_amp_with_vttdrive.wav`, `nam_a1_wavenet_direct.wav`, `nam_a1_wavenet_with_vttdrive.wav`.
  - **Zero digital clipping** across all 10 NAM chains (max peak `-1.14 dBFS`, DC offset <= `0.0012`).
- **Oversampling Audit (`dsp-lab/candidate-renders/os-audit/`, 18 WAVs, 5 kHz -6 dBFS sine):**
  - `VTTDRIVE` (Drive 90%): 1x `-18.67 dB` -> 2x `-26.73 dB` -> 4x **`-35.58 dB`** (`-16.91 dB` suppression).
  - `VTTFUZZ` (Fuzz 95%): 1x `-17.07 dB` -> 2x `-34.55 dB` -> 4x **`-50.38 dB`** (`-33.31 dB` suppression).
  - `VTTDISTORTION` (Gain 95%): 1x `-1.80 dB` -> 2x `-4.19 dB` -> 4x **`-13.71 dB`**.

## 3. Measurement-Driven DSP Refinement: `VTTDISTORTION` v1 -> v2

- **Diagnosis from Phase 3 measurements:**
  1. `VTTDISTORTION` v1 saturated too early (`g25` = `19.38%` THD vs `g95` = `20.22%` THD on 1 kHz -18 dBFS sine).
  2. Hard `std::clamp` slew limiter + 4th-order `18 kHz` AA filter left excess aliasing.
- **Refinement (`vttrig_dsp/include/vttrig_dsp/pedals/vtt_distortion.hpp`):**
  - Replaced hard `std::clamp` with smooth LM308 differential-pair slew limiter (`maxSlew * std::tanh(delta / maxSlew)`).
  - Upgraded decimation filter to 6th-order Butterworth at `0.35 * fs` (`Q = 0.5176, 0.7071, 1.9319`).
  - Reshaped gain taper to `1.2f + pow(g, 2.35f) * 65.0f`.
- **Verified v2 Measurements:**
  - 1 kHz -18 dBFS sine THD progression: `g25` = **`2.01%`** (clean crunch) -> `g60` = **`22.23%`** (RAT grind) -> `g95` = **`22.23%`** (full saturation), with 1 kHz aliasing floor improved to **`-66.53 dB`** (`g25`) / **`-58.69 dB`** (`g60`/`g95`).
  - Remaining 5 kHz `-13.91 dB` non-harmonic energy diagnosed as **upsampling linear-interpolation imaging** (`48 - 5 = 43 kHz` image intermodulating before the clipper) -> logged for Phase 4 polyphase/anti-imaging upsampler.

Full quantitative report: `dsp-lab/reports/phase3_experiments.md` and `dsp-lab/measurements/phase3_measurements.json`.
