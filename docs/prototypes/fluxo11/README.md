# Fluxo 11 · Player de TV

![Quatro capturas do app com foco em Legendas, escolha da faixa, pausa e Ficar nos créditos](preview.webp)

A montagem mostra o renderizador nativo em uma cena fixa com dados simulados. A prévia HTML permite repetir o percurso com o teclado, sem conexão e sem gravar dados no perfil. A reprodução, os tempos de espera e as respostas do Sense são simulados na prévia.

## Testar a prévia

Abra `docs/prototypes/fluxo11/index.html` no checkout. Pressione **V** para ir direto ao índice dos menus. Para levar os testes a outra máquina, gere uma cópia com a arte e os ícones incorporados. Execute na raiz do repositório com Python 3.9 ou posterior.

```sh
DIR=$(mktemp -d)
python3 docs/prototypes/fluxo11/montar.py "$DIR/index.html"
printf '%s\n' "$DIR/index.html" "$DIR/menus.html" "$DIR/focos.html"
```

`index.html` e `menus.html` funcionam de forma independente. O segundo abre direto no índice. Mantenha `focos.html` e `index.html` na mesma pasta para comparar os focos. A opção `--arte "$PASTA_DO_FLUXO"` aceita a pasta local do Pencil com as fotos de elenco, capítulos e fonte do estudo. Com a arte do checkout, os atores aparecem com iniciais e os capítulos usam a imagem de capa.

| Controle | O que conferir |
| --- | --- |
| Baixo | Na barra, a fileira Revela abre com a Lente em Legendas. No episódio de exemplo, três atalhos passam a seis. |
| Setas laterais | Na barra, percorrem a linha do tempo. Nos botões, seguem a posição na tela, inclusive com a fileira espelhada. |
| Enter | Equivale a OK. Na barra, pausa ou retoma. Na lista de faixas, confirma a seleção. |
| Escape | Equivale a Voltar. Cancela a prévia de uma escolha e devolve o foco à origem. |
| Espaço | Simula a tecla física de reprodução e pausa. |
| P, G e M | Abrem a personalização, alternam Vidro e Sólido e alternam movimento reduzido, respectivamente. |
| R e F | Simulam uma troca que se resolve sozinha e outra que esgota as tentativas. |
| I ou Enter mantido em Fontes | I explica a alternativa. Segurar Enter abre as ações da fonte. |
| V e Q | Abrem o índice e alternam o foco Claro ou Discreto na prévia individual. |
| ? | Mostra as teclas da simulação. |

Em `focos.html`, use as setas para navegar nos dois menus ao mesmo tempo. **T** amplia uma tela. **Q** alterna Claro e Discreto na tela ampliada. **G** muda o material nos dois lados.

## Índice dos menus

Use **V** ou abra `index.html?view=menus`. No índice, suba até as abas, navegue com as setas e desça para os cartões. **OK** abre o exemplo e **Voltar** retorna ao mesmo cartão. Nos submenus, Voltar recua uma camada por vez.

As oito abas reúnem 96 entradas, com variações da mesma tela. A aba **Folhas** preserva os atalhos do estudo original.

| Tecla | Folha | Tecla | Folha |
| --- | --- | --- | --- |
| 1 | Opções | 7 | Mais controles |
| 2 | Legendas | 8 | Neste episódio |
| 3 | Áudio | 9 | O que eu perdi? |
| 4 | Estilo da legenda | 0 | Cenas marcadas |
| 5 | Fontes | − | Reprodução |
| 6 | Episódios | H | Como foi? |

Use `?tv&view=menus&estudo=folhas` para manter esses atalhos dentro das folhas. No player comum, as teclas de 1 a 6 abrem os botões da fileira.

| Grupo | Percurso |
| --- | --- |
| Legendas | Alterne idiomas e SDH. Compare a segunda legenda, confirme ou cancele o atraso, simule busca sem resultado e refaça a busca. Compare fontes, cores e oito alturas sobre a cena. |
| Som e imagem | Compare faixas e outra versão de áudio. **A** em Áudio alterna Android TV e LG/Samsung. Volume, atraso e modo noite dependem das capacidades do aparelho. |
| Fontes | **OK** troca de fonte. Mantenha **OK** para ações da versão. **I** explica a recomendação. Compare arquivos, cópias, ocultas e o som de outra versão. |
| Estados | Teste lista vazia, carregamento, falha, ausência de oferta e o primeiro acesso. Em Fontes, **T**, **D**, **B**, **O** e **C** mudam texto, expansão, selos, ordem e casos de exemplo. **E** muda o estado da busca e **W** percorre as ofertas. |
| Sala | Compare anfitrião, convidado, espera, desconexão e convites. **S** muda a sala em Opções ou Fontes. Nenhuma ação contata outra pessoa. |
| Momentos | Teste a retomada, a abertura, a pausa, os créditos e a recuperação automática pela Ilha. |
| Movimento | Compare Cresce, Desdobra e Roda em uma lista, uma escolha e uma régua. **K** troca a variação no mesmo ajuste e **M** reduz o movimento. |

