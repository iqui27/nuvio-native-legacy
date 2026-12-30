# Próximo com muitas fontes do mesmo grupo

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

O ensaio mede o tempo de CPU de uma chamada a `fontepref_binge_tocando` no Linux ARM64 da IBM. As opções são sintéticas. A operação precisa devolver a fonte do episódio certo e respeitar a regra de MP4 quando ela está ativa. A função não resolve endereços, não abre o player e não mostra vídeo.

## Regra

1. `909d5dbda` verifica o episódio antes do desempate. A cada candidata elegível, calcula novamente a vencedora da lista automática para compará-la com o grupo.
2. `53c159803` evita essa segunda comparação se a preferência forte já garante o resultado. Na LG, quando o MP4 tem prioridade e a candidata é MKV, a comparação continua necessária.
3. `f919974d9` calcula a referência sob demanda uma vez por seleção. O [estado de comparação](../../../src/streams.h#L434) nasce na pilha da chamada. As exclusões, a evidência de episódio e a regra do aparelho continuam valendo para cada fonte.
4. Em `b4f5a3d97`, uma mudança na elegibilidade invalida a referência mesmo sem trocar a lista. Por exemplo, remover o MP4 da fila precisa liberar o MKV que ele impedia. Os [32 controles em listas estáveis](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/grupo/controle-b4.csv) mantiveram os mesmos índices da etapa anterior. A tabela de tempos termina em `f919974d9`.

## Resultados de 30 de dezembro de 2026

Para cada tamanho de lista, a bancada incluiu apenas MKV, apenas MP4, o MP4 na última posição e uma lista de MKVs em que só a última fonte identificava o episódio certo. Na lista mista, o MP4 venceu sempre que a regra da LG estava ativa. Sem essa regra, o primeiro MKV venceu o empate. Quando havia um só arquivo certo, ele venceu em todas as revisões.

A tabela mostra a mediana do tempo de CPU em milissegundos para **128 opções**. A coluna de diferença usa os pares dentro da mesma rodada, calculados antes da mediana. O sinal negativo representa menos trabalho do fio que executou a escolha.

| Regra ativa | Lista | `909d5dbda` | `53c159803` | `f919974d9` | Diferença da última para a primeira | Menos CPU |
|---|---|---:|---:|---:|---:|---:|
| Comum | MKV | 17,408 | 1,142 | 1,145 | −16,267 | 6/6 |
| Comum | MP4 | 17,411 | 1,164 | 1,161 | −16,250 | 6/6 |
| Comum | Mista | 17,444 | 1,144 | 1,133 | −16,303 | 6/6 |
| Comum | Só o último é E2 | 3,180 | 0,508 | 0,506 | −2,673 | 6/6 |
| LG | MKV | 19,534 | 19,550 | 3,923 | −15,601 | 6/6 |
| LG | MP4 | 247,206 | 1,167 | 1,162 | −246,043 | 6/6 |
| LG | Mista | 21,815 | 21,715 | 3,307 | −18,512 | 6/6 |
| LG | Só o último é E2 | 3,194 | 3,246 | 3,192 | +0,001 | 3/6 |

- As [576 medições de CPU](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/grupo/tempos.csv) vieram de 36 processos, com as seis ordens possíveis das três revisões para cada regra. Cada processo recebeu um diretório de dados novo. GCC, otimização `-O2`, asserções ativas, sem contadores de grupo ou sanitizadores. As 56 dependências de produção são comuns às revisões. A compilação inclui `streams.c` e `fontepref.c` da respectiva revisão. Repetir com 4, 16, 64 e 128 itens preservou a escolha nos 192 trios.
- As [288 contagens](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/grupo/consultas.csv) vêm de outra série com ASan e UBSan, três rotações de ordem e o contador do [teste](../../../tests/play_grupo_custo.c) em `c1a929dda`. O contador intercepta apenas as consultas de versão das regras feitas por `streams.c` no fio do teste. Inclui acertos no cache. As consultas caíram de 16.512 para 128 na lista comum de 128 MP4 e para 256 na lista mista LG. O número de consultas não equivale ao custo de todas as operações. O campo de tempo dessa série não entra na tabela.
- A carga da VM variou. `CLOCK_THREAD_CPUTIME_ID` exclui espera por CPU e mede o trabalho do fio, inclusive a emissão do log de escolha. Os dados não incluem o transporte do controle, a consulta ao provedor ou a decodificação. O ganho será diferente em outras distribuições de nomes, formatos e tamanhos de lista. A opção LG aqui liga a regra de escolha no host Linux.

A [repetição da receita](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/grupo/receita-b4.csv) em `b4f5a3d97` com o teste de `99f587635` reproduziu os mesmos 32 índices e contagens de `f919974d9`. A verificação inclui os 128 arquivos MP4 com e sem a regra da LG.

A [alternativa de ordenação para MP4 na LG](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/grupo/ordem-lg/README.md) permanece na bancada. O ganho mediano da função foi de cerca de 0,02 ms com 64 opções variadas. A maior diferença surgiu em grupos concentrados em uma mesma faixa, com custo de memória adicional.

## Conferência sem compilar

Na raiz, use `python3 -B tools/play-lab/grupo/conferir.py`. O comando verifica as escolhas por modo, as ordens de execução e as consultas, e refaz as medianas. Também faz parte de [conferir-medicoes.sh](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/conferir-medicoes.sh).

## Repetição da escolha no Linux

A [receita de uma revisão](executar.sh) usa Linux, Bash, Bubblewrap com namespaces disponíveis, GCC, LLD, pkg-config e os pacotes de desenvolvimento de SDL2, SDL2_image, SDL2_ttf, GLESv2, EGL e zlib. Cada execução lê a árvore da revisão montada e compila os [módulos necessários](objetos-o2.txt) em armazenamento temporário isolado. Os caminhos de saída e dados não são compartilhados. O ambiente de execução não tem rede externa.

```sh
bash tools/play-lab/grupo/executar.sh --contar
bash tools/play-lab/grupo/executar.sh --tempo
```

Para comparar revisões, mantenha o mesmo teste de `99f587635` com a pasta `src/` de cada uma. Use `--referencia` na contagem das duas versões anteriores a `f919974d9`. Essa opção continua exigindo a escolha prevista, mas não exige o limite novo. A receita usa `-O2` inclusive para conferir contagens. A série de contagens publicada usou `-O0` com sanitizadores. A opção `--tempo` deixa o campo de consultas vazio. Repita com as seis permutações de ordem, preservando a revisão, a rodada e a posição na ordem. Evite interpretar uma execução isolada como ganho de tempo no aparelho.
