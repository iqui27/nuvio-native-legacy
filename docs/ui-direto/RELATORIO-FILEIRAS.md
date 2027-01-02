# Relatório — Home (Dinâmica, TV 1920×1080): estilos de fileira × pranchas do Fluxo 01

Data: 14/12/2026. Só PNG; nenhum `.pen` aberto.

- App: `/tmp/nv-shots/h-L2-g1-*.png` (vidro ligado), 1920×1080, lidas em 1:1 e em recortes. As `g0` não foram usadas na medição.
- Pranchas: `/Volumes/Cache - 2/Nuvio/review-exports/fluxo01/<id>.png`, lidas reduzidas a 1000 px (medidas convertidas ×1,92) e em recortes 1:1.
- Medidas aproximadas, em px de 1920×1080. Pesos de fonte estimados a olho.
- Dados de teste sem rede: artes repetidas e títulos que não batem com a arte não contam.
- Fora da comparação (já decidido): hero grande, fundo, cartão «Pôster grande»/Rico, título da fileira 28/700 #D1D0CD, contador à direita, espaçamentos 28/60 e margem 120, brilho de foco, cartão do Continue Watching.

Capturas por estilo:

| Captura | Fileira em foco | Estilo |
|---|---|---|
| `0-destaque` | Hero Fallout | hero (decidido) |
| `1-fileira` | Continuar assistindo | Continue Watching (decidido) |
| `2-fileira` | Amigos assistindo | social vazio («Adicione amigos») |
| `3-fileira`, `3-fileira-lado` | Popular - Filme | deitado grande com logo + meta |
| `4-fileira` | Em alta - Série | Top 10 numerado |
| `5-fileira` | Drama - Filme | pôster |
| `6-fileira` | Top 10 · Filmes hoje | Top 10 (renderizado como pôster) |
| `7-fileira`, `x-meio-da-rolagem` | Comédia - Filme | deitado com título + meta |
| `8-fileira`, `9-fileira` | Ficção científica - Filme | pôster (8 e 9 são idênticas) |

---

## 1. Pôster

- **Captura:** `h-L2-g1-5-fileira.png` (Drama - Filme, 1/10), `h-L2-g1-8-fileira.png` (Ficção científica - Filme, 1/10).
- **Prancha:** MM6l2 (Top Rated, 2/20); também F5cWJ (Movies).
- **Status:** igual.

Diferenças:
1. Nenhuma diferença concreta no cartão ou na fileira.
   - Cartão: app ≈212×320, prancha ≈211×320. Canto ≈16 px nos dois. Sem texto sob a arte nos dois.
   - Espaço entre cartões: app ≈28, prancha ≈27.
   - Foco: app ≈226×344 (×1,07), prancha ≈225 de largura (×1,07).
2. Cartão «See all» não visto: nenhuma captura chega ao fim da fileira.

## 2. Top 10 numerado

- **Captura:** `h-L2-g1-4-fileira.png` (Em alta - Série, 1/10).
- **Prancha:** oT09L (Top 10 Movies today, 1/10); apncr (3/10) pelo mapa.
- **Status:** diferente.

