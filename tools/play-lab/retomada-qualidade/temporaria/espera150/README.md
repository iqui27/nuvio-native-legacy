# Espera de 150 ms na retomada

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

**Reprovada para distribuição.** No teste de 30/12/2026 a espera atrasou a reserva de 1080p em até 167,2 ms e retirou a proteção rápida contra uma reserva vencida. O experimento só roda com ativação explícita na cópia descartável. A produção permanece intacta.

## Resultado na IBM ARM64

Foram 190 pares, totalizando 380 pedidos de filme. Cada par partiu do mesmo estado sintético com marca de recuperação automática em 1080p. O controle entregou imediatamente a URL salva e verificou a 1080p em paralelo. A alternativa deslocou a verificação para a 4K e aceitou apenas respostas concluídas em menos de 150 ms. A coluna de diferença é a mediana das diferenças individuais entre os dois pedidos do par.

| Resposta 4K em loopback | 4K com espera | Imediato, mediana | Com espera, mediana | Diferença pareada | Maior tempo com espera |
| --- | --- | --- | --- | --- | --- |
| 0 ms | 10/10 | 8,1 ms | 17,7 ms | +13,4 ms | 33,7 ms |
| 80 ms | 10/10 | 1,0 ms | 100,6 ms | +99,6 ms | 118,7 ms |
| 140 ms | 4/10 | 4,2 ms | 150,9 ms | +150,3 ms | 168,7 ms |
| 180 ms | 0/10 | 0,4 ms | 167,4 ms | +160,7 ms | 168,9 ms |
| 400 ms | 0/10 | 7,8 ms | 150,8 ms | +146,7 ms | 167,6 ms |
| 404 aos 80 ms | 0/10 | 0,5 ms | 100,7 ms | +100,2 ms | 103,3 ms |
| 206 com prefixo inválido | 0/10 | 0,5 ms | 17,7 ms | +17,2 ms | 37,4 ms |
| Lista substituída durante o pedido | 0/10 | 0,5 ms | 50,4 ms | +50,0 ms | 51,0 ms |

A tabela usa um laço de 16.667 µs, cinco repetições por prioridade e ordem alternada. Com 140 ms, a 4K venceu em 2/5 pares por prioridade. O laço de 1.000 µs também deu 4/10 no agregado. A espera inclui criação da tarefa e transporte. O limite de 150 ms restringe o término da verificação, e a entrega aguarda o laço de atualização. O prazo não garante que a URL chegue em até 150 ms.

O controle imediato entregou 1080p nos 190 pedidos. Com a variante ativa, os controles de link antigo, escolha manual, edição diferente, 4K ausente ou marcada mantiveram 1080p sem iniciar sonda 4K. A lista substituída invalida a promoção e mantém uma só entrega da reserva no mesmo pedido.

**Voltar.** Nos 20 abandonos com a espera ativa, nenhum pedido entregou URL. No laço de 16.667 µs, o abandono aconteceu em 50,2 ms na mediana. O trabalho de rede terminou até 110,0 ms depois do pedido de cancelamento. No laço de 1.000 µs, os números foram 40,5 ms e até 121,0 ms. A liberação mais tardia ocorreu 152,8 ms após começar a verificação. São máximos observados. O cancelamento lógico bloqueia entrega tardia, sem promessa de corte imediato no transporte. No controle, a 1080p já tinha sido entregue antes do abandono.

**Requisições.** Um GET de sonda por pedido. O controle fez 190 para 1080p. A variante fez 180 para 4K e 10 para 1080p nos controles negativos. O servidor também observou 379 HEAD assíncronos na raiz nas janelas de medição, compatíveis com o aquecimento existente em `src/rede.c`. Um HEAD tardio pode cair na janela seguinte. O backend de vídeo é simulado e não faz o download real. As contagens não incluem a preparação inicial dos dados.

## Reserva também vencida

[Quatro verificações separadas](reserva.csv) usaram 404 nas duas URLs. Depois da resposta HTTP, o teste forneceu tempos simulados a `fontevolta_decidir`. Com o player ainda carregando sem quadro ou erro, o controle tinha a sonda `FV_FALHOU` e recuou já na consulta de 150 ms. A variante tinha `FV_NADA` para 1080p. Ainda esperava aos 30.000 ms e recuou aos 30.001 ms. Um erro explícito do player provocou recuo logo nos dois modos e nas duas prioridades. A diferença vem de `src/fontevolta.c` nas linhas 516–524 e do prazo em `src/fontevolta.h`. O relógio foi injetado após receber os 404. A bancada não observou 30 segundos de tela preta em uma TV.

## Limites e recomendação

Os tempos vão do pedido vinculado ao cartão até a chamada de `player_definir_fonte`. A lista completa já estava disponível, o que favorece a alternativa. Os arquivos só existem no servidor de teste em `127.0.0.1`, sem resolução externa, cobrança, credenciais, redirects ou mídia real. A VM compartilhada executou com prioridade baixa. Os resultados não medem o primeiro quadro, a vazão, o índice, a decodificação 4K ou a capacidade de retomar no ponto correto. Mesmo uma resposta 206 com MIME de vídeo e 128 bytes com assinatura `ftyp` pode preceder um arquivo quebrado.

A oportunidade sem pedido extra é aproveitar uma verificação que a própria ficha já concluiu quando a pessoa habilitou o preparo ou a pré-carga. O Play da ficha já consulta esse resultado. O cartão imediato de Continuar não oferece naturalmente esse intervalo, como mostra o [teste sem espera](../README.md). Manter o atalho e sua sonda de 1080p quando não existir resultado anterior seguro. Não iniciar buscas por foco, sondas de serviços com cobrança ou esperas novas.

## Reprodução e leitura

[Dados completos](resultados.csv) e [resumo por cenário](resumir.py). Cada tripla do resumo significa mediana, percentil 90 por posto e máximo. O CSV usa microssegundos nos campos com sufixo `_us`. O valor −1 indica ausência do evento. `entrega_us` mede o envio da URL. `retorno_us` inclui o restante do quadro. `io_us` mede o fim da tarefa desde a sua criação. `liberacao_us` começa no comando de cancelamento. `erro` é o código do transporte e `status` é o HTTP.

Leitura dos dados sem compilar nem usar rede, a partir da raiz do repositório

```sh
dir=tools/play-lab/retomada-qualidade/temporaria/espera150
python3 -B "$dir/resumir.py" "$dir/resultados.csv"
```

Para repetir exclusivamente em Linux de laboratório com isolamento e dependências descritas no [roteiro principal](../README.md), executar na cópia autorizada

```sh
dir=tools/play-lab/retomada-qualidade/temporaria/espera150
LAB_150=1 REPETICOES=5 NJOBS=2 bash "$dir/executar.sh" > /tmp/amostras-150.csv
LAB_150=1 RESERVA_404=1 NJOBS=2 bash "$dir/executar.sh" > /tmp/controle-reserva.csv
```

A variante utiliza [um patch adicional](espera.patch) sobre a [cópia de laboratório](../procedencia.patch). As asserções validam o roteamento, o prazo e as requisições. Os tempos variam entre execuções.
