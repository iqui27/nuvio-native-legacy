# Nuvio — Design System no código: Espaço, forma e layout

Snapshot: `src/` e `docs/` (integracao/2.1, 399fe1e0e). Todas as citações são `arquivo:linha` relativas a `src/` (ou `docs/`). Contagens "n×" = ocorrências da palavra no `src` (`*.c`, `*.h`, `*.inc`), **incluindo a definição**. Valores em px da tela virtual de 1080p, salvo indicação.

## Resumo

1. A tela virtual é 1920×1080 (`layout.h:22-23`); camadas "ampliadas" desenham em 1920/s × 1080/s e o gfx multiplica por s (`escala.h:1-8`, `gfx.c:306-309`). Na 2.1 o fator efetivo é 1,0 ou 1,15 (só TPK), e o resto é "degrau de texto" inteiro (`ajustes.c:4602-4610`, `uisizing.h:15-18`).
2. Margens de página: conteúdo à esquerda = `ajustes_conteudo_x()` = rail fixa + `NV_CONTENT_PAD` 120; direita = `NV_LEGACY_CONTENT_RIGHT` 104 (`layout.h:124-131`, `tela21.h:12-13`, `ajustes.c:5933-5936`). Safe area literal 80/60 (`layout.h:239-240`) e `NV_SP_TV_SAFE` 48 (`nv_tokens.h:85`) coexistem.
3. Folhas da TV: larguras 640/760/840/992 (`folhatv.h:29-32`), recuo 32, corpo a 84, botão 60, raio de linha 16, ancoradas a 48 da direita e 31 do topo (`modal21.h:42-44`).
4. Padrão Nuvio (`padrao_nuvio.h:73-83`): botão 56, aba/filtro 44, linha 64/84, cartão r24, cartaz r16, vão 12, chave 64×36.
5. Raios reais usados: 8, 12, 16, 20, 24, 28, 30, 32, 36, 40 e pílula (tokens `$r-*`), mais literais soltos (10, 14, 18, 22, 26). Muitas constantes de `layout.h` (Busca, Detalhes `NV_DETW_*`, Biblioteca `NV_BIB_*`, hero) **não têm consumidor** (lista em Divergências).

---

## 1. Moldura da tela

### 1.1 Resolução virtual e escala

| Item | Valor | Citação |
|---|---|---|
| Base virtual | `NV_TELA_BASE_W` 1920, `NV_TELA_BASE_H` 1080 | `layout.h:22-23` |
| TV (sem `NV_TOUCH_UI`) | `NV_TELA_W/H` = a base | `layout.h:29-31` |
| Touch/desktop | `nv_layout_w/h` (aresta curta virtual 1080, proporção física preservada) | `layout.h:25-28, 34-37` |
| Janela desktop | 1280×800, ponto de quebra 1000, escala 1,5 | `layout.h:45-48` |
| Pixels do alvo por unidade | `telaRealW / NV_TELA_W` (1 em 1080p, 2 em 4K) | `gfx.c:283` |
| Tela virtual de camada ampliada | `NV_VTELA_W = real_w / gfx_escala_ui()`, idem H | `escala.h:29-30` |
| `gfx_escala_ui` | produto interface × texto (`escUi * escTxt`) | `gfx.c:308` |
| Faixa aceita de `escUi` / `escTxt` | 0,8–2,0 / 0,8–1,5 (fora disso, 1,0) | `gfx.c:306-307` |
| Fatores da opção "Tamanho da interface" | `{1.0, 1.2, 1.3, 1.5, .8, .85, .9, 1.15}`; índice 8 = automático | `uisizing.h:10, 16` |
| Automático | `<= 43"` → 1,15; senão 1,0; sem informação → 1,0 | `uisizing.h:11-14`, `ajustes.c:4572-4588` |
| Valor efetivo hoje | `ajustes_tamanho_ui()`: `NV_TPK` e modo 7 → 1,15; senão 1,0 | `ajustes.c:4625-4631` |
| Regra de inteiros (degrau de texto) | letra troca de corpo, sempre inteiro (`floorf(corpo+mais+.5)`); abaixo de 14 e a partir de 80 não muda; `k` máx 1,3 | `uisizing.h:46-58`; `ajustes.c:4602-4610` |
| `ESCALA_SE_COUBER` | amplia só se o cartão couber com 16 px de folga por borda | `escala.h:50-58` |
| `escala_min(m)` | `gfx_escala_txt() * max(piso, escala_ui_base)` | `escala.h:43-47` |
| Menu/Dock da TV | escala fixa 0,9 (`NV_MENU_ESCALA_BASE`) | `menu.c:93`; `layout.h:136-140` |

Observação: o comentário de `ajustes.c:4602-4610` diz "nada é ampliado" na 2.1, enquanto `gfx.h:630-645` e `escala.h:1-8` descrevem a ampliação por 1,2/1,3/1,5. As duas coexistem no código (ver Divergências).

### 1.2 Safe area e margens por tela

| Constante | Valor | Citação |
|---|---|---|
| `NV_MARGEM_X` / `NV_MARGEM_Y` (HIG tvOS: 80 laterais, 60 topo/base) | 80 / 60 | `layout.h:239-240` (14× / 12× em uso) |
| `NV_SP_TV_SAFE` (token `$sp-tv-safe`) | 48 | `nv_tokens.h:85` |
| `NV_CONTENT_PAD` (esquerda; prancha MM6l2, dono 14/12/2026; "era 104") | 120 | `layout.h:131` |
| `NV_LEGACY_CONTENT_RIGHT` (direita) | 104 | `layout.h:126`; `NV_HOME_SAFE_RIGHT` = o mesmo (`layout.h:731`) |
| `NV_HOME_TEXT_GUTTER` | 24 | `layout.h:732` |
| `NV_LEGACY_RAIL_W` / `NV_LEGACY_CONTENT_X` | 144 / 248 | `layout.h:124-125` (sem consumidor) |
| Rail do menu: borda Moderna | 48 + 88 × 1,20 = 153,6 | `layout.h:141-142` |
| Rail do menu: borda Padrão | 88 | `layout.h:143` |
| Vão rail → conteúdo | 64 | `layout.h:144` |
| `ajustes_rail_largura_fixa` | borda × escala + 64 − 120; 0 se Dinâmica, rail recolhida ou menu no topo | `ajustes.c:5942-5954` |
| `ajustes_conteudo_x` (TV) | rail_fixa + `NV_CONTENT_PAD` | `ajustes.c:5933-5936` |
| `T21_SAFE_L/R/T/B` | `ajustes_conteudo_x()`, real_w − 104, 60, real_h − 60 | `tela21.h:12-15` |

