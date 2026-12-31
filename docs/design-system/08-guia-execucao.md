# 08 · Guia de execução da padronização (para a sessão de código)

Este guia entrega à sessão de código tudo o que o dono decidiu em 31/12/2026. Você implementa; o desenho já está fechado. **Não reabra decisões.** Se uma peça não couber, se precisar cortar ou adiar algo, ou se faltar uma variável nova, pare e traga o custo ao dono. Nada sai do escopo sem o OK dele, e animação nunca é opcional.

## Fontes da verdade (nesta ordem)

1. `DESIGN.md` (fora do repo, na pasta Nuvio do disco de cache), regra «Padronização» e as subseções de 31/12. A versão longa está em `.impeccable/design-full.md`, ao lado dele.
2. `docs/design-system/07-padronizacao.md`. Diz o que muda no código, com arquivo e linha. Os PRs abaixo seguem a numeração dele.
3. `docs/design-system/04-componentes.md`, `05-foco-e-movimento.md`, `MOVIMENTO.md`, `padrao_nuvio.h`, `movfoco.h`. Mostram as peças que já existem; reaproveite, não duplique.
4. As pranchas do Onlook são o alvo visual. São Samples HTML em `~/Library/Application Support/Onlook Studio/samples/<id>/pages/index.html`. Abra no Chrome e use os botões de cena para ver o movimento.

| Prancha | id (prefixo) | Vale para |
|---|---|---|
| Decisão · Botão / Foco / Interruptor / Cartaz | ver canvas, linha de decisões | PRs 1–4 |
| Biblioteca em lista (prévia rica) | ver canvas, lote «No cartaz» | PR 13 |
| Lote 3 · Grade e fundo | `2f5a6bad` | PR 13b |
| Lote 3 · Collections (opção 2, Pilha) | `4b42f095` | PR 13b |
| Lote 3 · Lists (opção 1, Linha e prévia) | `55d26942` | PR 13b |
| Lote 3 · Menu do filtro | `29fde6cd` | PR 14 |
| Biblioteca · Dica do Source | `7edb5875` | PR 15 |

Nas pranchas o texto está em inglês só porque usam a conta de teste. Na implementação vale o `i18n()` de sempre. A tradução para en e as outras 28 línguas é feita pelo Devin no merge, não aqui.

## Ordem

Uma decisão por PR, da menor para a maior. Cada PR sai da `integracao/2.1` numa branch própria e volta para ela por PR. Nunca dê push direto na `integracao/2.1`.

1. PR 1 · Interruptor `pn_chave` 64×36
2. PR 2 · Cartaz 1,08 / rosto 1,16
3. PR 3 · Botão em pílula 56/44
4. PR 4 · Foco por tipo de peça
5. PRs 5–12 · Segunda rodada: linha, abas, estado, selos, letra, canto, margem, gesto
6. PR 13 · Biblioteca em lista
7. PR 13b · Biblioteca: cabeçalho, grade, fundo, Coleções em Pilha, Listas em linha e prévia
8. PR 14 · `pn_menu`, o menu que sai do botão (Ordenar, Tipo, Gênero, Assistidos, Origem/Fontes)
9. PR 15 · `pn_dica`, o balão de dica (primeiro uso: «All» do Source)

O PR 15 depende do 14, porque usam o mesmo vidro e a mesma ponta. Os PRs 13 e 13b podem andar em paralelo com a segunda rodada.

## Como provar cada PR

- Rode build, harness e capturas fora do Mac, na IBM. O Mac fica só para orquestração. Ao fim de cada pacote, apague o próprio lixo na IBM.
- Antes de pedir merge, veja na TV: C9 (LG) e TCL (Android TV). A C9 está autorizada a instalar e apagar sem perguntar. Desligue o protetor de tela antes de medir.
- Movimento se prova quadro a quadro contra a prancha e a 2.0.8, nunca por média de qps. As regras:
  - o foco acende no lugar;
  - a lista rola;
  - o menu e o balão crescem do botão e recolhem para ele.
- No PR 14, meça o desfoque 40 do menu na C9 e na TCL com a grade atrás. Se uma TV não aguentar, ela usa o sólido e o resto não muda. Traga o número.
- Cada PR leva captura de antes e depois na TV.
- Siga até o merge na 2.1 com tudo verde. Peça OK ao dono só para release, para apagar trabalho alheio, para mexer em conta ou para corte de escopo.

## Cuidados que já sabemos

- Painel de origem (`desenhaOrigensPilula`, `biblioteca.c:7567`): hoje é «sempre sólido, 0 blur» e fica preso na borda direita da TV. O PR 14 troca isso pelo `pn_menu`, ancorado na pílula. Perto da borda direita, o menu alinha pela direita da pílula.
- Ordenar, Tipo e Exibição ciclam no próprio seletor (`biblioteca.c:3884-3887`). Isso sai: o OK passa a abrir o menu.
- Nada de contorno no repouso de pílula, menu, cristal ou balão. Contorno só em modal (`ajustes_vidro_contorno`).
- O «Estilo do foco» já existe (`AJ_FOCO_CLARO` / `AJ_FOCO_DISCRETO`, `ajustes.h:328`). No Discreto, a capa crescer 1,08 é comportamento novo.
- Dica «uma vez só»: grave uma marca no arquivo de dados por dica (`dados_gravar`, como em `pipintro.c:9-11`). Não use flag de ajuste.
- Não existe peça de balão no código. A mais próxima é `glemDesenharAvisoPill` (`guialembrete.c:527`), sem ponta. O tempo de entrar e sair pode vir de `HubToastAnim` (`aiohub_mov.h`).
- Fundo da Biblioteca: o modo Cor de destaque reaproveita `fundo_ajustes` (`fundo.c:465`). O estudo de fundo do app continua aberto; este ajuste vale só para a Biblioteca até o dono decidir.
- Dado que não existe some. Não invente texto, número nem capa.

## Ao terminar cada PR

Responda à central com: o link do PR, as capturas de antes e depois na TV, qualquer número medido (desfoque, qps) e o que ficou de fora, com motivo. Se algo ficou de fora, o dono precisa aprovar.
