# Third-Party Notices & Licensing Audit — VTTRIG

Este documento registra a auditoria completa de licenças das dependências efetivamente incorporadas, das dependências de infraestrutura (JUCE / ASIO SDK) e dos projetos estudados apenas como referência técnica.

> **Nota comercial (VTT Solutions):** Antes de qualquer distribuição comercial fechada, revisar obrigatoriamente os requisitos de licenciamento do **JUCE** (licença comercial Indie/Pro) e do **Steinberg ASIO SDK** (contrato proprietário assinado com a Steinberg), bem como preservar todos os avisos de direitos autorais MIT, BSD-3-Clause e MPL-2.0 abaixo.

---

## 1. Componentes de Código Incorporados (Licenças Permissivas / Weak Copyleft)

| Componente | Licença | Direitos Autorais | Uso no VTTRIG |
|---|---|---|---|
| **TONE3000 Plugin** (`tone-3000/tone3000-plugin`) | **MIT** | Copyright (c) 2026 TONE3000 | Fundação do motor de áudio, cadeia 4-lane, integração TONE3000 OAuth/API, NoiseGate, Tuner, MIDI Learn |
| **NeuralAmpModelerCore** (`sdatkinson/NeuralAmpModelerCore`) | **MIT** | Copyright (c) 2023 Steven Atkinson | Motor oficial de inferência NAM (A1 e A2) |
| **NAM A2 Engine** (`tone-3000/nam-a2-engine`) | **MIT** | Copyright (c) 2026 TONE3000 | Motores C SIMD (SSE2/AVX/AVX2+FMA/NEON) para NAM A2-Lite e A2-Full |
| **AudioDSPTools** (`sdatkinson/AudioDSPTools`) | **MIT** | Copyright (c) 2023 Steven Atkinson | Resampling Lanczos de alta qualidade (`ResamplingContainer`) |
| **DaisySP** (`daisyaudio/DaisySP`) | **MIT** | Copyright (c) 2020 Electrosmith, Corp. | Algoritmo base do `VTTCHORUS` (adaptado para estéreo e C++20) |
| **Airwindows** (`airwindows/airwindows`) | **MIT** | Copyright (c) 2018 Chris Johnson | Algoritmos base de `VTTCOMP` (ButterComp2), `VTTSUSTAIN` (Pressure5) e referência para `VTTDELAY` (TapeDelay2) |
| **CloudSeedCore** (`GhostNoteAudio/CloudSeedCore`) | **MIT** | Copyright (c) 2024 Ghost Note Audio | Algoritmo de reverberação densa/ambient no modo Cloud do `VTTREVERB` |
| **nlohmann/json** | **MIT** | Copyright (c) 2013-2025 Niels Lohmann | Serialização JSON de manifestos, modelos `.nam` e presets |
| **Signalsmith DSP** (`Signalsmith-Audio/dsp`) | **MIT** | Copyright (c) 2021 Geraint Luff / Signalsmith Audio Ltd. | Utilitários DSP header-only (quando aplicável) |
| **CHOW Matrix** (`Chowdhury-DSP/ChowMatrix`) | **BSD-3-Clause** | Copyright (c) 2020 Jatin Chowdhury | Referência/candidato permissivo para modos de delay multi-tap |
| **Eigen** (`libeigen/eigen`) | **MPL-2.0** | Eigen Authors | Álgebra linear transitiva do `NeuralAmpModelerCore` (preservar avisos MPL-2.0 / BSD / Apache / Minpack) |

---

## 2. Infraestrutura com Licenciamento Dual (Atenção Obrigatória)

### JUCE (versão 9.0.7)
- **Repositório:** `https://github.com/juce-framework/JUCE`
- **Licença:** **AGPLv3** (open source) **ou Licença Comercial JUCE** (Personal / Indie / Pro).
- **Consequência:** Enquanto o VTTRIG for distribuído em código aberto sob termos compatíveis com AGPLv3, o uso open source do JUCE se aplica. Para distribuição como produto comercial fechado da VTT Solutions, é obrigatória a aquisição de licença comercial JUCE compatível com a faixa de receita.

### Steinberg ASIO SDK (versão 2.3.4)
- **Origem oficial:** `https://www.steinberg.net/asiosdk`
- **Licença:** **Proprietária (Steinberg ASIO Licensing Agreement)** **ou GPLv3**.
- **Consequência:**
  - Builds open-source usando a opção GPLv3 exigem oferta de código-fonte correspondente (GPLv3 seção 6) e avisos de licença no instalador.
  - Builds comerciais fechados exigem o contrato proprietário gratuito assinado diretamente com a Steinberg.
  - O VTTRIG **não** distribui drivers de hardware de terceiros; consome apenas o driver ASIO instalado pelo usuário.

---

## 3. Projetos Estudados Apenas Como Referência (NÃO Incorporados)

Nenhum código-fonte, binário, gráfico ou marca destes projetos é incorporado ao código do VTTRIG devido às suas licenças copyleft:

| Projeto | Licença | Papel |
|---|---|---|
| **Soundshed Guitar** (`webprofusion/soundshed-guitar`) | **AGPL-3.0** | Referência arquitetural, funcional e de UX (sem cópia de código, marcas ou APIs proprietárias) |
| **Dragonfly Reverb** (`michaelwillis/dragonfly-reverb`) | **GPL-3.0** | Referência de timbre e validação A/B |
| **LSP Plugins / lsp-dsp-units** (`lsp-plugins/lsp-dsp-units`) | **GPL-3.0 / LGPL-3.0** | Referência técnica de dinâmica e DSP |

---

## 4. Modelos NAM e Arquivos IR

- **Capturas `.nam` e Impulse Responses `.wav` pertencem aos seus respectivos autores.**
- O VTTRIG **não** empacota nem redistribui capturas ou IRs comerciais/de terceiros sem licença explícita.
- Arquivos de teste sintéticos ou amostras de referência incluídas em `test-assets/` devem possuir licença permissiva documentada ou ser gerados programaticamente (impulsos, senoides, sweeps, ruído).
