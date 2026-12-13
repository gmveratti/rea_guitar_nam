# VTTRIG — Próximos Passos e Pendências

## Imediatos (assim que o Windows 11 SDK + CMake/Ninja/Python finalizarem)
1. Compilar e rodar `vttrig_dsp_tests.exe` e `vttrig_dsp_bench.exe`, registrando os resultados reais em `TEST_REPORT.md` e `BENCHMARKS.md`.
2. Provisionar o Steinberg ASIO SDK 2.3.4 verificado por SHA256 via `python scripts/setup_asio.py`.
3. Configurar e compilar `vttrig_app` (`TONE3000_Standalone` -> `VTTRIG.exe`, `DspTests`, `EqPinchTests`) com `-DASIO_SDK_PATH=...` e `T3K_PUBLISHABLE_KEY`.
4. Rodar `ctest` completo (`vttrig_dsp_tests`, `DspTests`, `vttrig_pedal_chain_tests`, `EqPinchTests`) e corrigir qualquer falha ou warning.
5. Validar carregamento offline de modelos reais NAM A1 (`NeuralAmpModelerCore/example_models/wavenet.nam`), NAM A2 (`A2.nam`, `nam-a2-engine/weights/`), e IRs de teste.
6. Registrar commits incrementais limpos na branch de trabalho (sem push/merge na `main` sem autorização).

## Validações que exigem Hardware Físico (pendentes de teste pelo usuário)
- Teste de áudio em tempo real com guitarra conectada e interface USB (ASIO e WASAPI Exclusive/Shared no Windows; JACK/PipeWire-JACK e ALSA no Fedora/Linux).
- Medição física de latência round-trip (loopback), dropouts/xruns em 48 kHz com buffers 64/128/256 samples.
- Avaliação auditiva A/B dos 15 pedais `vttrig_dsp` e capturas NAM A1/A2 reais.
- Login OAuth 2.0 + PKCE na conta TONE3000 do usuário para validar busca/download/favoritos autenticados.