| Tela | Margens (esq / dir / topo / base) | Citação |
|---|---|---|
| Home (layout clássico, M6 desligado) | esq `ajustes_conteudo_x()` (`ANC`); dir `NV_HOME_SAFE_RIGHT` 104 | `home.c:1144-1151`; `layout.h:731` |
| Home com `NUVIO_M6` | esq `M6_X` 120; dir `M6_X_DIR` 1800 (= 120 de margem); cabeçalho da fileira em y 560, cartões em y 614 (560+54); nada de texto abaixo de y 1032 | `homem6.h:57-63`; `homem6.c:96-98` (M6 só liga com a variável de ambiente) |
| Home, topo do 1º título de fileira | `NV_SHELF_TOP` 518 | `layout.h:336` |
| Detalhes (coluna de conteúdo) | esq `NV_DETW2_X` 96; gutter das fileiras `NV_DETP_X` 96; base do bloco `NV_DETW2_BASE`/`NV_DET21_FIM` 1048 (1080 − 32) | `detail.h:183, 320-321, 331` |
| Ajustes (TV, layout em blade) | x0 = `max(48, ajustes_conteudo_x())` com rail, senão 48; xFim = 1920 − 48; topo 120, altura 880 | `ajustes_tri_desenho.inc:37-39, 40-48, 49-56, 34-35` |
| Ajustes (outros caminhos) | `ajPaginaTopo` 112; `ajPaginaMargem` 40 (retrato 48) — divididos por `ajustes_tamanho_ajustes()` | `ajustes.c:266-267` |
| Biblioteca | área = `ajustes_area_conteudo(NV_CONTENT_PAD, NV_LEGACY_CONTENT_RIGHT, …)`; base da grade `real_h − NV_SP_TV_SAFE` na TV | `biblioteca.c:1000-1005, 242` |
| Busca | margem `BU_MARG` 96 (48 no telefone) | `busca.c:106, 159` |
| Player (OSD) | `PLR_MARGEM` 96 (= `PLR_PAD_X`); `PLR_PAD_Y` 48; barra em y = `NV_VTELA_H − PLR_ACAO_TRILHO` (180 → y 900) | `player.c:389-397`; `plracao.h:14` |
| Player (`NV_PLAYER_OSD_*`) | margem = `NV_ILHA_MARGEM_D` 64; barra a 178 da base; seek a 120; vão de fileira 38; botão 68; título 36 | `playerosd.h:6-12` |
| Relógio/Ilha na TV | topo `REL_TOPO` 35; altura `REL_H` 56; margem direita `REL_MARGEM_D` 48; padding `REL_PAD` 18; borda direita do avatar 1854 | `relogiocap.h:20-29`; `ilha.c:1236-1238` |
| Relógio/Ilha fora da TV | topo `NV_ILHA_Y` 32; altura `NV_ILHA_H` 60 (aberta 64); margem direita `NV_ILHA_MARGEM_D` 64; repouso 190; texto máx 760 | `layout.h:778-787`; `ilha.c:1236-1238` |
| Barra de topo (menu "topo") | `NV_CHROME_EDGE` 64, `NV_CHROME_TOP` 32, `NV_CHROME_H` 60, inset 6 | `layout.h:778-781`; `menu.c:2047-2049` |
| Dock (painel do menu na TV) | painel em x 38, y 38, largura 355, raio 40; cabeçalho 120; linha 79; pílula 74; padding 18; ícone 28 | `menu.c:1197-1211` |
| Folhas da Ilha | direita 48 (`MODAL21_FOLHA_MARGEM`), topo 31 (`MODAL21_FOLHA_TOPO_PX`) | `modal21.h:42-44`; `folhatv.h:243-246` |
| Folha genérica (não TV) | `NV_FOLHA_MARGEM` 24 nos três lados; pad 40 | `layout.h:746-747` (`T21_SHEET_MARGIN/PAD`, `tela21.h:16-17`) |

---

## 2. `src/layout.h` — constantes e helpers

Cada grupo: o que significa. "Em uso" indica se há consumidor fora do próprio `layout.h`.

| Grupo | Constantes (valor) | Significado | Em uso | Linhas |
|---|---|---|---|---|
| Tela | `NV_TELA_BASE_W/H` 1920/1080; `NV_TELA_W/H` | tela virtual | sim | 22-31 |
| Desktop | `NV_DESKTOP_WINDOW_W/H` 1280/800; `BREAKPOINT` 1000; `SCALE` 1,5; `AJUSTES_DENSIDADE` .78; `SIDEBAR_W` 336; `TOOLBAR_H` 84 | geometria em pontos de janela | parcial (`NV_DESKTOP_SCALE` sem uso) | 45-59 |
| Helpers | `layout_window_units/x/y`, `layout_rolagem_livre`, `layout_scroll_delta`, `layout_scroll_assentar`, `layout_desktop_ativo`, `layout_tv_ativo` | conversão janela→layout, rolagem com ressalto visual, detecção de plataforma | sim | 52-103 |
| Insets de sistema | `nv_inset_e/t/d/b` (0 nos alvos sem inset) | arte pode passar por baixo; chrome e texto não | sim | 107-116 |
| Rail/conteúdo | `NV_LEGACY_RAIL_W` 144, `NV_LEGACY_CONTENT_X` 248, `NV_LEGACY_CONTENT_RIGHT` 104, `NV_CONTENT_PAD` 120, `NV_MENU_*` | recuos de conteúdo e rail do menu | sim (menos os dois primeiros) | 124-144 |
| Hero | `NV_HERO_CHEIO_H` 1080, `NV_HERO_COPY_GAP` 40, `NV_HERO_COPY_LINHA` 16, `NV_AMIGOS_HERO_H` 36, `NV_LOGO_HERO_CHEIO_MAX_W` 640, `NV_LOGO_HERO_H` 200, `NV_LOGO_HERO_MAX_W` 440, `NV_HERO_SIN_W` 640, `NV_LD_HERO_*` 30/26/24 | bloco de texto do destaque | misto | 171-331 |
| Hero (posições absolutas) | `NV_HERO_LOGO_Y` 135, `META_Y` 327, `SIN_Y` 411; `CHEIO_LOGO_Y` 65, `META_Y` 257, `SEC_Y` 341 | medidas do web | **sem consumidor** | 179-190, 314-316 |
| Fileiras | `NV_SHELF_TOP` 518, `NV_HOME_HERO_EMPURRA` 481, `NV_HOME_HERO_BOTAO_GAP` 26, `NV_LEGACY_ROW_HEAD_H` 64 | topo da 1ª fileira e quanto desce com o foco no destaque | sim (`SHELF_TOP` 15×) | 336-356 |
| Padrão | `NV_PAD_BANNER_H` 528, `NV_PAD_TOPO_FIL` 544, `NV_PAD_FILEIRA_GAP` 80, `NV_PAD_CARTAZ_W/H` 260/390 | layout Padrão | sim | 371-385 |
| Dinâmica | `NV_DIN_HERO_H` 960, `NV_DIN_TOPO_FIL` 150, `NV_DIN_REPOUSO_FIL` 980, `NV_DIN_FOLGA_BASE` 96, `NV_DIN_FILEIRA_GAP` 60, `NV_DIN_DEST_W/H` 640/360, `NV_DIN_LARGA_W/H` 360/202, `NV_DIN_PAINEL_RAIO` 36 | layout Dinâmica | sim (`PAINEL_RAIO` sem uso) | 404-421 |
| Cartões | `NV_CARD_W/H` 212/322; `NV_CARD_GAP` 28; `NV_CARD_GAP_GRANDE` 40; `NV_FILEIRA_GAP` 80; `NV_CARD_LAND_W/H` 318/182,9; `NV_FILEIRA_GAP_LAND` 24 | cartaz em pé, vão, passo vertical | sim | 491-533 |
| Rótulo do cartaz | `NV_POSTER_COPY_H` 74, `PADT` 8, `PADX` 2 | bloco de texto sob o cartaz | sim | 550-552 |
| Destaques | `NV_DESTAQUE_W/H` 419/236; `NV_DESTAQUE_EDITORIAL_W/H` 568/320; `NV_DESTAQUE_QUADRADO_H` 405, `_W` = H·4/3 = 540 | cartão de Continuar e editoriais | sim | 568-587 |
| Pôster grande | `NV_POSTER_G_H` 368; `_W` = H·3/4 = 276 | fileira "Pôster grande" | sim | 457-458 |
| Outros formatos | `NV_REDONDA_D` 200, `NV_PALCO_ESC` 1,3, `NV_PALCO_VIZ` .66, `NV_FICHA_INFO_W` 470, `NV_TEMPO_FAIXA_H` 96, `NV_TOP10_ROTULO` 38, `NV_POSTER_NUM_W` 118, `NV_DIV_*` | formatos especiais | sim | 429-477 |
| Foco (escala "oficial") | `NV_FOCO_ESCALA` .09, `NV_FOCO_ESCALA_P` .14, `NV_FOCO_LIFT` 8, `NV_FOCO_SOMBRA` 25, `NV_SOMBRA_DY` 16, `NV_SOMBRA_ALFA` .30 | foco do cartaz estilo tvOS | `ESCALA`/`ESCALA_P` **sem consumidor**; `LIFT` usado só em `tela21.h:45` | 823-835 |
| Anel de foco | `NV_ANEL_FOCO` 4 | espessura do anel (opção) | sim (9×) | 727 |
| Tipografia | `NV_FT_*` (corpo), `NV_LD_*` (line-height) | escala de texto (HIG) | `NV_FT_*` sim; `NV_LD_TITULO1-3/HEADLINE/CALLOUT/BODY/CAPTION2` sem | 653-719 |
| Painel/folha | `NV_FOLHA_MARGEM` 24, `NV_FOLHA_PAD` 40, `NV_FOLHA_RAIO` 28, `NV_CTRL_H` 56, `NV_CTRL_VAO` 12, `NV_LINHA_VAO` 12, `NV_LINHA_RAIO_PX` 18, `NV_RAIO_CARD` .055, `NV_RAIO_PILL` .5, `NV_RAIO_BADGE` .18 | escala de painel de 30/09 (raios em fração da altura quando `NV_RAIO_*`) | sim, exceto `NV_LINHA_RAIO_PX` | 746-755 |
| Chrome / Ilha | `NV_CHROME_TOP` 32, `_H` 60, `_EDGE` 64, `_INSET` 6; `NV_ILHA_Y/H/MARGEM_D`; `NV_ILHA_H_ABERTA` 64; `NV_ILHA_REP_W` 190; `NV_ILHA_TEXTO_MAX` 760 | cápsula/ilha do relógio | sim (na TV o relógio usa `REL_*`) | 778-787 |
| Cores de fundo | `NV_COR_FUNDO_*` (viva), `NV_COR_ESQUELETO_*` .173 | fundo e esqueleto | sim | 807-817 |
| Mola/tempo | `NV_MOLA_FOCO`, `NV_MOLA_DESFOCO`, `NV_MOLA_SCROLL` 8, `NV_MOLA_PAGINA` 3,8, `NV_TRAILER_*` | animação (fora do escopo) | sim | 852-896 |
| Detalhes (web) | `NV_DETW_X` 72, `NV_DETW_DIR` 1824, `NV_DETW_BASE` 1048, `NV_DETW_LOGO_H` 200, `NV_DETW_BTN_H` 96, `NV_DETW_CIRC` 84 … | medidas do web | quase todas **sem consumidor** (só `DIR`, `BASE`, `LOGO_H`, `LOGO_MAXW`, `GAP_ACOES`, `TEXTO_W`…, ver Divergências) | 936-981 |
| Busca | `NV_BUSCA_*` (HEAD_H 110, BTN 110, RAIO 22, CARD_W 248, POSTER_H 372 …) | medidas do web | **sem consumidor** | 1006-1024 |
| Biblioteca | `NV_BIB_X` 96, `_Y` 48, `_W` 1728, `_DIR` 1824, `_COLUNAS` 6, `_CARD_W` 268, `_CARD_GAP` 24, `_POSTER_H` 402 … | medidas do web | só `NV_BIB_X/W/DIR` (comentário/uso único) e `NV_BIB_POSTER_H` em `contalib.c` | 1051-1078 |
| Detalhe 2.0 | `NV_DET_MARGEM_X` 120, `_Y` 38, `_PAD` 44, `_BOTAO_H` 70, `_BASE` 163, `NV_DET_GAP` 35 | medida de cartão antigo | **sem consumidor** | 1080-1151 |
| Abas/avatar | `NV_ABA_W` 236, `_H` 63, `_PITCH` 277, `NV_AVATAR` 168, `NV_EP_H` 512 | medidas do web | **sem consumidor** | 1128-1135 |
| Página (Perfil) | `NV_PG_TOPO` 64, `NV_PG_TIT_ABAS` 82, `NV_PG_SEC_CARDS` 22, `NV_PG_ENTRE_SEC` 143, `NV_ONDE_W/H` 420/106 | página de título | **sem consumidor** | 1144-1150 |

