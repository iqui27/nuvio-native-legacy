# Página da coleção · o que é e onde fica

Desenho aprovado em 24/12/2026 (`Fluxo01.pen`, grade "Coleções"). Código em
`src/colecaopag.inc`, incluído por `src/vertudo.c`. Vale só na TV, com uma
coleção aberta (`cpAtivo()`); catálogo, servidor e "Ver tudo" seguem na página antiga.

## Peças
- **Trilho de listas** no topo. Quando não cabe, a pílula "N listas" abre a **lateral**, que
  empurra a página 440 px. Mover na lateral mostra a lista (140 ms); OK fica, Voltar desfaz.
- **Card do título** à direita: arte, logo, dados, gêneros, notas, sinopse, direção, onde ver e
  quatro ações. Dado que falta não deixa buraco: a linha some.
- **Exibição** ao lado do relógio: Grade, Linha do tempo, Fluxo de capas, Ranking, Saga, Décadas,
  Mural, Vitrine e Padrão. Coleção com filtro de gênero ganha um botão à esquerda dela.

## Regras
- Ranking usa a posição da lista. Se a lista não é um ranking, ordena pela nota do IMDb.
- Saga acende o próximo a ver: o título mais antigo ainda não visto.
- Mural: 15 títulos ou mais usam o molde; o resto entra em faixas de 3 e 2 que fecham a largura.
  Com menos de 15, só monta quando a lista termina de carregar. OK vira o cartaz e mostra a ficha.
- Um foco só: com o relógio, o menu ou o Sense em foco, a página apaga o dela (`vertudo_foco_fora`).

## Movimento
Molas `mov_mola_assenta` (w, z): página da lateral 16/0,86; giro do cartaz 10/0,90 e volta 20/1;
foco no Mural 22/0,72. O giro usa `gfx_virar` (perspectiva 2200). Atrás dele a página recua 3,5% e
desfoca com uma cópia só (`gfx_modal_blur`). Com movimento reduzido tudo vira fusão de 120 ms.

## Como provar
`bash tests/colecao_pagina_shot.sh ARTES SAIDA OBJS cena...` na IBM. Cenas: `grade`, `fluxo`, `saga`,
`ranking`, `linha`, `decadas`, `mural`, `vitrine`, com `-carregando`, `-vazia`, `-erro`, `-addon`,
`-tmdb`, `-poucas`, `-uma`, `-diretor`, `-red`, `-tira` e `=teclas`. ARTES traz `slug.jpg`,
`slug-h.jpg`, `slug-logo.png` e `person-nome.jpg` dos títulos de `tests/colecao_pagina_dados.h`.
