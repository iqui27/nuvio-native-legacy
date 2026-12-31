# 01 — Cor e material (Nuvio 2.1, estado do código)

Snapshot: `src/` e `docs/` (integracao/2.1, commit 399fe1e0e). Todas as citações são `arquivo:linha` relativas a `src/`, salvo quando dito. Nada aqui é proposta; onde o código é ambíguo, está dito.

## Resumo

1. `nv_tokens.h` define **711** tokens `NV_C_*` (0xRRGGBBAA) em 44 famílias; **116** nunca são referenciados fora do próprio header; há **49 valores duplicados** cobrindo 121 nomes (`nv_tokens.h` é gerado de `componentes2.lib.pen`, nv_tokens.h:1-3; o comentário de cada token é só o nome da variável `$…` do Pencil).
2. Dos 3301 `gfx_cor(` em src, **754** passam RGB numérico literal, **691** usam `GFX_TOK_RGB(` e os 1856 restantes passam variáveis/macros; no total há 1366 `GFX_TOK_RGB(` (gfx.h:379). Os arquivos com mais literais são `detail.c` (62), `ajustes_ux_secoes.inc` (60) e `guia.c` (50).
3. O destaque é resolvido por `ajustes_acento()` (ajustes.c:5172) sobre `TEMA_ACENTO[24]` (ajustes.c:1639): 12 temas fixos da conta (0–11) + 6 fixos locais (16–21) + dinâmicos (12 Da arte, 14 Gradiente, 15 Imersiva, 22 Textura, 23 Textura sutil; 13 é legado). Padrão de fábrica = índice 12 "Da arte" (ajustes_ux_padrao.inc:101); reserva = índice 6 Rosa (ajustes.c:1684); fundo "Cor" padrão = Oceano (ajustes.c:1163).
4. O material do botão em foco é `acetinado()` (acetinado.h:61): OKLCH, `ACET_FORCA 0.88`, `ACET_TETO 0.22`, dois degraus de luminosidade (claro com tinta escura, forte com tinta branca). A cor por título vem de `corviva.c` (grade de amostras → balde de matiz → `corviva_da_arte`, com travas de contraste 4,5:1/4,6:1).
5. Vidro na TV: `gfx_vidro_material`/`gfx_vidro_folha`/`gfx_vidro_painel` delegam a `gfx_material_tv` com 7 perfis (`matPerfilTv`, gfx.c:8301); fora da TV valem `GFX_VIDRO_DENS 0.80` e `GFX_VIDRO_DENS_MODAL 0.86`. Com vidro desligado (`ajustes_vidro()==0`) cada perfil cai num sólido próprio. O fundo base padrão é `nv_cor_fundo_viva` = 0.051 (#0D0D0D, corviva.c:721), trocado por `NV_C_BG_NEUTRAL` (#080809) na Home.

---

## 1. Tokens de cor (`nv_tokens.h`)

Formato: `#define NV_C_<NOME> 0xRRGGBBAAu  // $<variavel-pencil>`. O "comentário" de todo token é apenas o nome da variável do Pencil (ex.: `$glass-bg`); o gerador não escreve papel/uso. Contagem total: **711** (`grep -c '#define NV_C_'`). Constantes de texto/tamanho (`NV_R_*`, `NV_EO_*` etc.) não são cor e ficam fora.

### 1.1 Tokens por família (contagem, referências, sem referência)

"Refs" = ocorrências do identificador `NV_C_X` em `.c/.h/.inc` de src (exceto `nv_tokens.h` e `vendor/`). "Sem referência" = 0 ocorrências. A listagem completa token a token (hex, refs, linha) está no Apêndice A.

| Família | Tokens | Refs totais em src | Sem referência |
|---|---:|---:|---:|
| home21-c-* (valores crus da Home 2.1) | 221 | 369 | 84 |
| flow00-e21-* (Fluxo 00, entrada 2.1) | 95 | 95 | 0 |
| aj-* (Ajustes) | 59 | 1159 | 3 |
| sense-* | 46 | 146 | 0 |
| glass-* (vidro) | 31 | 9890 | 4 |
| av-* / avatar-* | 30 | 125 | 0 |
| p8-* | 28 | 71 | 1 |
| profile-* | 22 | 136 | 0 |
| eo-* (Episodes Orbit) | 20 | 71 | 6 |
| flow00-* | 20 | 245 | 2 |
| ac-* (paleta de acentos) | 14 | 69 | 3 |
| dock-* | 13 | 442 | 0 |
| corrida-* | 12 | 35 | 0 |
| solid-* / island-solid-* (fallback sólido) | 11 | 545 | 0 |
| v3-* | 11 | 84 | 6 |
| addon-* | 8 | 37 | 0 |
| biblio-* | 7 | 45 | 0 |
| status-* / pressure-* (verde/âmbar/vermelho) | 7 | 448 | 0 |
| cta-* | 6 | 0 | 6 |
| accent* (padrão do Pencil) | 5 | 391 | 1 |
| pn-* | 5 | 9 | 0 |
| text-* | 4 | 787 | 0 |
| veu-* / trilho-* | 4 | 99 | 0 |
| calibra-* | 3 | 3 | 0 |
| foco-* | 3 | 8 | 0 |
| focus-* | 3 | 78 | 0 |
| bg / bg-neutral | 2 | 188 | 0 |
| osk-* | 2 | 40 | 0 |
| qr-* | 2 | 25 | 0 |
| surface-* | 2 | 6 | 0 |
| trilho-* | 2 | 3 | 0 |
| amber-* | 1 | 62 | 0 |
| blue-* | 1 | 11 | 0 |
| card-* | 1 | 10 | 0 |
| coral-* | 1 | 2 | 0 |
| gold-* | 1 | 74 | 0 |
| green-* | 1 | 12 | 0 |
| hero-* | 1 | 6 | 0 |
| mint-* | 1 | 4 | 0 |
| panel-* | 1 | 15 | 0 |
| reaction-* | 1 | 1 | 0 |
| rose-* | 1 | 1 | 0 |
| sky-* | 1 | 8 | 0 |
| stroke-* | 1 | 49 | 0 |

Observação de agrupamento: a classificação por família é por prefixo do nome (o header não tem seções de cor). `trilho-*` aparece duas vezes na tabela porque `TRILHO_OPCAO_SOMBRA`/`TRILHO_VEU_LATERAL` (nv_tokens.h:853-854) e `VEU_*` (866-869) têm prefixos diferentes.

### 1.2 Famílias centrais (valores)

**glass-* (31)** — material "vidro" e texto sobre vidro (nv_tokens.h:463-493)

| Token | RGBA | Linha |
|---|---|---:|
| GLASS_BG | #0B0C0E FF | 463 |
| GLASS_TINTA | #0D0F13 FF | 491 |
| GLASS_SOLID | #15161A FF | 490 |
| GLASS_ISLAND | #0E0F12 CC (alfa .80) | 483 |
| GLASS_MODAL | #0E0F12 DB (alfa .86) | 485 |
| GLASS_CTA_BASE | #0B0D12 66 | 465 |
| GLASS_CHIP / GLASS_DIVIDER | #FFFFFF 14 | 464 / 466 |
| GLASS_HIGHLIGHT | #FFFFFF 1A | 481 |
| GLASS_INFO | #FFFFFF 0D | 482 |
| GLASS_KEY | #FFFFFF 12 | 484 |
| GLASS_ROW_FOCUS | #FFFFFF 1F | 487 |
| GLASS_SEG / GLASS_SEG_ON | #FFFFFF 0F / 24 | 488 / 489 |
| GLASS_MUT | #A3A19C FF | 486 |
| GLASS_FG | #F3F2EF FF | 467 |
| GLASS_FG_2, _88 | #F3F2EF E0 | 468, 480 |
| GLASS_FG_3, _66 | #F3F2EF A8 | 469, 478 |
| GLASS_FG_4, _62 | #F3F2EF 9E | 472, 477 |
| GLASS_FG_5, _55 | #F3F2EF 8C | 474, 475 |
| GLASS_FG_6, _45 | #F3F2EF 73 | 476, 473 |
| GLASS_FG_7, _38 | #F3F2EF 61 | 479, 471 |
| GLASS_FG_32 | #F3F2EF 52 | 470 |
| GLASS_VIVID_OCHRE_STROKE / _TEXT | #FFFBE0 80 / #141000 FF | 492 / 493 |

**solid-* e island-solid-* (11)** — fallback opaco quando não há vidro (nv_tokens.h:718-720, 834-841)

| Token | RGBA | Linha |
|---|---|---:|
| SOLID_SHEET_BG | #121316 FF | 841 |
| SOLID_INFO | #1B1C21 FF | 835 |
| SOLID_LOBBY_BG | #181A1F FF | 837 |
| SOLID_KEY | #202127 FF | 836 |
| SOLID_SEG | #1D1E23 FF | 839 |
| SOLID_CHIP | #24262C FF | 834 |
| SOLID_ROW_FOCUS | #2B2D34 FF | 838 |
| SOLID_SEG_ON | #34363E FF | 840 |
| ISLAND_SOLID_FILL | #1F1F1F EB | 718 |
| ISLAND_SOLID_FILL_MODAL | #141414 F2 | 719 |
| ISLAND_SOLID_STROKE | #FFFFFF 16 | 720 |

**bg / panel / véus**

| Token | RGBA | Refs | Linha |
|---|---|---:|---:|
| BG | #09060D FF | 33 | 276 |
| BG_NEUTRAL | #080809 FF | 155 | 277 |
| PANEL | #141415 FF | 15 | 752 |
| VEU_TELA_VIDRO | #000000 4D | 16 | 869 |
| VEU_TELA_SOLIDO | #000000 6B | 47 | 868 |
| VEU_PERGUNTA_VIDRO | #000000 73 | 33 | 867 |
| VEU_MOMENTO_VIDRO | #000000 99 | 3 | 866 |
| TRILHO_VEU_LATERAL | #000000 E6 | 2 | 854 |

**text-* (4)**: TEXT_PRIMARY #FFFFFF FF (851), TEXT_SECONDARY #D2CBD9 FF (852), TEXT_MUTED #FFFFFF 99 (850), TEXT_DIM #FFFFFF 80 (849). Referências: 678 / 33 / 18 / 58. Texto sobre vidro usa `GLASS_FG*` (#F3F2EF), 9890 refs na família glass (a maior parte em `GLASS_FG`, 6715).

**accent (padrão do Pencil) e paleta ac-***

| Token | RGBA | Refs | Linha |
|---|---|---:|---:|
| ACCENT | #D93FB5 FF | 377 | 173 |
| ACCENT_BLOOM | #D93FB5 2E | 3 | 174 |
| ACCENT_GLOW | #D93FB5 59 | 7 | 175 |
| ACCENT_INK | #FFFFFF FF | 4 | 176 |
| ACCENT_TITLE | #2D7CA4 FF | 0 | 177 |
| AC_AMBAR | #FFA726 | 1 | 159 |
| AC_AZUL_ARTICO | #4DE3FF | 4 | 160 |
| AC_BRANCO | #FFFFFF | 27 | 161 |
| AC_CARMESIM | #FF5252 | 2 | 162 |
| AC_DOURADO | #FFD45C | 1 | 163 |
| AC_ESMERALDA | #66BB6A | 0 | 164 |
| AC_GRAFITE | #F3F5F7 | 15 | 165 |
| AC_JADE | #7BF08D | 3 | 166 |
| AC_OCEANO | #42A5F5 | 5 | 167 |
| AC_OCEANO_22 / _35 | #42A5F5 38 / 59 | 0 / 0 | 168 / 169 |
| AC_OURO_ROSE | #FFB37A | 3 | 170 |
| AC_ROSA | #EC407A | 6 | 171 |
| AC_VIOLETA | #AB47BC | 2 | 172 |

O comentário do header (nv_tokens.h:158) diz: "NV_C_ACCENT é só o padrão: o destaque real vem dos Ajustes (uAcento)". Os `AC_*` **não** são os hex de `TEMA_ACENTO` (ver §4).

**pn-* (5)**: PN_FOCO_APERTO #DDE0E6 FF (753), PN_FOCO_PE #ECEEF2 FF (754), PN_SOMBRA_JUSTA #000000 4D (755), PN_SOMBRA_LARGA #000000 6B (756, 5 refs), PN_TINTA_2 #0B0C0E B8 (757). Refs: 1/1/1/5/1.

**avatar**: AVATAR_VIOLET #7C5CFF FF (275, 33 refs); família `AV_*` (29 tokens, 92 refs: AV_STUDIO ×14, AV_SKIN ×5, AV_HAIR ×5, AV_ACCENT ×5, …; ver Apêndice A).

**status e pressão** — ver §9.

**Cores avulsas**: AMBER #E8A84B (245, 62 refs), BLUE #5B9BFF (285), CORAL #E8844A (290), GOLD #F5B93E (494, 74 refs), GREEN #3DDC84 (495), HERO_PURPLE #4B1A5A (496), MINT #3DD9A0 (721), ROSE #C0506A (786), SKY #5AA9F0 (833), REACTION_HEART #F34468 (785), CARD_SOFT #FFFFFF 0D (289), STROKE_SOFT #FFFFFF 24 (846), SURFACE #FFFFFF 14 / SURFACE_ACTIVE #FFFFFF 2E (847/848), FOCUS_ROW_BG #F2F7FC / _DETAIL #405267 / _INK #101C28 (460-462), OSK_FOCUS_PAPER #F8F6F8 / _INK #18151A (723/722), QR_PAPER #FFFFFF / QR_INK #0B0B0C (784/783).

**Famílias grandes com valores crus de telas** (listadas token a token no Apêndice A): `HOME21_C_*` 221 (nomes são o próprio hex: `HOME21_C_00000099` etc.; 84 sem referência), `FLOW00_E21_*` 95 (cada uma referenciada 1 vez), `AJ_*` 59 (AJ_PECA_* 36, AJ_MARCA_* 13, AJ_FUNDO_* 6, AJ_FOCO_*, AJ_EMBLEMA_*), `SENSE_*` 46, `P8_*` 28, `PROFILE_*`/`PROFILE_PICKER_*` 22, `EO_*` 20, `FLOW00_*` 20, `DOCK_*` 13, `CORRIDA_*` 12, `V3_*` 11, `ADDON_*` 8, `BIBLIO_*` 7, `CTA_*` 6.

### 1.3 Duplicatas exatas (mesmo valor, nomes diferentes)

49 valores aparecem sob 2 ou mais nomes (121 nomes no total). Lista completa, com linha de cada nome em `nv_tokens.h`:

| RGBA | Nomes (linha em nv_tokens.h) |
|---|---|
| #FFFFFFFF | AC_BRANCO (161), ACCENT_INK (176), DOCK_FOLHA_1 (314), EO_TEXT (334), HOME21_C_FFFFFFFF (717), QR_PAPER (784), TEXT_PRIMARY (851) |
| #FFFFFF24 | DOCK_ATIVO (310), EO_GLASS_STROKE (331), GLASS_SEG_ON (489), SENSE_BRANCO_14 (797), STROKE_SOFT (846) |
| #FFFFFF1F | EO_CHIP_ON (327), GLASS_ROW_FOCUS (487), SENSE_BOTAO (791), SENSE_BRANCO_12 (796) |
| #FFFFFF14 | GLASS_CHIP (464), GLASS_DIVIDER (466), SENSE_BRANCO_08 (794), SURFACE (847) |
| #7C5CFFFF | AVATAR_VIOLET (275), EO_FRIEND (329), PROFILE_1 (761) |
| #00000099 | BIBLIO_DEPTH (279), HOME21_C_00000099 (500), VEU_MOMENTO_VIDRO (866) |
| #FFFFFF33 | BIBLIO_ROW_GLASS (283), EO_TEXT_33 (335), SENSE_BRANCO_20 (800) |
| #4CC38AFF | DOCK_ASSISTINDO (309), PRESSURE_OK (759), V3_OK (863) |
| #FFFFFF2B | DOCK_CAMPO_2 (312), HOME21_C_FFFFFF2B (713), SENSE_BRANCO_17 (798) |
| #FFFFFF40 | DOCK_ESCOLHIDO (313), FLOW00_PROGRESS_TRACK (451), SENSE_BRANCO_25 (802) |
| #FFFFFF0F | DOCK_TRILHO (319), EO_GLASS (330), GLASS_SEG (488) |
| #FFFFFF1C | DOCK_VIDRO (321), HOME21_C_FFFFFF1C (711), SENSE_BRANCO_11 (795) |
| #FFFFFF2E | EO_PROGRESS_TRACK (332), SENSE_BRANCO_18 (799), SURFACE_ACTIVE (848) |
| #F3F2EFA8 | EO_TEXT_66 (337), GLASS_FG_3 (469), GLASS_FG_66 (478) |
| #F3F2EFE0 | EO_TEXT_88 (338), GLASS_FG_2 (468), GLASS_FG_88 (480) |
| #D93FB5FF | ACCENT (173), EO_ACCENT (322) |
| #ECEEF2FF | AJ_FOCO_CLARO_2 (188), PN_FOCO_PE (754) |
| #0B0C0EFF | AJ_FOCO_TINTA (189), GLASS_BG (463) |
| #0000008C | AJ_FUNDO_VEU (194), CALIBRA_OPCAO_SOMBRA (287) |
| #FAC333FF | AJ_MARCA_ALLDEBRID (196), AJ_PECA_FAC333 (237) |
| #52B54BFF | AJ_MARCA_EMBY (198), AJ_PECA_52B54B (219) |
| #00A4DCFF | AJ_MARCA_JELLYFIN (199), AJ_PECA_00A4DC (209) |
| #F0905AFF | AJ_MARCA_M3U (200), AJ_PECA_F0905A (233) |
| #E0565BFF | AJ_MARCA_PREMIUMIZE (202), PROFILE_2 (762) |
| #9B8CFFFF | AJ_MARCA_STALKER (205), AJ_PECA_9B8CFF (226) |
| #04BF8AFF | AJ_MARCA_TORBOX (206), AJ_PECA_04BF8A (212) |
| #ED1C24FF | AJ_MARCA_TRAKT (207), AJ_PECA_ED1C24 (232) |
| #5AA9F0FF | AJ_MARCA_XTREAM (208), SKY (833) |
| #FFFFFF18 | BIBLIO_LIGHT (281), BIBLIO_LOAD (282) |
| #FFFFFF0D | CARD_SOFT (289), GLASS_INFO (482) |
| #FFFFFF12 | DOCK_NOTA (316), GLASS_KEY (484) |
| #101828FF | DOCK_TINTA (318), HOME21_C_101828 (564) |
| #08090CFF | EO_BG (325), SENSE_PAGINA (827) |
| #3DD9A0FF | EO_DONE (328), MINT (721) |
| #FFFFFF59 | EO_TEXT_45 (336), EO_TRAIL_AHEAD (341) |
| #FFFFFF80 | EO_TEXT_DIM (339), TEXT_DIM (849) |
| #D2CBD9FF | EO_TEXT_MUTED (340), TEXT_SECONDARY (852) |
| #F3F2EF61 | GLASS_FG_38 (471), GLASS_FG_7 (479) |
| #F3F2EF9E | GLASS_FG_4 (472), GLASS_FG_62 (477) |
| #F3F2EF73 | GLASS_FG_45 (473), GLASS_FG_6 (476) |
| #F3F2EF8C | GLASS_FG_5 (474), GLASS_FG_55 (475) |
| #0B1120FF | HOME21_C_0B1120 (553), SENSE_CAMPO_FUNDO (807) |
| #121316FF | HOME21_C_121316 (566), SOLID_SHEET_BG (841) |
| #BDD0FFFF | HOME21_C_BDD0FF (671), HOME21_C_BDD0FFFF (673) |
| #FFFFFF16 | HOME21_C_FFFFFF16 (710), ISLAND_SOLID_STROKE (720) |
| #0000004D | PN_SOMBRA_JUSTA (755), VEU_TELA_VIDRO (869) |
| #0000006B | PN_SOMBRA_LARGA (756), VEU_TELA_SOLIDO (868) |
| #17191FFF | SENSE_MOTIVO (818), SENSE_PORTA (828) |
| #00000073 | TRILHO_OPCAO_SOMBRA (853), VEU_PERGUNTA_VIDRO (867) |

Leitura factual: (a) `GLASS_FG_*` tem 14 tokens e só 6 valores distintos (aliases por percentual, ex.: `_3`==`_66`, `_2`==`_88`, `_4`==`_62`, `_5`==`_55`, `_6`==`_45`, `_7`==`_38`); (b) além de `TEXT_PRIMARY`, seis tokens têm exatamente #FFFFFF FF: `AC_BRANCO`, `ACCENT_INK`, `DOCK_FOLHA_1`, `EO_TEXT`, `HOME21_C_FFFFFFFF`, `QR_PAPER`; (c) `AJ_MARCA_*` repete os hex de `AJ_PECA_*` (8 pares).

## 2. Uso dos tokens

Método: contagem de ocorrências de `NV_C_<NOME>` em todos os `.c/.h/.inc` de src (sem `vendor/` e sem `nv_tokens.h`). Não conta usos via macro que monte o nome (`##`), nem testes/ferramentas fora de src. Contagens por família estão na tabela 1.1 e por token no Apêndice A.

Pontos principais:

* Mais usados: `GLASS_FG` 6715, `TEXT_PRIMARY` 678, `GLASS_FG_66` 815, `GLASS_FG_88` 603, `SOLID_ROW_FOCUS` 171, `ACCENT` 377, `AJ_FOCO_TINTA` 380, `DOCK_ASSISTINDO` 409 (408 deles em `ajustes_pecas_dados.inc`), `BG_NEUTRAL` 155, `GLASS_BG` 128, `GLASS_CHIP` 231, `GLASS_DIVIDER` 170.
* `FLOW00_E21_*`: 95 tokens, 95 referências (uma por token).
* **116 tokens sem nenhuma referência fora de `nv_tokens.h`** (nome e linha em nv_tokens.h):

AC_ESMERALDA (164), AC_OCEANO_22 (168), AC_OCEANO_35 (169), ACCENT_TITLE (177), AJ_PECA_00A4DC (209), AJ_PECA_52B54B (219), AJ_PECA_FAC333 (237), CTA_BROTHERS (303), CTA_BROTHERS_GLOW (304), CTA_BROTHERS_TEXT (305), CTA_INVITE (306), CTA_INVITE_GLOW (307), CTA_INVITE_TEXT (308), EO_ACCENT_HALO (324), EO_DONE (328), EO_FRIEND (329), EO_SUMMIT (333), EO_TEXT_33 (335), EO_TEXT_45 (336), FLOW00_MINI_HOME_SCRIM (446), FLOW00_PHOTO_FIXTURE_DARK (447), GLASS_CTA_BASE (465), GLASS_FG_7 (479), GLASS_VIVID_OCHRE_STROKE (492), GLASS_VIVID_OCHRE_TEXT (493), HOME21_C_00000088 (499), HOME21_C_000000AA (501), HOME21_C_060A13FC (507), HOME21_C_070A1140 (513), HOME21_C_070A1180 (515), HOME21_C_070A11BF (517), HOME21_C_070B1666 (520), HOME21_C_080B10 (522), HOME21_C_080B1255 (527), HOME21_C_080B1264 (528), HOME21_C_080B12AA (534), HOME21_C_091020 (544), HOME21_C_0A101FBF (549), HOME21_C_0B0F1B (552), HOME21_C_0C101BFF (554), HOME21_C_101520B0 (562), HOME21_C_101728 (563), HOME21_C_111D32 (565), HOME21_C_12192600 (567), HOME21_C_121926EE (568), HOME21_C_131519 (571), HOME21_C_141B2BF2 (575), HOME21_C_161C29 (576), HOME21_C_191A1E (580), HOME21_C_1A2338 (583), HOME21_C_1A2647 (584), HOME21_C_1B2A40F2 (587), HOME21_C_1C222E (589), HOME21_C_1C2236 (590), HOME21_C_1C263B (591), HOME21_C_1D2B43 (595), HOME21_C_222B3D (602), HOME21_C_223545 (603), HOME21_C_283345 (606), HOME21_C_29251F (607), HOME21_C_2A3142 (611), HOME21_C_2B1F28 (612), HOME21_C_2C3853 (614), HOME21_C_2C3956 (615), HOME21_C_2D3853 (616), HOME21_C_2F3C61 (619), HOME21_C_30323A (622), HOME21_C_304264 (623), HOME21_C_30456F (624), HOME21_C_334057 (626), HOME21_C_3A4056 (629), HOME21_C_3A4E7C (630), HOME21_C_41434D (632), HOME21_C_425586 (633), HOME21_C_514987 (635), HOME21_C_5A3A16 (637), HOME21_C_5A6476 (638), HOME21_C_5FD3B0 (640), HOME21_C_60769E (641), HOME21_C_76E0C8 (646), HOME21_C_85C8F4 (648), HOME21_C_8994A6FF (649), HOME21_C_8FB0F0 (654), HOME21_C_9FB2FF (658), HOME21_C_A6BEFF (660), HOME21_C_A7BBF7 (661), HOME21_C_A8C3FF (662), HOME21_C_A8DBFF (663), HOME21_C_ABC5FF (665), HOME21_C_B5CBFF (667), HOME21_C_B79AFF (668), HOME21_C_B8CCFF (669), HOME21_C_BDD4FF (674), HOME21_C_C9D6FF (676), HOME21_C_CCD9F2 (677), HOME21_C_D0DDFFFF (680), HOME21_C_E5EDFF (687), HOME21_C_EEF4FF (690), HOME21_C_F0B860 (691), HOME21_C_F0F5FF (692), HOME21_C_F2F5FF (694), HOME21_C_F3F6FFFF (697), HOME21_C_F4F7FF (699), HOME21_C_FFBE73 (708), HOME21_C_FFFFFF1C (711), HOME21_C_FFFFFF2B (713), HOME21_C_FFFFFF30 (714), HOME21_C_FFFFFF55 (715), HOME21_C_FFFFFFBA (716), P8_KICKER (733), V3_AC (855), V3_FG (858), V3_FG2 (859), V3_IRIS (861), V3_PANEL (864), V3_PANEL_2 (865)

## 3. Cores literais fora dos tokens

Método (script próprio sobre src, parênteses casados): para cada `gfx_cor(` conta-se o argumento RGB (3º-5º). "Literal" = os três são números (`0.12f`, `1`, `0x12 / 255.0f`); "Token" = o RGB vem de `GFX_TOK_RGB(...)` (gfx.h:379).

| Medida | Valor |
|---|---:|
| Chamadas `gfx_cor(` em src | 3301 |
| com RGB numérico literal | 754 |
| com `GFX_TOK_RGB(` | 691 |
| outras (variável, macro de cor, `GFX_CINZA_RGB`, `ajustes_acento`) | 1856 |
| `GFX_TOK_RGB(` em qualquer chamada (gfx_cor, gfx_rect, gfx_anel…) | 1366 |

Top 10 arquivos por `gfx_cor(` com RGB literal:

| # | Arquivo | Literais |
|---:|---|---:|
| 1 | detail.c | 62 |
| 2 | ajustes_ux_secoes.inc | 60 |
| 3 | guia.c | 50 |
| 4 | novidades170.c | 25 |
| 5 | ajustes_ux_visual.inc | 18 |
| 6 | vertudo.c | 17 |
| 7 | novidades160.c | 16 |
| 7 | streams.c | 16 |
| 7 | player.c | 16 |
| 10 | agendaui.c | 15 |

(`ajustes_ux_previa.inc` e `spotlight.c` têm 13 cada, logo abaixo.) Ressalva: telas com `gfx_rect`/shaders próprios pintam cor literal por outras chamadas que este critério não conta; a contagem é só de `gfx_cor`.

## 4. Temas de acento

### 4.1 Tabela `TEMA_ACENTO` (ajustes.c:1639-1684)

Struct `AcentoFixo { unsigned fill, marca, hdr, luz; char fam; }` (ajustes.c:1638). `fam`: `'c'` claro (tinta escura), `'p'` profundo (tinta branca), `0` dinâmico (sem literal, de propósito: ajustes.c:1709-1712). Valores 0xRRGGBB. Nomes de `V_TEMA` (ajustes.c:1687-1693).

| Idx | Nome | fill | marca | hdr | luz | fam | Linha |
|---:|---|---|---|---|---|:-:|---:|
| 0 | Branco (WHITE) | #F4F2EE | #F4F2EE | #CCCAC5 | #4E4D49 | c | 1640 |
| 1 | Carmesim (CRIMSON) | #D53B45 | #FEB5B1 | #D0ABA7 | #7E2F31 | p | 1641 |
| 2 | Oceano (OCEAN) | #1276CE | #A5CFFE | #A4B8CD | #154E87 | p | 1642 |
| 3 | Violeta (VIOLET) | #9B54C8 | #E0B8FE | #C1ACCD | #5F3979 | p | 1643 |
| 4 | Esmeralda (EMERALD) | #218649 | #92E0A7 | #9AC0A1 | #015D2D | p | 1644 |
| 5 | Âmbar (AMBER) | #B85A09 | #FFB88E | #D1AD95 | #783904 | p | 1645 |
| 6 | Rosa (ROSE) | #C93C87 | #FEAFD1 | #D1A8B7 | #782F53 | p | 1646 |
| 7 | Dourado (GOLD) | #F2CD64 | #F2CD64 | #CBB780 | #5F4A06 | c | 1647 |
| 8 | Jade (JADE) | #83E5BC | #83E5BC | #93C3AC | #065B41 | c | 1648 |
| 9 | Ouro rosé (ROSE_GOLD) | #F1BDAB | #F1BDAB | #CAAFA4 | #6B4031 | c | 1649 |
| 10 | Azul ártico (ARCTIC_BLUE) | #88E0F6 | #88E0F6 | #96C1C9 | #025766 | c | 1650 |
| 11 | Grafite (GRAPHITE) | #A6ABB2 | #A6ABB2 | #A4A6A7 | #494D54 | c | 1651 |
| 12 | Da arte | dinâmico | | | | 0 | 1652 |
| 13 | Dinâmica estilizada (legado) | dinâmico | | | | 0 | 1653 |
| 14 | Gradiente | dinâmico | | | | 0 | 1654 |
| 15 | Imersiva | dinâmico | | | | 0 | 1655 |
| 16 | Champagne | #E6D3B5 | #E6D3B5 | #C4BAA9 | #5A4A30 | c | 1656 |
| 17 | Sálvia | #B2D5B8 | #B2D5B8 | #AABBAA | #37563D | c | 1657 |
| 18 | Lavanda | #C7BBF0 | #C7BBF0 | #B5AEC6 | #504472 | c | 1658 |
| 19 | Vinho | #AA5E68 | #FDB4BC | #D0ABAC | #7A323E | p | 1659 |
| 20 | Petróleo | #038191 | #89D9E8 | #96BDC2 | #045762 | p | 1660 |
| 21 | Índigo | #6468D9 | #BEC6FE | #B0B4CD | #404488 | p | 1661 |
| 22 | Textura | dinâmico | | | | 0 | 1662 |
| 23 | Textura sutil | dinâmico | | | | 0 | 1663 |
| 24 | "Modo seguro ligado" (`AJ_TEMA_SEGURO`) | só rótulo em `V_TEMA`; sem linha em `TEMA_ACENTO` | | | | | 1680, 1692 |

Constantes (ajustes.c:1668-1684): `AJ_N_TEMAS 12`, `AJ_TEMA_DINAMICA`=12, `AJ_TEMA_ESTILIZADA`=13, `AJ_TEMA_GRADIENTE`=14, `AJ_TEMA_IMERSIVA`=15, `AJ_TEMA_TEXTURA`=22, `AJ_TEMA_TEXTURA_SUTIL`=23, `AJ_N_TEMAS_OPC 24`, `AJ_TEMA_SEGURO`=24, `AJ_TEMA_RESERVA 6`. `_Static_assert` garante uma linha por índice (ajustes.c:1685). Índices 0-11 = os da conta web (`W_TEMA`, ajustes.c:1716: "WHITE"…"GRAPHITE"); 12-23 são locais (`temaLocal`, ajustes.c:4407); 13 migra para 12 na leitura do arquivo (ajustes.c:7427-7428).

Ordem na tela (ajustes.c:1699-1701): `REGUA_CLAROS = {0,16,7,9,17,8,10,18,11}`, `REGUA_PROFUNDOS = {1,19,6,5,4,20,2,21,3}`, `REGUA_DIN = {12,14,15,22,23}`.

### 4.2 Padrões

| Item | Valor | Fonte |
|---|---|---|
| Acento de fábrica (instalação nova) | índice 12 `AJ_TEMA_DINAMICA` ("Da arte") | ajustes_ux_padrao.inc:101; comentário ajustes.c:1683 |
| Reserva (perfil seguro, sem título, arte cinza, índice inválido) | índice 6 Rosa, fill #C93C87 | ajustes.c:1684, 5177; corviva.c:718-719 (`RESERVA`) |
| Acento quando a entrada (Fluxo 00) ainda não tem escolha | `NV_C_ACCENT` #D93FB5 | ajustes.c:5150-5153, 5174 |
| `FUNDO_DIN_COR_PADRAO` (fundo "Cor") | 12 → "Oceano" (`FUNDO_DIN_TEMA[12]`=2, #1276CE) | ajustes.c:1163, 1160, 5028-5029 |
| Paleta do fundo "Cor" | 17 cores mapeadas a `TEMA_ACENTO` por `FUNDO_DIN_TEMA = {1,19,6,5,7,16,9,4,17,8,20,10,2,21,18,3,11}`; sem Branco e sem dinâmicos | ajustes.c:1153-1162 |

O padrão de acento ("Da arte", 12) e o de fundo "Cor" (Oceano, 12 na lista do fundo) são independentes.

### 4.3 Como `ajustes_acento()` resolve (ajustes.c:5172-5179)

1. `i = valor[AJ_TEMA]`.
2. Se `acentoEntradaPadrao()` (modo de entrada ligado e tema escolhido dinâmico, reserva ou inválido: ajustes.c:5162-5165) → devolve `NV_C_ACCENT`.
3. Se `temaEmReserva()` (`AJ_TEMA_SEGURO`, ou perfil seguro com tema dinâmico: ajustes.c:4401-4403) → `i = 6`.
4. Senão, se `temaDinamico()` (índice 12..23 com `fam==0`: ajustes.c:4397-4400) → devolve `corviva_acento()` = `nv_acento_viva` (corviva.c:749), calculada no quadro pelo laço principal.
5. Se `i` inválido ou `fam==0` → `i = 6`.
6. Devolve `TEMA_ACENTO[i].fill`.

Derivadas (por `temaFixoAtual()`, ajustes.c:5191-5196, ou `tokensVivos()` = `corviva_tokens()` guardada pela cor, ajustes.c:5183-5189):

* `ajustes_acento_marca` → `.marca`; `_hdr` → `.hdr`; `_luz` → `.luz` (ajustes.c:5301-5327). Em reserva a luz é a do Branco (idx 0); nos dinâmicos a luz é misturada com a do Branco por `nv_acento_reserva` (ajustes.c:5323-5327).
* `ajustes_acento_tinta` (ajustes.c:5284-5296): `'c'` → `AJ_TINTA_ESCURA` (18/255); `'p'` → 1,0; dinâmico → `tokensVivos()->tintaBranca`; Textura → `nv_textura_viva.tintaBranca`.
* `ajustes_tinta_sobre_acento` (letra sobre o preenchimento): `escolherTintaAcento` testa `NV_C_GLASS_BG` (#0B0C0E) a ≥4,5:1, depois `NV_C_TEXT_PRIMARY`, depois preto/branco (ajustes.c:5228-5242); exceção só para o rosa exato do Pencil → `NV_C_ACCENT_INK` (ajustes.c:5233-5234).

### 4.4 Temas dinâmicos (ajustes.c:4408-4418 → modos `CORVIVA_*`, corviva.h:43-49)

| Tema | Idx | Modo corviva | O que faz (segundo o código) |
|---|---:|---|---|
| Da arte | 12 | `CORVIVA_SIMPLES` (1), ou `CORVIVA_SIMPLES_CLARO` (7, "pastel") se `AJ_ARTE_TOM==1` | destaque segue a arte do título em cena |
| Gradiente | 14 | `CORVIVA_GRADIENTE` (3) | + superfícies de destaque em degradê (3 paradas) |
| Imersiva | 15 | `CORVIVA_IMERSIVA` (4) | + cor da arte vazando como luz (4 regiões, `nv_ambiente_viva`) |
| Textura | 22 | `CORVIVA_TEXTURA` (5) | foco/progresso feitos do material do título (recorte da arte/logo, ou material CC0 se o recorte é fraco) |
| Textura sutil | 23 | `CORVIVA_TEXTURA_SUTIL` (6) | textura a 35% sobre o Da arte (`forca` 0,35, corviva.h:96) |
| Dinâmica estilizada | 13 | `CORVIVA_SIMPLES` "só até o arranque migrar" | legado; migra para 12 (+ fundo Frost) (ajustes.c:7427-7428, 1675-1679) |

## 5. Material acetinado (`acetinado.h`)

Constantes: `ACET_FORCA 0.88f`, `ACET_TETO 0.22f` (acetinado.h:16-17). `Acetinado o = acetinado(r, g, b, clara, viva)` devolve `cima[3]`, `baixo[3]` (degraus superior/inferior do botão) e `tinta[3]` (acetinado.h:21, 61).

Receita (acetinado.h:61-86):

1. Converte o sRGB de entrada a OKLab/OKLCH (L, C, h).
2. **`viva`=1 e C ≥ 0,04** (cor da logo/arte; "receita única", acetinado.h:9-13): `clara` = matiz entre 70° e 115° (amarelo). Brilhos: **claro** `cima` L 0,89 / `baixo` L 0,845; **forte** `cima` L 0,545 / `baixo` L 0,49. Croma = `min(cmax(L,h) × 0,88; 0,22)`, onde `cmax` é o maior croma que cabe no sRGB naquele L e matiz (`acet_cmax`, acetinado.h:44). Tinta: claro → (21,22,26)/255 = #15161A; forte → branco.
3. **Sem cor viva** (acentos fixos e Tom claro): `clara==0` → L 0,52, C = `min(C×0,86; 0,15)`; `clara==1` → L 0,86 (se C < 0,02, L preso entre 0,74 e 0,955: "branco segue branco, grafite segue cinza"), C = `min(C×0,78; 0,095)`. `cima` = L+0,018; `baixo` = L−0,022. Tinta idem (#15161A ou branco).
4. `acet_cor` reduz o croma em passos de 0,0025 (até 80 vezes) até caber no sRGB: cede saturação, nunca o matiz (acetinado.h:26-41).

Regra de tinta: `clara` pede letra escura #15161A; senão branca. O comentário do arquivo declara contraste mínimo 4,5:1 conferido por `tests/acetinado.c` (acetinado.h:1-8); este relatório não executou o teste.

Onde `acetinado()` é chamada diretamente: `movfoco.h:158` (com cache por cor+família), `padrao_nuvio.h:123` (ícone sobre o branco: `acetinado(r,g,b,0,0)`), `detail_troca.inc:131` (`clara` = `tintafoco_contraste(NV_C_AC_BRANCO) < 2.6f`). Consumidores via `movfoco_acetinado()` (movfoco.h:217): `home.c:8278`, `padrao_nuvio.h:238`, `cinemab.inc:1258`, `detail_troca.inc:262`, `juntosplateia.inc:327`, `player_osd_revela.inc:211`; via `plr_botao_acetinado()` (plrbotao.h:18): `player.c:11614`, `posplay.c:889`, `pausao_tv.inc:132`.

## 6. Cor por título (`corviva.c`)

**Entrada**: pixels RGBA de arte de tela cheia ou logo (`corviva_extrair`, corviva.c:436; `extrair`, 447). Cache de 256 entradas por hash FNV-1a da URL (`CV_TAB 256`, corviva.c:623; comentário 596-601).

**Extração**:

* Grade de no máx. 192×108 amostras (`CV_GX`/`CV_GY`, corviva.c:286-287); descarta alfa <200 (conta como transparente: corviva.c:469). ≥20% transparente = **logo**, sem desconto de pele (corviva.c:511-515).
* Só entram no balde de matiz amostras com `v ≥ 0,14` e croma (max−min) ≥ 0,10 (corviva.c:487). 24 baldes de 15° × 2 faixas de luma (luma < 0,40 = faixa 1) (corviva.c:288-289, 497-498). Peso `c²·(1−1,1·|v−0,62|)`, mínimo 0,005.
* Desconto de pele: matiz 8°-42°, saturação 0,18-0,64, v ≥ 0,30 pesa ×0,12 (corviva.c:501-502).
* Menos de 4% de pixels cromáticos = P&B → `ok=0` (corviva.c:522); sem balde acima de `0,0025·total` → `ok=0` (corviva.c:536-542).
* Balde vencedor = maior peso somado a ½ dos vizinhos; cor bruta = média ponderada (corviva.c:524-552).

**Saídas** (`CorvivaPaleta`, corviva.h:56-72): `acento`, `base` (fundo tingido), `grad[3]` (3 paradas), `regiao[4]` (luz esq./dir./topo/base) e, para Textura, recorte `tx[4]`, `txY[2]`, `txMedia`.

| Saída | Regra | Citação |
|---|---|---|
| acento (`corviva_da_arte`) | croma da arte ×1,15, preso em [0,08; 0,24]; croma <0,04 → `BRANCO_ACENTO` #F4F2EE; matiz 70°-115° → `claro()` (L começa em 0,86 e sobe até contraste ≥4,5:1 com #121316, teto L 0,97, croma ≤0,16); demais → `profundo()` (L começa em 0,78 e desce em passos de 0,004 até contraste ≥4,6:1 com branco, piso L 0,3) | corviva.c:119-143, 181-192 |
| tokens derivados (`corviva_tokens`) | `tintaBranca` = branco contrasta mais que #121316; `marca` = o fill se claro e ≥8:1 com a ilha #121316, senão L 0,84 e croma `min(C×0,85; 0,14)`; `hdr` = média de marca e #A3A19C; `luz` = L 0,42, croma `min(C; 0,11)` | corviva.c:193-204 |
| base | L 0,175, croma `min(C×0,35; 0,032)` do matiz da célula mais populosa (contagem, não peso; croma escalado pela fração cromática; células quase só pele são ignoradas) | corviva.c:210-218, 596-610 |
| gradiente | 1ª parada = acento; 2ª = a próxima célula (croma ≥0,04) a 20°-60° de matiz, ou o mesmo matiz +24°. Claro → L 0,80 (croma ≤0,16), senão `profundo()`; parada do meio = metade em OKLab | corviva.c:554-590 |
| luz de região (imersiva) | média ponderada por `0,25 + 8c²`; croma ×2,3, teto 0,11; L 0,42 | corviva.c:233-245, 473-486 |
| contraste de segurança | transição em OKLab pode cruzar zona sem contraste; `contrasteSeguro` busca L (24 passos) até ≥4,6:1 (branca) ou ≥4,5:1 (escura) | corviva.c:144-179 |

**Fallbacks**: arte/logo sem cor → `acento` = #F4F2EE, `base`/regiões = 0,051 (corviva.c:453-460); sem título ou arte cinza → `RESERVA` rosa #C93C87 (corviva.c:718-719); luz da reserva neutra = #4E4D49 (corviva.c:736-737); fundo vivo padrão 0,051 (corviva.c:720-721). Espera 150 ms parado antes de trocar a cena (`CV_ASSENTAR_MS`, 687) e transição de 0,45 s (`CV_DURACAO_S`, 690); sem paleta decodificada ainda, mantém a cor anterior (corviva.c:782-788). A transição anima 9 cores em OKLab (`CV_NCOR 9`, corviva.c:716).

## 7. Material de vidro

### 7.1 Funções (gfx.h, gfx.c)

| Função | Papel | Citação |
|---|---|---|
| `gfx_vidro(r, raio, tipo, cinza, dens, a)` | vidro real: captura do que está atrás, blur Kawase (BLUR_REACH 68, folga 20, 2 reduções à metade + 4 amostras a 1/4 + subida a 1/2 = 5 passadas) e scrim por cima | gfx.c:8633; comentário gfx.c:7672-7679, `VID_ALCANCE 68.0f` gfx.c:3831 |
| `gfx_vidro_material(r, raio, dens, a)` | material padrão de popup/diálogo/painel/ilha: `gfx_vidro(PAINEL, cinza 0,06, dens × opacidade)`; na TV vira `gfx_material_tv(papel = dens ≥ 0,84 ? MODAL : ILHA)` | gfx.c:8910-8913; gfx.h:910-915 |
| `gfx_vidro_folha` | painel lateral: material padrão com `GFX_VIDRO_DENS`; TV → `MODAL` | gfx.c:8966-8969 |
| `gfx_vidro_painel` | `gfx_vidro(PAINEL, VIDRO_MIOLO 0,16, fundo × opacidade)`; TV → `ILHA` se fundo ≥0,75, senão `CONTROLE` | gfx.c:8920-8923; `VIDRO_MIOLO` gfx.c:7667 |
| `gfx_vidro_chip` | miolo chapado sem passada de fundo + aro + luz de borda; TV → `CONTROLE` | gfx.c:8873-8887 |
| `gfx_chrome` | top chrome (avatar, barra, relógio): vidro BARRA, ou `NV_C_SOLID_INFO` sem aro se sem vidro; TV → `CHROME` | gfx.c:8905-8909; gfx.h:900-903 |
| `gfx_vidro_ou_solido(…, sr,sg,sb,sa)` | vidro, senão a cor lisa informada; TV → mesmo desvio de `gfx_vidro_material` | gfx.c:8914-8919 |
| `gfx_vidro_luz` | luz de borda: `gfx_luz_canto` branco a 0,10 | gfx.c:8866 |
| `gfx_vidro_matiz` / `gfx_vidro_miolo` | 16% da luz do destaque (`nv_luz_viva`) × `nv_ambiente_forca` sobre o miolo | gfx.c:8927, 8943 |

### 7.2 Densidades

| Constante | Valor | Uso declarado |
|---|---:|---|
| `GFX_VIDRO_DENS` | 0,80 | painéis, pílulas (gfx.h:913) |
| `GFX_VIDRO_DENS_MODAL` | 0,86 | modais, cartões (gfx.h:914) |
| `GFX_CHROME_TINTA_MIN` | 0,30 | piso do scrim do chrome (gfx.h:901) |
| chrome a 78% | 0,125 / 0,72 / 0,82 (teto de luma / topo / base) | `gfx_chrome_dens` (gfx.c:8900-8904) |
| ramo "painel" de `gfx_vidro` | `d0 = 0,125/k²`, `d1 = 0,72·k`, `d2 = 0,82·k`; `k` = opacidade/0,78, mínimo 1 | gfx.c:8666-8672 |

Uso (chamadas fora de gfx.c/gfx.h): `GFX_VIDRO_DENS_MODAL` 50 refs em 35 arquivos; `GFX_VIDRO_DENS` 23 em 20; `gfx_vidro_ou_solido` 46 em 34; `gfx_vidro_folha` 41 em 23; `gfx_vidro_painel` 34 em 17; `gfx_vidro_material` 22 em 15; `gfx_vidro_chip` 21 em 13; `gfx_material_tv` 34 em 14; `gfx_vidro_elevacao` 17 em 10; `gfx_chrome` 2 (ilha.c, menu.c); `gfx_vidro` direto 3 (travaui.c ×2, spotlight.c).

### 7.3 Perfis de TV (`matPerfilTv`, gfx.c:8301-8352)

Valores float 0..1 do código convertidos a hex (arredondados). "Sólido" = cor quando `ajustes_vidro()==0`. "Chapado forçado" = `forcarChapado`.

| Papel (`GFX_MAT_*`) | Tipo | Scrim RGB | Alfa topo/base (blur ativo) | Alfa topo/base (sem blur) | Alfa sobre vídeo | Sólido (comentário do código) | Sólido sobre vídeo | Chapado forçado |
|---|---|---|---|---|---|---|---:|:-:|
| ILHA (0) | ILHA | #111318 (0,067/0,075/0,094) | 0,62 / 0,72 | 0,78 / 0,84 | 0,92 | #121316 | 1,00 | não |
| MODAL (1) | PAINEL | #0E0F12 (0,055/0,059/0,071) | 0,84 / 0,88 | 0,86 / 0,90 | 0,90 | #181A1F | 1,00 | não |
| CHROME (2) | BARRA | #111317 (0,067/0,075/0,090) | 0,58 / 0,68 | 0,76 / 0,82 | 0,92 | #121316 | 1,0 | não |
| CONTROLE (3) | PAINEL | #17191F (0,090/0,098/0,125) | 0,68 / 0,74 | 0,68 / 0,74 | 0,88 | #1C1D22 | 1,0 | sim |
| CONTROLE_ANINHADO (4) | PAINEL | #1D2028 (0,114/0,125/0,157) | 0,72 / 0,78 | 0,72 / 0,78 | 0,88 | #24262C | 1,0 | sim |
| FOCO (5) | — | `NV_C_GLASS_FG` (sem "Foco na cor de destaque") ou acento + brilho `ACCENT_GLOW` | | | | | | |
| FOCO_ACENTO (6) | — | acento sempre | | | | | | |

Demais campos por papel (densLuma/densTop/densBot; luzBroad, ambFator, vib, knee, aroAlfa): ILHA 0,115/0,76/0,86; 0,055, 0,10, 1,12, 0,32, 0,14 · MODAL 0,105/0,80/0,88; 0,055, 0,08, 1,08, 0,28, 0,16 · CHROME 0,115/0,74/0,84; 0,040, 0,08, 1,12, 0,32, 0,14 · CONTROLE 0,115/0,76/0,84; 0,030, 0,06, 1,00, 0, 0,14 · CONTROLE_ANINHADO 0,115/0,78/0,86; 0,030, 0,06, 1,00, 0, 0,14. Para CHROME as densidades vêm de `gfx_chrome_dens` e o alfa de `gfx_chrome_tinta` (gfx.c:8604-8610). Os papéis FOCO/FOCO_ACENTO são tratados antes do ramo de vidro (gfx.c:8570-8588).

Uso dos papéis (fora de gfx.c/gfx.h): `ILHA` 14 refs/10 arquivos (plrui.c ×4, farolrelatoriovisual.h ×2, ilha.c, modal21.c, ajustes_ux_desenho.inc…); `MODAL` 20/12 (modal21.c ×4, registro_ilha.inc ×3, ajustes_ux_desenho.inc ×2, plrui.c ×2, farolrelatoriovisual.h ×2…); `CONTROLE` 6/4 (ajustes_ux_desenho.inc ×2, plrui.c ×2, svdesenho.c, detail.c); `FOCO` 3 (ilha.c, modal21.c, registro_ilha.inc); `FOCO_ACENTO` 2 (plrui.c, farolcolecao.h); `CHROME` e `CONTROLE_ANINHADO` 0 chamadas diretas (só via `gfx_chrome`/`gfx_vidro_painel`/`gfx_vidro_chip`).

### 7.4 "Interface de vidro", "Vidro fosco" e opacidade

* `ajustes_vidro()` (ajustes.c:4432-4436): na TV = `valor[AJ_VIDRO] != 1` e (algum `glassEnv*` ou `!gpun_vidro_vetado()`) e `!SEGURO`; fora da TV = (`lig(AJ_VIDRO)` ou `AJ_VIDRO==2` sem veto da GPU) e `!SEGURO`. Opções `V_LIGA_AUTO = {Ligado, Desligado, Automático}` (ajustes.c:1192, 2050); na TV o rótulo mostra "Sólido" (valor 1) ou "Automática" (ajustes.c:12590).
* `ajustes_vidro_fosco()` (ajustes.c:4533-4536): na TV = `!gpun_fosco_vetado()`; fora = `valor==1` ou (`==2` e sem veto). Opções `{Desligado, Ligado, Automático}` (ajustes.c:1330, 2135).
* `ajustes_vidro_opacidade()` (ajustes.c:4527-4532): `{0,60; 0,70; 0,78; 0,86; 0,92}`; **na TV fixa em 0,78** (salvo `glassEnvOpac`). Rótulos 60%…92% (ajustes.c:1329, 2134).
* **Fallback sólido com vidro desligado** (`!ajustes_vidro()`, gfx.c:8590-8601): `gfx_cor` com a cor "Sólido" do perfil, alfa 1,0 (ou `solVideoA` sobre vídeo); aro branco só se contorno ligado. Cores: ILHA #121316, MODAL #181A1F, CHROME #121316, CONTROLE #1C1D22, CONTROLE_ANINHADO #24262C (comentários em gfx.c:8310, 8319, 8328, 8337, 8347). Estão em float no perfil, não por token (ver Divergências).
* **Chapado com vidro ligado** (scrim sem blur): "Vidro fosco" desligado, `efeitosMinimos`, snapshot ativo, mini-player, giro, vídeo vivo por baixo, outro vidro cobrindo, ou programa de vidro indisponível (gfx.c:8354-8361, 8416-8419). Sem pipeline pronto: `gfx_cor` #121316 a 0,96 (gfx.c:8408-8412).
* `docs/issues/vidro-padrao.md` (existe): padrão = `gfx_vidro_material` = `gfx_vidro(PAINEL, cinza 0,06, dens × opacidade)`; densidades 0,80 painéis/pílulas e 0,86 modais/cartões; folha = `gfx_vidro_folha` (tabela do doc: "gray .09, Ajustes opacity"); raio 28 / pad 40 / margem 24 (`NV_FOLHA_*`, layout.h); aro e sombra por `gfx_luz_canto` + `GFX_SOMBRA`; orçamento de uma captura por quadro (aninhado, sobre vídeo, "Vidro fosco" desligado ou efeitos mínimos → scrim chapado); gate `tests/vidro_padrao.sh`: corpo escuro translúcido (rgb .03-.09, alfa ≥.5) em `gfx_cor` reprova salvo `// vidro-ok:`. O doc lista por superfície: popups/diálogos/ilhas via `plrui_material` (27 chamadores), ilha e miolo de Ajustes (ajustes_ux_desenho.inc:147,164), diálogos de telemetria/atualização/teclado/botão, popups de novidades (raio 28), cartões e previews (30-36, mantidos), toasts e pílulas (raio .5), menus e painéis (28).

## 8. Fundo base por tela

O fundo de tudo é `nv_cor_fundo_viva` (macros `NV_COR_FUNDO_R/G/B`, layout.h:807-809): inicia em **0,051 = #0D0D0D** (corviva.c:720-721), pintado pelo `glClearColor` (app.c:15608, 15626) e por `gfx_cor(tela, NV_COR_FUNDO…)` (app.c:15037, 15498…). Nos temas com `base` ganha "um sopro do matiz da arte" (layout.h:800-806; corviva.c:210-218).

| Tela | Cor-base pintada | Citação |
|---|---|---|
| Global (clear) | `NV_COR_FUNDO` = 0,051 (#0D0D0D) por padrão | app.c:15608; corviva.c:721 |
| Home (Moderna/Padrão/M6) | `NV_C_BG_NEUTRAL` #080809 opaco; durante `home_desenhar` o fundo vivo é forçado a #080809 (exceto layout Dinâmica) | home.c:8319-8320, 12713-12724 |
| Home Dinâmica | fundo próprio (vidro fosco, `desenhaFundoDin`) | home.c:8315 |
| Detalhes | `NV_COR_FUNDO` com alfa da página, "#0d0d0d, o fundo do web"; em coleções, Frost/Borrada sobre `NV_COR_FUNDO` | detail.c:12446, 10984, 12493 |
| Biblioteca (TV) | `bibFundo()`: `NV_C_BG_NEUTRAL` se o fundo vivo ainda é 0,051; senão a cor viva | biblioteca.c:8471-8476, 8571 |
| Busca | não achei `gfx_cor` de base própria na TV (usa o clear/fundo geral e `gfx_mini_desenhar(&fundoBusca…)`); no desktop (`NV_DESKTOP_UI`): arte borrada do item + véu preto a 0,10 | busca.c:3482-3484, 3541 |
| Ajustes | sempre Frost (`fundo_desenhar_modo(FUNDO_FROST…)`), base `NV_COR_FUNDO` + luzes do acento; no layout R2, `fundo_ajustes()` | ajustes_ux_desenho.inc:337-353; fundo.c:245, 304, 397 |
| Ajustes › Perfil | `NV_C_BG` #09060D (vidro) ou `NV_C_BG_NEUTRAL` #080809 | ajustes_ux_perfil_desenho.inc:159 |
| Login | `NV_C_BG_NEUTRAL` #080809 (alfa variável) | login.c:564 |
| Seleção de perfil | `NV_C_BG` #09060D opaco; véus `NV_C_BG_NEUTRAL` | perfilsel.c:2580, 3389, 2595 |
| Player | preto: "fora do furo fica PRETO"; sem furo, "o preto opaco de baixo" | player.c:12870, 12408-12410 |
| Começar, novidades 2.0.1/2.0.2/180, resolver | `NV_COR_FUNDO` opaco | app.c:15494-15545 |
| Cinema/Corrida (cinemab) | `NV_C_BG_NEUTRAL` | cinemab.inc:512, 517, 2523 |

Ambiguidade: não localizei uma função única de "fundo do player" além do preto do furo; a camada depende de `player_com_video()`, `quadroMorno` e `esperandoFonte` (player.c:12797).

## 9. Cores de status

Todas em `nv_tokens.h`; entre parênteses linha e refs em src.

| Papel | Verde | Âmbar/amarelo | Vermelho |
|---|---|---|---|
| status-* (avisos, ilha) | `STATUS_GREEN` #66DB8F (842; 61) | `STATUS_YELLOW` #F5C84C (845; 86) | `STATUS_RED` #EE4D4D (843; 119); `STATUS_RED_TINT` #EE4D4D 1F (844; 5) |
| pressure-* (registro, sala) | `PRESSURE_OK` #4CC38A (759; 67) | `PRESSURE_WARN` #E8B84A (760; 27) | `PRESSURE_CRIT` #E5534B (758; 83) |
| v3-* (Ajustes R2, ilha) | `V3_OK` #4CC38A (863; 48) | — | `V3_ERRO` #FF5A52 (857; 23) |
| Avulsos | `GREEN` #3DDC84 (495; 12), `MINT` #3DD9A0 (721; 4) | `AMBER` #E8A84B (245; 62), `GOLD` #F5B93E (494; 74), `CORAL` #E8844A (290; 2) | `ROSE` #C0506A (786; 1) |
| Foco claro (fundo claro) | `FOCO_CLARO_VERDE` #1B7F46 (458; 3) | `FOCO_CLARO_AMBAR` #8A5A00 (457; 3) | `FOCO_CLARO_VERMELHO` #B3261E (459; 2) |
| Acentos com papel de status | `AC_ESMERALDA` #66BB6A (0 refs) | `AC_AMBAR` #FFA726 (1) | `AC_CARMESIM` #FF5252 (2) |
| Outros | `DOCK_ASSISTINDO` #4CC38A (309; 409 refs, 408 em ajustes_pecas_dados.inc); `EO_DONE` #3DD9A0 (0 refs); `FLOW00_E21_OK` #93EBC4 (404; 1) | | |

Onde são usados (maiores consumidores):

* `STATUS_GREEN`: aiostreamsui.c ×21, aiostreamsui_hub4.inc ×7, aiostreamsui_hub3.inc ×4, ilha.c ×3 (ícone OK e ponto de "vivo retido"), reacao.c ×3.
* `STATUS_YELLOW`: aiostreamsui.c ×20, aiostreamsui_hub2.inc ×9, ajustes_r2_equip.inc ×7, aiostreamsui_hub4.inc ×6, srvsetup_folha.inc ×5.
* `STATUS_RED`: aiostreamsui.c ×20, aiostreamsui_hub4.inc ×12, login.c ×10, aiostreamsui_hub3.inc ×10, aiostreamsui_hub2.inc ×6; ilha.c (ícone de erro e contador de falhas). `STATUS_RED_TINT`: ilha.c, login.c, perfisedit.c, guiav5_doca.inc, guiav5_esportes_hub.inc (1 cada).
* `PRESSURE_OK`: salaui.c ×11, registro_ilha.inc ×8, juntosui_sala.inc ×7, juntosplateia.inc ×6, biblioteca_modais.inc ×6. `PRESSURE_WARN`: registro_ilha.inc ×11, salaui.c ×9, biblioteca.c ×2. `PRESSURE_CRIT`: ajustes_pecas_dados.inc ×51, registro_ilha.inc ×17, dicascontrole.c ×3, salaui.c ×3, guiapecas.c ×2.
* `V3_OK`: ajustes_r2_equip.inc ×20, tecladocel.c ×7, srvsetup_pagina.inc ×6. `V3_ERRO`: ilha.c ×7, ajustes_r2_conta.inc ×3, guiav5_vod21.inc ×3.
* `GREEN`: senseui.c ×4, biblioteca.c ×3, salvospainel.c ×2. `AMBER`: aiostreamsui_hub3.inc ×10, juntosui_sala.inc ×7, guiav5_vod21.inc ×5, ilha.c ×4, resolver.c ×4. `GOLD`: ajustes_pecas_dados.inc ×56, sinopse.c ×6, cristal.inc ×3, celebracao.inc ×3. `MINT`: guiav5_cartoes.inc ×2, guiav5_fontes.inc, agendatv.inc. `FOCO_CLARO_*`: gfx.h e aiostreamsui.c.
* Comentário em `TEMA_ACENTO` (ajustes.c:1630-1632): Esmeralda e Carmesim ficam "perto das cores de aviso OK/erro (ilha.c)".

## 10. Divergências encontradas

Somente inconsistências factuais.

1. **Três "pretos de base" com papel equivalente**: `NV_COR_FUNDO` 0,051 (#0D0D0D, corviva.c:720-721; detail.c:12446 "o fundo do web"), `NV_C_BG_NEUTRAL` #080809 (nv_tokens.h:277; home.c:8319, biblioteca.c:8473, login.c:564, cinemab.inc:512) e `NV_C_BG` #09060D (nv_tokens.h:276; perfilsel.c:2580, ajustes_ux_perfil_desenho.inc:159). Home e Biblioteca usam o segundo; Detalhes e o `glClear` global o primeiro; só durante `home_desenhar` o primeiro é substituído pelo segundo (home.c:12713-12724), com comentário sobre a emenda que isso evita.
2. **`NV_C_ACCENT` #D93FB5 ≠ Rosa fixo #C93C87**: o acento da entrada/Pencil (nv_tokens.h:173; ajustes.c:5174) difere da reserva/Rosa (`TEMA_ACENTO[6].fill`, ajustes.c:1646; corviva.c:718 chama a reserva de "o acento Rosa (#c93c87)").
3. **Paleta `AC_*` ≠ `TEMA_ACENTO`**: `AC_OCEANO` #42A5F5 (nv_tokens.h:167) vs Oceano #1276CE (ajustes.c:1642); `AC_CARMESIM` #FF5252 vs #D53B45; `AC_ESMERALDA` #66BB6A vs #218649. `AC_OCEANO_22`, `AC_OCEANO_35`, `AC_ESMERALDA` e `ACCENT_TITLE` (#2D7CA4) sem referência. Ajustes.c:1621-1624 diz que os acentos de antes (hex do web) foram trocados em 03/10.
4. **"Tinta escura" com valores diferentes**: `AJ_TINTA_ESCURA (18.0f / 255.0f)` com comentário `// #121316` (ajustes.c:5227) é um único valor de canal (18), não #121316 (R18 G19 B22); `ajustes_tinta_foco` devolve 18 (ajustes.c:5297); `TINTA_ESC` #121316 (corviva.c:107); `NV_C_GLASS_BG` #0B0C0E como "escura" em `escolherTintaAcento` (ajustes.c:5229) e 0x0B0C0E no foco do player (ajustes.c:5256); `acetinado.tinta` #15161A (acetinado.h:80-81, 84-85).
5. **Perfis de vidro em float, sem token**: `matPerfilTv` (gfx.c:8301-8350) repete valores que também são tokens (sólido MODAL #181A1F = `SOLID_LOBBY_BG`; sólido CONTROLE_ANINHADO #24262C = `SOLID_CHIP`; sólido ILHA/CHROME #121316 = `SOLID_SHEET_BG`; scrim MODAL #0E0F12 = RGB de `GLASS_MODAL`), mas o sólido de CONTROLE (#1C1D22, gfx.c:8337) não tem token de mesmo valor (mais próximos: `SOLID_SEG` #1D1E23, `SOLID_INFO` #1B1C21). `GLASS_ISLAND` #0E0F12 (nv_tokens.h:483) tem RGB diferente do scrim ILHA do perfil (#111318, gfx.c:8345): o perfil da ilha não usa `GLASS_ISLAND`.
6. **Densidades documentadas ≠ comportamento na TV**: `gfx_vidro_material` recebe `dens` 0,80/0,86 (gfx.h:913-914; vidro-padrao.md), mas na TV só decide MODAL vs ILHA por `dens ≥ 0,84` e ignora o valor (gfx.c:8910-8911); a opacidade na TV é fixa em 0,78 (ajustes.c:4530). `gfx_vidro_ou_solido` descrita no doc como "cor lisa" sem vidro nunca chega a esse ramo na TV (gfx.c:8915).
7. **`vidro-padrao.md` diz folha = "gray .09"; código**: `gfx_vidro_folha` chama `gfx_vidro_material`, cinza 0,06 (gfx.c:8966-8969, 8910-8913). Um 0,09 só aparece no código como componente R do scrim de CONTROLE (0,090, gfx.c:8335).
8. **Vários valores para o mesmo papel de status**: OK = `STATUS_GREEN` #66DB8F, `PRESSURE_OK`=`V3_OK`=`DOCK_ASSISTINDO` #4CC38A, `GREEN` #3DDC84, `MINT`=`EO_DONE` #3DD9A0, `FLOW00_E21_OK` #93EBC4; aviso = `STATUS_YELLOW` #F5C84C, `PRESSURE_WARN` #E8B84A, `AMBER` #E8A84B, `GOLD` #F5B93E; erro = `STATUS_RED` #EE4D4D, `PRESSURE_CRIT` #E5534B, `V3_ERRO` #FF5A52, `AC_CARMESIM` #FF5252. O código não declara que devam ser iguais.
9. **Mesmo valor, papéis distintos** (49 grupos, §1.3), p.ex. `AJ_FOCO_TINTA` = `GLASS_BG` = #0B0C0E; `GLASS_FG_3` = `GLASS_FG_66`; `DOCK_CAMPO_2` = `HOME21_C_FFFFFF2B` = `SENSE_BRANCO_17`; `AJ_MARCA_PREMIUMIZE` = `PROFILE_2` (#E0565B); `AJ_MARCA_XTREAM` = `SKY` (#5AA9F0).
10. **Tema 13**: `V_TEMA[13]` ainda é "Dinâmica estilizada" (ajustes.c:1690) enquanto o comentário do bloco diz que o tema saiu em 03/10 e migra para "Da arte" (ajustes.c:1675-1679); `TEMA_ACENTO[13]` comenta "(Estilizada: vira Da arte + Frost)" (ajustes.c:1653); a régua e `FUNDO_DIN_TEMA` não o incluem.

## Apêndice A — todos os tokens, por família

Colunas: nome sem `NV_C_`, RGBA em hex, nº de referências em src, linha em `nv_tokens.h`.

### home21-c-* (valores crus da Home 2.1) (221)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| HOME21_C_00000066 | #00000066 | 4 | 497 |
| HOME21_C_00000077 | #00000077 | 2 | 498 |
| HOME21_C_00000088 | #00000088 | 0 | 499 |
| HOME21_C_00000099 | #00000099 | 2 | 500 |
| HOME21_C_000000AA | #000000AA | 0 | 501 |
| HOME21_C_05080FF5 | #05080FF5 | 2 | 502 |
| HOME21_C_050914F9 | #050914F9 | 1 | 503 |
| HOME21_C_06080B | #06080BFF | 1 | 504 |
| HOME21_C_060A131F | #060A131F | 2 | 505 |
| HOME21_C_060A1359 | #060A1359 | 2 | 506 |
| HOME21_C_060A13FC | #060A13FC | 0 | 507 |
| HOME21_C_060B142B | #060B142B | 1 | 508 |
| HOME21_C_060B1440 | #060B1440 | 1 | 509 |
| HOME21_C_070A10FD | #070A10FD | 1 | 510 |
| HOME21_C_070A1100 | #070A1100 | 1 | 511 |
| HOME21_C_070A1130 | #070A1130 | 2 | 512 |
| HOME21_C_070A1140 | #070A1140 | 0 | 513 |
| HOME21_C_070A1155 | #070A1155 | 1 | 514 |
| HOME21_C_070A1180 | #070A1180 | 0 | 515 |
| HOME21_C_070A11AA | #070A11AA | 1 | 516 |
| HOME21_C_070A11BF | #070A11BF | 0 | 517 |
| HOME21_C_070A11F2 | #070A11F2 | 1 | 518 |
| HOME21_C_070A11FF | #070A11FF | 1 | 519 |
| HOME21_C_070B1666 | #070B1666 | 0 | 520 |
| HOME21_C_070B16C9 | #070B16C9 | 2 | 521 |
| HOME21_C_080B10 | #080B10FF | 0 | 522 |
| HOME21_C_080B12 | #080B12FF | 15 | 523 |
| HOME21_C_080B1200 | #080B1200 | 8 | 524 |
| HOME21_C_080B1230 | #080B1230 | 1 | 525 |
| HOME21_C_080B1240 | #080B1240 | 3 | 526 |
| HOME21_C_080B1255 | #080B1255 | 0 | 527 |
| HOME21_C_080B1264 | #080B1264 | 0 | 528 |
| HOME21_C_080B1266 | #080B1266 | 4 | 529 |
| HOME21_C_080B1274 | #080B1274 | 1 | 530 |
| HOME21_C_080B1280 | #080B1280 | 1 | 531 |
| HOME21_C_080B12A6 | #080B12A6 | 3 | 532 |
| HOME21_C_080B12A8 | #080B12A8 | 1 | 533 |
| HOME21_C_080B12AA | #080B12AA | 0 | 534 |
| HOME21_C_080B12B0 | #080B12B0 | 1 | 535 |
| HOME21_C_080B12C9 | #080B12C9 | 1 | 536 |
| HOME21_C_080B12CB | #080B12CB | 1 | 537 |
| HOME21_C_080B12D9 | #080B12D9 | 1 | 538 |
| HOME21_C_080B12E6 | #080B12E6 | 2 | 539 |
| HOME21_C_080B12F2 | #080B12F2 | 1 | 540 |
| HOME21_C_080B12F7 | #080B12F7 | 2 | 541 |
| HOME21_C_080D19 | #080D19FF | 1 | 542 |
| HOME21_C_09090D | #09090DFF | 1 | 543 |
| HOME21_C_091020 | #091020FF | 0 | 544 |
| HOME21_C_09112100 | #09112100 | 2 | 545 |
| HOME21_C_0A0B0E | #0A0B0EFF | 2 | 546 |
| HOME21_C_0A0D12 | #0A0D12FF | 2 | 547 |
| HOME21_C_0A101F | #0A101FFF | 1 | 548 |
| HOME21_C_0A101FBF | #0A101FBF | 0 | 549 |
| HOME21_C_0B0C0F | #0B0C0FFF | 1 | 550 |
| HOME21_C_0B0D10 | #0B0D10FF | 40 | 551 |
| HOME21_C_0B0F1B | #0B0F1BFF | 0 | 552 |
| HOME21_C_0B1120 | #0B1120FF | 1 | 553 |
| HOME21_C_0C101BFF | #0C101BFF | 0 | 554 |
| HOME21_C_0D0E11 | #0D0E11FF | 2 | 555 |
| HOME21_C_0E0F11 | #0E0F11FF | 4 | 556 |
| HOME21_C_0E1320 | #0E1320FF | 1 | 557 |
| HOME21_C_0F1012 | #0F1012FF | 2 | 558 |
| HOME21_C_101114 | #101114FF | 2 | 559 |
| HOME21_C_101216 | #101216FF | 2 | 560 |
| HOME21_C_101217FC | #101217FC | 1 | 561 |
| HOME21_C_101520B0 | #101520B0 | 0 | 562 |
| HOME21_C_101728 | #101728FF | 0 | 563 |
| HOME21_C_101828 | #101828FF | 4 | 564 |
| HOME21_C_111D32 | #111D32FF | 0 | 565 |
| HOME21_C_121316 | #121316FF | 7 | 566 |
| HOME21_C_12192600 | #12192600 | 0 | 567 |
| HOME21_C_121926EE | #121926EE | 0 | 568 |
| HOME21_C_121926FF | #121926FF | 1 | 569 |
| HOME21_C_131417 | #131417FF | 15 | 570 |
| HOME21_C_131519 | #131519FF | 0 | 571 |
| HOME21_C_14161A | #14161AFF | 3 | 572 |
| HOME21_C_14171D | #14171DFF | 5 | 573 |
| HOME21_C_14171DFB | #14171DFB | 1 | 574 |
| HOME21_C_141B2BF2 | #141B2BF2 | 0 | 575 |
| HOME21_C_161C29 | #161C29FF | 0 | 576 |
| HOME21_C_171A1F | #171A1FFF | 1 | 577 |
| HOME21_C_171B23 | #171B23FF | 8 | 578 |
| HOME21_C_181A20 | #181A20FF | 1 | 579 |
| HOME21_C_191A1E | #191A1EFF | 0 | 580 |
| HOME21_C_1A1A1F | #1A1A1FFF | 1 | 581 |
| HOME21_C_1A1B1F | #1A1B1FFF | 1 | 582 |
| HOME21_C_1A2338 | #1A2338FF | 0 | 583 |
| HOME21_C_1A2647 | #1A2647FF | 0 | 584 |
| HOME21_C_1B2029 | #1B2029FF | 9 | 585 |
| HOME21_C_1B223A | #1B223AFF | 2 | 586 |
| HOME21_C_1B2A40F2 | #1B2A40F2 | 0 | 587 |
| HOME21_C_1C2129FA | #1C2129FA | 1 | 588 |
| HOME21_C_1C222E | #1C222EFF | 0 | 589 |
| HOME21_C_1C2236 | #1C2236FF | 0 | 590 |
| HOME21_C_1C263B | #1C263BFF | 0 | 591 |
| HOME21_C_1C4433 | #1C4433FF | 1 | 592 |
| HOME21_C_1D2534 | #1D2534FF | 1 | 593 |
| HOME21_C_1D2840 | #1D2840FF | 1 | 594 |
| HOME21_C_1D2B43 | #1D2B43FF | 0 | 595 |
| HOME21_C_1E273C | #1E273CFF | 1 | 596 |
| HOME21_C_1F293D | #1F293DFF | 1 | 597 |
| HOME21_C_202023 | #202023FF | 3 | 598 |
| HOME21_C_202839FF | #202839FF | 1 | 599 |
| HOME21_C_212429 | #212429FF | 1 | 600 |
| HOME21_C_212636 | #212636FF | 8 | 601 |
| HOME21_C_222B3D | #222B3DFF | 0 | 602 |
| HOME21_C_223545 | #223545FF | 0 | 603 |
| HOME21_C_24252B | #24252BFF | 1 | 604 |
| HOME21_C_24262B | #24262BFF | 5 | 605 |
| HOME21_C_283345 | #283345FF | 0 | 606 |
| HOME21_C_29251F | #29251FFF | 0 | 607 |
| HOME21_C_292B33 | #292B33FF | 5 | 608 |
| HOME21_C_292E38 | #292E38FF | 6 | 609 |
| HOME21_C_2A2F3D | #2A2F3DFF | 1 | 610 |
| HOME21_C_2A3142 | #2A3142FF | 0 | 611 |
| HOME21_C_2B1F28 | #2B1F28FF | 0 | 612 |
| HOME21_C_2C3649 | #2C3649FF | 2 | 613 |
| HOME21_C_2C3853 | #2C3853FF | 0 | 614 |
| HOME21_C_2C3956 | #2C3956FF | 0 | 615 |
| HOME21_C_2D3853 | #2D3853FF | 0 | 616 |
| HOME21_C_2E3038 | #2E3038FF | 1 | 617 |
| HOME21_C_2E333B | #2E333BFF | 1 | 618 |
| HOME21_C_2F3C61 | #2F3C61FF | 0 | 619 |
| HOME21_C_2FE0A5 | #2FE0A5FF | 1 | 620 |
| HOME21_C_303237 | #303237FF | 1 | 621 |
| HOME21_C_30323A | #30323AFF | 0 | 622 |
| HOME21_C_304264 | #304264FF | 0 | 623 |
| HOME21_C_30456F | #30456FFF | 0 | 624 |
| HOME21_C_323339 | #323339FF | 2 | 625 |
| HOME21_C_334057 | #334057FF | 0 | 626 |
| HOME21_C_393D47 | #393D47FF | 14 | 627 |
| HOME21_C_3A2412 | #3A2412FF | 2 | 628 |
| HOME21_C_3A4056 | #3A4056FF | 0 | 629 |
| HOME21_C_3A4E7C | #3A4E7CFF | 0 | 630 |
| HOME21_C_3C3075 | #3C3075FF | 1 | 631 |
| HOME21_C_41434D | #41434DFF | 0 | 632 |
| HOME21_C_425586 | #425586FF | 0 | 633 |
| HOME21_C_4CD973 | #4CD973FF | 1 | 634 |
| HOME21_C_514987 | #514987FF | 0 | 635 |
| HOME21_C_539AC1 | #539AC1FF | 2 | 636 |
| HOME21_C_5A3A16 | #5A3A16FF | 0 | 637 |
| HOME21_C_5A6476 | #5A6476FF | 0 | 638 |
| HOME21_C_5C80F2 | #5C80F2FF | 2 | 639 |
| HOME21_C_5FD3B0 | #5FD3B0FF | 0 | 640 |
| HOME21_C_60769E | #60769EFF | 0 | 641 |
| HOME21_C_62656D | #62656DFF | 1 | 642 |
| HOME21_C_65718C | #65718CFF | 1 | 643 |
| HOME21_C_6B2A2E | #6B2A2EFF | 1 | 644 |
| HOME21_C_738AFF | #738AFFFF | 1 | 645 |
| HOME21_C_76E0C8 | #76E0C8FF | 0 | 646 |
| HOME21_C_80807D | #80807DFF | 2 | 647 |
| HOME21_C_85C8F4 | #85C8F4FF | 0 | 648 |
| HOME21_C_8994A6FF | #8994A6FF | 0 | 649 |
| HOME21_C_8A96AE | #8A96AEFF | 2 | 650 |
| HOME21_C_8C73FF | #8C73FFFF | 1 | 651 |
| HOME21_C_8C919E | #8C919EFF | 7 | 652 |
| HOME21_C_8FA6CC | #8FA6CCFF | 1 | 653 |
| HOME21_C_8FB0F0 | #8FB0F0FF | 0 | 654 |
| HOME21_C_8FB0FF | #8FB0FFFF | 1 | 655 |
| HOME21_C_8FEBC0 | #8FEBC0FF | 1 | 656 |
| HOME21_C_9BB8FF | #9BB8FFFF | 1 | 657 |
| HOME21_C_9FB2FF | #9FB2FFFF | 0 | 658 |
| HOME21_C_A4BBFF | #A4BBFFFF | 4 | 659 |
| HOME21_C_A6BEFF | #A6BEFFFF | 0 | 660 |
| HOME21_C_A7BBF7 | #A7BBF7FF | 0 | 661 |
| HOME21_C_A8C3FF | #A8C3FFFF | 0 | 662 |
| HOME21_C_A8DBFF | #A8DBFFFF | 0 | 663 |
| HOME21_C_AAB1BC | #AAB1BCFF | 2 | 664 |
| HOME21_C_ABC5FF | #ABC5FFFF | 0 | 665 |
| HOME21_C_AEB9CC | #AEB9CCFF | 1 | 666 |
| HOME21_C_B5CBFF | #B5CBFFFF | 0 | 667 |
| HOME21_C_B79AFF | #B79AFFFF | 0 | 668 |
| HOME21_C_B8CCFF | #B8CCFFFF | 0 | 669 |
| HOME21_C_BCC5D3FF | #BCC5D3FF | 2 | 670 |
| HOME21_C_BDD0FF | #BDD0FFFF | 2 | 671 |
| HOME21_C_BDD0FF33 | #BDD0FF33 | 1 | 672 |
| HOME21_C_BDD0FFFF | #BDD0FFFF | 1 | 673 |
| HOME21_C_BDD4FF | #BDD4FFFF | 0 | 674 |
| HOME21_C_C7D6F5 | #C7D6F5FF | 1 | 675 |
| HOME21_C_C9D6FF | #C9D6FFFF | 0 | 676 |
| HOME21_C_CCD9F2 | #CCD9F2FF | 0 | 677 |
| HOME21_C_CED4DE | #CED4DEFF | 6 | 678 |
| HOME21_C_D0DDF8 | #D0DDF8FF | 1 | 679 |
| HOME21_C_D0DDFFFF | #D0DDFFFF | 0 | 680 |
| HOME21_C_D2D4DA | #D2D4DAFF | 1 | 681 |
| HOME21_C_DBDDE0 | #DBDDE0FF | 4 | 682 |
| HOME21_C_DCE4F6 | #DCE4F6FF | 2 | 683 |
| HOME21_C_E1E4ED | #E1E4EDFF | 2 | 684 |
| HOME21_C_E1E5EF | #E1E5EFFF | 6 | 685 |
| HOME21_C_E5484D | #E5484DFF | 3 | 686 |
| HOME21_C_E5EDFF | #E5EDFFFF | 0 | 687 |
| HOME21_C_EBEDF2 | #EBEDF2FF | 2 | 688 |
| HOME21_C_EBEDF5 | #EBEDF5FF | 1 | 689 |
| HOME21_C_EEF4FF | #EEF4FFFF | 0 | 690 |
| HOME21_C_F0B860 | #F0B860FF | 0 | 691 |
| HOME21_C_F0F5FF | #F0F5FFFF | 0 | 692 |
| HOME21_C_F2F2F0 | #F2F2F0FF | 2 | 693 |
| HOME21_C_F2F5FF | #F2F5FFFF | 0 | 694 |
| HOME21_C_F2F6FF | #F2F6FFFF | 2 | 695 |
| HOME21_C_F3C27A | #F3C27AFF | 1 | 696 |
| HOME21_C_F3F6FFFF | #F3F6FFFF | 0 | 697 |
| HOME21_C_F4F5F7FF | #F4F5F7FF | 16 | 698 |
| HOME21_C_F4F7FF | #F4F7FFFF | 0 | 699 |
| HOME21_C_F5A3A3 | #F5A3A3FF | 1 | 700 |
| HOME21_C_F5F5F2 | #F5F5F2FF | 1 | 701 |
| HOME21_C_F5F8FF | #F5F8FFFF | 1 | 702 |
| HOME21_C_F5FAFF | #F5FAFFFF | 2 | 703 |
| HOME21_C_F6F6FA | #F6F6FAFF | 2 | 704 |
| HOME21_C_F6F8FF | #F6F8FFFF | 1 | 705 |
| HOME21_C_F8FAFF | #F8FAFFFF | 3 | 706 |
| HOME21_C_FF6B6E | #FF6B6EFF | 2 | 707 |
| HOME21_C_FFBE73 | #FFBE73FF | 0 | 708 |
| HOME21_C_FFC379 | #FFC379FF | 2 | 709 |
| HOME21_C_FFFFFF16 | #FFFFFF16 | 1 | 710 |
| HOME21_C_FFFFFF1C | #FFFFFF1C | 0 | 711 |
| HOME21_C_FFFFFF21 | #FFFFFF21 | 2 | 712 |
| HOME21_C_FFFFFF2B | #FFFFFF2B | 0 | 713 |
| HOME21_C_FFFFFF30 | #FFFFFF30 | 0 | 714 |
| HOME21_C_FFFFFF55 | #FFFFFF55 | 0 | 715 |
| HOME21_C_FFFFFFBA | #FFFFFFBA | 0 | 716 |
| HOME21_C_FFFFFFFF | #FFFFFFFF | 3 | 717 |

### flow00-e21-* (Fluxo 00, entrada 2.1) (95)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| FLOW00_E21_ACO_1 | #DCE0EDFF | 1 | 342 |
| FLOW00_E21_ACO_2 | #333642FF | 1 | 343 |
| FLOW00_E21_ACO_3 | #6E7584FF | 1 | 344 |
| FLOW00_E21_ACO_4 | #A3A9B0FF | 1 | 345 |
| FLOW00_E21_ALERTA | #ECD294FF | 1 | 346 |
| FLOW00_E21_ALUMINIO_1 | #97A5AFFF | 1 | 347 |
| FLOW00_E21_ALUMINIO_2 | #46505BFF | 1 | 348 |
| FLOW00_E21_ALUMINIO_3 | #252932FF | 1 | 349 |
| FLOW00_E21_ALUMINIO_4 | #555E68FF | 1 | 350 |
| FLOW00_E21_AMBIENTE_1 | #06070A50 | 1 | 351 |
| FLOW00_E21_AMBIENTE_2 | #08080966 | 1 | 352 |
| FLOW00_E21_AMBIENTE_3 | #050609CF | 1 | 353 |
| FLOW00_E21_ANTERIOR | #F9D9BDFF | 1 | 354 |
| FLOW00_E21_APOIO | #E0E0E0FF | 1 | 355 |
| FLOW00_E21_ARO_SETINHA | #FFFFFF38 | 1 | 356 |
| FLOW00_E21_ATALHO | #FFFFFF15 | 1 | 357 |
| FLOW00_E21_BARRA_1 | #DE97A2FF | 1 | 358 |
| FLOW00_E21_BARRA_2 | #F9B999FF | 1 | 359 |
| FLOW00_E21_BARRA_3 | #FFDBAFFF | 1 | 360 |
| FLOW00_E21_BARRA_LUZ | #FFAD7D55 | 1 | 361 |
| FLOW00_E21_BASE | #08090DFF | 1 | 362 |
| FLOW00_E21_CARTAZ_SOMBRA | #000000C9 | 1 | 363 |
| FLOW00_E21_CENARIO_AZUL_1 | #475E69FF | 1 | 364 |
| FLOW00_E21_CENARIO_AZUL_2 | #153041FF | 1 | 365 |
| FLOW00_E21_CENARIO_RUBI_1 | #6F3029FF | 1 | 366 |
| FLOW00_E21_CENARIO_RUBI_2 | #371D21FF | 1 | 367 |
| FLOW00_E21_CONTRASTE_1 | #07080CF6 | 1 | 368 |
| FLOW00_E21_CONTRASTE_2 | #08090DDD | 1 | 369 |
| FLOW00_E21_CONTRASTE_3 | #08090D61 | 1 | 370 |
| FLOW00_E21_CONTRASTE_4 | #07080D19 | 1 | 371 |
| FLOW00_E21_CURSOR | #F5A9CCFF | 1 | 372 |
| FLOW00_E21_DISCRETO | #5A5B61DD | 1 | 373 |
| FLOW00_E21_DISCRETO_ARO | #BBBBBBFF | 1 | 374 |
| FLOW00_E21_DIVISAO | #FFFFFF26 | 1 | 375 |
| FLOW00_E21_ETAPA | #FFD7BAFF | 1 | 376 |
| FLOW00_E21_FAISCA | #FFEEDBFF | 1 | 377 |
| FLOW00_E21_FIO_ATIVO | #FFFFFF52 | 1 | 378 |
| FLOW00_E21_FULGOR | #FF975BFF | 1 | 379 |
| FLOW00_E21_GELO_A | #A1E3F4FF | 1 | 380 |
| FLOW00_E21_GELO_B | #94D6E7FF | 1 | 381 |
| FLOW00_E21_HALO | #EE955D96 | 1 | 382 |
| FLOW00_E21_ICONE | #EEF0F5FF | 1 | 383 |
| FLOW00_E21_LAVAGEM_1 | #FFC39712 | 1 | 384 |
| FLOW00_E21_LAVAGEM_2 | #FF9B8320 | 1 | 385 |
| FLOW00_E21_LAVAGEM_3 | #FFC78E17 | 1 | 386 |
| FLOW00_E21_LAVAGEM_4 | #FFD5AF00 | 1 | 387 |
| FLOW00_E21_LEGENDA | #0708099B | 1 | 388 |
| FLOW00_E21_LEITURA_1 | #07080A38 | 1 | 389 |
| FLOW00_E21_LEITURA_2 | #07070B00 | 1 | 390 |
| FLOW00_E21_LEITURA_3 | #05060AA3 | 1 | 391 |
| FLOW00_E21_LUZ_AMBAR | #DA92692F | 1 | 392 |
| FLOW00_E21_LUZ_AZUL | #8CAAF133 | 1 | 393 |
| FLOW00_E21_LUZ_CARTAZ | #6478AD4D | 1 | 394 |
| FLOW00_E21_LUZ_CONTROLE | #6599BB57 | 1 | 395 |
| FLOW00_E21_LUZ_ORIGINAL | #D6866040 | 1 | 396 |
| FLOW00_E21_LUZ_PAREADO | #DC9F6645 | 1 | 397 |
| FLOW00_E21_LUZ_PERFIL | #645DB05A | 1 | 398 |
| FLOW00_E21_LUZ_STUDIO | #EA996C4F | 1 | 399 |
| FLOW00_E21_MOLDURA_1 | #2C3039FF | 1 | 400 |
| FLOW00_E21_MOLDURA_2 | #10141CFF | 1 | 401 |
| FLOW00_E21_MOLDURA_4 | #242B38FF | 1 | 402 |
| FLOW00_E21_NEUTRO | #BEC0CDFF | 1 | 403 |
| FLOW00_E21_OK | #93EBC4FF | 1 | 404 |
| FLOW00_E21_ORBITA_IRIS | #CCA6FFFF | 1 | 405 |
| FLOW00_E21_ORBITA_MEL | #FFD493FF | 1 | 406 |
| FLOW00_E21_ORBITA_ROSA | #FF99AEFF | 1 | 407 |
| FLOW00_E21_ORLA | #FFBDD8FF | 1 | 408 |
| FLOW00_E21_PENDENTE | #B6B7C4FF | 1 | 409 |
| FLOW00_E21_PENUMBRA | #686CAD37 | 1 | 410 |
| FLOW00_E21_PO | #FFE6D0FF | 1 | 411 |
| FLOW00_E21_PONTO | #B1B2C1FF | 1 | 412 |
| FLOW00_E21_PRONTO | #F9F9FCFF | 1 | 413 |
| FLOW00_E21_PULSO | #FFD59288 | 1 | 414 |
| FLOW00_E21_REFLEXO | #F2809785 | 1 | 415 |
| FLOW00_E21_ROSA_A | #F6CCBEFF | 1 | 416 |
| FLOW00_E21_ROSA_B | #E9BFB1FF | 1 | 417 |
| FLOW00_E21_SELO | #E5CEC1FF | 1 | 418 |
| FLOW00_E21_SETA | #C5C8D5FF | 1 | 419 |
| FLOW00_E21_SETINHA | #FFFFFF09 | 1 | 420 |
| FLOW00_E21_SOLIDO | #24252AFF | 1 | 421 |
| FLOW00_E21_SUAVE | #C2C3CAFF | 1 | 422 |
| FLOW00_E21_TARJA | #08090CBA | 1 | 423 |
| FLOW00_E21_TECLA | #C83D80FF | 1 | 424 |
| FLOW00_E21_TINTA | #101115FF | 1 | 425 |
| FLOW00_E21_TINTA_FRACA | #3C4450FF | 1 | 426 |
| FLOW00_E21_TV_CONTRASTE_1 | #00000014 | 1 | 427 |
| FLOW00_E21_TV_CONTRASTE_2 | #11121A03 | 1 | 428 |
| FLOW00_E21_TV_CONTRASTE_3 | #08091200 | 1 | 429 |
| FLOW00_E21_TV_CONTRASTE_4 | #030509A3 | 1 | 430 |
| FLOW00_E21_TV_FRISO | #B5BECA85 | 1 | 431 |
| FLOW00_E21_TV_SOMBRA | #000000BA | 1 | 432 |
| FLOW00_E21_VALOR | #E4E5EDFF | 1 | 433 |
| FLOW00_E21_VIDRO | #0506084D | 1 | 434 |
| FLOW00_E21_VIDRO_CELULAR | #030406FF | 1 | 435 |
| FLOW00_E21_VINCULO | #0E121AD6 | 1 | 436 |

### aj-* (Ajustes) (59)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| AJ_EMBLEMA_1 | #2E2E36FF | 7 | 186 |
| AJ_EMBLEMA_2 | #1D1D23FF | 5 | 187 |
| AJ_FOCO_CLARO_2 | #ECEEF2FF | 2 | 188 |
| AJ_FOCO_TINTA | #0B0C0EFF | 380 | 189 |
| AJ_FUNDO_AZUL | #162238FF | 1 | 190 |
| AJ_FUNDO_BASE | #120A12FF | 2 | 191 |
| AJ_FUNDO_ESQ | #2A1027FF | 1 | 192 |
| AJ_FUNDO_MEIO | #4A1C3EFF | 2 | 193 |
| AJ_FUNDO_VEU | #0000008C | 4 | 194 |
| AJ_FUNDO_VIOLETA | #1E1538FF | 1 | 195 |
| AJ_MARCA_ALLDEBRID | #FAC333FF | 5 | 196 |
| AJ_MARCA_DISCORD | #5865F2FF | 2 | 197 |
| AJ_MARCA_EMBY | #52B54BFF | 5 | 198 |
| AJ_MARCA_JELLYFIN | #00A4DCFF | 5 | 199 |
| AJ_MARCA_M3U | #F0905AFF | 13 | 200 |
| AJ_MARCA_PLEX | #E5A00DFF | 2 | 201 |
| AJ_MARCA_PREMIUMIZE | #E0565BFF | 4 | 202 |
| AJ_MARCA_REALDEBRID | #9CCB6BFF | 2 | 203 |
| AJ_MARCA_SIMKL | #D9DDE8FF | 3 | 204 |
| AJ_MARCA_STALKER | #9B8CFFFF | 13 | 205 |
| AJ_MARCA_TORBOX | #04BF8AFF | 4 | 206 |
| AJ_MARCA_TRAKT | #ED1C24FF | 35 | 207 |
| AJ_MARCA_XTREAM | #5AA9F0FF | 475 | 208 |
| AJ_PECA_00A4DC | #00A4DCFF | 0 | 209 |
| AJ_PECA_00E054 | #00E054FF | 3 | 210 |
| AJ_PECA_01B4E4 | #01B4E4FF | 5 | 211 |
| AJ_PECA_04BF8A | #04BF8AFF | 1 | 212 |
| AJ_PECA_0C0E14 | #0C0E14FF | 5 | 213 |
| AJ_PECA_101116 | #101116FF | 20 | 214 |
| AJ_PECA_1276CE | #1276CEFF | 21 | 215 |
| AJ_PECA_218649 | #218649FF | 9 | 216 |
| AJ_PECA_26272E | #26272EFF | 9 | 217 |
| AJ_PECA_4284CA | #4284CAFF | 3 | 218 |
| AJ_PECA_52B54B | #52B54BFF | 0 | 219 |
| AJ_PECA_5C6270 | #5C6270FF | 7 | 220 |
| AJ_PECA_85878E | #85878EFF | 1 | 221 |
| AJ_PECA_8A8C93 | #8A8C93FF | 1 | 222 |
| AJ_PECA_8C7F6A | #8C7F6AFF | 1 | 223 |
| AJ_PECA_8FB8FF | #8FB8FFFF | 10 | 224 |
| AJ_PECA_9B54C8 | #9B54C8FF | 2 | 225 |
| AJ_PECA_9B8CFF | #9B8CFFFF | 1 | 226 |
| AJ_PECA_B79CFF | #B79CFFFF | 4 | 227 |
| AJ_PECA_B85A09 | #B85A09FF | 2 | 228 |
| AJ_PECA_B8D995 | #B8D995FF | 2 | 229 |
| AJ_PECA_C8A24B | #C8A24BFF | 2 | 230 |
| AJ_PECA_E8E8E8 | #E8E8E8FF | 1 | 231 |
| AJ_PECA_ED1C24 | #ED1C24FF | 1 | 232 |
| AJ_PECA_F0905A | #F0905AFF | 3 | 233 |
| AJ_PECA_F5C518 | #F5C518FF | 18 | 234 |
| AJ_PECA_F7C600 | #F7C600FF | 4 | 235 |
| AJ_PECA_FA320A | #FA320AFF | 6 | 236 |
| AJ_PECA_FAC333 | #FAC333FF | 0 | 237 |
| AJ_PECA_FFCC00 | #FFCC00FF | 4 | 238 |
| AJ_PECA_FUNDO_1 | #222228FF | 4 | 239 |
| AJ_PECA_FUNDO_2 | #131318FF | 4 | 240 |
| AJ_PECA_GRAFITE | #A6ABB2FF | 12 | 241 |
| AJ_PECA_LEGENDA_AMARELA | #FFDE30FF | 5 | 242 |
| AJ_PECA_LEGENDA_PRETA | #121212FF | 13 | 243 |
| AJ_PECA_PASTEL | #F1BDABFF | 2 | 244 |

### sense-* (46)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| SENSE_ANOTADO | #B6C5FFFF | 4 | 787 |
| SENSE_ATENCAO | #F0B05EFF | 2 | 788 |
| SENSE_BLOCO | #15171DFF | 4 | 789 |
| SENSE_BLUE | #3D7BFFFF | 22 | 790 |
| SENSE_BOTAO | #FFFFFF1F | 3 | 791 |
| SENSE_BOTAO_ICONE | #FFFFFFD0 | 2 | 792 |
| SENSE_BOTAO_SETA | #FFFFFFA6 | 1 | 793 |
| SENSE_BRANCO_08 | #FFFFFF14 | 2 | 794 |
| SENSE_BRANCO_11 | #FFFFFF1C | 1 | 795 |
| SENSE_BRANCO_12 | #FFFFFF1F | 2 | 796 |
| SENSE_BRANCO_14 | #FFFFFF24 | 3 | 797 |
| SENSE_BRANCO_17 | #FFFFFF2B | 1 | 798 |
| SENSE_BRANCO_18 | #FFFFFF2E | 1 | 799 |
| SENSE_BRANCO_20 | #FFFFFF33 | 1 | 800 |
| SENSE_BRANCO_24 | #FFFFFF3D | 1 | 801 |
| SENSE_BRANCO_25 | #FFFFFF40 | 3 | 802 |
| SENSE_CAMPO_1 | #2B5CB8FF | 2 | 803 |
| SENSE_CAMPO_2 | #244491FF | 2 | 804 |
| SENSE_CAMPO_3 | #1D2C62FF | 2 | 805 |
| SENSE_CAMPO_4 | #1B2350FF | 2 | 806 |
| SENSE_CAMPO_FUNDO | #0B1120FF | 3 | 807 |
| SENSE_CAMPO_LUZ | #FFFFFF17 | 2 | 808 |
| SENSE_CARD_SOMBRA | #000000B3 | 1 | 809 |
| SENSE_CYAN | #12F2FFFF | 17 | 810 |
| SENSE_DURACAO | #AEBBF08C | 1 | 811 |
| SENSE_EPISODIO | #232842F2 | 2 | 812 |
| SENSE_FAIXA | #0D0F16D9 | 1 | 813 |
| SENSE_GELO | #CFDCFFFF | 12 | 814 |
| SENSE_LINHA | #14161BFF | 1 | 815 |
| SENSE_LINHA_FOCO | #1E212FFF | 1 | 816 |
| SENSE_MAGENTA | #E24DFFFF | 6 | 817 |
| SENSE_MOTIVO | #17191FFF | 1 | 818 |
| SENSE_MOTIVO_FOCO | #22263AFF | 1 | 819 |
| SENSE_NOITE | #07080BFF | 3 | 820 |
| SENSE_NOITE_00 | #07080B00 | 2 | 821 |
| SENSE_NOITE_04 | #07080B0A | 1 | 822 |
| SENSE_NOITE_19 | #07080B30 | 1 | 823 |
| SENSE_NOITE_38 | #07080B60 | 3 | 824 |
| SENSE_NOITE_66 | #07080BA8 | 1 | 825 |
| SENSE_NOITE_92 | #07080BEB | 2 | 826 |
| SENSE_PAGINA | #08090CFF | 1 | 827 |
| SENSE_PORTA | #17191FFF | 1 | 828 |
| SENSE_SELO | #0B0D16FF | 2 | 829 |
| SENSE_SEM_FOTO | #1B1E2BFF | 3 | 830 |
| SENSE_VEU | #050608FF | 3 | 831 |
| SENSE_VIOLET | #8A3BFFFF | 13 | 832 |

### glass-* (vidro) (31)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| GLASS_BG | #0B0C0EFF | 128 | 463 |
| GLASS_CHIP | #FFFFFF14 | 231 | 464 |
| GLASS_CTA_BASE | #0B0D1266 | 0 | 465 |
| GLASS_DIVIDER | #FFFFFF14 | 170 | 466 |
| GLASS_FG | #F3F2EFFF | 6715 | 467 |
| GLASS_FG_2 | #F3F2EFE0 | 51 | 468 |
| GLASS_FG_3 | #F3F2EFA8 | 12 | 469 |
| GLASS_FG_32 | #F3F2EF52 | 44 | 470 |
| GLASS_FG_38 | #F3F2EF61 | 46 | 471 |
| GLASS_FG_4 | #F3F2EF9E | 8 | 472 |
| GLASS_FG_45 | #F3F2EF73 | 94 | 473 |
| GLASS_FG_5 | #F3F2EF8C | 21 | 474 |
| GLASS_FG_55 | #F3F2EF8C | 98 | 475 |
| GLASS_FG_6 | #F3F2EF73 | 3 | 476 |
| GLASS_FG_62 | #F3F2EF9E | 150 | 477 |
| GLASS_FG_66 | #F3F2EFA8 | 815 | 478 |
| GLASS_FG_7 | #F3F2EF61 | 0 | 479 |
| GLASS_FG_88 | #F3F2EFE0 | 603 | 480 |
| GLASS_HIGHLIGHT | #FFFFFF1A | 27 | 481 |
| GLASS_INFO | #FFFFFF0D | 35 | 482 |
| GLASS_ISLAND | #0E0F12CC | 48 | 483 |
| GLASS_KEY | #FFFFFF12 | 56 | 484 |
| GLASS_MODAL | #0E0F12DB | 42 | 485 |
| GLASS_MUT | #A3A19CFF | 94 | 486 |
| GLASS_ROW_FOCUS | #FFFFFF1F | 44 | 487 |
| GLASS_SEG | #FFFFFF0F | 65 | 488 |
| GLASS_SEG_ON | #FFFFFF24 | 139 | 489 |
| GLASS_SOLID | #15161AFF | 98 | 490 |
| GLASS_TINTA | #0D0F13FF | 53 | 491 |
| GLASS_VIVID_OCHRE_STROKE | #FFFBE080 | 0 | 492 |
| GLASS_VIVID_OCHRE_TEXT | #141000FF | 0 | 493 |

### av-* / avatar-* (30)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| AV_ACCENT_0 | #5642EDFF | 1 | 246 |
| AV_ACCENT_1 | #0684DBFF | 1 | 247 |
| AV_ACCENT_2 | #CD3455FF | 2 | 248 |
| AV_ACCENT_3 | #0C988BFF | 2 | 249 |
| AV_ACCENT_4 | #E58A1EFF | 1 | 250 |
| AV_HAIR_0 | #292334FF | 1 | 251 |
| AV_HAIR_1 | #724434FF | 1 | 252 |
| AV_HAIR_2 | #E7BC78FF | 1 | 253 |
| AV_HAIR_3 | #E2DCF0FF | 1 | 254 |
| AV_HAIR_4 | #6847BBFF | 1 | 255 |
| AV_SKIN_0 | #FFDFBDFF | 1 | 256 |
| AV_SKIN_1 | #F6B185FF | 1 | 257 |
| AV_SKIN_2 | #C57B50FF | 4 | 258 |
| AV_SKIN_3 | #914F35FF | 1 | 259 |
| AV_SKIN_4 | #643527FF | 1 | 260 |
| AV_STUDIO_BACK_FOCUS | #383445FF | 2 | 261 |
| AV_STUDIO_BTN | #FFFFFF0E | 6 | 262 |
| AV_STUDIO_BTN_FG | #E6E3EEFF | 2 | 263 |
| AV_STUDIO_BTN_ON | #484068FF | 1 | 264 |
| AV_STUDIO_FG | #F6F5FCFF | 17 | 265 |
| AV_STUDIO_GLOW | #9381FF52 | 2 | 266 |
| AV_STUDIO_KICKER | #BCB5EFFF | 4 | 267 |
| AV_STUDIO_MUTED | #AAA8B9FF | 8 | 268 |
| AV_STUDIO_SAVE | #6A50E9FF | 1 | 269 |
| AV_STUDIO_SAVE_FOCUS | #FAFAFFFF | 2 | 270 |
| AV_STUDIO_SAVE_INK | #171525FF | 4 | 271 |
| AV_STUDIO_SEP | #FFFFFF13 | 10 | 272 |
| AV_STUDIO_SWATCH_GLOW | #D8CDFF57 | 2 | 273 |
| AV_STUDIO_VEIL | #10101788 | 11 | 274 |
| AVATAR_VIOLET | #7C5CFFFF | 33 | 275 |

### p8-* (28)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| P8_CINEMA_FILL | #FFAF82FF | 2 | 724 |
| P8_CINEMA_KICKER | #FFDBB9FF | 2 | 725 |
| P8_CINEMA_SCRIM_B | #0A090CC9 | 3 | 726 |
| P8_CINEMA_SCRIM_L | #100C0BDB | 1 | 727 |
| P8_CINEMA_SCRIM_R | #100B0860 | 1 | 728 |
| P8_DUST | #FFF8EFFF | 2 | 729 |
| P8_HALO_CYAN | #76D6E6FF | 5 | 730 |
| P8_HALO_VIOLET | #B397FAFF | 2 | 731 |
| P8_HALO_WARM | #FFAE74FF | 3 | 732 |
| P8_KICKER | #FFFFFF88 | 0 | 733 |
| P8_LOGO_GLOW | #5465FC3D | 2 | 734 |
| P8_MANAGE_BG | #171416BA | 2 | 735 |
| P8_MANAGE_FG | #D4D0DAFF | 1 | 736 |
| P8_MANAGE_FOCUS_B | #E5E7F1FF | 3 | 737 |
| P8_MANAGE_GLOW | #CEDBFF33 | 4 | 738 |
| P8_MANAGE_INK | #141521FF | 16 | 739 |
| P8_NAME_REST | #C1BDC9FF | 4 | 740 |
| P8_PIN_FG | #D2CFD9FF | 1 | 741 |
| P8_SUBTITLE | #D1CDD5FF | 1 | 742 |
| P8_VEIL_BASE | #070911FF | 2 | 743 |
| P8_VEIL_BURST | #6492FFFF | 1 | 744 |
| P8_VEIL_INIT | #4A74D9FF | 2 | 745 |
| P8_VEIL_PAL_0 | #DE734AFF | 1 | 746 |
| P8_VEIL_PAL_1 | #31AEC0FF | 2 | 747 |
| P8_VEIL_PAL_2 | #936FD9FF | 2 | 748 |
| P8_VEIL_PAL_3 | #5F8CDBFF | 3 | 749 |
| P8_VEIL_PAL_4 | #EBB05FFF | 1 | 750 |
| P8_VEIL_SKY | #5A6BAFFF | 2 | 751 |

### profile-* (22)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| PROFILE_1 | #7C5CFFFF | 26 | 761 |
| PROFILE_2 | #E0565BFF | 13 | 762 |
| PROFILE_3 | #00A88FFF | 24 | 763 |
| PROFILE_4 | #F0A030FF | 17 | 764 |
| PROFILE_5 | #3D8BFFFF | 28 | 765 |
| PROFILE_6 | #E05AA0FF | 12 | 766 |
| PROFILE_PICKER_1 | #1E88E5FF | 1 | 767 |
| PROFILE_PICKER_10 | #D81B60FF | 1 | 768 |
| PROFILE_PICKER_11 | #00897BFF | 1 | 769 |
| PROFILE_PICKER_12 | #5E35B1FF | 1 | 770 |
| PROFILE_PICKER_13 | #7CB342FF | 1 | 771 |
| PROFILE_PICKER_14 | #039BE5FF | 1 | 772 |
| PROFILE_PICKER_15 | #FFB300FF | 1 | 773 |
| PROFILE_PICKER_16 | #6D4C41FF | 1 | 774 |
| PROFILE_PICKER_2 | #E53935FF | 1 | 775 |
| PROFILE_PICKER_3 | #43A047FF | 1 | 776 |
| PROFILE_PICKER_4 | #FB8C00FF | 1 | 777 |
| PROFILE_PICKER_5 | #8E24AAFF | 1 | 778 |
| PROFILE_PICKER_6 | #00ACC1FF | 1 | 779 |
| PROFILE_PICKER_7 | #F4511EFF | 1 | 780 |
| PROFILE_PICKER_8 | #3949ABFF | 1 | 781 |
| PROFILE_PICKER_9 | #C0CA33FF | 1 | 782 |

### eo-* (Episodes Orbit) (20)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| EO_ACCENT | #D93FB5FF | 6 | 322 |
| EO_ACCENT_GLOW | #D93FB533 | 1 | 323 |
| EO_ACCENT_HALO | #D93FB580 | 0 | 324 |
| EO_BG | #08090CFF | 12 | 325 |
| EO_CARD | #14151BFF | 2 | 326 |
| EO_CHIP_ON | #FFFFFF1F | 4 | 327 |
| EO_DONE | #3DD9A0FF | 0 | 328 |
| EO_FRIEND | #7C5CFFFF | 0 | 329 |
| EO_GLASS | #FFFFFF0F | 1 | 330 |
| EO_GLASS_STROKE | #FFFFFF24 | 2 | 331 |
| EO_PROGRESS_TRACK | #FFFFFF2E | 7 | 332 |
| EO_SUMMIT | #FF6B6BFF | 0 | 333 |
| EO_TEXT | #FFFFFFFF | 17 | 334 |
| EO_TEXT_33 | #FFFFFF33 | 0 | 335 |
| EO_TEXT_45 | #FFFFFF59 | 0 | 336 |
| EO_TEXT_66 | #F3F2EFA8 | 2 | 337 |
| EO_TEXT_88 | #F3F2EFE0 | 1 | 338 |
| EO_TEXT_DIM | #FFFFFF80 | 1 | 339 |
| EO_TEXT_MUTED | #D2CBD9FF | 14 | 340 |
| EO_TRAIL_AHEAD | #FFFFFF59 | 1 | 341 |

### flow00-* (20)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| FLOW00_FOCUS_A | #525467FF | 1 | 437 |
| FLOW00_FOCUS_B | #313341FF | 1 | 438 |
| FLOW00_HERO_SCRIM_35 | #0808095A | 1 | 439 |
| FLOW00_HERO_SCRIM_65 | #080809A6 | 23 | 440 |
| FLOW00_HERO_SCRIM_70 | #080809B0 | 1 | 441 |
| FLOW00_HERO_SCRIM_90 | #080809E6 | 16 | 442 |
| FLOW00_HERO_SCRIM_95 | #080809F2 | 22 | 443 |
| FLOW00_HERO_SCRIM_OPEN | #08080900 | 11 | 444 |
| FLOW00_MEDIA_LABEL_SCRIM | #0B0B0CB3 | 13 | 445 |
| FLOW00_MINI_HOME_SCRIM | #0B0B0CE6 | 0 | 446 |
| FLOW00_PHOTO_FIXTURE_DARK | #262A33FF | 0 | 447 |
| FLOW00_PHOTO_FIXTURE_LIGHT | #5B6478FF | 4 | 448 |
| FLOW00_PIN_MODAL | #1B1C26F5 | 1 | 449 |
| FLOW00_PREVIEW_SCRIM | #0B0B0CC7 | 1 | 450 |
| FLOW00_PROGRESS_TRACK | #FFFFFF40 | 9 | 451 |
| FLOW00_SHADOW | #0000005C | 98 | 452 |
| FLOW00_TITLE_SCRIM | #0B0B0CE0 | 15 | 453 |
| FLOW00_TRANSPARENT | #00000000 | 6 | 454 |
| FLOW00_VIGNETTE_EDGE | #0B0B0CCC | 7 | 455 |
| FLOW00_VIGNETTE_OPEN | #0B0B0C00 | 15 | 456 |

### ac-* (paleta de acentos) (14)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| AC_AMBAR | #FFA726FF | 1 | 159 |
| AC_AZUL_ARTICO | #4DE3FFFF | 4 | 160 |
| AC_BRANCO | #FFFFFFFF | 27 | 161 |
| AC_CARMESIM | #FF5252FF | 2 | 162 |
| AC_DOURADO | #FFD45CFF | 1 | 163 |
| AC_ESMERALDA | #66BB6AFF | 0 | 164 |
| AC_GRAFITE | #F3F5F7FF | 15 | 165 |
| AC_JADE | #7BF08DFF | 3 | 166 |
| AC_OCEANO | #42A5F5FF | 5 | 167 |
| AC_OCEANO_22 | #42A5F538 | 0 | 168 |
| AC_OCEANO_35 | #42A5F559 | 0 | 169 |
| AC_OURO_ROSE | #FFB37AFF | 3 | 170 |
| AC_ROSA | #EC407AFF | 6 | 171 |
| AC_VIOLETA | #AB47BCFF | 2 | 172 |

### dock-* (13)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| DOCK_ASSISTINDO | #4CC38AFF | 409 | 309 |
| DOCK_ATIVO | #FFFFFF24 | 3 | 310 |
| DOCK_CAMPO_1 | #FFFFFF42 | 2 | 311 |
| DOCK_CAMPO_2 | #FFFFFF2B | 3 | 312 |
| DOCK_ESCOLHIDO | #FFFFFF40 | 1 | 313 |
| DOCK_FOLHA_1 | #FFFFFFFF | 6 | 314 |
| DOCK_FOLHA_2 | #ECEDF0FF | 5 | 315 |
| DOCK_NOTA | #FFFFFF12 | 3 | 316 |
| DOCK_SEGURAR | #D5D8DEFF | 1 | 317 |
| DOCK_TINTA | #101828FF | 1 | 318 |
| DOCK_TRILHO | #FFFFFF0F | 1 | 319 |
| DOCK_VEU | #080B14FF | 5 | 320 |
| DOCK_VIDRO | #FFFFFF1C | 2 | 321 |

### corrida-* (12)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| CORRIDA_C_050506 | #050506FF | 1 | 291 |
| CORRIDA_C_050508 | #050508FF | 1 | 292 |
| CORRIDA_C_07080A | #07080AFF | 1 | 293 |
| CORRIDA_C_08090A | #08090AFF | 2 | 294 |
| CORRIDA_C_08090B_00 | #08090B00 | 10 | 295 |
| CORRIDA_C_0A0A0D | #0A0A0DFF | 2 | 296 |
| CORRIDA_C_0C0D10 | #0C0D10FF | 4 | 297 |
| CORRIDA_C_161414 | #161414FF | 1 | 298 |
| CORRIDA_C_1A0D0A | #1A0D0AFF | 2 | 299 |
| CORRIDA_C_E9E8E4_00 | #E9E8E400 | 1 | 300 |
| CORRIDA_C_F58221 | #F58221FF | 1 | 301 |
| CORRIDA_C_FFFFFF_00 | #FFFFFF00 | 9 | 302 |

### solid-* / island-solid-* (fallback sólido) (11)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| ISLAND_SOLID_FILL | #1F1F1FEB | 6 | 718 |
| ISLAND_SOLID_FILL_MODAL | #141414F2 | 6 | 719 |
| ISLAND_SOLID_STROKE | #FFFFFF16 | 31 | 720 |
| SOLID_CHIP | #24262CFF | 126 | 834 |
| SOLID_INFO | #1B1C21FF | 62 | 835 |
| SOLID_KEY | #202127FF | 43 | 836 |
| SOLID_LOBBY_BG | #181A1FFF | 10 | 837 |
| SOLID_ROW_FOCUS | #2B2D34FF | 171 | 838 |
| SOLID_SEG | #1D1E23FF | 22 | 839 |
| SOLID_SEG_ON | #34363EFF | 52 | 840 |
| SOLID_SHEET_BG | #121316FF | 16 | 841 |

### v3-* (11)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| V3_AC | #EDC137FF | 0 | 855 |
| V3_BG | #0E0E11FF | 4 | 856 |
| V3_ERRO | #FF5A52FF | 23 | 857 |
| V3_FG | #F5F4F1FF | 0 | 858 |
| V3_FG2 | #B9B8B4FF | 0 | 859 |
| V3_FG3 | #7B7A76FF | 6 | 860 |
| V3_IRIS | #8E9CFFFF | 0 | 861 |
| V3_LINE | #2A2A30FF | 3 | 862 |
| V3_OK | #4CC38AFF | 48 | 863 |
| V3_PANEL | #16161AFF | 0 | 864 |
| V3_PANEL_2 | #1C1C21FF | 0 | 865 |

### addon-* (8)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| ADDON_CYAN | #1B8FB8FF | 2 | 178 |
| ADDON_GREEN | #4C9A4CFF | 5 | 179 |
| ADDON_INDIGO | #5B6BD6FF | 6 | 180 |
| ADDON_OCHRE | #D6A23CFF | 2 | 181 |
| ADDON_PURPLE | #A35BD6FF | 7 | 182 |
| ADDON_SLATE | #7A7F8CFF | 5 | 183 |
| ADDON_TEAL | #2F9E8FFF | 6 | 184 |
| ADDON_TERRACOTA | #C0563CFF | 4 | 185 |

### biblio-* (7)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| BIBLIO_CONTACT | #000000CC | 10 | 278 |
| BIBLIO_DEPTH | #00000099 | 14 | 279 |
| BIBLIO_KEY | #FFFFFF0A | 2 | 280 |
| BIBLIO_LIGHT | #FFFFFF18 | 5 | 281 |
| BIBLIO_LOAD | #FFFFFF18 | 5 | 282 |
| BIBLIO_ROW_GLASS | #FFFFFF33 | 2 | 283 |
| BIBLIO_ROW_SOLID | #40434EFF | 7 | 284 |

### status-* / pressure-* (verde/âmbar/vermelho) (7)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| PRESSURE_CRIT | #E5534BFF | 83 | 758 |
| PRESSURE_OK | #4CC38AFF | 67 | 759 |
| PRESSURE_WARN | #E8B84AFF | 27 | 760 |
| STATUS_GREEN | #66DB8FFF | 61 | 842 |
| STATUS_RED | #EE4D4DFF | 119 | 843 |
| STATUS_RED_TINT | #EE4D4D1F | 5 | 844 |
| STATUS_YELLOW | #F5C84CFF | 86 | 845 |

### cta-* (6)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| CTA_BROTHERS | #D9A25EFF | 0 | 303 |
| CTA_BROTHERS_GLOW | #D9A25E66 | 0 | 304 |
| CTA_BROTHERS_TEXT | #1A1100FF | 0 | 305 |
| CTA_INVITE | #E9D23EFF | 0 | 306 |
| CTA_INVITE_GLOW | #E9D23E66 | 0 | 307 |
| CTA_INVITE_TEXT | #1A1600FF | 0 | 308 |

### accent* (padrão do Pencil) (5)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| ACCENT | #D93FB5FF | 377 | 173 |
| ACCENT_BLOOM | #D93FB52E | 3 | 174 |
| ACCENT_GLOW | #D93FB559 | 7 | 175 |
| ACCENT_INK | #FFFFFFFF | 4 | 176 |
| ACCENT_TITLE | #2D7CA4FF | 0 | 177 |

### pn-* (5)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| PN_FOCO_APERTO | #DDE0E6FF | 1 | 753 |
| PN_FOCO_PE | #ECEEF2FF | 1 | 754 |
| PN_SOMBRA_JUSTA | #0000004D | 1 | 755 |
| PN_SOMBRA_LARGA | #0000006B | 5 | 756 |
| PN_TINTA_2 | #0B0C0EB8 | 1 | 757 |

### text-* (4)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| TEXT_DIM | #FFFFFF80 | 58 | 849 |
| TEXT_MUTED | #FFFFFF99 | 18 | 850 |
| TEXT_PRIMARY | #FFFFFFFF | 678 | 851 |
| TEXT_SECONDARY | #D2CBD9FF | 33 | 852 |

### veu-* / trilho-* (4)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| VEU_MOMENTO_VIDRO | #00000099 | 3 | 866 |
| VEU_PERGUNTA_VIDRO | #00000073 | 33 | 867 |
| VEU_TELA_SOLIDO | #0000006B | 47 | 868 |
| VEU_TELA_VIDRO | #0000004D | 16 | 869 |

### calibra-* (3)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| CALIBRA_LAVADO | #141517FF | 1 | 286 |
| CALIBRA_OPCAO_SOMBRA | #0000008C | 1 | 287 |
| CALIBRA_PAINEL_SOMBRA | #000000A6 | 1 | 288 |

### foco-* (3)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| FOCO_CLARO_AMBAR | #8A5A00FF | 3 | 457 |
| FOCO_CLARO_VERDE | #1B7F46FF | 3 | 458 |
| FOCO_CLARO_VERMELHO | #B3261EFF | 2 | 459 |

### focus-* (3)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| FOCUS_ROW_BG | #F2F7FCFF | 15 | 460 |
| FOCUS_ROW_DETAIL | #405267FF | 30 | 461 |
| FOCUS_ROW_INK | #101C28FF | 33 | 462 |

### bg / bg-neutral (2)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| BG | #09060DFF | 33 | 276 |
| BG_NEUTRAL | #080809FF | 155 | 277 |

### osk-* (2)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| OSK_FOCUS_INK | #18151AFF | 29 | 722 |
| OSK_FOCUS_PAPER | #F8F6F8FF | 11 | 723 |

### qr-* (2)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| QR_INK | #0B0B0CFF | 4 | 783 |
| QR_PAPER | #FFFFFFFF | 21 | 784 |

### surface-* (2)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| SURFACE | #FFFFFF14 | 2 | 847 |
| SURFACE_ACTIVE | #FFFFFF2E | 4 | 848 |

### trilho-* (2)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| TRILHO_OPCAO_SOMBRA | #00000073 | 1 | 853 |
| TRILHO_VEU_LATERAL | #000000E6 | 2 | 854 |

### amber-* (1)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| AMBER | #E8A84BFF | 62 | 245 |

### blue-* (1)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| BLUE | #5B9BFFFF | 11 | 285 |

### card-* (1)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| CARD_SOFT | #FFFFFF0D | 10 | 289 |

### coral-* (1)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| CORAL | #E8844AFF | 2 | 290 |

### gold-* (1)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| GOLD | #F5B93EFF | 74 | 494 |

### green-* (1)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| GREEN | #3DDC84FF | 12 | 495 |

### hero-* (1)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| HERO_PURPLE | #4B1A5AFF | 6 | 496 |

### mint-* (1)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| MINT | #3DD9A0FF | 4 | 721 |

### panel-* (1)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| PANEL | #141415FF | 15 | 752 |

### reaction-* (1)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| REACTION_HEART | #F34468FF | 1 | 785 |

### rose-* (1)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| ROSE | #C0506AFF | 1 | 786 |

### sky-* (1)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| SKY | #5AA9F0FF | 8 | 833 |

### stroke-* (1)

| Token (NV_C_…) | RGBA | Refs | Linha |
|---|---|---:|---:|
| STROKE_SOFT | #FFFFFF24 | 49 | 846 |