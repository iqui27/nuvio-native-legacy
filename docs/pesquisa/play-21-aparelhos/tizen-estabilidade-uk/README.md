# Tizen 10 · comparação da versão 2.1 com a integração

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

**Com recuperação ativa (E), a integração mostrou imagem 3.825 ms antes na mediana das diferenças. No modo padrão (D), a imagem demorou 169 ms a mais.** São 20 pares em um emulador Tizen 10 x86-64, com o mesmo filme sintético local. A referência U é `1c6b044bc` e a integração K é `4dfdf63fb`. O comparativo mede essas revisões. Versões posteriores e TVs Samsung físicas ficam fora do ensaio.

- **D** usou dois provedores sem recuperação. A diferença pareada de tempo até a escolha foi menor que 1 ms, e a de preparação foi +1,7 ms. O maior acréscimo aparece entre o retorno de Start e a liberação da camada de vídeo. Todos os envios dos dois braços abriram até 2 s.
- **E** usou a mesma oferta prioritária disponível antes do OK e um segundo provedor retido por 4 s após o Play. Em U a escolha demorou 4.040 a 4.100 ms. K escolheu em 15 a 87 ms. Nos oito pares, a imagem chegou antes com K. Sete dessas oito aberturas também tiveram 30 s confirmados.

## Um OK até a imagem

| Modo | Aberturas U · K | 30 s U · K | Pares | U (ms) | K (ms) | K − U (ms) | Limites (ms) |
|---|---|---|---:|---:|---:|---:|---:|
| D | 12/12 · 12/12 | 11/12 · 11/12 | 12 | 1.246 | 1.415 | +169 | +63 a +275 |
| E | 8/8 · 8/8 | 8/8 · 7/8 | 8 | 5.199 | 1.413 | −3.825 | −3.937 a −3.713 |

U e K têm medianas nos mesmos pares qualificados. A coluna K − U é a mediana das diferenças individuais. Os limites usam a captura negativa anterior e a primeira positiva em cada braço. Eles descrevem a resolução temporal do ensaio. Não são intervalos de confiança para usuários.

| Modo | Braço | OK | Até 1 s | Até 2 s | Até 3 s | Até 5 s | Até 2 s e 30 s confirmados | 30 s por abertura |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| D | U | 12 | 1 a 2 | 12 | 12 | 12 | 11 | 11/12 |
| D | K | 12 | 0 | 12 | 12 | 12 | 11 | 11/12 |
| E | U | 8 | 0 | 0 | 0 | 0 | 0 | 8/8 |
| E | K | 8 | 0 | 8 | 8 | 8 | 7 | 7/8 |

Os intervalos de contagem separam quantas imagens chegaram com certeza até cada prazo de quantas podem ter chegado. As colunas de prazo mantêm todos os OK no denominador. A última coluna considera apenas aberturas qualificadas.

| Modo | K antes / incerto / depois | Ordem UK | Ordem KU | Tirando um par de cada vez | 30 s em ambos |
|---|---|---:|---:|---:|---:|
| D | 1 / 3 / 8 | +213 (6) | +87 (6) | +167 a +172 | +166 (10) |
| E | 8 / 0 / 0 | −3.867 (4) | −3.744 (4) | −3.826 a −3.824 | −3.826 (7) |

As diferenças são medianas em ms. Os números entre parênteses contam pares. A coluna de ordem da imagem considera a resolução das capturas.

## Origem da diferença

