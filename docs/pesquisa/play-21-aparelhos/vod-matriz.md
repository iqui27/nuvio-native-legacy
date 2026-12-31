# VOD e preservação de qualidade na troca de fonte

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

> **Regra vigente desde 30 de dezembro de 2026.** Os números abaixo medem a regra anterior, que também recusava qualidade menor depois de um erro. Agora "sem perda" vale só para a troca preventiva, com a fonte original ainda viva. Depois de um erro real ou de buffering prolongado, o automático tenta primeiro as fontes sem perda, depois as de qualidade menor e por fim outro corte ou idioma. Outro episódio continua proibido. Nas mesmas 96 entradas, 28 trocas após erro terminam em qualidade menor, nenhuma no prazo curto, e 14 pedidos curtos ficam sem destino imediato, todos com reserva disponível após o erro. `tests/troca_fonte.sh` fixa essas contagens.

A versão corrigida escolheu 26 alternativas entre os 48 cenários originais e recusou 22. Nenhuma das 26 caiu de resolução, perdeu a indicação de Dolby Vision ou mudou para um corte divergente segundo o comparador do aplicativo. Ao declarar faixa dinâmica e áudio, a mesma matriz selecionou 24 alternativas e recusou 24. As 46 recusas das duas séries incluem **duas alternativas que o motor consegue recuperar após erro real**. Em ambos os casos, só falta a identificação do corte da reserva.

Em 30 de dezembro de 2026, os 128 testes passaram na VM IBM em modo normal e com ASan e UBSan. As 128 linhas foram idênticas nos dois modos. Cada linha identifica uma situação sintética. O resultado não estabelece a frequência de erros no uso real.