A opção Automática usa Roda na lista de legendas, Desdobra nas escolhas curtas e Cresce nos demais ajustes. Essas variações pertencem ao estudo. A prévia simula mídia, serviços, perfis, sala e falhas. O app aplica os recursos disponíveis no aparelho.

## Percursos para revisão

- Em **Ajustes › Reprodução › Botões do player**, compare esquerda e direita com a informação acima e ao lado. No app a preferência vale por perfil e por TV.
- Abra **Legendas** ou **Áudio**, percorra outra faixa e volte. A faixa anterior deve continuar ativa. Repita e confirme com OK.
- Abra **Opções › Proporção**. Teste outro formato e espere quatro segundos. A imagem volta ao formato original. Repita com OK para aplicar.
- Pause e aguarde quatro segundos. Abra uma pessoa do elenco e volte. O foco deve retornar à mesma pessoa.
- Em **Outros testes**, compare a troca em 650 ms, a troca com aviso e o esgotamento das tentativas. Uma interrupção de um vídeo que já tocou só exibe “Retomando…” na Ilha a partir de 900 ms. A espera inclui o tempo já gasto em buffer. O prazo não recomeça a cada fonte. A seleção manual continua disponível.
- Em **Créditos**, deixe o foco em **Ficar**. A contagem para. Ao devolver o foco ao próximo episódio, restam pelo menos dois segundos.

A prancha local `fluxo11.pen` reúne o percurso na página 01, quadro `a7kKPI`. A prévia é `KqEB5` e a gravação do app é `GvhMs`. Na mesma página, o quadro `cyqSG` reúne os menus e o índice interativo `cVSDG`. O quadro `z2HO4` mostra, na ordem da aba **Folhas**, as 12 capturas do app em Rosa com Vidro. A página 03 mantém o estudo das folhas. Para abrir só a área da TV, acrescente `?tv&view=atalhos&cor=rosa` a `index.html`. Outros exemplos são `?tv&view=retomar`, `?tv&view=fontes` e `?tv&view=atalhos&lado=esquerda&info=acima&reduzido&solido`.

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
bash tests/faixas_canal.sh
bash tests/faixas_estilo_ctl.sh
bash tests/faixas_p2b.sh
bash tests/tpk_faixas_saida.sh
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

O teste usa SDL2, SDL2_image, SDL2_ttf e a pilha gráfica do build local. No Linux usa Xvfb. No percurso completo com `NUVIO_SHOT_COESAO=1`, cada material produz 49 BMPs de 1920 × 1080. A pasta de objetos é reutilizável.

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

O modo `--menus` captura as 12 folhas do índice e dez estados intermediários. Ele usa o renderizador do app com mídia e faixas simuladas, três cenas marcadas e um resumo local. O teste percorre Opções com as setas, abre cada destino com OK e confere se Voltar recupera a linha de origem e depois o botão. Em Legendas, volta do tamanho para o estilo, para a lista e para o botão. A avaliação verifica que a contagem do próximo episódio está suspensa.

```sh
VIDRO=1 bash tests/player_osd_novo_shot.sh "$DIR/menus" --menus
```

Cada execução gera 22 BMPs. A variável opcional `NUVIO_SHOT_CREDITOS` define a imagem de fundo da avaliação. As medições de rede continuam vazias na captura offline. Para testar outros recursos de som, use a aba **Som e imagem** da prévia. A disponibilidade no app depende do aparelho e da faixa.

O recorte do Nav21 desenha as quatro posições dos controles em filmes e séries. Confere o sentido das setas, os alvos de clique durante a animação e o primeiro quadro com movimento reduzido. A saída inclui `targets.tsv` e `violacoes.md`. Com `TELASPOLIR_OUT=1`, inclui também uma captura de cada posição.

```sh
TELASPOLIR_OUT=1 bash tests/player_osd_novo_shot.sh "$DIR/nav" --nav21
```

Opcionais para a arte do estudo são `ELENCO` com as fotos `elenco-<nome>.jpg` e `NUVIO_SHOT_CAPS` com `sev-cap1.jpg` a `sev-cap6.jpg`. Para gravar o percurso em MP4, instale FFmpeg com libx264 e use um nome de saída novo.

```sh
VIDRO=1 NUVIO_SHOT_VIDEO="$DIR/player-tv.mp4" bash tests/player_osd_novo_shot.sh "$DIR/vidro"
```

O vídeo usa o relógio do teste e encurta períodos parados. A gravação a 30 quadros por segundo não mede desempenho em TV física. Valide também no aparelho com o controle remoto, duas fontes autorizadas do mesmo episódio e as faixas de áudio e legenda escolhidas.
