# 04 - Componentes (funções de desenho) do Nuvio

Snapshot: `integracao/2.1` @ `399fe1e0e`, lido em `src/`. Canvas virtual 1920x1080. Toda medida abaixo vem do código com `arquivo:linha` (arquivos em `src/` salvo indicação). Sem opinião, sem proposta.

Convenção de contagem: "linhas" = linhas de `*.c/*.h/*.inc` que contêm o símbolo (inclui a definição e declarações). Não é contagem de execuções.

## Resumo (5 linhas)
1. Há **sete famílias de botão** com o mesmo papel (ação em pílula), cada uma com sua altura, padding, tipografia e material de foco: `pn_*` (56/44), `bt` (56/44), `modal21_botao` (56), `plrui_botao` (60), `tfBotao` (60), `acBotao` (56), `botao_pilula` (72/56); mais `plr_botao_acetinado` (60) no player.
2. O foco tem **quatro materiais** diferentes conforme a família: acetinado na cor da arte (`movfoco_acetinado`), papel branco (`foco_papel`, `pn_foco`), grafite claro do player (`gfx_foco_pintar`) e pílula de acento (`GFX_MAT_FOCO`/`plrui_pilula_foco`).
3. Duas chaves de "Estilo do foco" independentes: `ajustes_foco_branco()` (páginas, Ajustes, folhas de cena) e `ajustes_player_foco` (0/1/2; player, `plrui`, `ftv`, `botoes.c`, `modal21`); `app.c:15292` liga a segunda só com o player visível na TV.
4. Interruptores existem em **7 tamanhos/formas** (64x36, 58x32, 56x32, 52x30...), listas em 5+ famílias (`PN_LINHA1/2`, `r2Linha` 64, `acLinha` 80, `ftv_linha`, `plrui_linha_foco`).
5. `bt`/`cinemab*` é o botão de Detalhes/Cinema B; `pn_*` só é chamado em Perfil/Pessoas/Diário/Cristais/Companion/Trilhas (nada em Home/Detalhes/Biblioteca).

---

## 0. Peças comuns que as famílias compartilham

| Peça | Onde | O que faz (fato) |
|---|---|---|
| `movfoco_acetinado(r, s, f, a)` | `movfoco.h:217` (corpo em 183-216) | Repouso: `movfoco_fio` 1 px, 4 faixas, força 0.17*(1-f). Foco: duas sombras (0,16,36 @0.55 e 0,2,5 @0.40), degradê vertical `cima→baixo` do `acetinado` da cor de destaque, fio 0.26, reflexo que cruza uma vez. |
| `acetinado(r,g,b,clara,viva)` | `acetinado.h:55` | Cor de foco em OKLCH, dois degraus: "viva" (arte): cima L=0.545/baixo 0.49 (amarelo 70-115 graus: 0.89/0.845, tinta 21,22,26); sem "viva": brilho 0.52 (escuro) ou 0.86 (claro). |
| `movfoco_tinta(f, repouso)` | `movfoco.h:164` | Tinta do texto: de (243,242,239) à tinta do acetinado, junto com `f`. |
| `foco_papel(r, raio, a)` | `fluxo00_ui.h:43` | Claro (`ajustes_foco_branco`): degradê `NV_C_TEXT_PRIMARY (FFFFFF)` → `NV_C_AJ_FOCO_CLARO_2 (ECEEF2)`. Discreto: branco 17% numa área 4 px maior de cada lado, raio+4. |
| `foco_tinta()` | `fluxo00_ui.h:41` | `NV_C_AJ_FOCO_TINTA (0B0C0E)` no Claro; `NV_C_TEXT_PRIMARY` no Discreto. |
| `pn_foco(r, raio, a)` | `padrao_nuvio.h:189` | Claro: 2 sombras (0,12,30 `PN_SOMBRA_LARGA`; 0,2,6 `PN_SOMBRA_JUSTA`) + degradê `QR_PAPER (FFFFFF)` → `PN_FOCO_PE (ECEEF2)`, aperta com `pn_toque`, brilho se for pílula. Discreto: branco 17%, +2 px. |
| `gfx_foco_pintar(r,raio,f,a)` | `gfx.c:4813` | Só age com `ajustes_player_foco`. 1 (Claro): sombra 0,12,30 @0.42 + `NV_C_AC_GRAFITE (F3F5F7)`; 2 (Discreto): branco 0.17, 4 px maior. |
| `plrui_foco_claro` | `plrui.c:100` | Sombra 0,12,30 @0.42 + degradê branco 1.0→0.925 (`plrui_superficie`). |
| `gfx_material_tv(r,raio,GFX_MAT_FOCO[_ACENTO])` | `gfx.c:8566-8590` | Sem `focoNoAcento()`: cor sólida `NV_C_GLASS_FG`. Com `ajustes_player_foco`: `gfx_foco_pintar`. Senão: pílula na cor de acento + sombra. |
| Modos globais | `ajustes.c:4513-4514`, `app.c:15292` | `ajustes_foco_estilo()` = CLARO(0)/DISCRETO(1); `ajustes_foco_branco()` = Claro; `ajustes_player_foco = player_visivel() && layout_tv_ativo() ? 1 + ajustes_foco_estilo() : 0`. |
| `ajustes_vidro()` | `ajustes.c:4432` | Escolhe vidro (translúcido) × sólido (`NV_C_SOLID_*`). Todos os drawers abaixo ramificam nisso para o repouso. |
| Tokens de repouso | `nv_tokens.h` | `GLASS_CHIP FFFFFF14`, `GLASS_KEY FFFFFF12`, `GLASS_SEG_ON FFFFFF24`, `SOLID_CHIP 24262C`, `SOLID_KEY 202127`, `SOLID_SEG 1D1E23`, `SOLID_SEG_ON 34363E`, `SOLID_ROW_FOCUS 2B2D34`, `GLASS_FG F3F2EF`, `GLASS_BG 0B0C0E`. |

---

## 1. Botões

### 1.1 Tabela mestre

