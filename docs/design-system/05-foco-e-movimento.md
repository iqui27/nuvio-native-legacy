# 05 · Foco e movimento (como está no código)

Snapshot: `integracao/2.1` @ `399fe1e0e`, lido em `src/` e `docs/`. Todos os caminhos `arquivo:linha` são relativos a `src/`, salvo `docs/...`. Nada aqui é proposta; "(cálculo)" marca número que não está escrito no código e foi derivado dos parâmetros que estão.

## Resumo

1. Existem cinco famílias de foco desenhadas por funções diferentes: placa branca (pn_foco, foco_papel, plrui_foco_claro, gfx_foco_pintar, fluxo00_papel), vidro branco 17% (o "Discreto" de cada uma), acetinado na cor da arte (botões do Cinema B/Home), cartaz que sobe com sombra (bt_ergue, gfx_vidro_elevacao) e anel (gfx_anel_fora, ainda usado em Ilha, avatar, teclado, login).
2. "Estilo do foco" (Claro 0, Discreto 1, padrão Claro) vale para Ajustes, folhas, teclado, Dock, Perfil e player; não vale para cartazes da Home, botões acetinados (bt), Cristal/Projeção nem pontos do destaque. "Foco na cor de destaque" (`ajustes_foco_acento`) retorna sempre 0.
3. Crescimento do cartaz em foco tem sete números diferentes em uso (1,06; 1,08; 1,10; 1,3 do Palco; 0,08; 0,09; 0,14), cada um em um lugar; `FOCO_ZOOM = 0.08` é o da Home, Detalhe, Busca, Biblioteca (0,08 próprio) e Farol.
4. Movimento tem 4 camadas de mola: `anim_mola` (1ª ordem, K), `anim_mola2`/`NV_MOLA2_SCROLL` 11,5 (crítica), `NvCurva` (`NV_MV_*`, w/ζ) e `mov_mola` (ilha, w/ζ). Reduzido = `valor[AJ_ANIM]==1`, lido uma vez por quadro em `app.c:11850`; todo fade reduzido é 120 ms, mas com 12+ nomes diferentes.
5. 4 `NV_MV_*` e 2 tokens (`NV_MOTION_MENU_REST_MS`, `NV_HOLD_OK_MS`) não são lidos fora do header; há duplicatas literais das molas (22/0,72; 20/0,86; 26/0,5; 38/1) fora das constantes. A seção final lista 20 divergências.

---

## 1. Estilos de foco

Ordem: o desenhista, a receita exata, onde é usado (contagem = arquivos que chamam, incluindo a definição).

### 1.1 Placa branca ("Claro")

Todas abaixo desenham a mesma ideia (placa clara com sombra), mas com valores ligeiramente diferentes.

| Desenhista | Receita (cores e geometria) | Cresce | Arquivos |
| --- | --- | --- | --- |
| `pn_foco(r, raio, a)` `padrao_nuvio.h:189` | Sombra larga `gfx_sombra_caixa_sob(r, raio, 0, 12, 30, NV_C_PN_SOMBRA_LARGA 0x0000006B)` e justa `(0, 2, 6, NV_C_PN_SOMBRA_JUSTA 0x0000004D)` (só se `!gfx_efeitos_minimos`); degradê vertical `NV_C_QR_PAPER #FFFFFF` → `NV_C_PN_FOCO_PE #ECEEF2`; com `pn_toque` mistura cada ponta até `NV_C_PN_FOCO_APERTO #DDE0E6`; no OK a placa encolhe `pn_maior(r,-4,-4,pn_toque)` (só sem `pn_pose`); brilho `pn_brilho` só se `raio >= r.h/2` | por quem chama: `pn_maior` 4 px/lado botão, 5 px cartão (`padrao_nuvio.h:145`); `pn_pose` sobe 2,5 px | 9 (Perfil, Diário, Travas, Perfil/mes, Conquistas…) |
| `pn_placa` `padrao_nuvio.h:212` | repouso `NV_C_GLASS_SEG_ON`/`GLASS_CHIP` (com vidro) ou `SOLID_SEG_ON`/`SOLID_CHIP` (sem vidro) que some com `1-f` (só Claro), por cima `pn_foco(a·f)`; `f` passa por `pn_luz` | — | 7 |
| `foco_papel(r, raio, a)` `fluxo00_ui.h:43` | degradê `NV_C_TEXT_PRIMARY #FFFFFF` → `NV_C_AJ_FOCO_CLARO_2 #ECEEF2`; sem sombra própria | — (o item cresce por `tfCresce`) | 14 (Ajustes, folhas, teclado, popup) |
| `fluxo00_papel` `fluxo00_ui.h:32` | degradê `#FFFFFF` → `NV_C_P8_MANAGE_FOCUS_B #E5E7F1` | — | 7 (login, perfis, PIN) |
| `plrui_foco_claro` `plrui.c:100` | `gfx_sombra_caixa(r, raioPx, 0, 12, 30, 0.42·a·255)` + `plrui_superficie(…1.0,a, 0.925,a)` (degradê de 1,0 a 0,925; `claraHdr` soma +0,008 em g e +0,023 em b quando c<1 e trunca para inteiro `plrui.c:80-84`) | — | folhaplr.c:31,122; plrui.c:136,197 |
| `gfx_foco_pintar` com `ajustes_player_foco==1` `gfx.c:4813` | `gfx_sombra_caixa(r, raio·r.h, 0, 12, 30, 0.42·k·255)` (salvo `gfx_foco_sem_sombra`) + `gfx_cor` chapado `NV_C_AC_GRAFITE` = `#F3F5F7` (o nome do token diz grafite; o valor é quase branco) | — | 7 (ctxmenu, faixas, detmais, plrui, aiostreamsui, gfx) |
| `fluxo00_campo` / `fluxo00_elevar` / `fluxo00_luz` `fluxo00_ui.h:67,78,83` | sombra `NV_C_FLOW00_SHADOW (#0000005C)` dy 9 blur 20 + brilho `NV_C_P8_MANAGE_GLOW (#CEDBFF33)` dy 3 blur 32; `campo` ainda leva degradê `#525467`→`#313341` (`NV_C_FLOW00_FOCUS_A/B`); "o foco do Fluxo 00 não tem aro: a peça acende e sobe" | — | 4/4/6 |
| `foco_tinta()` `fluxo00_ui.h:42` | tinta sobre a placa: Claro `NV_C_AJ_FOCO_TINTA #0B0C0E`, Discreto `NV_C_TEXT_PRIMARY` | — | — |

Tinta sobre a placa branca nos botões de Perfil: `pn_tinta_foco` Claro `NV_C_GLASS_BG #0B0C0E`, Discreto `NV_C_GLASS_FG #F3F2EF`; apoio `NV_C_PN_TINTA_2 #0B0C0EB8` / `NV_C_GLASS_FG_88` (`padrao_nuvio.h:130-131`). Ícone assinado com a cor de destaque só no Claro e só se o acento tem croma `> .08` (`padrao_nuvio.h:138-141,124`).

### 1.2 Vidro branco 17% ("Discreto")

| Desenhista | Receita | Cresce |
| --- | --- | --- |
| `pn_foco` `padrao_nuvio.h:195-199` | `gfx_cor(branco, 0,17·a)` por cima do repouso | `pn_maior(r, 2, 2, 1)` = **2 px** por lado |
| `foco_papel` `fluxo00_ui.h:49-51` | `gfx_cor(1,1,1, 0,17·a)` | **4 px** por lado (`raio+4`) |
| `gfx_foco_pintar` com `ajustes_player_foco==2` `gfx.c:4820` | `gfx_cor(1,1,1, 0,17·k)` | `4·F` px por lado |
| `pilulaFoco` `plrui.c:191-193` | idem 0,17 | 4 px por lado |
| item de folha/player (`ftv_item_ini`, `plrui_foco_lista_f`) | o item cresce `plrui_cresce`: `min(32/w, 0,06)` por `f`, os outros apagam: `PLRUI_APAGADO 0,70` (`plrui.h:49`), `FTV_APAGADO 0,52` (cartão, `folhaplr.c:52`); sombra vazada do cartão `0,70·a` `folhaplr.c:36` | até 6% / 16 px por lado |
| `tfCresce` (folhas TV) `folhatv.h:292-296` | Discreto: `1 + min(0,06, 32/maior_lado)·v`; Claro: botão `min(0,06, 10/m)`, linha larga (`w>300 && h<160`) 0 | — |
| Dock `salvospainel.c:5822,5829` | Discreto: demais linhas −30% de opacidade, `+min(0,06, 32/w)·x` de escala | — |

### 1.3 Material acetinado (botão da página, aba, Cinema B, Home hero)

