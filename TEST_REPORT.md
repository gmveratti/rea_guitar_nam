# VTTRIG — Relatório Real de Testes (`TEST_REPORT.md`)

**Ambiente:** Windows x64, MSVC 19.44 (`cl /std:c++20 /O2 /W4`), Windows 11 SDK 10.0.26100.0  
**Data:** 2026-12-13

## 1. Suíte `vttrig_dsp_tests` (Biblioteca Modular de 15 Pedais Estéreo RT-Safe)

**Resultado:** **PASSOU 100%** (0 erros, 0 warnings em `/W4`)

- `[PASS]` `VTTGATE` (44.1 / 48 / 96 kHz; blocos 64 / 128 / 256; impulso, senoide, ruído; sweep min..max de todos os parâmetros; bypass transparente; 0 NaN/Inf)
- `[PASS]` `VTTCOMP` (Airwindows ButterComp2 Stereo — 44.1 / 48 / 96 kHz; 64 / 128 / 256; sweep; bypass transparente)
- `[PASS]` `VTTSUSTAIN` (Airwindows Pressure5 Stereo — 44.1 / 48 / 96 kHz; 64 / 128 / 256; sweep; bypass transparente)
- `[PASS]` `VTTBOOST` (44.1 / 48 / 96 kHz; 64 / 128 / 256; sweep; bypass transparente)
- `[PASS]` `VTTDRIVE` (2x oversampling assimétrico — 44.1 / 48 / 96 kHz; 64 / 128 / 256; sweep; bypass transparente)
- `[PASS]` `VTTDISTORTION` (2x oversampling + 3-band tone stack — 44.1 / 48 / 96 kHz; 64 / 128 / 256; sweep; bypass transparente)
- `[PASS]` `VTTFUZZ` (2x oversampling + bias/sag — 44.1 / 48 / 96 kHz; 64 / 128 / 256; sweep; bypass transparente)
- `[PASS]` `VTTEQ` (5-band RBJ biquad — 44.1 / 48 / 96 kHz; 64 / 128 / 256; sweep; bypass transparente)
- `[PASS]` `VTTWAH` (TPT SVF + Auto-Wah — 44.1 / 48 / 96 kHz; 64 / 128 / 256; sweep; bypass transparente)
- `[PASS]` `VTTCHORUS` (DaisySP Stereo — 44.1 / 48 / 96 kHz; 64 / 128 / 256; sweep; bypass transparente)
- `[PASS]` `VTTFLANGER` (bipolar feedback stereo — 44.1 / 48 / 96 kHz; 64 / 128 / 256; sweep; bypass transparente)
- `[PASS]` `VTTPHASER` (4/6-stage allpass quadrature — 44.1 / 48 / 96 kHz; 64 / 128 / 256; sweep; bypass transparente)
- `[PASS]` `VTTTREMOLO` (Sine/Triangle/Square + stereo phase — 44.1 / 48 / 96 kHz; 64 / 128 / 256; sweep; bypass transparente)
- `[PASS]` `VTTDELAY` (Classic/Tape/Ping-Pong — 44.1 / 48 / 96 kHz; 64 / 128 / 256; sweep; trails preservados no bypass com peak RMS=0.219)
- `[PASS]` `VTTREVERB` (Room/Cloud — 44.1 / 48 / 96 kHz; 64 / 128 / 256; sweep; trails preservados no bypass com peak RMS=0.232)
- `[PASS]` Todos os 15 pedais produzem transformação DSP mensurável real
- `[PASS]` Teste de estresse prolongado: 60 segundos contínuos com todos os 15 pedais em série a 48 kHz / 128 samples (0 NaN/Inf)

### Bug Encontrado e Corrigido Durante os Testes
- Na primeira execução, `VTTCOMP` acusou vazamento residual de `0.000398` no bypass devido à cauda exponencial do smoother one-pole. Corrigido substituindo `bypassSmoother_` por `LinearRamp` exata de 10 ms em `vttrig_dsp/include/vttrig_dsp/pedal_base.hpp`.

## 2. Validação Real NAM A1 + NAM A2 SIMD (`vttrig_nam_validation.exe`)
- `[PASS]` `NAM A1 WaveNet Standard` (`wavenet_a1_standard.nam`): 840.93 µs/blk (31.53% RT), 0 NaN/Inf, peak=0.2530
- `[PASS]` `NAM A1 LSTM` (`lstm.nam`): 28.67 µs/blk (1.08% RT), 0 NaN/Inf, peak=0.0166
- `[PASS]` `NAM A2 Core Example` (`A2.nam`, SIMD): 72.65 µs/blk (2.72% RT), 0 NaN/Inf, peak=0.1219
- `[PASS]` `NAM A2 Amp Capture` (`a2-amp-test.nam`, SIMD): 85.95 µs/blk (3.22% RT), 0 NaN/Inf, peak=0.3810
- `[PASS]` `NAM A2 Amp+Cab Capture` (`a2-amp-cab-test.nam`, SIMD): 71.46 µs/blk (2.68% RT), 0 NaN/Inf, peak=0.2988

## 3. Pendentes (Aguardando conclusão de CMake / Ninja / Python + Hardware Físico)
- `[PENDING]` Suíte `DspTests` (GTest: NAM A1/A2, IR convolution, resampling, branching/merging, `vttrig_pedal_chain_tests`, presets, MIDI Learn, Tuner) e `EqPinchTests`.
- `[PENDING]` Build e validação do executável standalone `VTTRIG.exe` (Windows ASIO + WASAPI) e `VTTRIG` (Linux JACK/PipeWire/ALSA).
- `[PENDING — HARDWARE FÍSICO]` Validação com guitarra e interface USB física (latência round-trip real, xruns, audição A/B).