Sem consumidor = a palavra só aparece em `layout.h` (varredura de todos os `#define NV_*` de `layout.h`: 121 de 356 nomes).

---

## 3. Folhas da TV (`folhatv.h`)

### 3.1 Larguras e medidas-base

| Constante | Valor | Uso | Citação |
|---|---|---|---|
| `TF_CURTA` | 640 | = `MODAL21_FOLHA_W` | `folhatv.h:30`; `modal21.h:23` |
| `TF_LISTA` | 760 | = `MODAL21_FOLHA_LISTA_W` | `folhatv.h:29`; `modal21.h:41` |
| `TF_PERGUNTA` | 840 | = `MODAL21_PERGUNTA_W` | `folhatv.h:32`; `modal21.h:22` |
| `TF_TECLADO` | 992 | teclado | `folhatv.h:31` |
| `TF_LADO` | 32 | recuo do conteúdo (= `MODAL21_FOLHA_PADX`) | `folhatv.h:33`; `modal21.h:27` |
| `TF_CORPO` | 84 | onde o conteúdo começa | `folhatv.h:34` |
| `TF_R_LINHA` | 16 | raio de linha/campo/tecla | `folhatv.h:35` |
| `TF_BOTAO_H` | 60 | altura do botão (57× no src) | `folhatv.h:36` |
| Teto de altura | 1018 (1040 em pergunta) | `tfEscala`, `tfMaxH`, `tfPronta` | `folhatv.h:236, 242, 262` |
| Teto de largura | 1824 (= 1920 − 96) | `tfEscala` | `folhatv.h:238` |
| Ancoragem (folha) | x = `(1920 − 48)/e − w`; y = `31/e` | encostada ao relógio | `folhatv.h:243-246`; `modal21.h:42-44` |
| Ancoragem (pergunta) | centrada: x = `(1920/e − w)/2`; y = `round((1080/e − h)/2)` | | `folhatv.h:244-245` |
| Raio da caixa | `NV_R_ISLAND_MODAL` 30 | passado a `modal21_p5_abrir` | `folhatv.h:270`; `nv_tokens.h:61` |
| Cabeçalho (título) | `TXT_VOD_28B`; folha x 32 / y 32; pergunta x 48 / y 68 | | `folhatv.h:525, 531-533` |
| Hora no cabeçalho | `rel_desenhar` em `r.x + r.w − REL_PAD − 26·perg`; y +36·perg | | `folhatv.h:501` |
| Botão: padding | largura = 64 + (ícone ? 32) + texto; ícone 22 | | `folhatv.h:190-192, 202` |
| Ponto de estado | 10×10, raio 5 | | `folhatv.h:210` |
| Campo de texto | raio 16; recuo 24; com ícone x +56 (ícone 24 em x+32) | | `folhatv.h:213-222` |
| QR | raio 16 | | `folhatv.h:138-141, 476` |
| Cascata | `TF_CASCATA_MS` 680 | | `folhatv.h:96` |

### 3.2 Constantes de `modal21.h` (a folha de 640)

| Constante | Valor | Citação |
|---|---|---|
| `MODAL21_PERGUNTA_PAD` | 48 | `modal21.h:26` |
| `MODAL21_FOLHA_PADX` / `PADY` / `BASE` | 32 / 12 / 32 | `modal21.h:27, 30, 31` |
| `MODAL21_FOLHA_DIR` (coluna de ações) | 22 | `modal21.h:28` |
| `MODAL21_FOLHA_BOTAO_FOLGA` | 8 | `modal21.h:29` |
| `MODAL21_CAB_H` | 64 | `modal21.h:32` |
| `MODAL21_CAB_AVATAR` / `CAB_VAO` / `CAB_DIR` | 28 / 11 / 18 | `modal21.h:34-36` |
| `MODAL21_ACOES_VAO` / `MODAL21_LINHA` | 40 / 29 | `modal21.h:37-38` |
| `MODAL21_BOTAO_ICONE_GAP` | 10 | `modal21.h:15` |
| Fio do prazo (P6) | altura 2, inset 28, margem 6 | `modal21.h:18-20` |

### 3.3 Quem usa cada largura

| Largura | Folhas (chamadas a `tfMontar`) | Citação |
|---|---|---|
| `TF_CURTA` 640 | teclado numérico/PIN (`teclado_folha.inc`), Buscar no guia, Ações de Ajustes, Vínculo, Apoiar o projeto | `teclado_folha.inc:97`; `ajustes_guia_tv.inc:531`; `ajustes_folha.inc:115, 417, 460` |
| `TF_LISTA` 760 | Contas (conectar), Fileiras, Filtros, Ordem, Permitidos, Catálogos do destaque, Perfil, Buscar ajuste, Predefinições, Diferentes do padrão, Conecte pelo celular, setup de servidor | `ajustes_folha_contas.inc:146`; `ajustes_folha_listas.inc:113, 230, 270, 321, 342, 409`; `ajustes_folha.inc:216, 259, 346`; `addonguia_folha.inc:62`; `srvsetup_folha.inc:160` |
| `TF_PERGUNTA` 840 | Pergunta de Ajustes, Predefinições (etapa 1), Aviso legal, remover servidor | `ajustes_folha.inc:77, 300`; `registro.c:1106`; `srvsetup_folha.inc:160` |
| `TF_TECLADO` 992 | teclado em folha | `teclado_folha.inc:335` |
| Largura livre | 900 (setup de servidor com paginação); `afLarg` (Contas/Ordem/Permitidos) | `srvsetup_folha.inc:160`; `ajustes_folha_contas.inc:146`; `ajustes_folha_listas.inc:270, 321` |

