# Android · quando a primeira leitura adianta o bloco seguinte

Base A em `354509832`, correção B em `4f737ec9a`. O ensaio utiliza os leitores efetivos de cada revisão, o HTTP do Media3 1.8.0, a publicação da decisão de adoção e o orçamento de conexões. O servidor existe apenas em loopback. Os controles de UI, carga e rede são os descritos no [ensaio de regressão](../README.md).

## Resultados no MacBook

**A primeira leitura avançou um tempo de resposta, mas o fluxo contínuo voltou a esperar no pedido seguinte.** O ganho permaneceu quando houve salto imediato ao índice ou quando a resposta adotada continha todo o índice. Foram 288 medições sem erro em 30/12/2026, oito pares por cenário. Os valores da tabela são medianas em milissegundos desde o clique com adoção no meio do primeiro GET.

| Atraso imposto | Primeira leitura contínua A → B | 512 KiB A → B | 3,75 MB A → B | Salto ao índice A → B | Só índice A → B |
| --- | --- | --- | --- | --- | --- |
| 0 ms | 0,69 → 0,26 | 31,66 → 32,07 | 260,17 → 260,04 | 1,23 → 0,68 | 0,60 → 0,21 |
| 200 ms | 307,20 → 99,79 | 337,95 → 338,68 | 774,20 → 776,82 | 518,08 → 315,79 | 314,28 → 102,22 |
| 650 ms | 983,24 → 326,65 | 1.014,10 → 1.017,11 | 1.901,07 → 1.905,16 | 1.641,98 → 991,18 | 987,03 → 322,92 |

Na leitura contínua com 650 ms, B antecipou a primeira entrega em 655,29 ms na mediana pareada. O intervalo dessa entrega até o bloco completo cresceu 658,52 ms. O saldo até o bloco foi de −4,52 ms, variando de −25,84 a +22,44 ms. Com 200 ms, o saldo foi de −3,08 ms. As pequenas diferenças no bloco não separam as versões com segurança. Já o salto imediato economizou 204,78 ms e 650,97 ms nos dois cenários.

No controle frio de B os 3,75 MB chegaram em 673,01 e 1.575,37 ms, respectivamente 103,81 e 329,79 ms antes dos cenários com adoção. Com essa antecedência de meio pedido, iniciar do zero evitou esperar o restante do primeiro GET antes da reabertura. Essa comparação descreve os cenários e não recomenda eliminar o preparo. O teste força a janela em que nenhum byte foi lido.

No fluxo contínuo houve dois GET até a primeira entrega em A e um em B. O segundo em B começou no byte 8. Até completar o bloco, o servidor havia enviado em torno de 17 MB nos dois lados, incluindo antecipação dos workers. Não houve economia consistente nessa trajetória. O salto passou de três GET para dois. Para o índice já em curso, foram dois GET e 4.994 bytes em A, contra um GET e 2.497 bytes em B.

A tentativa de calibração anterior parou no encerramento do servidor sem nenhuma medição gravada. A versão usada nos quatro blocos fecha explicitamente os sockets restantes depois de fechar o leitor.

## Como medir

Cada cenário combina 0, 200 ou 650 ms impostos por resposta, com adoção ou partida sem preparo. A taxa nominal é de 16 MiB/s por conexão, com pacotes de 16 KiB. O relógio da latência começa na leitura dos cabeçalhos do pedido pelo servidor. Na adoção, o clique acontece após metade do atraso do primeiro GET, ainda sem resposta. Para garantir a mesma janela com atraso zero, o servidor aguarda a publicação da decisão de adoção. No controle `frio`, o leitor normal começa no clique, sem GET anterior. Nenhum modo compensa o tempo decorrido antes do clique.

O recurso lógico é idêntico nos dois lados e tem 5.490.455.272 bytes. Os valores obedecem a `posição % 251`. Cada leitura confere o tamanho fornecido por `open`, verifica todos os bytes entregues e libera as vagas do orçamento antes do ensaio seguinte. Três trajetórias isolam a diferença entre continuar e pular.

