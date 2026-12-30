# Prioridade do primeiro bloco no leitor Android

Ensaio de extração de áudio e vídeo na abertura a frio de um MKV direto, sem preparo da ficha. As três opções usam o mesmo arquivo e o mesmo extrator do [ensaio do bloco inicial](../README.md). A diferença está na ordem dos pedidos HTTP. O aplicativo e o Media3 permanecem inalterados.

## Decisão de 30 de dezembro de 2026

**Manter P no laboratório.** A prioridade formou 1,5 s de reserva antes da referência em 32 dos 32 pares e chegou aos 8 s depois dela nos mesmos 32 pares. O início ideal até 8 s de mídia melhorou em 12 pares. A primeira amostra comprimida exigiu três GETs e 96.178 bytes no extrator em todos os casos.

O pior déficit em N ocorreu sempre logo antes da 53ª amostra do conjunto de áudio e vídeo, com 683 ms de cobertura. Em P, no link de 2 MiB/s, esse ponto passou à 259ª amostra, com 3.584 ms de cobertura. A 25 ms por GET sem teto individual, a mediana da espera no primeiro futuro caiu de 6.299 para 2.191 ms. No segundo futuro a espera passou de 31 para 8.019 ms. O tempo da reserva de 1,5 s omite essa segunda pausa.

O leitor preservou as mesmas três faixas de 4 MiB necessárias para reunir as 194 amostras de vídeo e 376 de áudio até 8 s. O montante lido pelo extrator foi de 11.660.950 bytes. Como a primeira espera faz a janela prever até oito pedidos, ao liberar o primeiro resultado P inicia mais trabalho futuro do que o extrator precisa nesse intervalo. Ao fim da sessão o servidor escreveu de 4.571.136 a 5.128.192 bytes adicionais em P. Houve dois GETs extras em 21 pares, um em nove pares e empate em dois. A contagem inclui as especulações interrompidas.

Com 8 MiB/s sem teto individual, o ganho mediano pareado no início ideal foi de 1.167 ms. Acrescentar limite de 2 MiB/s por GET tornou esse ganho inconsistente, com quatro vitórias em oito e mediana de −6 ms. Com 2 MiB/s agregados, P piorou o início ideal em 16 de 16 pares. No perfil com teto individual de 0,5 MiB/s a mediana foi de 7.029 ms de atraso.

### Validação da origem e dos cancelamentos

A [captura N/P](prioridade.csv) tem 88 sessões e 448 marcos. Os 64 casos de desempenho e as oito sondas encurtadas chegaram a 8 s. Na sonda curta P retomou o fluxo original. Em oito sessões o leitor rejeitou o primeiro bloco truncado após três tentativas. Nas oito interrupções o primeiro futuro ainda estava pendente. O maior tempo de `close` nessas interrupções foi de 0,624 ms ou menos e as quatro vagas foram devolvidas. O relógio de fechamento do leitor é diferente do tempo para terminar as tarefas do servidor. O servidor pode ainda estar aguardando o atraso de um GET já recebido.

A prioridade protegeu contra antecipação inútil quando o primeiro bloco falhou. No caso de resposta truncada, o servidor escreveu medianas de 9.462.712 bytes em N e 1.115.064 em P. O risco observado nas sessões que realmente avançaram impede aplicar a política de forma geral.

### Tempos e custos

O [resumo](resumo.csv) registra medianas em milissegundos, inclusive o início ideal até 8 s de mídia. A coluna Rede mostra a capacidade agregada em MiB/s, o atraso em ms por GET e a política por conexão. Livre permite usar o teto agregado inteiro em um GET. Limitada impõe também um quarto do total por conexão.

| Rede | 1ª N → P | 1 s N → P | 1,5 s N → P | 2,5 s N → P | 5 s N → P | 8 s N → P | Ideal N → P |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2 · 25 · livre | 179 → 180 | 8.182 → 3.252 | 8.182 → 3.252 | 8.183 → 3.253 | 8.230 → 11.279 | 8.232 → 11.291 | 7.499 → 7.693 |
| 2 · 350 · livre | 1.147 → 1.149 | 9.358 → 4.423 | 9.359 → 4.424 | 9.359 → 4.425 | 9.406 → 12.738 | 9.415 → 12.783 | 8.675 → 9.152 |
| 8 · 25 · livre | 117 → 126 | 2.146 → 976 | 2.146 → 976 | 2.147 → 976 | 2.149 → 3.007 | 2.152 → 3.009 | 1.463 → 292 |
| 8 · 350 · livre | 1.093 → 1.099 | 3.394 → 2.223 | 3.394 → 2.224 | 3.395 → 2.225 | 3.397 → 4.588 | 3.403 → 4.590 | 2.711 → 1.540 |
| 2 · 25 · limitada | 385 → 380 | 10.497 → 10.173 | 10.497 → 10.173 | 10.498 → 10.174 | 10.541 → 20.216 | 10.564 → 20.226 | 9.814 → 16.632 |
| 2 · 350 · limitada | 1.356 → 1.349 | 11.822 → 11.499 | 11.822 → 11.499 | 11.823 → 11.500 | 11.828 → 21.901 | 11.830 → 21.908 | 11.138 → 18.313 |
| 8 · 25 · limitada | 175 → 184 | 2.873 → 2.848 | 2.874 → 2.848 | 2.874 → 2.849 | 2.896 → 5.545 | 2.898 → 5.569 | 2.190 → 2.164 |
| 8 · 350 · limitada | 1.148 → 1.149 | 4.176 → 4.087 | 4.176 → 4.087 | 4.180 → 4.088 | 4.182 → 7.115 | 4.184 → 7.126 | 3.493 → 3.530 |