### 3.4 Dentro do teclado em folha

| Medida | Valor | Citação |
|---|---|---|
| `TEF_COLS` | 10 | `teclado_folha.inc:6` |
| `TEF_TECLA` | 82 (tecla quadrada) | `teclado_folha.inc:7` |
| `TEF_VAO` | 12 | `teclado_folha.inc:8` |
| `TEF_FRASES_H` | 76 (chip de frase tem altura 56) | `teclado_folha.inc:9, 245` |
| Campo | x `TF_LADO`, y 84, w `TF_TECLADO − 2·TF_LADO`, h 64 | `teclado_folha.inc:202` |
| Tecla de PIN | raio `TF_R_LINHA` 16 | `teclado_folha.inc:110` |
| Teclas especiais / frases | raio `NV_R_TILE` 20 | `teclado_folha.inc:238, 252, 262, 340` |
| Dots do PIN | 18×18, raio 9, y 171 | `teclado_folha.inc:108` |

### 3.5 `docs/ui-direto/ILHA-FOLHA-640.md`

| Regra do doc | Valor |
|---|---|
| Largura | 640, presa ao relógio; altura vem do conteúdo (`docs/ui-direto/ILHA-FOLHA-640.md:9-10`) |
| Só vai ao meio da tela | o que não tem volta (`IlhaModal.centro`) (`:11-12`) |
| Imagem | 108 de altura; cena 16:9, cartaz 2:3, ladrilho 108×108; raio 14 (`:23`) |
| Título | 28/700; linha 21 (`:24`) |
| Opções | linhas de 60; 84 com nota (`:30`) |
| Ações | 60 de altura (`:31`) |
| Margem / vão | 28 / 20 (`:33`) |
| Início do conteúdo | y 66 (`:33`) |
| Frase do aviso | cabe em 760 (`NV_ILHA_TEXTO_MAX`) (`:59`) |
| Linha do aviso | ícone 28, vão 12, texto 22/500 (`:61`) |
| Implementação | `layoutFolha640` em `src/ilha.c` (`:67`) |

---

## 4. `padrao_nuvio.h`

| Constante / helper | Valor | Significado | Uso | Citação |
|---|---|---|---|---|
| `PN_ACAO_H` | 56 | botão da página, da folha e da pergunta | 13× | `padrao_nuvio.h:73` |
| `PN_FINO_H` | 44 | aba e filtro | 17× | `:74` |
| `PN_CARTAO_R` | 24 | cartão e linha | 29× | `:75` |
| `PN_CARTAZ_R` | 16 | raio da arte | 10× | `:76` |
| `PN_CARTAZ` | 1,10 | cartaz em foco | em `gruponovo.inc:117`, `amigoperfil.c:790` | `:77` |
| `PN_VIZINHO` | 0,70 | vizinhos do cartaz em foco | `diariofita.inc`, `gruponovo.inc`, `amigoperfil.c` | `:78` |
| `PN_VAO` | 12 | vão (3×) | | `:79` |
| `PN_LINHA1` | 64 | linha de lista com uma linha de texto | 5× | `:80` |
| `PN_LINHA2` | 84 | linha com nome e apoio | 6× | `:81` |
| `PN_CHAVE_W` / `PN_CHAVE_H` | 64 / 36 | chave liga/desliga; bolinha 28×28 a 4 de borda | 9× / 5× | `:82-83, 301-306` |
| `PN_LINHA_MAX` | 8 | itens por linha na conta de vizinhos | | `:161` |
| `pn_corpo(c)` | `<=18→18`; `<=22→22`; `<=28→26`; senão c | "quatro corpos até 32, nada abaixo de 18" | | `:85-86` |
| `PN_NOME` / `PN_APOIO` / `PN_VALOR` | 26/600; 18/500; 22/500 | texto da linha de lista | | `:92-94` |
| `pn_cartaz_raio(w)` | `w·0,12`, mínimo 6, máximo `PN_CARTAZ_R` 16 | "A arte tem raio 16; miniatura cede" | 9× | `:95-96` |
| `pn_maior(r, dx, dy, f)` | cresce `dx`·f e `dy`·f em cada lado | "4 px por lado no botão, 5 no cartão" | 18× | `:145-148` |
| `pn_vizinhos` / `pn_lado` | cada vizinho abre `NV_MV_VIZINHO_PX` (5) e o foco chega `NV_MV_FOCO_VEM` (9) | | | `:150-167`; `motion_nuvio.h:37-38` |
| Botão (medidas do `bt()`) | 56 = 22 \| ícone 22 \| 10 \| rótulo 22/600 \| 26; 44 = 16 \| ícone 19 \| 8 \| rótulo 20/600 \| 18 | | | `:220-221, 256` |
| Larguras da pílula | texto + (fino: 36, com ícone 61; normal: 52, com ícone 80) + número (fino 7+n, normal 9+n) | | | `:247-250` |
| `pn_pilula` `fino` | `r.h < 50` | | | `:255` |
| Disco de ação secundária | ícone 25 (normal) / 21 (fino), encolhe 3 px ao abrir | | | `:282` |
| Foco discreto | `pn_maior(r, 2, 2, 1)`, vidro branco 17% | | | `:195-198` |
| Sombras do foco branco | `(0,12,30)` e `(0,2,6)` | | | `:201-202` |
| Material do botão | escurece a arte `.30`; vidro branco `.10 + .10·sel`; aba selecionada `.15` | | | `:233-236` |
| Brilho | faixa de 110 px, condição `r.h >= 50`, `r.w >= 1,4·r.h`, margem `r.h·.22` | | | `:176-186` |

---

## 5. Escala de raios (px, 1080p)

Tokens (`nv_tokens.h:51-65`) e contagem de palavra no src:

| Raio | Token / constante | Onde é aplicado | Usos | Citação |
|---|---|---|---|---|
| 2 | `NV_R_FLOW00_MICRO` | micro-elementos | 9× | `nv_tokens.h:59` |
| 3 | `NV_R_FLOW00_DOT` | ponto | 6× | `nv_tokens.h:58` |
| 5 | literal | ponto de estado 10×10 | — | `folhatv.h:210` |
| 7 | `NV_R_FLOW00_CW_BADGE`; `NV_CW_BADGE_RADIUS` | selo do Continuar | 3× / 0 | `nv_tokens.h:57`; `layout.h:574` |
| 8 | `NV_R_BADGE` | selos | 53× | `nv_tokens.h:52` |
| 9 | literal | bolinhas do PIN | — | `teclado_folha.inc:108` |
| 12 | `NV_R_COMPACT` | compacto | 57× | `nv_tokens.h:54` |
| 14 | literal | imagem da folha de 640 (doc) | — | `docs/ui-direto/ILHA-FOLHA-640.md:23` |
| 16 | `NV_R_CARD`; `PN_CARTAZ_R`; `TF_R_LINHA` | cartão/linha da folha, arte, campo, QR, tecla de PIN | 205× / 10× / 27× | `nv_tokens.h:53`; `padrao_nuvio.h:76`; `folhatv.h:35` |
| 19 | `NV_R_FLOW00_CLOCK_AVATAR` | avatar do relógio | 1× | `nv_tokens.h:56` |
| 20 | `NV_R_TILE`; `T21_R_ROW`; `T21_R_CARD`; `BU_TECLA_RAIO` | tecla/chip/frase, linha 2.1, cartão 2.1, tecla da Busca | 137× / 16× / 3× | `nv_tokens.h:65`; `tela21.h:26-27`; `busca.c:188` |
| 22 | `NV_BUSCA_RAIO` | (sem consumidor) | 0 | `layout.h:1011` |
| 24 | `NV_R_CONTAINER`; `PN_CARTAO_R` | contêiner, cartão e linha do Padrão Nuvio | 67× / 29× | `nv_tokens.h:55`; `padrao_nuvio.h:75` |
| 26 | `AC_R` | cartão de conta (`ajustes_cena.h`) | — | `ajustes_cena.h:12` |
| 28 | `NV_R_PANEL`; `NV_FOLHA_RAIO`; `T21_R_SHEET` | painel, folha | 71× / 4× / 12× | `nv_tokens.h:62`; `layout.h:748`; `tela21.h:24` |
| 30 | `NV_R_ISLAND_MODAL` | caixa das folhas da Ilha | 13× | `nv_tokens.h:61`; `folhatv.h:270` |
| 32 | `NV_R_PANEL_LG`; `T21_R_MODAL` | painel grande, modal | 26× / 8× | `nv_tokens.h:63`; `tela21.h:25` |
| 36 | `NV_R_ISLAND`; `NV_DIN_PAINEL_RAIO`; `NV_BIB_PICK_RAIO` | ilha; painel de fileira da Dinâmica | 91× / 1× / 1× | `nv_tokens.h:60`; `layout.h:421, 1063` |
| 40 | `TV_RAIO` (painel do Dock); `NV_EO_RADIUS_PILL` | painel do menu na TV | — | `menu.c:1200`; `nv_tokens.h:152` |
| pílula | `NV_R_PILL` 999 (= metade da altura); `NV_RAIO_PILL` .5 | botões, abas, relógio | 143× / 75× | `nv_tokens.h:64`; `layout.h:754` |
| fração | `NV_RAIO_CARD` .055; `NV_RAIO_BADGE` .18 | raios do shader em fração do lado menor | 11× / 0 | `layout.h:753, 755` |
| fração | `AJ_RAIO` .14 | linhas do painel antigo de Ajustes | — | `ajustes.c:349` |