| Drawer | Assinatura / arquivo:linha | Altura | Largura | Padding / ícone | Texto | Repouso | Foco | Outros estados | Linhas (principais) |
|---|---|---|---|---|---|---|---|---|---|
| `pn_pilula` | `pn_pilula(GfxRect r, rot, ico, num, repouso, aba, sel, f, a)` `padrao_nuvio.h:254` | `r.h`; `<50` = fino. Consts `PN_ACAO_H 56` (:73), `PN_FINO_H 44` (:74) | `pn_pilula_w` (:247): texto + (fino 36/61 c/ ícone; normal 52/80) + número | pe/pd: normal 26/26 (c/ ícone 22), fino 18/18 (c/ ícone 16); ícone 22 (fino 19) + gap 10 (fino 8); nº gap 9 (fino 7) | `TXT_CB_22B` (normal), `TXT_CB_20B` (fino) (:246); número `TXT_CB_19M` | Página: `SENSE_VEU` 0.30 + branco 0.10+0.10*sel; fio 0.17 (`pn_material` :233-238). Dentro de Ilha/folha (`pn_ilha`=1): `pn_placa` (`GLASS_CHIP`/`SOLID_CHIP`, ligado `SEG_ON`) | Página: `movfoco_acetinado` (:238). Ilha/folha: `pn_foco` (branco; Discreto 17%) via `pn_placa`/`pn_material` (:229-231). Pose: sobe `NV_MV_FOCO_LIFT`, afunda `NV_MV_TOQUE_ESC` com `pn_toque` (`pn_pose` :171) | Aba: tinta alfa 0.70+0.30*max(sel,luz) (:259); aba página: branco 0.15*sel. Sem parâmetro de desabilitado | 16 linhas: `travaui.c`, `cristaisui.inc`, `diariofita.inc`, `perfilmes.inc` |
| `pn_botao` | `padrao_nuvio.h:273` | idem | `pn_botao_w` (:251) | idem | idem | wrapper: `pn_pilula(..., NV_C_GLASS_FG, aba=0, ...)` | idem | - | 31 linhas: `companionui.c`, `diarioui.c`(6), `grupoui.c`, `perfil.c`, `pessoas.c`, `trilhas.c`, `travaespera.inc`, `perfilmes.inc` |
| `pn_abre` | `padrao_nuvio.h:280` | 56 ou 44 (`h<50`) | `pn_abre_w` (:276): `h` fechado (disco) → `pn_pilula_w` aberto, por `f` | disco: ícone 25-3k (fino 21-3k); nome abre após `k>0.45` | `TXT_CB_22B/20B` | disco com o mesmo `pn_material` | idem `pn_pilula`; o rótulo aparece com o foco | - | 11 linhas: `trilhas.c`, `jornada.inc`, `cristaisui.inc` |
| `pn_aba` | `padrao_nuvio.h:298` | fino 44 | `pn_aba_w` (:297) | idem fino | idem fino | wrapper `pn_pilula(..., aba=1, sel, ...)` | idem | selecionada = `sel` | 14 linhas: `companionui.c`, `pessoas.c`(4), `diariofita.inc`, `perfilmes.inc`, `cristaisui.inc` |
| `bt` | `float bt(x,y,h,ico,rot,cont,sel,CbTxt*v,f,modo,a)` `detail_troca.inc:275` | `bt_alt` (:222): `h>=50`→`BT_ACAO 56` senão `BT_FINO 44` (:166-167) | `bt_larg` (:223): (c/ ícone 22+22+10; fino 16+19+8; sem ícone 26/18) + texto + 26/18; + contagem `TXT_CB_19M` (9/7 de gap) | ícone 22 (sem rótulo 25); fino 19 (21); x do ícone +22/+16 | `bt_estilo` (:221): `TXT_CB_22B` / `TXT_CB_20B` | `BT_PAGINA`: `SENSE_VEU`-equivalente `FUMO {.02,.024,.03}` 0.30 + branco 0.10+0.10*sel (`bt_fundo`); `BT_ILHA`: branco 0.08+0.12*sel; `BT_ABA`: branco 0.15*sel | `BT_PAGINA`/`BT_ABA`: `movfoco_acetinado`. `BT_ILHA`: sombra 0,8,22 @0.30 + `movfoco_volume_raio` (0.975,0.98,0.985 → branco). Pose `bt_pose`: sobe `MOVF_SOBE_PX`, chega 9 px do lado da seta (`MOVF_LADO_PX`) | Tinta de aba em repouso 0.70+0.30*sel (:263). `BT_LARGA`=linha de lista (cresce 2% da largura) | 36 linhas: `cinemab.inc`(20), `filmocb.inc`(5), `cinemablista.inc`(3), `dethero.c`(2), `corrida_telas.inc`(2), `corrida_falta.inc`, `corrida.inc` |
| `btSeta` | `detail_troca.inc:304` ("Próxima ›", largura em :303) | `BT_ACAO` 56 | `btSetaW`: 26 + texto `TXT_CB_22B` + 8 + 22 + 18 | chevron `aj_chevron-right` 22 | `TXT_CB_22B` | `bt_fundo(BT_PAGINA)` | idem `bt` | - | 3 linhas (`cinemab.inc`) |
| `fcBot` / `fcFino` / `fcPaBotao` | `filmocb.inc:122,123,1212` | 56 / 44 / 56 | via `bt` | via `bt` | via `bt` | wrappers de `bt` com `BT_PAGINA`, `BT_PAGINA`, `BT_ILHA` | - | - | - |
| `modal21_botao` | `float modal21_botao(r,rotulo,icone,focado,estilo,a)` `modal21.c:153`; `modal21_botao_f` (por `f`) | `MODAL21_BOTAO_H 56` (`modal21.h:11`) | `modal21_botao_largura` (`modal21.c:20`): texto + `MODAL21_BOTAO_PAD_X 28`*2 + (ícone 22 + gap 10) | PAD_X 28; ícone 22; gap 10 (`modal21.h:12-15`); `GAP` entre botões 12 | `TXT_PAPEL_BODY_L` (22/500) em repouso; `TXT_PAPEL_BODY_L_STRONG` (22/600) com `f>0.5` (`modal21.c:botaoPintar`) | Sem fundo próprio (só com `modal21_botao_repouso(cor, anel)`); tinta `NV_C_GLASS_FG` | `gfx_material_tv(GFX_MAT_FOCO)` (ver §0): sem `focoNoAcento` = sólido `GLASS_FG` com texto `gfx_mat_foco_tinta()`; pose `movfoco_ini` (`MOVF_BOTAO`/`MOVF_CIRCULO`) | `MODAL21_BTN_NORMAL/PERIGO/DESABILITADO/FOCO_BRANCO` (`modal21.h:47-50`): PERIGO tinge o repouso `NV_C_PRESSURE_CRIT`; DESABILITADO `NV_C_GLASS_FG_38` e nunca acende; FOCO_BRANCO preenche `NV_C_GLASS_FG` e texto `NV_C_GLASS_BG` | 57 linhas: `registro_ilha.inc`(18), `atualizacao.c`(7), `perfisedit.c`, `dicascontrole.c`, `novidades20.c`, `ctxmenu.c`, `player.c`, `ilha.c`, `perfilsel.c`, `home.c`(4), `ajustes.c` |
| `plrui_botao` / `plrui_botao_video` | `float plrui_botao(x,y,rotulo,icone,foco,a)` `plrui.c:287`; núcleo `botao` :261 | `BT_H 60` (`plrui.c:252`) | texto + 2*`BT_PAD 28` + (ícone 22 + `BT_VAO` 12) (:256) | PAD 28, ícone 22, vão 12 | `TXT_G21B` (21, bold) | `plrui_botao_repouso`: TV `GFX_MAT_CONTROLE`; senão vidro (`gfx_vidro_painel`) ou cinza 0.141/0.149/0.173 (:209). Variante `_video`: `plrui_disco_osd` | `plrui_pilula_foco` (:190): TV+Discreto branco 0.17 (+4 px); TV+`ajustes_player_foco`: `plrui_foco_claro`; TV outro: `GFX_MAT_FOCO_ACENTO`; fora da TV: pílula de acento + halo. Tinta: mistura 225→`plrui_tinta()` | `_video` ignora Discreto | 16 linhas (`plrui_botao`): `ilha.c`(6), `biblioteca.c`(3), `cacaui.c`, `reacao.c`...; `_video` 7 (`player.c`, `partescartao.c`) |
| `plr_botao_acetinado` | `unsigned plr_botao_acetinado(r, foco, a)` `plrbotao.h:18` | altura da chamada: `PLR_ACAO_H 60` (`plracao.h:12`) | chamada | chamada | chamada | `plr_botao_repouso`: vidro = `GLASS_FG` 0.08; sólido = `SOLID_SEG` (:11-15) | `movfoco_acetinado`; devolve `movfoco_tinta(f,1)` | Envolve `movfoco_acetinado` | 4 linhas: `player.c:11614` (`pularTV`), `pausao_tv.inc:132` (`ptvBotao`), `posplay.c:889` (`posplayBotaoP5b`) |
| `tfBotao` | `float tfBotao(c,x,y,w,h,rot,icone,tipo,foco,ativo,focar,agir,a,b)` `folhatv.h:193` | `h` do chamador; const `TF_BOTAO_H 60` (:36) | `tfBotaoLarg` (:190): 64 + (ícone 32) + `TXT_VOD_22B` | pad 32 cada lado; ícone 22 | foco `TXT_VOD_22B`, repouso `TXT_VOD_22M` | só o focado tem fundo (monta em `TfCena`) | `tfFoco(tipo)`: `TFF_BRANCO` → `foco_papel`, `TFF_ACENTO` → pílula de acento (`folhatv.h:395-408`); tinta `NV_C_OSK_FOCUS_INK` com BRANCO | `ativo=0` → `NV_C_GLASS_FG_38` e sem alvo | 42 linhas: `srvsetup_folha.inc`(15), `ajustes_folha.inc`(14), `registro.c`, `ajustes_folha_listas.inc`, `addonguia_folha.inc`, `ajustes_folha_contas.inc`, `teclado_folha.inc` |
| `acBotao` | `float acBotao(c,x,y,w,ic,rot,foco,ativo,focar,agir,i)` `ajustes_cena.h:100` | `AC_BT 56` (:15) | `acBotaoLarg` (:99): 48 + (ícone 34) + `TXT_G21B` | ícone 22 | `TXT_G21B` | `acFundoDes`: branco 0.080 (`p=80`*0.001) raio 20 (:75) | `tfFoco(TFF_BRANCO, raio 18)` → `foco_papel` (:106) | desabilitado `AC_38` | 19 linhas: `srvsetup_pagina.inc`(8), `ajustes_r2_conta.inc`(4), `ajustes_r2_celular.inc`(4), `ajustes_sense.inc`, `filmocb.inc` |
| `botao_pilula` (+`_sem_aro`, `_plana`) | `botao_pilula(r,rot,icone,foco,primario,alinhar,a)` `botoes.c:176` | `BOTAO_H_PRIMARIO 72` / `BOTAO_H_SECUNDARIO 56` (`botoes.h:32-33`) | `botao_largura` (:68): texto + 2*PAD (36 primário, 28 secundário) + (ícone 26 + gap 14) | `BOTAO_ICONE 26`, `BOTAO_ICONE_GAP 14` | `TXT_DET_BOTAO` (25/600) | primário: `botao_superficie` (cinza 0.14/0.15/0.17 ou vidro com realce). Secundário TV: `0.110/0.114/0.133` + anel branco 0.18 se `ajustes_vidro_contorno` | Cor de acento (`botao_cor_foco`); com `ajustes_player_foco` 1: 0.957 (tinta 0.043), 2: 0.30 (tinta 1.0) (:35-41). `_sem_aro`: foco via `plrui_pilula_foco`; `_plana`: acento chapado | Desktop: branco 0.12+0.08*foco + anel de acento | 58 linhas (`botao_pilula`): `farolescolhaui.c`(12), `resolver.c`, `novidades170.c`, `juntosui.c`, `novidades160.c`, `novidades148.c`, `detail.c`(4), `biblioteca.c`(2), `avisos.c:1007` |
| `botao_disco` | `botoes.c:189` | `r.h` (círculo) | `r.w` | glifo = `r.w*0.333` (:196) | - | vidro (`gfx_vidro_painel`) ou cinza 0.14/0.15/0.17 | `vidroFoco` / acento | - | 8 linhas: `home.c:7125`, `detail.c`, `novidades148/160/170.c` |
| `botao_luz` / `botao_superficie` | `botoes.c:54`, `:98` | - | - | - | - | `botao_luz`: halo de acento 0.35 (só sem vidro e sem `ajustes_player_foco`); `botao_superficie` devolve a tinta (243 desktop, vidro, ou 235/18) | - | - | 19 / 13 linhas |
| `dkPilula` (Dock) | `static float dkPilula(r,ic,rot,v,a)` `avisos.c:1733` | `r.h` do chamador | 48 + (ícone 30) + largura do texto (21, 500→600) | ícone 20 em x+24 | `txt_papel_vod(21, 500/600)` | `NV_C_GLASS_CHIP` | `NV_C_HOME21_C_F4F5F7FF` + `dkSombra` (0,6,18 @56/255); tinta `AVD_TINTA (10,18,28)` | - | 3 linhas (`avisos.c:1855,1875`) |
| `dp_acao` (Dock) | `float dp_acao(dir,cy,ic,rot,c,resta,giro,a)` `dockpapel.h:41` | 48 | disco 48 → `48+12+texto+6` aberto por `c` | ícone 20 em x+14 | `txt_papel_vod(21, 600)` | branco 0.11 (sobre papel: `DP_TINTA` 0.08) | degradê `DOCK_FOLHA_1 (FFFFFF)`→`DOCK_FOLHA_2 (ECEDF0)` raio 24 + sombra 0,6,18 @56 | `resta>0`: relógio de desfazer no lugar do ícone | 6 linhas: `avisos.c:1828,1836`, `salvospainel.c:7613,7733,9468` |
| `posplayBotaoP5b` | `posplay.c:876` | 60 (:882) | texto (`BODY_L` ou `T22B`) + 96 | ícone 22, 32+22+10+texto+32 | `TXT_PAPEL_BODY_L` / `TXT_PAPEL_T22B` | TV+série: `plr_botao_acetinado`. Fora: anel `GLASS_DIVIDER` | fora da TV: `NV_C_AC_GRAFITE` + sombra `FLOW00_SHADOW` 0.50 | - | 1 definição |
| `ptvBotao` / `pularTV` | `pausao_tv.inc:123`, `player.c:11612` | `PLR_ACAO_H 60` | 82 + texto (pausa) / `b.largura` | ícone 20 | `TXT_G21B` | `plr_botao_acetinado` | idem | - | 1 + 1 |
| `botoes OSD do player` (`osdnBotoes`) | `player_osd_novo.inc:194` | `OSDN_VAR[].i`; var 0 "Revela": 64 | 64 (círculo) | gap 12, ícone `z`=34 (:17-18) | `TXT_G23B` só na var 4 | var 0: sem caixa; var 1-3 com `osdnCaixa` | `plrui_superficie` 1.0→0.925 + sombra 0,6,20 @0.35; escala 1+0.10f (0.04 com nome); ícone passa de 0.953 a 0.043 | - | `player.c:14794` inclui o `.inc` (`osdNovo()` na TV, filme/série) |

