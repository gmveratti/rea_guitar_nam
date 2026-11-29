# VTTRIG 🎸

> **Migração experimental de áudio:** [VTTRIG Audio Preview / base nativa TONE3000](native/README.md). A implementação abaixo continua legada até a homologação em Linux e Windows.

**Modular Neural Guitar Studio**. Um pedalboard desktop com visual de amplificadores clássicos, pedais próprios padronizados, presets locais e motor nativo experimental de áudio NAM/IR. **Sem Wine e sem yabridge.**

> **Fluxo atual:** escolha a interface, carregue o amplificador `.nam`, selecione o gabinete `.wav` se necessário e ligue o áudio. NAM e IR ficam separados dos pedais. Alterações do rig são preparadas em segundo plano e aplicadas automaticamente com a sessão ligada. **Hardware, latência e estabilidade ainda não estão homologados.**

## Áudio no Windows e troca de rig (#47)

- O instalador Windows inclui **ASIO e WASAPI**. ASIO depende de um driver instalado; entrada e saída usam a mesma interface. Formatos PCM inteiros do driver são convertidos para o processamento interno, sem exigir que a interface anuncie float32.
- Amplificador e IR têm seletores independentes. O IR é opcional: uma captura *Amp + Cab* já inclui o gabinete. Nada é inserido automaticamente na pedalboard.
- Os controles **Input** e **Output** do amplificador ajustam ganhos reais em dB. Uma captura NAM é fixa; não simulamos controles de EQ do amplificador original que o modelo não oferece.
- Trocar NAM, IR, ganhos, parâmetros, ordem ou bypass prepara um novo grafo enquanto o atual toca. O worker troca o grafo entre blocos de 128 amostras, preservando os streams da interface. Um arquivo inválido mantém o rig anterior. Limpar o último módulo resulta em sinal limpo.
- A troca ainda **reinicia os estados e as caudas dos efeitos**; não é automação contínua de parâmetros, nem há garantia de troca sem clique ou de latência medida. A sessão continua mono a 48 kHz.
- Os executáveis Windows usam o runtime C/C++ estático. A CI verifica as dependências PE reais para impedir DLLs do runtime MSVC ausentes no computador do usuário.

Build e licenças do ASIO: [docs/WINDOWS_ASIO.md](docs/WINDOWS_ASIO.md).
Os trechos identificados como histórico abaixo descrevem etapas anteriores.

## Origem de amplificadores e gabinetes: TONE3000

- **Amplificador principal:** carregue um NAM A2-Lite ou A2-Full (`.nam`) no cabeçote visual, executado pelo **NeuralAmpModelerCore**. **Não cria pedal VTTAMP.**
- **Pedalboard:** oferece apenas **Gate, Compressor, Sustain, Chorus, Delay e Reverb**. VTTAMP, VTTDRIVE e VTTCAB/IR foram retirados da cadeia visual e da biblioteca de efeitos.
- **Presets antigos:** o caminho .nam do antigo VTTAMP é migrado para o cabeçote principal; antigos slots Drive/IR saem da cadeia atual. O motor nativo continua com suporte legado a IR/drive para evoluções futuras, mas estes não são inseridos ocultamente no rig.

**Fluxo disponível hoje:** baixar o NAM pelo site, salvar no computador e selecioná-lo no cabeçote principal do aplicativo desktop. **Ainda não há navegador/download automático do TONE3000 no aplicativo**; uma possível integração oficial via API permanece no roadmap e depende dos termos da plataforma. Os arquivos de terceiros não são distribuídos junto com o VTTRIG. O TONE3000 também contém arquivos A1 legados: escolher e validar arquivos **A2-Lite/Full** quando esse for o objetivo.

**Atenção ao tipo de captura:** use um IR separado com uma captura *Amp Head*. Para *Amp + Cab*, deixe o IR vazio para evitar aplicar dois gabinetes. O motor permanece experimental, mono/48 kHz.

