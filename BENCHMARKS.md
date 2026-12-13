# VTTRIG — Benchmarks de Desempenho (`BENCHMARKS.md`)

**Ambiente:** Windows x64, MSVC 19.44 (`/std:c++20 /O2`), 48 kHz, 128 samples/bloco (orçamento em tempo real = **2666.67 µs/bloco**), 4000 iterações (~10.67 s de áudio contínuo por pedal, após 100 blocos de warmup).

## 1. Biblioteca Modular `vttrig_dsp` (Fase II — 4x Oversampling nos Drives, Processamento Estéreo)

| Módulo | Média (µs/bloco) | Carga RT (% de 1 core) | Notas |
|---|---:|---:|---|
| `VTTBOOST` | 5.42 µs | 0.203% | High-pass + High-shelf + ganho limpo |
| `VTTTREMOLO` | 6.09 µs | 0.229% | LFO multi-forma + stereo phase |
| `VTTDELAY` | 6.20 µs | 0.232% | Delay estéreo com interpolação + LP + saturação + trails |
| `VTTGATE` | 7.17 µs | 0.269% | Detector band-pass estéreo + histerese |
| `VTTEQ` | 11.32 µs | 0.425% | 5 bandas RBJ biquad estéreo |
| `VTTCHORUS` | 15.90 µs | 0.596% | DaisySP 2 vozes estéreo + comb makeup |
| `VTTCOMP` | 19.80 µs | 0.743% | Airwindows ButterComp2 estéreo (float64 interno) |
| `VTTWAH` | 22.28 µs | 0.836% | TPT SVF ressonante + envelope auto-wah |
| `VTTSUSTAIN` | 22.35 µs | 0.838% | Airwindows Pressure5 estéreo (float64 interno) |
| `VTTFLANGER` | 25.31 µs | 0.949% | Delay curto modulado estéreo + comb makeup |
| `VTTPHASER` | 33.48 µs | 1.256% | 4/6 estágios all-pass em quadratura + comb makeup |
| `VTTREVERB` | 45.64 µs | 1.711% | 4 combs + 4 all-pass estéreo + pre-delay + trails |
| `VTTDISTORTION` | 64.85 µs | 2.432% | **Pro Co RAT (LM308 slew + hard diodes, 4x OS)** |
| `VTTFUZZ` | 66.96 µs | 2.511% | **Big Muff (cascata + mid-scoop tone stack, 4x OS)** |
| `VTTDRIVE` | 103.64 µs | 3.886% | **TS808 (non-inverting op-amp loop + 720Hz HPF, 4x OS)** |
| **ALL 15 SERIAL** | **456.41 µs** | **17.115%** | **83% de folga de CPU restante para NAM + IR** |

## 2. Motor Neural Amp Modeler (NAM A1 Core + NAM A2 SIMD `nam-a2-engine`)

Medido em hardware real (Windows x64, MSVC 19.44 `/O2`, 48 kHz, 128 samples/bloco, budget = **2666.67 µs/bloco**, 500 blocos após warmup):

| Modelo / Arquitetura | Média (µs/bloco) | Carga RT (% de 1 core) | Peak Output |
|---|---:|---:|---:|
| **NAM A1 WaveNet Standard** (`wavenet_a1_standard.nam`) | 840.93 µs | 31.53% | 0.2530 |
| **NAM A1 LSTM** (`lstm.nam`) | 28.67 µs | 1.08% | 0.0166 |
| **NAM A2 Core Example (SIMD)** (`A2.nam`) | 72.65 µs | 2.72% | 0.1219 |
| **NAM A2 Amp Capture (SIMD)** (`a2-amp-test.nam`) | 85.95 µs | 3.22% | 0.3810 |
| **NAM A2 Amp+Cab Capture (SIMD)** (`a2-amp-cab-test.nam`) | 71.46 µs | 2.68% | 0.2988 |

**Resumo combinado:** Um rig extremo com **NAM A2 Amp Capture (SIMD) + todos os 15 pedais `vttrig_dsp` ativos em série** consome apenas **272.65 µs/bloco (~10.2% de 1 core em 48 kHz / 128 samples)**.

## 3. Próximos Benchmarks (após build de `vttrig_app`)
- Convolução de IR curta (cab) vs longa (reverb tail) a 48 kHz e 44.1 kHz (com Lanczos resampling).
