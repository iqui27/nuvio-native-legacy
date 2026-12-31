# Controle de atraso em Assistir · método

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

Esse ensaio produz uma espera artificial no aplicativo de laboratório para testar um mecanismo. Não serve para estimar a frequência de falhas espontâneas nem o tempo até aparecer a imagem.

## Desenho

Um TPK de identidade exclusiva, separado da bateria espontânea, usa `5e842f17b2c2952a6f41c57360b15daae9cf518d` no clone descartável do emulador Tizen 10 x86-64. A configuração é E, com prioridade de uma fonte já pronta. O teste preserva a segunda oferta tardia e a mesma mídia sintética AVC 3840 × 2160 SDR com AAC estéreo. A regra de produção usa o limite de 700 ms no botão Assistir.

O [plano registrado antes da coleta](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-controle/plan-delay.json) tem SHA-256 `870498ef0d84841cd4ab1c91ae75bac2d42106f3aaa1c47f4cf3b5e2e4743c8d`. Cada um dos três blocos alterna 86 e 1.100 ms de pressão. Há um caso com e outro sem pausa para cada duração em cada bloco. A ficha, a origem dos comandos e o pacote são os mesmos nas quatro condições. Cada tentativa parte de uma nova abertura do app e o botão é conferido após uma espera de 2,9 s na ficha.

O controle insere uma pausa com `SDL_Delay(950)` só após a primeira armação de OK no botão primário, depois de `armarPrimario()`, dentro de `detail_evento_`. Só a thread do aplicativo que recebeu o pressionar espera. Os casos de referência passam pelos mesmos pontos de medição sem dormir. O sistema operacional, a injeção e o emulador não recebem instrução de pausa. A espera da thread pode bloquear indiretamente outro componente. Por isso também se mede se a soltura terminou de ser inserida no SDL antes, durante ou depois da espera.

## Decisão paralela

O aplicativo executa a ação original. A sonda calcula uma segunda escolha no ramo de OK primário no `KEYUP`, sem chamar Play ou Fontes e sem substituir a duração oficial. Essa regra foi fixada antes das 12 tentativas.

1. Conservar o carimbo SDL do primeiro pressionar armado, a identificação física da tecla e o relógio da armação. O controle só injeta Return.
2. Na soltura correspondente, exigir carimbos não nulos, mesma tecla e scancode válidos, ausência de indicação de ponteiro ou repetição. Medir a idade ao armar e ao soltar, a idade total e o intervalo dos carimbos em aritmética de 32 bits sem sinal. Rejeitar valores acima de 5.000 ms.
3. Se os dados forem válidos, usar a diferença entre os carimbos de soltar e pressionar. Se falharem, manter a duração original. Registrar o resultado no limite original de 700 ms. O valor de 5 s limita esta sonda de laboratório e não define política de produção.

## Medição e conferência

O evento virtual `input_event_key_qcode` do QEMU 2.8 mede quando o OK foi entregue pressionado e solto. O retorno do comando é registrado à parte. Registram-se `Key.Time`, entrada em C#, ponte nativa, `SDL_PushEvent`, retirada, `app_evento`, ficha, armação, começo e fim da espera, duração aplicada, decisão paralela, ramo real e pedido. Os dados ficam em memória até o retorno da decisão ou o limite sem resposta. Os CSV trazem tempos relativos por tentativa em cada relógio.

Na captura de tela, o padrão de vídeo exige pelo menos 31 de 45 pontos reconhecidos. A confirmação automática de Fontes exige os mesmos recortes de título e cartão da prova espontânea. Em D08EH e D10EH só o título coincidiu pixel a pixel. Ambos os painéis foram confirmados pela leitura da captura, com a indicação separada `Fontes (visual)`. Nesses dois casos, a coluna de coincidência do cartão continua em zero. A captura de 800 × 450 é lida em RGB, com x de 465 até 546 e y de 41 até 61 para o título, x de 462 até 730 e y de 105 até 185 para o cartão. Nenhuma imagem ou chave acompanha a entrega.

Execute `python3 -B conferir.py` nesta pasta. A análise usa os [resultados](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-controle/tizen-controle.csv), as [marcas do injetor](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-controle/tizen-controle-injetor.csv) e os [eventos da aplicação](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-controle/tizen-controle-eventos.csv). O campo `estado` registra a integridade da medição. O acerto da ação está em `classificacao`. Os campos `sombra_corrigiu` e `sombra_piorou` usam a duração real do injetor como referência e descrevem o que mudaria se a decisão paralela tivesse efeito.


## Integridade do pacote

Só para o clone descartável, identidade de teste `NuvioGK226.Nuvio`. O TPK de laboratório compilado no MacBook tinha SHA-256 `1f02a2a0f189ee37b646a2199c836727c082e24f1d89a499590cffb65e489fc3`. O pacote do mesmo teste após a assinatura local do SDK usada no emulador tinha SHA-256 `8fddfc6550148377624df79bbb3260e2335b74ea8c52d34b4069c7c14a13d8b8`. A biblioteca nativa tinha SHA-256 `00d7444a37314e27599a2965c0830c65859453f26fee4105f7ac0f755ffc0594`. O ensaio conferiu o conteúdo nativo, o executável gerenciado e os dois arquivos de mídia no pacote de teste assinado. Nenhum desses pacotes é de distribuição.