Cantos do cartaz dentro de uma fileira da Home (M6, `NUVIO_M6` ligado): `NV_R_CARD` para pôster/paisagem/linha/pasta e `NV_R_CONTAINER` para Rico, Empilhado, 4:3, Pôster grande, Destaque, Herói; `NV_R_PILL` para o disco (`homem6.c:113-146`). Fora do M6 o raio do card moderno sai de `posterCardCornerRadiusDp` 12dp×2 = 24 (comentário em `home.c:2278-2281`).

Literais de raio vistos em chamadas a `tfFoco`/`tfRet` (contagem de argumentos): `TF_R_LINHA` 19, `AC_R` 5, 24 (5), 20 (4), 28 (3), 18 (3), `NV_R_TILE` (2), 32 (1), 22 (1), 16 (1), 14 (1), 10 (1). Raios literais em `bt_ergue`: 24 (4), 16 (2), 28, 18, 12, 10 e `NV_R_CARD`.

---

## 6. Alturas

| Elemento | Altura | Onde | Citação |
|---|---|---|---|
| Botão de ação (Padrão Nuvio) | 56 | página, folha, pergunta | `padrao_nuvio.h:73` |
| Aba/filtro (Padrão Nuvio) | 44 | | `padrao_nuvio.h:74` |
| Controle de painel (`NV_CTRL_H`) | 56 (pílula e aba de filtro) | 17× | `layout.h:749` |
| Botão da folha de TV | 60 (`TF_BOTAO_H`); `MODAL21` botão 60 no doc | | `folhatv.h:36`; `docs/ui-direto/ILHA-FOLHA-640.md:31` |
| Botão do player (`PLR_ACAO_H`) | 60 | | `plracao.h:12` |
| Disco do botão do OSD | 68 | | `playerosd.h:10` |
| Pílula de Ajustes (`AJ_PILULA_H`) | 40 | | `ajustes.c:15115` |
| Chave liga/desliga | 36 | | `padrao_nuvio.h:83` |
| Linha de lista (Padrão Nuvio) | 64 / 84 | | `padrao_nuvio.h:80-81` |
| Linhas de opção da folha de 640 | 60 / 84 | | `docs/ui-direto/ILHA-FOLHA-640.md:30` |
| Linha de Ajustes (blade) | altura 64, passo 66, início 94 | `R2_LN_H`, `R2_LN_PASSO`, `R2_LN_INI` | `ajustes_r2.inc:14-16` |
| Linha de Ajustes (A3/2.0.x) | 60 (retrato 96); vão 2; com sub 76 (retrato 120) | `AJ2_LN_H`, `AJ2_LN_GAP`, `AJ2_LN_SUB` | `ajustes_ux_desenho.inc:429-436` |
| Linha de seção de Ajustes (TRI) | 54 | | `ajustes_tri_desenho.inc:26` |
| Linha legada de Ajustes | 80, vão 8; grupo 104 | | `ajustes.c:295-296, 306` |
| Linha da fileira "Perfil/Fileiras" | `AJF_ROW_H` 66; fora 72; seção 50 | | `ajustes_ux_fileiras.inc:146-148` |
| Controle mínimo (Ajustes v2) | 56 | `AJ2_CONTROL_MIN_H` | `ajustes_ux_v2.inc:68` |
| Tecla do teclado (folha) | 82 | | `teclado_folha.inc:7` |
| Tecla da Busca | largura 72 (telefone 66) | | `busca.c:178` |
| Campo da Busca (TV) | cabeçalho de Busca (layout.h, sem uso) 110 | | `layout.h:1007` |
| Chip de frase (teclado) | 56 | | `teclado_folha.inc:245` |
| Campo do teclado | 64 | | `teclado_folha.inc:202` |
| Botão do destaque da Home | `NV_HERO_BOTAO_H` 68 (sem uso); compacto 72 | | `layout.h:262, 265` |
| Botão primário do Detalhes | `NV_DETW2_BTN_H` 94; `NV_DET21_BTN_H` 72; círculo 96 / 72 | | `detail.h:322, 328-329, 326` |
| Botão do Detalhe (layout.h) | `NV_DETW_BTN_H` 96; `NV_DET_BOTAO_H` 70 (sem consumidores) | | `layout.h:950, 1083` |
| Pílula do Dock | 74 (linha 79); chip 46 | | `menu.c:1202-1203, 1222` |
| Cápsula do relógio | 56 na TV (`REL_H`); 60 fora (`NV_ILHA_H`), 64 aberta | | `relogiocap.h:21`; `layout.h:783-784` |
| Cabeçalho da folha | `MODAL21_CAB_H` 64 | | `modal21.h:32` |
| Seleção da Biblioteca | `BIB_PICK_H` 56 | | `biblioteca.c:260` |
| Linha de Biblioteca (lista) | `BIB_LIN_H` 124; passo +8; mini 64×96 | | `biblioteca.c:286-290` |
| Linha de Biblioteca (compacta) | `BIB_LL_H` 96 passo 112; `BIB_TL_H` 104·k, vão 8·k | | `biblioteca.c:296-297, 328-330` |
| Barra de progresso (Biblioteca) | 6 | | `biblioteca.c:346` |

---

## 7. Escala de espaçamento

Tokens `$sp-*` (`nv_tokens.h:66-86`): `blocks` 24, `buttons` 12, `columns` 40, `items` 16, `icon-label` 4, `in-badge` 8, `tv-safe` 48, `flow00-caption` 10, `-compact` 20, `-hairline` 2, `-hint` 14, `-ime` 64, `-inset` 32, `-mode` 5, `-panel` 44, `-qr-columns` 56, `-qr-row` 36, `-row` 28, `-tracker` 30.