Desenhista: `movfoco_acetinado_rotulo` `movfoco.h:183`, via `bt_fundo` `detail_troca.inc:241` e `pn_material` `padrao_nuvio.h:226` (fora da Ilha). `padrao_nuvio.h:3-6` diz que botão e aba da página são "os mesmos do Cinema B" e que ali o foco **não** obedece "Estilo do foco".

* Repouso: vidro escuro `NV_C_SENSE_VEU #050608` a 0,30·q, mais branco a `0,10 + 0,10·sel` (`padrao_nuvio.h:235-236`, `detail_troca.inc:259-262`, `FUMO={0,02;0,024;0,03}`) e fio de luz `movfoco_fio(r, 0,17, (1-f)·a)` (4 faixas, `ATE={1;0,62;0,38;0,18}`, `PESO={0,14;0,20;0,28;0,38}`, `movfoco.h:171-180`).
* Foco: sombras `gfx_sombra_caixa(0,16,36, preto 0,55·k)` e `(0,2,5, preto 0,40·k)` (`movfoco.h:190-191`); degradê `cima→baixo` da conta `acetinado()` (`acetinado.h:55`); fio `0,26·k`; brilho que cruza uma vez: `t=(s-0,09)/0,9`, faixa de meia largura 80, pico `q=0,20`, só em botão com `w > 1,4·h` e fora de reduzido (`movfoco.h:205-215`).
* Conta `acetinado(r,g,b,clara,viva)` `acetinado.h:15-84`: OKLCH, `ACET_FORCA 0,88`, `ACET_TETO 0,22`; cor viva (logo/arte, C≥0,04): matiz 70-115° = claro (cima 0,89, baixo 0,845, tinta `21,22,26`), resto forte (cima 0,545, baixo 0,49, tinta branca); cor sem croma: escuro `L=0,52`, `C=min(C·0,86;0,15)`; claro `L=0,86` (cinza 0,74-0,955 se `C<0,02`), `C=min(C·0,78;0,095)`; `cima = L+0,018`, `baixo = L−0,022`.
* Dentro da Ilha (`BT_ILHA`): `movfoco_volume_raio` `movfoco.h:221`: degradê branco (claro 0,13), sombra `(0,8,22, 0,30·k)` (`detail_troca.inc:261`), anel superior, brilho 55/110.
* Abas: só a pílula acende (`k·a`), seleção `0,15·sel` branco (`padrao_nuvio.h:233`).
* Uso: `movfoco_acetinado` 8 arquivos; `bt_fundo` 8; `pn_pilula` 5.

### 1.4 Cartaz que sobe (lift) e elevação de vidro

* `bt_ergue(r, raio, f, escala, a)` `detail_troca.inc:228-237` + `bt_fio` (`movfoco_fio_imagem` `movfoco.h:244`: fio nas 4 faixas, `PESO={0,05;0,07;0,10;0,14}`, reflexo cruza uma vez, `q=0,30·a`, largura `min(160, 0,6·w)`): escala `1+(escala-1)·m->x`, sobe `MOVF_SOBE_PX 2,5` (`bt_pose` `:221-224`), chega 9 px (`bt_lado`, `MOVF_LADO_PX`) do lado da seta, afunda `MOVF_TOQUE 0,93` no OK, sombras `(0,16,36, 0,55·k)` e `(0,2,5, 0,40·k)`. Escalas passadas: `MOVF_CARTAZ 1,08` (vitrine, filmocb, cinemablista, cinemab, corrida), `MOVF_BOTAO 1,06` (cena), `MOVF_FOCO_ROSTO 1,16` (rosto). 9 arquivos.
* `gfx_vidro_elevacao(r, foco, a)` `gfx.c:8683-8693` ("Glass UI 2.0"): sombra preta difusa `s = r ± 44 px, caída 18 px`, alfa `0,82·f·a`, `gfx_sombra_sob` (não pinta onde a superfície tapa). Desligada no desktop (`layout_desktop_ativo`). É o foco padrão do cartaz na Home TV: `foco_anel()` em TV só chama isto (`focoprof.h:38-42`, "sem aro, nem no acento nem branco"). 12 arquivos.
* `foco_zoom(r,f)` `focoprof.h:20-25`: cresce `0,08·f` (desktop `0,025`) em torno do centro.
* `gfx_cartaz_tv` `gfx.c:8624-8631` = `gfx_vidro_elevacao`.
* `gfx_cartao_foco_vidro` `gfx.c:7637`: com vidro, painel `gfx_vidro_painel(r, raio, 0,45, alfa)` + anel 3 px `0,96·f`; sem vidro, halo 0,38·h, véu e brilho de topo. 2 arquivos.

### 1.5 Anéis, linhas cinza, pontos

| Estilo | Receita | Onde |
| --- | --- | --- |
| Anel `gfx_anel_fora(peca, raio, folga, esp, cor)` `gfx.c:7624` | concêntrico: rect cresce `g = folga+esp`, raio px cresce `g` | `NV_FOCUS_RING_W 3` (`nv_tokens.h:96`): `avatar_studio.c:584` (folga 3), `ilha.c:664-666` (anel `NV_SP_ICON_LABEL`, `NV_C_TEXT_PRIMARY`), `teclado.c:2633,2706`, `login.c:1590`, `resolver.c:1946` (`NV_C_GLASS_FG`), `ctxmenu.c:2986`. `gfx_anel_fora` aparece em 39 arquivos. |
| Anel de acento no desktop `foco_anel` `focoprof.h:28-34` | `2/gfx_escala()` px, acento, `0,4·f·a`, só com `layout_desktop_ativo && !ponteiro_mouse` | desktop |
| `NV_ANEL_FOCO 4,0` `layout.h:727` | folga do anel/cartaz | `vertudo.c:3323` |
| Linha cinza `plrui_foco_cinza` `plrui.c:105` | sombra `(0,14,32, 0,45·a)`; degradê `#53555B → #434549` | `pausao_tv.inc:263,282` |
| Linha de Dock `focolinha_pintar` `focolinha.h:7` | degradê `#676D7D → #5D6271`, igual em Vidro e Sólido, sem fio | `colecaopag.inc:1368` |
| Anel de linha `NV_C_GLASS_ROW_FOCUS #FFFFFF1F` / `NV_C_SOLID_ROW_FOCUS #2B2D34` | fundo de linha em foco (vidro/sólido) | `home.c:8576` (anel 1 px no cartão de estúdio), `aiostreamsui.c:3131`, `srvsetup_folha.inc:220` |
| Placa de foco do material `GFX_MAT_FOCO` `gfx.c:8554-8580` | TV (`focoNoAcento()` = `!layout_tv_ativo()`): `gfx_cor NV_C_GLASS_FG`; fora da TV: sombra do acento `NV_C_ACCENT_GLOW #D93FB559` + `gfx_cor` no acento; padrão de acento `NV_C_ACCENT #D93FB5` (a "pílula magenta" antiga) | só fora da TV chega ao magenta |
| Pontos do destaque `desenhaPontosHero` `home.c:6348-6376` | marca 12×3 px de passo 23; ativa 21×6 (`f` por `foco_vivo`); em repouso `NV_C_GLASS_FG` a `NV_C_GLASS_FG_38`; ativa degradê acetinado clareado (`cima` 72%, `baixo` 54% para `GLASS_FG`); máx. 12 pontos | não depende de "Estilo do foco" |
| Chave `pn_chave` `padrao_nuvio.h:301` | 64×36, bolinha 28; tinta `pn_tinta`, interior `GLASS_BG`→`QR_PAPER` (Claro) | Perfil |

### 1.6 Acabamento dos cartões (Home): `ajustes_cartao_acab()` + `gfx_home_estilo`

`gfx_home_estilo = ajustes_cartao_acab() + 1` a cada quadro (`home.c:12709`; declaração `gfx.h:1291-1292`, padrão 1 `gfx.c:10875`).

| Valor | Nome (`ajustes.c:1147`) | O que desenha |
| --- | --- | --- |
| 0 (1) | Padrão | arte + `gfx_vidro_elevacao` + crescimento `FOCO_ZOOM`; ajuda: "arte com sombra no foco" (`ajustes.c:11390`) |
| 1 (2) | Cristal | `gfx_cristal(r, tex, asp, raio, f, base, lado, ancY, varre, a)` `gfx.c:10885`: textura desfocada (`gfx_desfocado(tex,"cristal")`), reflexo que varre a cada 7000 ms durante os primeiros 1500 ms (`t=ms%7000/1500`, posição `t·1,9−0,7`, `gfx.c:10905-10907`), desligado em Reduzidas, `GFX_CRISTAL` com `ancY` 0,5/0,3/0,12 conforme o cartão (`home.c:8584,9383,10109`) |
| 2 (3) | Projeção | Cristal + `brilhoGuardar` com a luz da arte caindo embaixo (`home.c:11702,11885,12073`) |