As diferenças de tempo abaixo são as medianas dos [pares](pares.csv), N menos P em ms. O déficit de P simula a partida ao completar 1,5 s de conteúdo. A diferença de MiB escritos usa P menos N no fechamento. A mediana das diferenças pode divergir da diferença entre medianas.

| Rede | Δ 1,5 s | Δ 8 s | Δ ideal | Déficit P a 1,5 s | GETs N → P | Δ MiB fim |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 2 · 25 · livre | 4.933 | −3.061 | −188 | 4.436 | 10,0 → 11,5 | 4,80 |
| 2 · 350 · livre | 4.962 | −3.358 | −450 | 4.750 | 10,0 → 11,5 | 4,55 |
| 8 · 25 · livre | 1.165 | −856 | 1.165 | 0 | 10,0 → 11,5 | 4,73 |
| 8 · 350 · livre | 1.168 | −1.190 | 1.168 | 0 | 10,0 → 12,0 | 4,41 |
| 2 · 25 · limitada | 370 | −9.633 | −6.779 | 6.466 | 10,0 → 12,0 | 4,87 |
| 2 · 350 · limitada | 336 | −10.079 | −7.174 | 6.808 | 10,0 → 12,0 | 4,84 |
| 8 · 25 · limitada | 37 | −2.654 | 37 | 0 | 10,0 → 12,0 | 4,83 |
| 8 · 350 · limitada | 81 | −2.938 | −29 | 0 | 10,0 → 12,0 | 4,80 |

### Controle de conexão única

A [série U](unica.csv) tem 16 sessões, 96 marcos e três GETs em cada sessão, com somente uma conexão em uso por vez. Em seis das oito configurações, começar no marco de 1,5 s seria suficiente para atravessar os 8 s do teste sob consumo ideal. Em ambas as configurações com limite individual de 0,5 MiB/s o déficit foi de cerca de 13,5 s. Nesse caso, a conexão sozinha não repõe os bytes à taxa da mídia. A opção U merece ser considerada como referência de custo, com atenção a leituras sustentadas e recuperação do paralelismo. A série não justifica ativá-la globalmente.

| Rede | U 1,5 s | U 2,5 s | U 5 s | U 8 s | U ideal | U déficit a 1,5 s | U MiB fim |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2 · 25 · livre | 1.567 | 2.470 | 4.819 | 7.719 | 261 | 0 | 11,15 |
| 2 · 350 · livre | 2.559 | 3.500 | 5.888 | 8.733 | 1.233 | 0 | 11,16 |
| 8 · 25 · livre | 519 | 776 | 1.429 | 2.236 | 148 | 0 | 11,16 |
| 8 · 350 · livre | 1.496 | 1.754 | 2.400 | 3.200 | 1.128 | 0 | 11,15 |
| 2 · 25 · limitada | 5.347 | 8.571 | 16.707 | 26.814 | 18.835 | 13.488 | 11,14 |
| 2 · 350 · limitada | 6.224 | 9.430 | 17.645 | 27.729 | 19.750 | 13.526 | 11,14 |
| 8 · 25 · limitada | 1.495 | 2.346 | 4.540 | 7.251 | 257 | 0 | 11,16 |
| 8 · 350 · limitada | 2.500 | 3.362 | 5.576 | 8.258 | 1.237 | 0 | 11,15 |

A taxa inicial entre 32 e 128 KiB se sobrepôs em duas redes diferentes. Nas 20 sessões por topologia, contando os três modos e os dois atrasos, a rede livre de 2 MiB/s deu de 1,318 a 1,637 MiB/s e a rede limitada de 8 MiB/s deu de 1,479 a 1,675 MiB/s. A janela inicial tampouco identifica uma queda futura de vazão. O perfil mais lento, limitado a 0,5 MiB/s por conexão, ficou entre 0,383 e 0,443 MiB/s. Essas observações não definem um limiar universal de escolha.