| Contexto | Valor | Citação |
|---|---|---|
| Entre cartões numa fileira (Home clássica) | `NV_CARD_GAP` 28 × `ajustes_espaco_titulos()` | `layout.h:505`; `home.c:2242-2253` |
| Entre cartões grandes (Destaque/4:3) | `NV_CARD_GAP_GRANDE` 40 × f, nunca menor que 28 | `layout.h:509`; `home.c:2246-2249` |
| Herói dividido | `NV_CARD_GAP` 28 (vão do painel 36 em `NV_DIV_VAO`) | `home.c:2244`; `layout.h:465` |
| Ficha | 32 × f | `home.c:2245` |
| Top 10 numerado | `NV_CARD_GAP·f` + `xOffTipo` | `home.c:2251` |
| Passo vertical entre fileiras (Moderna, em pé) | `NV_FILEIRA_GAP` 80 × `ajustes_espaco_fileiras()` | `layout.h:513`; `home.c:2259-2273` |
| ... com pôsteres deitados | `NV_FILEIRA_GAP_LAND` 24 | `layout.h:533`; `home.c:2273` |
| ... layout Padrão | `NV_PAD_FILEIRA_GAP` 80 | `layout.h:378` |
| ... layout Dinâmica | `NV_DIN_FILEIRA_GAP` 60 | `layout.h:412` |
| ... M6 | `vaoV` do estilo (26–64) × max(1, espaço) | `homem6.c:113-146`; `home.c:2260, 2262-2266` |
| Cabeçalho da fileira → cartões | `NV_LEGACY_ROW_HEAD_H` 64 (M6: `M6_CARTAO_DY` 54) | `layout.h:356`; `homem6.h:61` |
| Entre botões/pílulas | `NV_CTRL_VAO` 12 (= `$sp-buttons`) | `layout.h:750`; `nv_tokens.h:68` |
| Entre linhas de lista (painel) | `NV_LINHA_VAO` 12 | `layout.h:751` |
| `PN_VAO` | 12 | `padrao_nuvio.h:79` |
| Entre teclas (folha) | `TEF_VAO` 12 | `teclado_folha.inc:8` |
| Entre botões da folha de TV (rotulo) | 32 de cada lado do rótulo | `modal21.h:29` |
| Entre blocos da folha de 640 | margem 28, vão 20 (doc) | `docs/ui-direto/ILHA-FOLHA-640.md:33` |
| Padding da folha de painel | 40 (`NV_FOLHA_PAD`) | `layout.h:747` |
| Gaps de Ajustes (cartões) | colunas 30, entre cartões 20, pad 40 | `ajustes_ux_v2.inc:660-664` |
| Entre colunas de Ajustes (blade) | `R2_VAO` 24 | `ajustes_r2.inc:13` |
| Entre ilhas de Ajustes (não-blade) | `TRI_VAO` 16 | `ajustes_tri_desenho.inc:23` |
| Colunas da Biblioteca | `bibCartaoGap` 30 (TV), 26 (outros); fone 8·pt; amplo 24·pt | `biblioteca.c:1128-1132` |
| Título do cartaz → texto (Biblioteca) | `BIB_TIT_GAP` 10 | `biblioteca.c:476` |
| Entre linhas na Biblioteca (lista) | `BIB_LIN_GAP` 8; texto a 24 do cartaz | `biblioteca.c:287, 292` |
| Do relógio ao conteúdo | `NV_CHROME_INSET` 6 (trilha da barra) | `layout.h:781` |
| Ilha: ícone/vão/texto | 28 / 12 / 22/500 (linha de aviso) | `docs/ui-direto/ILHA-FOLHA-640.md:61` |
| Rail ao conteúdo | 64 | `layout.h:144` |
| Busca: coluna do teclado → resultados | `BU_COL_GAP` 56; teclado → campo `BU_ILHA_GAP` 16 (22 fora da TV) | `busca.c:109, 111` |
| Player: botões / linhas | `PLR_BTN_GAP` 14; `PLR_GAP_ROW` = trilho − base = 180 − 136 = 44 | `player.c:392-393`; `plracao.h:13-14` |

---

## 8. Cartazes e cartões por estilo de fileira

### 8.1 Home clássica (M6 desligado — `m6_ativo()` só liga com `NUVIO_M6`, `homem6.c:91-107`)

Largura em `larguraDe` (`home.c:1498-1536`), altura em `alturaDe` (`home.c:2186-2229`). Multiplicadores `gfx_poster_k()` omitidos da tabela.

| Tipo de fileira | Largura × altura (px) | Proporção | Citação |
|---|---|---|---|
| `FILEIRA_POSTER` (Moderna) | 212 × 322 × `escalaDoAjuste` × `escalaPosterTelefone` | 2:3 (≈ 0,658) | `home.c:1503-1507, 2189-2193`; `layout.h:491-492` |
| `FILEIRA_POSTER` (Padrão) | 260 × 390 × `escalaCartazPadrao` | 2:3 | `layout.h:383-384`; `home.c:1503-1505` |
| default com `ajustes_posteres_deitados()` | 318 × 182,9 | 16:9 | `layout.h:530-531`; `home.c:1533, 2226` |
| `FILEIRA_CONTINUE` | 419 × 236 (desktop 300 × 169) | 16:9 | `layout.h:568, 575`; `home.c:1508, 2193` |
| `FILEIRA_DESTAQUE` | 568 × 320 (Dinâmica 640 × 360) | 16:9 | `layout.h:581-582, 415-416`; `home.c:1510-1511` |
| `FILEIRA_DESTAQUE_QUADRADO` | 540 × 405 | 4:3 | `layout.h:586-587`; `home.c:1523` |
| `FILEIRA_TOP10_NUM` | 212 × 322 | 2:3 | `home.c:1512` |
| `FILEIRA_TOP10` (empilhado) | 358 × 320 | | `home.c:1527, 2221` |
| `FILEIRA_LINHA_TEMPO` | 212 × 322 (+ faixa 96) | 2:3 | `home.c:1513`; `layout.h:436` |
| `FILEIRA_FICHA` | 215 × 322 (= H·2/3) + ficha 470 | 2:3 | `home.c:1514-1515`; `layout.h:437` |
| `FILEIRA_PALCO` | 212·1,3 × 322·1,3 = 275,6 × 418,6 (vizinhos ×0,66) | 2:3 | `layout.h:438, 441`; `home.c:1516` |
| `FILEIRA_POSTER_GRANDE` | 276 × 368 | 3:4 | `layout.h:457-458` |
| `FILEIRA_REDONDA` | 200 × 200 (disco) | 1:1 | `layout.h:440`; `home.c:1519` |
| `FILEIRA_LARGA` | 360 × 202 | 16:9 | `layout.h:417-418`; `home.c:1521` |
| `FILEIRA_COLECAO` | 480 × 270 | 16:9 | `home.c:1524, 2208` |
| `FILEIRA_SERVICO` | 360 × 203 | 16:9 | `home.c:1525, 2209` |
| `FILEIRA_SOCIAL` | 540 × 240–410 (conforme `ajustes_amigos_estilo`) | | `home.c:1526, 2210-2219` |
| `FILEIRA_RETORNO` | 680 × 178 | | `home.c:1528, 2220` |
| `FILEIRA_CATALOGOS` | 360 × 203 | 16:9 | `home.c:1529, 2222` |
| `FILEIRA_HEROI` | `homeLarguraUtil` × (largura · 372/1744) | | `home.c:1518, 2205`; `layout.h:423` |
| `FILEIRA_HEROI_DIVIDIDO` | painel 45% da largura útil; pôsteres 2:3 | | `layout.h:464`; `home.c:1517` |

### 8.2 Estilos M6 (tabela `MED`, `homem6.c:113-146`): w × h → em foco fw × fh, passo, raio, vão vertical

| Estilo | w×h | foco fw×fh | passo | raio | vaoV |
|---|---|---|---|---|---|
| `M6_RICO` | 278×372 | 296×394 | 312 | `NV_R_CONTAINER` 24 | 44 |
| `M6_POSTER` | 212×322 | 225×341 | 244 | `NV_R_CARD` 16 | 64 |
| `M6_PAISAGEM` / `M6_PROXIMOS` | 419×236 | 444×250 | 457 | 16 | 50 |
| `M6_TOP10` | 212×374 (capa 322) | 225×393 | 244 | 16 | 38 |
| `M6_EMPILHADO` | 360×320 | 382×339 | 396 | 24 | 44 |
| `M6_DIRETOR` | 200×260 | 212×276 | 230 | 16 | 26 |
| `M6_PASTA` | 360×203 | 382×215 | 396 | 16 | 44 |
| `M6_REDONDO` | 200×200 | 212×212 | 230 | pílula | 26 |
| `M6_PAIS_M` | 480×270 | 509×286 | 520 | 16 | 44 |
| `M6_PAIS_P` | 360×203 | 382×215 | 396 | 16 | 44 |
| `M6_LINHA` | 212×370 (capa 322) | 225×402 | 244 | 16 | 44 |
| `M6_Q43_P` | 540×405 | 572×429 | 580 | 24 | 44 |
| `M6_PG_P` | 276×368 | 293×390 | 310 | 24 | 44 |
| `M6_PAIS_L` | 642×361 | 681×383 | 686 | 16 | 44 |
| `M6_Q43_M` / `M6_Q43_G` | 658×494 / 750×562 | 697×524 / 795×596 | 702 / 798 | 24 | 44 |
| `M6_PG_M` / `M6_PG_G` | 324×432 / 405×540 | 343×458 / 429×572 | 360 / 453 | 24 | 44 |
| `M6_DESTAQUE` | 662×372 | 702×394 | 707 | 24 | 44 |
| `M6_RETOMAR` | 680×178 | 721×189 | 720 | 16 | 44 |
| `M6_HEROI` | 1680×358 | 1781×379 | 1805 | 24 | 44 |
| `M6_DIVIDIDO` | 212×322 | 225×341 | 244 | 16 | 64 |

