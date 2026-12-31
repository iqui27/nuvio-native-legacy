# Nuvio — Design System em código: 02 · Tipografia

Snapshot: `integracao/2.1` @ `399fe1e0e` (`src/`). Tudo abaixo vem do código; cada valor leva `arquivo:linha`. Contagens de uso são por nome do símbolo (comentários e as tabelas de mapeamento `PAPEIS`/`PAPEIS_VOD`/`fluxo00_txt` excluídos); estilos pedidos por par numérico (`txt_papel(corpo,peso)`, `F00_TXT`, `PN_TXT`, `pn_estilo`) não aparecem na contagem do nome.

## Resumo (5 linhas)

1. Uma só família de interface por padrão: **Inter** em dois cortes de arquivo — *InterDisplay* (Regular/Medium/Bold + SemiBold/Light extras) e *Inter* de texto (Regular/Medium/SemiBold/Bold, só nos estilos `TXT_VOD_*`/`TXT_CB_*`-equivalentes `PESO_TXT_*`); peso é escolhido **por arquivo**, não por sintetização (`text.c:2110-2118`), exceto negrito sintético nas famílias LG/Droid (`text.c:1996`, `text.c:2032`).
2. Cada `TxtEstilo` carrega corpo + classe de peso numa tabela posicional (`text.c:572-982`): **413 estilos**, 65 corpos distintos de 9 a 260 px; os corpos mais usados são 22 (1 537 usos), 21 (731), 16 (609), 24 (468), 20 (454).
3. Peso 800 não tem arquivo (vira Bold 700 `text.c:569`); 600 só é arquivo SemiBold na Inter e na JetBrains Sans (nas demais famílias cai em Bold, `text.c:554-561`); 300 = InterDisplay-Light; 100/200 só no ExtraLight do relógio.
4. Texto é rasterizado em branco e tingido no desenho (`tinta`, `text.c:3542`, `text.c:3463`); `txt_desenhar_tom` multiplica só o RGB (`text.h`, `text.c:4262`), então cor de foco não re-rasteriza; tinta principal `NV_C_GLASS_FG` 0xF3F2EF (`nv_tokens.h:467`).
5. Corte e quebra: `txt_linha_corta` corta por palavra e fecha com «…» U+2026 (`text.c:4376-4435`); `txt_bloco*` recebe `maxLinhas` e `leading` do chamador; botões medem `txt_largura()+padding` (419 chamadas de `txt_largura`).

## 1. Arquivos de fonte e seleção de peso

Arquivos de fonte do pacote (`deploy/app/fonts/` na integracao/2.1): Inter (Regular, Medium, SemiBold, Bold), InterDisplay (Regular, Medium, SemiBold, Bold, Light), Atkinson Hyperlegible Next (Regular, Medium, Bold), JetBrains Sans (Regular, SemiBold, Bold), JetBrains Mono NL (Regular, SemiBold), Montserrat (Regular, Medium, Bold, ExtraLight-Relogio), Newsreader Medium, Roboto (Regular, Medium, Bold) e os de escrita (Noto Naskh/Sans Arabic, Noto Sans Hebrew, Noto Sans Thai, Noto Sans Symbols 2, Droid Sans Fallback). Não existe nenhum arquivo 800 (ExtraBold) nem Light da Inter de texto. Os nomes abaixo são os caminhos que o carregador monta (`base + "fonts/…"`).

| Papel do arquivo | Arquivo | Peso nominal | Definido em |
|---|---|---|---|
| Inter Display (interface, padrão) — slot Regular | `fonts/InterDisplay-Regular.ttf` | 400 | `text.c:2110` |
| Inter Display — slot Medium | `fonts/InterDisplay-Medium.ttf` | 500 | `text.c:2111` |
| Inter Display — slot Bold | `fonts/InterDisplay-Bold.ttf` | 700 | `text.c:2112` |
| Inter Display — extra [0] (PESO_SEMI) | `fonts/InterDisplay-SemiBold.ttf` | 600 | `text.c:2113` |
| Inter Display — extra [1] (PESO_LEVE) | `fonts/InterDisplay-Light.ttf` | 300 | `text.c:2114` |
| Inter de texto (`PESO_TXT_R/M/S/B`) | `fonts/Inter-Regular.ttf`, `Inter-Medium.ttf`, `Inter-SemiBold.ttf`, `Inter-Bold.ttf` | 400/500/600/700 | `text.c:2115-2118` |
| Montserrat (3 slots) | `Montserrat-Regular/Medium/Bold.ttf` | 400/500/700 | `text.c:2119-2121` |
| Roboto (3 slots) | `Roboto-Regular/Medium/Bold.ttf` | 400/500/700 | `text.c:2122-2124` |
| Atkinson Hyperlegible Next (3 slots) | `AtkinsonHyperlegibleNext-Regular/Medium/Bold.ttf` | 400/500/700 | `text.c:2125-2127` |
| JetBrains Sans (3 slots) | slot0 `JetBrainsSans-Regular`, **slot1 `JetBrainsSans-SemiBold`**, slot2 `JetBrainsSans-Bold` | 400 / 600 (no slot «Medium») / 700 | `text.c:2129-2131` |
| JetBrains Sans extra [0] | `JetBrainsSans-SemiBold.ttf` | 600 | `text.c:2133` |
| Mono do registro (`PESO_MONO_R`/`PESO_MONO_B`) | `JetBrainsMonoNL-Regular.ttf` / `JetBrainsMonoNL-SemiBold.ttf` | 400 / **600** (apesar do nome `_B`) | `text.c:2134-2135` |
| Relógio do descanso (`PESO_FINO`) | `Montserrat-ExtraLight-Relogio.ttf` (só dígitos e «:») | 200 | `text.c:2136`, `text.c:172` |
| Serifa das citações (`PESO_SERIFA`) | `Newsreader-Medium.ttf` (instância estática, só latim) | 500 | `text.c:2137`, `text.c:538` |
| LG webOS (reserva) | `/usr/share/fonts/LG_Display-Light/-Regular.ttf` (Android: `/system/fonts/Roboto-Light/-Regular.ttf`) | slots 0/1/2 = Light/Regular/Regular | `text.c:2141-2151` |
| Droid (reserva) | `/usr/share/fonts/DroidSans.ttf` nos 3 slots | — | `text.c:2153` |
| Reservas de escrita | `DroidSansFallback-Subset.ttf` (CJK), `NotoSansArabic-Regular-Subset.ttf`, `NotoNaskhArabic-Subset.ttf`, `NotoSansThai-Regular.ttf`, `NotoSansHebrew-Regular.ttf`, `NotoSansArabic-Bold-Subset.ttf`, `NotoNaskhArabic-Bold.ttf`, `NotoSansSymbols2-Regular.ttf` | — | `text.c:2162-2180` |

Famílias selecionáveis (`TxtFamilia`, IDs gravados): INTER=0, LG, DROID, MONTSERRAT, ROBOTO, ATKINSON, JETBRAINS (`text.h` enum `TxtFamilia`, `TXT_FAMILIA_N`).

**Como o peso é escolhido.** Cada estilo guarda uma *classe* (`PESO_REGULAR, MEDIUM, BOLD, MONO_R, MONO_B, FINO, SERIFA, SEMI, LEVE, TXT_R, TXT_M, TXT_S, TXT_B`, `text.c:527-552`). `bytesDoPeso` (`text.c:1902-1948`) devolve os bytes do arquivo da classe; se o arquivo falta, `pesoBase` (`text.c:554-561`) rebaixa: SEMI→Bold, LEVE→Regular, TXT_R→Regular, TXT_M→Medium, TXT_S/TXT_B→Bold. Macros de tradução do peso numérico (`text.c:562-569`): `PESO_UI_400=Regular`, `_500=Medium`, `_600=SEMI`, `_700=Bold`, `_800=Bold`. Fontes abertas por `TTF_OpenFontRW(corpo × escala de buffer)` (`text.c:1981`); só LG/Droid recebem `TTF_STYLE_BOLD` sintético (`text.c:1996`).

## 2. Sistema de estilos de texto

| Elemento | O que é | Definido em |
|---|---|---|
| `TxtEstilo` | enum de 413 estilos + `TXT_NFONTES`; tabela `ESTILOS[TXT_NFONTES]` indexada por ele, `{corpo, peso-classe}`; estilos novos vão **sempre no fim** (tabela posicional) | `text.h:15-…`, `text.c:572-982` |
| `TxtLinha` | `{tex, w, h, pw, ph, tinta, corR, corG, corB}` — largura/altura em unidades de layout | `text.h` (typedef `TxtLinha`) |
| Corpo | inteiro em px de 1080p; fonte aberta em `corpoAtual(estilo)*escala` (`ui_size_text` piso 18 só em camada ampliada com escala<1; degrau `txt_degrau_definir`) | `text.c:1112-1121`, `uisizing.h:59` |
| Peso | classe de arquivo da tabela (item 1) | `text.c:572` |
| Tracking | **não existe** no SDL_ttf; só `txt_tracking(estilo,s,r,g,b,x,y,alpha,tracking)` (glifo a glifo; `x=-1` só mede). 137 chamadas de `txt_tracking`; valores literais mais usados: 2.1f (8×), 3.6f, 1.56f, 1.3f, 0.9f (4× cada) | `text.h`, `text.c:4317` |
| Altura de linha | **não é do estilo**: `txt_bloco*` recebe `leading` do chamador (`text.c:4563`, `4682-4718`); o bloco de add-on usa `max(altura+2, 28)` (`text.c:4013`) | — |
| API | `txt_linha`/`_bruta`/`_familia` (traduz com `i18n` vs. verbatim), `txt_linha_corta*`, `txt_bloco`, `txt_bloco_corta`, `txt_bloco_dir`, `txt_bloco_centro_bruto`, `txt_desenhar`/`_alpha`/`_tom`/`_rect`/`_peso`/`_borda`, `txt_glifos`, `txt_cabe_bruta`, `txt_largura*`, `txt_tracking`, `txt_papel`, `txt_papel_vod` | `text.h` |
| Troca de peso no foco | `texto_peso(leve,forte,x,cy,f,r,g,b,a)`: cruza duas linhas prontas esticadas à mesma caixa, sem rasterizar por quadro | `textopeso.h` |
| Contagem de chamadas (src inteiro) | `txt_linha_corta*` 1 482 · `txt_bloco*` 735 · `txt_largura` 419 · `txt_desenhar_tom` 198 · `txt_tracking` 137 · `txt_cabe_bruta` 13 · `txt_glifos` 6 · `txt_papel/txt_papel_vod/fluxo00_txt/F00_TXT/PN_TXT` 366 | grep |

## 3. Papéis nomeados

### 3a. Tokens de papel `NV_TXT_*` (gerados do `componentes2.lib.pen`)

Fonte: `nv_tokens.h` (cabeçalho: «GERADO por tools/tokens/gen-nv-tokens.py… NAO EDITE A MAO», `nv_tokens.h:1-4`). O par `(SIZE, WEIGHT)` é resolvido para um `TxtEstilo` por `txt_papel(corpo, peso)` via `PAPEIS` (`text.c:984-1008`); **par sem entrada cai em `TXT_PAPEL_BODY` 21/400** (`text.c:1092-1096`).

