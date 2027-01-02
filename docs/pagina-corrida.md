# Página corrida (no lugar da Órbita)

Branch `pagina-corrida`, sobre `integracao/2.1` (304b815c8). Três commits:
receita única de cor no botão, primeira tela, página completa.

Ajustes › Estilo de página: "Página corrida" grava o mesmo valor 1 que a Órbita
gravava (`ajustes_pagina_corrida()`); `ajustes_pagina_estilo()` devolve sempre
Vitrine.

## Onde está

| Peça | Arquivo |
|---|---|
| Telas, zonas de foco e teclas | `src/corrida.inc` (incluído por `cinemab.inc`) |
| Capítulos e fotos por título | `src/capitulos_titulo.{c,h}` |
| Gravação pelo player e "começar em" | `src/player.c` (`capitulosGuardar`, `player_pedir_posicao`) |
| Foto do capítulo | `miniatura_tv_capitulo_jpg` em `src/miniatura.c` |
| Louro do cartão da média | `deploy/app/art/marcas/louro_{e,d}.png` |
| Cor do botão | `src/acetinado.h` |

## Telas

Filme: Hero, Progresso, Avaliações, Sobre + Elenco, Coleção + Trailers,
Música + Resenhas, Citações, Ficha + Mais como este.
Série: Hero, Episódios, Progresso, Avaliações, Sobre + Elenco,
Temporadas + Trailers, Música + Resenhas, Citações, Ficha + Mais como este.

Cima/Baixo andam entre as partes da tela antes de trocar de tela.

## Comportamentos a saber

- **Progresso de filme** só vira a fita de cenas se o título já tocou nesta TV
  (é quando o player grava os capítulos) e o arquivo tem capítulos. Senão vale a
  tela da Vitrine.
- **Foto do capítulo** só existe onde as miniaturas são feitas no aparelho (LG e
  Tizen .tpk, com o ajuste de miniaturas ligado). No Android, .wgt e desktop a
  cena mostra uma arte do título, que não é a do capítulo.
- Os capítulos são gravados mesmo com a fileira de capítulos do player desligada.

## Preview de TV no Mac (mpv)

- Capítulos (`video_mpv.c`) e prévia de 30 s (`musicaui.c`) funcionam; o app de
  desktop (`NV_DESKTOP_UI`) continua sem prévia.
- Trailer não toca no Mac (`trailer_suportado`): testar na TV.
- O reflexo do foco (`movfoco.h`) mudou para o app inteiro: agora segue o canto
  da peça.

## Pendências

- Testar em TV: desempenho do fundo borrado e das telas com muitas imagens, e a
  gravação de capítulos e fotos numa reprodução de verdade (no Mac os capítulos
  foram semeados pelo teste).
- Foto de capítulo no Android (`miniatura_android.c` não exporta).
- A prévia do ajuste (`ajustes_ux_cenas_titulo.inc`) ainda desenha a Órbita.
- O código da Órbita ficou sem caminho até ele; remover depois de aprovado.
- Traduções novas (9 chaves, 30 idiomas) feitas por IA, sem revisão nativa.

## Testes

Renderizador no Mac: filme (Duna, Matrix, Ruptura) e série (Ruptura) navegaram
por todas as telas, com as checagens de foco, OK no capítulo, leitura de
resenha, troca de temporada e OK no episódio passando. Os programas de teste
ficaram fora do repositório.

A suíte do projeto **não foi concluída**. `tools/idiomas.py` passa e o contrato
de contraste (`tests/acetinado.sh`) passa. Numa rodada parcial falharam os
abaixo, **sem comparação com a base**, então podem ou não ser desta branch:

`credfonte` (símbolo sem definição no link), `detail21` (assert de `nBotoes()==3`,
linha 159), `detail21_legacy_proof`, `detail21_reviews_proof` e `detail_detinfo`
(caminho `/Volumes/ExternalSSD`), `detail_acoes_gap`, `detail_cast_mac_build`
(configuração de servidor), `detail_cast_memoria` (SDL no link),
`detail_cast_ok` (`glance.h`).

Olhar primeiro o `detail21`. Vale conferir também `tests/f08_ajustes_pranchas.c`,
que cita o ajuste de estilo de página.

## Nota no destaque (Vitrine e Pagina corrida)

O destaque segue Ajustes > Notas no titulo e a Ordem das notas, com no maximo tres. Antes mostrava sempre o TMDB (ou o IMDb). O Metacritic leva o logo ao lado do quadrado. A sala do Juntos sem a pagina do titulo continua como antes.

## Segunda passada (29/12, aprovada no canvas)

- Avaliacoes (`src/corrida_aval.inc`): Lista | Regua (escolha salva em `avaliacoes-visao.txt`), todas as fontes ligadas nos Ajustes, MDBList fora da media, cor do filme (a spec do canvas pintava por faixa; o dono aprovou a cor do filme), animacao da spec que toca ao chegar e termina a qualquer tecla.
- Menu "..." do Cinema B (Vitrine e corrida): 400 px, foco branco, "Mais como este" virou "Puxar o fio" (abre o Explorar), sem "assistido" e com "Ler sinopse" so quando o hero corta.
- Musica: vinil saindo da capa, estrelas nas resenhas, "Ver faixas" e Apple Music abrem o painel do album, saiu "Ver todas".
- Sem colecao: trailer grande. Mais como este: nota no cartaz (Trakt agora pede `extended=full,images`).
- Falta: "Ver todos" dos episodios (serie) ainda abre a lista antiga; o desenho novo nao esta mais no canvas. Testes do repo nao foram rodados.

## Terceira passada (29/12)

- Logo no topo (corrida): area 11.000 px2, ate 280x72, x 96, centro y 63.
- Sobre: creditos com foto (equipe.c), classificacao/ano/duracao/generos numa linha.
- Progresso (`src/corrida_telas.inc`): cartao + anel; capitulos, fita (sem capitulos: 7 partes com fundos do titulo, sem Seekr e sem marcar creditos) ou linhas por temporada. Amigos: posicao so em serie; filme nao tem o minuto.
- Sem musica / sem resenha / colecao sem trailers. "Vistos" da colecao nao existe: o anel mostra "Parte x de n".