| Trecho (ms) | Pares D | U / K em D | Δ D | Pares E | U / K em E | Δ E |
|---|---:|---:|---:|---:|---:|---:|
| Pedido → escolha | 12 | 16,4 / 16,4 | 0,0 | 8 | 4.066,1 / 19,5 | −4.040,9 |
| Fim da verificação → interface | 12 | 12,7 / 13,0 | +0,1 | 8 | 42,0 / 12,5 | −29,9 |
| Escolha → chamada de preparo | 12 | 51,5 / 59,4 | +5,7 | 8 | 29,1 / 50,2 | +13,0 |
| Tempo em PrepareAsync | 12 | 503,4 / 491,0 | +1,7 | 8 | 440,5 / 420,0 | +11,2 |
| Retorno do preparo → chamada de Start | 12 | 51,5 / 83,4 | −1,1 | 8 | 24,7 / 23,6 | −1,3 |
| Tempo em Start | 12 | 8,5 / 13,1 | +7,4 | 8 | 22,0 / 10,1 | −5,4 |
| Retorno de Start → primeira posição | 12 | 27,2 / 27,8 | +12,5 | 8 | 21,6 / 40,7 | +1,1 |
| Primeira posição → liberação da camada | 12 | 197,9 / 294,2 | +167,1 | 8 | 242,8 / 278,5 | +43,2 |
| Retorno de Start → camada | 12 | 205,4 / 363,5 | +200,6 | 8 | 265,3 / 313,6 | +234,2 |
| Camada → entrega do quadro | 12 | 0,5 / 0,5 | 0,0 | 8 | 0,4 / 0,5 | +0,2 |
| Entrega → autorização de troca por NUI | 12 | 0,1 / 0,1 | 0,0 | 8 | 0,1 / 0,2 | +0,1 |
| Retorno do preparo → imagem¹ | 12 | 581,3 / 727,8 | +222,0 | 8 | 555,6 / 663,1 | +169,7 |
| Camada → imagem¹ | 12 | 263,8 / 239,3 | −28,2 | 8 | 242,9 / 253,0 | −3,1 |

¹ A chegada da imagem usa a sincronização entre PC e aplicativo. As demais linhas usam marcas internas. As etapas podem se sobrepor. A primeira posição positiva depende da frequência de leitura e pode vir depois da liberação da camada. As medianas acima não se somam.

| Modo | Pares | OK → pedido | Até escolha | Até preparo | Preparo | Até início | Até camada | Até NUI | Até imagem | Total |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| D | 12 | −7,1 | +5,8 | +4,4 | +0,6 | +37,4 | +184,7 | −9,4 | −33,1 | +183,3 |
| E | 8 | +6,0 | −4.026,9 | +9,2 | −29,9 | −19,6 | +185,9 | +3,7 | −0,5 | −3.872,2 |

Na [decomposição](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-decomposicao.csv), cada linha acima usa a média de K − U em ms nos mesmos pares com todos os marcos projetados no relógio do PC. A soma reproduz o total antes do arredondamento. Para a média, uma tentativa lenta pode pesar mais do que nas medianas.

| Modo | Gatilho observado em U | Pares | UK / KU | K − U até a imagem (ms) | Limites (ms) |
|---|---|---:|---:|---:|---:|
| D | Prazo prematuro | 6 | 4 / 2 | +253 | +143 a +363 |
| D | Sem disparo prematuro | 6 | 2 / 4 | +121 | +10 a +233 |
| E | Prazo prematuro | 3 | 1 / 2 | −3.659 | −3.766 a −3.551 |
| E | Sem disparo prematuro | 5 | 3 / 2 | −3.910 | −4.020 a −3.799 |

Em **nove dos vinte OK de U**, o contador comparou 4 294 967 295 ms com o prazo de 3 s quando ainda haviam passado zero milissegundos. A posição lida variava de 0 a 150 ms. O efeito vem de marcar o início um tick adiante em um contador sem sinal. K liberou pela posição em todos os envios.

Em D, o aumento mediano de Start até a camada foi de 331 ms nos seis pares em que U antecipou o disparo e de 78 ms nos outros seis. K também demorou mais até a imagem no segundo recorte. A divisão foi motivada pela observação do primeiro clique e tem desequilíbrio de ordem. Esses dados localizam a etapa sem atribuir toda a diferença à correção do contador. Reduzir o limiar de 250 ms sem confirmação de imagem exigiria outro ensaio.

O pedido de Play chegou à decisão em D sem aguardar a segunda oferta. Entre a publicação iminente do resultado da verificação e a entrada da interface antes da junção, a diferença pareada foi de aproximadamente 0,1 ms. No caso KDY08, esse trecho chegou a 86,7 ms. Em KDY02, 25,1 ms decorreram entre entrar na abertura final e registrar a origem escolhida. O tempo de parede inclui eventuais interrupções pelo agendador. A sonda não mediu tempo de CPU para separar essas causas.

## Movimento e continuidade

