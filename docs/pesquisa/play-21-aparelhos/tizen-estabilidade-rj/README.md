# Tizen 10 · um OK até a imagem e 30 segundos de vídeo

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

**Com recuperação ativa e prioridade já disponível (E), J abriu antes nos sete pares completos. No modo padrão (D), J demorou mais em cinco de oito pares.** Os dois resultados vêm de um clone descartável do emulador Tizen 10 x86-64 em Windows, com mídia sintética e dois provedores locais. A referência R é `9d62925c3` e J é `248038363`. A bateria avalia o conjunto de mudanças entre essas revisões. Não há medição de TV Samsung física nem das revisões de produto posteriores.

## Primeira imagem e movimento

| Cenário | OK R / J | Imagem R / J | Pares | Mediana R | Mediana J | Mediana de J − R | Limites pela captura |
|---|---|---|---:|---:|---:|---:|---:|
| E · recuperação ativa | 8 / 8 | 7 / 8 | 7 | 5.966 ms | 1.840 ms | −3.914 ms | −4.027 a −3.801 ms |
| D · padrão | 8 / 8 | 8 / 8 | 8 | 1.842 ms | 2.055 ms | +255 ms | +141 a +367 ms |

O PC cronometrou do início do envio do OK à primeira captura positiva. A abertura exige também movimento, fonte, formato, perfil e gesto válidos. Cada linha compara as medianas dos mesmos pares completos. A diferença vem da mediana das subtrações por par. Os limites usam a última captura negativa e a primeira positiva e representam a resolução da medição. A amostra pequena não permite estimar uma margem de erro para a população.

- Em E, J abriu em até 2 s em **6 de 8** OK e em até 5 s em **8 de 8**. R atingiu **0 de 8** nos dois prazos. Com J, a escolha ocorreu em 14–89 ms após o pedido. A primeira oferta já existia e o provedor secundário respondeu depois de 4 s. R esperou esse segundo retorno nas sete reproduções. Nos mesmos pares o tempo mediano da escolha passou de 4.067 para 71 ms, com diferença pareada de −3.994 ms.
- Em D, até 2 s foram **5 de 8** com R e **3 a 4 de 8** com J. Até 3 s foram **7 de 8** e **8 de 8**, respectivamente. Em cinco pares os limites da captura favorecem R, em dois favorecem J e em um se sobrepõem. A diferença mediana do pedido à escolha foi +54 ms. A primeira posição do player chegou 98 ms antes em J na comparação pareada do pedido ao relógio. Esse marco não garante que o vídeo já estivesse visível.
- Em E, a diferença mediana da imagem foi −3.472 ms na ordem RJ e −3.914 ms na ordem JR. Em D, foi +255 e +41 ms, respectivamente. Retirar um par de cada vez produziu medianas de −4.112 a −3.787 ms em E e +172 a +337 ms em D. Em nenhum cenário houve abertura qualificada em até 1 s.

## Fonte, preparo e camada de vídeo

Todas as 31 aberturas qualificadas selecionaram e serviram a origem prioritária com AVC 3840 × 2160 a 24 fps e AAC estéreo silencioso. O padrão se moveu tanto na faixa quanto no contador. O emulador exibiu **1920 × 1080**. O teste confirma paridade da fonte e do formato. Não mede nitidez 4K no painel, qualidade sonora, sincronismo labial ou desempenho em rede pública.

O intervalo interno da chamada ao retorno de `PrepareAsync` mudou −50 ms em E e −65 ms em D na mediana das diferenças. Não houve sincronização bilateral válida em torno do retorno para estimar quanto passou dali à imagem. Em JDJ05 faltaram todas as trocas de sincronização. A [tabela de limites](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-limites.csv) preserva apenas o que a ordem das mensagens permite delimitar. Não existe uma estimativa central desse intervalo.

R liberou a camada por prazo prematuro em 1 de 7 vídeos de E e 4 de 8 de D. O contador marcou `4294967295` ms após 0 ms reais na resolução do registro. J liberou por posição nas 16 reproduções. Em D os quatro pares com esse disparo em R foram DJ01, DJ04, DJ05 e DJ08. J mostrou imagem depois por 341, 337, 1.186 e 172 ms, respectivamente. Essa coincidência observada após a coleta merece investigação. O teste não separa o efeito do contador, da fila de comandos e do preparo.

