# Tamanho dos blocos de leitura no Android

Ensaio isolado do leitor HTTP progressivo com o extrator Matroska do Media3 1.8.0. A pergunta é se pedir blocos uniformes menores antecipa uma sequência contínua de áudio e vídeo sem cobrar a vantagem em pausas ou pedidos excessivos.

## Resultados de 30 de dezembro de 2026

**O candidato para nova avaliação é 2 MiB em conteúdo de taxa moderada e conhecida.** Não há evidência para trocar o padrão em todas as origens. A reserva chegou antes nos 36 trios da mídia regular. A mesma mudança prejudicou a mídia de alta taxa em uma rede com teto por conexão. As duas mídias são 4K, portanto a resolução não basta para diferenciá-las.

### Taxa regular de 11,38 Mb/s

Nas [108 sessões](regular.csv), a primeira amostra de vídeo exigiu três GETs e 96.178 bytes. Até 16 s, as 386 amostras de vídeo, 751 de áudio e 22.977.735 bytes no extrator foram idênticos. A cobertura observada teria sustentado a reprodução a 1× até 16 s se ela começasse tanto no marco de 1,5 s quanto no de 2,5 s, em todos os braços e redes.

Nos [36 trios](comparacoes_regular.csv), os blocos de 2 MiB formaram 2,5 s de reserva entre 965 e 4.056 ms antes dos de 4 MiB, com ganho mediano pareado de 1.327 ms. Também anteciparam as coberturas de 1,5, 5 e 16 s e o início ideal nos 36 casos. A mediana do ganho até 16 s foi de 1.128 ms. Para a primeira amostra houve 18 vitórias em 36 e diferença mediana inferior a 1 ms.

Os blocos de 1 MiB anteciparam o marco de 2,5 s em 1.994 ms na mediana contra 4 MiB, mas atrasaram o de 16 s em oito dos 36 casos. Contra 2 MiB, a opção de 1 MiB chegou antes aos 2,5 s em 36 de 36 trios e depois aos 5 s em 31 de 36. O ganho inicial deve ser pesado contra a frequência dos pedidos e o comportamento tardio.

Cada célula traz [medianas](resumo_regular.csv) em ms na ordem **4 / 2 / 1 MiB**. A rede indica o teto agregado em MiB/s, o atraso por GET em ms e o teto individual em MiB/s. Livre permite que um único GET use toda a capacidade.

| Rede | 1,5 s | 2,5 s | 5 s | 16 s | Início ideal até 16 s |
| --- | ---: | ---: | ---: | ---: | ---: |
| 2 / 25 / livre | 8.194 / 4.209 / 2.239 | 8.194 / 4.229 / 2.241 | 8.208 / 4.236 / 4.226 | 16.212 / 12.267 / 12.133 | 7.510 / 3.526 / 1.548 |
| 2 / 350 / livre | 9.397 / 5.389 / 3.417 | 9.398 / 5.421 / 3.424 | 9.414 / 5.422 / 5.627 | 17.593 / 13.882 / 13.910 | 8.714 / 4.706 / 2.734 |
| 8 / 25 / livre | 2.143 / 1.149 / 657 | 2.144 / 1.159 / 661 | 2.157 / 1.164 / 1.170 | 4.171 / 3.192 / 3.161 | 1.459 / 465 / 149 |
| 8 / 350 / livre | 3.403 / 2.397 / 1.903 | 3.403 / 2.400 / 1.903 | 3.404 / 2.405 / 2.704 | 5.710 / 5.051 / 5.655 | 2.719 / 1.714 / 1.219 |
| 8 / 25 / 2 | 2.901 / 1.572 / 901 | 2.901 / 1.572 / 903 | 2.905 / 1.582 / 1.592 | 5.587 / 4.303 / 4.370 | 2.217 / 888 / 259 |
| 8 / 350 / 2 | 4.182 / 2.855 / 2.196 | 4.182 / 2.863 / 2.197 | 4.197 / 2.866 / 3.218 | 7.207 / 6.226 / 7.256 | 3.499 / 2.172 / 1.506 |

