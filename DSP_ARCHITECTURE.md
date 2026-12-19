# VTTRIG — Arquitetura DSP (`DSP_ARCHITECTURE.md`)

## 1. Princípios de Engenharia DSP
- **Biblioteca independente (`vttrig_dsp`):** C++20 puro, header-only, sem dependência de JUCE ou GUI, testável em isolamento via CTest e reaproveitável em plugins VST3/CLAP/LV2.
- **RT-Safety estrito:** zero alocação dinâmica, zero locks, zero I/O e zero exceções dentro de `process()`.
- **Suavização de parâmetros:** `LinearRamp` (10 ms) para bypass sem cliques e `SmoothedParam` (one-pole) para parâmetros contínuos.
- **Preservação de caudas (Trails):** `VTTDELAY` e `VTTREVERB` cortam apenas o envio de entrada no bypass, permitindo que ecos e reverberações decaiam naturalmente.
- **Anti-aliasing e estabilidade:** **4x oversampling** com filtro Butterworth de 4ª ordem (dois biquads em cascata) nos pedais não-lineares (`VTTDRIVE`, `VTTDISTORTION`, `VTTFUZZ`), bloqueio de DC (`25–35 Hz`) e `flushDenormal()` em todos os filtros e linhas de feedback.

## 2. Topologias da 1ª Geração de Pedais Refinados
- **`VTTDRIVE` (VTT Green Drive — inspirado em TS808/TS9):** topologia não-inversora `y = x + siliconDiodeClip(gain * HPF_720Hz(x))` em 4x oversampling, preservando definição de graves + diodos assimétricos + tone ativo 1.2 kHz + LPF 4.8 kHz.
- **`VTTDISTORTION` (VTT Rodent Dist — inspirado em Pro Co RAT):** pré-ênfase 65 Hz / 1.5 kHz + **slew-rate limiting LM308** + hard diode clipping em 4x oversampling + filtro passa-baixa passivo (`Filter`) 1.4–9.5 kHz.
- **`VTTFUZZ` (VTT Pi Fuzz — inspirado em Big Muff):** dois estágios de saturação em cascata com limitação de banda intermediária (3.2 kHz) em 4x oversampling + **Big Muff passive tone stack** (blend LP 420 Hz / HP 1.65 kHz com mid-scoop real) + controle `Bias/Sag`.
- **`VTTCOMP`:** adaptação estéreo de Airwindows ButterComp2 (MIT).
- **`VTTSUSTAIN`:** adaptação estéreo de Airwindows Pressure5 (MIT).
- **`VTTGATE`:** noise gate estéreo com detector band-pass 120 Hz – 4 kHz, histerese 4 dB e hold (adaptado TONE3000 MIT).
- **`VTTCHORUS`:** DaisySP Chorus (MIT) expandido para estéreo real com compensação de comb-loss.
- **`VTTDELAY`:** Classic / Tape (wow+flutter+saturação) / Ping-Pong com interpolação fracionária e trails.
- **`VTTREVERB`:** Room (Schroeder estéreo) e Cloud (difusão modulada de 4 allpasses + cross-blend inspirada em CloudSeedCore MIT) com pre-delay e trails.
