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

### PR 1 · Interruptor (`#1737`)
- [x] `ftv_chave` → `pn_chave` (folhas do player)
- [x] `r2Valor` AJL_TOG → `pn_chave` (Ajustes)
- [x] `acChaveDes` → `pn_chave` (Sense, servidor)
- [x] `ajustes_ui_interruptor` → `pn_chave` (Editar perfil, Guia)
- [x] `pgInterruptor` → `pn_chave`, mantendo o cadeado
- [x] Conferir a largura das linhas com o interruptor maior
- [x] Antes e depois na TV

### PR 2 · Cartaz em foco (`#1738`)
- [x] `PN_CARTAZ` 1,10 → 1,08 (Grupo, amigo, Diário)
- [x] `posplay.c` 1,06 → 1,08
- [x] Biblioteca usa `FOCO_ZOOM` no lugar de `BIB_FOCO_ESCALA`
- [x] `NV_MV_FOCO_ROSTO` 1,15 → 1,16
- [x] Apagar `NV_FOCO_ESCALA`, `NV_FOCO_ESCALA_P`, `NV_BIB_FOCO_ESCALA` (sem uso)
- [x] Antes e depois na TV

### PR 3 · Botão em pílula (`#1740`)
- [x] `modal21_botao`: padding 26, 22 bold
- [x] `plrui_botao`: 60 → 56
- [x] `PLR_ACAO_H` 60 → 56 (`plr_botao_acetinado`, pausa, pular, pós-play)
- [x] `tfBotao`: 60/32 → 56/26
- [x] `acBotao`: letra 22 bold
- [x] `botao_pilula`: 72/56 → 56, letra 22 bold
- [x] `bt`: conferir padding e letra
- [x] Conferir cada tela que chama essas funções (sobra de 4–16 px)
- [x] Antes e depois na TV

### PR 4 · Foco (`#1741`)
- [x] Um seletor só: `ajustes_player_foco` lê `ajustes_foco_estilo()`
- [x] `bt` e `pn_pilula` na página obedecem ao Discreto
- [x] `pn_ilha` ligado em toda Ilha, folha e modal que usa `pn_*`
- [x] `modal21_botao`: sólido → papel branco
- [x] `gfx_foco_pintar` (grafite) → papel branco nas folhas do player
- [x] `botao_pilula`: destaque chapado → acetinado
- [x] `plrui_botao`: pílula de destaque → acetinado sobre o vídeo, branco em folha
- [x] Antes e depois na TV, com Claro e com Discreto

