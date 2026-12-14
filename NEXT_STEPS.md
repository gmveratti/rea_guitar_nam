# VTTRIG — Next Steps & Pending Validation

## 1. Honest Validation Matrix (End of Phase III)

| Area | Automated Verification | Real Hardware / Human Status |
|---|---|---|
| Native Windows Build (`builds/VTTRIG.exe`, `/MT`) | Passed (MSVC 19.44 + Ninja + JUCE 9.0.7) | Previous Phase II validated by user with real guitar (ASIO/WASAPI); Phase III Pass 2 ready for user playtest |
| Structural Studio UI (`VttrigStudioView` + `VttrigGearArtwork`) | Passed — 5 real PNG screenshots captured from `VTTRIG.exe` and visually audited across 2 passes | Ready for user usability review |
| DSP Pedal Library (15 pedals) & Gain Staging | Passed (`vttrig_dsp_tests`, `vttrig_gear_catalog_tests`, `DspTests`, 64 lab WAVs, 0 digital clips) | **Pending human listening** on `dsp-lab/candidate-renders/nam-chains/*.wav` |
| Full-Rig RT Benchmarks (`TONE3000Processor`, 4 rigs × 64/128/256) | Passed (`BENCHMARKS.md` — Mean 21.6%–43.9% RT CPU on 15W i5-1035G1, 0 smp PDC @ 48 kHz, 31 MB RAM) | Automated measurement on host CPU |
| REAPER Offline Render Pipeline | Passed (bit-accurate dry & `ReaComp` renders) | **Blocked on user GUI capture** of `.RfxChain` chunks for Guitar Rig 6 components (`Skreamer`, `Cat`, `Big Fuzz`, `Chorus`, `Comp`, `Gate`) |
| Linux Build (JACK / PipeWire / ALSA) | CMake targets & CI workflow prepared | **Pending Linux host / GitHub Actions runner** (current host is Windows 11) |

## 2. Immediate Next Engineering Priorities (Phase IV)

1. **Human Listening & Guitar Rig 6 `.RfxChain` Capture:**
   - Listen to `dsp-lab/candidate-renders/nam-chains/*.wav` (`VTTDRIVE`, `VTTDISTORTION`, `VTTFUZZ`, `VTTCOMP`, `VTTCHORUS` into real NAM A1 & A2).
   - Optionally save isolated Guitar Rig 6 `.RfxChain` files under `dsp-lab/reaper/chains/` to unlock automated GR6 vs VTTRIG batch null/spectral comparisons via `dsp-lab/scripts/reaper_batch_render.py`.
2. **Polyphase Anti-Imaging Upsampling for `VTTDISTORTION` / `VTTDRIVE` / `VTTFUZZ`:**
   - Replace linear 4x upsampling with a 2-stage polyphase halfband FIR upsampler + decimator to eliminate the 43 kHz pre-clipper image on 5 kHz+ sines (`VTTDISTORTION` 5 kHz aliasing `-13.91 dB` -> target `< -50 dB`).
3. **`VTTFUZZ` Tone-Stack Center Makeup:**
   - Add gentle center-notch makeup compensation (~+4–5 dB around Tone 50%) to tame the measured 13.2 dB RMS swing across Tone 20%–85% while keeping the signature Big Muff mid-scoop.
4. **Linux Build & Validation:**
   - Trigger GitHub Actions Linux build or test on a Fedora/Ubuntu PipeWire/JACK host.
5. **Preset & Expanded Pedal Catalog:**
   - Add factory studio rigs (Clean Twin, Classic JCM800 + Green Drive, High-Gain 5150 + Gate + Delay) and expand next-wave effects from the 116-component Guitar Rig research backlog.
