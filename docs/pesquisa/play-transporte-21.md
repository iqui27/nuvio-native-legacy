# O que pode poupar uma nova conexão no Play

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

30 de dezembro de 2026 · Nuvio Native Legacy 2.1 · [Plano](play-instantaneo-21.md) · [Evidência de transporte](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/transporte/README.md)

**Primeiro medir a reutilização entre a ficha e o player na mesma origem.** Uma leitura que começa de novo pode refazer a conexão e baixar bytes que a ficha já recebeu. O aplicativo já tenta evitar parte desse trabalho. Para decidir se vale trocar a implementação de rede, ainda falta medir a chegada de mídia útil, a primeira cena e as pausas na TV.

## O que o teste isolou

Na IBM, o [coletor](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/transporte/medir.py) repetiu a mesma faixa de um arquivo sintético e depois pediu a seguinte. A segunda requisição testa reuso com os mesmos bytes. A terceira verifica que a fonte respeitou o novo deslocamento. Cada trio começou com processo novo e TLS 1.3, sem cache de sessão TLS. As duas rodadas somaram 2.160 respostas HTTP 206 corretas. Houve 720 pares frio e reuso do mesmo intervalo. O teste manteve a ordem dentro de cada trio. Isso inclui possíveis efeitos de aquecimento do servidor, do sistema de arquivos e do processo.

| Faixa de 1 MiB | Frio, p50 do total nas duas rodadas | Reuso, p50 do total nas duas rodadas | Economia pareada, p50 |
|---|---|---|---|
| HTTP/1.1 | 7,90 e 7,80 ms | 3,29 e 3,30 ms | 4,58 e 4,57 ms |
| HTTP/2 | 9,17 e 9,09 ms | 4,59 e 4,48 ms | 4,60 e 4,75 ms |
| HTTP/3 | 20,10 e 19,14 ms | 12,19 e 14,45 ms | 6,81 e 6,69 ms |

- Em 64 KiB e 1 MiB, o primeiro byte chegou antes em 720/720 pares com reuso nas [amostras](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/transporte/amostras.csv) e na [réplica](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/transporte/replica/amostras.csv). A mediana da diferença variou de 4,22 a 5,01 ms por condição. O tempo total caiu em 703/720 pares. O [ensaio separado do roteiro](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/transporte/README.md) teve 359/360 no primeiro byte. Os resultados não garantem melhora em cada requisição.
- No bloco de 1 MiB, HTTP/3 terminou antes de HTTP/2 em 0/240 comparações, considerando as duas rodadas em conexão fria e reutilizada. A VM registrou 96,37% e 96,95% de ocupação e dividiu o processador entre cliente e servidor. Foi uma rede local isolada, sem perda ou latência de acesso impostas. A medição inclui o custo das implementações escolhidas.
- O [controle original](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/transporte/controle-original.json) confirmou os três protocolos com 18 GETs. Com seis medições por versão e outra ordem de aquecimento, esse controle fica fora da comparação pareada.