- `continuo` pede 8 bytes, depois blocos de até 64 KiB. Marca 512 KiB e 3.750.000 bytes contíguos desde o início. O segundo volume equivale aritmeticamente a 2,5 s a 12 Mb/s. A duração real depende da mídia, do extrator e da seleção de trilhas.
- `salto` pede 8 bytes, fecha a primeira leitura e abre os 2.497 bytes finais no offset 5.490.452.775. Confere o EOF. A trajetória só representa saltos que ocorrem antes da segunda leitura do cabeçalho.
- `indice` começa com o pedido dos 2.497 bytes finais já em curso na adoção. Pede a janela completa e confere o EOF. O controle frio começa diretamente no mesmo offset.

As trajetórias simulam acesso a bytes de um índice de arquivo grande. O recurso gerado não contém vídeo codificado. Não há decodificação, áudio, teste de resolução, tela, medição de primeiro quadro ou estimativa da frequência desses fluxos na TV. O servidor corta os pedidos no fim do arquivo. O [controle de resposta inválida e eco de faixa](../README.md) roda separadamente.

## Ordem e custos

Duas JVMs persistentes, com um processador disponível em cada uma e prioridade reduzida, atendem uma medição por vez. Antes do CSV, cada JVM percorre as seis combinações de trajetória e tipo sem atraso. Há quatro blocos, com ordem ABBA, BAAB, ABBA e BAAB. O início da grade de cenários gira cinco posições por bloco. O pareamento compara as posições 1–2 e 3–4 de cada bloco, no mesmo cenário. O resumo usa a mediana das diferenças A menos B de cada par. Um resultado positivo favorece B em tempo ou custo. A mediana das diferenças pode divergir da subtração das duas medianas.

O [CSV bruto](comparativo.csv) guarda tempos monotônicos em nanossegundos desde o clique. `antes_ns` é a antecedência do primeiro GET em relação ao clique no modo de adoção. `primeira_ns` termina quando o primeiro `read` entrega bytes. `prefixo_ns` marca 512 KiB na trajetória contínua e vale −1 nas outras. `util_ns` marca o fim da trajetória antes de validar o vetor ou liberar o leitor. `entregues` conta bytes retornados à aplicação.

`gets_primeira` e `gets` contam os pedidos já observados pelo servidor até a primeira leitura e o marco útil. `offset_segundo` é a posição do segundo pedido e vale −1 quando não há outro. `enviados` soma escritas de corpo concluídas pelo servidor no marco útil. As colunas com `_fechamento` incluem a atividade até encerrar os sockets. Nas leituras paralelas, parte dos bytes já foi antecipada para o trecho seguinte. A contagem de escritas pode diferir dos bytes na rede por buffers e escritas interrompidas. Não representa descarte integral. `interrompidos` conta respostas interrompidas durante o envio, inclusive fechamento intencional no salto e no fim do recorte. `estado` registra o resultado do ensaio. O [resumo](resumo.csv) separa falhas e usa apenas pares completos com sucesso.

## Reprodução

Na árvore Git com ambas as revisões, prepare um diretório temporário privado. Essa etapa só extrai arquivos.

```bash
umask 077
lab=tools/play-lab/promocao-android/latencia
pasta=$(mktemp -d)
bash "$lab/preparar.sh" "$pasta/ensaio"
```

No host de testes com as dependências do [ensaio de regressão](../README.md), execute o diretório preparado. O comando não instala pacotes. Use uma pasta nova para cada série. A geração do resumo só lê o CSV e pode ser executada no repositório.

```bash
bash "$pasta/ensaio/executar.sh" comparativo.csv
python3 -B "$lab/resumir.py" "$pasta/ensaio/comparativo.csv" > "$pasta/resumo.csv"
```
