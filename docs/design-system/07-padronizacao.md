# 07 · Padronização (decisão do dono, 31/12/2026)

As quatro decisões abaixo foram tomadas sobre as pranchas «Decisão · Botão / Foco / Interruptor / Cartaz», que comparam o código de hoje com cada opção em telas reais. Elas já estão no `DESIGN.md` (regra «Padronização») e na seção do mesmo nome em `.impeccable/design-full.md`. Este arquivo diz **o que muda no código**. Os nomes e linhas vêm de `04-componentes.md` e `05-foco-e-movimento.md` (snapshot `399fe1e0e`).

Ordem de trabalho: uma decisão por PR para a `integracao/2.1`, da menor para a maior. Cada PR mostra o antes e o depois na TV.

## 1. Interruptor: um só, 64×36 neutro

Referência: `pn_chave` (`padrao_nuvio.h:301`, `PN_CHAVE_W/H` 64×36, botão 28, folga 4).

| Hoje | Onde | Muda para |
|---|---|---|
| `ftv_chave` 58×32 | `folhaplr.c:75`; folhas do player (legendas, faixas, central) | `pn_chave` |
| `r2Valor` (AJL_TOG) 52×30 | `ajustes_r2.inc:394-401` | `pn_chave` |
| `acChaveDes` 52×30 | `ajustes_cena.h:146`; `ajustes_sense.inc`, `srvsetup_pagina.inc` | `pn_chave` |
| `ajustes_ui_interruptor` 52×30 na cor de destaque | `ajustes_ux_desenho.inc:1287`; `perfisedit.c`, `guiav5ui.c`, `guiasetup.inc` | `pn_chave` |
| `pgInterruptor` 56×32 verde | `ajustes_tri_pagina.inc:1269` | `pn_chave`; o cadeado de `l->trava` continua |

Cuidado: o interruptor fica dentro da linha. A linha pode precisar de mais 4–6 px de largura útil à direita.

## 2. Cartaz em foco: 1,08; rosto 1,16

Referência: `FOCO_ZOOM 0.08` (`focoprof.h:17`) e `MOVF_FOCO_ROSTO 1.16` (`movfoco.h`).

| Hoje | Onde | Muda para |
|---|---|---|
| `PN_CARTAZ 1.10` | `padrao_nuvio.h:77`; `gruponovo.inc:117`, `amigoperfil.c:790` | 1,08 (`1+FOCO_ZOOM`) |
| `NV_FOCUS_SCALE 1.06` | `posplay.c:1186` | 1,08 |
| `BIB_FOCO_ESCALA 0.08` (constante própria) | `biblioteca.c:478` | usar `FOCO_ZOOM` |
| `NV_MV_FOCO_ROSTO 1.15` | `motion_nuvio.h` | 1,16 (igual a `MOVF_FOCO_ROSTO`) |
| `NV_FOCO_ESCALA .09`, `_P .14`, `NV_BIB_FOCO_ESCALA .02` | `layout.h:823-824,1078` (sem uso) | apagar |
| Palco 1,3 | `layout.h:438` | não muda: é o tamanho do cartaz central, não o foco |

## 3. Botão em pílula: 56 ação, 44 fino

Referência: `pn_pilula` / `pn_botao` (`padrao_nuvio.h:254-298`): 56 com padding 26 (22 com ícone), 44 com padding 18 (16 com ícone), rótulo `TXT_CB_22B` / `TXT_CB_20B`, ícone 22 / 19.

| Hoje | Altura | Onde | Muda para |
|---|---|---|---|
| `bt` (Detalhes, Cinema B) | 56/44 | `detail_troca.inc:275` | já está certo; só confirmar padding e letra |
| `modal21_botao` | 56, padding 28, letra 22/500 | `modal21.c:153` | padding 26, 22 bold |
| `plrui_botao` | 60, padding 28, letra 21 | `plrui.c:252-287` | 56 |
| `plr_botao_acetinado`, `ptvBotao`, `pularTV`, `posplayBotaoP5b` | 60 (`PLR_ACAO_H`) | `plracao.h:12`, `pausao_tv.inc`, `player.c`, `posplay.c` | 56 |
| `tfBotao` | 60, padding 32 | `folhatv.h:36,193` | 56, padding 26 |
| `acBotao` | 56, letra 21 | `ajustes_cena.h:15,100` | 56, letra 22 bold |
| `botao_pilula` | 72 / 56, letra 25 | `botoes.h:32-33`, `botoes.c:176` | 56, letra 22 bold; o primário se distingue pelo foco |
| Dock (`dkPilula`, `dp_acao`) | 48 | `avisos.c`, `dockpapel.h` | fica de fora: é a peça da Dock, não botão de página |