## Continuidade

| Cenário | 30 s por OK em R | 30 s por OK em J | 30 s após imagem em R | 30 s após imagem em J | Pares com 30 s | J − R até imagem nesses pares |
|---|---:|---:|---:|---:|---:|---:|
| E | 7/8 | 8/8 | 7/7 | 8/8 | 7 | −3.914 ms |
| D | 7/8 | 6/8 | 7/8 | 6/8 | 5 | +341 ms |

Após cada imagem houve 61 capturas em 30,5 s nominais. A conferência independente no Windows releu cinco PNG por vídeo, 155 ao todo, conferiu hashes e refez as diferenças de pixels. Os 31 vídeos mostraram movimento também entre 19,5 e 20,5 s após a primeira imagem. A posição do player cruzou 20 s nos 31 casos. As janelas do relógio interno duraram 31.135–31.812 ms e o avanço foi de 31.061–31.776 ms. A posição começa a ser observada após `Start`. A janela de tela começa na primeira captura positiva. Faltaram trocas válidas para projetar posições no trecho exato entre a imagem e 30 s depois.

| ID | O que impediu confirmar 30 s |
|---|---|
| REJ02 | R abriu Fontes. O OK de 89 ms no injetor chegou ao SDL com duração de 92 ms. A fila demorou 24 ms para entregar a pressão e 839 ms para a soltura. R usou 908 ms e ultrapassou o limite de 700 ms. O título de Fontes foi verificado pelo recorte corrigido. |
| JDJ04 | Lacuna de 1.065 ms entre posições, com avanço de 455 ms. Uma leitura durou 413 ms. A tela passou nos critérios. |
| JDJ07 | Lacuna de 1.466 ms entre inícios das capturas 44 e 45. As capturas 45 a 48 foram idênticas durante 535 ms. No outro relógio houve 1.363 ms entre leituras e avanço de 102 ms. Sem alinhamento suficiente para atribuir as lacunas à mesma causa. |
| RDJ08 | Capturas 52, 53 e 54 idênticas durante 1.000,093 ms. A sequência cruzou por pouco o limite de 1 s. O relógio passou nos critérios. |

Todos os 32 gestos foram curtos no injetor, entre 85,5 e 92,1 ms, sem repetição SDL. Aplicar a regra de J aos carimbos de REJ02 indicaria Play. Trata-se de projeção. Nas 16 aberturas de J não houve mudança efetiva de ramo em relação ao que a duração anterior à correção indicaria.

As 31 reproduções não emitiram sinais de erro, pausa, travamento ou fim precoce. As 356 notificações de buffer abaixo de 100% ocorreram em 15 partidas. As sequências observadas chegaram a 100% até 278 ms após o retorno de `Start`, sem quedas entre notificações. Uma lacuna de observação impede confirmar continuidade. Os dados não demonstram duração nem causa de interrupções visíveis entre amostras.

## Como conferir

Execute `python3 -B conferir.py` nesta pasta com a biblioteca padrão. O verificador recompõe as tabelas a partir dos registros numéricos. Não requer rede, vídeo, emulador ou credenciais. Os PNG permaneceram na área privada do Windows até a conferência independente. O clone, os filmes, os pacotes de teste e o coletor foram removidos. Os sete arquivos acompanhados no emulador original conservaram sua integridade.

- [Protocolo](PROTOCOLO.md), [recortes prévios](RECORTES.md), [revisões e conteúdo](VERSOES.md), [método de leitura](MEDICAO.md) e [ajustes da coleta](AJUSTES.md).
- [Tentativas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj.csv), [pares](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-pares.csv), [resumo](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-resumo.csv), [prazos](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-prazos.csv) e [sensibilidade](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-sensibilidade.csv).
- [Gestos](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-gesto.csv), [conferência de Fontes](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-fontes.csv), [buffer](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-buffer.csv) e [controle da preparação](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-preparacao.csv). Houve 29 retornos à posição zero no filme sintético, uma inspeção e sete preparações bloqueadas antes de qualquer OK de reprodução. Nenhuma dessas 37 ações serviu mídia.