### 1.2 Quem envolve quem (relações de chamada)

| Quem | Envolve |
|---|---|
| `pn_botao`, `pn_aba` | `pn_pilula` (`padrao_nuvio.h:273,298`) |
| `pn_pilula`, `pn_abre` | `pn_material` → `movfoco_acetinado` (página) ou `pn_placa`→`pn_foco` (se `pn_ilha`) (`:226-239`) |
| `pn_ilha` = 1 | só definido em `travaespera.inc:67,100` e `travanova.inc:202` (3 funções) |
| `fcBot/fcFino/fcPaBotao`, `btSeta` | `bt` / `bt_fundo` (`filmocb.inc:122,123,1212`; `detail_troca.inc`) |
| `plr_botao_acetinado` | `plr_botao_repouso` + `movfoco_acetinado` + `movfoco_tinta` (`plrbotao.h:18-23`) |
| `modal21_botao` | `botaoNaPose` → `botaoPintar` → `gfx_material_tv(GFX_MAT_FOCO)` (`modal21.c:140-206`) |
| `plrui_botao` | `plrui_pilula_foco` + `plrui_botao_repouso` (`plrui.c:261-285`) |
| `botao_pilula_sem_aro` | `plrui_pilula_foco` (`botoes.c:132`) |
| `acBotao` | `tfLivre` + `tfFoco(TFF_BRANCO)` + `tfAlvo` de `folhatv.h` |
| `tfBotao` | `tfFoco`, `tfIcone`, `tfTexto`, `tfAlvo` de `folhatv.h` |
| `dp_acao`, `dkPilula` | `foco_papel` (linha da Dock, `avisos.c:1790`) e `dkF/dkSombra` |

---

## 2. Interruptores