Painel do herói dividido: 756 × 372, vão 36 (`homem6.h:78-80`). Teto de escala: altura máxima `M6_SEGURO_Y − (M6_CAB_Y + M6_CARTAO_DY)` = 1032 − 614 = 418 (`homem6.c:162`).

### 8.3 Biblioteca

| Item | Valor | Citação |
|---|---|---|
| Cartaz (TV) | largura `min(214·k, cabe)` em 7 colunas; altura = largura × 1,5 (2:3) | `biblioteca.c:1121-1125, 474` |
| Colunas | 7 (TV), 8 (amplo), 4 (fone) | `biblioteca.c:1133` |
| Vão entre colunas | 30 (TV) | `biblioteca.c:1131` |
| Cartaz (outros) | 220; amplo 92·pt; fone 78·pt | `biblioteca.c:1118-1126` |
| Início da grade | y 388 (`BIB_GRADE_Y`) | `biblioteca.c:465` |
| Passo de linha | `H·(1 + 0,08·0,5) + BIB_COLA + 2,8`; `BIB_COLA` TV = 135·k | `biblioteca.c:477, 624-626` |
| Foco da grade | `BIB_FOCO_ESCALA` 0,08 | `biblioteca.c:478` |
| Título focado | desce 14 com o cartaz em 1,08 | `biblioteca.c:485` |

### 8.4 Escalas de foco

| Onde | Escala | Citação |
|---|---|---|
| Home clássica, todo cartaz | `FOCO_ZOOM` 0,08 (desktop 0,025); Herói e Ficha 0 | `home.c:2423-2428`; `focoprof.h:17` |
| M6 | passo e `fw/fh` da tabela (≈ 1,06: 212→225) e comentário "foco 1,06" | `homem6.h:11-12`; `homem6.c:113-146` |
| Cartaz em pé (páginas de cinema) | `MOVF_CARTAZ` 1,08 | `movfoco.h:41`; `cinemab.inc:2614` |
| Cartaz do Padrão Nuvio | `PN_CARTAZ` 1,10; vizinhos 0,70 | `padrao_nuvio.h:77-78` |
| Botão | `NV_MV_FOCO_BOTAO` / `MOVF_BOTAO` 1,06 | `motion_nuvio.h:32`; `movfoco.h:39` |
| Círculo / rosto / emoji | 1,10 / 1,15 (`MOVF`: 1,16) / 1,30 | `motion_nuvio.h:33-35`; `movfoco.h:42-44` |
| Sobe | `NV_MV_FOCO_LIFT` 2,5 px (`MOVF_SOBE_PX` 2,5) | `motion_nuvio.h:36`; `movfoco.h:38` |
| Chega do lado | `NV_MV_FOCO_VEM` 9 px; vizinhos `NV_MV_VIZINHO_PX` 5 | `motion_nuvio.h:37-38` |
| Toque (OK) | `NV_MV_TOQUE_ESC` 0,93 | `motion_nuvio.h:39` |
| Folhas (cartão/botão) | `NV_MV_FOCO_BOTAO` 1,06; linha larga (`w > 300`, `h < 160`) não cresce; cartão cresce `10/max(w,h)` | `folhatv.h:292-297` |
| Biblioteca | 0,08 | `biblioteca.c:478` |
| Pôster (tela21) | `T21_POSTER_SCALE` 1,08; lift 8; sombra 25 / dy 16 / .30 | `tela21.h:44-48` |

---

## 9. Grade de Ajustes e do player

### 9.1 Ajustes na TV (layout "blade", `r2Colunas`, `ajustes_r2.inc:27-41`)

Condição de ativação: não retrato, layout selecionável e não tela cheia (`ajustes_tri_desenho.inc:59-65`). Escala base: `ajEscalaBase()` = 1,0 (`ajustes.c:4654-4662`).

| Elemento | Nível 0 (menu em foco) | Nível 1/2 (lista aberta) | Citação |
|---|---|---|---|
| y e altura | `TRI_P_TOPO` 120, `TRI_P_H` 880 (termina em 1000) | igual | `ajustes_tri_desenho.inc:34-35` |
| x0 | `max(48, ajustes_conteudo_x())` com rail; senão 48 | igual | `:37-48` |
| xFim | 1920 − 48 = 1872 | igual | `:49-56` |
| Coluna 0 (seções) | 400 | 88 (rail de ícones) | `ajustes_r2.inc:29` |
| Coluna A | — | 372 | `ajustes_r2.inc:29` |
| Coluna B (lista) | 640 | 604 | `ajustes_r2.inc:30` |
| Coluna 3 (inspetor) | o resto | o resto (mínimo 480; editor largo 760) | `ajustes_r2.inc:30, 32-40`; `ajustes_tri_desenho.inc:120-122` |
| Vão entre colunas | `R2_VAO` 24 | 24 | `ajustes_r2.inc:13` |
| Linha da lista | altura 64, passo 66, início 94 | | `ajustes_r2.inc:14-16` |
| Margem do inspetor | 28 (r2), 36 (blade), 24 (outros) | | `ajustes_tri_desenho.inc:149-153` |

Se a sobra fica abaixo de 480, as colunas escalam por `k` (`ajustes_r2.inc:32-36`).

Layout não-blade (ilhas TRI): topo `TRI_TOPO` 232, `TRI_SEC_W` 400, `TRI_INSP_W` 480 (editor largo 760), `TRI_VAO` 16, `TRI_LISTA_CAB` 104, base = `NV_VTELA_H − 80` (`ajustes_tri_desenho.inc:10-27, 63-70, 115-127`).

Layouts anteriores ainda no código: 2.0.x `AJ2_MENU_W` 730, `AJ2_RAIL_W` 176, `AJ2_LISTA_W` 1000, `AJ2_LISTA_DX` 124/s, `AJ2_EDITOR_DX` 252/s (`ajustes_ux_desenho.inc:411-418`); índice+inspetor `AJI_IDX_W` 360, `AJI_INSP_X` 1276, margem 40/s (`:360-364`); painel antigo `AJ_IDX_W` 310, `AJ_LISTA_W` 866 (`ajustes.c:326-331`).

### 9.2 Player (overlay)

| Medida | Valor | Citação |
|---|---|---|
| Margem lateral do OSD | 96 | `player.c:391` |
| `PLR_PAD_Y` | 48 | `player.c:390` |
| Barra (y) | `NV_VTELA_H − 180` = 900 (fixa em OSD, solo, seek e capítulos) | `player.c:395-397`; `plracao.h:14` |
| Altura do botão de ação | 60; base 136; trilho 180 | `plracao.h:12-14` |
| Vão botões | 14 | `player.c:392` |
| Deslize de entrada | 46 | `player.c:400` |
| `NV_PLAYER_OSD_*` | margem 64, barra 178, seek 120, vão de linha 38, botão 68, título 36, tempo 32 | `playerosd.h:6-12` |
| PiP | 480×270, ilha 368 de altura; x = `NV_TELA_W − 40 − 500 + 10`; y = `NV_TELA_H − 40 − 368 + 10` | `player.c:6146-6150` |
| Encolhido (recuado) | respiro de 48 acima do vídeo | `player.c:3731` |
| Largura mínima p/ transporte sem toque | `NV_VTELA_W − 2·96 >= 1280` | `player.c:6767` |
| Toque (celular) | célula 144 (antes da escala) | `player.c:394` |

---

## Divergências encontradas

