# VTTRIG — Arquitetura Oficial

## 1. Resumo Executivo e Decisão Arquitetural

Após auditoria técnica completa do projeto original (`rea_guitar_nam`), do **TONE3000 Plugin**, do **Soundshed Guitar**, do **NeuralAmpModelerCore**, do **NAM A2 Engine**, do **DaisySP**, do **Airwindows**, do **CloudSeedCore**, do **CHOW Matrix**, do **AudioDSPTools**, do **Dragonfly Reverb**, do **LSP Plugins** e do **Signalsmith Audio**, consolidamos a **Alternativa 4 (Arquitetura Modular Combinada sobre Fundação Nativa C++20/JUCE derivada do TONE3000 Plugin MIT)**.

### Comparação das Alternativas Avaliadas

| Critério | 1. Evoluir Tauri + CPAL + Sidecar (`engine/`) | 2. Adaptar TONE3000 puro | 3. JUCE do zero | **4. Modular Combinada (Adotada)** |
|---|---|---|---|---|
| **Latência / RT-safety** | Ruim (IPC via stdin/stdout pipe + duplo ring buffer) | Excelente (in-process RT-safe) | Excelente | **Excelente (in-process C++20 RT-safe)** |
| **Drivers (Win/Linux)** | CPAL (ASIO requer libclang, WASAPI/JACK limitados) | JUCE (ASIO, WASAPI Excl/Shared, JACK, PipeWire-JACK, ALSA) | JUCE | **JUCE (ASIO, WASAPI, JACK, PipeWire, ALSA)** |
| **NAM A1 + A2 SIMD** | Apenas A1/A2 mono 48 kHz sem resampling | A2 SIMD (`nam-a2-engine`), bloqueia A1 local | Exige reescrever loader/resampler | **A1 + A2 Full + A2 Lite com SIMD + Lanczos resampling** |
| **Troca de parâmetros / caudas** | Reconstrói grafo inteiro e corta caudas | Crossfades sem clique (25ms/6ms) | Alto esforço | **Suavização RT-safe sem cliques + preservação de caudas** |
| **Pedais DSP tradicionais** | 6 pedais mono 48 kHz (parâmetros fixos) | Apenas Gate, Pitch, EQ de bloco | Alto esforço | **18 módulos (`vttrig_dsp`, estéreo, rate dinâmico, MIT)** |
| **Integração TONE3000** | Inexistente | OAuth 2.0 + PKCE + busca + download + cache | Alto esforço | **Nativa oficial + uso offline + importação local** |
| **Cadeias seriais e paralelas** | Apenas serial mono | 4 lanes (`Head`, `Left`, `Right`, `Tail`) | Alto esforço | **Serial + Paralelo (`Head/Left/Right/Tail`) com Pedais + NAM + IR** |
| **Licenciamento comercial** | MIT (mas ASIO GPLv3 via CPAL) | MIT + JUCE (AGPLv3/Comercial) | JUCE (AGPLv3/Comercial) | **MIT/BSD-3-Clause/MPL-2.0 + JUCE (AGPLv3/Comercial) + ASIO SDK** |

### Por que abandonamos o sidecar IPC do Tauri para o caminho de áudio

O protótipo anterior (`src-tauri/` + `engine/src/nam_live.cpp`) provou o conceito, mas possui gargalos estruturais severos:
1. Transporte de PCM por `stdin/stdout` entre processo Rust e sidecar C++ adiciona latência de IPC e risco de xruns sob carga;
2. Travamento em mono 48 kHz sem resampling (interfaces operando a 44.1 kHz ou 96 kHz falham);
3. Qualquer mudança de knob ou bypass recriava o grafo inteiro, causando estalos e cortando caudas de delay e reverb;
4. Manutenção simultânea de três stacks (React/TS, Rust/CPAL, C++/CMake).

---

## 2. Arquitetura Modular Adotada

O sistema é dividido em **três camadas estritamente desacopladas**:

