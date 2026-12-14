# VTTRIG — Roadmap e Fases Prioritárias

**Prioridade permanente:** áudio funcional → qualidade sonora → estabilidade → desempenho → funcionalidades → experiência visual.

## Fase 1 — Fundação
- [x] Estruturar workspace `vttrig/` e clonar todos os repositórios obrigatórios e auxiliares preservando históricos Git
- [x] Auditar arquitetura do `rea_guitar_nam`, `tone3000-plugin`, `soundshed-guitar` e bibliotecas DSP
- [x] Auditar licenciamento de todas as dependências e criar `THIRD_PARTY_NOTICES.md`
- [x] Consolidar decisão arquitetural em `ARCHITECTURE.md`
- [ ] Provisionar toolchain C++20 (MSVC Build Tools, CMake, Ninja, Python) no ambiente Windows
- [ ] Estabelecer compilação reproduzível do núcleo DSP (`vttrig_dsp`) e do aplicativo nativo VTTRIG

## Fase 2 — Áudio Real
- [ ] Backend nativo Windows (ASIO + WASAPI Exclusive/Shared) e Linux (JACK, PipeWire-JACK, ALSA)
- [ ] Seleção de dispositivos de entrada/saída, canais, sample rate (44.1/48/96 kHz) e buffer (64/128/256)
- [ ] Passthrough, gain staging, medidores I/O, detecção de clipping, medição de latência e CPU
- [ ] Tratamento seguro de desconexões e crash-safe device restore

## Fase 3 — NAM, IR e TONE3000
- [ ] Suporte nativo a **NAM A1**, **NAM A2 Full** e **NAM A2 Lite** com SIMD (`nam-a2-engine` + `NeuralAmpModelerCore`)
- [ ] Convolução de IRs particionada zero-latency + tail com distinção Amp Head / Amp+Cab / Full Rig / Pedal Capture
- [ ] Resampling Lanczos automático para 48 kHz + oversampling opcional
- [ ] Integração oficial TONE3000 (OAuth 2.0 + PKCE, busca, filtros, download, favoritos, cache offline + importação local)

## Fase 4 — Sistema Modular de Pedais (`vttrig_dsp`)
- [ ] Arquitetura modular `StereoProcessor` com suavização de parâmetros RT-safe e preservação de caudas
- [ ] Implementar e testar todos os pedais:
  - `VTTGATE`, `VTTCOMP` (ButterComp2), `VTTSUSTAIN` (Pressure5)
  - `VTTDRIVE`, `VTTDISTORTION`, `VTTFUZZ`, `VTTBOOST`
  - `VTTCHORUS` (DaisySP Stereo), `VTTFLANGER`, `VTTPHASER`, `VTTTREMOLO`, `VTTWAH`, `VTTEQ`
  - `VTTDELAY` (Classic + Tape), `VTTREVERB` (Room + CloudSeedCore)
- [ ] Testes unitários, DSP offline, NaN/Inf, clipping, bypass, caudas e benchmarks de CPU

## Fase 5 — Cadeia Modular, Afinador, Presets e Interface VTTRIG
- [ ] Integrar `ChainBlockType::PEDAL` na cadeia 4-lane (`Head`, `Left`, `Right`, `Tail`) com drag-and-drop e bypass sem cliques
- [ ] Afinador cromático pré-efeitos (DI) com referência ajustável e mute
- [ ] MIDI Learn e controle por pedaleira
- [ ] Presets JSON versionados com importação, exportação, duplicação e migração
- [ ] Interface gráfica própria VTTRIG (identidade visual própria, cadeia visual, bibliotecas de pedais/amps/cabs, browser TONE3000, configurações de áudio)

## Fase 6 — Consolidação
- [ ] Testes de estresse prolongados, regressão e validação completa
- [ ] Relatórios reais em `TEST_REPORT.md` e `BENCHMARKS.md`
- [ ] GitHub Actions (builds Windows e Linux + CTest)
- [ ] Empacotamento e documentação final de limitações conhecidas (incluindo testes físicos com hardware pendentes)