### Fora destas PRs (ainda sem decisão)
Fundo do app (#0D0D0D × #09060D × #080809), textos de 9–13 px nas prévias de Ajustes, linhas de lista (5 famílias) e abas (4 famílias). Ver 03, 04 e 06.

---

# Segunda rodada (decisão do dono, 31/12/2026)

Decidida sobre as pranchas «Decisão · Linha / Abas / Fundo / Estado / Selo / Letra / Canto / Margem / Gesto». As regras estão no `DESIGN.md` («Segunda rodada»). O antes e depois de cada uma está nas pranchas «Padronizado · …».

## O que muda no código

| Decisão | Hoje (fora da regra) | Muda para |
|---|---|---|
| Linha 64/84, canto 24 | `r2Linha` 64 passo 66 canto 16 (`ajustes_r2.inc:14-15,276`); `acLinha` 80/92 canto 20 (`ajustes_cena.h:13-14,88`); `PS_LINHA` 80/70, `PS_CAMPO` 84, `PS_FUNC` 62 canto 20 (`ajustes_r2_servicos.inc:97`); `TF_R_LINHA` 16 (`folhatv.h:35`); `AC_R` 26 | `PN_LINHA1` 64 / `PN_LINHA2` 84, `PN_CARTAO_R` 24 |
| Aba solta na página | `plrui_seg` com trilho e letra 19 na Biblioteca (`biblioteca.c`), episódios, social | `pn_aba` (44, `TXT_CB_20B`) |
| Segmentado em folha | `aj2Seg` 53/63 (`ajustes_ux_desenho.inc:1307`); `ftv_abas` letra 22/23 (`folhaplr.c:136`); `plrui_seg` letra 19 | um segmentado: item 44, trilho 54, letra 20 bold |
| Estado: um trio | `STATUS_GREEN/YELLOW/RED`, `V3_OK/ERRO`, `GREEN`, `MINT`, `AMBER`, `GOLD` (como estado), `FLOW00_E21_OK` — usos em 01 §7 | `PRESSURE_OK/WARN/CRIT`; sobre foco branco `FOCO_CLARO_*` |
| Selo do DESIGN.md em Detalhes e Guia de addons | `badge_desenhar` 28/21 em `detail.c`; `chip` 42/26 em `addonguia.c:158` | 30, pílula, 16/600, padding 14. Os outros selos ficam |
| Letra ≥ 14 fora da prévia | `TXT_AJ_MINI12` em `desempenho.c`, `diagnostico_ilha.inc`, `ajustes_ux_guia.inc`; `TXT_VOD_13M/13B` em `guiapecas.c`, `tecladocel.c`, `ajustes_pecas.inc`; `TXT_MONO13` em `registro_*.inc` | 14 (`TXT_PAPEL_MIN`). `ajustes_ux_previa.inc` e `estreia21_ui_previa.inc` ficam |
| Canto do cartaz segue o ajuste | Biblioteca `NV_R_TILE` 20 (`biblioteca.c:5962,6594`); `PN_CARTAZ_R` 16 e `pn_cartaz_raio`; `bt_ergue` com `NV_R_CARD` no Cinema | `ajustes_raio_poster_px()` |
| Margem 120/104 · 96 | `NV_MARGEM_X/Y` 80/60 no Guia de TV (`guia.c:133-134`), Diagnóstico (`diagnostico.c:2589-3241`), Agenda, Addons, lembrete; `NV_SP_TV_SAFE` 48 no Hub (`aiostreamsui.c:201`), Biblioteca, Grupo, Companion, Farol | página com menu `NV_CONTENT_PAD` 120 à esquerda e `NV_LEGACY_CONTENT_RIGHT` 104 à direita; tela cheia 96. Conferir cada tela antes: algumas usam 48 como respiro interno, não como margem |
| Gesto parado | `pn_pose` sobe `NV_MV_FOCO_LIFT` (`padrao_nuvio.h:171`); `bt_ergue` sobe e anda 9 px (`detail_troca.inc:221-237`) | sem subida nem passo; cartaz só escala 1,08 |
| Discreto 4 px | `pn_foco` +2 px (`padrao_nuvio.h:196`); `plrui_cresce`/`tfCresce` até 6% (`folhatv.h:290-294`) | branco 17%, 4 px maior, em toda peça |

## Lista de tarefas

### PR 5 · Linha de lista (`#1742`)
- [x] `r2Linha` → 64 sem passo extra, canto 24
- [x] `acLinha` → 64/84, canto 24
- [x] `PS_*` (Serviços) → 64/84, canto 24
- [x] `TF_R_LINHA` e `AC_R` → 24
- [x] Antes e depois na TV

### PR 6 · Abas e segmentados (`#1743`)
- [x] Biblioteca: filtros viram `pn_aba`
- [x] Um segmentado de folha (44 / trilho 54 / letra 20) no lugar de `aj2Seg`, `ftv_abas` e `plrui_seg`
- [x] Antes e depois na TV

### PR 7 · Estado (`#1744`)
- [x] Trocar `STATUS_*`, `V3_OK/ERRO`, `GREEN`, `MINT`, `AMBER`/`GOLD` de estado pelo trio `PRESSURE_*`
- [x] Ilha, Hub, Equipamento, Sala conferidos

### PR 8 · Selos de Detalhes e Guia de addons (`#1745`)
- [x] Detalhes: selo 30 / 16/600 / padding 14
- [x] Guia de addons: `chip` 42/26 → o mesmo selo

### PR 9 · Letra mínima (`#1746`)
- [x] 13 px → 14 fora das prévias (lista acima)

### PR 10 · Canto do cartaz (`#1748`)
- [x] Biblioteca, peças padrão e Cinema passam a ler `ajustes_raio_poster_px()`
- [x] Mudar o ajuste e ver todas as telas acompanharem

### PR 11 · Margem (`#1749`)
- [x] Guia de TV, Diagnóstico, Agenda, Addons: 80/60 → 96 (tela cheia) ou 120 esq. · 104 dir. (página)
- [x] Hub: 48 → 120 esq. · 104 dir.
- [x] Apagar `NV_MARGEM_*` e o uso de `NV_SP_TV_SAFE` como margem de tela

### PR 12 · Gesto do foco (`#1747`)
- [x] `pn_pose` sem subida
- [x] `bt_ergue` sem subida e sem passo de 9 px
- [x] Discreto 4 px em `pn_foco`, `plrui_cresce`, `tfCresce`

### PR 13 · Biblioteca em lista (`#1750`, `#1767`)
- [x] Lista + prévia rica à direita, fundo na arte borrada do título em foco
- [x] Sessão no cartaz: barra na borda do cartaz, quanto falta + termina às, melhor fonte em selos de contorno
- [x] Assistido = check + data; selo de check em vidro no cartaz; sai «Watched» verde
- [x] Foco Claro = papel branco; Discreto = branco 17% + capa 1,08
- [x] Cascata da prévia, cartaz e fundo assentando, barra enchendo — provar quadro a quadro na TV
- [x] Campos sem dado somem

### PR 13b · Biblioteca: cabeçalho, grade, fundo, Coleções e Listas (`#1752`, `#1764`, `#1767`, `#1773`, `#1775`)
Alvo: pranchas «Lote 3 · Grade e fundo / Collections (Pilha) / Lists (Linha e prévia)» (regra no `DESIGN.md`). Cabeçalho já existe (`desenhaPilulaTv`, `biblioteca.c:5025`): manter seta + ícone, conferir que nada tem contorno.
- [x] Source "All" com ícone de camadas sem pílula, mesclado no fundo, ao lado do relógio
- [x] Grade: 7 × 208×312, passo 248 × 420, título 20 embaixo, selo da origem, "Filme · ano" no foco
- [x] Ajuste "Fundo da Biblioteca": Preto / Arte do foco (fábrica) / Cor de destaque (`fundo_ajustes`, `fundo.c:465`)
- [x] Coleções em Pilha, contagem embaixo do nome, sem placa
- [x] Listas em linha 84 + prévia com dono, privacidade, descrição, números, assistidos e quatro cartazes; campo sem dado some

### PR 14 · Menu que sai do botão (`#1753`, `#1767`)
Alvo: a prancha «Lote 3 · Menu do filtro» (regra no `DESIGN.md`). Base no código: o painel de origem ancorado na pílula (`desenhaOrigensPilula`, `biblioteca.c:7567`; medidas `BIB_ORP_*`, `:361-374`). Vira uma peça comum (`pn_menu`) usada por todos os seletores da Biblioteca.

| Ponto | Hoje (painel de Origem) | Prancha (alvo) |
|---|---|---|
| Lugar na TV | preso na borda direita da tela (`tvOrig`) | embaixo da pílula que abriu, alinhado à esquerda dela |
| Ponta | não tem | 18 px, apontando para a pílula |
| Material | sólido `glass-solid`, sem desfoque, sombra 0 24 48 70% | vidro com desfoque 40 (o do menu de contexto); sólido só com "Vidro" desligado; sombra 0 24 60 55% |
| Contorno | não tem | não tem |
| Canto / largura | `NV_R_PANEL` / 400 fixa | 28 / mínima 340, cresce com o texto |
| Rótulo | «Origem» caption 16, apagado | 14/600 caixa alta espaçado, apagado |
| Linha | 76 (passo 80), canto `NV_R_TILE` | 64, canto 20, letra 22/500 (linha 64 da 2ª rodada) |
| Foco | `NV_C_BIBLIO_ROW_SOLID` com sombra | papel branco no lugar; Discreto 17% |
| Escolhido | marca/logo da origem, nome em negrito | check à direita + valor em 600 |
| Véu | 42% | 35% |
| Abrir | fade 160 ms + desce 12 px | cresce do ponto da pílula: escala .86→1 + 8 px, 340 ms na mola; opacidade 220 ms |
| Fechar | fade | recolhe para a pílula em 200 ms |
| Ordenar / Tipo / Exibição | OK cicla no próprio seletor (`:3884-3887`) | OK abre o menu |

- [x] `pn_menu` comum (vidro, ponta, linhas, check, mola de abrir/fechar)
- [x] Origem/Fontes passam ao `pn_menu` (logo da origem fica à esquerda da linha)
- [x] Ordenar, Tipo, Gênero, Assistidos abrem o `pn_menu` em vez de ciclar
- [x] Medir o desfoque 40 na C9 e na TCL com a grade atrás (o painel é sólido hoje de propósito, «sempre sólido, 0 blur» na prancha B2-02); se não aguentar, sólido na TV fraca, sem mudar o resto
- [x] Abrir e fechar provados quadro a quadro contra a prancha

### PR 15 · Balão de dica (`#1755`)
Alvo: a prancha «Biblioteca · Dica do Source» (regra no `DESIGN.md`). Não existe peça parecida no código; a mais próxima é o aviso em pílula do lembrete (`glemDesenharAvisoPill`, `guialembrete.c:527`), sem ponta. A "vez só" segue o padrão das apresentações (`dados_gravar`, `pipintro.c:9-11`).
- [x] `pn_dica` comum: vidro e ponta do `pn_menu`, ícone 48, título 22/600, frase 19; ancorada numa peça
- [x] Marca por dica no arquivo de dados; um balão por vez
- [x] Entra 900 ms após a tela assentar, fica 6 s, recolhe para a peça; qualquer tecla fecha; não pega o foco
- [x] Primeiro uso: «All» do Source na Biblioteca; foco no «All» recolhe o balão e abre o menu no mesmo ponto
- [x] Provar entrada e saída quadro a quadro contra a prancha

## Fundo: estudo antes da decisão

O dono quer o fundo padronizado em **dois modos**, escolhidos no ajuste:
1. **Preto:** um preto só para o app inteiro (hoje #0D0D0D, #080809 e #09060D convivem).
2. **Na cor de destaque:** a malha de luzes do fundo dos Ajustes (`fundo_ajustes`, `fundo.c:465`), com base `AJ_FUNDO_BASE` #120A12, luzes `AJ_FUNDO_ESQ` #2A1027, `MEIO` #4A1C3E, `VIOLETA` #1E1538, `AZUL` #162238 e véu `AJ_FUNDO_VEU` 55%, girando para o matiz da cor de destaque (`giraLuz`). Hoje só os Ajustes têm esse modo («Fundo na cor de destaque», desligado de fábrica).

Antes de decidir, ver em três tipos de tela:
- [ ] **OLED** (LG C9): preto real; conferir se #0D0D0D e #080809 se distinguem e se a malha mostra degraus.
- [ ] **LED sem escurecimento local**: preto vira cinza; conferir se o preto «lavado» some contra a moldura e se a malha ainda lê.
- [ ] **Mini-LED**: halo em volta do foco branco e do texto; conferir se o fundo preto acende manchas.
- [ ] Para cada tela: Home, Ajustes, Biblioteca e Detalhes, nos dois modos, com foco Claro e Discreto, foto da TV no escuro com a mesma exposição.
