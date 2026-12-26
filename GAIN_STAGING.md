# VTTRIG — Arquitetura de Gain Staging e Calibração (`GAIN_STAGING.md`)

## 1. Problema Diagnosticado na Fase I

Durante os testes reais com guitarra na Fase I, identificamos que a interação entre os pedais de saturação (`VTTDRIVE`, `VTTDISTORTION`, `VTTFUZZ`) e os modelos NAM não soava natural.

Uma auditoria quantitativa (`benchmarks/vttrig_gain_staging_audit.cpp`) injetando um sinal DI realista de guitarra (`-12.0 dBFS` peak / `-25.9 dBFS` RMS, crest factor `13.9 dB`) a 48 kHz revelou a causa raiz exata:

### Antes da Calibração (Fase I)

| Pedal | Saída RMS (dBFS) | Saída Peak (dBFS) | Delta RMS vs DI | Clips Digitais |
|---|---:|---:|---:|---:|
| DI de referência | -25.88 | -12.01 | 0.00 dB | 0 |
| `VTTDRIVE` (v1) | -12.77 | -0.48 | **+13.12 dB** | 0 (clipava em -6 dBFS DI) |
| `VTTDISTORTION` (v1) | -6.61 | **+1.35** | **+19.27 dB** | **59** |
| `VTTFUZZ` (v1) | -5.44 | **+1.73** | **+20.45 dB** | **498** |
| `VTTCHORUS` (v1) | -28.92 | -15.12 | -3.04 dB | 0 |
| `VTTFLANGER` (v1) | -29.96 | -17.42 | -4.08 dB | 0 |
| `VTTPHASER` (v1) | -29.62 | -17.75 | -3.74 dB | 0 |

**Consequência sonora:** Modelos NAM são calibrados para entrada de guitarra em torno de `+12 dBu = 0 dBFS` (sinal DI real entre `-24` e `-10 dBFS`). Entregar `+1.7 dBFS` ao NAM saturava a rede neural ~15–20 dB acima de sua faixa de treinamento, destruindo dinâmica, transientes e gerando compressão áspera e fizz.

---

## 2. Solução Implementada (Fase II)

Sem introduzir normalização automática artificial entre pedais (o que destruiria a intenção musical de um boost/overdrive empurrando o amplificador), calibramos cada pedal para **unity-to-slight-push** com `Level = 0 dB`, preservando `±18 dB` de controle explícito no knob `Level`:

### Depois da Calibração e 4x Oversampling (Fase II)

| Pedal | Saída RMS (dBFS) | Saída Peak (dBFS) | Delta RMS vs DI | NAM Out Peak | DC Offset | Clips |
|---|---:|---:|---:|---:|---:|---:|
| `VTTGATE` | -25.88 | -12.01 | 0.00 dB | -5.99 dBFS | 0.0000 | **0** |
| `VTTCOMP` | -24.54 | -10.66 | +1.34 dB | -6.02 dBFS | 0.0000 | **0** |
| `VTTSUSTAIN` | -21.18 | -7.55 | +4.71 dB | -5.44 dBFS | 0.0000 | **0** |
| `VTTBOOST` (+6 dB default) | -19.92 | -3.97 | +5.96 dB | -5.82 dBFS | 0.0000 | **0** |
| `VTTDRIVE` (TS808 4x OS, trim 0.68) | ~-25.2 | ~-9.1 | ~+0.6 dB | ~-5.5 dBFS | 0.0000 | **0** |
| `VTTDISTORTION` (RAT 4x OS) | -17.73 | -8.53 | +8.16 dB | -3.63 dBFS | 0.0000 | **0** |
| `VTTFUZZ` (Big Muff 4x OS) | -15.61 | -8.94 | +10.27 dB | -4.77 dBFS | -0.0001 | **0** |
| `VTTCHORUS` (comb makeup) | -27.90 | -14.10 | -2.02 dB | -4.86 dBFS | 0.0000 | **0** |
| `VTTFLANGER` (comb makeup) | -28.65 | -16.12 | -2.77 dB | -4.92 dBFS | 0.0000 | **0** |
| `VTTPHASER` (comb makeup) | -28.32 | -16.45 | -2.43 dB | -3.96 dBFS | 0.0001 | **0** |
| `VTTDELAY` | -27.02 | -13.32 | -1.13 dB | -6.06 dBFS | 0.0000 | **0** |
| `VTTREVERB` | -25.72 | -13.22 | +0.16 dB | -5.61 dBFS | 0.0001 | **0** |

## 3. Regras Permanentes de Gain Staging no VTTRIG
1. **Referência interna:** `0 dBFS = +12 dBu` (alinhada ao padrão NAM / TONE3000).
2. **Entrada DI esperada:** `-24 dBFS` (single coil suave) a `-6 dBFS` (humbucker forte); nominal `-12 dBFS` peak.
3. **Sem normalização silenciosa entre pedais:** `Level = 0 dB` entrega saída musicalmente compatível com um pedal físico; o usuário decide quanto empurrar o amplificador usando `Level` ou `VTTBOOST`.
4. **Telemetria pré/pós-módulo:** cada bloco da cadeia reporta `inputMeterDb` e `outputMeterDbL/R` em tempo real para diagnóstico rápido de clipping ou ganho excessivo.