| Papel | px | peso token | Estilo resolvido (px / arquivo real) | Definido em | Usos de `_SIZE` / `_WEIGHT` (inclui a 1 linha da tabela `PAPEIS`, `text.c:984-1008`) |
|---|---|---|---|---|---|
| `stat` | 44 | 800 | `TXT_PAPEL_STAT` 44 px / InterDisplay-Bold (700) | `nv_tokens.h:46` + `nv_tokens.h:47` | 4 / 4 |
| `display` | 40 | 700 | `TXT_PAPEL_DISPLAY` 40 px / InterDisplay-Bold (700) | `nv_tokens.h:23` + `nv_tokens.h:24` | 9 / 7 |
| `title` | 28 | 700 | `TXT_PAPEL_TITLE` 28 px / InterDisplay-Bold (700) | `nv_tokens.h:48` + `nv_tokens.h:49` | 42 / 56 |
| `section` | 24 | 700 | `TXT_PAPEL_SECTION` 24 px / InterDisplay-Bold (700) | `nv_tokens.h:44` + `nv_tokens.h:45` | 5 / 4 |
| `label` | 22 | 600 | `TXT_PAPEL_LABEL` 22 px / InterDisplay-SemiBold (600) | `nv_tokens.h:31` + `nv_tokens.h:32` | 73 / 68 |
| `body_l` | 22 | 500 | `TXT_PAPEL_BODY_L` 22 px / InterDisplay-Medium (500) | `nv_tokens.h:13` + `nv_tokens.h:16` | 53 / 35 |
| `body_l_strong` | 22 | 600 | `TXT_PAPEL_BODY_L_STRONG` 22 px / InterDisplay-SemiBold (600) | `nv_tokens.h:14` + `nv_tokens.h:15` | 12 / 9 |
| `body` | 21 | 400 | `TXT_PAPEL_BODY` 21 px / InterDisplay-Regular (400) | `nv_tokens.h:17` + `nv_tokens.h:18` | 105 / 114 |
| `label_s` | 18 | 700 | `TXT_PAPEL_LABEL_S` 18 px / InterDisplay-Bold (700) | `nv_tokens.h:29` + `nv_tokens.h:30` | 40 / 19 |
| `caption` | 16 | 500 | `TXT_PAPEL_CAPTION` 16 px / InterDisplay-Medium (500) | `nv_tokens.h:19` + `nv_tokens.h:22` | 99 / 89 |
| `caption_strong` | 16 | 600 | `TXT_PAPEL_CAPTION_STRONG` 16 px / InterDisplay-SemiBold (600) | `nv_tokens.h:20` + `nv_tokens.h:21` | 40 / 35 |
| `hero` | 52 | 700 | `TXT_PAPEL_HERO` 52 px / InterDisplay-Bold (700) | `nv_tokens.h:27` + `nv_tokens.h:28` | 5 / 8 |
| `osk_glyph` | 32 | — | `TXT_PAPEL_OSK_GLYPH` 32 px / InterDisplay-Medium (500) | `nv_tokens.h:39` | 10 / 0 |
| `min` | 14 | 700 | `TXT_PAPEL_MIN` 14 px / InterDisplay-Bold (700) | `nv_tokens.h:35` + `nv_tokens.h:36` | 19 / 14 |
| `row` | 25 | 500 | `TXT_PAPEL_ROW` 25 px / InterDisplay-Medium (500) | `nv_tokens.h:42` + `nv_tokens.h:43` | 10 / 6 |
| `num` | 26 | 600 | `TXT_M6_NUM` 26 px / InterDisplay-SemiBold (600) | `nv_tokens.h:37` + `nv_tokens.h:38` | 4 / 2 |
| `metric` | 88 | 700 | sem entrada fixa (ver nota) | `nv_tokens.h:33` + `nv_tokens.h:34` | 0 / 0 |
| `osk_wide` | 28 | — | sem entrada fixa (ver nota) | `nv_tokens.h:40` | 0 / 0 |
| `flow00_initial` | 88 | — | `TXT_PAPEL_FLOW00_INITIAL` 88 px / InterDisplay-Bold (700) | `nv_tokens.h:26` | 3 / 0 |
| `flow00_clock_initial` | 17 | — | sem entrada fixa (ver nota) | `nv_tokens.h:25` | 0 / 0 |
| `row_focus` | 25 (mesmo `row_size`) | 600 | `TXT_PAPEL_ROW_FOCUS` 25 px / InterDisplay-SemiBold (600) | `nv_tokens.h:41`, `text.c:796` | 0 / 4 |

Notas dos papéis sem entrada própria: `osk_glyph` 32 px usa peso `body_l` (500) em repouso e `label` (600) em foco (`TXT_PAPEL_OSK_GLYPH`/`_FOCUS`, `text.c:997-998`); `osk_wide` 28 (`nv_tokens.h:40`), `metric` 88/700 (`nv_tokens.h:33`) e `flow00_clock_initial` 17 (`nv_tokens.h:25`) **não são referenciados em nenhum outro arquivo do src** (só definidos; `grep` fora de `nv_tokens.h` = 0). O corpo 88/700 e 26/600 existem como estilos por outras vias (`TXT_VOD_88B`, `fluxo00_ui.h:15`; `TXT_M6_NUM`, `text.c:793`). Peso 800 de `stat` (`nv_tokens.h:47`) é rebaixado para o arquivo Bold 700 (`PESO_UI_800 = PESO_BOLD`, `text.c:569`; `TXT_PAPEL_STAT` está como `PESO_UI(NV_TXT_STAT_WEIGHT)`).

### 3b. Padrão Nuvio (`padrao_nuvio.h`) e Fluxo 00

| Símbolo | Regra | Estilo resultante | Definido em | Usos |
|---|---|---|---|---|
| `pn_corpo(c)` | `c<=18 → 18`; `<=22 → 22`; `<=28 → 26`; senão `c` | — | `padrao_nuvio.h:86` | 2 (nome) |
| `pn_estilo(corpo,peso)` | `fluxo00_txt(pn_corpo(corpo), (c==26 && peso<500) ? 500 : peso)` | — | `padrao_nuvio.h:87-90` | 9 |
| `PN_NOME` | `pn_estilo(26,600)` | `TXT_VOD_26S` 26/600 Inter-SemiBold | `padrao_nuvio.h:92`, `fluxo00_ui.h:16` | 9 |
| `PN_APOIO` | `pn_estilo(18,500)` | `TXT_VOD_18M` 18/500 Inter-Medium | `padrao_nuvio.h:93`, `text.c:1025` | 4 |
| `PN_VALOR` | `pn_estilo(22,500)` | `TXT_VOD_22M` 22/500 Inter-Medium | `padrao_nuvio.h:94`, `text.c:1018` | 14 |
| `PN_TXT(papel)` | `pn_estilo(NV_TXT_<papel>_SIZE, NV_TXT_<papel>_WEIGHT)` | depende do papel | `padrao_nuvio.h:97` | 19 |
| `F00_TXT(papel)` / `fluxo00_txt(c,p)` | tabela de 14 pares → `TXT_VOD_*`; fora dela `txt_papel_vod(c,p)` e, fora desta, `txt_papel` → `TXT_PAPEL_BODY` | — | `fluxo00_ui.h:12-24` | 65 (F00_TXT) |
| `pn_rotulo(fino)` | `fino ? TXT_CB_20B : TXT_CB_22B` (rótulo de botão/aba) | 20/600 / 22/600 | `padrao_nuvio.h:246` | — |
| `AJ_TEXTO(e)` (Ajustes) | **identidade** `(e)` fora do desktop; com `NV_DESKTOP_UI` e `layout_desktop_ativo()` troca `TXT_V2_LN→TXT_V3_LN`, `TXT_V2_LN_B→TXT_V3_LN_B`, `TXT_V2_24→TXT_V2_28`, `TXT_V2_18→TXT_AJ_TEXTO`, `TXT_V3_INSP→TXT_V3_VAL` | — | `ajustes_ux_desenho.inc:221-233` | 40+ chamadas em `ajTxt*` |

### 3c. Todos os estilos `TXT_*` (413)

Colunas: **px** = `ESTILOS[i].corpo` (valor-base 1080p; `corpoAtual` pode escalar, ver §4) · **arquivo (peso)** = arquivo que a classe abre na família Inter · **def.** = linha no enum (`text.h`) e linha da entrada em `ESTILOS` (`text.c`) · **usos** = ocorrências do nome no código (sem comentários nem tabelas de mapeamento). Estilos `TXT_LEG_*` e `TXT_SINOPSE_*` também são alcançados por aritmética de índice — o «0» deles não significa não usado.