---

## 2. Ajustes que mudam o foco

Padrão = `ajustes_ux_padrao.inc` compilado (leitura posicional com enum; confirmado por compilação à parte), exceto onde indicado.

| Ajuste | Rótulo e valores | Padrão | Leitura | Obedecem | Ignoram |
| --- | --- | --- | --- | --- | --- |
| **Estilo do foco** `AJ_FOCO_ESTILO` | `ESC("Estilo do foco", V_FOCO_ESTILO, 2)` `ajustes.c:2309`, `{"Claro","Discreto"}` `ajustes.c:1125` | 0 Claro (`ajustes_ux_padrao.inc:332`) | `ajustes_foco_estilo()` `ajustes.c:4513`; `ajustes_foco_branco()` = Claro `:4514`; no player `ajustes_player_foco = 1 + estilo` só com `layout_tv_ativo` (`app.c:15292,15488`, `aiostreamsui.c:5788`) | `pn_foco/pn_placa/pn_tinta*/pn_chave/pn_sinal` (`padrao_nuvio.h`), `foco_papel/foco_tinta` (Ajustes, folhas, teclado `tecladocel.c:397`, `ajustes_r2*.inc`, `ajustes_guia_tv.inc:685,691`), `tfCresce` (`folhatv.h:294`), Dock `salvospainel.c:5822-5997`, `avisos.c:1792`, `sensepecaui.inc:288`, `ajustes_sense.inc:117`, `ajustes_cena.h:147`, todos os `plrui_*`, `gfx_foco_pintar`, `folhaplr.c`, `ctxmenu`, `faixas`, `detmais`, `player_opcoes_tv.inc:315` e `player.c:14296` (alterna no menu do player) | botões `bt/bt_fundo/pn_material` fora da Ilha (acetinado), `bt_ergue`, foco do cartaz da Home (`focoprof.h`), Cristal/Projeção, pontos do destaque, `fluxo00_papel`; texto de ajuda: "Ajustes, folhas e teclado" (`ajustes.c:11418`) |
| **Foco na cor de destaque** `ajustes_foco_acento()` | — | sempre 0 (`ajustes.c:4510`; `ajustes.h:327`: "o foco tingido saiu") | lido em ~13 arquivos (`gfx.c`, `guia*.c`, `tintafoco.h`, `canallista.c`…) mas é ramo morto | — | — |
| **Vidro** `AJ_VIDRO` ("Interface de vidro", `V_LIGA_AUTO`, 3 valores) | `ajustes.c:2050` | 2 Automático (`ajustes_ux_padrao.inc:156`) | `ajustes_vidro()` `ajustes.c:4432` (TV: `valor != 1 && (…|| !gpun_vidro_vetado()) && !SEGURO`) | `pn_placa` (chip vidro × sólido `padrao_nuvio.h:213`), `ftv_cartao` (`folhaplr.c:48`), `gfx_cartao_foco_vidro`, `movtap_ini` (desfoque, `movfoco.h:126`), `plrui_cartao`, `T21_VEIL` (0,30 vidro / 0,42 sem) | — |
| **Vidro fosco** `AJ_VIDRO_FOSCO` | `ESC("Vidro fosco", V_VIDRO_FOSCO, 3)` `ajustes.c:2135`; `{"Desligado","Ligado","Automático"}` `:1330`; ajuda: "Teste: põe a arte borrada atrás de cada painel de vidro" (`:11424`) | 2 Automático (`ajustes_ux_padrao.inc:209`) | `ajustes_vidro_fosco()` `ajustes.c:4533` (TV: `!gpun_fosco_vetado()`) | só materiais de vidro: `materialTv` (`foscoProv`, `gfx.c:8597`) e `gfx_vidro` (`chapado`, `gfx.c:8650`) | **nenhum** desenhista de foco lê este ajuste (placas, acetinado, elevação) |
| **Acabamento dos cartões** `AJ_CARTAO_ACAB` | `ESC("Acabamento dos cartões", V_CARTAO_ACAB, 3)` `ajustes.c:2495`; `{"Padrão","Cristal","Projeção"}` `:1147` | 0 Padrão (`ajustes.c:3395`) | `ajustes_cartao_acab()` `ajustes.c:4526`, só `home.c:12709` e a prévia `ajustes_tri_pagina.inc:906` | cartões da Home (`home.c`), `homem6.c:932`, `sensecard.c:252` | Detalhe, Biblioteca, Busca, Dock (não leem) |
| **Animações** `AJ_ANIM` | `ESC("Animações", V_ANIM, 3)` `ajustes.c:1963`; `{"Completas","Reduzidas","Automático"}` `:1447` | 2 Automático (compilado) | `ajustes_animacoes_reduzidas()` = `valor[AJ_ANIM]==1` `ajustes.c:4093-4096` | todo o app (ver §9) | — |
| **Borda no cartaz em foco** `AJ_BORDA_FOCO` | oculto: "2.1: focus border retired in favor of scale + elevation (#852)" `ajustes.c:9550-9551` | 0 (ligado) mas sem efeito na TV (`focoprof.h:4-6,31-37`) | — | só no desktop (`focoprof.h:28-34`) | TV |

---

## 3. Crescimento por tipo de elemento

### 3.1 Cartazes

| Constante / local | Valor | Aplicação |
| --- | --- | --- |
| `FOCO_ZOOM` `focoprof.h:17` | **0,08** (cartaz 1,08) "um crescimento só para todo cartaz em foco" (D1, 30/12/2026); desktop 0,025 `focoprof.h:23` | Home `home.c:2423,2428` (`escalaDe`; `FILEIRA_HEROI` e `FILEIRA_FICHA` = 0, `m6_ativo()` = `FOCO_ZOOM` sempre), Detalhe `detail.c:599`, `detail_rolagem.inc:441`, Busca TV `busca.c:3393` (`1+FOCO_ZOOM·f`), Farol `farolachaui.c:1677`, `farolescolhaui.c:1090` |
| `MOVF_CARTAZ` `movfoco.h:41` | **1,08** ("o FOCO_ZOOM do app") | `bt_ergue` em vitrine, filmocb, cinemablista, cinemab (`NV_R_CARD`), corrida (cartaz em pé; cena usa `MOVF_BOTAO`) |
| `BIB_FOCO_ESCALA` `biblioteca.c:478` | **0,08** (próprio, não usa `FOCO_ZOOM`) | Biblioteca `biblioteca.c:3361,5880,6026` (reduzido = 1) |
| `T21_POSTER_SCALE` `tela21.h:44` | **1,08**, sobe `T21_POSTER_LIFT = NV_FOCO_LIFT = 8 px`, sombra `NV_FOCO_SOMBRA 25`, dy 16, alfa 0,30 | `guiav5ui.c:1622` (T21 = telas 2.1: Guia v5) |
| `PN_CARTAZ` `padrao_nuvio.h:77` | **1,10**; vizinhos `PN_VIZINHO 0,70` (opacidade/luz, não escala: `gruponovo.inc:122`, `amigoperfil.c:831`) | `gruponovo.inc:117` (`1+(PN_CARTAZ−1)·f`), `amigoperfil.c:790` (cresce para baixo, topo −8·f px), `diariofita.inc:493` (vizinhos `0,82−(0,82−0,70)·foco`) |
| `NV_FOCUS_SCALE` `nv_tokens.h:97` | **1,06** (`$focus-scale`) | `posplay.c:1186`, `comecar.c:984`, `farolilha.c:46,106`, `perfisedit.c:1178` |
| `NV_FOCO_ESCALA 0,09` / `NV_FOCO_ESCALA_P 0,14` `layout.h:823-824` | cards 16:9 / posters e círculos | **sem nenhum uso** além da definição (`grep` 0) |
| `NV_PALCO_ESC` `layout.h:438` / `NV_PALCO_VIZ` `:441` | Palco: cartaz central = cartaz comum × **1,3**; vizinhos × **0,66** | `home.c:1516,2201,2661,2839,9160`; ficha lateral `NV_PALCO_INFO_W 480` + vão 36 (`layout.h:446-447`) |
| `NV_MV_FOCO_ROSTO` `motion_nuvio.h:34` | 1,15 (círculo/rosto 200 px: `cristaisui.inc:618`; Perfil/mes `perfilmes.inc:833`, 180 px) | |
| `MOVF_FOCO_ROSTO` `movfoco.h:44` | 1,16 | `bt_ergue` rosto |
| `NV_MV_FOCO_CIRCULO 1,10` / `NV_MV_FOCO_EMOJI 1,30` | 1,10 / 1,30 | só `MOVF_CIRCULO` (`movfoco.h:42`) e `MOVF_EMOJI` (`:43`) têm uso; `NV_MV_*` correspondentes não |
| T21 / Busca / outros | `busca.c:3399` sobe `NV_MV_FOCO_LIFT` (TV) ou 6 px (fora da TV) | |

