# VTTRIG — Identidade Visual e Design de Interface (`UI_DESIGN.md`)

## 1. Direção Estética
A interface do VTTRIG abandona a aparência genérica de "lista/cards de arquivos NAM" em favor de uma estética inspirada em **equipamentos físicos de guitarra** (referência funcional: AmpliTube 5, TONEX, Guitar Rig 6 e pedaleiras digitais modernas), com identidade visual, paleta e assets vetoriais 100% próprios da VTT Solutions.

## 2. Paleta de Estúdio VTTRIG
- **Fundo de estúdio:** Grafite escuro `#0E1116` (evita o preto chapado genérico).
- **Superfícies de chassis / painéis:** `#161B22` e `#1E242E` com bordas metálicas sutis.
- **Acento principal VTTRIG:** Âmbar/Dourado `#F59E0B` (iluminação de válvulas / painel clássico).
- **Indicadores de status reais:** LED esmeralda `#22C55E` / vermelho `#EF4444` / âmbar `#F59E0B` sincronizados diretamente ao estado `enabled` e `clipping` do motor de áudio.

## 3. Representação Física por Categoria (`VttrigGearArtwork`)
Todos os equipamentos são desenhados vetorialmente em JUCE 2D a partir da classificação automática do catálogo centralizado (`gear_catalog.hpp`):

1. **Amplificador Head (`ChassisType::Head`):**
   - Tolex texturizado na cor da família (preto Marshall/Mesa/5150, laranja Orange, creme/tweed, roxo/azul boutique);
   - Grade superior com padrão trançado, cantoneiras metálicas, logo **VTTRIG** e nome da família;
   - Faceplate metálico (dourado, cromado, preto escovado) com LED piloto aceso conforme `enabled` e badge honesto da arquitetura NAM (`A2-FULL`, `A2-LITE`, `A1`) + aviso `"SNAPSHOT"` (nunca simula knobs de EQ inexistentes na captura).
2. **Amplificador Combo (`ChassisType::Combo`):**
   - Painel superior de controle (estilo Blackface, Tweed, Vox ou JC) + grade inferior com cones de alto-falante visíveis em profundidade.
3. **Gabinete IR (`ChassisType::Cabinet`):**
   - Representação física 4x12, 2x12 ou 1x12 com cones circulares sob tela texturizada, cantoneiras de proteção e badge `"CAB IR"`.
4. **Stompbox Pedal (`ChassisType::Stompbox`):**
   - Carcaça metálica individual por efeito (Verde TS para `VTTDRIVE`, Preto Industrial para `VTTDISTORTION`, Prata/Vermelho para `VTTFUZZ`, Azul para `VTTCHORUS`, Roxo para `VTTREVERB`, Ciano para `VTTDELAY`, Dourado para `VTTCOMP`, etc.);
   - Jacks laterais, knobs rotativos desenhados no topo, **LED brilhante** ligado ao estado `enabled`, e **footswitch metálico 3D** clicável.

## 4. Diagnóstico de Gain Staging na UI
- Cada equipamento aberto no palco central (`BlockDetail`) exibe em tempo real o nível **IN dBFS → OUT dBFS**, alerta visual de clipping (`>= -0.5 dBFS`), classificação do equipamento (fabricante, família, confiança) e alerta quando uma captura `Amp + Cab` ou `Full Rig` já contém gabinete.