O custo mediano em cada rede foi de 13 / 18 / 28 GETs. Contra 4 MiB, a mediana pareada de bytes escritos até o encerramento diminuiu 7,89 MiB com 2 MiB e 8,16 MiB com 1 MiB. O arquivo continuou idêntico. O leitor menor deixou menos dados antecipados em trânsito ao encerrar a sessão. A maior rajada observada em um segundo chegou a 7 / 7 / 11 GETs. Na origem de 8 MiB/s e 25 ms, sem teto por conexão, a mediana do primeiro bloqueio no resultado do pool caiu de 1.618 para 628 e 134 ms.

Doze das 108 sessões entraram na janela otimista de 1.001 ms descrita abaixo. Todas usaram blocos de 1 MiB em 8 MiB/s a 25 ms. O tempo semelhante dos marcos de 1,5 e 2,5 s em várias redes indica que a espera pelo bloco inteiro pode custar mais que o segundo adicional de cobertura.

### Alta taxa de 49,19 Mb/s

Nas [36 sessões](alta.csv), a primeira amostra de vídeo chegou com seis GETs e 236.554 bytes no extrator. O primeiro pacote de vídeo ultrapassa o limiar de 128 KiB e três novas requisições já começaram quando o extrator recebe a amostra. Os três tamanhos entregaram exatamente as mesmas 386 amostras de vídeo e 751 de áudio até a cobertura de 16 s, com 97.912.715 bytes consumidos pelo extrator.

As [24 comparações](comparacoes_alta.csv) de 2 ou 1 MiB com a referência de 4 MiB chegaram antes ao marco de 1,5 s. Todas chegaram depois aos marcos de 5, 8 e 16 s. Com 2 MiB, o ganho mediano pareado no início ideal até 16 s foi de 1.000 ms sem teto individual e uma perda de 753 ms com teto. Com 1 MiB, o ganho passou de 360 ms sem teto individual para uma perda de 4.341 ms com teto. A direção de cada efeito foi a mesma nos seis trios daquela condição.

**No marco de 2,5 s configurado para a partida comum, a conclusão muda.** Com 1 MiB o marco atrasou nos 12 pares. Com 2 MiB houve atraso mediano de 234 ms sem teto individual e antecipação mediana de 185 ms com teto, mas essa antecipação deixou um déficit maior durante os 16 s observados. Nenhuma sessão de alta taxa formou 1,5 s em menos de 1.001 ms após o primeiro byte.

| Teto individual | Tempo até 2,5 s com 4 / 2 / 1 MiB | Déficit ao iniciar em 2,5 s com 4 / 2 / 1 MiB |
| --- | ---: | ---: |
| Livre | 3.491 / 3.724 / 4.267 ms | 0 / 0 / 0 ms |
| 2 MiB/s | 4.749 / 4.556 / 5.248 ms | 621 / 1.563 / 4.431 ms |

Medianas de [tempo e custo](resumo_alta.csv) com 8 MiB/s compartilhados e atraso de 350 ms por GET. Os cinco primeiros tempos medem a chegada dos dados desde a abertura, em ms. As duas colunas seguintes estimam o primeiro instante que evitaria falta até os horizontes de 8 e 16 s, em ms. A última coluna conta as sessões em que iniciar ao ter 1,5 s de reserva esgotaria a cobertura antes do fim observado.

| Teto por GET | MiB | 1ª | 1,5 s | 5 s | 8 s | 16 s | Ideal até 8 s | Ideal até 16 s | GETs | MiB escritos | Faltas |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Livre | 4 | 1.125 | 3.401 | 5.719 | 8.076 | 14.917 | 3.263 | 3.263 | 31 | 97,03 | 0/6 |
| Livre | 2 | 1.119 | 2.490 | 6.331 | 8.874 | 16.507 | 2.261 | 2.261 | 54 | 98,95 | 0/6 |
| Livre | 1 | 1.127 | 2.771 | 6.686 | 9.965 | 18.788 | 2.316 | 2.907 | 100 | 95,66 | 4/6 |
| 2 MiB/s | 4 | 1.242 | 4.190 | 7.217 | 10.764 | 19.810 | 4.433 | 5.367 | 31 | 97,92 | 6/6 |
| 2 MiB/s | 2 | 1.245 | 3.433 | 7.929 | 11.321 | 21.435 | 4.140 | 6.118 | 54 | 96,29 | 6/6 |
| 2 MiB/s | 1 | 1.239 | 3.771 | 8.861 | 13.409 | 25.599 | 5.615 | 9.663 | 100 | 96,24 | 6/6 |