### 3.2 Botões, linhas, teclas

| Elemento | Crescimento | Citação |
| --- | --- | --- |
| Botão da página (`NV_MV_FOCO_BOTAO`) | **1,06**; botão grande `pn_pilula` não escala, abre `pn_maior(r, 4|3, 2, f)` | `motion_nuvio.h:32`, `padrao_nuvio.h:264` |
| Botão e aba "parados" (`movfoco_calmo=1`) | corpo não cresce, não sobe, não salta 9 px, não empurra vizinho; o OK afunda 0,93; só rosto e emoji ainda crescem | `movfoco.h:21-25,93-95`, `detail_troca.inc:247-250` (`bt_fundo`) |
| Botão/chip/tecla da Busca (`mot_ini`) | `1+(1,06−1)·m->x`, sobe 2,5 px, vizinhos ±5 px, chega 9 px do lado da seta, não olha `movfoco_calmo` | `busca.c:2933,3110`, `motbusca.h:58-64` |
| Tecla do teclado das folhas (`tfCresce`) | Claro: `1+min(0,06; 10/maior_lado)·v`; Discreto: `min(0,06; 32/maior_lado)`; no OK `×(1−(1−toque)·min(1, 260/w))` | `folhatv.h:292-296`, `tecladocel.c:392` |
| Linha de lista | Claro: não cresce (só acende); Discreto: até 6%/16 px | `folhatv.h:290-293`, `plrui.c:131-134` |
| Cartão de folha (Claro) | 5 px por lado (`cresce`) | `folhaplr.h:3`, `folhaplr.c:58-59` |
| Botão do player (`pn_*`) | — | — |
| `NV_MV_FOCO_LIFT` | **2,5 px** sobe | 14 arquivos (`padrao_nuvio.h:173`, `folhatv.h:332`, `tecladocel.c:393`…) |

### 3.3 Vizinhos e "de onde o foco vem"

| Valor | Definição | Efeito |
| --- | --- | --- |
| `NV_MV_VIZINHO_PX 5` | `motion_nuvio.h:30` | cada vizinho se afasta 5 px do item aceso, proporcional ao `x` do aceso (`pn_vizinhos` `padrao_nuvio.h:152-160`, `mot_vizinho` `motbusca.h:68-72`, `movfoco_pose_faixa` `movfoco.h:95`, só com `calmo=0`) |
| `NV_MV_FOCO_VEM 9` | `motion_nuvio.h:29` | o foco chega 9 px do lado de onde veio a seta (`pn_vizinhos`, `motfoco_andou` `motbusca.h:23-27`, `folhatv.h:315-316`, `salvospainel.c:5467`, `ajustes_r2.inc:121` (eixo y 7 px)) |
| `NV_MV_LIMITE_V 190` px/s | `motion_nuvio.h:37` | impulso quando a seta bate na ponta (`pn_bater` `padrao_nuvio.h:42`, `motfoco_limite`, `movfoco_borda`) |
| `MOVF_LADO_PX 9`, `MOVF_VIZ_PX 5`, `MOVF_SOBE_PX 2,5`, `MOVF_BORDA_V 190` | `movfoco.h:36-39` | duplicatas literais das de `NV_MV_*` (ver §11) |
| `PN_LINHA_MAX 8` | `padrao_nuvio.h:161` | `pn_lado` guarda no máximo 8 vizinhos |
| `NV_MV_VIZINHO (20; 0,90)` | `motion_nuvio.h:19` | curva do vizinho; 5 arquivos |

---

## 4. Troca de tinta e feedback de toque

* **Cruzamento** `pn_luz(f)` `padrao_nuvio.h:134`: `u = clamp((f−0,30)/0,40)`, `u²(3−2u)`: a letra e a luz só cruzam entre f=0,30 e 0,70 ("nunca dois itens meio acesos com letra clara sobre cinza", `:132`). Tamanho anda na mola inteira.
* `pn_tinta`/`pn_tinta2`/`pn_sinal` (`:135-141`): `pn_mistura(repouso, foco, pn_luz(f))` em cada byte.
* Botão fora da Ilha: `pn_tinta_botao` mistura até `movfoco_tinta(1,1)` (`:224`). `movfoco_tinta(f, repouso)` `movfoco.h:164`: `q = suave(1,4·f−0,2)`, base `243,242,239`, op `= repouso+(1−repouso)·q`; vira "junto com a luz, não de estalo".
* Regra de não rasterizar linha a cada quadro: usa `txt_desenhar_tom` (`padrao_nuvio.h:266`) e `ftv_tinta` retorna tom 243→11 (Claro) ou 243→255 (Discreto) (`folhaplr.c:20-24`, `folhaplr.h:23`).
* **Toque**: `pn_toque` 0..1; ida `w=38 ζ=1` (sem repique), volta `NV_MV_TOQUE.w/z (26; 0,50)` (`padrao_nuvio.h:38`, `pn_passo` chamado em `app.c:11804` com janela `NV_MV_TOQUE_MS 130`); `pn_pose` escala `1−(1−NV_MV_TOQUE_ESC 0,93)·pn_toque·min(f,1)` (`:171-174`); `pn_foco` mistura as pontas até `NV_C_PN_FOCO_APERTO #DDE0E6` por `pn_toque` (`:205`) e encolhe 4 px (`:193`). A ação do OK só roda `NV_MV_TOQUE_MS` depois (`ajustes.c:13919`, `jornada.inc:114`).
* `pn_brilho` `padrao_nuvio.h:176`: cruza uma vez `NV_MV_BRILHO_MS 900` depois de `.09` s, branco `NV_C_QR_PAPER` com pico `0,85·a`, ≥ 50 px de altura e `w ≥ 1,4h`; não roda em `gfx_efeitos_minimos` ou reduzido.
* `pn_icone` `padrao_nuvio.h:241`: chute `k = 0,5·e^(−8,4t)·sin(18,2t)` por 0,6 s depois de f>0,3; ícone cresce `1+0,35k`, gira `movfoco_giro` (−50 refresh/rotate-ccw, 90 plus/aj_x, 20 timer, −16 pencil, 14 smile, 0 sliders/ellipsis/log-out, −8 padrão, `movfoco.h:274-283`); `aj_play` → `pl_play-f` com f>0,5.

---

## 5. `motion_nuvio.h`: todas as constantes

Colunas `ref` = arquivos/linhas fora de `motion_nuvio.h`; **0** = definida e não lida em lugar nenhum de `src/`.

### 5.1 Curvas `NvCurva{w, ζ}` (mola exata por passo, `nv_mola_anda` `motion_nuvio.h:48-65`)

| Nome | w (rad/s) | ζ | Significado (comentário do header) | ref (arq/linhas) | Linha |
| --- | --- | --- | --- | --- | --- |
| `NV_MV_CHEGAR` | 15 | 1 | item que aparece | 12/25 | 12 |
| `NV_MV_SAIR` | 30 | 1 | item que some, 2× mais rápido | 5/6 | 13 |
| `NV_MV_FOCO` | 22 | 0,72 | objeto que sobe ao receber foco | 15/29 | 14 |
| `NV_MV_DESFOCO` | 22 | 1 | objeto que perde o foco | 15/18 | 15 |
| `NV_MV_TOQUE` | 26 | 0,50 | OK: parte de `TOQUE_ESC`, volta a 1 | 9/12 | 16 |
| `NV_MV_VIZINHO` | 20 | 0,90 | vizinhos abrem espaço | 5/13 | 17 |
| `NV_MV_LIMITE` | 20 | 0,86 | resistência na borda | 9/15 | 18 |
| `NV_MV_ILHA_L` | 16 | 0,84 | largura da Ilha | 4/5 | 19 |
| `NV_MV_ILHA_A` | 16 | 0,86 | altura da Ilha | 3/4 | 20 |
| `NV_MV_TEXTO` | 18 | 1 | texto novo (o velho: 26, 1) | 9/15 | 21 |
| `NV_MV_RECUO` | 13 | 1 | página atrás da folha | **0** | 22 |
| `NV_MV_LENTE` | 3,6 | 1 | puxar o foco entre números | **0** | 23 |
| `NV_MV_VOO` | 10 | 0,90 | texto do campo à conversa | 3/3 (`diariofita.inc:334`, `jornada.inc:78`) | 24 |
| `NV_MV_SELO` | 18 | 0,55 | confirmação | 3/4 | 25 |

### 5.2 Escalares

