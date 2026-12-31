# Tizen 10 · do OK à primeira imagem

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

**Fonte prioritária pronta.** A imagem apareceu mais cedo em I nos 8 pares com intervalos separados. A redução mediana pareada foi de 3.362 ms. O ganho veio da escolha antecipada da fonte. A integração decidiu com a busca ainda parcial nas oito tentativas. A referência aguardou as duas ofertas, embora a primeira, já disponível, tivesse prioridade.

**Fonte prioritária tardia.** A mediana ficou 100 ms acima da referência. Os limites da mediana incluem zero. Houve dois pares com imagem antes em I, quatro depois e dois com sobreposição. A fonte prioritária foi preservada em todas as tentativas. Nenhuma versão adiantou o vídeo escolhendo a oferta secundária mais rápida.

## Clique até a imagem

Tempos em milissegundos. R é a referência `9d62925c3` e I é a integração `109b50a74`. O sinal da diferença é I menos R. Valores negativos indicam que I chegou antes. O instante da primeira imagem ficou entre a última captura sem as cores do vídeo e a primeira que as mostrou. Os limites são as medianas dos extremos de cada diferença e representam a resolução da medição e a sincronização dos relógios, sem estimar a incerteza da população.

| Prioridade | Pares | Mediana R | Mediana I | Diferença pareada | Limites da diferença | Antes / depois / sobreposição |
|---|---:|---:|---:|---:|---:|---:|
| Pronta | 8 | 5.371 | 1.927 | −3.362 | −3.569 a −3.213 | 8 / 0 / 0 |
| Tardia | 8 | 5.336 | 5.463 | +100 | −30 a +231 | 2 / 4 / 2 |

Os valores por ordem de execução abaixo são medianas de diferenças pareadas. Na ordem RI, a referência foi executada primeiro.

| Prioridade | Ordem RI | Ordem IR |
|---|---:|---:|
| Pronta | −3.337 (4 pares) | −3.739 (4 pares) |
| Tardia | +100 (4 pares) | +180 (4 pares) |

## Onde o tempo mudou

A mediana do pedido à escolha da fonte pronta foi de 4.059 ms em R e 45 ms em I. No cenário tardio foi de 4.055 ms em R e 4.074 ms em I. A segunda oferta foi programada para responder cerca de quatro segundos depois do pedido. A regra de prioridade manteve a fonte 1 no cenário pronto e a fonte 2 no tardio.

| Prioridade | Medição até a imagem | Pares | Mediana R | Mediana I | Diferença pareada | Limites |
|---|---|---:|---:|---:|---:|---:|
| Pronta | Desde chamar o preparo | 8 | 995 | 1.229 | +246 | +121 a +371 |
| Pronta | Desde o retorno | 8 | 554 | 769 | +160 | −44 a +312 |
| Pronta | Desde o avanço do relógio | 8 | 450 | 500 | +75 | −75 a +284 |
| Tardia | Desde chamar o preparo | 8 | 975 | 1.050 | +112 | −21 a +246 |
| Tardia | Desde o retorno | 8 | 509 | 699 | +224 | +97 a +348 |
| Tardia | Desde o avanço do relógio | 8 | 303 | 478 | +188 | +60 a +317 |

Na tabela seguinte as médias usam o mesmo conjunto de pares ao longo dos três trechos, para que os valores somem a diferença total, salvo arredondamento.

| Prioridade | Pares | OK até chamar o preparo | Dentro do preparo | Retorno até aparecer | Diferença total média |
|---|---:|---:|---:|---:|---:|
| Pronta | 8 | −3.584 | +107 | +185 | −3.292 |
| Tardia | 8 | +52 | −86 | +176 | +141 |

Em E, o intervalo da chamada do preparo à imagem aumentou em 246 ms na mediana pareada, com seis perdas e duas sobreposições. Em L, do retorno do preparo à imagem, I levou 224 ms a mais na mediana, com cinco perdas e três sobreposições. O relógio pode avançar antes de a imagem aparecer. No código da referência, forçar o bit baixo do contador permite abrir cedo demais a área transparente reservada ao vídeo. A integração conserva o contador exato e pode esperar mais pelo avanço da posição. Como a decisão de exposição da área não foi registrada nesta série, atribuir a ela toda a diferença após o preparo exigiria outro controle com o motivo, a posição e o instante de exposição em ambos os braços.

## Qualidade e limites

- As 32 tentativas receberam um único OK curto. O injetor virtual mediu 86 a 92 ms. Houve 32 decisões de Play, com fonte selecionada e servida conforme a prioridade, imagem e movimento. Não houve exclusão da comparação de clique nem troca de formato. Os resultados principais coincidem com o recorte de todos os pares com imagem.
- O player informou AVC 3840 × 2160, 24 fps, AAC estéreo. A saída do emulador foi de 1920 × 1080. Os quadros posteriores mudaram em 1.336 a 4.228 pixels da área móvel e 4 a 11 do contador, com diferença de pelo menos 25 níveis de luminosidade. O ensaio não mede fidelidade 4K em painel físico, áudio real, HDR, distribuição pela internet ou a probabilidade de falha em produção.
- O ensaio preservou as ocorrências lentas. Em IE05 a primeira fonte já estava publicada, mas a decisão só foi registrada 1.849 ms após o pedido. Em RL02 uma troca de relógio levou 2.078 ms, invalidando a estimativa do instante do pedido no PC. As capturas e os marcos de preparo permaneceram utilizáveis. O trecho de preparo e o de imagem mantêm os oito pares por cenário. A decomposição mais detalhada de L tem sete pares.
- A comparação cobre o conjunto de alterações entre as revisões, com abertura em processo novo e ficha já visível. A identificação do efeito de uma alteração isolada requer um controle separado. Os [gestos com a correção ativa](gesto-aplicado/README.md) foram medidos à parte.

Veja os [pares](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-integracao/tizen-pares-contrastes.csv), as [tentativas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-integracao/tizen-pares.csv), o [método e a descrição dos dados](MEDICAO.md), o [protocolo prévio](PROTOCOLO.md) e as [versões](VERSOES.md). Execute `python3 -B conferir.py` para verificar os resultados.