| Estilo | px | Arquivo (peso) | def. text.h / text.c | usos |
|---|---|---|---|---|
| `TXT_TITULO1` | 76 | InterDisplay-Bold (700) | 16 / 573 | 18 |
| `TXT_TITULO2` | 56 | InterDisplay-Bold (700) | 16 / 580 | 68 |
| `TXT_TITULO3` | 48 | InterDisplay-Bold (700) | 16 / 581 | 68 |
| `TXT_HEADLINE` | 38 | InterDisplay-Medium (500) | 16 / 582 | 67 |
| `TXT_BODY` | 25 | InterDisplay-Medium (500) | 17 / 583 | 140 |
| `TXT_CALLOUT` | 28 | InterDisplay-Medium (500) | 17 / 584 | 97 |
| `TXT_CAPTION` | 22 | InterDisplay-Regular (400) | 17 / 585 | 300 |
| `TXT_CAPTION2` | 21 | InterDisplay-Regular (400) | 17 / 586 | 241 |
| `TXT_MINI` | 15 | InterDisplay-Bold (700) | 17 / 590 | 129 |
| `TXT_PLR_TITULO` | 56 | InterDisplay-Bold (700) | 21 / 594 | 0 |
| `TXT_PLR_CORPO` | 32 | InterDisplay-Regular (400) | 21 / 595 | 7 |
| `TXT_ROW_TITULO` | 33 | InterDisplay-Bold (700) | 21 / 596 | 20 |
| `TXT_HERO_SEC` | 18 | InterDisplay-Bold (700) | 21 / 599 | 16 |
| `TXT_DET_BOTAO` | 25 | InterDisplay-Medium (500) | 25 / 604 | 20 |
| `TXT_DET_META` | 25 | InterDisplay-Regular (400) | 26 / 605 | 5 |
| `TXT_DET_SIN` | 28 | InterDisplay-Regular (400) | 27 / 606 | 15 |
| `TXT_DET_META2` | 23 | InterDisplay-Regular (400) | 28 / 607 | 90 |
| `TXT_HERO_META` | 21 | InterDisplay-Medium (500) | 32 / 608 | 94 |
| `TXT_HERO_SIN` | 22 | InterDisplay-Regular (400) | 35 / 609 | 8 |
| `TXT_PG_RELOGIO` | 26 | InterDisplay-Medium (500) | 41 / 610 | 5 |
| `TXT_PG_FIM` | 22 | InterDisplay-Regular (400) | 41 / 611 | 61 |
| `TXT_PG_ROTULO` | 22 | InterDisplay-Medium (500) | 41 / 612 | 25 |
| `TXT_PG_GRAV` | 22 | InterDisplay-Regular (400) | 41 / 613 | 0 |
| `TXT_PAINEL_TITULO` | 34 | InterDisplay-Medium (500) | 42 / 617 | 0 |
| `TXT_PAINEL_ITEM` | 26 | InterDisplay-Medium (500) | 42 / 618 | 12 |
| `TXT_CW_TITULO` | 28 | InterDisplay-Medium (500) | 43 / 619 | 11 |
| `TXT_CW_META` | 23 | InterDisplay-Regular (400) | 43 / 620 | 11 |
| `TXT_CW_BADGE` | 20 | InterDisplay-Medium (500) | 43 / 621 | 2 |
| `TXT_RANK` | 110 | InterDisplay-Bold (700) | 44 / 622 | 7 |
| `TXT_LEG_50` | 20 | InterDisplay-Regular (400) | 47 / 623 | 12 |
| `TXT_LEG_60` | 24 | InterDisplay-Regular (400) | 47 / 623 | 0 |
| `TXT_LEG_70` | 28 | InterDisplay-Regular (400) | 47 / 623 | 0 |
| `TXT_LEG_80` | 32 | InterDisplay-Regular (400) | 47 / 624 | 0 |
| `TXT_LEG_90` | 36 | InterDisplay-Regular (400) | 48 / 624 | 0 |
| `TXT_LEG_100` | 40 | InterDisplay-Regular (400) | 48 / 624 | 2 |
| `TXT_LEG_110` | 44 | InterDisplay-Regular (400) | 48 / 625 | 0 |
| `TXT_LEG_120` | 48 | InterDisplay-Regular (400) | 48 / 625 | 0 |
| `TXT_LEG_130` | 52 | InterDisplay-Regular (400) | 49 / 625 | 0 |
| `TXT_LEG_140` | 56 | InterDisplay-Regular (400) | 49 / 626 | 1 |
| `TXT_LEG_150` | 60 | InterDisplay-Regular (400) | 49 / 626 | 2 |
| `TXT_LEG_160` | 64 | InterDisplay-Regular (400) | 49 / 626 | 0 |
| `TXT_LEG_170` | 68 | InterDisplay-Regular (400) | 50 / 627 | 0 |
| `TXT_LEG_180` | 72 | InterDisplay-Regular (400) | 50 / 627 | 1 |
| `TXT_LEG_190` | 76 | InterDisplay-Regular (400) | 50 / 627 | 0 |
| `TXT_LEG_200` | 80 | InterDisplay-Regular (400) | 50 / 628 | 0 |
| `TXT_LEG_210` | 84 | InterDisplay-Regular (400) | 51 / 629 | 0 |
| `TXT_LEG_220` | 88 | InterDisplay-Regular (400) | 51 / 629 | 0 |
| `TXT_LEG_230` | 92 | InterDisplay-Regular (400) | 51 / 629 | 0 |
| `TXT_LEG_240` | 96 | InterDisplay-Regular (400) | 51 / 630 | 0 |
| `TXT_LEG_250` | 100 | InterDisplay-Regular (400) | 51 / 630 | 0 |
| `TXT_LEG_260` | 104 | InterDisplay-Regular (400) | 52 / 631 | 0 |
| `TXT_LEG_270` | 108 | InterDisplay-Regular (400) | 52 / 631 | 0 |
| `TXT_LEG_280` | 112 | InterDisplay-Regular (400) | 52 / 631 | 0 |
| `TXT_LEG_290` | 116 | InterDisplay-Regular (400) | 52 / 632 | 0 |
| `TXT_LEG_300` | 120 | InterDisplay-Regular (400) | 52 / 632 | 5 |
| `TXT_RANK_GRANDE` | 260 | InterDisplay-Bold (700) | 55 / 633 | 4 |
| `TXT_ILHA_TITULO` | 40 | InterDisplay-Bold (700) | 61 / 636 | 99 |
| `TXT_ILHA_SECAO` | 22 | InterDisplay-Bold (700) | 62 / 637 | 9 |
| `TXT_ILHA_NOME` | 24 | InterDisplay-Bold (700) | 63 / 638 | 147 |
| `TXT_ILHA_CORPO` | 24 | InterDisplay-Regular (400) | 64 / 639 | 79 |
| `TXT_ILHA_SEG` | 19 | InterDisplay-Bold (700) | 65 / 640 | 27 |
| `TXT_ILHA_SUB` | 19 | InterDisplay-Regular (400) | 66 / 641 | 177 |
| `TXT_ILHA_NUM` | 16 | InterDisplay-Regular (400) | 67 / 642 | 19 |
| `TXT_ILHA_HORA` | 15 | InterDisplay-Regular (400) | 68 / 643 | 50 |
| `TXT_ILHA_INICIAL` | 20 | InterDisplay-Bold (700) | 69 / 644 | 14 |
| `TXT_ILHA_ITEM` | 22 | InterDisplay-Bold (700) | 73 / 645 | 48 |
| `TXT_ILHA_META` | 19 | InterDisplay-Regular (400) | 73 / 646 | 15 |
| `TXT_ILHA_GENERO` | 17 | InterDisplay-Regular (400) | 73 / 647 | 100 |
| `TXT_ILHA_APOIO` | 16 | InterDisplay-Regular (400) | 73 / 648 | 93 |
| `TXT_ILHA_PERGUNTA` | 36 | InterDisplay-Bold (700) | 76 / 649 | 26 |
| `TXT_ILHA_TEXTO` | 20 | InterDisplay-Regular (400) | 76 / 650 | 63 |
| `TXT_ILHA_FORTE` | 25 | InterDisplay-Bold (700) | 81 / 651 | 34 |
| `TXT_AJ_ITEM` | 23 | InterDisplay-Medium (500) | 90 / 653 | 31 |
| `TXT_AJ_ROTULO` | 25 | InterDisplay-Medium (500) | 90 / 654 | 15 |
| `TXT_AJ_VALOR` | 22 | InterDisplay-Medium (500) | 90 / 655 | 5 |
| `TXT_AJ_CHIP` | 18 | InterDisplay-Bold (700) | 90 / 656 | 18 |
| `TXT_AJ_INSP` | 33 | InterDisplay-Bold (700) | 90 / 657 | 22 |
| `TXT_AJ_KBD` | 15 | InterDisplay-Bold (700) | 91 / 658 | 24 |
| `TXT_AJ_ESTADO` | 18 | InterDisplay-Regular (400) | 91 / 659 | 56 |
| `TXT_AJ_CAPS13` | 14 | InterDisplay-Bold (700) | 91 / 660 | 36 |
| `TXT_AJ_MINI9` | 9 | InterDisplay-Regular (400) | 91 / 661 | 1 |
| `TXT_AJ_MINI9B` | 9 | InterDisplay-Bold (700) | 91 / 662 | 1 |
| `TXT_AJ_VALOR18` | 19 | InterDisplay-Medium (500) | 92 / 663 | 2 |
| `TXT_AJ_NUM58` | 58 | InterDisplay-Bold (700) | 92 / 664 | 15 |
| `TXT_AJ_NUM64` | 64 | InterDisplay-Bold (700) | 92 / 665 | 13 |
| `TXT_AJ_NUM110` | 110 | InterDisplay-Bold (700) | 92 / 666 | 6 |
| `TXT_AJ_TIT28` | 29 | InterDisplay-Bold (700) | 92 / 667 | 16 |
| `TXT_AJ_MINI12` | 13 | InterDisplay-Bold (700) | 93 / 668 | 17 |
| `TXT_AJ_MINI13` | 14 | InterDisplay-Regular (400) | 93 / 669 | 6 |
| `TXT_AJ_MINI14` | 15 | InterDisplay-Regular (400) | 93 / 670 | 16 |
| `TXT_AJ_16B` | 17 | InterDisplay-Bold (700) | 93 / 671 | 34 |
| `TXT_AJ_SUB` | 20 | InterDisplay-Regular (400) | 94 / 672 | 79 |
| `TXT_AJ_SEG` | 20 | InterDisplay-Bold (700) | 94 / 673 | 57 |
| `TXT_AJ_18` | 19 | InterDisplay-Regular (400) | 94 / 674 | 65 |
| `TXT_AJ_SECAO` | 23 | InterDisplay-Bold (700) | 94 / 675 | 9 |
| `TXT_AJ_TEXTO` | 22 | InterDisplay-Regular (400) | 94 / 676 | 82 |
| `TXT_AJ_NOME` | 25 | InterDisplay-Bold (700) | 94 / 677 | 13 |
| `TXT_G14B` | 14 | InterDisplay-Bold (700) | 99 / 679 | 7 |
| `TXT_G16B` | 16 | InterDisplay-Bold (700) | 100 / 680 | 29 |
| `TXT_G18R` | 18 | InterDisplay-Regular (400) | 101 / 681 | 34 |
| `TXT_G18M` | 18 | InterDisplay-Medium (500) | 102 / 682 | 87 |
| `TXT_G19M` | 19 | InterDisplay-Medium (500) | 103 / 683 | 20 |
| `TXT_G20B` | 20 | InterDisplay-Bold (700) | 104 / 684 | 24 |
| `TXT_G20M` | 20 | InterDisplay-Medium (500) | 105 / 685 | 100 |
| `TXT_G21B` | 21 | InterDisplay-Bold (700) | 106 / 686 | 83 |
| `TXT_G22M` | 22 | InterDisplay-Medium (500) | 107 / 687 | 106 |
| `TXT_G23B` | 23 | InterDisplay-Bold (700) | 108 / 688 | 75 |
| `TXT_G26B` | 26 | InterDisplay-Bold (700) | 109 / 689 | 48 |
| `TXT_G28B` | 28 | InterDisplay-Bold (700) | 110 / 690 | 24 |
| `TXT_G30B` | 30 | InterDisplay-Bold (700) | 111 / 691 | 42 |
| `TXT_G30M` | 30 | InterDisplay-Medium (500) | 112 / 692 | 4 |
| `TXT_G52B` | 52 | InterDisplay-Bold (700) | 113 / 693 | 10 |
| `TXT_G21BB` | 21 | InterDisplay-Bold (700) | 114 / 694 | 0 |
| `TXT_G21S` | 21 | InterDisplay-SemiBold (600) | 115 / 695 | 10 |
| `TXT_MONO18` | 18 | JetBrainsMonoNL-Regular (400) | 122 / 697 | 2 |
| `TXT_MONO18B` | 18 | JetBrainsMonoNL-SemiBold (600) | 123 / 698 | 2 |
| `TXT_MONO16` | 16 | JetBrainsMonoNL-Regular (400) | 124 / 699 | 4 |
| `TXT_MONO15` | 15 | JetBrainsMonoNL-Regular (400) | 125 / 700 | 7 |
| `TXT_MONO14` | 14 | JetBrainsMonoNL-Regular (400) | 126 / 701 | 2 |
| `TXT_MONO13` | 13 | JetBrainsMonoNL-Regular (400) | 127 / 702 | 2 |
| `TXT_MONO19` | 19 | JetBrainsMonoNL-Regular (400) | 128 / 703 | 1 |
| `TXT_LOG_N44` | 44 | InterDisplay-Bold (700) | 129 / 704 | 6 |
| `TXT_LOG_T34` | 35 | InterDisplay-Bold (700) | 130 / 705 | 13 |
| `TXT_LOG_COD` | 88 | InterDisplay-Bold (700) | 131 / 706 | 7 |
| `TXT_LOG_19B` | 19 | InterDisplay-Bold (700) | 132 / 707 | 8 |
| `TXT_LOG_18B` | 18 | InterDisplay-Bold (700) | 133 / 708 | 6 |
| `TXT_MONO14B` | 14 | JetBrainsMonoNL-SemiBold (600) | 134 / 709 | 1 |
| `TXT_LOG_T31` | 31 | InterDisplay-Bold (700) | 135 / 710 | 0 |
| `TXT_NOV_TITULO` | 51 | InterDisplay-Bold (700) | 138 / 711 | 21 |
| `TXT_G28R` | 28 | InterDisplay-Regular (400) | 139 / 712 | 6 |
| `TXT_V2_MENU` | 33 | InterDisplay-Medium (500) | 144 / 713 | 1 |
| `TXT_V2_MENU_B` | 33 | InterDisplay-Bold (700) | 145 / 714 | 1 |
| `TXT_V2_26` | 26 | InterDisplay-Regular (400) | 146 / 715 | 60 |
| `TXT_V2_TIT` | 54 | InterDisplay-Bold (700) | 147 / 716 | 18 |
| `TXT_V2_KICK` | 19 | InterDisplay-Bold (700) | 148 / 717 | 16 |
| `TXT_V2_CHIP` | 23 | InterDisplay-Bold (700) | 149 / 718 | 0 |
| `TXT_V2_GRUPO` | 29 | InterDisplay-Bold (700) | 150 / 719 | 27 |
| `TXT_V2_24` | 24 | InterDisplay-Regular (400) | 151 / 720 | 70 |
| `TXT_V2_ROT` | 34 | InterDisplay-Medium (500) | 152 / 721 | 9 |
| `TXT_V2_28` | 28 | InterDisplay-Regular (400) | 153 / 722 | 8 |
| `TXT_V2_SEG` | 25 | InterDisplay-Bold (700) | 154 / 723 | 39 |
| `TXT_V2_INSP` | 42 | InterDisplay-Bold (700) | 155 / 724 | 5 |
| `TXT_V2_KBD20` | 21 | InterDisplay-Bold (700) | 156 / 725 | 5 |
| `TXT_V2_KBD18` | 19 | InterDisplay-Bold (700) | 157 / 726 | 12 |
| `TXT_V2_NUM` | 53 | InterDisplay-Bold (700) | 158 / 727 | 1 |
| `TXT_V2_NUM150` | 172 | InterDisplay-Bold (700) | 159 / 728 | 8 |
| `TXT_V2_36B` | 36 | InterDisplay-Bold (700) | 160 / 729 | 5 |
| `TXT_V2_18` | 18 | InterDisplay-Regular (400) | 161 / 730 | 32 |
| `TXT_V2_LN` | 26 | InterDisplay-Medium (500) | 163 / 731 | 46 |
| `TXT_V2_LN_B` | 26 | InterDisplay-Bold (700) | 164 / 732 | 60 |
| `TXT_V2_A3TIT` | 48 | InterDisplay-Bold (700) | 165 / 733 | 10 |
| `TXT_ILHA_NOME_L` | 28 | InterDisplay-Bold (700) | 167 / 734 | 6 |
| `TXT_ILHA_SUB_L` | 22 | InterDisplay-Regular (400) | 167 / 735 | 54 |
| `TXT_ILHA_HORA_L` | 17 | InterDisplay-Regular (400) | 167 / 736 | 2 |
| `TXT_W20_HERO` | 124 | InterDisplay-Bold (700) | 170 / 737 | 0 |
| `TXT_W20_24B` | 24 | InterDisplay-Bold (700) | 170 / 738 | 9 |
| `TXT_DESC_HORA` | 230 | Montserrat-ExtraLight-Relogio (200) | 171 / 739 | 1 |
| `TXT_V3_NOME` | 41 | InterDisplay-Bold (700) | 174 / 740 | 2 |
| `TXT_V3_VALOR` | 33 | InterDisplay-Regular (400) | 175 / 741 | 4 |
| `TXT_V3_CHIP` | 29 | InterDisplay-Bold (700) | 176 / 742 | 3 |
| `TXT_V3_CHIP_R` | 29 | InterDisplay-Regular (400) | 177 / 743 | 6 |
| `TXT_V3_DESC` | 36 | InterDisplay-Bold (700) | 178 / 744 | 5 |
| `TXT_V3_SUB` | 29 | InterDisplay-Regular (400) | 179 / 745 | 14 |
| `TXT_V3_LN` | 32 | InterDisplay-Medium (500) | 180 / 746 | 8 |
| `TXT_V3_LN_B` | 32 | InterDisplay-Bold (700) | 181 / 747 | 13 |
| `TXT_V3_GRP` | 32 | InterDisplay-Bold (700) | 182 / 748 | 1 |
| `TXT_V3_VAL` | 32 | InterDisplay-Regular (400) | 183 / 749 | 1 |
| `TXT_V3_BEN` | 25 | InterDisplay-Regular (400) | 184 / 750 | 4 |
| `TXT_V3_PILL` | 26 | InterDisplay-Bold (700) | 185 / 751 | 0 |
| `TXT_V3_SELO` | 18 | InterDisplay-Bold (700) | 186 / 752 | 0 |
| `TXT_V3_INSP` | 28 | InterDisplay-Regular (400) | 187 / 753 | 20 |
| `TXT_V3_INSP_B` | 28 | InterDisplay-Bold (700) | 188 / 754 | 2 |
| `TXT_DET_META_FORTE` | 26 | InterDisplay-Bold (700) | 192 / 755 | 4 |
| `TXT_DET_META_GEN` | 26 | InterDisplay-Medium (500) | 193 / 756 | 5 |
| `TXT_TV_ROTULO` | 25 | InterDisplay-Medium (500) | 198 / 757 | 1 |
| `TXT_TV_SECAO` | 24 | InterDisplay-Bold (700) | 199 / 758 | 2 |
| `TXT_HERO_SIN_GRANDE` | 24 | InterDisplay-Regular (400) | 200 / 759 | 1 |
| `TXT_SINOPSE_19` | 19 | InterDisplay-Regular (400) | 202 / 760 | 1 |
| `TXT_SINOPSE_21` | 21 | InterDisplay-Regular (400) | 202 / 760 | 1 |
| `TXT_SINOPSE_22` | 22 | InterDisplay-Regular (400) | 202 / 760 | 1 |
| `TXT_SINOPSE_23` | 23 | InterDisplay-Regular (400) | 202 / 760 | 1 |
| `TXT_SINOPSE_24` | 24 | InterDisplay-Regular (400) | 203 / 761 | 1 |
| `TXT_SINOPSE_25` | 25 | InterDisplay-Regular (400) | 203 / 761 | 1 |
| `TXT_SINOPSE_26` | 26 | InterDisplay-Regular (400) | 203 / 761 | 2 |
| `TXT_SINOPSE_27` | 27 | InterDisplay-Regular (400) | 203 / 761 | 1 |
| `TXT_SINOPSE_28` | 28 | InterDisplay-Regular (400) | 204 / 762 | 2 |
| `TXT_SINOPSE_29` | 29 | InterDisplay-Regular (400) | 204 / 762 | 1 |
| `TXT_SINOPSE_30` | 30 | InterDisplay-Regular (400) | 204 / 762 | 1 |
| `TXT_SINOPSE_31` | 31 | InterDisplay-Regular (400) | 204 / 762 | 1 |
| `TXT_SINOPSE_33` | 33 | InterDisplay-Regular (400) | 205 / 763 | 1 |
| `TXT_SINOPSE_34` | 34 | InterDisplay-Regular (400) | 205 / 763 | 1 |
| `TXT_SINOPSE_35` | 35 | InterDisplay-Regular (400) | 205 / 763 | 1 |
| `TXT_SINOPSE_39` | 39 | InterDisplay-Regular (400) | 205 / 763 | 1 |
| `TXT_SINOPSE_20` | 20 | InterDisplay-Regular (400) | 206 / 764 | 1 |
| `TXT_MUS_TIT` | 58 | InterDisplay-Bold (700) | 207 / 765 | 1 |
| `TXT_MUS_ART` | 27 | InterDisplay-Regular (400) | 207 / 765 | 1 |
| `TXT_MUS_TRACK` | 28 | InterDisplay-Medium (500) | 207 / 765 | 1 |
| `TXT_MUS_KICK` | 16 | InterDisplay-Bold (700) | 207 / 766 | 2 |
| `TXT_MUS_17` | 17 | InterDisplay-Regular (400) | 207 / 766 | 4 |
| `TXT_MUS_16` | 16 | InterDisplay-Regular (400) | 207 / 766 | 5 |
| `TXT_HERO_META_G` | 24 | InterDisplay-Medium (500) | 208 / 767 | 3 |
| `TXT_HERO_META_GG` | 27 | InterDisplay-Medium (500) | 209 / 768 | 1 |
| `TXT_FILMO_ANO` | 84 | InterDisplay-Bold (700) | 210 / 769 | 1 |
| `TXT_PEN_ROW` | 22 | InterDisplay-Bold (700) | 211 / 770 | 0 |
| `TXT_PEN_VALUE` | 19 | InterDisplay-Regular (400) | 212 / 771 | 0 |
| `TXT_PAPEL_STAT` | 44 | InterDisplay-Bold (700) | 217 / 772 | 2 |
| `TXT_PAPEL_DISPLAY` | 40 | InterDisplay-Bold (700) | 217 / 773 | 27 |
| `TXT_PAPEL_TITLE` | 28 | InterDisplay-Bold (700) | 217 / 774 | 76 |
| `TXT_PAPEL_SECTION` | 24 | InterDisplay-Bold (700) | 217 / 775 | 13 |
| `TXT_PAPEL_LABEL` | 22 | InterDisplay-SemiBold (600) | 218 / 776 | 24 |
| `TXT_PAPEL_BODY_L` | 22 | InterDisplay-Medium (500) | 218 / 777 | 193 |
| `TXT_PAPEL_BODY_L_STRONG` | 22 | InterDisplay-SemiBold (600) | 218 / 778 | 97 |
| `TXT_PAPEL_BODY` | 21 | InterDisplay-Regular (400) | 218 / 779 | 161 |
| `TXT_PAPEL_LABEL_S` | 18 | InterDisplay-Bold (700) | 219 / 780 | 56 |
| `TXT_PAPEL_CAPTION` | 16 | InterDisplay-Medium (500) | 219 / 781 | 197 |
| `TXT_PAPEL_CAPTION_STRONG` | 16 | InterDisplay-SemiBold (600) | 219 / 782 | 53 |
| `TXT_PAPEL_HERO` | 52 | InterDisplay-Bold (700) | 219 / 783 | 18 |
| `TXT_PAPEL_OSK_GLYPH` | 32 | InterDisplay-Medium (500) | 220 / 784 | 1 |
| `TXT_PAPEL_OSK_GLYPH_FOCUS` | 32 | InterDisplay-SemiBold (600) | 220 / 785 | 1 |
| `TXT_PAPEL_MIN` | 14 | InterDisplay-Bold (700) | 220 / 786 | 32 |
| `TXT_M6_TITULO` | 28 | InterDisplay-Bold (700) | 223 / 787 | 15 |
| `TXT_M6_LABEL` | 22 | InterDisplay-SemiBold (600) | 224 / 788 | 18 |
| `TXT_M6_META` | 22 | InterDisplay-Medium (500) | 225 / 789 | 4 |
| `TXT_M6_CORPO` | 21 | InterDisplay-Regular (400) | 226 / 790 | 13 |
| `TXT_M6_CAP_FORTE` | 16 | InterDisplay-SemiBold (600) | 227 / 791 | 24 |
| `TXT_M6_CAP` | 16 | InterDisplay-Medium (500) | 228 / 792 | 20 |
| `TXT_M6_NUM` | 26 | InterDisplay-SemiBold (600) | 229 / 793 | 0 |
| `TXT_PAPEL_FLOW00_INITIAL` | 88 | InterDisplay-Bold (700) | 230 / 794 | 6 |
| `TXT_PAPEL_ROW` | 25 | InterDisplay-Medium (500) | 231 / 795 | 6 |
| `TXT_PAPEL_ROW_FOCUS` | 25 | InterDisplay-SemiBold (600) | 231 / 796 | 1 |
| `TXT_PAPEL_T34B` | 34 | InterDisplay-Bold (700) | 236 / 797 | 3 |
| `TXT_PAPEL_T34` | 34 | InterDisplay-Regular (400) | 237 / 798 | 1 |
| `TXT_PAPEL_T44` | 44 | InterDisplay-Regular (400) | 238 / 799 | 2 |
| `TXT_PAPEL_T28M` | 28 | InterDisplay-Medium (500) | 239 / 800 | 9 |
| `TXT_PAPEL_T22B` | 22 | InterDisplay-Bold (700) | 240 / 801 | 45 |
| `TXT_PAPEL_T16B` | 16 | InterDisplay-Bold (700) | 241 / 802 | 4 |
| `TXT_SENSE_DIAL` | 80 | InterDisplay-Medium (500) | 242 / 803 | 2 |
| `TXT_SENSE_TIT` | 34 | InterDisplay-SemiBold (600) | 243 / 804 | 4 |
| `TXT_SENSE_HEROI` | 46 | InterDisplay-SemiBold (600) | 244 / 805 | 0 |
| `TXT_SENSE_GUIA` | 50 | InterDisplay-SemiBold (600) | 245 / 806 | 0 |
| `TXT_EX_TIT` | 44 | InterDisplay-SemiBold (600) | 246 / 807 | 5 |
| `TXT_EX_SUB` | 23 | InterDisplay-Regular (400) | 247 / 808 | 12 |
| `TXT_EX_META` | 18 | InterDisplay-Regular (400) | 248 / 809 | 10 |
| `TXT_PA_MARCA` | 36 | InterDisplay-SemiBold (600) | 250 / 810 | 3 |
| `TXT_PA_KICK` | 22 | InterDisplay-Medium (500) | 251 / 811 | 2 |
| `TXT_PA_KICK2` | 22 | InterDisplay-Regular (400) | 252 / 812 | 1 |
| `TXT_PA_SIN` | 25 | InterDisplay-Regular (400) | 253 / 813 | 5 |
| `TXT_PA_BOT` | 22 | InterDisplay-Medium (500) | 254 / 814 | 1 |
| `TXT_PA_BOTF` | 22 | InterDisplay-Bold (700) | 255 / 815 | 1 |
| `TXT_PA_H2` | 26 | InterDisplay-SemiBold (600) | 256 / 816 | 2 |
| `TXT_PA_CONT` | 21 | InterDisplay-Medium (500) | 257 / 817 | 1 |
| `TXT_PA_DICA` | 20 | InterDisplay-Regular (400) | 258 / 818 | 2 |
| `TXT_PA_KBD` | 18 | InterDisplay-SemiBold (600) | 259 / 819 | 1 |
| `TXT_PA_TIT` | 64 | InterDisplay-SemiBold (600) | 260 / 820 | 3 |
| `TXT_PA_FSIN` | 28 | InterDisplay-Regular (400) | 261 / 821 | 1 |
| `TXT_PA_RAZF` | 21 | InterDisplay-SemiBold (600) | 262 / 822 | 3 |
| `TXT_PA_TRILHA` | 24 | InterDisplay-Regular (400) | 263 / 823 | 5 |
| `TXT_PA_PAR` | 20 | InterDisplay-SemiBold (600) | 264 / 824 | 3 |
| `TXT_PA_FIO` | 34 | InterDisplay-SemiBold (600) | 265 / 825 | 1 |
| `TXT_PA_ESC` | 24 | InterDisplay-SemiBold (600) | 266 / 826 | 2 |
| `TXT_PA_CAP` | 22 | InterDisplay-SemiBold (600) | 267 / 827 | 8 |
| `TXT_PA_RUN` | 18 | InterDisplay-Regular (400) | 268 / 828 | 1 |
| `TXT_PA_NOVO` | 17 | InterDisplay-SemiBold (600) | 269 / 829 | 4 |
| `TXT_PA_GEN` | 27 | InterDisplay-SemiBold (600) | 270 / 830 | 5 |
| `TXT_PA_LIM` | 19 | InterDisplay-Regular (400) | 271 / 831 | 1 |
| `TXT_LUZ_BTN` | 25 | InterDisplay-Bold (700) | 272 / 832 | 1 |
| `TXT_CB_22R` | 22 | Inter-Regular (400) | 278 / 835 | 14 |
| `TXT_CB_22M` | 22 | Inter-Medium (500) | 279 / 836 | 64 |
| `TXT_CB_22B` | 22 | Inter-SemiBold (600) | 280 / 837 | 84 |
| `TXT_CB_22X` | 22 | Inter-Bold (700) | 281 / 838 | 3 |
| `TXT_CB_24M` | 24 | Inter-Medium (500) | 282 / 839 | 46 |
| `TXT_CB_24B` | 24 | Inter-SemiBold (600) | 283 / 840 | 48 |
| `TXT_CB_24R` | 24 | Inter-Regular (400) | 284 / 841 | 14 |
| `TXT_CB_28R` | 28 | InterDisplay-Light (300) | 285 / 842 | 0 |
| `TXT_CB_32L` | 32 | InterDisplay-Light (300) | 286 / 843 | 1 |
| `TXT_CB_32B` | 32 | Inter-Bold (700) | 287 / 844 | 20 |
| `TXT_CB_48B` | 48 | InterDisplay-Bold (700) | 288 / 845 | 0 |
| `TXT_CB_52B` | 52 | InterDisplay-Bold (700) | 289 / 846 | 21 |
| `TXT_CB_52M` | 52 | InterDisplay-Medium (500) | 290 / 847 | 1 |
| `TXT_CB_52S` | 52 | Newsreader-Medium (500) | 291 / 848 | 2 |
| `TXT_CB_64B` | 64 | InterDisplay-Bold (700) | 292 / 849 | 5 |
| `TXT_CB_64M` | 64 | InterDisplay-Medium (500) | 293 / 850 | 1 |
| `TXT_CB_64S` | 64 | Newsreader-Medium (500) | 294 / 851 | 2 |
| `TXT_CB_112B` | 112 | InterDisplay-Bold (700) | 295 / 852 | 8 |
| `TXT_CB_112F` | 112 | Montserrat-ExtraLight-Relogio (200) | 296 / 853 | 0 |
| `TXT_CB_24S` | 24 | Inter-SemiBold (600) | 297 / 854 | 4 |
| `TXT_CB_24X` | 24 | Inter-Bold (700) | 298 / 855 | 9 |
| `TXT_CB_32S` | 32 | Inter-SemiBold (600) | 299 / 856 | 1 |
| `TXT_CB_18S` | 18 | Inter-SemiBold (600) | 300 / 857 | 32 |
| `TXT_CB_14B` | 14 | Inter-Bold (700) | 301 / 858 | 2 |
| `TXT_CB_24L` | 24 | InterDisplay-Light (300) | 302 / 859 | 0 |
| `TXT_CB_28B` | 28 | Inter-SemiBold (600) | 303 / 860 | 10 |
| `TXT_CB_40S` | 40 | Newsreader-Medium (500) | 304 / 861 | 2 |
| `TXT_CB_40M` | 40 | Inter-Medium (500) | 305 / 862 | 3 |
| `TXT_CB_28M` | 28 | Inter-Medium (500) | 306 / 863 | 0 |
| `TXT_CB_200B` | 200 | InterDisplay-Bold (700) | 307 / 864 | 2 |
| `TXT_CB_26R` | 26 | Inter-Regular (400) | 308 / 865 | 2 |
| `TXT_CB_19M` | 19 | Inter-Medium (500) | 309 / 866 | 79 |
| `TXT_CB_40B` | 40 | Inter-Bold (700) | 310 / 867 | 11 |
| `TXT_CB_60B` | 60 | InterDisplay-Bold (700) | 311 / 868 | 1 |
| `TXT_CB_26B` | 26 | Inter-SemiBold (600) | 312 / 869 | 8 |
| `TXT_CB_28T` | 28 | Inter-Regular (400) | 313 / 870 | 4 |
| `TXT_CB_96B` | 96 | InterDisplay-Bold (700) | 314 / 871 | 3 |
| `TXT_CB_84B` | 84 | InterDisplay-Bold (700) | 315 / 872 | 1 |
| `TXT_CB_44B` | 44 | Inter-Bold (700) | 316 / 873 | 4 |
| `TXT_CB_38B` | 38 | Inter-Bold (700) | 317 / 874 | 4 |
| `TXT_CB_30T` | 30 | Inter-Regular (400) | 318 / 875 | 1 |
| `TXT_CB_26M` | 26 | Inter-Medium (500) | 319 / 876 | 2 |
| `TXT_CB_21B` | 21 | Inter-SemiBold (600) | 320 / 877 | 2 |
| `TXT_CB_20B` | 20 | Inter-SemiBold (600) | 321 / 878 | 18 |
| `TXT_CB_20M` | 20 | Inter-Medium (500) | 322 / 879 | 17 |
| `TXT_VOD_60B` | 60 | Inter-Bold (700) | 330 / 880 | 6 |
| `TXT_VOD_58B` | 58 | Inter-Bold (700) | 331 / 881 | 1 |
| `TXT_VOD_28B` | 28 | Inter-Bold (700) | 332 / 882 | 55 |
| `TXT_VOD_26B` | 26 | Inter-Bold (700) | 333 / 883 | 39 |
| `TXT_VOD_22B` | 22 | Inter-Bold (700) | 334 / 884 | 80 |
| `TXT_VOD_22S` | 22 | Inter-SemiBold (600) | 335 / 885 | 25 |
| `TXT_VOD_22M` | 22 | Inter-Medium (500) | 336 / 886 | 167 |
| `TXT_VOD_21R` | 21 | Inter-Regular (400) | 337 / 887 | 64 |
| `TXT_VOD_20R` | 20 | Inter-Regular (400) | 338 / 888 | 1 |
| `TXT_VOD_19S` | 19 | Inter-SemiBold (600) | 339 / 889 | 2 |
| `TXT_VOD_19M` | 19 | Inter-Medium (500) | 340 / 890 | 0 |
| `TXT_VOD_18B` | 18 | Inter-Bold (700) | 341 / 891 | 24 |
| `TXT_VOD_18S` | 18 | Inter-SemiBold (600) | 342 / 892 | 6 |
| `TXT_VOD_18M` | 18 | Inter-Medium (500) | 343 / 893 | 43 |
| `TXT_VOD_17M` | 17 | Inter-Medium (500) | 344 / 894 | 2 |
| `TXT_VOD_16B` | 16 | Inter-Bold (700) | 345 / 895 | 6 |
| `TXT_VOD_16S` | 16 | Inter-SemiBold (600) | 346 / 896 | 24 |
| `TXT_VOD_16M` | 16 | Inter-Medium (500) | 347 / 897 | 128 |
| `TXT_VOD_16R` | 16 | Inter-Regular (400) | 348 / 898 | 1 |
| `TXT_VOD_15S` | 15 | Inter-SemiBold (600) | 349 / 899 | 3 |
| `TXT_VOD_15M` | 15 | Inter-Medium (500) | 350 / 900 | 4 |
| `TXT_VOD_14B` | 14 | Inter-Bold (700) | 351 / 901 | 5 |
| `TXT_VOD_14S` | 14 | Inter-SemiBold (600) | 352 / 902 | 20 |
| `TXT_VOD_14M` | 14 | Inter-Medium (500) | 353 / 903 | 18 |
| `TXT_VOD_13B` | 13 | Inter-Bold (700) | 354 / 904 | 3 |
| `TXT_VOD_13M` | 13 | Inter-Medium (500) | 355 / 905 | 8 |
| `TXT_VOD_12B` | 12 | Inter-Bold (700) | 356 / 906 | 0 |
| `TXT_VOD_24B` | 24 | Inter-Bold (700) | 357 / 907 | 8 |
| `TXT_VOD_32B` | 32 | Inter-Bold (700) | 358 / 908 | 13 |
| `TXT_VOD_20S` | 20 | Inter-SemiBold (600) | 359 / 909 | 15 |
| `TXT_VOD_20M` | 20 | Inter-Medium (500) | 360 / 910 | 45 |
| `TXT_VOD_21M` | 21 | Inter-Medium (500) | 361 / 911 | 33 |
| `TXT_VOD_15B` | 15 | Inter-Bold (700) | 362 / 912 | 3 |
| `TXT_VOD_18R` | 18 | Inter-Regular (400) | 363 / 913 | 0 |
| `TXT_VOD_21S` | 21 | Inter-SemiBold (600) | 364 / 914 | 15 |
| `TXT_VOD_21B` | 21 | Inter-Bold (700) | 365 / 915 | 5 |
| `TXT_VOD_22R` | 22 | Inter-Regular (400) | 366 / 916 | 7 |
| `TXT_VOD_40B` | 40 | Inter-Bold (700) | 367 / 917 | 55 |
| `TXT_VOD_52B` | 52 | Inter-Bold (700) | 368 / 918 | 22 |
| `TXT_VOD_68B` | 68 | Inter-Bold (700) | 371 / 919 | 9 |
| `TXT_VOD_57B` | 57 | Inter-Bold (700) | 372 / 920 | 1 |
| `TXT_VOD_50B` | 50 | Inter-Bold (700) | 373 / 921 | 2 |
| `TXT_VOD_46B` | 46 | Inter-Bold (700) | 374 / 922 | 5 |
| `TXT_VOD_44B` | 44 | Inter-Bold (700) | 375 / 923 | 2 |
| `TXT_VOD_42B` | 42 | Inter-Bold (700) | 376 / 924 | 1 |
| `TXT_VOD_31B` | 31 | Inter-Bold (700) | 377 / 925 | 4 |
| `TXT_VOD_23S` | 23 | Inter-SemiBold (600) | 378 / 926 | 3 |
| `TXT_VOD_66S` | 66 | Inter-SemiBold (600) | 382 / 927 | 0 |
| `TXT_VOD_32S` | 32 | Inter-SemiBold (600) | 383 / 928 | 1 |
| `TXT_VOD_32M` | 32 | Inter-Medium (500) | 384 / 929 | 5 |
| `TXT_VOD_30S` | 30 | Inter-SemiBold (600) | 385 / 930 | 8 |
| `TXT_VOD_30M` | 30 | Inter-Medium (500) | 386 / 931 | 5 |
| `TXT_VOD_26S` | 26 | Inter-SemiBold (600) | 387 / 932 | 16 |
| `TXT_VOD_26M` | 26 | Inter-Medium (500) | 388 / 933 | 41 |
| `TXT_VOD_25S` | 25 | Inter-SemiBold (600) | 389 / 934 | 1 |
| `TXT_VOD_25M` | 25 | Inter-Medium (500) | 390 / 935 | 5 |
| `TXT_VOD_23M` | 23 | Inter-Medium (500) | 391 / 936 | 11 |
| `TXT_VOD_17B` | 17 | Inter-Bold (700) | 392 / 937 | 3 |
| `TXT_VOD_88B` | 88 | Inter-Bold (700) | 393 / 938 | 9 |
| `TXT_VOD_28M` | 28 | Inter-Medium (500) | 394 / 939 | 7 |
| `TXT_VOD_24S` | 24 | Inter-SemiBold (600) | 395 / 940 | 2 |
| `TXT_VOD_28S` | 28 | Inter-SemiBold (600) | 398 / 941 | 5 |
| `TXT_VOD_56B` | 56 | Inter-Bold (700) | 399 / 942 | 3 |
| `TXT_VOD_48B` | 48 | Inter-Bold (700) | 399 / 943 | 3 |
| `TXT_VOD_36B` | 36 | Inter-Bold (700) | 399 / 944 | 3 |
| `TXT_VOD_34B` | 34 | Inter-Bold (700) | 399 / 945 | 8 |
| `TXT_VOD_30B` | 30 | Inter-Bold (700) | 399 / 946 | 7 |
| `TXT_VOD_28R` | 28 | Inter-Regular (400) | 400 / 947 | 3 |
| `TXT_VOD_26R` | 26 | Inter-Regular (400) | 400 / 948 | 10 |
| `TXT_VOD_19B` | 19 | Inter-Bold (700) | 402 / 949 | 0 |
| `TXT_VOD_20B` | 20 | Inter-Bold (700) | 403 / 950 | 1 |
| `TXT_VOD_34S` | 34 | Inter-SemiBold (600) | 404 / 951 | 0 |
| `TXT_VOD_66B` | 66 | Inter-Bold (700) | 405 / 952 | 0 |
| `TXT_VOD_17S` | 17 | Inter-SemiBold (600) | 406 / 953 | 0 |
| `TXT_SENSE_40` | 40 | InterDisplay-SemiBold (600) | 408 / 954 | 8 |
| `TXT_SENSE_42` | 42 | InterDisplay-SemiBold (600) | 409 / 955 | 2 |
| `TXT_SENSE_48` | 48 | InterDisplay-SemiBold (600) | 410 / 956 | 8 |
| `TXT_SENSE_56` | 56 | InterDisplay-SemiBold (600) | 411 / 957 | 9 |
| `TXT_SENSE_28` | 28 | InterDisplay-SemiBold (600) | 412 / 958 | 4 |
| `TXT_SENSE_26` | 26 | InterDisplay-SemiBold (600) | 413 / 959 | 3 |
| `TXT_SENSE_26M` | 26 | InterDisplay-Medium (500) | 414 / 960 | 2 |
| `TXT_SENSE_17M` | 17 | InterDisplay-Medium (500) | 415 / 961 | 5 |
| `TXT_SENSE_24` | 24 | InterDisplay-SemiBold (600) | 416 / 962 | 4 |
| `TXT_VOD_51S` | 51 | Inter-SemiBold (600) | 419 / 963 | 0 |
| `TXT_VOD_46S` | 46 | Inter-SemiBold (600) | 420 / 964 | 0 |
| `TXT_VOD_42S` | 42 | Inter-SemiBold (600) | 421 / 965 | 6 |
| `TXT_VOD_40S` | 40 | Inter-SemiBold (600) | 422 / 966 | 0 |
| `TXT_VOD_38S` | 38 | Inter-SemiBold (600) | 423 / 967 | 0 |
| `TXT_VOD_27S` | 27 | Inter-SemiBold (600) | 424 / 968 | 0 |
| `TXT_VOD_38B` | 38 | Inter-Bold (700) | 425 / 969 | 21 |
| `TXT_VOD_36S` | 36 | Inter-SemiBold (600) | 427 / 970 | 0 |
| `TXT_VOD_19R` | 19 | Inter-Regular (400) | 428 / 971 | 0 |
| `TXT_VOD_27B` | 27 | Inter-Bold (700) | 429 / 972 | 0 |
| `TXT_VOD_25B` | 25 | Inter-Bold (700) | 430 / 973 | 0 |
| `TXT_VOD_24R` | 24 | Inter-Regular (400) | 431 / 974 | 0 |
| `TXT_VOD_24M` | 24 | Inter-Medium (500) | 431 / 975 | 1 |
| `TXT_VOD_200B` | 200 | Inter-Bold (700) | 432 / 976 | 1 |
| `TXT_VOD_29B` | 29 | Inter-Bold (700) | 433 / 977 | 4 |
| `TXT_VOD_112S` | 112 | Inter-SemiBold (600) | 434 / 978 | 2 |
| `TXT_VOD_104B` | 104 | Inter-Bold (700) | 435 / 979 | 0 |
| `TXT_VOD_44S` | 44 | Inter-SemiBold (600) | 436 / 980 | 0 |
| `TXT_VOD_29S` | 29 | Inter-SemiBold (600) | 437 / 981 | 0 |

