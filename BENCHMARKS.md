# VTTRIG — Benchmarks de Desempenho (`BENCHMARKS.md`)

**Ambiente:** Windows x64, MSVC 19.44 (`/std:c++20 /O2`), 48 kHz, 128 samples/bloco (orçamento em tempo real = **2666.67 µs/bloco**), 4000 iterações (~10.67 s de áudio contínuo por pedal, após 100 blocos de warmup).

## 1. Biblioteca Modular `vttrig_dsp` (Processamento Estéreo)

| Módulo | Média (µs/bloco) | Carga RT (% de 1 core) | Notas |
|---|---:|---:|---|
| `VTTGATE` | 3.13 µs | 0.118% | Detector band-pass estéreo + histerese |
| `VTTBOOST` | 3.20 µs | 0.120% | High-pass + High-shelf + ganho limpo |
| `VTTTREMOLO` | 4.90 µs | 0.184% | LFO multi-forma + stereo phase |
| `VTTEQ` | 6.21 µs | 0.233% | 5 bandas RBJ biquad estéreo |
| `VTTDELAY` | 6.29 µs | 0.236% | Delay estéreo com interpolação + LP + saturação |
| `VTTCHORUS` | 8.20 µs | 0.307% | DaisySP 2 vozes estéreo |
| `VTTCOMP` | 10.97 µs | 0.411% | Airwindows ButterComp2 estéreo (float64 interno) |
| `VTTFLANGER` | 11.01 µs | 0.413% | Delay curto modulado estéreo |
| `VTTSUSTAIN` | 11.59 µs | 0.435% | Airwindows Pressure5 estéreo (float64 interno) |
| `VTTDRIVE` | 11.97 µs | 0.449% | Waveshaping assimétrico **2x oversampled** |
| `VTTWAH` | 12.10 µs | 0.454% | TPT SVF ressonante + envelope auto-wah |
| `VTTFUZZ` | 13.19 µs | 0.495% | Transistor fuzz + sag **2x oversampled** |
| `VTTDISTORTION` | 16.18 µs | 0.607% | Hard clipping **2x oversampled** + tone stack 3 bandas |
| `VTTPHASER` | 21.50 µs | 0.806% | 4/6 estágios all-pass em quadratura |
| `VTTREVERB` | 46.26 µs | 1.735% | 4 combs + 4 all-pass estéreo + pre-delay |
| **ALL 15 SERIAL** | **186.70 µs** | **7.001%** | **93% de folga de CPU restante para NAM + IR** |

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