| Nome | Valor | Significado | ref (arq/linhas) |
| --- | --- | --- | --- |
| `NV_MV_CASCATA_MS` | 34 | atraso entre itens | 2/3 (`motbusca.h`, `folhatv.h:96` comenta "sete atrasos de 34 ms") |
| `NV_MV_CASCATA_MAX` | 8 | itens no máximo | 2/4 |
| `NV_MV_ENTRA_Y` | 16 px | entra de baixo para cima | 15/18 |
| `NV_MV_SAI_Y` | −8 px | | 4/5 |
| `NV_MV_ENTRA_ESC` | 0,965 | | 6/7 |
| `NV_MV_FOCO_BOTAO` | 1,06 | escala do botão | 7/11 |
| `NV_MV_FOCO_CIRCULO` | 1,10 | | **0** |
| `NV_MV_FOCO_ROSTO` | 1,15 | | 3/3 |
| `NV_MV_FOCO_EMOJI` | 1,30 | | **0** |
| `NV_MV_FOCO_LIFT` | 2,5 px | sobe | 14/14 |
| `NV_MV_FOCO_VEM` | 9 px | foco vem do lado da seta | 7/9 |
| `NV_MV_VIZINHO_PX` | 5 px | | 8/13 |
| `NV_MV_TOQUE_ESC` | 0,93 | afunda | 9/10 |
| `NV_MV_TOQUE_MS` | 130 ms | a ação só roda depois do afundar | 7/8 |
| `NV_MV_LIMITE_V` | 190 px/s | impulso na borda | 8/11 |
| `NV_MV_BRILHO_MS` | 900 ms | reflexo cruza | 3/3 (`padrao_nuvio.h:178`, `motbusca.h:98`) |
| `NV_MV_REDUZIDO_MS` | 120 ms | fusão reduzida | 3/5 (`folhatv.h:549`, `guiav5_mov.inc:16,20,91`) |

Funções: `nv_mola`, `nv_mola_vai`, `nv_mola_corta`, `nv_mola_impulso`, `nv_mola_anda` (21 arquivos), `nv_cascata_ms` (10). Parada: `|x−alvo|<.0005 && |v|<.002`. Reduzido: vai direto ao alvo.

### 5.3 `NV_MOTION_*` (tokens em `nv_tokens.h:103-130`)

| Nome | Valor | ref (arq/linhas) |
| --- | --- | --- |
| `NV_MOTION_AJ_FOCO_W` | 40 | 4/4 (só `ajustes_r2_popup.inc:137`, cujo resultado `rpFx/rpFy` nunca é lido) |
| `NV_MOTION_AJ_PAINEL_W` | 18 | 4/8 |
| `NV_MOTION_AJ_POPUP_W` | 20 | 4/6 |
| `NV_MOTION_BOOT_PANEL_MS` | 1000 | 2/2 (`boot.c:109`) |
| `NV_MOTION_BREATHE_MS` | 2000 | 3/6 |
| `NV_MOTION_DWELL_MS` | 500 | 3/5 |
| `NV_MOTION_ENTER_DY` | 24 px | 25/58 |
| `NV_MOTION_EXIT_MS` | 180 | 16/29 |
| `NV_MOTION_FADE_REDUCED_MS` | 120 | **50/100** |
| `NV_MOTION_FOCUS_K` | 25 | 20/30 (`NV_MOLA_FOCO`, `NV_MOLA_DESFOCO`, `foco_vivo`, `MODAL21_FOCO_K`) |
| `NV_MOTION_GLIDE_W` | 11,5 | 16/50 (`NV_MOLA2_SCROLL`, `ANIM_BORDA_VOLTA`, `FtvViva`) |
| `NV_MOTION_ISLAND_MODAL_W/Z` | 7,5 / 0,8 | 3/4; 2/2 |
| `NV_MOTION_ISLAND_PILL_W/Z` | 10 / 0,72 | 3/3; 3/3 |
| `NV_MOTION_MENU_REST_MS` | 2000 | **0** |
| `NV_MOTION_OSD_MS` | 2500 | 2/2 (`cinemab.inc:2851`) |
| `NV_MOTION_PREVIEW_WAIT_MS` | 1500 | 2/2 (`cinemab.inc:2640`) |
| `NV_MOTION_SETTINGS_DEPTH_MS` | 320 | 6/7 |
| `NV_MOTION_SETTINGS_SCENE_MS` | 220 | 10/20 |
| `NV_MOTION_SHAKE_PX` | 12 | 6/26 |
| `NV_MOTION_SHEET_SCALE` | 0,96 | 5/5 (`T21_SHEET_SCALE`) |
| `NV_MOTION_STAGGER_MS` | 40 | 10/18 |
| `NV_MOTION_STAGGER_LG_MS` | 70 | 3/3 |
| `NV_MOTION_VEIL_K` | 9 | 13/23 (`NV_MOLA_TELA`) |
| `NV_MOTION_VEIL_SPEED_BOOT/REST` | 1,6 / 0,05 | 2/2; 2/3 |
| `NV_MOTION_VEIL_SWEEP_W` | 6 | 2/2 |

### 5.4 `NV_MOLA*` (`layout.h`, `menu.c`, `ctxmenu.c`)

| Nome | Valor | Linha | ref |
| --- | --- | --- | --- |
| `NV_MOLA_FOCO` / `NV_MOLA_DESFOCO` | `NV_MOTION_FOCUS_K` = 25 (1ª ordem, "95% em 120 ms") | `layout.h:852-853` | 49/163 ; 22/59 |
| `NV_MOLA_SCROLL` | 8,0 (1ª ordem) | `layout.h:854` | 6/10 |
| `NV_MOLA2_SCROLL` | `NV_MOTION_GLIDE_W` 11,5 (2ª ordem crítica) | `layout.h:889` | 43/83 |
| `NV_MOLA_TELA` | `NV_MOTION_VEIL_K` 9 | `layout.h:890` | 34/70 |
| `NV_MOLA_PAGINA` | 3,8 ("95% em 800 ms", casa com o web) | `layout.h:896` | 6/7 |
| `NV_MOLA_CTX_ALTURA` / `NV_MOLA_CTX_FECHA` | 14,9 / 16,0 | `ctxmenu.c:421-422` | só ctxmenu |
| `NV_MOLA_CONTA_ABRE` / `FECHA` | 14,0 / 17,0 | `menu.c:180-181` | só menu |

---

## 6. `movfoco.h`

Provê o protótipo do "foco que levanta o próprio botão" (24/12) e, no fim, o material de foco usado pelos botões do app todo (`movfoco_acetinado`, `movfoco_volume`, `movfoco_fio_imagem`, `movfoco_tinta`, `movfoco_icone`, `movfoco_giro`, `MOV_DESFOCA`).

| Símbolo | Valor | Linha | ref (arq) |
| --- | --- | --- | --- |
| `movfoco_ligado` | 1 (weak) | 20 | 1 |
| `movfoco_calmo` | 1 (weak): botão parado (dono 29/12 "o foco legal é o da hero da home") | 25 | 2 |
| `MOVF_N` | 24 itens por linha | 27 | 2 |
| `MOVF_FOCO_W/Z`, `MOVF_SAI_Z` | 22 / 0,72 / 1,00 (usado só com `calmo=0`; com calmo: **24 e 30** literais `movfoco.h:70`) | 28-30 | 3 |
| `MOVF_LADO_W/Z` | 20 / 0,86 | 31-32 | 3 |
| `MOVF_TOQUE_W/Z`, `MOVF_TOQUE` | 26 / 0,50 / 0,93 (ida: 38 / 1,0 literal `:79`) | 33-35 | 3 |
| `MOVF_LADO_PX`, `MOVF_VIZ_PX`, `MOVF_SOBE_PX` | 9 / 5 / 2,5 px | 36-38 | 3/2/4 |
| `MOVF_BORDA_V` | 190 px/s | 39 | 2 |
| `MOVF_BOTAO`, `MOVF_CARTAZ`, `MOVF_CIRCULO`, `MOVF_EMOJI`, `MOVF_FOCO_ROSTO` | 1,06 / 1,08 / 1,10 / 1,30 / 1,16 | 40-44 | 8/7/4/2/5 |
| chute do ícone | `kv += 9`; mola `20 / 0,42` (`:66,74`) | — | — |
| `movfoco_passo` / `_borda` / `_pose_faixa` | `Juntos` (`juntosplateia.inc`, `juntosfolha.inc`) | 57,82,87 | 3 arquivos |
| `MOV_DESFOCA(raio, alfa)` | desfoque sem FBO: 1, 5, 9 ou 17 amostras por `raio` (<0,35→1; <2→5; <4→9; resto→17; sem vidro máx. 5) `:125-126` | 120-141 | 2 |

---

## 7. Molas e helpers