| Drawer | Arquivo:linha | Trilho | Botão (knob) | Cores | Foco / estados | Linhas |
|---|---|---|---|---|---|---|
| `pn_chave(x,y,on,f,a)` | `padrao_nuvio.h:301` | **64 x 36** (`PN_CHAVE_W/H` :82-83), raio meio | 28, inset 4, anda `(64-36)*on` | trilho: tinta do texto, alfa 0.18+0.82*on; knob mistura tinta↔fundo (`GLASS_BG`→`QR_PAPER` com `foco_branco`) | `f` muda a tinta (`pn_tinta`); sem estado desabilitado | 4: `pessoas.c:1708`, `jornada.inc:591`, `travanova.inc:96` |
| `ftv_chave(x,yc,lig,f,a)` | `folhaplr.c:75` | **58 x 32** | 24, inset 4, anda 26*lig | trilho: `ftv_tinta`, alfa 0.20+0.74*L; knob `.08`→`.97` (Discreto fixo .08) | segue `discreto()` (`ajustes_player_foco==2`, :19) | 7: `streams_sub_tv.inc`, `central_tv.inc`, `faixas_lista_tv.inc`, `faixas_estilo_tv.inc` |
| `r2Valor` (AJL_TOG) | `ajustes_r2.inc:394-401` | **52 x 30** | 22, inset 4, anda 22*on | foco claro (`r2Tinta`): tinta de `foco_tinta()` 0.30→0.88; senão branco `(foco?0.24:0.14)*(1-on)+0.38*on` | knob `NV_C_GLASS_FG` alfa `max(r2Tinta, .45+.55 on)` | 2 linhas (definição + uso) |
| `acChaveDes` | `ajustes_cena.h:146` | rect do chamador (52x30 em `ajustes_sense.inc:150,168`, `srvsetup_pagina.inc:299`) | 22, x = 4 ou 26 | `on`: branco 0.38 / 0.16; `claro` (p&2 e `ajustes_foco_branco`): `foco_tinta()` 0.88/0.30 | bit 2 = sobre placa branca | 4 linhas |
| `ajustes_ui_interruptor` | `ajustes_ux_desenho.inc:1287` | **52 x 30** | 24, inset 3, anda 22*on | desligado branco 0.14; ligado cor de acento; knob 0.953/0.949/0.937 | - | `perfisedit.c:1473`, `guiav5ui.c:3147`, `guiasetup.inc:11` |
| `pgInterruptor` | `ajustes_tri_pagina.inc:1269` | **56 x 32** | 26, inset 3, anda 24*on | verde (39,175,116) ligado; (80,88,101) desligado; versão `b` sobre branco | `l->trava` → ícone `aj_lock`, `on=0` | 1 definição |

---

## 3. Linhas de lista

| Drawer | Arquivo:linha | Altura | Raio / padding | Texto | Repouso | Foco | Estados | Linhas |
|---|---|---|---|---|---|---|---|---|
| Linha Perfil/Pessoas (`PN_LINHA1/2`) | `padrao_nuvio.h:80-81`, uso `pessoas.c:46-47,1542` | **64** (um texto) / **84** (nome + apoio) | `PN_CARTAO_R 24` (:75) | `PN_NOME` 26/600, `PN_APOIO` 18/500, `PN_VALOR` 22/500 (:92-94, `pn_estilo`) | placa vidro `pn_placa` | `pn_foco(r, PN_CARTAO_R, a*pn_luz(f))` (`pessoas.c:1753`) | ação da linha = botão fino 44 (`pessoas.c:1773`) | `PN_LINHA*` usado só em `pessoas.c` |
| `r2Linha` (Ajustes R2) | `ajustes_r2.inc:433`; `R2_LN_H 64`, `R2_LN_PASSO 66` (:14-15) | **64** (passo 66) | placa raio 16 (`r2PlacaDesenhar` :276); ícone 26 em x+20; texto em x+62 (menu: x+80); valor à direita (-20) | nome `TXT_AJ_ITEM` (23/500) repouso, `TXT_G23B` (23/700) em foco (`r2Rotulo` :282) | sem placa | `foco_papel(r, 16)` só se `ajustes_foco_branco()` (:277); no Discreto o item sobe (`r2Erguer`) | inativa/aviso: alfa 0.5 (:461) | 5 linhas: `ajustes_r2.inc`, `ajustes_r2_popup.inc`, `ajustes_r2_servicos.inc` |
| Página de serviços (`PS_LINHA/PS_CAMPO/PS_FUNC/PS_BOTAO`) | `ajustes_r2_servicos.inc:97,360-395` | PS_LINHA 80 (70 em `lgEh`), PS_CAMPO 84, PS_FUNC 62, PS_BOTAO 58 (:97) | PS_LINHA/CAMPO: `acNeutraFunda` raio 20; PS_BOTAO: raio 18 | `TXT_G23B`/`TXT_AJ_18`/`TXT_G21B` | `acNeutraFunda` (preto 0.30) / `ajNeutro` | `foco_papel` (BOTAO: raio 18, :395) | - | - |
| `acLinha` (cena) | `ajustes_cena.h:85` | `AC_LN 80` / `AC_LP 92` (:13-14) | `TFF_PLACA` raio 20 (:88), ícone 28 em x+38, chevron 22 | `TXT_G23B` + `TXT_AJ_18` | `acLinhaDes` raio 20 | `TFF_PLACA` → `foco_papel` | - | `ajustes_cena.h` |
| Folha `tf*` (linha da folha TV) | `folhatv.h:36` `TF_R_LINHA 16`; foco `TFF_LINHA`/`TFF_BRANCO`/`TFF_PLACA`/`TFF_CARTAO` (:42) | por tela | raio 16 | `TXT_VOD_22M/22B` | - | `foco_papel` (:402-405); `TFF_PEGO`: sombra + `SOLID_ROW_FOCUS` | Discreto: `tfCresce` (cresce até 6%, máx 16 px, :290-292) | `TFF_LINHA`: 26 linhas em 6 arquivos |
| `ftv_linha` / `ftv_cartao` / `ftv_viva_luz` | `folhaplr.c:30,33,120` | por tela | `ftv_viva_luz` raio 24 | `ftv_texto` (tinta `ftv_tinta`) | cartão: `plrui_superficie` 0.080→0.050 (vidro) / `SOLID_ROW_FOCUS` | `plrui_foco_claro`, só no Claro (Discreto: `ftv_item_ini` cresce + apaga vizinhos a 52% `FTV_APAGADO`) | - | `ftv_linha` 24 linhas, `ftv_cartao` 24, `ftv_viva_luz` 11: `player_opcoes_tv.inc`, `streams_sub_tv.inc`, `faixas_lista_tv.inc`, `central_tv.inc`, `legendasui_tv.inc`... |
| `FtvViva` (linha que cresce) | `folhaplr.c:84-129`; `FTV_LV_MAX 400` | `fechada` → `aberta` por `f` | - | textos cruzam em `ftv_viva_textos` | - | `ftv_viva_luz` | - | 11 linhas |
| `plrui_linha_foco` (+`_aro`, `plrui_foco_lista`) | `plrui.c:166,176,142` | por tela | raio do chamador (`raioDe`, máx 0.5) | do chamador | - | `gfx_vidro_foco`; com `ajustes_player_foco` → `gfx_foco_pintar`. `_aro`: + anel branco 2 px (só desktop sem player_foco). Discreto: opacidade 0.70 nas outras + `plrui_cresce` | `PLRUI_APAGADO 0.70` | 66 linhas: `guia.c`(11), `detail.c`(7), `biblioteca.c`(7), `esportesui.c`(5), `srvsetup.c`, `addonguia.c`... |
| Linhas da Dock (avisos) | `avisos.c:1764` `desenharDock` | `AVD_LINHA 73` + `AVD_VAO 8` (`:1624-1625`); card aberto maior | raio `NV_R_TILE 20` → 18 ao abrir | título 21/600 (26/700 no cartão) | - | `foco_papel` + `dkSombra`; com `ajustes_vidro_contorno` + anel branco 2 px (:1796-1797) | `pend`: "Aviso dispensado" + Desfazer | 1 definição |
| Ilha sheet rows | `folhatv`/`modal21` (folha); `ilha.c` (15 `plrui_botao`, 10 `modal21_botao`) | - | `MODAL21_FOLHA_*` | - | - | - | - | ver §8 |

---

## 4. Abas e segmentados