Com teto individual, reduzir de 4 para 2 MiB parece vantajoso até 8 s e se torna prejudicial até 16 s. Com 1 MiB, até uma reserva de 5 s teria falhado em seis de seis sessões, com déficit mediano de 803 ms. Mesmo os blocos de 4 MiB sob esse teto podem exigir mais reserva se a leitura prosseguir.

Sem teto individual, o tempo mediano sem nenhum corpo de resposta em curso entre a volta de Cues e o último marco subiu de 1,44 para 2,48 e 4,56 s conforme diminuímos o bloco. Com teto individual, quase não houve intervalos vazios, mas o tempo com quatro corpos simultâneos caiu de 13,77 para 11,25 e 6,65 s. Nessa condição, a taxa agregada efetiva após o início do corpo de retorno caiu de 5,22 para 4,73 e 3,92 MiB/s. A demanda dos pacotes nos primeiros 16 s é de aproximadamente 5,80 MiB/s.

## Protocolo

O [preparo](preparar.sh) aproveita as medições do [ensaio de prioridade](../prioridade/README.md), mas extrai novamente `ParaleloDataSource.kt` da revisão `8bd42225dbc4e53d01d1d0a74184fb55a8c34c50`. A [instrumentação](instrumentar.py) recusa hashes desconhecidos. Na cópia temporária, o seletor passa 4, 2 ou 1 MiB ao parâmetro `pedaco` do construtor. A outra diferença no leitor são os registros de tempo. O primeiro bloco não é dividido nem priorizado. Nenhuma opção chega ao aplicativo.

A sonda inicial de 1 MiB, o gatilho de 128 KiB, a faixa HTTP inclusiva, a política de tentativas, o tratamento da cauda e a janela de antecipação vêm do leitor original. Com esta origem de teste há no máximo quatro conexões e a fila pode crescer para oito pedidos se o consumidor encontrar o próximo resultado pendente. Reduzir o tamanho encurta o horizonte em bytes da mesma fila. A origem local não reproduz os limites especiais de serviços de terceiros.

O servidor limita o total entregue pelo conjunto de GETs. Na rede limitada impõe também um teto individual de 2 MiB/s. São limites superiores. A espera por pacote, o custo da JVM e o tempo entre pedidos podem deixar a taxa obtida abaixo do contratado. Cada GET espera 25 ou 350 ms antes dos cabeçalhos. A configuração não simula DNS, TLS, controle de congestionamento ou uma CDN real.

| Mídia | Teto compartilhado | Teto por GET | Atraso por GET |
| --- | ---: | ---: | ---: |
| Regular | 2 MiB/s | Somente o compartilhado | 25 e 350 ms |
| Regular | 8 MiB/s | Somente o compartilhado | 25 e 350 ms |
| Regular | 8 MiB/s | 2 MiB/s | 25 e 350 ms |
| Alta | 8 MiB/s | Somente o compartilhado | 350 ms |
| Alta | 8 MiB/s | 2 MiB/s | 350 ms |

Para cada uma das oito condições, a [série](serie.py) alterna todas as seis permutações de três tamanhos. Cada tamanho aparece duas vezes em cada posição, e cada par de tamanhos aparece nas duas ordens. Os perfis rodam com deslocamento a cada rodada. São 108 sessões regulares e 36 de alta taxa, com seis trios por condição. Cada sessão usa um leitor, uma fábrica, um servidor de loopback e um extrator novos. O aquecimento fica fora da série. Em cada trio, o tempo ganho é o valor de 4 MiB menos o da alternativa. A variação de custo usa a alternativa menos 4 MiB.

## Integridade e leitura dos resultados