## 4. Distribuição real de tamanhos

Somatório por corpo-base (soma dos usos dos estilos daquele corpo). «Estilos» = quantos `TxtEstilo` têm esse corpo.

| px | estilos | usos | | px | estilos | usos | | px | estilos | usos |
|---|---|---|---|---|---|---|---|---|---|---|
| 9 | 2 | 2 | 12 | 1 | 0 | 13 | 4 | 30 |
| 14 | 10 | 129 | 15 | 8 | 236 | 16 | 15 | 609 |
| 17 | 9 | 154 | 18 | 19 | 426 | 19 | 18 | 426 |
| 20 | 17 | 454 | 21 | 16 | 731 | 22 | 32 | 1537 |
| 23 | 10 | 243 | 24 | 23 | 468 | 25 | 17 | 291 |
| 26 | 21 | 367 | 27 | 6 | 8 | 28 | 25 | 381 |
| 29 | 8 | 71 | 30 | 7 | 68 | 31 | 3 | 5 |
| 32 | 14 | 73 | 33 | 6 | 49 | 34 | 9 | 27 |
| 35 | 2 | 14 | 36 | 7 | 42 | 38 | 4 | 92 |
| 39 | 1 | 1 | 40 | 9 | 207 | 41 | 1 | 2 |
| 42 | 4 | 14 | 44 | 8 | 21 | 46 | 3 | 5 |
| 48 | 6 | 89 | 50 | 2 | 2 | 51 | 2 | 21 |
| 52 | 7 | 74 | 53 | 1 | 1 | 54 | 1 | 18 |
| 56 | 5 | 81 | 57 | 1 | 1 | 58 | 3 | 17 |
| 60 | 3 | 9 | 64 | 6 | 24 | 66 | 2 | 0 |
| 68 | 2 | 9 | 72 | 1 | 1 | 76 | 2 | 18 |
| 80 | 2 | 2 | 84 | 3 | 2 | 88 | 4 | 22 |
| 92 | 1 | 0 | 96 | 2 | 3 | 100 | 1 | 0 |
| 104 | 2 | 0 | 108 | 1 | 0 | 110 | 2 | 13 |
| 112 | 4 | 10 | 116 | 1 | 0 | 120 | 1 | 5 |
| 124 | 1 | 0 | 172 | 1 | 8 | 200 | 2 | 3 |
| 230 | 1 | 1 | 260 | 1 | 4 |  | | |

