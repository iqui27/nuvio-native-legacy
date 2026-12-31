# Design system do Nuvio, como está no código

Este documento descreve a interface da TV do jeito que o código desenha hoje. Ele não propõe nada. Cada valor leva o `arquivo:linha` de onde vem, relativo a `src/` (ou `docs/` quando dito).

- **Código lido:** `integracao/2.1` no commit `399fe1e0e` (31/12/2026). Quando o código mudar, as linhas citadas podem andar; o símbolo citado continua sendo a referência.
- **Tela:** 1920×1080 virtual, TV (layout de TV, sem `NV_TOUCH_UI` nem desktop), salvo quando dito.
- **Fonte de verdade:** o código. Onde o `DESIGN.md` diverge do código está em [06](06-design-md-x-codigo.md). Em 31/12 o dono decidiu botão, foco, interruptor e cartaz; o `DESIGN.md` já traz essas regras e [07](07-padronizacao.md) diz o que muda no código.

## Partes

| Parte | O que cobre |
|---|---|
| [01 · Cor e material](01-cor-e-material.md) | Os 711 tokens `NV_C_*` por família, uso real, cores literais, temas de destaque (`TEMA_ACENTO`), acetinado, cor por título (`corviva.c`), vidro e o sólido do «Vidro fosco» desligado, fundos por tela, cores de status |
| [02 · Tipografia](02-tipografia.md) | Arquivos de fonte do pacote, seleção de peso, os 413 estilos `TXT_*` com corpo e peso, papéis `NV_TXT_*`, tamanhos realmente usados, tinta no foco, corte e quebra, largura medida pelo texto |
| [03 · Espaço, forma e layout](03-espaco-forma-layout.md) | Escala da tela, margens por tela, `layout.h`, larguras das folhas, medidas do Padrão Nuvio, raios, alturas, vãos, tamanhos de cartaz por estilo de fileira, grade de Ajustes e do player |
| [04 · Componentes](04-componentes.md) | Cada função que desenha botão, interruptor, linha, aba, chip, tecla, campo, cartão, superfície, player e régua: medidas, estados, ajustes que obedece e quem chama. Matriz tela × componente |
| [05 · Foco e movimento](05-foco-e-movimento.md) | Os estilos de foco e suas receitas, os ajustes que mudam o foco, escalas por elemento, todas as molas e durações, movimento reduzido, as 9 regras do `MOVIMENTO.md` conferidas no código |
| [06 · DESIGN.md × código](06-design-md-x-codigo.md) | O que o `DESIGN.md` diz e o código não faz |
| [07 · Padronização](07-padronizacao.md) | As quatro decisões do dono de 31/12 (botão, foco, interruptor, cartaz) e o que muda no código |

Cada parte termina com «Divergências encontradas»: só incoerências de fato dentro do código, com citação.

## O mais importante

- **Tokens:** o `DESIGN.md` e `nv_tokens.h` têm os mesmos valores (54 de 55 cores, 15 de 15 papéis de texto). A diferença está no desenho, que nem sempre usa os tokens: 754 chamadas `gfx_cor(` passam cor literal.
- **Botões:** 8 funções desenham o mesmo botão em pílula, com alturas 44/56/60/72, recuos 26/28/32/36 e cinco combinações de texto.
- **Foco:** são quatro materiais (acetinado na cor da arte, papel branco, grafite do player, pílula de acento) e dois seletores de estilo. O botão da página não obedece o «Estilo do foco».
- **Interruptores:** seis formas (64×36, 58×32, 56×32 e 52×30 em três funções).
- **Padrão Nuvio (`pn_*`):** usado só em Perfil, Pessoas, Diário, Cristais, Companion e Trilhas. Home, Detalhes e Biblioteca usam `bt`, `plrui` e `modal21`.
- **Cartaz em foco:** sete números de crescimento em uso.
- **Constantes sem uso:** 116 cores, 121 de 356 constantes de `layout.h`, e `NV_HOLD_OK_MS` 520 (o «segurar OK» real é `NV_HOLD_MS` 700).

## Como foi conferido

- As 1410 citações `arquivo:linha` foram checadas contra o código: todas apontam para um arquivo que existe e uma linha dentro dele.
- Em 325 linhas de tabela com um símbolo e uma citação, o símbolo aparece a até 2 linhas do ponto citado em 261 delas e a até 12 linhas em mais 29. As 32 restantes foram revistas à mão: na maioria a citação aponta a definição certa com outro nome (por exemplo `NV_TXT_OSK_GLYPH_SIZE` para o papel `osk_glyph`).
- Os números do resumo acima foram conferidos de novo direto no código.
- Contagens de uso são ocorrências do nome no código e incluem a definição. Nomes montados por macro (`##`) e estilos pedidos por par numérico não entram nelas.
- **Não verificado:** o custo de desenho durante o movimento (regra 9 do `MOVIMENTO.md`). Nada disto foi visto rodando na TV.