| Helper | Tipo / parâmetros | Definição | Quem usa |
| --- | --- | --- | --- |
| `anim_mola(atual, alvo, dt, K)` | 1ª ordem `atual+(alvo−atual)(1−e^(−K·dt))`; reduzido → alvo | `anim.h:53` | 94 arq/307 linhas; foco da Home, player (`player.c:10480,10520`) com `NV_MOLA_FOCO/DESFOCO` |
| `anim_mola_exata(x,v,alvo,dt,w,ζ)` | 2ª ordem exata; `ζ≥0,999` crítica | `anim.h:72` | `FtvMola`, `plrui_foco_lista` (`plrui.c:155`: 22/0,72 literais) |
| `anim_mola_ilha(v,x,alvo,dt,w,ζ)` | passos semi-implícitos de 1/240 s; teto dt 0,05 | `anim.h:90` | via `mov_mola` |
| `anim_mola2(v,atual,alvo,dt,w)` | crítica, sem overshoot (clampa ao passar), teto dt 0,05; `anim_inversao_continua=0` zera v ao inverter | `anim.h:143` | 57 arq/139 linhas: rolagens (`NV_MOLA2_SCROLL`), `NV_MOTION_AJ_*_W`, `PLR_BUSCA_MOLA` |
| `anim_rampa(p, alvo, dt, ms)` | linear em ms; reduzido → alvo | `anim.h:192` | 51/88 |
| `anim_atraso` | primeiros 8 itens escalonam | `anim.h:202` | — |
| `anim_borda_*` | ida `ANIM_BORDA_IDA 32` (~90% em 70 ms), volta `NV_MOTION_GLIDE_W` | `anim.h:245-246` | — |
| `mov_mola` / `mov_mola_assenta` | ilha, assenta em `<0,0015 && |v|<0,02`; reduzido → alvo | `movimento.h:31,37` | Dock, Perfil, Ilha |
| `MOV_PILULA` (10; 0,72), `MOV_MODAL` (7,5; 0,8), `MOV_CORPO` (10; 1), `MOV_FOLHA` (16; 0,85), `MOV_SAIR` (30; 1) | pares w, ζ | `movimento.h:20-28` | `MOV_PILULA/MODAL/CORPO` 8 arq. (`modal21.c`, `salvospainel.c`, `biblioteca.c`…); `MOV_FOLHA`/`MOV_SAIR` **sem uso** fora de `movimento.h` (grep 0) |
| `foco_vivo(dono,item,focado)` | 1ª ordem `v += (alvo−v)(1−e^(−K·dt))`, K = `NV_MOTION_FOCUS_K` 25; dt ≤ 0,1; assenta a 0,004; nasce assentado se a lista acabou de aparecer; reduzido ou `dt≤0` → direto | `focovivo.h:54-80` | 66 arq/280 linhas |
| `foco_vivo_k(…, mola)` | mesma com K explícito: 16 (`trailer.c`), 9 (`NV_MOTION_VEIL_K`: farolachaui, filmocb, `arteChega`), 15/18/25 (`colecaopag.inc`), `MODAL21_FOCO_K` 25 | `focovivo.h:54` | 14 arq |
| `pn_vivo(dono,item,focado)` | `foco_vivo` + mola 22 / 0,72 subindo, 22 / 1 descendo (`pn_anda`) | `padrao_nuvio.h:59,50` | Perfil: `travaespera`, `diariofita`, `travasperfil`, `perfilmes`, `pessoas`, `gruponovo`, `travanova`, `diarioui`, `trilhas`, `perfil`, `companionui`, `grupoui` |
| `pn_anda` | `NV_MV_FOCO` subindo, `NV_MV_DESFOCO` descendo; reduzido direto; reinicia `pn_idade` ao chegar | `padrao_nuvio.h:50` | `pn_vivo` |
| `pn_passo(apertado, dt, reduzida)` | `pn_toque` 38/1 ida, 26/0,5 volta; `pn_lim*` com `NV_MV_LIMITE` | `padrao_nuvio.h:33` | `app.c:11804` |
| `FtvMola{x,v}` `ftv_foco` | `NV_MV_FOCO` / `NV_MV_DESFOCO` via `anim_mola_exata` | `folhaplr.h:10`, `folhaplr.c:12-18` | folhas do player (`folhaplr.c`, `streams_tv.inc`, `faixas_estilo_tv.inc`, `faixas_folha_tv.inc`, `pessoa_tv.inc`) |
| `ftv_viva_passo` | `FtvViva`: linha abre com `anim_mola_exata(…, NV_MOTION_GLIDE_W, 1)`; rolagem `anim_mola2_reduzida` GLIDE | `folhaplr.c:104,118` | Episódios, Cenas, Fontes |
| `NvMola` (`nv_mola_anda`) | veja §5.1 | `motion_nuvio.h` | 21 arq: Busca (`motbusca.h`), Guia v5 (`guiav5_*.inc`), Ajustes (`ajustes_r2*.inc`), teclado (`tecladocel.c`), Diário, Jornada |

---

## 8. Durações nomeadas (ms)

| Nome | ms | Local |
| --- | --- | --- |
| Fade de saída `NV_MOTION_EXIT_MS` | 180 | `nv_tokens.h:110` |
| Entrada de tela T21 `T21_ENTER_MS` / saída `T21_EXIT_MS` | 320 / 180 (`NV_MOTION_EXIT_MS`) / stagger `T21_STAGGER_MS 28` | `tela21.h:64-67` |
| Folha: abre/fecha `F07_T1_ABRE_MS` / `F07_T1_FECHA_MS`; porta→página `F07_T01_MS` | 320 / 180 / 500 | `f07_motion.h:18-20` |
| Cena de Ajustes `NV_MOTION_SETTINGS_SCENE_MS` / profundidade `…DEPTH_MS` | 220 / 320 | `nv_tokens.h:121-122` |
| Troca de conteúdo de modal `MODAL21_TROCA_MS` | 200 | `modal21.h:279` |
| Menu abre/fecha `NV_MENU_ABRIR_MS` / `FECHAR_MS` | 230 / 150 | `menu.c:182-183` |
| Voo Ilha `NV_ILHA_VOO_MS`, pulso `NV_ILHA_PULSO_MS`, silêncio | 560 / 320 / 1200 | `ilha_voo.h:31,33,91` |
| Pílula do relógio recolher / resposta cresce (Sense) | 360 (`SP_MOV_PILULA_MS`) / 460 (`PC_CHEGA_MS`) | `salvospainel.c:605`, `sensepecaui.inc:22` |
| Troca de texto no mesmo lugar | sai 80 / entra 160 / corrida 0,12 s | `detail_troca.inc:62-64` |
| Destaque da Home | intervalo 7000; fade 220; repouso 220; espera 600 | `layout.h:590,606,621,646` |
| Hero: desliza / luz / fusão; pré; cartão assenta | 520 / 760 / 480; 3000; 300 | `home.c:929,932,934,809,995` |
| Palco | move 340, start 40, texto 200 (atraso 80) | `layout.h:448-451` |
| Escalonado `NV_MOTION_STAGGER_MS` / `_LG_MS` | 40 / 70 | `nv_tokens.h:125-126` |
| Cascata `NV_MV_CASCATA_MS` (máx. 8) | 34 | `motion_nuvio.h:27` |
| Respiração, dwell, boot, preview, OSD | 2000 / 500 / 1000 / 1500 / 2500 | `nv_tokens.h:106-108,120,119` |
| Brilho que cruza `NV_MV_BRILHO_MS` | 900 | `motion_nuvio.h:42` |
| Órbita de episódios `NV_EO_STEP_MS` | 650 | `nv_tokens.h` ($eo-step-ms) |
| Curvas de Bézier da Folha F07 | `B(.2,.8,.2,1)`, `expo(.16,1,.3,1)`, `saída(.4,0,1,1)`, `rev(0,0,.6,1)` | `f07_motion.h:8-12` |
| Player: curva abre/fecha | `NV_MOTION_SETTINGS_DEPTH_MS` / `NV_MOTION_EXIT_MS` | `plrcurva.h:12-13` |
| Fusão de tela reduzida | `FUSAO_REDUZIDA_MS` 120 | `fusao.h:8` |

### 8.1 Segurar OK

| Nome / literal | Valor | Local |
| --- | --- | --- |
| `NV_HOLD_MS` | **700** (25 arquivos, 72 linhas): menu do cartaz (Home), Biblioteca, Spotlight, Resolver, Dock, avisos, `ponteiro_ok_longo`, Back longo `home.c:5381` | `layout.h:231` |
| `NV_HOLD_OK_MS` | 520 (`$hold-ok-ms`) | `nv_tokens.h:98`; **nenhuma leitura** |
| Literais de segurar | início da barra a 150 ms (`home.c:346,12136`, `biblioteca.c:8272`: `(okHold·700−150)/(700−150)` ou `/120`), 160 ms (`salvospainel.c:5857`), +120 ms de folga no teste (`main.c:702,762`), PageUp 820 ms (`main.c:762`), `NV_MV_TOQUE_MS 130` entre OK e ação | |
| Comentário `layout.h:225-230` | a Home usava 110 ms, o Detalhe esperava 500; valor unificado em 700 | |