Tamanhos efetivos podem diferir do base: `corpoAtual` aplica o degrau de texto (`txt_degrau_definir`, `uisizing.h`) fora das legendas e `ui_size_text` (piso 18 px quando `corpo×escala<18` em camada ampliada, `uisizing.h:59-61`, `text.c:1112-1121`). Ajustes desktop elevam `TXT_HERO_META/CW_META/DET_META2/CALLOUT` a ≥22,5 (`text.c:1116-1119`, só com `NV_DESKTOP_UI`).

### 4a. Corpos abaixo de 18 px

| px | estilos (usos) | arquivos que mais usam (nº de ocorrências) |
|---|---|---|
| 9 | `TXT_AJ_MINI9` (1), `TXT_AJ_MINI9B` (1) | `ajustes_ux_previa.inc` 2 |
| 12 | `TXT_VOD_12B` (0) | — |
| 13 | `TXT_AJ_MINI12` (17), `TXT_MONO13` (2), `TXT_VOD_13B` (3), `TXT_VOD_13M` (8) | `ajustes_ux_previa.inc` 9, `estreia21_ui_previa.inc` 4, `ajustes_ux_guia.inc` 3, `guiapecas.c` 3, `ajustes_ux_fileiras.inc` 2, `ajustes_pecas.inc` 2, `desempenho.c` 1, `diagnostico_ilha.inc` 1 |
| 14 | `TXT_AJ_CAPS13` (36), `TXT_AJ_MINI13` (6), `TXT_G14B` (7), `TXT_MONO14` (2), `TXT_MONO14B` (1), `TXT_PAPEL_MIN` (32), `TXT_CB_14B` (2), `TXT_VOD_14B` (5), `TXT_VOD_14S` (20), `TXT_VOD_14M` (18) | `guiapecas.c` 24, `novidades20.c` 11, `salaui.c` 11, `ajustes_ux_fileiras.inc` 8, `dicascontrole.c` 7, `estreia21_ui_previa.inc` 7, `ajustes_ux_previa.inc` 6, `novidades180.c` 6 |
| 15 | `TXT_MINI` (129), `TXT_ILHA_HORA` (50), `TXT_AJ_KBD` (24), `TXT_AJ_MINI14` (16), `TXT_MONO15` (7), `TXT_VOD_15S` (3), `TXT_VOD_15M` (4), `TXT_VOD_15B` (3) | `biblioteca.c` 21, `central.c` 13, `home.c` 12, `novidades180.c` 11, `novidades11.c` 11, `diagnostico_ilha.inc` 10, `ajustes_ux_guia.inc` 10, `ajustes_ux_previa.inc` 9 |
| 16 | `TXT_ILHA_NUM` (19), `TXT_ILHA_APOIO` (93), `TXT_G16B` (29), `TXT_MONO16` (4), `TXT_MUS_KICK` (2), `TXT_MUS_16` (5), `TXT_PAPEL_CAPTION` (197), `TXT_PAPEL_CAPTION_STRONG` (53), `TXT_M6_CAP_FORTE` (24), `TXT_M6_CAP` (20), `TXT_PAPEL_T16B` (4), `TXT_VOD_16B` (6), `TXT_VOD_16S` (24), `TXT_VOD_16M` (128), `TXT_VOD_16R` (1) | `registro_ilha.inc` 37, `biblioteca.c` 31, `guiapecas.c` 20, `homem6.c` 19, `resolver.c` 18, `streams.c` 17, `ajustes_folha.inc` 17, `dicascontrole.c` 16 |
| 17 | `TXT_ILHA_GENERO` (100), `TXT_AJ_16B` (34), `TXT_ILHA_HORA_L` (2), `TXT_MUS_17` (4), `TXT_PA_NOVO` (4), `TXT_VOD_17M` (2), `TXT_VOD_17B` (3), `TXT_VOD_17S` (0), `TXT_SENSE_17M` (5) | `ajustes_r2_equip.inc` 13, `novidades180.c` 12, `busca.c` 11, `diagnostico_ilha.inc` 10, `ajustes_ux_guia.inc` 9, `ajustes_ux_ilha.inc` 8, `faixas.c` 7, `ajustes_ux_fileiras.inc` 7 |