As 544 linhas dos dois arquivos foram validadas no diretório preparado e no checkout. Os hashes, a cobertura e as quantidades até 5 s também coincidiram com o ensaio anterior do bloco dividido. Treze alterações deliberadas em cópias temporárias foram rejeitadas, incluindo abertura antecipada, teto omitido, entrega após interrupção, hash alterado e marcação inconsistente do déficit.

## Hipótese e controles

- **N** é a política original da revisão `8bd42225dbc4e53d01d1d0a74184fb55a8c34c50`. A sonda 206 de 1 MiB ocupa uma vaga. Depois de 128 KiB lidos, o leitor pode pedir mais três blocos de 4 MiB. Ao terminar a sonda, pode usar a quarta conexão. Um primeiro resultado pendente eleva a fila de pedidos para até oito, com no máximo quatro conexões simultâneas neste servidor.
- **P** preserva as fronteiras originais e só agenda o primeiro bloco depois de atingir os mesmos 128 KiB. O teto de um único pedido do pool vale também ao terminar a sonda e ao encontrar o primeiro resultado pendente. O leitor retoma a janela original assim que o primeiro `Future.get` retorna com sucesso e o consumidor retira esse resultado da fila. Não é preciso terminar de ler os 4 MiB em memória. Uma sonda curta, uma faixa explicitamente delimitada ou uma leitura de cauda não ativa P.
- **U** é o controle com o bit 1 de experimento que já existe no leitor, `singleConnection = true`. O pedido inicial vai até o fim do arquivo. Há nova abertura para Cues e outra para retomar a leitura, como nas outras políticas. Os pedidos não usados são interrompidos pelo extrator. A série U é separada, sem pareamento com N ou P.

A [instrumentação](instrumentar.py) exige hashes conhecidos e modifica somente os arquivos gerados pelo [preparo](preparar.sh). O servidor responde 206 a uma faixa por vez em cada conexão. As três aberturas do extrator usam o pedido progressivo do Media3 1.8.0, com as duas flags de cache e `Icy-MetaData: 1` na interface do leitor. A fábrica de reprodução, a sessão HTTP e o extrator são novos em cada tentativa. As classes auxiliares Android são as da [bancada JVM](../../README.md). Não há cache de mídia, tráfego na navegação ou comunicação externa na medição.

## Protocolo definido antes da coleta

O relógio começa antes de `open`. O alvo zero marca a primeira amostra comprimida de vídeo em `sampleMetadata`. Os demais alvos exigem 1, 1,5, 2,5, 5 e 8 s de cobertura contínua nas duas trilhas. A [referência de PTS](../referencia.py) trata reordenação de quadros e atraso inicial de AAC. O extrator recebe os pacotes em ordem de decodificação e só avança o tempo contínuo quando completam as lacunas anteriores. São conferidos o mapa de busca, os dois saltos solicitados, a duração, as trilhas, os bytes, os PTS, os hashes cumulativos e os eventos de transferência.

O servidor impõe 25 ou 350 ms de espera antes dos cabeçalhos de **cada** GET e uma capacidade agregada de 2 ou 8 MiB/s. O arquivo tem 68.301.250 bytes em aproximadamente 48 s, cerca de 1,36 MiB/s em média. O teto agregado é comum a todas as conexões. A cobrança de cada porção de até 16 KiB ocorre antes de escrever os bytes. O relógio tem no máximo uma reserva por trabalhador. O tempo ocioso não gera crédito para o fluxo agregado.

- Em `normal`, qualquer resposta pode usar integralmente a banda disponível.
- Em `limitada`, cada GET também tem teto individual de um quarto da banda, ou 0,5 e 2 MiB/s. Cada escritor aguarda sua vez fora do bloqueio do relógio comum. Depois a reserva entra no mesmo link agregado. O ensaio confere o limite em cada escrita e na soma da sessão.
- Em `sonda_curta`, o servidor entrega 256 KiB de uma sonda de 1 MiB. A continuação deve começar no fim efetivamente recebido. P permanece desativada.
- Em `bloco_curto`, a resposta ao primeiro pedido de 4 MiB termina um byte antes do fim. O leitor precisa rejeitá-la nas três tentativas e encerrar sem entregar o bloco incompleto.
- Em `cancelar`, a thread consumidora é interrompida no primeiro contato com um futuro pendente. A leitura fica restrita ao cabeçalho, índice e sonda. As vagas precisam ser recuperadas e os eventos de abertura e fechamento, equilibrados. Não simula o ciclo inteiro da Activity.