O [tempo até o primeiro byte](https://curl.se/libcurl/c/CURLINFO_STARTTRANSFER_TIME.html) inclui o preparo da conexão e pode terminar no cabeçalho. Para o player, convém medir separadamente o primeiro byte do corpo, o primeiro trecho decodificável de áudio e vídeo e a cena visível. O [contador do curl](https://curl.se/libcurl/c/CURLINFO_NUM_CONNECTS.html) registra conexões novas bem-sucedidas. O laboratório também conferiu a identidade da conexão, a versão negociada, a posição, o comprimento e os bytes recebidos.

## Onde o Nuvio já evita trabalho

| Caminho | Comportamento na revisão `248038363` | Evidência que falta para decidir |
|---|---|---|
| [Rede em C](../../src/rede.c#L2193) | Aquece a raiz da origem com HEAD, sem seguir redirecionamento. Conserva os dois objetos do libcurl até 15 s para adoção por uma tarefa elegível. | Quantas verificações adotam a conexão certa e quantas a abrem novamente. Medir também HEAD sem uso. |
| [Ficha Android](../../android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt#L683) | Pode aproveitar o início do MKV com identidade e limites conferidos. [HttpPreparo](../../android/app/src/main/java/space/nuvio/nativelegacy/HttpPreparo.kt) usa o leitor serial com a cota de preparo. | Quantos bytes saíram do caminho crítico e quanto o cancelamento desperdiçou. |
| [Leitura do player](../../android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt#L1916) | Usa o leitor serial para rede limitada e ao vivo. O progressivo elegível usa [ParaleloDataSource](../../android/app/src/main/java/space/nuvio/nativelegacy/ParaleloDataSource.kt#L178), que abre suas próprias requisições HTTP por faixa. | Reuso por bloco, resposta da origem final, custo de seek e concorrência com áudio, legenda e imagens. |

O [libcurl guarda conexões](https://everything.curl.dev/transfers/conn/reuse.html) no objeto usado pelas transferências. No Nuvio, os objetos de C, o leitor HTTP de Android e o transporte do player da TV podem ter ciclos de vida diferentes. Aquecer a API de um complemento não garante conexão pronta para a origem final da mídia. Substituir apenas a fábrica serial do Media3 também deixaria o caminho paralelo com sua implementação atual.

## O que vale testar e em que ordem

1. **Contar as conexões reais.** Em uma origem controlada, marcar no servidor cada conexão aceita e relacionar as etapas do mesmo pedido. Medir separadamente pedido da ficha, sonda, primeiro GET, leitura do índice e transferência após seek. Conferir o que ocorre quando a conexão expira, o servidor a fecha ou o perfil muda. O [reset do libcurl](https://curl.se/libcurl/c/curl_easy_reset.html) preserva o cache de conexões. A adoção ainda depende de o consumidor usar o objeto certo.
2. **Isolar uma única mudança.** Comparar a implementação atual com uma instância compartilhada de `HttpEngine` no caminho serial, limitada a origens próprias elegíveis. Começar por HLS e DASH, sem combinar com alterações de buffer ou escolha de fonte. O [guia de rede do Media3](https://developer.android.com/media/media3/exoplayer/network-stacks) indica disponibilidade a partir da API 34 ou S Extensions 7. Em dispositivos sem esse recurso, medir Cronet quando já disponível via Google Play Services e conservar o leitor atual como alternativa. Confirmar a versão efetivamente negociada em cada conexão.
3. **Validar os limites específicos do app.** A [versão Android do projeto](../../android/app/build.gradle.kts#L207) usa Media3 1.8.0. O Context7 retornou material de 1.8.1. A [implementação da versão fixada](https://github.com/androidx/media/blob/1.8.0/libraries/datasource/src/main/java/androidx/media3/datasource/HttpEngineDataSource.java) constrói Range a partir da posição e do tamanho. Comparar redirecionamento, cabeçalhos, tempo de conexão e de leitura com a [fábrica documentada](https://developer.android.com/reference/androidx/media3/datasource/HttpEngineDataSource.Factory). Preservar cancelamento, cota de conexões, arquivo curto e leitura final de 2.497 bytes. Conferir a faixa recebida, inclusive respostas 200, 206 e 416, conforme a [semântica HTTP](https://www.rfc-editor.org/rfc/rfc9110.html#section-14). Uma resposta que ignora a faixa não serve para simular um seek distante.
4. **Só depois estudar o progressivo em paralelo.** Comparar com a mesma quantidade de bytes e o mesmo limite total de banda. Separar limite por conexão, limite agregado, retomada e leitura desde zero. No 4K de 52 Mb/s, exigir que a cena correta avance por 30 s, sem nova carga nem queda de resolução. Comparar também p95, bytes descartados por sessão, CPU, memória, falhas e número de solicitações por minuto. O [critério do projeto](play-instantaneo-21.md#5-como-decidir-se-vale-publicar) vale por plataforma e caminho.

## O que os dados de outras redes permitem concluir

A [experiência publicada pela Meta](https://engineering.fb.com/2020/10/21/networking-traffic/how-facebook-is-bringing-quic-to-billions/) registrou uma redução de 20% na taxa de interrupções de vídeo naquele ambiente. A métrica e a rede diferem do tempo até a primeira imagem aqui. O [RFC 9317](https://www.rfc-editor.org/rfc/rfc9317.html) descreve redes em que UDP sofre bloqueio ou limitação de vazão. Por isso o teste de implantação precisa incluir redes com UDP disponível e indisponível, recuperação por TCP e o custo de tentativas paralelas.

Para provar compatibilidade, o laboratório exigiu [`--http3-only`](https://curl.se/docs/http3.html). Para o aplicativo, manter um caminho funcional se a negociação falhar. Nada disso exige uma nova escolha na interface. Esta análise não altera SDK, protocolo padrão, número de conexões nem autorização de pré-carga.