[Casos individuais e comparação por ID](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/vod-matriz-casos.csv) · [Prazos e contagens](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/vod-matriz-prazos.csv) · [Motivo de cada recusa](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/vod-matriz-recusas.csv) · [Filas de quatro fontes](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/vod-matriz-filas.csv) · [Matriz histórica da #1571](vod-1571.md)

## Comparação das mesmas 48 entradas

| Execução | Conseguiram destino | Sem destino | Perdas de resolução ou DV | Mudanças de corte | Prazos de 15 s |
|---|---:|---:|---:|---:|---:|
| Base `9d62925c3` | 48 | 0 | 18 | 6 | 32 |
| Integração `c23e819c9`, observador | 28 | 20 | 2 | 0 | 0 |
| Motor corrigido, série original | 26 | 22 | 0 | 0 | 0 |

Duas trocas da base acumularam perda visual e corte divergente. As colunas não devem ser somadas. Uma fonte sem faixa declarada pode ou não ter Dolby Vision. A métrica histórica conta a falta desse selo após uma fonte DV como perda. O motor corrigido preserva HDR e DV declarados também no fluxo automático comum ao trocar de arquivo.

O teste histórico parou em asserções antigas nos 48 IDs da integração anterior. A linha central da tabela mantém os resultados da [medição independente](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/vod-1571-observador.csv), que usou os mesmos parâmetros e os métodos reais de cada revisão. O comparativo preserva o ID, as informações das três fontes, a política e a falha programada. O motor foi avaliado quando a origem deixa de responder. O prazo classifica cada cenário. Ele não representa tempo medido até o primeiro quadro.

- Os oito casos com perda no prazo curto da base passaram a receber prazo de 30 s. Nos IDs 0, 24 e 44, a revisão nova encontrou uma alternativa equivalente. Os IDs 3, 5, 7, 27 e 47 ficaram sem destino ao falhar a primeira sonda elegível.
- Entre `c23e819c9` e o motor corrigido, só os IDs 28, 29 e 31 alteraram o destino. No 28, a opção de faixa desconhecida deu lugar à DV. No 31, a primeira opção DV falhou e a reserva sem faixa foi preservada fora do automático. No 29, a opção sem faixa ocupava a primeira sonda e falhava antes da DV. Agora a falha simulada atinge a única DV elegível.
- **A primeira sonda falha pela posição na fila.** Alterar a ordem pode mudar qual arquivo recebe a falha. Não se deve inferir que uma URL real tenha parado de funcionar. Sem falha programada, cada série entregou 22 das 24 escolhas. Nos outros dois casos, ambas as reservas eram de resolução inferior.

## O que os prazos mostram

| Série | Prazo | Casos | Destino | Sem destino | Perdas | Reserva utilizável depois |
|---|---:|---:|---:|---:|---:|---:|
| Original | 15 s | 0 | 0 | 0 | 0 | 0 |
| Original | 30 s | 40 | 22 | 18 | 0 | 0 |
| Original | 60 s | 8 | 4 | 4 | 0 | 0 |
| Faixa e português declarados | 15 s | 32 | 18 | 14 | 0 | 2 |
| Faixa e português declarados | 30 s | 8 | 2 | 6 | 0 | 0 |
| Faixa e português declarados | 60 s | 8 | 4 | 4 | 0 | 0 |

A primeira série mantém os doze conjuntos de entradas da #1571, com duas rotas e duas respostas da sonda. A segunda usa os mesmos parâmetros, acrescentando SDR nas fontes comuns, DV nas fontes DV e português nas faixas de áudio. A primeira série não produziu prazo de 15 segundos porque faltava evidência suficiente de equivalência, ou as entradas que a tinham já eram pesadas. A segunda recuperou 32 pedidos curtos com informação explícita. Cada teste conferiu o prazo exato, o milissegundo seguinte, a proteção após primeiro quadro e o bloqueio de troca depois de tocar.

## Por que 46 pedidos ficaram sem destino

A classificação descreve o que sobrou na lista após cada operação. Nenhuma dessas recusas consumiu as duas sondas permitidas. O ensaio não encontrou caso em que uma alternativa comprovadamente equivalente e disponível deixou de ser selecionada por cota ou ordem.

| Restante da fila | Original | Faixa e áudio declarados |
|---|---:|---:|
| Duas opções de resolução inferior, sem sonda | 4 | 4 |
| Falha da única opção de altura adequada, sobrando uma de altura inferior | 10 | 10 |
| Altura inferior com outro corte | 2 | 2 |
| Dois cortes declarados e incompatíveis | 2 | 2 |
| Origem DV, reserva SDR declarada | 0 | 2 |
| Origem DV, reserva sem informação de faixa | 2 | 0 |
| Origem sem identificação do corte, reserva Extended | 2 | 2 |
| Origem Theatrical, reserva sem indicação de corte | 0 | 2 |
| **Total** | **22** | **24** |

Das 46 recusas, 38 têm incompatibilidade explícita e oito têm incerteza. Em seis dessas oito, o automático continua a evitar a reserva por falta de confirmação do HDR ou DV, ou por divergência com Extended. A ausência de rótulo não confirma a edição ou a faixa real. As outras duas são os IDs 85 e 87, com Theatrical de um lado e nenhum rótulo do outro.

Nos 14 pedidos curtos sem destino, a bancada simulou um erro posterior mantendo sessão, geração, tentativas e contador da sonda. Nos IDs 85 e 87, o seletor comum recuperou a alternativa de índice 1 antes ignorada. Nos outros 12 a fila seguiu esgotada. O [ensaio seguinte da aplicação](vod-app.md) confirmou a reconsulta e a entrega ao player nos dois casos, com relógio e rede simulados.

## Controle de uma falha no meio da fila

Os 32 casos restantes usam uma origem A e três reservas B, C e D. A primeira sonda em B sempre falha. C tem uma informação ausente ou conflitante. D confirma os requisitos. O caso usa duas sondas e verifica as marcas de consulta, a ordem, a geração e o destino.

- Nos 16 pedidos curtos, B falhou e D venceu sem sonda em C. O motor manteve C sem marca de falha.
- Nos 16 pedidos após erro, C foi utilizada oito vezes. Faltava altura com HDR confirmado, faixa visual depois de SDR, áudio português sem indicação de outro idioma, ou corte depois de Theatrical. Os oito restantes terminaram em D por HDR sem confirmação, HDR para SDR, áudio português para inglês ou DV sem confirmação.
- A prévia de add-ons foi testada com coleta pendente e lista completa. A prévia não consome tentativas. Uma geração obsoleta ou uma origem diferente da atual não pode validar uma troca curta.

## Reprodução e rastreabilidade

O conjunto foi construído a partir de `a9e2e32f2923f545705b4a77dfdd98872eeef197` com os arquivos da integração em andamento listados abaixo. Os hashes identificam os bytes medidos, independentemente de mudanças posteriores no ramo.

| Arquivo | SHA-256 |
|---|---|
| `src/streams.c` | `ccf3f4f52923615c93e681caa7d74622a80362d2ee2ca32c36a9fff02fa41d00` |
| `src/streams.h` | `c662a2cd3d9d8a847044445b9d23348c8c5e39d876b3c440363615992d2704db` |
| `src/fontefalha.c` | `283838ab73df24c43e350f5fe7e3f0226cea48b956403b315951c1f88a5f2454` |
| `tests/troca_fonte.c` | `8a750f0c42cadad87f5b5c66fd98ca6d40b7126bca22e7439c2aba6ab7ab6b49` |
| `tests/troca_fonte.sh` | `ac02600913225b68e9e24bde2d438c61e38e5e0d2048324a1e4e2071f11487d2` |

Na raiz da árvore isolada, com GCC 15.2.0, SDL2 2.32.10, Bash, awk e pkg-config, os comandos são os seguintes.

```bash
DETALHAR=1 bash tests/troca_fonte.sh
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 SANITIZE=1 DETALHAR=1 bash tests/troca_fonte.sh
```

Os comandos completos levaram 12644 ms e 28387 ms, incluindo a compilação e 128 invocações independentes por modo. O isolamento foi Linux ARM64 com Bubblewrap, interface local de rede, perfil sintético e diretórios temporários privados. Os 156 arquivos de fonte e teste enviados tinham SHA-256 de pacote `14a7134273e5b84f96c2f0b3a0639684724aece735e167649383621b6e954704`. O ensaio não abriu um serviço externo nem acessou uma TV.