### 4b. Corpos abaixo de 14 px (destaque)

| px | estilo | usos | onde |
|---|---|---|---|
| 9 | `TXT_AJ_MINI9` (InterDisplay-Regular) | 1 | `ajustes_ux_previa.inc` 1 |
| 9 | `TXT_AJ_MINI9B` (InterDisplay-Bold) | 1 | `ajustes_ux_previa.inc` 1 |
| 12 | `TXT_VOD_12B` (Inter-Bold) | 0 | — |
| 13 | `TXT_AJ_MINI12` (InterDisplay-Bold) | 17 | `ajustes_ux_previa.inc` 9, `desempenho.c` 1, `ajustes_ux_fileiras.inc` 2, `diagnostico_ilha.inc` 1, `ajustes_ux_ilha.inc` 1, `ajustes_ux_guia.inc` 3 |
| 13 | `TXT_MONO13` (JetBrainsMonoNL-Regular) | 2 | `registro_envio.inc` 1, `registro_ilha.inc` 1 |
| 13 | `TXT_VOD_13B` (Inter-Bold) | 3 | `estreia21_ui_previa.inc` 2, `ajustes_pecas.inc` 1 |
| 13 | `TXT_VOD_13M` (Inter-Medium) | 8 | `estreia21_ui_previa.inc` 2, `ajustes.c` 1, `guiapecas.c` 3, `tecladocel.c` 1, `ajustes_pecas.inc` 1 |