| Drawer | Arquivo:linha | Altura | Rótulo | Repouso | Selecionado | Foco | Linhas |
|---|---|---|---|---|---|---|---|
| `pn_aba` | `padrao_nuvio.h:298` | 44 | `TXT_CB_20B` + nº `TXT_CB_19M` | sem fundo; texto alfa 0.70 | texto 1.0; fundo branco 0.15*sel (página) | `movfoco_acetinado` (página) / `pn_foco` (Ilha) | 14 |
| `bt` modo `BT_ABA` | `detail_troca.inc:168,218` | 44 | `TXT_CB_20B` | sem fundo (`BT_ABA` não tem fundo), tinta 0.70+0.30*sel | branco 0.15*sel | acetinado (`k>0.004`) | 8 (`BT_ABA`) |
| `ftv_abas` | `folhaplr.c:136` | `r.h` do chamador, itens `r.h-4`, vão 2, pad 2 | `TXT_G23B` (sel) / `TXT_G22M` | trilho branco 0.09 (vidro) / `SOLID_SEG` | `SEG_ON`/branco 0.15 | `ftv_linha` (Claro) ou `plrui_cresce` (Discreto) | 7 |
| `plrui_seg` / `plrui_seg_ex` | `plrui.c:345-360,`segTexto` | `SEG_IH 44` (leve 48) + `SEG_PAD 5`*2 | `TXT_ILHA_SEG` (19, bold) / `TXT_AJ_SEG` (20, bold) se `leve`; contagem `TXT_ILHA_NUM` (16) | trilho `gfx_vidro_painel_sem_aro` ou 0.114/0.118/0.137 | chip branco 0.14 (vidro) / `SOLID_SEG_ON` | `plrui_pilula_foco` por chip; vão `SEG_VAO 4`; pad 20 (leve 22), gap 9 (10) | `plrui_seg` 16, `_ex` 5: `legendasui.c`, `episodios.c`, `srvsetup.c`, `biblioteca.c`, `social.c`, `faixas_fonte.inc` |
| `aj2Seg` | `ajustes_ux_desenho.inc:1307` | `h = 63`, itens `h-10`, pad 5 | `TXT_V2_SEG` + 44 | `GFX_MAT_CONTROLE` ou neutro 0.06 | 14% (`#34363E`), editando cheio no acento (comentário :1305-1306) | - | Ajustes v2 |
| Chips da Biblioteca | `biblioteca.c:4728` `bibChipFundo` (+`bibFocoControle` :4731, `desenhaChips` :8537) | - | - | `GLASS_CHIP`/`SOLID_CHIP` | - | sombra de contato + pílula (`bibFocoPlano`) com `$accent-bloom` | local |
| Abas do Diário | `diarioui.c:730` `desenharChip` | - | via `pn_botao` | - | - | `pn_botao` | wrapper local |

---

## 5. Chips, tags, selos

| Drawer | Arquivo:linha | Medidas | Estilos | Linhas |
|---|---|---|---|---|
| `badge_desenhar` | `badges.c:438` | altura `BADGE_H 28`, padding `BADGE_PADX 12` (`badges.h:100-101`), raio meio, `TXT_CAPTION2` | `BADGE_NEUTRO` (fundo 0.10/0.11/0.13 @0.85, texto 235), `APAGADO` (170), `REALCE` (acento 0.18), `REALCE_CHEIO`, `SOBRE_REALCE` (:441-455) | 10 arquivos: `home.c`, `detail.c`(4), `pessoas.c`(3), `continuar.c`, `ctxinfo.c`, `filmo.c`, `guia.c`, `recomenda.c`, `vertudo.c`, `novidades160.c` |
| `badge_imdb` / `badge_imdb_marca` | `badges.c:479,489` | `BADGE_IMDB_W 50`, `BADGE_IMDB_R 5` | marca + nota | `home.c`(14), `detail.c`, `notasui.c`, `vertudo.c`, `recomenda.c`, `novidades160/170.c` |
| `badges_desenhar[_escura/_tom]` / `badges_desenhar_selos` | `badges.c:249,252,260,335` | altura `h` do chamador | selos de formato/HDR/áudio | `detail.c`, `home.c`, `vertudo.c`, `ajustes_ux_secoes.inc`; `selos`: `ajustes.c`, `streams.c` |
| `badges_check_disco` / `_cartao` / `badges_selo_visto` | `badges.c:504,548,588` | diâmetro = `w*0.13` limitado 26..40 (:516-519) | disco acento + check + sombra | `home.c`, `biblioteca.c`, `filmo.c`, `vertudo.c` |
| `badges_progresso` | `badges.c:574` | altura 5, margem `w*0.06` limitada 8..14 | trilho preto 0.55 + acento | `vertudo.c` |
| Chip de Começar | `comecar.c:1140` | `r.h*0.5` ou `NV_R_CARD` (histórico); pad 20 | `CM_TXT(BODY_L)` | local |
| Chips/selos locais (sem componente comum) | `addonguia.c:158 chip`, `filmo.c:160 chip`, `guiapecas.c:114 chip`, `explorar.c:1400 exsvChipAcao`, `menu.c:1556 tvChip`, `pessoas.c:1993 selosGeneros`, `sensecard.c:51 selo`, `novidades172.c:492 selo`, `novidades174.c:392 selo`, `aiostreamsui.c:3316 hubSelo`, `agendaui.c:1457 seloC1`, `salaui.c:474 suSelo`, `biblioteca.c:5936 bibSelo` | variam | variam | 1 cada |

---

## 6. Teclas e campos de texto

