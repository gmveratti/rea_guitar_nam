# Homologação física do áudio VTTRIG

A CI compila o preview e roda testes DSP. Ela não abre sua interface USB,
não confirma rotas reais de áudio e não mede a latência física.

## 1. Antes de iniciar

Compile localmente de acordo com [README](README.md). Não use o binário
legado Tauri para esta homologação. Feche outros programas de guitarra
e reduza o volume de saída da interface para evitar picos e realimentação.
Use fones ou monitores conectados à interface selecionada.

```sh
python native/preview_session.py doctor
python native/preview_session.py run
```

Linux com PipeWire: se o JACK não aparecer ou for necessário escolher
explicitamente a camada de compatibilidade, feche o preview e execute:

```sh
python native/preview_session.py run --pipewire-jack
```

Não é necessário iniciar um servidor JACK separado quando PipeWire já
fornece a implementação JACK. O wrapper não instala nem altera drivers.
Se `pw-jack` não existir, utilize o lançamento normal ou instale os
pacotes apropriados à sua distribuição. No modo ALSA direto, outro app
pode não conseguir usar o mesmo dispositivo enquanto o preview estiver aberto.

Windows: utilize o driver ASIO oficial da interface, se instalado, ou
WASAPI. O SDK usado na compilação não instala o driver físico.

## 2. Execute o teste em ordem

| Teste | Resultado esperado |
| --- | --- |
| Selecionar driver e interface | Dispositivo aberto, sem erro de inicialização |
| Selecionar par de saídas e apertar Test na configuração | Tom audível nas saídas corretas |
| Tocar com entrada correta e cadeia vazia | Medidor de entrada ativo e guitarra limpa na saída |
| Carregar um NAM A2 local válido | Som processado sem login |
| Ativar IR local somente se necessário | Som de gabinete, sem duplicar captura Amp + Cab |
| Trocar NAM e voltar ao dry | Áudio continua, sem travar |
| Reconfigurar taxa e buffer | Valores efetivamente concedidos pelo driver |
| Fechar e reabrir, inclusive após desconectar interface | Recuperação sem bloquear indefinidamente |
| Abrir outro app de áudio depois de fechar preview | Interface liberada |

Comece em 48 kHz e 128 ou 256 amostras se disponíveis. Em JACK a taxa
e o quantum são controlados pelo servidor. Teste 44,1/96 kHz e 64 amostras
somente se suportados. Registre estalos, dropouts, CPU, perda de sinal
ou mudança de canal; não confunda latência do buffer com round trip.

## 3. Se não houver áudio

- Sem tom de teste: confira driver, interface, saída e volume antes de
  suspeitar do NAM.
- Tom funciona mas medidor não se move: confira entrada, canal, ganho
  físico, modo instrumento e roteamento do servidor.
- Medidor funciona mas a guitarra não sai: confira mute/tuner, saída,
  cadeia vazia e ganho. Desative direct monitoring ao verificar se o
  som ouvido realmente vem do software (respeitando o volume seguro).
- Dry funciona mas NAM não: confirme que o modelo é A2 suportado,
  formato válido e que a carga foi concluída. Teste sem IR.
- Funciona ao abrir, falha ao reabrir: capture relatório antes e após
  fechar o preview. No Linux, compare os clientes em wpctl e portas JACK.

## 4. Registre a execução

```sh
python native/preview_session.py doctor --report audio-before.json
# Execute os testes e feche o preview
python native/preview_session.py doctor --report audio-after.json
```

O comando doctor não abre streams, não toca, não grava, não reinicia
serviços, não muda configurações e não envia dados. Usa consultas
opcionais do SO com timeout; ferramentas ausentes não impedem o relatório.
Os arquivos são criados apenas quando solicitados e não são sobrescritos.
O relatório contém nomes de dispositivos e saída de comandos: revise antes
de compartilhar. Não anexe arquivos NAM, credenciais ou logs completos
sem revisão. A UI original também permite copiar/revelar seu log de diagnóstico.

Preencha um registro por driver:

- Commit VTTRIG e sistema operacional:
- Interface e versão do driver:
- Driver selecionado / entrada / saída:
- Taxa e buffer solicitados / efetivamente concedidos:
- Tom de teste / medidor de entrada / dry / NAM / IR:
- Troca de modelos / reabertura / liberação da interface:
- Estalos, CPU, latência medida (se houver), mensagens de erro:
- Resultado: aprovado / reprovado / não testado.

Não marque como homologado sem executar esses testes em hardware real.