Os únicos corpos de 9 e 12 px: `TXT_AJ_MINI9`/`TXT_AJ_MINI9B` (miniatura da home nos Ajustes, `text.h:93`) e `TXT_VOD_12B` (0 usos por nome). Os estilos de 13 px **não** se chamam 13: `TXT_AJ_MINI12` é 13 px (ver divergência 13).

## 5. Pesos efetivamente usados e cobertura dos arquivos

| Classe | arquivo | peso nominal | estilos | usos |
|---|---|---|---|---|
| `PESO_R` | InterDisplay-Regular | 400 | 100 | 2222 |
| `PESO_M` | InterDisplay-Medium | 500 | 44 | 1363 |
| `PESO_B` | InterDisplay-Bold | 700 | 101 | 2016 |
| `PESO_SEMI` | InterDisplay-SemiBold | 600 | 31 | 310 |
| `PESO_LEVE` | InterDisplay-Light | 300 | 3 | 1 |
| `PESO_TXT_R` | Inter-Regular | 400 | 14 | 121 |
| `PESO_TXT_M` | Inter-Medium | 500 | 24 | 734 |
| `PESO_TXT_S` | Inter-SemiBold | 600 | 37 | 361 |
| `PESO_TXT_B` | Inter-Bold | 700 | 46 | 465 |
| `PESO_MONO_R` | JetBrainsMonoNL-Regular | 400 | 6 | 18 |
| `PESO_MONO_B` | JetBrainsMonoNL-SemiBold | 600 | 2 | 3 |
| `PESO_FINO` | Montserrat-ExtraLight-Relogio | 200 | 2 | 1 |
| `PESO_SERIFA` | Newsreader-Medium | 500 | 3 | 6 |

Pesos pedidos × o que sai:

| Pedido | O que existe | Resultado | Citação |
|---|---|---|---|
| 600 pelo caminho `PESO_UI(600)` ou `PESO_TXT_S` | `InterDisplay-SemiBold`, `Inter-SemiBold` | arquivo real 600 (Inter); em outra família sem extra → Bold (JetBrains Sans tem o seu SemiBold) | `text.c:568`, `text.c:554-561`, `text.c:2113,2117,2133` |
| 600 / 800 escritos direto como `PESO_BOLD` (estilos antigos, regra óptica) | só Bold 700 | arquivo Bold 700 (sem síntese) | `text.c:506-526`, `text.c:569` |
| 800 (`NV_TXT_STAT_WEIGHT`, `TXT_ILHA_SECAO`, `TXT_V2_NUM`, `TXT_LOG_N44`…) | não há arquivo 800 | Bold 700 | `text.c:569`, `nv_tokens.h:47` |
| 300 (`TXT_CB_24L`) / `TXT_CB_28R`,`TXT_CB_32L` | `InterDisplay-Light` | `PESO_LEVE` = Light 300 (ver divergência) | `text.c:2114`, `text.c:842` |
| 100/200 (`TXT_CB_112F`, `TXT_DESC_HORA`) | só `Montserrat-ExtraLight-Relogio` (dígitos e «:») | `PESO_FINO` = ExtraLight 200; sem o arquivo cai no Regular da família | `text.c:2136`, `text.c:1920` |
| Negrito sintético | só LG/Droid; legenda ASS usa `TXT_ENF_NEGRITO` sintético; itálico sempre sintético | — | `text.c:1996`, `text.h` (`TXT_ENF_*`), `text.h` nota «Negrito e italico aqui sao SINTETICOS» |
| Famílias Montserrat/Roboto/Atkinson | 3 arquivos (400/500/700) | 600→700; 300→400 | `text.c:2119-2127`, `text.c:554-561` |

Fontes de texto da Inter (`Inter-*.ttf`) só abrem para estilos com classe `PESO_TXT_*` (46+24+37+14 = 121 estilos) e **somente se a família da interface for Inter**; com outra família vale `pesoBase` (`text.c:1927-1931`).

## 6. Tinta (cor do texto)

| Tinta | Valor | Definido em | Usos em linhas com `txt_`/`TXT_` |
|---|---|---|---|
| Primária `NV_C_GLASS_FG` (`$glass-fg`) | 0xF3F2EFFF = rgb(243,242,239) | `nv_tokens.h:467` | 965 linhas (6 715 ocorrências no src total, incluindo ícones e preenchimentos) |
| Secundária `NV_C_GLASS_FG_88` | 0xF3F2EFE0 (alfa 88%) | `nv_tokens.h:480` | 267 |
| `NV_C_GLASS_FG_66` | 0xF3F2EFA8 (66%) | `nv_tokens.h:478` | 317 |
| `NV_C_GLASS_FG_62` | 0xF3F2EF9E | `nv_tokens.h:477` | 98 |
| `NV_C_GLASS_FG_55` | 0xF3F2EF8C | `nv_tokens.h:475` | 46 |
| `NV_C_GLASS_FG_45` | 0xF3F2EF73 | `nv_tokens.h:473` | 14 |
| Mudo `NV_C_GLASS_MUT` (`$glass-mut`) | 0xA3A19CFF | `nv_tokens.h:486` | 39 |
| Outras alfas de `glass-fg` | `_2` E0, `_3` A8, `_32` 52, `_38` 61, `_4` 9E, `_5`/`_55` 8C, `_6` 73, `_7` 61 | `nv_tokens.h:468-479` | ver nota |
| Tinta sobre foco claro (`pn_tinta_foco`) | `ajustes_foco_branco() ? NV_C_GLASS_BG (0x0B0C0E) : NV_C_GLASS_FG` | `padrao_nuvio.h:130`, `nv_tokens.h:463` | — |
| Apoio sobre foco (`pn_tinta2_foco`) | `ajustes_foco_branco() ? NV_C_PN_TINTA_2 (0x0B0C0EB8) : NV_C_GLASS_FG_88` | `padrao_nuvio.h:131`, `nv_tokens.h:757` | — |
| Tinta sobre o acento (`movfoco_tinta(f, repouso)`) | de rgb(243,242,239) para `movfoco_acento()->tinta`, curva `anim_suave(f*1.4-0.2)` | `movfoco.h:164-168` | 1 chamada direta em `home.c:8227` + outros |
| Tinta dos Ajustes (`ajustes_tinta_foco`) | 255 ou 18 (claro/escuro conforme acento); com `ajustes_player_foco` 255 ou 11 | `ajustes.c:5297` | `AJ_TEXTO_SOLIDO` `ajustes.c:294` |

