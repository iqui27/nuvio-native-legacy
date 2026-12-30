# Regressão do Play na integração de 30/12/2026

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

O pacote corresponde à revisão `68a9eaf00ae56914e074317c8d9437d0c7933eeb` e à matriz anterior de 127 execuções em `docs/pesquisa/play-21-aparelhos/ibm-integracao/execucoes-integracao.csv`. Cada linha representa um roteiro com uma configuração. Variantes e repetições podem testar o mesmo código. O ensaio novo do cartão está fora desta matriz.

A VM Linux ARM64 usou dados sintéticos em ambientes descartáveis sem rota externa. O código foi montado somente para leitura e a compilação ocorreu em memória temporária. Esta é uma verificação de comportamento em host. A bancada não mede o clique até a primeira imagem nem a qualidade de reprodução das TVs.

## Resultados

**127/127 execuções aprovadas.** A [tabela de resultados](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/ibm-integrada-68a9/execucoes-68a9eaf00.csv) mantém os grupos e a ordem do pacote de referência. As contagens nas células preenchidas coincidiram. Células vazias indicam contagem não publicada pelo roteiro.

| Grupo | Normal | ASan e UBSan | TSan adicional |
|---|---:|---:|---:|
| Play | 31/31 | 31/31 | 3/3 |
| Áudio, legenda, gestos e escolha de arquivo | 13/13 | 13/13 | — |
| Farol | 1/1 | 1/1 | — |
| Controle do mesmo corte | 1/1 | 1/1 | — |
| Ficha TPK e TPK40 | 1/1 | 1/1 | — |
| Demais roteiros TPK | 5/5 | 5/5 | — |
| Ordem da legenda em TPK e webOS | 2/2 | 2/2 | — |
| Memória de legenda no Linux | 1/1 | 1/1 | — |
| Retomada Android com JNI | 1/1 | 1/1 | — |
| webOS | 6/6 | 6/6 | — |
| Total | 62/62 | 62/62 | 3/3 |

- A troca de fonte manteve as 96 verificações. A integração com o app passou nos 16 cenários, 12 MP4 e quatro HLS. O controle do mesmo corte passou no modo explícito e na suíte padrão.
- A execução adicional com TSan cobriu o agendamento Stalker, a qualidade na escolha de fonte e a integração da troca com o app.
- A seleção de áudio passou em 62 verificações, a memória de áudio em 21 e a simulação de DTS no webOS em 22.
- A ficha passou nos 11 gestos de cada alvo nos dois modos. Com 13 ms entre marcas de entrada e 1.033 ms entre despachos, a ação primária pediu Play. Um gesto de 700 ms despachado em 1 ms abriu Fontes. A saída filtrada foi idêntica nos dois modos.

## Condições e limites

A bateria usou baixa prioridade, no máximo duas vCPUs e uma tarefa por núcleo da frente. Os 17 primeiros roteiros próprios começaram em `SCHED_IDLE`. Após outras tarefas reduzirem o uso da VM, os demais entraram em `nice 17`, com um núcleo para a ficha instrumentada e outro para os demais roteiros em série. A VM compartilhada estava ocupada. Tempos de parede dessa bateria não são indicadores de desempenho.

- O modo normal deixou `SANITIZE` ausente. Os roteiros que suportam `SANITIZE=1` receberam essa opção no modo instrumentado. Nas demais compilações, o compilador recebeu diretamente ASan e UBSan com detecção de vazamentos ativa. O teste de concorrência usa Clang e TSan. Os marcadores de instrumentação identificam o modo efetivamente passado ao compilador.
- O Farol preserva as variantes internas. A segunda rodada passou `-fsanitize=address,undefined` via `CFLAGS` aos produtores. Os auxiliares de provedores usam as opções fixas do roteiro. Os casos de tamanho e corrida chamam Clang com instrumentação própria, inclusive `float-cast-overflow` e TSan.
- As dependências de Linux seguiram a bancada anterior. Os três roteiros que precisam de SDL2 receberam seu diretório de inclusão. O JNI usou o cabeçalho compatível do Emscripten e GNU11. No `i613`, o compilador alinhou os nomes das estruturas JNI. A retomada do Android usou `JNI_ONLY=1`, sem Media3 ou dispositivo. Em `legmemoria`, a opção de ligação do Darwin foi convertida para `--gc-sections` e o vínculo incluiu a biblioteca matemática.
- A conferência de `--exigir-mesmo-corte`, os dois alvos do teste de legenda e a execução dupla de `video_arq_pedida` reproduzem a composição do pacote anterior. Os seis roteiros de webOS usaram os serviços de plataforma simulados.

## Conferência compartilhada da ficha

A única linha com a referência `4dfdf63fb` é a da ficha em modo normal. Foram reaproveitados 631 objetos compilados na execução do próprio `tests/okprimario_tpk.sh` em uma bancada conjunta. A cópia inicial da bancada conjunta não incluía `src/tpk.h`, solicitado diretamente na linha de compilação. A bancada incluiu o arquivo original e repetiu a etapa de ligação e execução dos dois alvos. O TPK e o TPK40 retornaram zero e passaram em 11 verificações cada.

O Git confirmou igualdade de todos os fontes do aplicativo e dos arquivos do roteiro nas duas revisões.

| Árvore ou arquivo | Identificador Git comum |
|---|---|
| `src` | `387d30b7388441e9f8f5a49c600a4b603c9884ce` |
| `tests/detail21.c` | `5763f871278d4822f8689915c57a8af85f266a8f` |
| `tests/okprimario_tpk.c` | `9d9b8b2f64c22905a60a886411d86ff48d0d92dc` |
| `tests/okprimario_tpk.sh` | `e01bf6069e6062f555f722feadb6c9180f3a2426` |

A rodada normal produziu `d6341efb7822c658f7a459a9ffb245392680e8c7e011f40206bbebd13c07fc45` no SHA-256 das linhas de alvo e de asserção em ordem TPK, TPK40, igual à revisão anterior. A etapa ASan e UBSan compilou a ficha integralmente a partir de `68a9eaf00`. Foram 633 invocações instrumentadas, com 631 objetos e os dois alvos.

## Integridade do pacote

Na bancada própria, os 1.842 arquivos enviados foram comparados com os respectivos objetos em Git. O SHA-256 da lista dos hashes SHA-256 individuais e caminhos relativos ordenados é `ede83a9b799649d1c8b0599372195df090f96bfecec3e20471a61dbd66ab560d`. A lista inclui apenas as dependências selecionadas de `src/` e `tests/`.
