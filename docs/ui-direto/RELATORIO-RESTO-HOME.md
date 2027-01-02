# Relatório — Resto da Home (Dinâmica, TV 1920×1080): app × pranchas

Data: 14/12/2026. Comparação feita só com PNG, reduzidos com `sips -Z 1000`. Medidas convertidas para 1920×1080 (×1,92) e aproximadas. Capturas do app: só `g1` (vidro ligado).

Ficam fora (já decididos): hero grande, fundo, tipografia e contador do título da fileira, espaçamento e brilho de foco, estilos de cartão de catálogo e Continue Watching, Top 10, modal Row style, selo IMDb, nome embaixo da fileira redonda.

## Resumo

| Elemento | Status |
|---|---|
| Pontos de página da hero | quase |
| Topo rolado com a pílula «‹ • Home» (e relógio) | diferente |
| Aviso de fim de lista | diferente |
| Cartão «See all» focado | não capturado |
| Menu de contexto (título) | diferente |
| Menu de contexto (coleção) | não capturado |
| Fileiras sociais (Friends watching, Friends' diary, Trending with friends) | não capturado |

---

## 1. Pontos de página da hero

- **App:** `/tmp/nv-base/h-L2-g1-0-destaque.png`.
- **Pranchas:** MM6l2, OcDC2.
- **Status:** quase.

O que bate:
- Mesmo formato: chevron «‹», pílula ativa branca alongada, pontos cinza e chevron «›».
- São 10 posições nos dois (1 pílula + 9 pontos).
- Alinhados à direita, terminando em x≈1790 nos dois.

Diferenças:
- **Tamanho dos pontos:** cerca de 8 px no app contra cerca de 6 px na prancha.
- **Pílula ativa:** cerca de 25×8 no app contra cerca de 22×6 na prancha.
- **Passo entre pontos:** cerca de 18 px no app contra cerca de 14 px na prancha. Por isso o grupo é mais largo no app: x≈1553–1790 (cerca de 237 px) contra x≈1605–1790 (cerca de 185 px).
- **Posição vertical:** y≈868 no app contra y≈495 na prancha. Isso segue da hero grande (decidida), não é defeito do componente. Ficam na altura do botão «Ver título».
- **Observação fora do componente:** na hero do app não há relógio no canto superior direito. Nas pranchas, a pílula «21:33» fica em x≈1743–1855, y≈30–90.

## 2. Topo rolado com a pílula «‹ • Home»

- **App:** `/tmp/nv-base/h-L2-g1-x-meio-da-rolagem.png`, `h-L2-g1-8-fileira.png` e `h-L2-g1-9-fileira.png`. Conferido também num recorte da faixa de topo em resolução cheia.
- **Prancha:** FnOT8 (e OcDC2, N7ACm, akq49 e xJ7IO, que mostram a mesma pílula).
- **Status:** diferente.

Diferenças:
- **Pílula «‹ • Home»:** não existe no app. Na prancha ela fica em x≈48–190, y≈34–85: cápsula escura com «‹», ponto e «Home» (cerca de 22/600).
- **Relógio:** também não aparece no app com a Home rolada. Na prancha, a pílula «21:33» fica em x≈1743–1855, y≈30–90.
- **Faixa de topo vazia:** no app, a faixa de cima fica cinza-escura e vazia.
  - O primeiro título está em y≈373 no meio da rolagem e em y≈290 nas últimas fileiras.
  - Na prancha, o primeiro título fica em y≈126 e os cartões começam em y≈165.
  - O app desperdiça cerca de 165–250 px no topo e mostra uma fileira a menos.

## 3. Aviso de fim de lista

- **App:** `/tmp/nv-base/h-L2-g1-8-fileira.png` e `h-L2-g1-9-fileira.png` (as duas iguais pelo md5). Conferido também em `/tmp/nv-amigos/h-L2-g1-9-fileira.png`, com recorte da faixa de baixo.
- **Pranchas:** akq49, p4v0gL, A5XOip.
- **Status:** diferente (o aviso não aparece).

Prancha:
- O aviso fica centralizado cerca de 50–60 px abaixo da última fileira.
- Na akq49, a linha 1 fica em y≈981 e a linha 2 em y≈1012.
- Linha 1: ícone de grade + «Room for 2 more rows here» (cerca de 20/400 cinza).
- Linha 2: «Settings · Home rows · Row limit» (cerca de 16/500 cinza).

App:
- A última fileira («Ficção científica - Filme») termina em y≈990.
- Os cerca de 90 px abaixo, até a borda, ficam vazios: sem ícone e sem texto.
- Como a rolagem para com a última fileira colada embaixo e o topo vazio (item 2), o aviso não teria espaço na posição da prancha.
- Não dá para saber pela imagem se o app esconde o aviso porque a Home está no limite de fileiras. A captura não mostra esse estado.

## 4. Cartão «See all» focado

- **App:** `/tmp/nv-seeall/h-L2-g1-4-fileira-lado.png`. Vistos também `h-L2-g1-3-fileira.png` e `h-L2-g1-4-fileira.png` (a `-lado` e a `4-fileira` mostram a mesma cena).
- **Pranchas:** A3hG4P, J04Sv3, xJ7IO. Para comparação, N7ACm.
- **Status:** não capturado.

O que a captura mostra:
- O foco andou até o fim de «Em alta - Série», que é uma fileira Top 10.
- O foco está no 10º cartão (Nancy Drew), com o contador «10/10» e nenhum cartão depois.
- Na prancha N7ACm, o Top 10 também termina em «10/10» sem See all. Então esse fim **bate com a prancha**, mas não exercita o See all.
- O nome da captura é `4-fileira-lado`, não `3`. A fileira 3 desta rodada é «Popular - Filme» (cartões largos), e lá o foco ficou no 1º (1/10).

Para comparar o See all, falta uma captura com o foco no fim de uma fileira de catálogo. Exemplos: «Popular - Filme», «Drama - Filme» ou «Comédia - Filme».

O que a prancha pede:
- Cartão final com o tamanho da fileira, em vidro fosco claro translúcido.
- Seta «→», «See all» (cerca de 20/600) e «120 titles in catalog» (cerca de 14/400 cinza).
- O contador do cabeçalho vira a pílula «See all».

## 5. Menu de contexto (título)

- **App:** `/tmp/nv-ctx/h-ctx-1-menu.png`, com `h-ctx-0-antes.png` como referência.
- **Pranchas:** iinSL (View details em foco) e R61Ml (Saving + rodapé). Tj2mp tem «Row style» em foco e não foi comparada à parte.
- **Status:** diferente.

O que bate:
- Painel escuro vertical ao lado do cartão de origem.
- Cabeçalho com miniatura do pôster, título (cerca de 22/600) e meta («Filme · 2024 · 2 h 04 min»).
- Seções DISCOVER e THIS ROW, esta com o nome da fileira em caixa alta («THIS ROW · POPULAR - FILME»).
- Ícones de linha à esquerda de cada item.
- Cantos arredondados de cerca de 24 px.

Diferenças:
- **Foco do item:** no app é uma pílula **branca/creme** com texto escuro. Na prancha é uma pílula **magenta** plena com brilho magenta e texto escuro.
- **Itens que faltam no app:**
  - no 1º bloco, «Add to a list». O app tem só Ver detalhes, Salvar e Marcar como assistido;
  - em DISCOVER, «More like this», «Not for me» e «Recommend to a friend». O app tem só «Comparar com…».
- **Rodapé:** «Back closes the menu», com ponto magenta (R61Ml), não aparece no app. Na prancha ele só existe nessa variante.
- **Tamanho e posição do painel:**
  - app: x≈808–1225 (cerca de 417 px de largura), y≈157–922 (cerca de 765 px);
  - prancha: x≈745–1181 (cerca de 436 px), y≈115–964 (cerca de 849 px).
  - A prancha é mais alta porque tem mais itens. O app tem vãos maiores entre as seções (divisórias em y≈493 e y≈685).
- **Esmaecimento do fundo:**
  - Prancha: o resto da tela cai para cerca de 30–40% de brilho, e só o cartão de origem fica aceso, com um halo branco difuso.
  - App: só os títulos de fileira escurecem um pouco. Os cartões vizinhos («The Invite», a fileira «Em alta - Série») seguem com o brilho quase igual ao de `h-ctx-0-antes.png`.
  - O cartão de origem mantém o halo azul do foco de antes, e não o halo branco da prancha.
- **Idioma misturado no app:** itens em português («Ver detalhes», «Estilo da fileira») com cabeçalhos em inglês («DISCOVER», «THIS ROW»). As pranchas estão todas em inglês. Pela regra de tradução no merge, isso só vale como nota.
- **Dado:** o cabeçalho do menu diz «Noite de Verão», mas o logo do cartão de origem é «Outcome». É coisa do dado de teste, não do layout.
- **Topo:** a prancha mantém a pílula «‹ • Home» e o relógio por cima do menu. O app não tem nenhum dos dois (ver item 2).

## 6. Menu de contexto (coleção)

- **App:** nenhuma captura.
- **Prancha:** sTCt5 (Pin to Home, Move up, Move down, Hide watched, Row style, Hide row).
- **Status:** não capturado.

## 7. Fileiras sociais

- **App:** `/tmp/nv-amigos/h-L2-g1-0` a `9` e `x-meio-da-rolagem` (todas vistas).
- **Pranchas:**
  - seção 1.5: Ag2Rh, EIrQH, NnFRZ (vista), f0SPst;
  - seção 1.6: OS04Y, P93kf, i2MsKU.
- **Status:** não capturado. Nenhuma fileira social aparece.

Fileiras que aparecem na rodada com dados de amigos:
- Continuar assistindo;
- Popular - Filme;
- Em alta - Série (Top 10);
- Drama - Filme;
- Top 10 · Filmes hoje;
- Comédia - Filme;
- Ficção científica - Filme.

Não há «Friends watching», «Friends' diary», «Trending with friends», nem os estados vazio («Add friends») ou esqueleto.

O único sinal social nas capturas são **chips de avatar** no canto superior esquerdo dos cartões largos de «Popular - Filme» (`h-L2-g1-1/2-fileira.png`):
- Formato: avatares com a inicial colorida («F R +1», «M», «R»), de cerca de 22 px, em x≈115–195, y≈400–425.
- Esse chip não aparece em nenhuma prancha de fileira de catálogo.
- Na prancha NnFRZ, os avatares sociais ficam **embaixo à esquerda sobre a arte**, com cerca de 40 px, seguidos de «+2» e do chip «♡ 2 liked» à direita.
- Embaixo do cartão vêm 3 linhas: «5 friends watched» (cerca de 22/600), o episódio e quem viu, e os nomes e quando.

Para comparar de fato, falta uma captura em que as fileiras sociais apareçam na Home.

---

## Capturas que faltam

1. Foco no fim de uma fileira de catálogo (não Top 10), para ver o cartão See all.
2. Menu de contexto aberto numa fileira de coleção (Studios, Directors…), para comparar com a sTCt5.
3. Home com as fileiras sociais ativas: Friends watching cheio, vazio e em esqueleto; Friends' diary; Trending with friends.
4. A última fileira com espaço abaixo, ou a Home abaixo do limite de fileiras, para ver se o aviso de fim de lista existe em algum estado.