| Drawer | Arquivo:linha | Medidas | Repouso | Foco | Linhas |
|---|---|---|---|---|---|
| Tecla OSK (Fluxo 00/06) `teSpecDesenharTecla` | `teclado.c:2752` | lado `TE_SPEC_TECLA 82` (:1427), vão `NV_SP_BUTTONS`, raio `NV_R_TILE 20` | fundo `NV_C_GLASS_KEY`/`SOLID_KEY`; ligada (shift/#+=) `GLASS_SEG_ON` + aro `GLASS_FG_55` | `fluxo00_elevar` + `fluxo00_papel` (degradê `TEXT_PRIMARY`→`P8_MANAGE_FOCUS_B`) se `fluxo00_padrao`; senão cor `NV_C_OSK_FOCUS_PAPER (F8F6F8)` + anel `NV_BORDER_FLOW00_EMPHASIS` na cor de acento; tinta `NV_C_OSK_FOCUS_INK (18151A)` | 1 definição |
| Campo OSK `teSpecDesenhar` | `teclado.c:2600-2650`; `TE_SPEC_CAMPO_H 76`, `TE_SPEC_PERFIL_CAMPO_H 72` (:2578) | raio do campo; padding `NV_SP_BLOCKS` | `GLASS_KEY`/`GLASS_CHIP`/`SOLID_CHIP` + aro `GLASS_DIVIDER` hairline | `fluxo00_campo` (:2629) ou `GLASS_SEG_ON` + anel `NV_FOCUS_RING_W 3` | 3 chamadores de `fluxo00_campo`: `teclado.c:2629`, `login.c:1587`, `comecar.c:794` |
| `fluxo00_campo` | `fluxo00_ui.h:67` | 2 sombras (9,20 @FLOW00_SHADOW; 3,32 @P8_MANAGE_GLOW) + degradê `FLOW00_FOCUS_A→B` | - | - | 3 |
| Teclas da Busca | `busca.c:2910 desenhaTeclado`; `BU_TECLA_W 72` (66 no telefone) (:178), `KBB_TECLA 72`, `KBB_VAO 8` (`kbbusca.h:12-13`), raio `BU_TECLA_RAIO 20` (:188) | glifo TV `txt_papel(28,500)`, rótulo `BODY_L` | `buNeutro` (:2493): branco 0.07 (vidro) ou `SOLID_CHIP` | `buPilulaAcento` → TV `mot_pilula` (`motbusca.h:108`): sombras + degradê acento claro→0.92 + fio | local |
| `tfCampo` | `folhatv.h:213` | `r`; raio 16; ícone 24 em x+32; texto em x+24 (56 com ícone) | `GLASS_KEY`/`SOLID_KEY` | `tfFoco(TFF_CAMPO)` = `GLASS_SEG_ON`/`SOLID_SEG_ON` (sem contorno) | folhas |
| Teclado-folha | `teclado_folha.inc` (1 `tfBotao`) | usa `TFF_TECLA` → `foco_papel` | - | - | 1 |
| Teclas de dicas (`plrui_dicas`) | `plrui.c:301-340`, `KBD_H 30` | largura = texto + 18 (mín 34) | vidro branco 0.09; `TXT_G14B` | - | - |

---

## 7. Cartões e cartazes

| Drawer | Arquivo:linha | Medidas | Repouso / foco | Linhas |
|---|---|---|---|---|
| Cartaz da Home `pintarCartao`/`pintarCartaoBase` | `home.c:10300,10357` | `NV_CARD_W 212` x `NV_CARD_H 322` (`layout.h:491-492`); gap 28 (`NV_CARD_GAP`, :505); Pôster Grande `NV_POSTER_G_H 368`, W = 3/4; landscape 318x182.9 (`layout.h:530-531`); largura/altura por tipo em `larguraDe` (`home.c:1502`) e `larguraFil/alturaFil` (:2527,2539); raio `raioDe` = `ajustes_raio_poster_px()/h` limitado a 0.5 (:2290) | foco: `gfx_vidro_elevacao[_sob]` (`home.c:8444,10151,10391`); acabamento `gfx_home_estilo>=2` → `gfx_cristal` (`home.c:8584,9383,9697`) | `gfx_vidro_elevacao` 18 linhas; `gfx_cristal` 7 em `home.c`, 1 em `homem6.c`, `sensecard.c`, `ajustes_tri_previa.inc` |
| Tipos de fileira / sub-drawers | `desenhaFicha` (:9368), `desenhaRedonda` (:10095), `desenhaPosterGrande` (:9447), `desenhaHeroiCard` (:10144), `desenhaEditorialCard` (:9861), `desenhaPilha` (:9608), `desenhaRotuloCard` (:9764), `desenhaArteCard` (:9653) | - | - | `home.c` |
| Foco de imagem na página de detalhe (`bt_ergue/bt_fio/bt_fim`) | `detail_troca.inc:228-240` | escalas `MOVF_CARTAZ`, `MOVF_BOTAO`, `MOVF_FOCO_ROSTO` | sombras 0,16,36 @0.55 e 0,2,5 @0.40 + fio de imagem (`movfoco_fio_imagem`) | `detail.c`, `cinemab*.inc` |
| Cartaz Perfil (`pn_*`) | `padrao_nuvio.h:77-78,96`: `PN_CARTAZ 1.10`, `PN_VIZINHO 0.70`, `pn_cartaz_raio` (`w*0.12`, 6..16) | arte raio 16 | `pn_placa(pn_maior(r,5,5,f), PN_CARTAO_R, ...)` (`gruponovo.inc:161`) | `gruponovo.inc`, `amigoperfil.c:790` |
| Biblioteca | `biblioteca.c`: `plrui_linha_foco` 7, `plrui_botao` 8, `badges_selo_visto` | cartazes via `gfx_vidro_elevacao` em `vertudo.c:4259,4385,4707,4981` | - | `biblioteca.c`, `vertudo.c` |
| Detalhes (cartões) | `detail.c:606,9766` `gfx_vidro_elevacao`; `plrui_linha_foco` 8, `plrui_pilula_foco` 4 | - | - | `detail.c` |
| Cartão Ajustes `PS_CARTAO` | `ajustes_r2_servicos.inc:366-380` | cartão `cartH`, gap 18 (:97); fundo `acCorFunda(r, 26/h, cor da marca)` (`ajustes_cena.h:56`); marca 52 em x+26; título `TXT_AJ_TIT28`; botão interno 50 alto, raio 16, `foco_papel` | repouso: cor da marca escurecida; foco: botão interno branco | Ajustes |
| `ftv_cartao` | `folhaplr.c:33` | ver §3 | - | 24 linhas |
| `acCartaoDes` | `ajustes_cena.h:67` | raio `AC_R 26` | forte (foco): `acCorFunda(forte=1)`; neutro: preto 0.30 + branco 0.17 | `ajustes_cena.h` |
| Cartão de aviso/Dock aberto | `avisos.c:1795-1850` | raio `NV_R_TILE`→18, disco 46 (crash) | - | 1 |

---

## 8. Superfícies

| Superfície | Drawer | Arquivo:linha | Medidas | Material |
|---|---|---|---|---|
| Ilha (pílula do relógio) | `ilhaEscura`, `desenharFocoRelogio` | `ilha.c:656,659` | `NV_ILHA_H 60` (`layout.h:783`, = `NV_CHROME_H`), `NV_ILHA_H_ABERTA 64` (:784), `NV_ILHA_REP_W 190`, `NV_R_ISLAND 36`, `NV_R_ISLAND_MODAL 30` | `GLASS_ISLAND 0E0F12CC` @0.58 (só TV+vidro); foco = aro externo de `NV_SP_ICON_LABEL 4` + `NV_FOCUS_RING_W 3` (`ilha.c:659-666`) |
| Modal / folha (`modal21`) | `desenharSuperficieModal` | `modal21.c:674` | pergunta 840 (`MODAL21_PERGUNTA_W`), folha 640 (`MODAL21_FOLHA_W`), lista 760 (`MODAL21_FOLHA_LISTA_W`); `TF_LISTA 760/TF_CURTA 640/TF_TECLADO 992/TF_PERGUNTA 840` (`folhatv.h:29-32`) | véu `VEU_TELA_*`/`VEU_PERGUNTA_VIDRO`, sombra 0.38, `gfx_material_tv(GFX_MAT_MODAL/ILHA)`; sem blur: `GLASS_MODAL`/`GLASS_ISLAND` + aro 0.16/0.14 se `ajustes_vidro_contorno` |
| Folha TV | `tfDesenhar` | `folhatv.h:503` | corpo começa em 84 (`TF_CORPO`), recuo 32 (`TF_LADO`), botão 60 | usa `modal21` (:9-10) |
| Folha leitura / tampa | `plrui_folha_leitura`, `plrui_folha_tampa` | `plrui.c:536-551` | - | `GLASS_ISLAND` 0.58 + luz de canto 0.07 |
| Material do player | `plrui_material[_video]`, `plrui_cartao` | `plrui.c:23,220` | - | `GFX_MAT_ILHA` + sombras |
| Dock (lista de avisos) | `desenharDock` | `avisos.c:1764` | ver §3 | `foco_papel`/`dkF` |
| Toast / aviso | `toast(int)` conta só; o aviso visível é a Ilha | `avisos.c:286`; `ilha_avisar_ex`/`ilha_acao` | - | Ilha |
| Menu de contexto | `ctxmenu.c`: `CTX_W 420`, `IL_PAD 18`, `IL_PILULA 50` (:3620-3621); pílula focada `NV_C_HOME21_C_F4F5F7FF` raio 16 (:3770); `modal21_botao` 3 linhas; painel vertical `desenhaPainelVertical` (:3865) | - | - |

---

## 9. UI do player

| Peça | Drawer | Arquivo:linha | Medidas | Estados |
|---|---|---|---|---|
| Barra de botões (OSD novo) | `osdnBotoes` | `player_osd_novo.inc:194` | centro `NV_VTELA_H-106`; var 0 "Revela": 64 / gap 12 / ícone 34 / sem caixa (`OSDN_VAR` :17-18) | foco: `plrui_superficie` 1.0→0.925 + sombra 0,6,20; escala 1.10 sem nome / 1.04 com nome; ícone 0.953→0.043 |
| Botões do OSD antigo | `plrui_botao_video` | `plrui.c:290` | 60 alto | `player.c` (3 linhas) |
| Scrubber novo | `osdnBarra` | `player_osd_novo.inc:124` | `OSDN_BARRA_H 4` (+70% no foco), segmentos separados por 2 px, raio 0.25, cabeça raio 7 (+32% no foco) | progresso `NV_C_HOME21_C_F6F6FA`, buffer branco 0.20, trilho 0.24; marcas 6 px |
| Scrubber antigo | `plrui_barra` | `plrui.c:476` | `h` 6 (10 em foco), cabeça 26 em foco, agulha 3 sem foco | progresso degradê `TEXT_SECONDARY→TEXT_PRIMARY`, buffer 0.30, trilho 0.20; 2 linhas em `player.c`, `pausao.c`, etc. (14 linhas no total) |
| Pausa TV | `ptvBotao` | `pausao_tv.inc:123` | ver §1 | `plr_botao_acetinado` |
| Pós-play | `posplayBotaoP5b` | `posplay.c:876` | 60 alto | ver §1 |
| Pular abertura | `pularTV` | `player.c:11612` | 60 alto | `plr_botao_acetinado` |
| Folhas do player | `ftv_*` + `plrui_linha_foco_aro`/`plrui_seg` | `folhaplr.c`, `plrui.c` | ver §3-4 | `ajustes_player_foco` |

---

## 10. Sliders, réguas e barras de progresso

| Drawer | Arquivo:linha | Trilho | Preenchimento | Cabeça | Foco |
|---|---|---|---|---|---|
| `aj2Trilho` | `ajustes_ux_desenho.inc:1337` | 6 px, raio meio, branco 0.14 | foco: acento; repouso 0.953/0.949/0.937 @0.55 | - | por `foco` |
| `aj2TrilhoOp` | `:1348` | 6 px, branco 0.14 (0.24 editando) | idem; `ajAssinado`: parte do meio + marca de 2x14 | círculo 14 editando | `foco||ed` |
| `sliderCtl` (Legendas) | `faixas.c:4840` | 8 px, branco 0.16, margem 30 | acento de marca | - | `ativo` |
| `plrui_trilho` | `plrui.c:553` | `r`, `gfx_vidro_chip` ou branco 0.16 | acento | - | - |
| `plrui_barra` | `plrui.c:476` | ver §9 | - | - | - |
| `osdnBarra` | `player_osd_novo.inc:124` | ver §9 | - | - | - |
| `badges_progresso` | `badges.c:574` | 5 px | acento | - | - |
| Réguas | `desenharReguaAoVivo` (`aovivoui.c:469`), `aj2Regua` (`ajustes_ux_desenho.inc:689`), `regua` (`agendaui.c:1264`, `filmo.c:370`), `etvRegua` (`faixas_estilo_tv.inc:225`) | locais | - | - | - |
| `mtvTrilho`, `trilhoTemporadas` | `player_momentos_tv.inc:72`, `detail.c:9526` | locais | - | - | - |

---

## 11. Matriz tela x família

Legenda: o drawer mais usado. "-" = não encontrei chamada da família no arquivo principal da tela (pode haver drawer local, indicado em outra coluna).

| Tela (arquivo) | Botões | Chaves | Linhas | Abas / seg | Chips / selos | Teclas / campos | Cartões | Superfície | Player UI | Sliders |
|---|---|---|---|---|---|---|---|---|---|---|
| Home (`home.c`, `homem6.c`) | `modal21_botao` (4), `botao_disco` (:7125) | - | - | - | `badge_imdb`(14), `badge_desenhar`(3), `badges_check_cartao`, `badges_selo_visto` | - | `pintarCartao`, `gfx_vidro_elevacao`(6), `gfx_cristal`(7) | - | - | - |
| Detalhes (`detail.c`, `dethero.c`, `cinemab*.inc`, `filmocb.inc`) | `bt` (`cinemab.inc` 20, `dethero.c` 2, `filmocb.inc`), `botao_pilula` (4), `botao_disco`, `plrui_botao` (1) | - | `plrui_linha_foco`(8) | `bt` `BT_ABA`; `plrui_seg`(1) | `badge_desenhar`(4), `badge_imdb`, `badges_desenhar` | - | `gfx_vidro_elevacao`(2) | - | - | `trilhoTemporadas` |
| Biblioteca (`biblioteca.c`) | `plrui_botao`(8), `botao_pilula`(2), `botao_pilula_plana` | - | `plrui_linha_foco`(7) | `plrui_seg_ex`(1), `plrui_seg`(2), chips locais `bibChipFundo` | `badges_selo_visto` | - | `vertudo.c` (`gfx_vidro_elevacao`) | - | - | `bibTrilhoFundo` |
| Busca (`busca.c`) | - (campo/teclas locais) | - | - | - | - | `desenhaTeclado`, `buNeutro`, `buPilulaAcento`→`mot_pilula` | - | - | - | - |
| Ajustes (`ajustes.c`, `ajustes_r2*.inc`, `ajustes_ux*.inc`, `ajustes_folha*.inc`, `srvsetup_*`) | `acBotao`(19), `tfBotao`(42), `modal21_botao`(4 em `ajustes.c`) | `r2Valor` AJL_TOG, `acChaveDes`, `ajustes_ui_interruptor`, `pgInterruptor` | `r2Linha`, `acLinha`, `TFF_LINHA` | `aj2Seg`, `plrui_seg` (`srvsetup.c`) | - | `tfCampo` | `PS_CARTAO`, `acCartaoDes` | folha `tf*` | - | `aj2Trilho`, `aj2TrilhoOp`, `sliderCtl` |
| Login / Perfis (`login.c`, `perfilsel.c`, `comecar.c`, `perfil.c`) | `modal21_botao`(6 em `perfilsel.c`), `pn_botao`(`perfil.c`) | - | - | - | `chip` (`comecar.c:1140`) | `fluxo00_campo` (`login.c:1587`, `comecar.c:794`), OSK `teclado.c` | - | - | - | - |
| Player (`player.c`, `plrui.c`, `posplay.c`, `pausao*`) | `plrui_botao_video`(3), `plr_botao_acetinado`(3), `osdnBotoes` | `ftv_chave` | `ftv_linha`, `ftv_cartao`, `plrui_linha_foco` | `ftv_abas`, `plrui_seg` | - | - | - | folhas `ftv_*` | `osdnBarra`, `plrui_barra`, `posplayBotaoP5b` | `osdnBarra` |
| Ilha (`ilha.c`, `avisos.c`) | `plrui_botao`(15 linhas), `modal21_botao`(10), `modal21_botao_f`(3), `bt` `BT_ILHA`, `pn_*` com `pn_ilha` | `pn_chave` (`travanova.inc`) | - | `plrui_seg` | - | - | `ilhaacao`/cartão | `ilhaEscura`, `desenharFocoRelogio`, `modal21` | `ilha_atividade_ex` (`ilha.h:231`; trilho 180x6 segundo comentário `ilha.c:1924`) | - |
| Dock (`avisos.c`, `dockpapel.h`) | `dkPilula`, `dp_acao` | - | `desenharDock` + `foco_papel` | - | `dkDiscoAviso` | - | cartão aberto | - | - | - |
| Pessoas (`pessoas.c`) | `pn_botao`(2), `pn_aba`(4) | `pn_chave` | `PN_LINHA1/2`, `pn_foco` | `pn_aba` | `badge_desenhar`(3), `selosGeneros` | - | - | - | - | - |
| Diário (`diarioui.c`, `diariofita.inc`) | `pn_botao`(6), `pn_pilula` | - | `pn_foco` | `pn_aba`, `desenharChip`→`pn_botao` | - | - | `pn_material` | - | - | - |
| Conquistas (`conquistas.c`) | - | - | - | - | - | - | `pn_material`(1) | - | - | - |
| Cristais/Companion/Trilhas/Jornada | `pn_botao`, `pn_pilula`, `pn_abre`, `pn_aba` | `pn_chave` (`jornada.inc`) | `pn_foco`, `pn_placa` | `pn_aba` | - | - | `pn_placa(PN_CARTAO_R)` | - | - | - |

---

## Divergências encontradas

Somente fatos verificáveis no código.

1. **Mesmo papel (ação em pílula), alturas diferentes.** `PN_ACAO_H 56`/`PN_FINO_H 44` (`padrao_nuvio.h:73-74`), `BT_ACAO 56`/`BT_FINO 44` (`detail_troca.inc:166-167`), `MODAL21_BOTAO_H 56` (`modal21.h:11`), `AC_BT 56` (`ajustes_cena.h:15`), `TF_BOTAO_H 60` (`folhatv.h:36`), `BT_H 60` (`plrui.c:252`), `PLR_ACAO_H 60` (`plracao.h:12`), `BOTAO_H_PRIMARIO 72`/`BOTAO_H_SECUNDARIO 56` (`botoes.h:32-33`).
2. **Mesmo papel, tipografia diferente.** `TXT_CB_22B` 22/600 (`pn_*`, `bt`), `TXT_PAPEL_BODY_L` 22/500 → `BODY_L_STRONG` 22/600 (`modal21.c`), `TXT_G21B` 21 bold (`plrui_botao`, `acBotao`), `TXT_VOD_22B/22M` 22/700-500 (`tfBotao`), `TXT_DET_BOTAO` 25/600 (`botoes.c`), `TXT_G23B` 23 bold (OSD var 4).
3. **Padding lateral do botão.** `pn` normal 26 (22 com ícone) (`padrao_nuvio.h:256`); `bt` 26 (22) (`detail_troca.inc:223-231`); `modal21` 28 (`modal21.h:12`); `plrui_botao` 28 (`plrui.c:253`); `tfBotao` 32 (`folhatv.h:190-194`); `acBotao` 48 total (24 por lado) (`ajustes_cena.h:99`); `botao_pilula` 36/28 (`botoes.h:34-35`).
4. **Ícone de botão.** 22 (`pn`, `bt`, `modal21`, `plrui`, `tfBotao`, `acBotao`) × 20 (`ptvBotao`, `pularTV`, `dkPilula`, `dp_acao`) × 26 (`botoes.h:36`) × 34 (OSD "Revela", `player_osd_novo.inc:17`).
5. **O foco de um botão usa quatro materiais.** Acetinado da cor da arte (`movfoco_acetinado`: `pn_*` página, `bt` página/aba, `plr_botao_acetinado`); papel branco FFFFFF→ECEEF2 (`pn_foco` com `pn_ilha`; `foco_papel`: `tfBotao` BRANCO, `acBotao`, `dp_acao` com DOCK_FOLHA FFFFFF→ECEDF0); grafite `F3F5F7` (`gfx_foco_pintar` `gfx.c:4813`, `posplayBotaoP5b` fora da TV); pílula de acento (`GFX_MAT_FOCO`, `plrui_pilula_foco`, `botoes.c`). Dentro da Ilha, `pn_foco` (`QR_PAPER`→`PN_FOCO_PE`, `padrao_nuvio.h:191`) e `bt BT_ILHA` (`movfoco_volume_raio` 0.975/0.98/0.985, `detail_troca.inc:261`) desenham o "branco da Ilha" com valores diferentes.
6. **Dois seletores de "Estilo do foco" não unificados.** `ajustes_foco_branco()` (`ajustes.c:4514`) governa `foco_papel`, `pn_foco`, `r2PlacaDesenhar`; `ajustes_player_foco` (0/1/2, `ajustes.h:338`, setado em `app.c:15292` só com player visível) governa `plrui`, `ftv_*`, `botoes.c`, `gfx_foco_pintar`, `modal21` via `GFX_MAT_FOCO`. `aiostreamsui.c:5788` também escreve `ajustes_player_foco` fora do player.
7. **`bt`/`pn_pilula` na página ignoram o Estilo do foco.** `bt_fundo` (`detail_troca.inc:241-263`) e `pn_material` no caminho de página (`padrao_nuvio.h:233-238`) não consultam `ajustes_foco_branco()`; só o caminho `pn_ilha` (`pn_foco`/`pn_placa`) o consulta (`padrao_nuvio.h:195`). O comentário do arquivo (:5-6) descreve a regra "dentro da Ilha... vale o Estilo do foco".
8. **`pn_ilha` só é ligado em 3 funções** (`travaespera.inc:67,100`, `travanova.inc:202`); as demais chamadas `pn_botao/pn_pilula` em Ilha/folhas usam o caminho de página.
9. **Interruptores em seis formas.** 64x36 (`pn_chave`), 58x32 (`ftv_chave`, `folhaplr.c:78`), 56x32 (`pgInterruptor`, `ajustes_tri_pagina.inc:1272`), 52x30 (`r2Valor`, `ajustes_ui_interruptor`, `acChaveDes` via chamadores), com knob 28 / 24 / 26 / 22 / 24 e insets 4 / 4 / 3 / 4 / 3.
10. **Altura de linha de lista.** `PN_LINHA1 64`/`PN_LINHA2 84` (`padrao_nuvio.h:80-81`), `R2_LN_H 64` com passo 66 (`ajustes_r2.inc:14-15`), `AC_LN 80`/`AC_LP 92` (`ajustes_cena.h:13-14`), `PS_LINHA` 80/70, `PS_CAMPO` 84, `PS_FUNC` 62 (`ajustes_r2_servicos.inc:97`), `AVD_LINHA 73` (`avisos.c:1624`).
11. **Raio da placa de foco de linha/cartão.** `PN_CARTAO_R 24`, `r2PlacaDesenhar` 16 (`ajustes_r2.inc:277`), `TF_R_LINHA 16`, `AC_R 26`, linha `acLinha` 20, `ftv_viva_luz` 24 (`folhaplr.c:122`), `NV_R_TILE 20` (Dock/teclas).
12. **Abas/segmentados com alturas e texto diferentes.** `pn_aba`/`bt BT_ABA` 44, `TXT_CB_20B`; `plrui_seg` item 44 (leve 48) com `TXT_ILHA_SEG` 19 bold (leve `TXT_AJ_SEG` 20 bold); `aj2Seg` 63 (itens 53); `ftv_abas` altura do chamador, `TXT_G23B`/`TXT_G22M`.
13. **Comentário versus valor.** `TXT_AJ_SEG` comentado "19/600" em `text.c:673` mas definido `{ 20, PESO_BOLD }`; `TXT_G21B` comentado "21 / 600" em `text.h:106` e definido `PESO_BOLD` em `text.c:686`.
14. **Mesmo botão "Dispensar/Desfazer" em dois drawers.** `dkPilula` (pílula `F4F5F7`, `avisos.c:1733`) para confirmação e `dp_acao` (degradê `FFFFFF→ECEDF0`, `dockpapel.h:41`) para a linha; ambos 21 px de texto mas com tintas `AVD_TINTA` (hex 10,18,28; `avisos.c:1724`) e `NV_C_DOCK_TINTA` (hex 101828; `nv_tokens.h:318`) definidos em dois lugares.
15. **Funções citadas no pedido que não existem como drawer.** `tfLinha` aparece só em comentário (`folhatv.h:4`); a linha da folha é feita por `tfFoco(TFF_LINHA)` + `tfTexto/tfIcone`. `ftv_linha` (`folhaplr.c:30`) só desenha o foco (a linha em si é do chamador).
16. **Dois scrubbers.** `plrui_barra` (6/10 px, degradê prata→branco, `plrui.c:476`) e `osdnBarra` (4 px +70%, cor `F6F6FA`, `player_osd_novo.inc:124`); o segundo só na TV, filme/série (`osdNovo()` `player_osd_novo.inc:50`).
17. **Selos/chips sem componente único.** Há pelo menos 13 funções locais `chip/selo` (lista em §5) além de `badge_desenhar`.
