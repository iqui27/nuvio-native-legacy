# Fluxo 11 Player · UI, UX e Motion

## Intenção

Entregar o player VOD do Fluxo 11 com comportamento previsível para controle remoto, paridade visual com as folhas aprovadas e movimento que preserve a pose ao interromper, cancelar ou confirmar uma ação. O foco da PR é áudio externo, folhas de fontes e legendas, sincronização, foco e avaliação nos créditos.

## Objetivos

- Manter o foco na origem quando uma folha secundária é cancelada.
- Devolver o foco à chave de áudio depois de confirmar uma fonte externa.
- Mostrar a folha correta após cada estado, com dados reais do player e sem repetir títulos de seção.
- Pausar o temporizador de saída enquanto a avaliação está aberta, inclusive durante Salvo e Desfazer.
- Retomar a contagem somente depois que a avaliação fechar.
- Fazer Back por camada, sem fechar a folha ou o player de forma inesperada.
- Preservar a pose corrente quando uma transição é interrompida.
- Fazer reduced motion cortar a geometria e manter a transição de alfa curta.
- Ter testes headless que cubram foco, cancelamento, confirmação, layout de folha e pausa do temporizador.

## Fora de escopo

- Redesign de Fluxo 05, Guia, Esportes ou outras telas do atlas.
- Alteração dos tokens globais de cor, tipografia ou movimento.
- Certificação de FPS em LG C9, TCL ou outra TV. Essa prova depende da fila física.
- Troca de traduções existentes ou criação de novas chaves.

## Restrições

- A branch alvo é `fix/fluxo11-paridade-tv`, baseada na integração 2.1 local.
- A ilha, o relógio nativo e suas posições continuam sob responsabilidade do player.
- A fonte de verdade de dados é o estado real de `streams`, `faixas`, `legendas` e `posplay`.
- A implementação deve respeitar o comportamento de TV, desktop e toque onde os arquivos já os separam.
- Não introduzir dependência nova.
- A aprovação visual exige captura em 1920×1080. A ausência de captura de TV real será registrada como pendência, sem ser mascarada por teste headless.

## Estados e UX

### Folha de áudio

Estados obrigatórios são repouso, foco, carregamento de fonte externa, lista de versões, lista de faixas da versão, editor de sincronização, cancelamento e confirmação. A lista mantém uma hierarquia única de `Faixas de áudio`, `Som` e `Mais`. O foco visível acompanha a linha atual e os alvos de ponteiro usam a mesma grade usada pelo desenho.

- OK em `Áudio de outra versão` abre a lista de fontes.
- Back na lista retorna à linha de áudio externa e conserva o áudio atual.
- OK em uma versão inicia o áudio externo e retorna à chave.
- Back no editor cancela o deslocamento. OK confirma.
- Back em uma folha secundária retorna à folha anterior. Back na folha raiz fecha a folha.
- Repetição de OK enquanto a tecla está pressionada não confirma uma nova versão.

### Folha de legendas

Estados obrigatórios são recomendações, lista completa, fontes por idioma, busca online, resultado tardio, segunda legenda, AutoSync e ausência de resultados. O foco deve sobreviver à atualização assíncrona por identidade de linha. Uma legenda externa não expõe URL sensível na interface.

### Avaliação nos créditos

A avaliação aparece sobre o player no estado de créditos, com foco inicial definido pelo fluxo. Enquanto estiver aberta, o temporizador do próximo episódio não avança. Salvar, desfazer e fechar preservam essa pausa até a avaliação realmente sair. Ao sair do fim do vídeo, o estado de pausa é descartado para não vazar para o próximo item.

## Motion

- Abertura de folhas usa a curva e duração já adotadas pelo player. A saída usa a duração de saída do contrato da folha.
- A posição, alfa, conteúdo e foco formam uma transição única. Uma interrupção começa da pose desenhada naquele quadro.
- Reduced motion fixa a geometria no destino e usa alfa em 120 ms quando o componente já possui transição de saída.
- Atraso de rede, contagem de mídia e duração de saída são relógios diferentes. Não usar prazo de rede como duração visual.
- O temporizador de `A seguir` é funcional e fica congelado durante avaliação. Motion da avaliação não altera o relógio de mídia.

## Critérios de aceite

- `tests/faixas_audioext_tv.sh` passa nas variantes desktop, webOS e Tizen.
- `tests/f10_lote1_streams_core.sh` passa, incluindo fontes do Fluxo 11 e foco D-pad.
- `tests/legendasui.sh` passa com cache de candidatos, atualização tardia e busca online.
- `tests/f11_lote2_core.sh` passa com pausa, retomada, avaliação, fontes e ausência de próximo episódio.
- `git diff --check` passa.
- A documentação da PR informa exatamente quais testes foram executados, quais capturas foram obtidas e quais validações de hardware permanecem pendentes.

## Evidência conhecida

A branch já contém alterações locais em `src/faixas.c`, `src/legendasui.c`, `src/posplay.c`, `src/reacao.c`, `src/streams.c`, `src/streams_desktop.inc` e nos testes associados. A implementação deve ser revisada contra esta spec antes de adicionar novos caminhos.

## Abordagens consideradas

1. **Aplicar somente código e deixar a documentação para depois.** É rápido, mas perde o vínculo entre estado, movimento e prova visual. Foi descartado porque a PR precisa ser revisável.
2. **Reescrever as folhas como uma camada nova.** Permitiria uma geometria limpa, mas aumenta o risco de regressão e ignora os testes existentes. Foi descartado.
3. **Documentar os contratos atuais, revisar o diff existente, completar apenas lacunas comprovadas e validar com os testes de fluxo.** É a abordagem escolhida porque preserva a implementação nativa e cria provas diretamente ligadas ao comportamento da PR.

## Decisões do builder

- A entrega é feita na branch atual e não cria worktree adicional.
- A documentação fica em `docs/superpowers/specs/` e `docs/superpowers/plans/`.
- O código só muda onde houver uma lacuna demonstrada por teste, contrato ou diff atual.
- A PR permanece sem alegação de paridade de hardware enquanto não houver captura física recente.
