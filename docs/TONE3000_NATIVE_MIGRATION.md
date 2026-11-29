# VTTRIG: migração para a base nativa TONE3000

## Etapa 1: referência funcional independente

A prioridade do projeto é ouvir a guitarra processada por um NAM em Linux e
Windows. Não estamos modificando nem integrando os pedais nesta etapa.
O frontend React/Tauri e o motor existente continuam intactos.

O código original completo do [TONE3000](https://github.com/tone-3000/tone3000-plugin)
está referenciado em `vendor/tone3000` por um gitlink fixado no commit
`929a400d7d6baf363f9fa647dbf75204371aef81`. Isso mantém os submódulos, os patches do JUCE, o
processador, os modelos de teste e a interface nativa originais.
Não é um fork hospedado separadamente nem um backend reescrito. Quando
houver um fork próprio, a migração poderá mudar o remoto mantendo a revisão
de origem e suas atribuições.

O build de desenvolvimento compila somente o standalone e as suítes DSP
e EqPinchTests. Não produz instaladores ou releases. Não exige login nem
credenciais da API para os testes e desativa a notificação de atualizações.

### Compilar

```sh
git submodule update --init --recursive vendor/tone3000
python scripts/build_tone3000_baseline.py --jobs 2
```

Linux: instalar as dependências listadas no workflow
`.github/workflows/tone3000-baseline.yml`. Se estiver em ambiente sem
display, executar o comando com `xvfb-run -a`.

Windows: instalar Visual Studio com C++ e CMake e obter o ASIO SDK
oficial, quando necessário:

```powershell
python scripts/build_tone3000_baseline.py --require-asio --asio-sdk C:/path/to/asiosdk
```

Para testar apenas WASAPI localmente, omitir `--require-asio` e
`--asio-sdk`. A CI exige ASIO no Windows.

A saída permanece em `build/tone3000-baseline/plugin/TONE3000_artefacts/Release/Standalone`.
**O executável desta etapa ainda se chama TONE3000 e usa as configurações
do TONE3000.** Não instalá-lo sobre a versão oficial nem executar sob um
perfil de usuário que já use o TONE3000. Usar um perfil de teste isolado.
Separar diretórios, preferências, logs, identificadores e marca será uma
etapa anterior à integração do frontend ou distribuição do VTTRIG.

### Critérios de aceite com hardware (pendentes)

Em Linux (PipeWire-JACK preferencialmente, ALSA como alternativa) e
Windows (ASIO com driver instalado, WASAPI como alternativa):

- Selecionar driver, entrada de guitarra, canal e par de saída corretos na
  tela original de configurações.
- Confirmar que o tom de teste chega à saída desejada, com volume baixo.
- Confirmar sinal limpo e sinal processado por NAM A2 Lite/Full local.
- Validar IR opcional; evitar gabinete duplo em captura Amp + Cab.
- Testar 44,1 e 48 kHz, buffers de 64/128/256 quando aceitos pelo driver.
- Testar stop/restart, troca de dispositivo e troca de modelos durante
  uma sessão; observar falhas, ruídos, CPU e latência real.
- Fechar o app e verificar que a interface está novamente disponível.
  ALSA raw pode monopolizar a placa enquanto aberta; usar JACK para
  compartilhar o dispositivo no Linux quando possível.

Build e testes automatizados não certificam hardware ou latência.
Registrar o SO, interface, driver, taxa, buffer e resultado de cada teste.

## Etapas seguintes (não realizadas)

1. Transformar a referência validada em fork próprio com identidade,
   preferências e diretórios isolados, sem usar marca ou tokens alheios.
2. Manter o processador e o gerenciador de áudio nativos; manter a tela
   `plugin/ui/views/settings/SystemSettingsPage.*` e o controlador
   `plugin/src/StandaloneAudioSettings.cpp`.
3. Escolher a estratégia de integração da nossa UI: porta nativa JUCE ou
   ponte local de comandos/estado sem transportar PCM por IPC. Priorizar a
   primeira para não reintroduzir os problemas de WebView; não reescrever
   o motor de áudio.
4. Mapear carregamento NAM/IR para o cabeçote e gabinete opcionais,
   preservando a regra de não inserir pedais automaticamente.
5. Só depois integrar os seis DSPs de pedais VTTRIG e migrar presets.

## Licenças e distribuição

O upstream TONE3000 tem licença MIT, que deve ser preservada com as
atribuições em qualquer adaptação. JUCE 9 usa AGPLv3 ou licença comercial;
a licença MIT do TONE3000 não substitui essa obrigação. ASIO SDK e demais
dependências têm termos próprios. Esta etapa usa a base de desenvolvimento,
sem redistribuição de binários. Antes de qualquer release VTTRIG, decidir
o regime JUCE, revisar as licenças e conferir a identidade e os dados
isolados. Não distribuir modelos de terceiros sem suas permissões.