A [série](serie.py) percorre os oito perfis de rede e três controles nas ordens NPPN e PNNP, invertendo a sequência dos perfis na segunda passagem. São quatro pares adjacentes por condição. U usa duas passagens independentes pelas oito redes em ordens inversas. O aquecimento de cada modo ocorre fora dos arquivos. O encerramento de cada sessão exige o fechamento de todas as conexões do leitor e das tarefas HTTP antes da próxima abertura.

## Como identificar a espera deslocada

O instante de formação de uma reserva, por si só, não diz se a leitura continuará a tempo. Em cada chegada de amostra, o ensaio calcula o instante desde a abertura menos a cobertura contínua de áudio e vídeo já disponível **antes** dessa chegada. Um consumidor ideal a 1× precisa iniciar suficientemente tarde para cobrir a maior dessas diferenças. Exemplo com 3 s completos antes da chegada de uma amostra aos 8 s de relógio implica esperar pelo menos 5 s na abertura para atravessar aquele ponto.

O máximo acumulado até cada marco fica em `inicio_ideal_ns`. Os campos `gargalo_ns`, `anterior_us` e `ordem_gargalo` preservam o instante, a cobertura anterior e a ordem da amostra que determinou o máximo. O déficit para um início hipotético no marco de 1,5 s é o máximo entre zero e a diferença entre o início ideal calculado até 8 s e o relógio no marco de 1,5 s da mesma sessão. A cobertura que chega após os 8 s não participa. Não se presume que o decodificador, a lógica de carregamento ou a tela tenham esses mesmos tempos.

## Campos adicionais

A [descrição dos campos de base](../README.md#campos-de-leitura) também vale aqui, com as seguintes diferenças.

- `prioridade` registra elegibilidade e ativação de P. `liberou_ns` mede quando a janela normal pôde abrir. Zero significa que a prioridade não se aplicou ou o primeiro bloco não foi consumido. Nenhum pedido posterior pode preceder a liberação em P.
- `limite_individual_bps` é expresso em **bytes** por segundo, zero sem limitação individual. O sétimo número de cada entrada de `faixas` é o instante de início do serviço do corpo da resposta. `esperas` vale `nenhum` em U.
- Os pares `primeiro_ns` e `primeiro_bytes`, `ate32_ns` e `ate32_bytes`, `ate128_ns` e `ate128_bytes` descrevem a primeira leitura e as leituras que cruzam 32 e 128 KiB na volta do índice. Os contadores são cumulativos desde essa volta. O relógio do leitor é tomado antes de antecipar o primeiro pedido. `extrator_primeiro_ns` e `extrator128_ns` medem a chegada ao extrator e conferem a transferência. Esses dados servem para análise posterior. Não alteram decisões do leitor.
- A taxa entre 32 e 128 KiB usa as diferenças reais de bytes e relógios, evitando a demora anterior à primeira leitura e a contagem do primeiro pacote já entregue. Uma amostra curta assim pode refletir rajadas e o custo de agendamento. Não identifica sozinha a capacidade total do link.

## Reprodução

O Python 3 com a biblioteca padrão valida os arquivos desta pasta, sem instalar bibliotecas.

```bash
python3 -S -B analise.py prioridade.csv
python3 -S -B analise.py unica.csv
python3 -S -B cruzar.py prioridade.csv unica.csv
```

Para nova coleta em host de ensaio com os [pré-requisitos da JVM](../../README.md), JDK 17, cache do SDK Android e FFmpeg, comece na raiz do repositório. Sem o segundo argumento opcional de `executar.sh --verificar`, a bancada gera a [mídia sintética](../../remux/README.md) localmente. Com esse argumento ela usa os arquivos físicos conferidos do diretório de remux. Os CSVs são abertos em modo exclusivo. Use o nome `unica.csv` para a série U.

```bash
umask 077
pasta=$(mktemp -d)
bash tools/play-lab/promocao-android/matroska/bloco/prioridade/preparar.sh "$pasta/lab"
cd "$pasta/lab"
bash executar.sh --verificar
bash executar.sh prioridade.csv
bash executar.sh unica.csv
python3 -S -B analise.py prioridade.csv pares.csv
python3 -S -B cruzar.py prioridade.csv unica.csv resumo.csv
```

O [analisador](analise.py) valida a ordem, os orçamentos, o agendamento e os marcos e calcula as diferenças pareadas. Ganhos de tempo positivos significam N menos P. Os custos são P menos N. A [comparação conjunta](cruzar.py) verifica hashes, amostras, tempos de apresentação e quantidades entre N, P e U. Ela também confirma que coincidem os blocos necessários ao extrator em N e P. A fila especulativa pode emitir quantidades diferentes de GETs antes do cancelamento. As medianas de U são descritivas e não entram nos pares.