As mídias são geradas localmente com o mesmo desenho sintético em AVC 3840 × 2160 a 24 fps, GOP de 24 quadros e AAC estéreo silencioso a 48 kHz. Cada arquivo dura cerca de 48 s, tem o índice no fim e é reaproveitado sem alterar a codificação entre os três braços. A mídia regular é a [mesma do ensaio anterior](../../remux/README.md). Na segunda mídia, a [receita do FFmpeg](https://ffmpeg.org/ffmpeg-doc.html) usa `-b:v 54M -maxrate 54M -bufsize 54M`. Os [Clusters do Matroska](https://ffmpeg.org/ffmpeg-formats.html#matroska) têm limite explícito de 16 MiB para caber um grupo de quadros dessa ordem de tamanho. O remux precisa preservar todos os pacotes e os 48 pontos de busca.

| [Perfil medido](perfis.csv) | Arquivo em Mb/s | Pacotes nos primeiros 16 s em Mb/s | Primeiro pacote de vídeo em bytes | Índice final em bytes |
| --- | ---: | ---: | ---: | ---: |
| Regular | 11,379 | 11,389 | 94.447 | 952 |
| Alta | 49,190 | 48,652 | 234.814 | 961 |

A [calibração inicial](calibracao52.csv) com limite de 52M produziu 48,828 Mb/s no arquivo e 47,985 Mb/s nos primeiros 16 s. A segunda geração ficou 0,810 Mb/s abaixo do piso pretendido de 50 a 52 Mb/s, um desvio de 1,62%. Mantivemos esse arquivo sem preencher artificialmente os pacotes. O valor para o arquivo divide os bits totais pela duração e inclui o contêiner. A taxa inicial usa os pacotes com PTS inferior a 16 s e exclui o contêiner.

O [perfil](perfis.py) distingue o SHA-256 do arquivo físico do hash de pacotes e configuração dos codecs. Metadados do contêiner podem mudar entre novas gerações. Em cada série, a sequência de PTS, bytes, amostras, tipos, flags e conteúdo precisa coincidir a cada marco nos três tamanhos. Os dois arquivos não são comparados por igualdade de payload, pois são codificações diferentes.

O relógio começa antes de abrir a origem. O primeiro marco ocorre na primeira amostra comprimida de vídeo. Os demais exigem cobertura contínua de áudio e vídeo até 1, 1,5, 2,5, 5, 8, 10, 12, 14 e 16 s. A referência preserva a ordem de decodificação do vídeo, exige que as lacunas de apresentação sejam preenchidas e desconta o atraso do AAC ao contar a cobertura. O [método de cálculo do início ideal](../prioridade/README.md#como-identificar-a-espera-deslocada) verifica o pior déficit acumulado em todas as chegadas até o marco, sob consumo ideal a 1×. A primeira amostra da mídia de alta taxa pode por si só ultrapassar o gatilho de 128 KiB. Não se força a contagem de GETs da mídia menor.

Os [campos do estudo anterior](../prioridade/README.md#campos-adicionais) conservam a semântica de relógios e limites. O parâmetro testado aparece em `mib` e `pedaco_bytes`. Os detalhes de `faixas` e `esperas` estão na primeira linha de cada sessão. As linhas subsequentes usam `idem` para não repetir a lista. `escritos` contempla inclusive a antecipação de respostas que podem ser canceladas depois. `escritos_fim` e `gets_fim` incluem as atividades até a drenagem do servidor. A contagem de pedidos não equivale a conexões simultâneas.

O ensaio não mede o tempo desde o controle remoto, a resolução da fonte, o decodificador ou a imagem na tela. O carregador completo do player pode pausar a leitura em função da reserva ou da memória. O início ideal não representa uma configuração recomendada de buffer nem uma garantia após o horizonte observado.

### Comparação com a janela de partida

Na revisão avaliada, `CargaPlayer` em `NvPlayer.kt` configura 2.500 ms de reserva para a partida comum e 5.000 ms para recuperação. O estado do alocador também participa da decisão. O mecanismo adicional de `PartidaPlayer` recusa a antecipação de 1,5 s em aparelhos de pouca memória. Por isso é importante comparar os marcos de 1,5 e 2,5 s separadamente.

O campo `leitura_ate_1500_ns` mede do primeiro byte entregue ao extrator à primeira cobertura de 1,5 s. O relógio de `PartidaPlayer` começa quando o leitor informa a resposta, antes desse byte. Se essa mesma sequência fosse usada como reserva do player, um intervalo inferior a 1.001 ms entre o byte e o marco seria uma condição necessária para a janela de 1.000 ms, considerando o arredondamento do relógio em milissegundos. `abaixo_1001_ms` indica apenas essa triagem otimista e `deficit_1500_ns` calcula o atraso adicional teórico até 16 s. Não se simularam o LoadControl, as permissões de rede, o histórico de quatro vezes a taxa declarada exigido por `PartidaPlayer` ou os demais critérios da decisão real.

### Espera entre pedidos

Em [intervalos.csv](intervalos.csv), cada linha cobre uma sessão do começo do corpo de volta de Cues até o marco de 16 s. A [conferência](conferir_series.py) usa os mesmos relógios dos GETs, sem amostragem periódica. Para cada resposta com envio bem-sucedido, o intervalo vai da primeira reserva do corpo no limitador até a última escrita, com corte no marco final. A soma dos tempos com zero a quatro intervalos simultâneos deve bater com a duração observada. Essas janelas incluem as esperas do limitador. Elas permitem distinguir um intervalo sem corpos de um período com paralelismo parcial, mas não medem a ocupação física do link, os sockets ociosos ou a espera do decodificador.

Com quatro vagas, blocos de `B` MiB, atraso de 0,35 s por pedido e teto de 2 MiB/s por conexão, o máximo teórico sustentado em blocos inteiros é `min(8, 4 × B / (0,35 + B / 2))` MiB/s. Para 4, 2 e 1 MiB os tetos são 57,11, 49,71 e 39,48 Mb/s. Mesmo o teto de 2 MiB fica apenas 1,1% acima da média de 49,19 Mb/s. O menor bloco fica abaixo da demanda antes de considerar o custo do leitor.

Para essa mídia, a reprodução a 1× exigiria aproximadamente 88, 176 ou 352 GETs de dados por minuto, respectivamente, sem contar a sonda, saltos, tentativas ou itens antecipados. São projeções pelo volume do arquivo. A coleta efetiva tem 16 s de mídia. O limite de quatro vagas aqui representa uma origem comum da bancada. Em algumas origens, `MediaHttpBudget.DEBRID_PLAYER` limita o leitor a três vagas. Aplicar o mesmo modelo com três vagas reduziria até o teto dos blocos de 4 MiB para 42,84 Mb/s. Essa projeção não descreve a velocidade nem a política de um provedor específico.

## Controles

A [verificação de faixas delimitadas](Janelas.kt) lê 12 comprimentos no meio e no final do arquivo em cada tamanho. Os comprimentos incluem 4 KiB e valores na fronteira de 256 KiB, 1, 2, 4 e 8 MiB. O teste compara cada byte com o arquivo físico, verifica o comprimento de abertura, a leitura zero, o fim exato, as transferências e a devolução de vagas. O [validador](janelas.py) calcula a política esperada para a janela interna e a cauda, inclusive quando a sonda curta obriga a reabrir o pedido.

Os demais controles usam duas ordens inversas por caso e a mídia regular. Na sonda curta, só os dois pedidos iniciais de 1 MiB são atendidos com 256 KiB. O servidor diferencia a leitura de início e a volta do índice dos blocos subsequentes de igual tamanho. No bloco curto, o servidor devolve repetidamente o primeiro bloco do pool com um byte a menos. O leitor deve rejeitá-lo três vezes e não repassá-lo ao extrator. No cancelamento, a interrupção ocorre com o primeiro resultado pendente, sem entrega de bytes do pool após o pedido de parada. Em todos os casos o teto de quatro conexões, o fechamento dos eventos e o fim das tarefas HTTP são verificados.

As [72 janelas](janelas.csv) reproduziram os bytes e os intervalos esperados. No meio do arquivo, 1 MiB precisou de um GET e 1 MiB mais um byte precisou de dois com os três tamanhos. Ao pedir 8 MiB mais um byte, a contagem passou para 3, 5 e 9 GETs com blocos de 4, 2 e 1 MiB. No fim do arquivo, aumentar de 256 KiB para 256 KiB mais um byte mudou de uma para três respostas em todos os braços. Uma política de blocos menores também muda o limiar do paralelismo para algumas janelas delimitadas.

Dos [18 controles](controles.csv), as seis sondas curtas chegaram a 16 s com os mesmos hashes. Os seis blocos inválidos foram rejeitados e as seis interrupções encerraram a leitura sem entregar bytes adicionais. Nesses 12 casos o extrator consumiu 1.050.296 bytes. Nos blocos rejeitados, o servidor ainda escreveu entre 8.455.096 e 9.339.832 bytes até a drenagem, incluindo respostas antecipadas enquanto o primeiro bloco falhava. Nas interrupções, o fechamento do leitor levou menos de 0,42 ms e o encerramento do servidor demorou até 371 ms adicionais. Não equivale a interromper imediatamente tráfego que já saiu da origem.

## Reprodução

Apenas a biblioteca padrão do Python 3 é necessária para conferir as capturas nesta pasta.

```bash
python3 -S -B perfis.py calibracao52.csv
python3 -S -B perfis.py perfis.csv
python3 -S -B janelas.py janelas.csv
python3 -S -B analise.py controles.csv
python3 -S -B analise.py regular.csv
python3 -S -B analise.py alta.csv
python3 -S -B conferir_series.py . ../prioridade
```

A conferência conjunta lê também os dois CSVs de prioridade para exigir os mesmos bytes, PTS e hashes nas primeiras amostras e até o marco comum de 8 s da mídia regular. Os resumos e as comparações são recalculados a partir de cada sessão. A verificação não impõe uma ordem de desempenho entre os três tamanhos. Para regenerar somente a distribuição temporal em outro arquivo, use `python3 -S -B conferir_series.py . ../prioridade NOVO.csv` no checkout.

Para gerar novas capturas, use o host de ensaio com os [pré-requisitos da bancada Android](../../README.md), FFmpeg e Python já instalados. O argumento opcional de `executar.sh preparar` reutiliza o diretório de mídias do ensaio de remux. Sem ele a geração da mídia regular ocorre no diretório privado. A mídia de alta taxa é gerada em `alta/`. Inicie na raiz do projeto.

```bash
umask 077
pasta=$(mktemp -d)
bash tools/play-lab/promocao-android/matroska/bloco/tamanhos/preparar.sh "$pasta/lab"
cd "$pasta/lab"
bash executar.sh preparar
bash executar.sh gerar_alta
bash executar.sh perfis.csv
bash executar.sh janelas.csv
bash executar.sh controles.csv
bash executar.sh alta.csv
bash executar.sh regular.csv
python3 -S -B analise.py regular.csv resumo_regular.csv comparacoes_regular.csv
python3 -S -B analise.py alta.csv resumo_alta.csv comparacoes_alta.csv
```

Cada CSV é criado em modo exclusivo. No resumo, os sufixos numéricos de `t`, `ideal`, `gets`, `escritos` e `contatos` são os alvos em microssegundos. Os tempos são em nanossegundos. Os sufixos de `faltas` e `deficit` são os marcos iniciais em milissegundos. Uma falta é um caso com déficit positivo até 16 s de mídia. O déficit é a mediana do tempo adicional que esse início hipotético precisaria esperar.

`pico_gets_1s` e `pico_gets_10s` contam a maior rajada efetivamente observada em janelas móveis de um e dez segundos nas sessões de uma condição. `taxa_retorno_bytes_s` é a taxa mediana de bytes escritos desde a volta de Cues até o último marco, incluindo atrasos e antecipação. `escritos_alem_extrator` inclui tanto a antecipação que ainda poderia ser usada se a leitura continuasse quanto os bytes descartados na busca inicial. Nenhum desses valores, isoladamente, mede desperdício definitivo em uma reprodução completa.
