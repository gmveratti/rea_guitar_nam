# VTTRIG — Estado Atual do Desenvolvimento

**Última atualização:** 2026-12-13

## 1. Estrutura do Workspace (`vttrig/`)

Todos os repositórios obrigatórios e auxiliares foram clonados com seus históricos Git preservados e independentes:

- `rea_guitar_nam/` — **Repositório principal do VTTRIG**
  - `vttrig_dsp/` — Biblioteca modular C++20 de 15 pedais estéreo RT-safe (independente de JUCE/GUI) + testes + benchmark
  - `vttrig_app/` — Aplicação nativa C++20/JUCE (Standalone + VST3 + CLAP) derivada da fundação MIT do TONE3000 Plugin
  - `engine/` / `src/` / `src-tauri/` — Implementação legada preservada até homologação final do `vttrig_app`
- `tone3000-plugin/`, `soundshed-guitar/`, `NeuralAmpModelerCore/` (com Eigen e AudioDSPTools inicializados), `nam-a2-engine/`, `NeuralAmpModelerPlugin/`, `DaisySP/`, `airwindows/`, `CloudSeedCore/`, `DragonflyReverb/`, `ChowMatrix/`, `AudioDSPTools/`
- `dependencies/signalsmith-dsp/`, `dependencies/lsp-dsp-units/`
- `research/`, `benchmarks/`, `test-assets/`, `builds/`

## 2. O que já foi implementado nesta sessão

1. **Auditoria técnica e de licenciamento completa:**
   - [ARCHITECTURE.md](ARCHITECTURE.md) — Decisão pela Arquitetura Modular Combinada (`vttrig_dsp` + `vttrig_app` C++20/JUCE 9.0.7 + `NeuralAmpModelerCore` + `nam-a2-engine` SIMD + `AudioDSPTools`).
   - [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) — Auditoria completa de licenças (MIT, BSD-3-Clause, MPL-2.0, JUCE AGPLv3/Comercial, ASIO SDK Proprietária/GPLv3; exclusão de código GPL/AGPL de Soundshed, Dragonfly e LSP).
   - [ROADMAP.md](ROADMAP.md) — Fases 1 a 6.
2. **Biblioteca modular `vttrig_dsp` (15 pedais estéreo RT-safe):**
   - `VTTGATE`, `VTTCOMP` (ButterComp2), `VTTSUSTAIN` (Pressure5), `VTTBOOST`, `VTTDRIVE` (2x OS), `VTTDISTORTION` (2x OS), `VTTFUZZ` (2x OS + sag), `VTTEQ` (5-band biquad), `VTTWAH` (SVF + Auto-Wah), `VTTCHORUS` (DaisySP Stereo), `VTTFLANGER`, `VTTPHASER` (4/6-stage), `VTTTREMOLO` (Sine/Tri/Square + stereo phase), `VTTDELAY` (Classic/Tape/Ping-Pong + trails), `VTTREVERB` (Room/Cloud + trails).
   - Suíte automatizada `vttrig_dsp_tests.cpp` (44.1/48/96 kHz, 64/128/256 samples, NaN/Inf, sweep de parâmetros, bypass, trails, stress de 60s) e benchmark `vttrig_dsp_bench.cpp`.
3. **Aplicação nativa `vttrig_app`:**
   - Identidade VTTRIG (`PRODUCT_NAME "VTTRIG"`, `COMPANY_NAME "VTT Solutions"`, dados isolados em `VTTRIG`, wordmark SVG próprio em `Brand.cpp`).
   - Suporte habilitado a **NAM A1 + NAM A2 Full + NAM A2 Lite** na importação local (`ProcessorModelLoader.cpp`).
   - `ChainBlockType::PEDAL` integrado em `ChainBlock.h`, `Processor.cpp`, `ProcessorChain.cpp` e `ProcessorState.cpp` (serialização completa em presets, undo/redo, trails no bypass).
   - UI nativa conectada: menu **"Add VTTRIG Pedal..."** por categoria em `AddTile.cpp` e painel ao vivo **`PedalParamsPanel`** em `BlockDetail.cpp`.
   - Teste de integração `vttrig_pedal_chain_tests.cpp` adicionado à suíte `DspTests`.
   - Workflow de CI multiplataforma Windows (ASIO + WASAPI) e Linux (JACK + PipeWire + ALSA) em `.github/workflows/vttrig-native.yml`.

## 3. Estado Atual do Ambiente de Compilação (Windows)

- Compilador MSVC (`cl.exe` 14.44) instalado.
- **Em andamento:** Instalação do Windows 11 SDK 10.0.26100 (`winsdksetup.exe` dentro do Visual Studio 2022 Build Tools), seguida pela conclusão de `CMake`, `Ninja` e `Python 3.12` via `winget`.
- Assim que o Windows SDK concluir, executaremos a compilação completa e todos os testes/benchmarks.