```text
┌─────────────────────────────────────────────────────────────────────────┐
│  1. vttrig_dsp (C++20 puro, header/lib independente de JUCE e GUI)      │
│     - Interface StereoProcessor RT-safe (zero heap/locks/IO em process) │
│     - Suavização de parâmetros (one-pole smoothing) sem cliques         │
│     - Preservação de caudas (trails) em Delay e Reverb                  │
│     - 16 módulos de efeitos: Gate, Comp (ButterComp2), Sustain          │
│       (Pressure5), Drive, Distortion, Fuzz, Chorus (DaisySP Stereo),    │
│       Delay (Classic + Tape), Reverb (Room + CloudSeedCore), Flanger,   │
│       Phaser, Tremolo, Wah, EQ (5-band biquad), Clean Boost, Tuner      │
│     - Suíte CTest própria (unitários, NaN/Inf, bypass, tails, bench)    │
├─────────────────────────────────────────────────────────────────────────┤
│  2. Motor de Áudio Nativo VTTRIG (C++20 + JUCE 9.0.7 + NAM + IR)        │
│     - Backend de áudio: ASIO, WASAPI Excl/Shared, JACK, PipeWire, ALSA  │
│     - Resampling Lanczos estéreo (AudioDSPTools) <-> 48 kHz             │
│     - Oversampling minimum-phase (1x/2x/4x)                             │
│     - NAM Engine: NeuralAmpModelerCore (A1 + A2) + nam-a2-engine (SIMD) │
│     - IR Engine: Convolução particionada zero-latency + threaded tail   │
│     - Cadeia 4-lane (Head -> Left || Right -> Tail) com blocos:         │
│       NAM | IR | PEDAL (vttrig_dsp) | INSERT                            │
│     - Tuner DI pré-efeitos, MIDI Learn, Presets JSON versionados        │
│     - RtWorkerPool (multicore) + StageProfiler (CPU por estágio)        │
├─────────────────────────────────────────────────────────────────────────┤
│  3. Interface Gráfica Nativa VTTRIG + Integração TONE3000 (C++/JUCE)    │
│     - Identidade visual própria VTTRIG (sem WebView, sem assets de 3ºs) │
│     - Cadeia visual interativa com drag-and-drop, bypass e editor       │
│     - Bibliotecas de Pedais, Amplificadores (NAM) e Gabinetes (IR)      │
│     - Navegador oficial TONE3000 (OAuth 2.0 + PKCE + cache offline)     │
│     - Afinador cromático com mute, medidores I/O, clipping, CPU/latência│
│     - Configurações de áudio (dispositivos, canais, rate, buffer, ASIO) │
└─────────────────────────────────────────────────────────────────────────┘
```

---

## 3. Garantias de Processamento em Tempo Real (RT-Safety)

1. **Zero alocações no callback de áudio:** todos os buffers (delay lines de até 2000 ms, reverbs, scratch buffers, estados SIMD) são pré-alocados em `prepare(sampleRate, maxBlockSize)`.
2. **Zero locks bloqueantes / I/O / rede no callback:** comunicação com a UI via atomics, filas lock-free e swap sincronizado por fade (`wetFadeGain` 25 ms, `swapWetMuteGain` 6 ms).
3. **Proteção numérica:** flush-to-zero / proteção contra denormals em filtros e linhas de feedback, e sanitização contra `NaN`/`Inf` nos testes e limites de saída.
4. **Suporte completo a NAM A1, A2 Full e A2 Lite:**
   - Capturas A2 executam automaticamente no caminho SIMD (`nam-a2-engine`: SSE2/AVX/AVX2+FMA/NEON);
   - Capturas A1 (WaveNet, LSTM, ConvNet, Linear) executam via `NeuralAmpModelerCore` oficial;
   - Metadados de captura distinguem `Amp Head`, `Amp + Cab`, `Full Rig` e `Pedal Capture`, nunca inserindo IR automaticamente em capturas que já incluem gabinete.

---

## 4. Referências Arquiteturais (Sem Cópia de Código Copyleft)

- **Soundshed Guitar (AGPLv3):** utilizado estritamente como referência de fluxo de trabalho, organização de cadeia, recursos de prática e experiência do usuário. Nenhum código-fonte, asset ou marca é copiado.
- **Dragonfly Reverb (GPLv3) e LSP Plugins (GPLv3/LGPLv3):** utilizados apenas como referência acústica e benchmarks A/B.
