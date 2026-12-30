# Como conferir o ensaio R/J

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

O [plano de 32 cliques](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/plano-estabilidade-rj.json) e o [protocolo](PROTOCOLO.md) foram fixados antes da compilação das duas sondas. O SHA-256 do protocolo é `551c13a91342b934f408139b7ed41510338536ccb0fac12a2f3a6fe2ec35caf9`. Os identificadores de tentativa combinam o braço, a letra do cenário, J e o bloco. Em `REJ01`, por exemplo, R é a referência do par `EJ01`. Os pares RJ e JR alternam a ordem.

## Leitura dos arquivos

Com Python 3 e sua biblioteca padrão, execute `python3 -B conferir.py` nesta pasta. A conferência usa os dados de medição extraídos, em vez de abrir um emulador. Não distribui executáveis, vídeos, capturas ou perfis de desenvolvimento.

| Registro | Interpretação |
|---|---|
| [Aberturas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj.csv) | Uma linha por OK. Os campos `imagem`, `principal` e `estavel_30s` separam presença do padrão, abertura qualificada e continuidade confirmada. |
| [Pares](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-pares.csv) | Valores de R e J e diferença J menos R dentro de cada par e cenário. |
| [Resumo](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-resumo.csv) | Medianas dos braços e das diferenças, recortes por ordem e por critério de inclusão. |
| [Cliques](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-cliques.csv) | Momento de confirmação pelo monitor em relação ao início do envio, contagens de teclas, resultado visual e eventuais falhas do controlador. |
| [Injetor](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-injetor.csv) | Descer e soltar pelo QEMU. A primeira marca é o zero local do traço. |
| [Gesto na aplicação](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-tecla.csv) | Tempo de entrada, fila, liberação e ramo. A aplicação guarda as linhas em memória até a decisão. |
| [Marcos](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-marcos.csv) | Abertura da ficha, origem, oferta, política, decisão, preparo, início, eventos e posições do player. |
| [Relação entre relógios](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-sync.csv) | Tempos de envio e retorno das trocas locais, em microssegundos, no convidado e no PC. |
| [Capturas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-capturas.csv) | Início e fim das capturas em relação ao envio, cores detectadas, dimensões da saída e, durante a reprodução, diferenças de pixels e hashes RGB. |
| [Movimento](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-movimento.csv) | Comparação visual de 1,5 s com 5,5 s e de 19,5 s com 20,5 s após a primeira imagem. |

## Três bases de tempo

A origem de `pc_` é o início da escrita de `sendkey ret` no PC. O envio e a resposta desse comando abrangem uma operação do monitor. Ele agenda a soltura. Só se calcula a duração real da tecla virtual pelo próprio traço do QEMU. As marcas desse traço são relativas à primeira descida. Não se usa a hora do ACK para inferir o instante absoluto de processamento pelo aplicativo.

A origem dos campos `tempo_us` no aplicativo é a abertura da ficha. As trocas `g0` e `g1` medem envio e recepção no convidado. As marcas `h0` e `h1` medem recepção e retorno no PC, em relação à escrita do OK. Não se subtraem diretamente tempos de máquinas diferentes. A sincronização usa limites locais das duas trocas que cercam cada evento, descritos no protocolo. As janelas derivadas não cobrem erro arbitrário do relógio virtual, custo da sonda ou toda a variabilidade de uma execução.

A janela de imagem vai do início da última captura negativa ao fim da primeira positiva. Os campos `ok_prepare_ms` e `ok_prepared_ms` estimam o momento da chamada e o do retorno de `PrepareAsync` no relógio do PC, com limites próprios. `prepare_imagem_ms` começa na chamada. `prepared_imagem_ms` começa no retorno. `tpk_preparo_ms` é a duração interna do preparo. `tpk_pedido_escolha_ms` começa na recepção de Play pela aplicação. O sinal de preparo e a primeira posição positiva não são medidas de imagem. Uma diferença cuja janela cruza zero não permite fixar a ordem dos dois marcos. As medianas de trechos diferentes não são aditivas.

## Gesto

Em `tecla.csv`, a direção é 1 para pressionar e 0 para soltar. O pedido final usa −1. `tick_ms` é o relógio de despacho SDL relativo ao primeiro registro, com aritmética de 32 bits. `stamp_ms` traz o carimbo SDL do OK na mesma referência nos registros a partir da saída de `SDL_PushEvent`. Em `callback` identifica a janela NUI, 1 para a principal e 2 para outra janela do aplicativo.