Detalhes e referências: [decisão técnica de DSP](docs/DSP_RESEARCH_AND_ARCHITECTURE.md) e [guia oficial NAM × IR](https://www.tone3000.com/guides/neural-amp-modeler).

## Política de CI e distribuição: binários somente em Releases

- **Pull requests e merges em `main`:** validar interface, Vitest/Playwright,
  Rust, C++/CTest e compatibilidade do motor. Compilações de testes e do sidecar
  podem ocorrer nos runners, mas **não geram instaladores distribuíveis**.
- **Release publicada no GitHub:** os workflows Windows, Linux e NAM portátil
  repetem as validações; somente nessa execução fazem o empacotamento de
  **NSIS `.exe`**, **AppImage** e binários NAM standalone. Os arquivos são
  anexados à [Release](https://github.com/gmveratti/rea_guitar_nam/releases)
  e ficam como artefatos no workflow.
- **`workflow_dispatch` manual:** executa somente verificações, sem produzir
  instaladores. Para publicar uma versão, crie a tag/versão desejada e
  publique a **GitHub Release** referente àquela tag. Criar apenas o commit,
  fazer merge ou criar somente uma tag não dispara a distribuição.
- Builds locais de desenvolvimento continuam possíveis com `npx tauri build`,
  sem alterar a regra da CI.

## VTT Reverb Room: ambiente mono com DSP nativo

- **DSP original C++20**, com quatro linhas de reflexões em paralelo (combs) e duas etapas de difusão (allpass), inspirado no desenho clássico de reverberadores do tipo Schroeder. **Não é o CloudSeedCore** e não reutiliza DSP de Dragonfly ou outro reverb.
- Controles reais: **Size 0–100%**, **Decay 0,2–15 segundos** (tempo aproximado de decaimento RT60) e **Mix 0–100%**. Os três parâmetros existentes são mantidos para preservar presets antigos.
- Memória de delay alocada antes de iniciar o motor. Várias instâncias, bypass e ordem visual respeitados, sem carregamento de arquivo externo e sem alocação/bloqueios no callback.
- Com **Mix 0%**, o dry é exato. Ao parar e iniciar o motor, as caudas são reiniciadas. O processamento atual é **mono 48 kHz**; modos Cloud, Plate e estéreo são futuros. Testes físicos de timbre, CPU e latência ainda pendentes.

## VTT Delay Classic: tempo real em milissegundos

- **DSP original em C++20**, com linha de atraso circular e memória alocada na preparação do grafo. Opera em **mono 48 kHz** e faz um eco cujo **Time é exato em amostras**: 40 a 1200 ms, incluindo o tempo de espera para a primeira repetição.
- Controles já existentes passam a funcionar de verdade: **Time 40–1200 ms**, **Feedback 0–90%**, **Mix 0–100%**. Os presets antigos preservam os valores; Mix 0% transmite o áudio original sem alterações, e Feedback 0% gera uma única repetição.
- As repetições seguintes são suavizadas por filtro de 4 kHz e saturação leve dentro da realimentação. **Não é uma implementação do Airwindows TapeDelay2**; para oferecer uma emulação Tape fiel, os controles de velocidade, filtros, ressonância e flutter exigirão um modo próprio.
- Várias instâncias, bypass por pedal e ordem da cadeia preservados. Alterações são aplicadas automaticamente por substituição do grafo e reiniciam a cauda do efeito. A medição em interface física e a avaliação sonora ainda estão pendentes.

## VTTCHORUS Classic: DaisySP em áudio mono

- **DSP nativo C++20**, adaptado do [DaisySP ChorusEngine](https://github.com/daisyaudio/DaisySP/blob/master/Source/Effects/chorus.cpp) (MIT). Usa duas vozes independentes de delay com leitura fracionária e LFO triangular, defasadas entre si. Possui realimentação interna fixa de 20% e atraso base de aproximadamente 6 ms.
- **Knobs reais**: Rate (0,1 a 8 Hz), Depth (0 a 100%) e Mix (0 a 100%). **Mix=0 é sinal original exato**; o algoritmo executa com buffers previamente alocados e sem carregar modelos NAM.
- **Por enquanto a saída é mono, não estéreo**. A versão estéreo dependerá da evolução da cadeia nativa e do roteamento de canais. O chassis/pedal segue sendo original VTTRIG, sem copiar aparência de terceiros.
- Respeita reordenação, bypass, presets e instâncias repetidas. Alterações na sessão são aplicadas automaticamente por substituição do grafo. Testes automatizados não substituem audição com guitarra, interface e medição de CPU/latência.

## VTTSUSTAIN: Pressure5 dynamics (Airwindows MIT)

- **DSP C++20 mono** adaptado do núcleo dinâmico do [Airwindows Pressure5](https://github.com/airwindows/airwindows/blob/master/plugins/LinuxVST/src/Pressure5/Pressure5Proc.cpp). Preserva o detector e a compressão `mu` alternada A/B, com a Mewiness original fixa em 1, PawClaw em 0,5, sem dependência do plugin VST2.
- **Controles reais:** Sustain (0–100%), Speed (0–100%, escala musical não linear do Pressure5), Level (-18 a +18 dB), Dry/Wet (0–100%). Speed **não corresponde a um Attack em milissegundos**; os presets legados migram esse controle para o padrão conservador (Speed 25%).
- No VTTRIG, a saída usa teto de pico suave sem latência adicional, em vez do `ClipOnly2` com buffer/atraso do plugin original. A implementação é uma **adaptação**, não cópia bit a bit do Pressure5 completo. Controles e modelos são preparados antes do áudio.
- Aceita várias instâncias, bypass e ordem livre com Gate, Compressor, NAM e IR, sem arquivo externo. As alterações chegam ao áudio por substituição automática do grafo; ainda faltam medição de latência real, benchmark de CPU, comparação A/B e teste com guitarra/interface.

## VTT Compressor Smooth (Airwindows ButterComp2)

- **DSP C++ nativo**, adaptado do [Airwindows ButterComp2](https://github.com/airwindows/airwindows/blob/master/plugins/LinuxVST/src/ButterComp2/ButterComp2Proc.cpp) (MIT), não apenas um pedal visual.
- Controles sonoros reais: **Compress 0–100%**, **Output 0–200%**, **Dry/Wet 0–100%**. O algoritmo é um compressor suave/bipolar, não oferece Threshold/Ratio/Attack/Release independentes; esses knobs históricos eram somente visuais.
- Mesmo contrato do VTTGATE: várias instâncias, bypass por pedal, ordem exata da cadeia, **sem arquivo `.nam`**. O aplicativo prepara e aplica automaticamente um novo grafo após editar; o estado dos efeitos é reiniciado.
- Presets antigos continuam legíveis, mas os quatro parâmetros visuais antigos do compressor não são equivalentes aos controles ButterComp2 e são substituídos pelos defaults do modo Smooth.
- Testes offline automatizados incluídos; **timbre, estabilidade e latência com interface USB ainda não homologados**.

## Fluxo atual: NAM principal separado dos pedais

1. No aplicativo desktop, clique no (+) do **amplificador principal** ou em **Selecionar NAM principal** e escolha um arquivo `.nam` A2. Ele aparece no cabeçote; não surge nenhum VTTAMP na cadeia de pedais.
2. Se necessário, selecione o **Gabinete IR** `.wav`. Adicione e reordene Gate, Compressor, Sustain, Chorus, Delay e Reverb pela Biblioteca. O fluxo é pedais → NAM → IR opcional.
3. Escolha driver, entrada/canal da guitarra, saída e buffer e clique **Iniciar NAM**. No ASIO, a saída acompanha a interface de entrada.
4. Bypass de pedais, POWER, Input/Output e alterações do rig são aplicados automaticamente. O carregamento de um arquivo inválido preserva o som anterior.
5. Presets e rascunhos guardam a cadeia, o NAM, o IR e os ganhos separadamente. A migração de presets antigos preserva o NAM previamente associado ao VTTAMP.

**Limitações:** mono/48 kHz, sem capturas de drive na biblioteca de pedais. A troca de grafo reinicia estados/caudas; não representa automação contínua ou compatibilidade homologada com hardware. Linux usa JACK/PipeWire-JACK se disponível; a validação física segue pendente.

## Histórico: PR #14 · configuração local persistente do monitor

- A seleção de modo DRY/WET, buffer, canal físico, arquivos NAM/IR, bypasses e ordem da cadeia de teste são salvos **localmente no WebView**, sem exigir login. Ao sair de Configurações e voltar, as escolhas continuam disponíveis.
- **Nunca há início automático do áudio**. O usuário deve escolher entrada e saída novamente, pois os índices dos dispositivos USB podem mudar. O canal salvo só permanece quando for válido para a nova entrada.
- Caminhos salvos são referências locais e podem deixar de existir após mover os arquivos; Rust/C++ continuam verificando os recursos ao iniciar. A cadeia da pedalboard originalmente ainda não governava o NAM/IR; o PR #15 substitui essa antiga separação.
- O modelo visual do amplificador e a skin passam a ser lembrados no rascunho, sem migrar nem alterar presets já gravados.
- A validação do manifesto C++ passa a aceitar extensões .NAM/.WAV em maiúsculas, coerente com o seletor Rust; tipos de pedais vindos de propriedades herdadas deixam de passar na desserialização.
- Regressões Vitest, Playwright e CTest protegem o comportamento. **A Teyun Q24, a latência e os modelos reais continuam exigindo teste físico.**

## Histórico: PR #11 · primeiro teste independente de NAM/IR (Windows e Fedora)

**Fluxo para testar com guitarra física:**

1. Baixe o instalador de teste do PR #11 (Actions → `VTTRIG-Windows-x64` ou
   `VTTRIG-Linux-x86_64`). O pacote deve incluir o sidecar `vttrig-nam-live`;
   não copie só o executável Tauri, use a instalação completa.
2. Conecte a interface de áudio e os **fones de ouvido**. Deixe o volume da
   interface baixo para evitar picos e microfonia.
3. Abra **Configurações → Áudio e dispositivos**, selecione backend disponível
   (WASAPI no Windows, ALSA no Linux), dispositivo de entrada, **canal da guitarra** (Entrada 1, 2 etc.) e saída.
4. Escolha modo **DRY** e teste a captura/saída por alguns segundos; pare.
5. Escolha modo **NAM/IR**, clique **Escolher NAM (.nam)** e escolha um modelo
   local compatível de 48 kHz. **Escolher gabinete (.wav)** adiciona uma IR
   mono opcional. O arquivo real é selecionado por diálogo nativo e validado
   no carregamento; o simples nome visual da tela Pedalboard não carrega DSP.
6. Mantenha a ordem **NAM → IR** inicialmente; pode trocar pela opção
   **IR antes do NAM** para comparar. Bypass individual é aplicado ao iniciar.
7. Clique **Iniciar NAM/IR**, toque com volume baixo e confira o som.
   Contadores de amostras em falta ou descartadas são exibidos na tela e
   **não representam medição de latência**. Se houver erro de driver, o monitor sinaliza falha e silencia a saída. Clique **Parar NAM/IR** antes de
   trocar arquivos ou dispositivos.

**O que o PR #11 entrega:** um subprocesso C++ NAM Core com handshake de
carregamento, blocos mono de 128 float32 e filas SPSC entre callbacks CPAL
e um worker Rust dedicado. O callback de dispositivo não executa modelo
neural nem lê/grava pipes. É um protótipo de áudio ao vivo, sem SLA de
latência, sem resampling e com backend padrão WASAPI/ALSA.
ASIO/JACK não são habilitados por padrão e exigem drivers e builds à parte. A inicialização do motor é limitada a 30 segundos; o primeiro canal continua padrão caso a seleção não seja enviada.

**Diagnóstico do monitor (PR #13):** depois de selecionar o dispositivo e o canal físico da guitarra, inicie em DRY com o volume baixo. O VTTRIG agora distingue falha na **entrada** (captura/interface), na **saída** (reprodução) e no **motor NAM/IR** (pipe/processamento). Em caso de falha, o áudio de saída é silenciado quando o callback ainda está ativo; clique **Parar** para liberar streams/processo e só depois tente reconectar a interface. O estado *rodando* significa que a sessão ainda precisa ser parada, mesmo quando há erro. O modo DRY/WET é restaurado ao reabrir Configurações durante uma sessão. Nenhum desses indicadores mede a latência nem substitui o teste com hardware.

**Limites:** somente NAM, Drive NAM e IR (mono) no motor; Chorus, Delay,
Reverb, Gate, Compressor e demais pedais ainda **não estão conectados** ao
áudio real. O PR #11 usava uma cadeia separada na seção de áudio, agora substituída pela pedalboard no PR #15. O sidecar cria uma instância de modelo por início
de monitoração; não modifica o arquivo `.nam` nem a IR original. Arquivos
são fornecidos pelo usuário; não há capturas de terceiros embutidas.

**Desenvolvimento local:** construa antes o sidecar C++ (CMake + compilador
C++20) e coloque-o em `src-tauri/binaries/vttrig-nam-live-<rust-target>`
(com `.exe` no Windows), então execute `npm run tauri dev`. A CI faz isso
automaticamente para cada sistema antes do bundle Tauri.

## Interface clean e editor de pedais (PR #4)

A navegação agora usa três seções na lateral: **Pedalboard**, **Biblioteca** (NAMs / IRs / pedais)
e **Configurações**. O amplificador VTTRIG é o destaque central, com gabinete preto
texturizado, grade ampla e painel dourado com controles visuais, inspirado no
mockup aprovado, sem incorporar assets de outros produtos.

Uma instalação sem draft existente abre com a **cadeia vazia** e um botão para
adicionar o primeiro efeito. Quem já tem draft/presets locais mantém seus dados.
Em Configurações há a ação **Carregar rig exemplo** para testes.

Os pedais mantêm os chassis e cores atuais:
- Clique no **corpo**: ele sobe/amplia e abre editor para ajustar parâmetros.
- Clique no **footswitch**: alterna o LED/bypass visual sem abrir o editor.
- Fechar pelo **X**, tecla **Escape** ou clicando no mesmo pedal.
- O usuário define a ordem dos módulos, com drag-and-drop ou setas no editor;
  instâncias repetidas e seus controles continuam independentes.
- **Salvar preset** mantém a cadeia e seus valores, mas ainda **não processa áudio**
  no Tauri. Nenhuma alteração nesta interface significa integração DSP finalizada.

## Amplificador: posição vazia até selecionar NAM (PR #7)

A primeira entrada do VTTRIG não presume um amplificador carregado.
Em vez de mostrar um amp fictício, a área central apresenta uma moldura
com botão **(+) Adicionar amplificador**. O usuário pode escolher um
arquivo `.nam` pelo seletor, arrastá-lo à área ou selecionar um dos
modelos de demonstração no menu superior. Só então a skin dinâmica
VTTRIG aparece. Se escolher novamente **+ Adicionar NAM** no menu,
a área retorna ao estado vazio, sem modificar os pedais e sua ordem.

A entrada física do amp ganhou um plug e cabo **decorativos e discretos**.
A prévia continua sem carregar/rodar o DSP do arquivo escolhido; apenas o
nome serve para escolher o estilo de amplificador. A escolha pode ser
salva em um preset e recuperada depois. Testes de regressão em
`e2e/amp-empty-state.spec.ts` cobrem o estado vazio, a seleção,
a remoção e a posição do cabo. Os comportamentos do PR #6 continuam
cobertos pelas suítes existentes.

## Ajustes visuais e interação do amplificador (PR #6)

Após testar o AppImage no Fedora, refinamos o estúdio para ficar mais próximo
do mockup aprovado. O amplificador mantém as skins e controles existentes,
mas traz grade texturizada mais profunda, logo VTTRIG em estilo clássico,
painel metálico dourado e plug/cabo decorativo na entrada.

- **POWER clicável:** alterna LED/iluminação do amplificador via estado React.
  É **apenas visual**, não liga/desliga DSP nem altera o dispositivo JACK.
- **Seletores legíveis no Fedora/WebKitGTK:** inputs e dropdowns recebem
  fundos escuros, cores explícitas e `color-scheme: dark`.
- **Edição física dos pedais:** clicar no corpo **eleva e amplia o próprio
  pedal atual** (não cria outro chassis). Seu footswitch e knobs permanecem
  interativos; parâmetros/preset aparecem ao lado no mesmo palco flutuante.
  Clique fora, X e Escape fecham o foco. A ordem da cadeia não é alterada.
- **Presets e ordem livre permanecem intactos:** módulos repetidos e seus
  parâmetros independentes não são duplicados ao abrir/fechar o foco.

Regressões em `e2e/amp-and-pedal-regressions.spec.ts` e
`e2e/clean-pedal-focus.spec.ts` protegem power, contraste dos campos,
cabo, foco/fechamento, bypass e persistência. O processamento de áudio real
ainda depende da integração futura do motor nativo.

## Dispositivos de áudio nativos e monitor DRY (PR #10, primeira etapa)

A tela **Configurações → Áudio e dispositivos** consulta backends de áudio
compilados e instalados na máquina usando CPAL. É possível selecionar
backend, entrada, saída e solicitar buffer de 64/128/256/512/1024 frames a
**48 kHz**. A seleção funciona no aplicativo desktop Tauri, não na
pré-visualização web.

**Backends disponibilizados no build padrão:** WASAPI (Windows); JACK/PipeWire-JACK e ALSA (Linux). JACK agora é compilado por padrão **somente no Linux**, com a biblioteca de desenvolvimento presente durante o build e a biblioteca cliente instalada no sistema. Se o servidor JACK não estiver funcionando, ele não oferecerá entradas/saídas. O aplicativo prefere JACK quando há entrada e saída válidas, mantém ALSA como fallback e não permite o dispositivo `null` (que descarta áudio). **ASIO no Windows continua opcional** (`cargo --features asio`). O app somente lista hosts realmente enumerados pelo CPAL. O formato
admitido nesta primeira versão é **F32 mono/multicanal a 48 kHz**.

### Fedora e guitarra pelo PipeWire-JACK

A interface USB reconhecida pelo Fedora (por exemplo HD-II) não precisa de driver
adicional nem de gravação de teste. Uma vez que JACK já funcione em outros aplicativos,
abra **Configurações → Áudio e dispositivos**, selecione **JACK**, use o par
`cpal_client_in` / `cpal_client_out` (nomes de portas virtuais do CPAL)
e selecione a entrada física da guitarra no **qpwgraph** ou deixe a conexão
automática se ela corresponder à interface correta. Conecte a saída JACK do
VTTRIG à saída analógica/fones corretos no qpwgraph. Não confunda a saída
digital `IEC958` com os fones analógicos.

O valor de **Buffer solicitado** no formulário vale para ALSA/WASAPI; em JACK,
o VTTRIG segue o buffer já definido pelo servidor PipeWire-JACK sem mudá-lo.
O motor ainda exige **48 kHz / F32**. O servidor pode conectar portas ao
dispositivo padrão, então confira o roteamento antes de aumentar o volume.

**Para compilar no Fedora:** tenha os pacotes `jack-devel` (ou
`pipewire-jack-audio-connection-kit-devel`) e `alsa-lib-devel`
presentes. O build Linux/Tauri habilita JACK automaticamente; não requer
`--features jack`. Instaladores anteriores a essa correção precisam ser
substituídos por um build/release novo para que JACK apareça. A CI não
comprova o roteamento real de hardware nem mede latência ou xrun.

Um botão explícito **Iniciar monitor DRY** abre a primeira entrada de áudio
(canal 1) e duplica a guitarra limpa na saída escolhida. A monitoração usa
um ring buffer de capacidade fixa sem lock entre os callbacks CPAL e um
ganho máximo conservador (0,12). Caso o host não aceite o buffer solicitado
ou a taxa/formato necessário, o app apresenta um erro, em vez de alegar que
conectou o dispositivo. **Não há início automático do monitor.**

**Cuidado:** abaixe o volume antes de iniciar e use fones ou monitores em
baixo nível. Não conecte o sinal de saída de volta à entrada, porque isso
pode causar microfonia. O processamento é **DRY** e não passa pelos pedais,
AmpHero, capturas NAM ou IR. NÃO é um amplificador digital utilizável nesta
fase; o DSP C++ ainda requer uma ponte em tempo real segura com o Tauri.

Fluxo de validação manual pós-merge: abra o **desktop Tauri no Windows 11** ou **Fedora**, selecione backend e dispositivos,
teste saída em nível mínimo, ligue/desligue, desconecte e reconecte a interface
para verificar a apresentação do erro e a necessidade de atualizar o
inventário. Testar buffers 64/128/256 conforme o driver permite e observar
dropouts/xruns. A CI valida **somente compilação e lógica**, não drivers
físicos e não ASIO; o comportamento acústico ainda exige hardware.

## O que funciona nesta primeira etapa

- **Amp Focus:** amplificador estilizado por CSS. Classificação heurística por nome de .nam em famílias *British, American, Stadium, Chime, Modern, Boutique*. Seletor manual corrige falsos positivos.
- **Pedais VTTRIG:** chassis padrão inspirado em stompboxes físicos, design próprio e cores por efeito: VTTCHORUS, VTTDELAY, VTTREVERB, VTTCOMP, VTTSUSTAIN e VTTGATE (amplificador NAM separado no cabeçote).
- LED animado refletindo o estado do bypass **visual**; footswitch com animação de pressionar; knobs ajustáveis, destaque do pedal selecionado; reorganização por drag-and-drop e adição/remoção.
- Presets locais com validação do grafo de efeitos, persistência entre recargas e parâmetros independentes por instância. A **ordem visual é a ordem do sinal**, inclusive efeitos repetidos e bypass individual; a conexão dinâmica Tauri → DSP ainda não existe.
- Interface desktop com suporte a redução de animações pelo sistema.
- Testes unitários e testes de interação Playwright (CI).

## Rodar no Fedora (interface web para desenvolvimento)

Pré-requisitos: Node.js 22+, npm.

```bash
git clone https://github.com/gmveratti/rea_guitar_nam.git
cd rea_guitar_nam
git switch main
npm install
npm run dev
```

Abra http://127.0.0.1:5173.

## Baixar aplicativo Linux pela GitHub Release

O workflow [VTTRIG Tauri Linux](https://github.com/gmveratti/rea_guitar_nam/actions/workflows/tauri-linux.yml) roda verificações em PRs e merges, mas **só gera AppImage x86_64 quando uma Release é publicada**.
Acesse [Releases](https://github.com/gmveratti/rea_guitar_nam/releases), abra a versão publicada e baixe o **AppImage** anexado.
A mesma execução também mantém o artefato `VTTRIG-Linux-x86_64` no Actions (retenção: 14 dias).

No Fedora, na pasta do download:

```bash
chmod +x *.AppImage
./VTTRIG*.AppImage
```

Se houver problema com FUSE no host, experimente executar o AppImage com `APPIMAGE_EXTRACT_AND_RUN=1`:

```bash
APPIMAGE_EXTRACT_AND_RUN=1 ./VTTRIG*.AppImage
```

**Estado atual dos instaladores:** o Tauri inclui o sidecar experimental
NAM/IR e aceita modelos locais, mas drivers, estabilidade, latência e áudio
com interface física ainda exigem homologação. Pedais sem DSP continuam
apenas visuais; confira a situação mais recente no início deste README.

### Gerar binário local no Fedora (alternativa)

Instale as [dependências Linux do Tauri 2](https://v2.tauri.app/start/prerequisites/#linux), Rust e Node.js, e execute:

```bash
npm install
npx tauri build --bundles appimage
```

O AppImage resultante fica em `src-tauri/target/release/bundle/appimage/`.

## Versão Windows x64 (PR #8)

O [workflow VTTRIG Tauri Windows](https://github.com/gmveratti/rea_guitar_nam/actions/workflows/tauri-windows.yml)
usa Windows 2022/MSVC para validar cada PR e merge, mas **só empacota o
instalador NSIS `.exe` quando uma Release é publicada**. Baixe o
`*-setup.exe` nos anexos da [Release](https://github.com/gmveratti/rea_guitar_nam/releases).
O artefato `VTTRIG-Windows-x64` também fica disponível no Actions por 14 dias.

Para testar, baixe o `*-setup.exe` e execute o instalador
no Windows 10/11 x64. **O instalador gerado pelo CI não é assinado
digitalmente**: o Windows SmartScreen poderá mostrar um aviso de editor
desconhecido. Verifique a procedência do arquivo pelo workflow do GitHub
antes de executá-lo. Não contorne políticas de segurança corporativas.

### Rodar pelo código-fonte no Windows

Pré-requisitos: Node.js 22+, Rust/MSVC C++ Build Tools e Microsoft Edge
WebView2, conforme [o guia oficial do Tauri](https://v2.tauri.app/start/prerequisites/#windows).

```powershell
git clone https://github.com/gmveratti/rea_guitar_nam.git
cd rea_guitar_nam
npm install
npx tauri icon src-tauri/icons/icon.png --output src-tauri/icons
npm run tauri dev
```

Para gerar o instalador localmente:

```powershell
npx tauri build --bundles nsis
```

Saída: `src-tauri/target/release/bundle/nsis/*-setup.exe`.

**Arquitetura:** o arquivo `src-tauri/tauri.windows.conf.json` adiciona
as opções exclusivas do Windows (`nsis` e `icons/icon.ico`). A configuração
Linux e seu AppImage não são alterados. O `.ico` é gerado a partir do PNG
VTTRIG existente pelo Tauri CLI, antes de compilar.

**Limite:** o instalador do Windows inclui o sidecar NAM/IR experimental e
usa os backends nativos disponíveis (por padrão, WASAPI). Ele não garante
ASIO nem baixa latência: testes físicos com interface, guitarra e modelos
reais ainda são necessários. Os pedais sem DSP implementado permanecem
visuais.

## Rodar desktop com Tauri

Instale Rust/Cargo e as dependências Linux para desenvolvimento Tauri 2, incluindo WebKitGTK 4.1, conforme o [guia oficial do Tauri](https://v2.tauri.app/start/prerequisites/#linux).

```bash
npm run tauri dev
```

Verificar frontend e testes:

```bash
npm run build
npm test
npx playwright install chromium
npm run test:e2e
```

## Roadmap

| Fase | Entrega | Estado |
|---|---|---|
| 0.1 | Tauri + React, skins, pedais VTTRIG, presets, LEDs e animações | Em validação |
| 0.2 | Engine nativa de áudio, PipeWire/JACK, I/O, bypass DSP real | Experimental: CLI NAM + IR mono em ordem livre; falta ligação Tauri → DSP |
| 0.3 | NAM A2 Lite/Full, loader, calibração e testes de modelos | CLI experimental de leitura; validação A2 e integração UI pendentes |
| 0.4 | Cabinet IR .wav / convolução e compensação de latência | IR mono via CLI experimental; estéreo, compensação e UI pendentes |
| 0.5 | DSP de chorus, delay, reverb, compressor e sustain | Pendente |
| 0.6 | Integração oficial TONE3000 OAuth, biblioteca e cache local | Pendente |
| 0.7 | Plugin CLAP/VST3 nativo para REAPER | Pendente |

## Organização

```text
src/                          # UI React + TypeScript
  components/AmpHero.tsx      # Amp adaptativo por família
  components/PedalFace.tsx    # Pedais VTT padronizados
  lib/ampSkins.ts             # Classificação por nome
  lib/pedals.ts               # Metadados, limites, ordem, validação
  lib/presets.ts              # Presets locais
  lib/signalChain.ts          # Contrato ordenado UI → motor (sem conexão ativa)
src-tauri/                    # Casca desktop e futuro host Rust
e2e/                          # Testes Playwright
```

**Motor DSP:** executável experimental separado da WebView já implementado para NAM/IR mono, com projeto de biblioteca compartilhável no roadmap, sem locks/alocação/log síncrono no callback de áudio. Primeiro alvo: Fedora + PipeWire/JACK + REAPER. Um plugin CLAP/VST3 requer entry point próprio; Tauri não é um VST.

## Fontes abertas e licenças

- [NeuralAmpModelerCore](https://github.com/sdatkinson/NeuralAmpModelerCore): motor NAM. Verificar compatibilidade A2 específica antes da integração.
- [NAM A2 / TONE3000](https://www.tone3000.com/blog/introducing-neural-amp-modeler-nam-architecture-2-a2): A2 Lite/Full, aberto.
- [CloudSeedCore](https://github.com/GhostNoteAudio/CloudSeedCore): candidato MIT para reverb.
- [Airwindows](https://github.com/airwindows/airwindows): candidato MIT para chorus e delay.
- [TONE3000 API](https://www.tone3000.com/api): futura integração oficial OAuth conforme [termos da plataforma](https://www.tone3000.com/api/terms).

O motor de áudio experimental já compila o **NeuralAmpModelerCore MIT como dependência externa fixada**. Os DSPs de chorus, delay, reverb, compressor e sustain ainda não foram integrados. Ao integrar, preservar todos os avisos de copyright e as licenças aplicáveis. Os chassis e nomes VTTRIG são identidades originais inspiradas na categoria de pedais físicos, sem reproduzir marcas/logotipos de fabricantes.

## Decisões técnicas de áudio e fontes open source

**Antes de integrar código DSP**, consultar [Pesquisa de DSP, comparação comunitária, licenças e arquitetura](docs/DSP_RESEARCH_AND_ARCHITECTURE.md), com candidatos por pedal, critérios de qualidade, plano de A/B e exigências de tempo real.

Referências prioritárias (candidatos, ainda não integrados):
- **VTTREVERB**: CloudSeedCore (MIT); Dragonfly (GPLv3) como referência sonora.
- **VTTDELAY**: Airwindows TapeDelay2 (MIT); CHOW Matrix (BSD-3-Clause) para múltiplas linhas, sujeito a revisão de dependências.
- **VTTCHORUS**: DaisySP Chorus (MIT); Airwindows StereoChorus (MIT) em comparações.
- **VTTCOMP / VTTSUSTAIN**: Airwindows ButterComp2 e Pressure5 (MIT) mais referência LSP Compressor (LGPLv3) e dinâmica própria.
- **NAM A2**: NeuralAmpModelerCore (MIT) com suporte A2 introduzido na série v0.5.x; testar A2-Lite/Full em runtime.

Não confundir interface de demonstração com processamento sonoro real. A escolha final dos algoritmos requer análise de licença, testes de áudio e profiling no Fedora.


## Experimento de áudio Gateway/NAM A2 (novo)

Consulte [engine/README.md](engine/README.md) para compilar o executável `vttrig-nam-jack` no Fedora. Ele usa o NeuralAmpModelerCore MIT que sustenta o Gateway, com commit da série v0.6.0 fixado e CMake separado. É um host **mono, 48 kHz, de blocos NAM e IR em qualquer ordem determinada pelo usuário**, com IDs/estados de bypass por instância e portas JACK sem autoconexão. A ordem é fornecida via CLI nesta etapa; a alteração ao vivo a partir do drag-and-drop Tauri permanece pendente, assim como pedais de chorus, delay, reverb e compressor. Build/CTest passaram na CI; processamento audível e latência requerem teste com interface física.

Referências de implementação adicional: [Gateway / NeuralAmpModelerPlugin](https://github.com/sdatkinson/NeuralAmpModelerPlugin) e [TONE3000 Plugin (MIT)](https://github.com/tone-3000/tone3000-plugin). O plugin TONE3000 inclui código aberto para organizar modelos, IR e cadeias, mas integra JUCE e outras dependências que precisam de análise de licença antes de reaproveitamento. O formato NAM A2 e o core são abertos; acesso aos serviços da API TONE3000 continua condicionado aos termos próprios.

## Diretrizes obrigatórias de código e testes de regressão

O **VTTRIG adota as 40 diretrizes de desenvolvimento do TaxUtil**, conforme
[AGENTS.md](AGENTS.md), com exemplos adaptados a Tauri, TypeScript, Rust,
C++, processamento de áudio e cadeia de efeitos em ordem livre. O documento
abrange princípios de código limpo, Package by Feature, modularidade, SOLID
sem overengineering, nomenclatura, tipagem, erros, dependências, Git/Issues,
revisão independente, segurança, performance, documentação, desenvolvimento
assistido por IA e **testes de regressão obrigatórios para bugs**.

As seções originalmente voltadas a Python, valores monetários e bancos de
dados permanecem como regras **condicionais**: não introduzem bibliotecas ou
funcionalidades fora do escopo do VTTRIG. A política de testes está em
[docs/TESTING.md](docs/TESTING.md), e a pesquisa de DSP/licenças em
[docs/DSP_RESEARCH_AND_ARCHITECTURE.md](docs/DSP_RESEARCH_AND_ARCHITECTURE.md).

- **Simplicidade, escopo e modularidade:** preferir a menor alteração correta,
  *Package by Feature*, tipagem forte, nomes claros, contratos explícitos,
  tratamento real de erros e nenhuma refatoração incidental.
- **Correções sempre com regressão:** reproduzir bug → criar teste que falha
  antes → corrigir causa-raiz → verificar o novo teste e os testes anteriores.
  Não apagar testes, reduzir asserts ou mudar comportamento só para passar CI.
- **Contrato cumulativo:** uma melhoria não pode quebrar outra já aprovada.
  Preservar presets existentes, versões do schema, dados de captura, bypass,
  parâmetros, compatibilidade de modelos e **ordem exata de efeitos escolhida
  pelo usuário**, independentemente da categoria.
- **Audio realtime:** pré-carregar modelos/IR e alocar buffers fora do callback;
  o thread de áudio não pode fazer I/O, locks, malloc, logs ou renderização.
  Reorganização ao vivo requer snapshot imutável e troca RT-safe entre blocos.
- **Revisão e evidências:** cada PR informa causa do bug, testes de regressão,
  resultados reais de build/unit/integration, impacto em licenças, eventuais
  mudanças de contrato e limitações pendentes. Não declarar testes não executados.
- **Reaproveitamento open source:** licenças, dependências transitivas e
  atribuições obrigatórias antes de copiar DSP de Airwindows/CloudSeed/DaisySP
  ou integrar NAM. Não incluir capturas privadas ou credenciais.

### Quality gate

Com dependências de Node, Rust/Tauri, CMake, JACK e Ninja instaladas:

```bash
make check
```

Esse comando centraliza o typecheck, Vitest, build frontend, rustfmt,
Clippy, Cargo tests e CMake/CTest do grafo nativo. A CI também executa
Playwright e constrói o Tauri Linux. O teste com guitarra/interface física,
latência e xruns deve ser reportado separadamente.

**Importante:** não faça merge com regressão conhecida ou teste obrigatório
falhando. O código em `main` só deve receber a mudança após validação.