1. **Ilha/relógio: duas medidas.** Na TV o relógio usa topo 35, altura 56 e margem direita 48 (`REL_TOPO`/`REL_H`/`REL_MARGEM_D`, `relogiocap.h:20-23`, `ilha.c:1236-1238`). Fora da TV usa topo 32, altura 60 e margem 64 (`NV_ILHA_Y`/`NV_ILHA_H`/`NV_ILHA_MARGEM_D`, `layout.h:782-785`). O comentário de `layout.h:772-776` descreve só a segunda.
2. **Margem esquerda "96" × "120".** O comentário de `biblioteca.c:995-998` ainda diz "96 de recuo, 1728 úteis"; o código lê `NV_CONTENT_PAD` 120 (`biblioteca.c:1000-1005`; `layout.h:131`). `NV_BIB_X` 96 só existe como comentário (1× fora de `layout.h`).
3. **Safe area: três valores.** `NV_MARGEM_X` 80 / `Y` 60 (`layout.h:239-240`), `NV_SP_TV_SAFE` 48 (`nv_tokens.h:85`), margem de conteúdo 120 / 104 (`layout.h:126, 131`), e `PLR_MARGEM`/`BU_MARG` 96 (`player.c:391`, `busca.c:106`). O comentário `layout.h:396` ainda fala em "margem segura de 54 px".
4. **Escala da interface.** `ajustes.c:4602-4610` afirma que nada é ampliado e que a letra troca de corpo inteiro; `gfx.h:630-645` e `escala.h:1-8` descrevem ampliação por s (1,2/1,3/1,5) e `ajustes_tamanho_ui()` devolve 1,15 no `NV_TPK` (`ajustes.c:4625-4631`). Os fatores 1,2, 1,3 e 1,5 existem em `uisizing.h:16` mas `tamanhoUiModoDe` só aceita 0 e 7 (`ajustes.c:4615-4623`).
5. **Escala de foco do cartaz: sete valores.** `NV_FOCO_ESCALA` .09 / `_P` .14 (`layout.h:823-824`, sem consumidor); `FOCO_ZOOM` .08 na Home (`focoprof.h:17`); `MOVF_CARTAZ` 1,08 (`movfoco.h:41`); `PN_CARTAZ` 1,10 (`padrao_nuvio.h:77`); `T21_POSTER_SCALE` 1,08 (`tela21.h:44`); M6 ≈ 1,06 (`homem6.h:11`; 212→225); `NV_BIB_FOCO_ESCALA` .02 (`layout.h:1078`, sem consumidor) × `BIB_FOCO_ESCALA` .08 (`biblioteca.c:478`).
6. **Rosto em foco.** `NV_MV_FOCO_ROSTO` 1,15 (`motion_nuvio.h:34`) × `MOVF_FOCO_ROSTO` 1,16 (`movfoco.h:45`).
7. **Detalhes: `NV_DETW_*` (layout.h) × `NV_DETW2_*` (detail.h).** X 72 × 96 (`layout.h:936`, `detail.h:326` "era 72, do web"); botão 96 × 94 (`layout.h:950`, `detail.h:322`); círculo 84 × 96 (`layout.h:957`, `detail.h:328`). `NV_DETW_X`, `NV_DETW_BTN_H`, `NV_DETW_CIRC` e `NV_DET_MARGEM_X` 120 (`layout.h:1080`) não têm consumidor. `NV_DETP_X` 96 (`detail.h:183`) concorda com o conteúdo de Detalhes, não com os 120 da Home.
8. **Constantes de `layout.h` sem consumidor** (121 de 356): grupos `NV_BUSCA_*`, `NV_BIB_*` (exceto `X/W/DIR/POSTER_H`), `NV_DET_*`, `NV_DETW_*` (a maior parte), `NV_ABA_*`, `NV_PG_*`, `NV_ONDE_*`, `NV_EP_*`, `NV_AVATAR`, `NV_LOGO_*`, `NV_HERO_*Y` e `NV_HERO_ARTE/FADE/DOT`, `NV_LEGACY_RAIL_W/CONTENT_X`, `NV_LINHA_RAIO_PX`, `NV_CW_BADGE_*`, `NV_FOCO_ESCALA*`, `NV_DIN_PAINEL_RAIO`, `NV_LD_*`.
9. **Biblioteca: grade do `layout.h` × código.** `layout.h:1068-1071`: 6 colunas, cartão 268, vão 24, pôster 402; `biblioteca.c:1121-1133`: 7 colunas, cartão 214, vão 30, altura = largura × 1,5 (321).
10. **Largura de folha: `layout.h` × `folhatv.h`.** `NV_FOLHA_MARGEM` 24 nos três lados (`layout.h:746`) × folha da Ilha a 48 da direita e 31 do topo (`modal21.h:42-44`); `NV_FOLHA_PAD` 40 (`layout.h:747`) × recuo 32 (`folhatv.h:33`); `NV_FOLHA_RAIO` 28 (`layout.h:748`) × caixa 30 (`folhatv.h:270`).
11. **Documento × código da folha de 640.** `docs/ui-direto/ILHA-FOLHA-640.md:33` diz margem 28, `MODAL21_FOLHA_PADX` e `TF_LADO` são 32 (`modal21.h:27`, `folhatv.h:33`); o doc dá ação 60 de altura (`:31`) = `TF_BOTAO_H` 60 e linhas de opção 60 (`:30`), enquanto `PN_LINHA1` é 64 e `R2_LN_H` 64.
12. **Raio do cartão e da linha.** `NV_R_CARD` 16 (`nv_tokens.h:53`), `PN_CARTAO_R` 24 "cartão e linha" (`padrao_nuvio.h:75`), `T21_R_ROW`/`T21_R_CARD` 20 (`tela21.h:26-27`), `TF_R_LINHA` 16 (`folhatv.h:35`), `AC_R` 26 (`ajustes_cena.h:12`), `NV_LINHA_RAIO_PX` 18 (`layout.h:752`, sem consumidor). A mesma "linha de lista" tem 16, 18, 20, 24 ou 26 conforme o módulo.
13. **Altura do botão.** 44 e 56 (`padrao_nuvio.h:73-74`), 56 `NV_CTRL_H` (`layout.h:749`), 60 `TF_BOTAO_H`/`PLR_ACAO_H` (`folhatv.h:36`, `plracao.h:12`), 72 `NV_DET21_BTN_H` (`detail.h:328`), 94 `NV_DETW2_BTN_H` (`detail.h:322`), 70 `NV_DET_BOTAO_H` (`layout.h:1083`, sem consumidor).
14. **Cartão de Continuar assistindo.** 419×236 em `NV_DESTAQUE_W/H` e `M6_PAISAGEM` (`layout.h:568, 575`; `homem6.c:117`) × paisagem moderna 318×182,9 (`layout.h:530-531`) × `M6_PAIS_M` 480×270 (`homem6.c:123`) × `FILEIRA_COLECAO` 480×270 (`home.c:1524`): o rótulo "paisagem" cobre 318, 360, 419, 480, 568 e 642 de largura.
15. **Vão entre fileiras.** `NV_FILEIRA_GAP` 80 (`layout.h:513`), `NV_PAD_FILEIRA_GAP` 80 (`layout.h:378`), `NV_DIN_FILEIRA_GAP` 60 (`layout.h:412`); o comentário de `layout.h:510` cita "era 48"; `NV_FILEIRA_GAP_LAND` 24 (`layout.h:533`).
16. **Tipografia declarada.** `layout.h:5-7` diz "corpo nunca abaixo de 29", mas `NV_FT_BODY` é 25 e `NV_FT_CAPTION` 22 (`layout.h:667, 669`); `pn_corpo` fixa o mínimo em 18 (`padrao_nuvio.h:85-86`).
17. **M6 desligado por padrão.** Os tamanhos de `homem6.h` (cabeçalho em y 560, margem 120) só valem com `NUVIO_M6` definido (`homem6.c:96-98`), e o comentário de `homem6.c:92-94` registra que foi desligado em 14/12/2026; tabelas 8.1 e 8.2 coexistem no código.
18. **Ajustes: quatro gerações de geometria no mesmo arquivo.** `AJ_*` (painel de 310/866), `AJI_*` (360/1276), `AJ2_*` (730/176/1000) e `R2_*`/`TRI_*` (400/640/88/372/604 + vão 24) (citações em 9.1). Só o `r2Colunas` é usado quando `triBladeLayout()` é verdadeiro.
