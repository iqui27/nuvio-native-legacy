# Fluxo 11 · Player de TV

![Quatro capturas do app com foco em Legendas, escolha da faixa, pausa e Ficar nos créditos](preview.webp)

A montagem mostra o renderizador nativo em uma cena fixa com dados simulados. A prévia HTML permite repetir o percurso com o teclado, sem conexão e sem gravar dados no perfil. A reprodução, os tempos de espera e as respostas do Sense são simulados na prévia.

## Testar a prévia

Abra `docs/prototypes/fluxo11/index.html` no checkout. Para levar os testes a outra máquina, gere uma cópia com a arte e os ícones incorporados. Execute na raiz do repositório com Python 3.9 ou posterior.

```sh
DIR=$(mktemp -d)
python3 docs/prototypes/fluxo11/montar.py "$DIR/index.html"
printf '%s\n' "$DIR/index.html" "$DIR/focos.html"
```

O primeiro arquivo funciona sozinho. Mantenha os dois na mesma pasta para comparar os focos. A opção `--arte "$PASTA_DO_FLUXO"` aceita a pasta local do Pencil com as fotos de elenco, capítulos e fonte do estudo. Com a arte do checkout, os atores aparecem com iniciais e os capítulos usam a imagem de capa.

| Controle | O que conferir |
| --- | --- |
| Baixo | Na barra, a fileira Revela abre com a Lente em Legendas. No episódio de exemplo, três atalhos passam a seis. |
| Setas laterais | Na barra, percorrem a linha do tempo. Nos botões, seguem a posição na tela, inclusive com a fileira espelhada. |
| Enter | Equivale a OK. Na barra, pausa ou retoma. Na lista de faixas, confirma a seleção. |
| Escape | Equivale a Voltar. Cancela a prévia de uma escolha e devolve o foco à origem. |
| Espaço | Simula a tecla física de reprodução e pausa. |
| P, G e M | Abrem a personalização, alternam Vidro e Sólido e alternam movimento reduzido, respectivamente. |
| R e F | Simulam uma troca que se resolve sozinha e outra que esgota as tentativas. |
| I ou Enter mantido em Fontes | Mostra os detalhes de uma alternativa. |
| ? | Mostra as teclas da simulação. |

Em `focos.html`, use as setas para navegar nos dois menus ao mesmo tempo. **T** amplia uma tela. **Q** alterna Claro e Discreto na tela ampliada. **G** muda o material nos dois lados.

## Percursos para revisão

- Em **Ajustes › Reprodução › Botões do player**, compare esquerda e direita com a informação acima e ao lado. No app a preferência vale por perfil e por TV.
- Abra **Legendas** ou **Áudio**, percorra outra faixa e volte. A faixa anterior deve continuar ativa. Repita e confirme com OK.
- Abra **Opções › Proporção**. Teste outro formato e espere quatro segundos. A imagem volta ao formato original. Repita com OK para aplicar.
- Pause e aguarde quatro segundos. Abra uma pessoa do elenco e volte. O foco deve retornar à mesma pessoa.
- Em **Outros testes**, compare a troca em 650 ms, a troca com aviso e o esgotamento das tentativas. Uma interrupção de um vídeo que já tocou só exibe “Retomando…” na Ilha a partir de 900 ms. A espera inclui o tempo já gasto em buffer. O prazo não recomeça a cada fonte. A seleção manual continua disponível.
- Em **Créditos**, deixe o foco em **Ficar**. A contagem para. Ao devolver o foco ao próximo episódio, restam pelo menos dois segundos.

A prancha local `fluxo11.pen` reúne o percurso na página 01, quadro `a7kKPI`. A prévia é `KqEB5` e a gravação do app é `GvhMs`. Para abrir só a área da TV, acrescente `?tv&view=atalhos&cor=rosa` a `index.html`. Outros exemplos são `?tv&view=retomar`, `?tv&view=fontes` e `?tv&view=atalhos&lado=esquerda&info=acima&reduzido&solido`.

## Verificação automática

Com Node.js, Playwright com relógio simulado e Chromium instalados, use a pasta gerada acima. Se necessário, defina `PLAYWRIGHT_PATH` com a pasta do pacote Playwright e `PLAYWRIGHT_EXECUTABLE_PATH` com o executável do navegador.

```sh
FLUXO11_DIR="$DIR" node --test docs/prototypes/fluxo11/browser.test.mjs
```

Os testes abrem páginas offline e falham se a prévia pedir recursos externos. Para exercitar as teclas, as folhas e a máquina de estados do app com SDL, execute os testes nativos.

```sh
bash tests/f11_lote1_core.sh
bash tests/f11_lote2_core.sh
bash tests/ajustes_player_revela.sh
bash tests/folhaplr_foco.sh
bash tests/faixas_audioext_tv.sh
bash tests/player_audio_lembrar.sh
bash tests/player_loading.sh
bash tests/abrecine.sh
bash tests/dvtela.sh
bash tests/f11_pausa.sh
bash tests/posplay.sh
bash tests/player_recuperacao.sh
bash tests/player_recuperacao.sh controle
bash tests/fontesmortas_orcamento.sh
bash tests/i613.sh
```

## Capturar o app

O teste usa SDL2, SDL2_image, SDL2_ttf e a pilha gráfica do build local. No Linux usa Xvfb. Cada material produz 49 BMPs de 1920 × 1080. A pasta de objetos é reutilizável.

```sh
export NV_OBJ="$DIR/objetos"
export NUVIO_SHOT_RELEASE=1 NUVIO_SHOT_COESAO=1 NUVIO_SHOT_TEMA=6
export CENA="$PWD/deploy/app/art/guia20/severance-hero.jpg"
export LOGO="$PWD/deploy/app/art/guia20/severance-logo.png"
export THUMB="$CENA"
VIDRO=1 bash tests/player_osd_novo_shot.sh "$DIR/vidro"
VIDRO=0 bash tests/player_osd_novo_shot.sh "$DIR/solido"
```

Use `NUVIO_SHOT_TEMA=6` para Rosa e `NUVIO_SHOT_TEMA=10` para Azul ártico. Para comparar os materiais, mantenha a mesma cor e o mesmo ajuste de brilho HDR nas duas capturas.

O recorte do Nav21 desenha as quatro posições dos controles em filmes e séries. Confere o sentido das setas, os alvos de clique durante a animação e o primeiro quadro com movimento reduzido. A saída inclui `targets.tsv` e `violacoes.md`. Com `TELASPOLIR_OUT=1`, inclui também uma captura de cada posição.

```sh
TELASPOLIR_OUT=1 bash tests/player_osd_novo_shot.sh "$DIR/nav" --nav21
```

Opcionais para a arte do estudo são `ELENCO` com as fotos `elenco-<nome>.jpg` e `NUVIO_SHOT_CAPS` com `sev-cap1.jpg` a `sev-cap6.jpg`. Para gravar o percurso em MP4, instale FFmpeg com libx264 e use um nome de saída novo.

```sh
VIDRO=1 NUVIO_SHOT_VIDEO="$DIR/player-tv.mp4" bash tests/player_osd_novo_shot.sh "$DIR/vidro"
```

O vídeo usa o relógio do teste e encurta períodos parados. A gravação a 30 quadros por segundo não mede desempenho em TV física. Valide também no aparelho com o controle remoto, duas fontes autorizadas do mesmo episódio e as faixas de áudio e legenda escolhidas.