Este é o PR de maior risco de layout: telas com botão de 60 ou 72 vão ter 4–16 px sobrando. Conferir cada tela onde a função é chamada.

## 4. Foco por tipo de peça, obedecendo o «Estilo do foco»

| Peça | Material | Hoje fora da regra |
|---|---|---|
| Botão na página e sobre o vídeo | acetinado da arte (`movfoco_acetinado`) | `botao_pilula` (destaque chapado), `plrui_botao` (pílula de destaque / grafite) |
| Tudo dentro de Ilha, folha e modal; linha de lista; cartão | papel branco (`pn_foco` / `foco_papel`) | `modal21_botao` (sólido `GLASS_FG`), `gfx_foco_pintar` (grafite `#F3F5F7`), `pn_*` fora de `pn_ilha` (cai no acetinado) |
| Discreto | branco 17%, 4 px maior | `bt` e `pn_pilula` na página ignoram o ajuste |

O que muda na estrutura:
- Um seletor só: `ajustes_foco_estilo()`. `ajustes_player_foco` deixa de ser um segundo modo e passa a ler o mesmo valor (`app.c:15292`).
- `pn_ilha` passa a ser ligado por toda Ilha, folha e modal que usa `pn_*`, não só por 3 funções (`travaespera.inc`, `travanova.inc`).
- `gfx_material_tv(GFX_MAT_FOCO)` passa a pintar o papel branco.

Não mexe: teclado (regra própria), cartaz (cresce, não acende), Dock.

## Lista de tarefas

Marque `[x]` quando o PR entrar na `integracao/2.1` e anote o número. Uma decisão por PR, nesta ordem. Antes de começar cada uma, confira as linhas citadas no código atual: elas andam.

### PR 1 · Interruptor
- [ ] `ftv_chave` → `pn_chave` (folhas do player)
- [ ] `r2Valor` AJL_TOG → `pn_chave` (Ajustes)
- [ ] `acChaveDes` → `pn_chave` (Sense, servidor)
- [ ] `ajustes_ui_interruptor` → `pn_chave` (Editar perfil, Guia)
- [ ] `pgInterruptor` → `pn_chave`, mantendo o cadeado
- [ ] Conferir a largura das linhas com o interruptor maior
- [ ] Antes e depois na TV

### PR 2 · Cartaz em foco
- [ ] `PN_CARTAZ` 1,10 → 1,08 (Grupo, amigo, Diário)
- [ ] `posplay.c` 1,06 → 1,08
- [ ] Biblioteca usa `FOCO_ZOOM` no lugar de `BIB_FOCO_ESCALA`
- [ ] `NV_MV_FOCO_ROSTO` 1,15 → 1,16
- [ ] Apagar `NV_FOCO_ESCALA`, `NV_FOCO_ESCALA_P`, `NV_BIB_FOCO_ESCALA` (sem uso)
- [ ] Antes e depois na TV

### PR 3 · Botão em pílula
- [ ] `modal21_botao`: padding 26, 22 bold
- [ ] `plrui_botao`: 60 → 56
- [ ] `PLR_ACAO_H` 60 → 56 (`plr_botao_acetinado`, pausa, pular, pós-play)
- [ ] `tfBotao`: 60/32 → 56/26
- [ ] `acBotao`: letra 22 bold
- [ ] `botao_pilula`: 72/56 → 56, letra 22 bold
- [ ] `bt`: conferir padding e letra
- [ ] Conferir cada tela que chama essas funções (sobra de 4–16 px)
- [ ] Antes e depois na TV

### PR 4 · Foco
- [ ] Um seletor só: `ajustes_player_foco` lê `ajustes_foco_estilo()`
- [ ] `bt` e `pn_pilula` na página obedecem ao Discreto
- [ ] `pn_ilha` ligado em toda Ilha, folha e modal que usa `pn_*`
- [ ] `modal21_botao`: sólido → papel branco
- [ ] `gfx_foco_pintar` (grafite) → papel branco nas folhas do player
- [ ] `botao_pilula`: destaque chapado → acetinado
- [ ] `plrui_botao`: pílula de destaque → acetinado sobre o vídeo, branco em folha
- [ ] Antes e depois na TV, com Claro e com Discreto

### Fora destas PRs (ainda sem decisão)
Fundo do app (#0D0D0D × #09060D × #080809), textos de 9–13 px nas prévias de Ajustes, linhas de lista (5 famílias) e abas (4 famílias). Ver 03, 04 e 06.