Transição sem re-rasterizar: toda linha é rasterizada **em branco** (`if (tinta) r=g=b=255`, `text.c:3542`) e a cor entra no desenho: `corDaLinha` multiplica por `corR/255…` (`text.c:3463-3469`), `txt_desenhar_tom(l,x,y,cr,cg,cb,alpha)` multiplica só o RGB e preserva o alfa (`text.h`, `text.c:4262-4273`), e `tintaNaArea` troca a tinta clara por escura quando a linha está sobre a placa clara do foco (`gfx_tinta_sobre_claro`: cinzas/claro viram rgb(0.043,0.047,0.055), `gfx.h:823-838`; `text.c:4276-4280`). O cache de linhas não leva a cor na chave; comentário em `ajustes_ux_desenho.inc:215-217`: «A opacidade vai no DESENHO… uma textura por opacidade encheria o cache de linhas». Brilho global do texto claro: `txt_brilho(k)` multiplica só tinta com máximo RGB > 0,45 (`text.c:3461-3469`). 198 chamadas de `txt_desenhar_tom`. `pn_tinta(repouso,f)` mistura repouso→foco com `pn_luz(f)` (smoothstep entre f=.30 e .70, `padrao_nuvio.h:134-135`). Troca de **peso** no foco (não só de cor): `texto_peso` em `textopeso.h`.

## 7. Corte e quebra

| Helper | Regra | Citação |
|---|---|---|
| `txt_linha_corta(estilo,s,r,g,b,a,maxW)` | mede sem rasterizar; se cabe devolve a linha; senão remove **palavra a palavra** do fim (`corte` = último espaço), acrescenta «…» U+2026 (`\xe2\x80\xa6`) e testa de novo; sobrando uma palavra só, corta por caractere recuando para borda UTF-8; no limite devolve só «…». Memoriza o ponto de corte (`ctMem`). | `text.c:4376-4435` |
| `_bruta`, `_familia`, `_enfase` | variantes: sem `i18n`, família explícita, negrito/itálico sintético | `text.c:4436-4452` |
| `txt_bloco` | quebra por palavra em `larg`; `\n` é quebra dura; `maxLinhas<=0` = sem limite; **sem reticências** ao atingir `maxLinhas` (para e devolve a altura) | `text.c:4580-4676`, `text.h` (comentário de `txt_bloco`) |
| `txt_bloco_corta`, `_corta_bruto`, `_centro_bruto` | igual, mas com `reticencias=1`: ao estourar `maxLinhas`, a última linha vai com «…»; palavra maior que a coluna também é cortada com «…» | `text.c:4688-4716`, `text.h` |
| `txt_bloco_dir` | alinhado à direita (cada linha termina em `xDir`) | `text.c:4718` |
| `txt_cabe_bruta(estilo,s,…,maxW,kMin,alpha)` | encolhe a linha (escala k=maxW/w) até `kMin` do corpo; abaixo disso corta com «…» | `text.c:4281-4313` (pedido do dono 17/12/2026) |
| `txt_token_tam` | unidade de quebra: palavra ou 1 caractere CJK | `text.h` |
| Separador «·» sozinho no início da linha nova é descartado | | `text.c:4625-4628` |
| `maxLinhas` observados | passado pelo chamador; 3 linhas em `txt_addon_previa` | `text.h` |

## 8. Impacto de tradução (largura medida → layout)

`txt_largura(estilo,s)` aplica `i18n(s)` e mede com a família da interface sem rasterizar nem gastar orçamento (`text.c:4118-4120`, `text.h`). 419 chamadas; padrão «largura do rótulo + padding fixo»:

| Componente | Fórmula | Citação |
|---|---|---|
| Botão/pílula padrão e fino | `txt_largura(pn_rotulo(fino),rot) + (fino ? (ico?61:36) : (ico?80:52))` (+ `7|9 + txt_largura(TXT_CB_19M,num)` com contador) | `padrao_nuvio.h:247-250` |
| Texto dentro da pílula | `txt_linha_corta_bruta(rotulo, r.w − pe − ic − pd − nw + 2)` — o rótulo é cortado com «…» se a pílula for menor | `padrao_nuvio.h:261` |
| Segmentado dos Ajustes | `Σ txt_largura(TXT_AJ_SEG, i18n(rot)) + 40 (+4 entre itens)` | `ajustes_ux_desenho.inc:1056` |
| Segmentado V2 | `txt_largura(TXT_V2_SEG,…) + 44 (+4)` / `+48` | `ajustes_ux_desenho.inc:1301,1317-1320` |
| Tecla de dica | `txt_largura(TXT_AJ_KBD,i18n(k)) + 18` | `ajustes_ux_desenho.inc:1679`, `novidades180.c:768` |
| Botão «Abrir Ajustes» | `txt_largura(TXT_V2_LN_B,t) + 72` | `streams_tv.inc:222` |
| Valor da linha | `14+22+10+txt_largura(AJ_TEXTO(TXT_AJ_VALOR),t)+14` | `ajustes_r2.inc:793` |
| Selos | `txt_largura(TXT_MINI,t)+22`; `txt_largura(TXT_CAPTION2,v)+14` | `notasui.c:128,150` |
| Item da Dock | `48+12+txt_largura(e,rot)+6` | `dockpapel.h:43` |
| Lista de opções que cabem | `w + txt_largura(TXT_V2_ROT, …) + 60 + 20 > aj2ListaWRef() − 44 → 0` (recusa) | `ajustes_ux_desenho.inc:517` |

Arquivos com mais chamadas de `txt_largura`: `senseui.c` 27, `juntosplateia.inc` 18, `colecaopag.inc` 18, `ajustes_tri_pagina.inc` 17, `detail_rolagem.inc` 13, `dethero.c` 11, `ajustes_ux_desenho.inc` 11. Como a medida usa a família ativa, trocar a família da interface invalida as texturas e as larguras (`text.h`, `txt_definir_fonte_interface`).

## Divergências encontradas

Somente inconsistências factuais entre comentário/documentação e a tabela efetiva, ou entre pontos do código.

1. **`TXT_CB_28R` e `TXT_CB_32L`: comentário diz Regular 400; a tabela usa Light.** `text.h` (comentários «28/400 … (300 -> Regular)» e «32/400 … (200 -> Regular)») × `text.c:842` e `text.c:843` (`PESO_LEVE` = `InterDisplay-Light` 300, `text.c:2114`).
2. **`TXT_CB_112F`: comentário «112/100»; arquivo é `Montserrat-ExtraLight-Relogio` (200) e só tem dígitos e «:».** `text.h` × `text.c:853`, `text.c:2136`, `text.c:172`.
3. **`TXT_SENSE_TIT`, `TXT_SENSE_HEROI`: comentário 500; tabela 600 SemiBold.** `text.h:243-244` × `text.c:804`/`805` (comentário de `text.c:804` diz «refs: 600»). `TXT_SENSE_GUIA` e `TXT_EX_TIT` têm o mesmo desencontro (`text.h:245-246`).
4. **`TXT_DET_BOTAO` comentário 25/600; tabela 25 Medium 500** — intencional pela regra óptica documentada (`text.c:506-526`, `text.c:604`), mas o par enum×tabela diverge (`text.h:25`). `TXT_DET_META_GEN` idem (comentário 26/600, tabela Medium; `text.h:193`, `text.c:756`).
5. **`TXT_DET_SIN`: comentário 26/400; corpo 28.** `text.h:27` × `layout.h:694` («era 26 (#477)»).
6. **`TXT_LOG_*` e `TXT_NOV_TITULO`: comentário × corpo da tabela.** `TXT_LOG_T34` 34 vs 35 (`text.h:130`), `TXT_LOG_19B` comentário 18 vs 19 (`text.h:132`), `TXT_LOG_18B` 17 vs 18 (`text.h:133`), `TXT_LOG_T31` 30 vs 31 (`text.h:135`), `TXT_NOV_TITULO` 50 vs 51 (`text.h:138`), `TXT_G28R` 26 vs 28 (`text.h:139`).
7. **Blocos `TXT_V2_*` e `TXT_V3_*`: comentários citam o corpo do mockup, a tabela guarda outro** (ex.: `TXT_V2_MENU` «36» vs 33; `TXT_V2_NUM150` «150» vs 172; `TXT_V3_NOME` «33» vs 41; `TXT_V3_INSP` «22» vs 28; `text.h:144-188`). Parte é intencional (comentário `text.h` «corpo = px do mockup / 0,8» no V3 e «+8%» na InterDisplay), mas nenhum comentário por estilo dá o corpo efetivo.
8. **Comentário de `text.c:515-516` afirma «a Inter embarcada não tem SemiBold… (so Regular, Medium e Bold)» e `text.h:71` (`TXT_ILHA_ITEM`) diz «a Inter embarcada nao tem 600»; o próprio `text.c` carrega `InterDisplay-SemiBold.ttf` e `Inter-SemiBold.ttf` (`text.c:2113,2117`) e explica «desde 17/12/2026» (`text.c:542-547`).** Texto antigo permaneceu.
9. **`PESO_MONO_B` aponta para o arquivo SemiBold (600), não Bold** (`text.c:2135`), enquanto o fallback sem arquivo vira Bold 700 (`text.c:1920`: `m == 1 ? PESO_BOLD`).
10. **JetBrains Sans: slot «Medium» (índice 1) é o arquivo SemiBold** (`text.c:2130`); estilos 500 saem em 600 nessa família.
11. **`text.c` comenta «397 estilos»/«3 arquivos» na abertura sob demanda** (`text.c:1969`, `text.c:1999`) enquanto `TXT_NFONTES` = 413 (contagem da tabela `text.c:572-982`).
12. **`txt_papel` com par fora de `PAPEIS` devolve `TXT_PAPEL_BODY` (21/400) em silêncio** (`text.c:1092-1096`); `nv_tokens.h` gera `NV_TXT_STAT_WEIGHT` 800 mas o arquivo é 700 (`nv_tokens.h:47`, `text.c:569`).
13. **O número no nome do estilo não é o corpo em nove estilos dos Ajustes/Registro:** `TXT_AJ_MINI12`=13 (`text.c:668`), `TXT_AJ_MINI13`=14 (`text.c:669`), `TXT_AJ_MINI14`=15 (`text.c:670`), `TXT_AJ_CAPS13`=14 (`text.c:660`), `TXT_AJ_16B`=17 (`text.c:671`), `TXT_AJ_VALOR18`=19 (`text.c:663`), `TXT_AJ_18`=19 (`text.c:674`), `TXT_AJ_TIT28`=29 (`text.c:667`), `TXT_LOG_T34`=35 (`text.c:705`). Causa documentada: «+8%» sobre o mockup abaixo de ~24 px (`text.h:82-89`, comentário do bloco «AJUSTES NO GLASS UI»).
14. **Estilos nunca referenciados pelo nome (fora `TXT_LEG_*`, que usam aritmética):** `TXT_PLR_TITULO`, `TXT_PG_GRAV`, `TXT_PAINEL_TITULO`, `TXT_G21BB`, `TXT_LOG_T31`, `TXT_V2_CHIP`, `TXT_W20_HERO`, `TXT_V3_PILL`, `TXT_V3_SELO`, `TXT_PEN_ROW`, `TXT_PEN_VALUE`, `TXT_M6_NUM`, `TXT_SENSE_HEROI`, `TXT_SENSE_GUIA`, `TXT_CB_28R`, `TXT_CB_48B`, `TXT_CB_112F`, `TXT_CB_24L`, `TXT_CB_28M` (0 ocorrências fora de `text.h`/tabelas; podem ser alcançados por par numérico em `txt_papel`).