### 8.2 Rampas de rolagem

`NV_MOLA2_SCROLL` 11,5 rad/s (metade do caminho em 146 ms, `layout.h:882-888`); `NV_MOLA_SCROLL` 8,0 (1ª ordem); `NV_MOLA_TELA` 9; `NV_MOLA_PAGINA` 3,8; `PLR_BUSCA_MOLA = NV_MOLA2_SCROLL` (`player.c:477`); `ANIM_BORDA_IDA 32`.

---

## 9. Movimento reduzido

* Detecção: `ajustes_animacoes_reduzidas()` = `valor[AJ_ANIM]==1` (`ajustes.c:4093-4096`), opção "Reduzidas"; "Automático" (padrão) não reduz. `app.c:11850` grava `anim_politica_reduzida` uma vez por quadro (`anim.h:23`, "vale para TODA mola e rampa"). Telas refazem a pergunta por conta própria: `reduzido()` (`folhaplr.c:11`), `bibReduzido`, `playerAnimReduzida`, `cpRed`, `mn_red`.
* Efeito nas primitivas: `anim_mola`, `anim_mola2`, `anim_mola_exata`, `anim_mola_ilha`, `mov_mola`, `nv_mola_anda`, `anim_rampa`, `anim_atraso`, `anim_borda_*` vão direto ao alvo; `foco_vivo_k` força K=0 (`focovivo.h:57`); `movfoco_pose` volta pose 1,0 (`movfoco.h:92`); `pn_passo` zera `pn_toque/pn_lim*` (`padrao_nuvio.h:36`); `pn_bater`, `motfoco_*` e `movfoco_borda` não armam; brilhos (`pn_brilho`, `movfoco_*`) e varredura do Cristal não rodam.
* Exceção: fusão que não é foco roda também em reduzido: `arteChega` zera a política por um instante (`detail_troca.inc:53-55`), `cbRampa` troca o tempo por 120 ms (`:36`).
* Nomes da duração de 120 ms: `NV_MOTION_FADE_REDUCED_MS` (`nv_tokens.h:111`, 50 arquivos), `NV_MV_REDUZIDO_MS` (`motion_nuvio.h:43`), `F07_REDUZIDO_MS` (`f07_motion.h:21`), `FUSAO_REDUZIDA_MS` (`fusao.h:8`), `PG_RED_MS` e `PG_SAI_MS` (`ajustes_tri_pagina.inc:47-48`), `TU_RED_MS` (`travaui.c:221`), `SP_MOV_REDUZIDO_MS` (`salvospainel.c:607`), `TROCA_REDUZIDA_MS` (`app.c:15013`), `ABRECINE_DEMORA_FADE_MS` (`abrecine.h:15`), `GRUPOUI_RED_MS` (`grupoui.h:31`), `COMPUI_T8_RED_MS` (`companionui.h:51`), `HUB_MV02_RED_S 0,120` (`aiostreamsui.c:221`); literais 120: `homeluz.c:80`, `ctxmenu.c:3435`, `ajustes_ux_v2.inc:31`, `biblioteca.c:4338,4526`, `agendatv.inc:754`, `juntosplateia`/`juntosui_player.inc:1779`, `pausao.c`, `central.c`, `guia.c:5849`, `senseui.c`. Fatias da mesma: `0,4·` / `0,5·` / `0,6·` / `0,65·` de 120 (`ilha.c:3925,3974`, `estatvivoui.c:1160-1164`, `senseui.c:3049-3050`, `detail_troca.inc:77`).
* Valores que não são 120 em reduzido: `REDUZ_TROCA 0,34` (`ilha.c:211`), `COMPUI_T8_RED_M_MS 60`, `HUB_MV02_RED_S`.

---

## 10. `docs/ui-direto/MOVIMENTO.md` × código

Fonte única: `docs/ui-direto/MOVIMENTO.md` (22/12/2026; referência 2.0.8). Não existem `docs/motion/` nem `DESIGN.md` no snapshot, embora `padrao_nuvio.h:1`, `anim.h:67`, `motbusca.h:1` e `docs/plans/build-final/PLANO-MOTION.md` os citem. Outros docs de motion: `docs/plans/build-final/PLANO-MOTION.md`, `docs/fluxos/FLUXO07-AUDITORIA-UX-MOTION.md` (não rastreados aqui).

| # | Regra (resumo) | Cumpre? | Evidência |
| --- | --- | --- | --- |
| 1 | Foco acende no lugar: valor 0..1 por item (`foco_vivo`, `NV_MOTION_FOCUS_K`); nada viaja | **Sim, no mecanismo**: `foco_vivo` e `pn_vivo` guardam um valor por item; a placa do Dock/Ajustes lê `f` (`salvospainel.c:5461`, `ajustes_r2.inc:277`). Não auditei cada tela dos 1689 arquivos. Nenhuma placa que viaje encontrada; `rpFx/rpFy` (`ajustes_r2_popup.inc:137`) interpolam a posição do foco mas nenhum desenho os lê. |
| 2 | Tudo sai do mesmo `f`; nada troca seco em `f>0,5` salvo peso da fonte | **Parcial**: `pn_icone` troca o nome do ícone em `f>.5f` (`aj_play`→`pl_play-f`, `padrao_nuvio.h:243`); `pn_brilho` corta em `a<.5` (`:179`); `tfPlacaA` usa `(x−0,12)/0,38` (`folhatv.h:284-285`, curva, não seco). |
| 3 | Não interpolar cor de `txt_linha`; usar `txt_desenhar_tom` ou duas linhas | **Sim nos pontos lidos**: `pn_pilula` (`padrao_nuvio.h:261-266`), `ftv_tinta` ("Tom para desenhar, nunca para rasterizar" `folhaplr.h:22`). |
| 4 | Lista maior que a tela rola com `anim_mola2` e `NV_MOLA2_SCROLL`, sem virar página | **Quase**: `T21_SCROLL`, `PLR_BUSCA_MOLA`, `FtvViva` usam `NV_MOLA2_SCROLL`/`GLIDE`. **Não**: Guia usa `anim_mola2(…, NV_MOLA_SCROLL)` (8,0) `guia.c:5917,5929,6008`. |
| 5 | Fusão, não buraco; texto antigo sai em 80 ms, novo entra em 160; cena nova cobre em ~200 ms | **Sim**: `CB_TROCA_SAI_MS 80`, `CB_TROCA_ENTRA_MS 160` (`detail_troca.inc:62-63`), `MODAL21_TROCA_MS 200` (`modal21.h:279`). |
| 6 | Superfície abre/fecha com um só movimento; sair mais rápido; Dock do Sense: 360 ms pílula, 460 ms resposta | **Sim nos valores**: `SP_MOV_PILULA_MS 360` (`salvospainel.c:605`), `PC_CHEGA_MS 460` (`sensepecaui.inc:22`); abre 320/fecha 180 (`f07_motion.h:19-20`, `tela21.h:64-65`); `NV_MV_SAIR` 30 vs `CHEGAR` 15. |
| 7 | Primeiro quadro de passo de foco ≈34% (mola 25 a 60 fps), nenhum passa disso; superfícies/cenas < 25% | **Foco 1ª ordem sim**: `1−e^(−25/60)=34,1%` (cálculo). **`pn_vivo`/`NV_MV_FOCO` 22/0,72 não ficam em ~34%**: 5,6% no primeiro quadro (cálculo, mola parte com v=0; `pn_anda` retorna essa mola). Crítica 11,5: 1,6% (cálculo). Superfícies < 25% não verificado. |
| 8 | Reduzidas: foco troca direto; superfícies e cenas fundem em 120 ms; nada desliza | **Sim**, com 12+ nomes e literais (§9). |
| 9 | Custo: sem camada cheia, textura nem desfoque recalculado no movimento | **Não verificado** (precisaria de perfil); `MOV_DESFOCA` "sem FBO" (`movfoco.h:116-119`) e `gfx_desfocado` com cache (`gfx.c:10880`) apontam nessa direção. |

Prova: `docs/ui-direto/MOVIMENTO.md` cita `filme.py`, `mede`, `tira` e a bancada com 2.0.8; não estão em `src/`.

---

## 11. Números de movimento soltos fora das constantes

### Dock (painel de Salvos/Dock, `salvospainel.c`)

