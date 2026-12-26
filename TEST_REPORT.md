# VTTRIG — Relatório Real de Testes (`TEST_REPORT.md`)

**Ambiente:** Windows x64, MSVC 19.44 (`cl /std:c++20 /O2 /MT`), CMake 3.31.6, Ninja 1.12.1, Windows 11 SDK 10.0.26100.0, JUCE 9.0.7, Steinberg ASIO SDK  
**Data:** 2026-12-13

## 1. Suíte Completa `ctest` (`vttrig_app` + `vttrig_dsp`)

**Resultado:** **369 / 369 testes aprovados (100%)**

- **`vttrig_dsp_all_pedals` (`vttrig_dsp_tests.exe`):** PASSOU (4.18 s)
  - Todos os 15 pedais estéreo (`VTTGATE`, `VTTCOMP`, `VTTSUSTAIN`, `VTTBOOST`, `VTTDRIVE`, `VTTDISTORTION`, `VTTFUZZ`, `VTTEQ`, `VTTWAH`, `VTTCHORUS`, `VTTFLANGER`, `VTTPHASER`, `VTTTREMOLO`, `VTTDELAY`, `VTTREVERB`);
  - Taxas 44.1 / 48 / 96 kHz; buffers 64 / 128 / 256 samples;
  - Sweep min..max de todos os parâmetros; bypass transparente com rampa linear exata (`LinearRamp`);
  - Preservação real de caudas (trails) no bypass em `VTTDELAY` (peak RMS=0.219) e `VTTREVERB` (peak RMS=0.232);
  - Teste de estresse contínuo de 60 segundos com os 15 pedais em série (0 NaN/Inf).
- **`VttrigPedalChainTest.FullPedalChainProcessesAudioAndPersistsState`:** PASSOU (93 ms)
  - Cadeia completa `VTTGATE -> VTTCOMP -> VTTDRIVE -> VTTCHORUS -> VTTDELAY -> VTTREVERB` dentro do `TONE3000Processor` real;
  - Alteração dinâmica de parâmetros (`setPedalParameter`), processamento a 48 kHz e 44.1 kHz (fronteira Lanczos), e persistência/restauração de estado (`getStateInformation` / `setStateInformation`).
- **`LocalLoadTest.RejectsBadFilesAndSkipsThemInFolders`:** PASSOU (90 ms)
  - Aceita NAM A1 e NAM A2 válidos com pesos/submodelos; rejeita arquivos `.nam` vazios/corrompidos, `.wav` inválidos e extensões não suportadas.
- **`DspTests` (366 testes GTest):** PASSARAM 100%
  - `NamA2EngineTest.A2ModelsMatchTheGenericWaveNet` (equivalência numérica SIMD vs genérico);
  - `NamEngineTest.*` (block sizes, phase interleaving, dual mono, warming voice, normalization);
  - `IrConvolutionTest.*`, `IrBlockSizeTest.*`, `IrClassificationTest.*`, `IrStereoTest.*`;
  - `ChainBranchTest.*`, `ChainMergeTest.*`, `MergeMixerTest.*`, `DualMonoTest.*`;
  - `TunerTest.*`, `TunerMuteTest.*`, `MidiMapTest.*`, `GateTest.*`, `EqChainRateTest.*`, `PresetTest.*`, `GaplessPresetTest.*`, `SwapFadeTest.*`, `MultiCoreTest.*`, `WorkerPoolTest.*`.
- **`EqPinchTests`:** PASSOU (0.07 s).

## 2. Validação Real NAM A1 + NAM A2 SIMD (`vttrig_nam_validation.exe`)
- `[PASS]` `NAM A1 WaveNet Standard` (`wavenet_a1_standard.nam`): 840.93 µs/blk (31.53% RT), 0 NaN/Inf
- `[PASS]` `NAM A1 LSTM` (`lstm.nam`): 28.67 µs/blk (1.08% RT), 0 NaN/Inf
- `[PASS]` `NAM A2 Core Example` (`A2.nam`, SIMD): 72.65 µs/blk (2.72% RT), 0 NaN/Inf
- `[PASS]` `NAM A2 Amp Capture` (`a2-amp-test.nam`, SIMD): 85.95 µs/blk (3.22% RT), 0 NaN/Inf
- `[PASS]` `NAM A2 Amp+Cab Capture` (`a2-amp-cab-test.nam`, SIMD): 71.46 µs/blk (2.68% RT), 0 NaN/Inf

## 3. Executável Standalone Gerado
- **`builds/VTTRIG.exe`** (Windows x64, Release, ~17 MB, ASIO SDK habilitado + WASAPI Exclusive/Shared + NAM A1/A2 SIMD + IR + 15 pedais `vttrig_dsp` + UI nativa VTTRIG + TONE3000 OAuth + Afinador + MIDI Learn + Presets).

## 4. Limitações Conhecidas e Validações Pendentes
- **Hardware físico (Windows e Linux):** Testes de latência round-trip física, xruns reais em 64/128/256 samples com guitarra conectada e interface USB (ASIO/WASAPI no Windows; JACK/PipeWire-JACK/ALSA no Linux/Fedora) exigem execução presencial no hardware real — não declarados como validados em hardware.
- **Build nativo Linux:** Workflow completo criado em `.github/workflows/vttrig-native.yml` e script `scripts/build_vttrig.py`; compilação binária Linux pendente de execução em máquina Linux ou GitHub Actions runner (`ubuntu-24.04`).
- **Login OAuth TONE3000:** Integração oficial OAuth 2.0 + PKCE compilada com a chave pública comunitária `T3K_PUBLISHABLE_KEY`; login autenticado requer credencial do usuário no navegador.
