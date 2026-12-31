# 06 · DESIGN.md × código

Compara o `DESIGN.md` da pasta das pranchas (fora do repo, junto de `componentes2.lib.pen`) com o código da `integracao/2.1` @ `399fe1e0e`. O `DESIGN.md` não foi alterado. Citações `arquivo:linha` são relativas a `src/`.

## Resumo

- Os **valores** do `DESIGN.md` batem com `nv_tokens.h`: 54 das 55 cores e os 15 papéis de texto são iguais. Os dois saem da mesma biblioteca de pranchas (`nv_tokens.h:1-3`).
- A única cor sem token é `cta-focus-base` #F4F5F7.
- O papel `minimum` existe com outro nome: `NV_TXT_MIN_SIZE` 14 / `NV_TXT_MIN_WEIGHT` 700 (`nv_tokens.h:35-36`).
- O que diverge é o **que o código desenha** e algumas **regras**. A tabela abaixo lista só o que foi conferido no código.

## Onde o desenho difere do DESIGN.md

| Tema | DESIGN.md diz | O código faz | Onde |
|---|---|---|---|
| Fundo do app | `bg` #09060D | O token existe (`nv_tokens.h:276`), mas o fundo pintado por padrão é 0,051 = #0D0D0D (`corviva.c:720-721`). A Home usa `NV_C_BG_NEUTRAL` #080809 (`home.c:1886`, `homem6.c:226`). | 01 §8 |
| Peso 800 | `stat` 44/800 | Não existe arquivo 800 no pacote. `PESO_UI_800` vira Bold 700 (`text.c:569`). | 02 §1, §5 |
| Peso 600 | `num`, `label`, `caption-strong` em 600 | Só a Inter de texto e a JetBrains Sans têm SemiBold. Nas outras famílias 600 cai em Bold (`text.c:554-561`). | 02 §5 |
| Tamanho mínimo | "Nada abaixo de 14px" | Existem estilos de 9, 12 e 13 px em uso: `TXT_AJ_MINI9`, `TXT_AJ_MINI12` (13 px, 17 usos), `TXT_VOD_13M` e outros, quase todos em prévias de Ajustes. | 02 §4 |
| Interruptor | `toggle` 60×34, fundo `accent`, raio 18 | `pn_chave` 64×36, botão de 28, sem cor de destaque: tinta clara a 18% → 100% (`padrao_nuvio.h:301-305`). Há mais cinco formas em uso: 58×32 (`ftv_chave`), 56×32 (`pgInterruptor`) e 52×30 em três drawers (`r2Valor`, `ajustes_ui_interruptor`, `acChaveDes`). | 04 §2 |
| Botão de vidro | `glass-button` 60, padding 32 | `tfBotao` das folhas segue 60/32. O botão do Padrão Nuvio (`pn_botao`) tem 56 (`PN_ACAO_H`, `padrao_nuvio.h:73`). Há 8 drawers de botão em pílula com alturas 44/56/60/72. | 04 §1 |
| Foco branco na Ilha | "Na Ilha, folhas, lista e cartão: branco" | O papel branco do `pn_*` só liga com `pn_ilha`, e só 3 funções o ligam (`travaespera.inc:67,100`, `travanova.inc:202`). As outras chamadas de `pn_botao`/`pn_pilula` em Ilha e folhas seguem o caminho de página, com foco acetinado. | 04, Divergências 5 e 8 |
| Estilo do foco | uma regra | Há dois seletores: `ajustes_foco_branco()` e `ajustes_player_foco` (0/1/2, ligado só com o player visível na TV, `app.c:15292`). `bt` e `pn_pilula` no caminho de página não consultam nenhum dos dois. | 04, 05 §2 |
| Cor de destaque | Padrão "Da arte"; `$accent` #D93FB5 não é o foco | Confere: o padrão de fábrica é o índice 12 "Da arte". A cor de reserva, porém, é o Rosa #C93C87 (`corviva.c:719`), não o `accent` #D93FB5. | 01 §4 |
| Só variável | "Cores vão por variável, nunca hex" | 754 das 3301 chamadas `gfx_cor(` passam RGB literal. As que mais têm: `detail.c` (62), `ajustes_ux_secoes.inc` (60) e `guia.c` (50). | 01 §3 |
| Margem segura | `tv-safe-margin` 48 | `NV_SP_TV_SAFE` 48 convive com uma área segura literal de 80/60 (`layout.h:239-240`). O conteúdo das páginas começa na trilha + 120 (`NV_CONTENT_PAD`). | 03 §1 |
| Cartaz em foco | — (não fixa) | Sete números em uso: 1,06; 1,08 (`FOCO_ZOOM`, `MOVF_CARTAZ`); 1,10 (`PN_CARTAZ`); 1,3 no Palco; 0,09/0,14 sem uso. | 05 §3 |
| Mapas | `docs/padroes-app.md`, `docs/tokens-c.md`, `docs/fluxos/...` | Esses arquivos estão na pasta das pranchas, não no repo. `docs/motion/` é citado no código e não existe. | — |

## O que confere

Raios (`NV_R_*`, `nv_tokens.h:52-65`), espaçamentos (`NV_SP_*`, `nv_tokens.h:68-85`), materiais `glass-*`/`solid-*`, cores de status e os 15 papéis de texto têm os mesmos valores nos dois lados.