A qualificação compara uma única escolha automática em cada envio, sem intervenção manual. Foram observados AVC 3840 × 2160 a 24 fps e AAC estéreo silencioso da primeira origem. O padrão se moveu na faixa e no contador. A captura do emulador é **1920 × 1080**. O resultado confirma paridade do arquivo, do formato e da saída medida. Não comprova a nitidez de um painel 4K, a qualidade do som nem o comportamento de uma conta em rede pública.

- Em **KDY03**, houve 1.139 ms entre as capturas 15 e 16. Dentro desse intervalo, sete posições avançaram 1.005 ms. Seis leituras chegaram agrupadas ao PC. Na mesma tentativa, houve 1.228 ms entre as capturas 20 e 21 e uma lacuna de 1.210 ms entre posições, com avanço de 232 ms. A sobreposição estimada foi de 1.126 a 1.131 ms.
- Em **KEY05**, as capturas 51 e 52 ficaram separadas por 1.167 ms. No player, entre as leituras 155 e 156, houve 1.191 ms de intervalo e avanço de 177 ms. A sobreposição estimada foi de 1.054 a 1.063 ms.
- Em **UDY12**, houve 2.471 ms entre as capturas 51 e 52. Dentro da lacuna couberam sete leituras de posição com avanço de 1.010 ms. Entre as leituras 159 e 160 houve 1.442 ms e avanço de 286 ms. A sobreposição estimada foi de 1.341 a 1.348 ms.
- As 61 capturas de acompanhamento de cada um desses vídeos conservaram o padrão, sem sequências de 1 s estáticas. Os extremos das lacunas tiveram pixels diferentes. A falta de observação impede confirmar os 30 s. A sobreposição de duas lacunas não demonstra a duração de uma eventual pausa nem a sua causa.

Os [pilotos de instrumentação](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-pilotos.csv) ficaram fora dos pares. UDP00 abriu o vídeo e excedeu o limite entre capturas, com 1.148 ms. KDP00 abriu o vídeo e excedeu o limite entre leituras de posição, com 1.002,496 ms. Os dois preservaram 61 capturas, o gesto e os marcos internos.

Todos os 40 OK no injetor foram curtos, de 85,56 a 105,066 ms. Não houve repetição SDL ou abertura de Fontes. As 14.833 marcas de tecla e player chegaram com sequência íntegra nas 40 execuções. Cada execução teve uma requisição de 64 bytes e um GET de mídia integral, com dados de imagem e relógio suficientes para cruzar os marcos da abertura. Foram 40 preparações do filme para a posição zero, em processo separado e sem reproduzir mídia.

Todos os vídeos tiveram movimento também nas capturas de 19,5 e 20,5 s. Os relógios avançaram de 30.997 a 31.721 ms desde a primeira leitura após Start até a última. Houve de 168 a 178 amostras de posição inteiramente delimitadas nos 30 s da janela visual. Houve 300 notificações de buffer abaixo de 100% após o início em 13 partidas. Não houve sinal de pausa, erro, travamento, recuo de posição superior a 100 ms ou fim precoce.

A releitura no Windows conferiu 252 PNG incluindo os pilotos. O clone descartável, o coletor e os pacotes de laboratório foram removidos. Os sete arquivos acompanhados na máquina virtual original conservaram tamanho, data de modificação e SHA-256.

## Como conferir

Execute `python3 -B conferir.py` nesta pasta. O [método](MEDICAO.md) documenta o material, a compilação, a posição das sondas e o significado dos campos. O [protocolo](PROTOCOLO.md) e a [ordem dos cliques](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/plano-estabilidade-uk.json) têm integridade conferida pelo verificador.

- [Tentativas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk.csv), [pares](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-pares.csv), [resumo](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-resumo.csv), [prazos](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-prazos.csv) e [sensibilidade](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-sensibilidade.csv).
- [Contador](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-contador.csv), [decomposição de tempos](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-decomposicao.csv), [quadros lentos](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-quadros.csv), [gesto](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-gesto.csv) e [Fontes](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-fontes.csv).
- [Preparação das fichas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-preparacao.csv), [tela](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-capturas.csv), [lacunas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-lacunas.csv), [buffer](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-buffer.csv) e [conferência independente de PNG](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-png.csv).