| Linha | Literal | Equivale a |
| --- | --- | --- |
| 5461, 5504 | `22.0f, a>0.5f ? 0.72f : 1.0f` | `NV_MV_FOCO`/`DESFOCO` |
| 5471-5472, 5479 | `20.0f, 0.86f` | `NV_MV_LIMITE`, `MOVF_LADO_*` |
| 5476 | `22.0f, 0.72f/1.0f` | idem foco |
| 5477, 5487, 8493 | `18.0f, 0.90f` | nenhuma constante (mais próximo: `NV_MV_ILHA_*` 16, `NV_MV_TEXTO` 18/1) |
| 5480 | `okDesde ? 38.0f : 26.0f`, `1.0f : 0.5f` | `NV_MV_TOQUE` e o 38 literal de `pn_passo` |
| 5857 | `-160.0f`, `NV_HOLD_MS-160` | hold da Dock |
| 5822, 5829, 5865 | `0.30f`, `32.0f/w`, `1-c` | Discreto |

### Player (`player.c`, `plrui.c`, `plrcurva.h`)

`PLR_ESCONDE_MS 4000` (`:361`), `PLR_ENC_MS 38` (`:3738`), `PLR_VOLTA_MS 320/PLR_ENC_PASSOS` (`:6256`), `PLR_RETIDO_VOO_MS NV_ILHA_VOO_MS+240` (`:539`), `PLR_SAIDA_ILHA_TETO_MS 220` (`:548`), `PLR_TOAST_MS 1400` (`player.h:518`), `dur = 200.0f`/`NV_MOTION_FADE_REDUCED_MS` em `voltarReduzida` (`:14342,14411`), `plrilha.c:938` (320 expande, 180 recolhe), `plrui_foco_lista` (22/0,72 literal `plrui.c:155`), `PLRUI_APAGADO 0,70`.

### Home (`home.c`)

`anim_mola(…, 2.4f)` `home.c:6145`; `anim_mola(holoA, …, 12.0f)` `:9325`; `NV_HERO_DESLIZA_MS 520`, `LUZ 760`, `FUSAO 480`, `PRE 3000`, `CARTAO_ASSENTA 300` (`:929-995`); `(okHold·NV_HOLD_MS − 150)/120` (`:12136`); `NV_HERO_*` em `layout.h`.

### Outras

`ANIM_BORDA_IDA 32` (`anim.h:245`); `MOVF_FOCO` calmo `24/30` (`movfoco.h:70`); `kv += 9`, `20/0,42` (`movfoco.h:66,74`); `NV_MOLA_CTX_*` e `NV_MOLA_CONTA_*` definidas dentro de cada .c; `foco_vivo_k` com 15/16/18/25 literais (`colecaopag.inc`, `trailer.c`); `CB_TROCA_CORRE_S 0,12`.

---

## Divergências encontradas

1. `movfoco.h:3-4` diz que `movfoco_ligado` "alterna com a tecla M (app.c)"; nenhuma referência a `movfoco_ligado` existe fora de `movfoco.h` (`grep` em `src/`).
2. `padrao_nuvio.h:1`, `anim.h:67`, `motbusca.h:1` e `PLANO-MOTION.md` citam `docs/motion/README.md`/`DESIGN.md`; no snapshot não há `docs/motion/` nem `DESIGN.md`.
3. `NV_HOLD_OK_MS = 520` (`nv_tokens.h:98`) nunca é lido; todo "segurar OK" usa `NV_HOLD_MS = 700` (`layout.h:231`).
4. Rosto em foco: `NV_MV_FOCO_ROSTO 1,15` (`motion_nuvio.h:34`, usado em `perfilmes.inc:833`, `cristaisui.inc:618`) × `MOVF_FOCO_ROSTO 1,16` (`movfoco.h:44`).
5. Cartaz em foco tem escalas diferentes: `FOCO_ZOOM 0,08` (`focoprof.h:17`, comentário "um crescimento só para todo cartaz"), `PN_CARTAZ 1,10` (`padrao_nuvio.h:77`, `gruponovo.inc:117`, `amigoperfil.c:790`), `NV_FOCUS_SCALE 1,06` (`posplay.c:1186`), `NV_FOCO_ESCALA 0,09`/`_P 0,14` (`layout.h:823-824`, sem uso), `T21_POSTER_SCALE 1,08` com sobe 8 px (`tela21.h:44-45`) × `NV_MV_FOCO_LIFT 2,5` (`motion_nuvio.h:36`).
6. `BIB_FOCO_ESCALA 0,08` (`biblioteca.c:478`) é constante própria, não `FOCO_ZOOM`.
7. `NV_C_AC_GRAFITE` tem valor `#F3F5F7` (`nv_tokens.h:165`), quase branco, e `gfx_foco_pintar` o usa como placa do foco Claro (`gfx.c:4818`).
8. Há três brancos de placa Claro: `#FFFFFF→#ECEEF2` (`pn_foco`, `foco_papel`), `#FFFFFF→#E5E7F1` (`fluxo00_papel`, `fluxo00_ui.h:32-36`), `#F3F5F7` chapado (`gfx_foco_pintar`); `plrui_foco_claro` trunca para ≈`#EBEDF1` (`plrui.c:80-84`).
9. O Discreto cresce 2 px (`pn_foco`, `padrao_nuvio.h:196`), 4 px (`foco_papel`, `gfx_foco_pintar`, `pilulaFoco`) ou até 6%/16 px (`plrui_cresce`, `tfCresce`), todos com 0,17 de branco.
10. `movfoco.h:21-25` (calmo: corpo não cresce, não sobe, não salta 9 px) × `bt_ergue` (`detail_troca.inc:228-237`: cresce `1+(escala−1)·x`, sobe 2,5, 9 px do lado da seta), `pn_pose` (`padrao_nuvio.h:171-174`: sobe `NV_MV_FOCO_LIFT·f`) e `mot_ini` (`motbusca.h:58-64`): nenhum lê `movfoco_calmo`.
11. `movfoco.h:70` usa 24/30 literais com `calmo=1`; `MOVF_FOCO_W 22` só vale com `calmo=0`.
12. `MOVIMENTO.md`, regra 7 (≈34% no primeiro quadro): vale para `foco_vivo` (K=25), mas `pn_vivo`/`pn_anda` (22/0,72) dá ≈5,6% (cálculo).
13. `MOVIMENTO.md`, regra 4 e `layout.h:889`: rolagem em `NV_MOLA2_SCROLL`; Guia usa `anim_mola2(…, NV_MOLA_SCROLL 8,0)` (`guia.c:5917,5929,6008`), e `NV_MOLA_SCROLL` foi definida como mola de 1ª ordem.
14. `layout.h:846-851` justifica que foco e desfoque tenham o mesmo tempo ("com tempos diferentes existe um instante com DOIS anéis"); `NV_MV_FOCO (22;0,72)` e `NV_MV_DESFOCO (22;1,0)` diferem no amortecimento (`motion_nuvio.h:14-15`).
15. `ajustes_foco_acento()` sempre 0 (`ajustes.c:4510`) mas ~13 arquivos ainda ramificam nele; `focoNoAcento()` (`gfx.c:8554`) resume-se a `!layout_tv_ativo()`.
16. Ajuda de `AJ_BORDA_FOCO` (`ajustes.c:11395`) descreve um anel que `focoprof.h:4-6,31-37` diz não existir mais na TV; a opção está oculta (`ajustes.c:9551`) mas padrão `0` (ligado).
17. `NV_MV_RECUO`, `NV_MV_LENTE`, `NV_MV_FOCO_CIRCULO`, `NV_MV_FOCO_EMOJI`, `NV_MOTION_MENU_REST_MS`, `NV_HOLD_OK_MS`, `MOV_FOLHA`, `MOV_SAIR`, `NV_FOCO_ESCALA/_P/LIFT/SOMBRA` (só via `T21_*`) não são lidas; `NV_MOTION_AJ_FOCO_W` só alimenta variáveis nunca desenhadas (`ajustes_r2_popup.inc:137`).
18. `MOVF_*` e `NV_MV_*` duplicam as mesmas molas (22/0,72, 20/0,86, 26/0,5, 190, 9, 5, 2,5); `salvospainel.c:5461-5487` e `plrui.c:155` repetem os números em vez de usar as constantes; há também 18/0,90 sem constante (`salvospainel.c:5477,5487,8493`).
19. A duração de 120 ms tem 12 nomes e pelo menos 8 literais (§9); `NV_MV_REDUZIDO_MS` e `NV_MOTION_FADE_REDUCED_MS` são constantes distintas com o mesmo valor.
20. `home.c:2405-2420` (comentário antes de `escalaDe`) ainda fala em foco "amarrado ao anel" e em tabelas tvOS de 9%, enquanto o código retorna `FOCO_ZOOM` sem anel (`home.c:2423-2428`, `focoprof.h:31-37`).
