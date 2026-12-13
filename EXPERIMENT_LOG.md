# VTTRIG — Registro de Experimentos (`EXPERIMENT_LOG.md`)

## Experimento #001 — Auditoria de Gain Staging Pedais ↔ NAM (2026-12-13)
- **Objetivo:** Diagnosticar por que os pedais da Fase I distorciam excessivamente e perdiam dinâmica ao alimentar modelos NAM.
- **Método:** `benchmarks/vttrig_gain_staging_audit.cpp` injetando DI realista de guitarra (`-12 dBFS` peak / `-25.88 dBFS` RMS, 48 kHz) isolado e alimentando `a2-amp-test.nam`.
- **Resultado (Antes):** `VTTDRIVE` (+13.1 dB), `VTTDISTORTION` (+19.3 dB, 59 clips digitais), `VTTFUZZ` (+20.5 dB, 498 clips digitais); modulações perdiam -3 a -4 dB.
- **Hipótese:** Saturação digital e excesso de ganho de +15–20 dB empurrando a rede neural NAM muito além da faixa de calibração (`+12 dBu = 0 dBFS`).
- **Ação:** Reescrita da 1ª geração com topologias de circuito reais + **4x oversampling** + calibração de saída (`Level = 0 dB` ≈ unity-to-+2 dB) + compensação comb-loss nas modulações.
- **Resultado (Depois):** **0 clips digitais em todos os 15 pedais**, DC offset `0.0000`, resposta dinâmica progressiva de `-24` a `-6 dBFS`, todos os testes de regressão e estresse 60s aprovados.

## Experimento #002 — Verificação do Pipeline DSP Lab (`analyze_audio.py` + 16 Estímulos) (2026-12-13)
- **Objetivo:** Validar a geração de estímulos calibrados e o pipeline de análise espectral/THD/lag em Python puro (sem dependências externas).
- **Resultado:** 16 arquivos WAV 48 kHz 24-bit gerados em `dsp-lab/stimuli/`; self-check `sine_1000hz_-18dbfs.wav` vs `sine_1000hz_-6dbfs.wav` mediu `lag = 0 samples`, `gain match = -12.00 dB`, `null depth = -127.57 dB`, `THD = 0.0000%`.

## Experimento #003 — Inventário REAPER v7.86 + Guitar Rig 6.0.4 (2026-12-13)
- **Objetivo:** Mapear as capacidades reais de automação offline do Guitar Rig 6 sem modificar configurações pessoais nem tocar em binários protegidos.
- **Descoberta:** Guitar Rig 6 está instalado como VST2 64-bit (`Guitar Rig 6.dll`), com 116 componentes e 1.025 presets `.ngrr`. Não expõe parâmetros estáticos por módulo ao host VST (usa macro slots dinâmicos). Fluxo definido: salvar cadeias calibradas por pedal como `.RfxChain` e renderizar em lote via `dsp-lab/scripts/reaper_batch_render.py` (`reaper.exe -renderproject`).
