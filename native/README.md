# VTTRIG Audio Preview

## Decisão: upstream primeiro, interface depois

A base nativa experimental do VTTRIG usa o [TONE3000 Plugin](https://github.com/tone-3000/tone3000-plugin) no commit `929a400d7d6baf363f9fa647dbf75204371aef81`. É um checkout fixado por submódulo, não um fork GitHub. Os arquivos de produção existentes permanecem intactos. O objetivo é validar o motor e a tela de áudio juntos antes de portar o frontend e os efeitos do VTTRIG.

O preview compila o standalone original (JUCE, gerenciador de dispositivos, NAM, IR, resampling, troca de modelos, controles de entrada/saída, medidores e MIDI), com adaptações restritas a identidade do produto, isolamento de dados, acesso ao seletor de arquivo local pelo botão de adição/troca, ocultação da conta e desativação da chave/aviso de atualização. O código de catálogo continua presente, mas não é o fluxo de trabalho suportado nesta etapa. Não há obrigação de login para carregar modelos locais. Não distribuímos capturas de terceiros nem usamos credenciais do TONE3000.

## Compilação local (Linux/Windows)

1. `git submodule update --init --recursive`
2. `python native/prepare.py`
3. Siga as dependências e instruções de CMake do README upstream em `native/work/source/README.md`, usando `native/work/source` como diretório de código e `native/build` como build. No Linux, passe o toolchain de Linux do upstream; no Windows, use MSVC e `-DASIO_SDK_PATH=<SDK>` para ASIO.
4. Desabilite formatos que não serão validados: `-DBUILD_AAX=OFF -DBUILD_CLAP=OFF -DBUILD_LV2=OFF -DT3K_BUILD_UI_TESTBED=OFF`.
5. `cmake --build native/build --config Release --target TONE3000_Standalone`. O target mantém o nome interno upstream, o nome do produto é VTTRIG Audio Preview. Procure o executável em `native/build/plugin/TONE3000_artefacts/Release/Standalone`.
6. A CI compila o standalone, DspTests e EqPinchTests no Linux e Windows. Nenhum instalador, publicação, teste visual ou release é acionado.

A preparação copia o upstream em um diretório ignorado pelo Git, preserva licenças e fontes e aplica apenas substituições de contexto verificadas. Alterar a revisão exige rever as substituições e atualizar o pin. Não modifique o submódulo manualmente.

## Gate de aceitação antes de portar a pedalboard

- [ ] Linux: JACK/PipeWire, ALSA compartilhado quando disponível; dispositivo selecionável, entrada correta, par de saída e teste sonoro.
- [ ] Windows: ASIO com driver físico instalado e WASAPI; confirmar entrada e saída, painel de controle ASIO e teste sonoro.
- [ ] Testar dry e NAM A2 Lite/Full local, com e sem IR, modelo inválido, troca de modelo e retorno ao dry.
- [ ] Testar 44,1/48/96 kHz e buffers 64/128/256, somente quando suportados pela interface. Conferir taxa e tamanho concedidos.
- [ ] Testar iniciar/parar, desligar o aplicativo, reconectar interface e reabrir; confirmar que outros apps voltam a acessar o dispositivo. JACK é preferível em PipeWire para evitar ALSA raw exclusivo.
- [ ] Medir latência, glitches, CPU e áudio real; CI sem interface física não comprova funcionamento.

## Próxima arquitetura

Depois do gate físico, portar os componentes visuais do VTTRIG para a UI nativa ou criar uma ponte de controle sem transportar PCM pelo WebView. Usar o backend nativo como única autoridade de dispositivos, sessão e processamento. Integrar os pedais existentes posteriormente como módulos de DSP, sem criar automaticamente pedais NAM/IR na UI. Não remover a implementação legada até a substituição passar o gate. O preview ainda mantém a cadeia visual upstream, não é a UI final do VTTRIG.

## Licenças e distribuição

TONE3000, copyright (c) 2026 TONE3000, MIT (arquivo LICENSE integral no submódulo e no código preparado). JUCE 9.0.3 é AGPLv3 ou comercial; o projeto precisa optar e cumprir os termos antes de distribuir o produto derivado. Conferir também as licenças do SDK ASIO, NAM Core, AudioDSPTools e demais dependências. Não publicar este preview até resolver os requisitos de licença e identidade visual. O código upstream não é de autoria do VTTRIG.