Diferenças:
1. **Número ao lado em vez de rótulo embaixo.**
   - Prancha: embaixo de cada pôster, ≈18 px abaixo, o número (≈28/700 branco) + «TOP 10» (≈18/600, caixa alta, espaçado).
   - App: numeral gigante (≈190 px de altura, peso ≈800–900, cinza claro ≈#D0D0D4) à esquerda do pôster. O pôster cobre a parte direita do numeral. Não há «TOP 10».
2. **Passo da fileira muito maior.**
   - Prancha: passo ≈238 (pôster 211 + 27), ≈8 pôsteres visíveis.
   - App: passo ≈378 (slot de numeral + pôster), só ≈5 pôsteres visíveis.
3. **Altura da fileira.** No app o numeral fica dentro da altura do pôster. Na prancha o rótulo acrescenta ≈45 px abaixo do pôster.
4. Pôster em si igual (≈212×320, canto ≈16, foco ×1,07).

## 3. Top 10 sem numeração

- **Captura:** `h-L2-g1-6-fileira.png` (Top 10 · Filmes hoje, 1/10).
- **Prancha:** oT09L.
- **Status:** diferente.

Diferenças:
1. **Fileira sai como pôster puro.** O título diz «Top 10», mas não há número nem «TOP 10» sob os pôsteres. Também não usa o numeral gigante da seção 2.
2. A fileira «Top 10» real tem portanto dois desenhos diferentes no app (seções 2 e 3); a prancha tem um só (oT09L).
3. Pôster, espaço e foco iguais à seção 1.

## 4. Deitado grande com logo + meta

- **Captura:** `h-L2-g1-3-fileira.png` (Popular - Filme, 3/10), `h-L2-g1-3-fileira-lado.png` (5/10).
- **Prancha:** XbYhu (Featured this week, 2/12). Parente: BdW3F (Award winners, ≈478×269).
- **Status:** quase.

Diferenças:
1. **Meta diferente.**
   - Prancha: «Movie · Sci-fi · 2024 · 2 h 46», ≈20/500 branco, sem selo.
   - App: «Filme · Drama» + selo amarelo IMDb + nota, ≈22/400. Sem ano e duração.
2. **Fileira rolada com cartão cortado à esquerda.**
   - App: com o 3º ou o 5º focado, o cartão focado fica fixo em x≈1131 e o cartão anterior aparece cortado na borda (x≈−207…433).
   - Prancha: só mostra o 2º focado, com a fileira começando na margem; o estado rolado não aparece.
3. **Espaço entre cartões.** App ≈40 entre cartões sem foco e ≈18 junto ao focado; prancha ≈25 constante.
4. Tamanho bate: app ≈640×360 (foco ≈684×384), prancha ≈640×360 (foco ≈678). Canto ≈16–18 nos dois. Logo sobre a arte, embaixo à esquerda, nos dois.

## 5. Deitado com título + meta

- **Captura:** `h-L2-g1-7-fileira.png` (Comédia - Filme, 1/10), `h-L2-g1-x-meio-da-rolagem.png`.
- **Prancha:** S5TLuy (Netflix, 2/20). Parentes: BdW3F (deitado com meta), XbYhu/H6mAd (Top Rated deitado, só logo).
- **Status:** quase.

Diferenças:
1. **Texto do cartão.**
   - Prancha: logo do título sobre a arte; sem logo, título em ≈26/600 branco, até 2 linhas. Sem linha de meta (S5TLuy, Top Rated em XbYhu).
   - App: título sempre em texto ≈26/400 branco + linha «Filme · Drama» ≈22/400 cinza. Não usa logo, embora a fileira Popular use.
2. **Peso do título.** App ≈400; prancha ≈600.
3. **Tamanho do cartão.** App ≈384×216 (foco ≈410×230); prancha ≈359×200 (S5TLuy, Top Rated em XbYhu).
4. **Borda.** A prancha mostra contorno claro de 1 px no cartão deitado; no app não vi contorno.
5. Espaço entre cartões e canto batem (≈28 e ≈16).

## 6. Social vazio («Adicione amigos»)

- **Captura:** `h-L2-g1-2-fileira.png` (Amigos assistindo, 1/1 em foco); sem foco em `h-L2-g1-1-fileira.png`.
- **Prancha:** F5cWJ (focado, Home rolada), OS04Y (sem foco). Também xUBMP e t4l1FJ pelo mapa.
- **Status:** quase.

Diferenças:
1. **Botão em foco.** Prancha: pílula magenta «OK · add a friend». App: pílula branca com texto escuro.
2. **Linha do código ausente.** Prancha: «Your code: MAYA-4821» (≈14/400 cinza) sob o botão. App: não tem.
3. **Subtítulo sem foco.** Prancha OS04Y quebra em 2 linhas. App corta em 1 linha com «…».
4. Tamanho bate: app ≈932×248 focado e ≈880×235 sem foco; prancha ≈931×250. Avatares, título ≈30/700 e canto ≈20 batem.

## 7. Estilos decididos vistos

- **Hero** (`0-destaque`) e **Continue Watching** (`1-fileira`): fora da comparação.
- O cartão «Pôster grande»/Rico não apareceu em nenhuma captura.

---

## 8. Estilos das pranchas que não apareceram em nenhuma captura

- Rich / Pôster grande (Tetvd, bjoPF, JwtyQ, saEGY, snCCw, H6mAd) — decidido, mas não capturado.
- Cartão final «See all» e pílula «See all» no cabeçalho (J04Sv3, A3hG4P, xJ7IO).
- Top 10 · stacked, em grupos 1–3/4–6/7–9/10 (hSVrI).
- Featured 4:3 com sinopse (gsxtH, bTp3F, rR4M1).
- Award winners, deitado ≈478×269 com logo + meta (BdW3F).
- Upcoming episodes, com selo «New · Fri» / «Dec 17» (wsNPX).
- Resume now, cartão único (GgRmS).
- Saga · in order, linha do tempo com anos (j5dc5).
- Directors (retratos com nome) e Studios (blocos com logo) (H2DHpT, NBVEE).
- Streaming, círculos de ≈90 px (m1XN3K).
- Friends' diary em linha do tempo (Ag2Rh, G10mM, f0SPst, t3GNC7) e agrupado por amigo (EIrQH, idOp8, sZv7u).
- Trending with friends, deitado com avatares (NnFRZ, RWOZi, wIp9S, yrci9, JTtzL).
- Esqueletos de Friends watching e Friends' diary (P93kf, a5kkw, k21gYi, i2MsKU, k84ul).
- Nuvio picks, cartão da largura toda (Yba4H).
- On stage, foco abre painel pôster + info (d5PjkV).
- Split hero (sa7Fh).
- Aviso de fim de lista «Room for 2 more rows here» (p4v0gL, A5XOip, akq49).