- `callback` usa `x` para o tempo informado pelo sistema NUI em ms e `y` para o instante de entrada do C# em µs. Cada campo usa como zero a primeira descida observada nesse registro. Não há medida da duração física de um controle remoto.
- `nativo`, `antes_push`, `apos_push`, `fila`, `app` e `ficha` identificam ponte, envio ao SDL, retirada e tratamento. Em `apos_push`, `x` é o retorno da operação e em `fila` é a duração em ms desde o ciclo anterior de tratamento. `armou` guarda em `x` o instante de armação, relativo ao zero SDL.
- `duracao` registra em `x` o valor efetivamente usado para escolher a ação e em `y` o valor anterior ao ajuste. Em R são iguais. Em J a primeira leitura ocorre após a regra de carimbos SDL. `ramo` e `pedido` usam `x=1` para Play e `x=2` para Fontes.
- Se a quantidade de registros da sonda divergir do total informado, o gesto fica incompleto. A retenção do injetor, o tempo do NUI, o intervalo de entrada do C# e o intervalo entre consumos em SDL são observações independentes.

## Fonte, formato e player

Em `marcos.csv`, `profile` traz o modo e se a preferência entre complementos está ativa. `policy` registra a recuperação efetiva e o prazo em ms. `settings` traz seleção manual e preferência pelo primeiro resultado. `decision` registra a busca parcial e o número de itens. `chosen` traz origem escolhida e altura. `media_source` registra qual origem recebeu a requisição do primeiro byte de uma faixa maior que 60 kB. `offer` indica resposta pronta e `published` indica inclusão na lista. `loop_get` traz os limites em bytes de uma leitura e `loop_sent` registra o número enviado e o solicitado. Interromper a leitura ao fechar o teste é esperado.

- `prepare`, `prepared`, `start` e `started` têm o restante de microssegundos registrado em `a` já incorporado ao tempo. `firstclock` é a primeira consulta positiva observada depois da chamada de início. Em `sample`, `a` é a posição de mídia em ms e `b` é o custo da consulta em ms. O tempo amostrado é o da posição aceita pela aplicação, normalmente no meio da consulta. A sonda pode descartar leituras próximas e não solicita uma consulta extra ao player.
- Em `player`, `a` é o tipo de evento e `b` é o primeiro valor encaminhado pelo player. Os tipos relevantes são 1 pronto, 2 tocando, 3 pausa, 4 fim, 5 erro, 6 tamanho, 7 porcentagem de buffer, 8 velocidade, 9 travado, 10 consulta lenta, 11 busca concluída, 12 busca sem sucesso, 13 cadência e taxa, 14 retomada e 15 início. Os erros de sessão são observados quando entram no tratamento de eventos do player. O teste não observa todos os detalhes do decodificador. A ausência de aviso não descarta atraso menor que a cadência da sonda.
- `hole` é a decisão de tornar a camada de vídeo visível, com posição em ms e tempo até concluir a troca. `hole_trigger` usa `b=1` para o limiar de posição ou `b=2` para prazo, somando 10 quando ainda não havia marca de reprodução. `hole_swap` separa o tempo antes da chamada de troca da duração dela. Em `hole_ticks`, o primeiro valor é a paridade do carimbo inicial e o segundo é o deslocamento aplicado pela revisão. Em `hole_trigger`, o primeiro valor é o intervalo real em ms entre a leitura inicial e a verificação, ou −1 sem referência. `disparo_antes_prazo` identifica um prazo computado de ao menos 3.000 ms com menos de 3.000 ms decorridos de fato, usando a diferença unsigned de 32 bits e o ramo de prazo. É uma análise complementar. Nenhum destes marcos substitui o reconhecimento visual.
- O relógio e o conteúdo são independentes do tempo de primeira imagem. A emenda a 20 s é verificada pelas posições imediatamente abaixo e acima desse valor. As capturas a 19,5 s e 20,5 s após a imagem podem ocorrer mais tarde no conteúdo. A diferença entre elas indica movimento nessa janela sem certificar que todos os quadros intermediários apareceram.

## Reconstituição da mídia

`python3 -B repetir.py padrao-20s.mp4 padrao-140s.mp4` produz o arquivo completo a partir do vídeo sintético exato usado na bancada. O destino deve ser um arquivo novo. O comando verifica o SHA-256 da entrada e da saída. A receita do padrão original está em `tools/play-lab/tizen-tpk/README.md` do repositório. Versões diferentes dos codificadores podem alterar seus bytes. Os dados das medições não exigem nenhum desses vídeos para conferência.

## Cobertura complementar do relógio

A regra principal exige 30 s observados desde a primeira imagem e 30 s de amostras do player desde o início de reprodução. A posição do player pode começar antes de a camada de vídeo aparecer. Como controle adicional, `amostras_entre_imagem_30s` conta apenas as posições cujo intervalo projetado inteiro fica entre o fim da primeira captura positiva e 30 s depois. `avanco_dentro_30s_ms` calcula a diferença de posição entre a primeira e a última dessas leituras, sem extrapolar até os limites da janela. `imagem_ate_amostra_max_ms` e `amostra_ate_30s_max_ms` indicam as maiores lacunas possíveis nas bordas. A análise é descritiva e não altera a regra de inclusão.
