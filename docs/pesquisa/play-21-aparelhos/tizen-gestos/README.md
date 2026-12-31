# Um clique curto abriu Fontes no Tizen

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

Em 56 tentativas no emulador Tizen 10 x86-64, a ficha acertou **47 de 48 cliques curtos e 7 de 8 gestos longos**. As 56 decisões tiveram confirmação na tela. Nenhum gesto do injetor mudou de classe em relação ao tempo programado. Houve um único pressionar e uma única soltura em cada tentativa. Não houve repetição sinalizada pelo SDL nem falha de inserção na fila.

| Prioridade da fonte | Curto de 86 ms → Play | Longo de 1.100 ms → Fontes |
| --- | ---: | ---: |
| E, pronta | 24/24 | 3/4 |
| L, oferta tardia | 23/24 | 4/4 |

## Onde o gesto mudou de classe

As colunas mostram a duração entre pressionar e soltar em cada camada, em milissegundos. O botão Assistir considera longo um gesto de pelo menos **700 ms**.

| Tentativa | Injetor | Key.Time | Callback C# | Carimbos SDL | Retirada da fila | Entrada do app | Duração aplicada | Resultado |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| G49LC | 86,052 | 0 | 13,930 | 13 | 1.033 | 1.033 | 1.033 | Fontes indevidamente |
| G48EH | 1.100,103 | 652 | 694,769 | 695 | 657 | 656 | 656 | Play indevidamente |
| G28EC | 86,041 | 0 | 6,404 | 1 | 714 | 712 | 0 | Play correto |

**G49LC reproduziu o problema.** O pressionar ficou 5 ms na fila, a soltura ficou 1.025 ms. O intervalo entre os carimbos de entrada era 13 ms. A diferença de espera elevou a duração observada a 13 + 1.025 − 5 = 1.033 ms. A soltura foi retirada no quadro seguinte, iniciado 1.033 ms depois do anterior. A imagem do painel foi idêntica à dos erros antigos. A medição não indica o que atrasou o quadro.

**G48EH mostra o limite da correção.** O gesto longo já parecia curto em `Key.Time` e continuava abaixo de 700 ms ao entrar na fila. Trocar o relógio da ficha não resolve esse caso.

**G28EC impede uma interpretação incorreta dos testes antigos.** O aplicativo recebeu o par com 712 ms de diferença. A tecla de pressionar levou 711 ms da entrada em `app_evento` até a ficha, e o gesto acabou avaliado como curto. As durações antigas de 2.505 e 1.656 ms foram observadas em `app_evento`. As imagens confirmam que Fontes abriu, mas a causa exata daqueles dois casos continua desconhecida.

## O que mudaria com o horário do evento

Nesta série, a classificação pelos carimbos SDL ou por `Key.Time` acertaria 55/56, com **uma correção, nenhuma regressão e uma falha restante**. É uma simulação sobre os registros. O aplicativo medido manteve a decisão original nos 56 casos. A simulação SDL usa a mesma tecla física do OK primário, sem ponteiro nem repetição, com marcas presentes e diferenças de 32 bits sem sinal. Rejeita idades ou intervalos acima de 5 s e volta ao cálculo original se os dados não servirem. As 56 tentativas tinham os dois carimbos e passaram nas verificações possíveis na reconstrução.

Em 32 dos 48 cliques curtos, a ficha usou uma duração de 0 a 1 ms. Nesses 32, a primeira marca de até 1 ms já apareceu em `Key.Time` em 17 casos, nos carimbos SDL em 12 e na retirada em 3. São camadas diferentes de um sistema virtual. Uma diferença de zero significa dois carimbos iguais, mesmo que a retenção real do emulador tenha ficado entre 85,446 e 92,132 ms.

A base é `5e842f17b` com instrumentação de laboratório. Os resultados não estimam a frequência em TVs físicas nem o tempo de abertura de uma versão de distribuição. O controle com pausa artificial fica separado.

[Como reproduzir](METODO.md) · [Resultados](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-gestos/tizen-gestos.csv) · [Eventos do app](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-gestos/tizen-gestos-eventos.csv) · [Injetor](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-gestos/tizen-gestos-injetor.csv) · [Conferência offline](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-gestos/conferir.py)
