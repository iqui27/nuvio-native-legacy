# Primeiro bloco progressivo com avisos de 256 KiB

Esta experiência Android usa uma cópia privada do leitor de `4dfdf63fb9905c58faaaee0507b4934dda975091`. O APK fica intacto. As medições começam na abertura pelo extrator Matroska do Media3 1.8.0 e terminam na cobertura de 16 s de áudio e vídeo. O relógio não mede o clique, a decodificação ou a imagem na tela.

## Resultado

**Manter L em laboratório.** Nas 48 sessões do vídeo a 11,38 Mb/s, a entrega parcial antecipou a reserva de 2,5 s nos 24 pares, com ganho mediano de 986 ms. Aos 49,19 Mb/s, quatro dos oito pares melhoraram nesse marco e o ganho mediano foi de 0,063 ms. A CPU somada aumentou em 26 dos 32 pares. Três das oito condições atingiram o critério de investigação definido antes da coleta.

Nas 64 sessões, o extrator confirmou os mesmos pacotes de áudio e vídeo, ordem, PTS e contagem de bytes nos 640 marcos. A comparação com as séries [partes](../partes/perfis.csv) e [tamanhos](../tamanhos/perfis.csv) confirmou os hashes dos pacotes e da sequência. Cada nova montagem física gerou outro identificador de contêiner. Os arquivos N e L de cada par são o mesmo MKV. Em ambos os vídeos, aos 16 s foram entregues 386 amostras de vídeo e 751 de áudio.

O ganho mediano nos 32 pares foi de 867 ms na reserva de 2,5 s. A primeira amostra atrasou 0,135 ms na mediana, com melhoria em 14 pares. Aos 5 s e aos 16 s a mediana foi de 0,476 e 5,985 ms de atraso. O benefício para a reserva inicial, concentrado no arquivo de taxa regular, não demonstra uma antecipação do primeiro quadro na tela.

### Tempo e CPU por condição

O perfil indica o teto agregado em MiB/s, o atraso por GET em ms e o limite por conexão em MiB/s. A coluna de tempo mostra as medianas **N → L** em ms. Ganhos positivos indicam que L chegou antes. A CPU é a mediana da variação relativa por par, com o número de pares em que L gastou mais.

| Vídeo | Perfil | 1,5 s | 2,5 s | Ganho aos 2,5 s | Aos 5 s | Aos 16 s | CPU | Aumentos |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Regular | 2 / 25 / livre | 8.223 → 2.732 | 8.224 → 5.234 | +2.992 | +3 | +18 | +8,69% | 4/4 |
| Regular | 2 / 350 / livre | 9.403 → 3.928 | 9.404 → 6.425 | +2.965 | 0 | +7 | +16,43% | 4/4 |
| Regular | 8 / 25 / livre | 2.146 → 779 | 2.147 → 1.412 | +737 | −16 | −18 | +0,25% | 2/4 |
| Regular | 8 / 350 / livre | 3.397 → 2.023 | 3.397 → 2.645 | +749 | −2 | +7 | +1,22% | 2/4 |
| Regular | 8 / 25 / 2 | 2.857 → 1.058 | 2.857 → 1.874 | +989 | 0 | −18 | +3,71% | 4/4 |
| Regular | 8 / 350 / 2 | 4.132 → 2.336 | 4.132 → 3.147 | +985 | 0 | −4 | +2,27% | 4/4 |
| Alta | 8 / 350 / livre | 3.410 → 3.396 | 3.494 → 3.485 | +4 | +13 | −8 | +11,93% | 3/4 |
| Alta | 8 / 350 / 2 | 4.170 → 4.167 | 4.711 → 4.733 | −11 | +9 | +2 | +0,57% | 3/4 |

### Taxa regular

Nos [24 pares regulares](regular.csv), a cobertura de 2,5 s chegou de 701 a 3.010 ms antes em L, sempre sem déficit teórico até 16 s. A primeira amostra exigiu 96.178 bytes e o marco de 2,5 s exigiu 3.658.763 bytes. Aos 16 s, foram consumidos 22.977.735 bytes nas mesmas nove faixas HTTP necessárias em cada par.

**Partir sempre em 1,5 s seria arriscado.** Nas oito sessões L a 2 MiB/s, iniciar nessa condição deixaria entre 2.022 e 2.081 ms de déficit. A reserva de 2,5 s se formou entre 424 e 492 ms depois do início mínimo calculado. A maior espera do leitor ainda chegou a 7,71 s. A liberação parcial antecipou o primeiro bloco. Os posteriores continuaram exigindo o corpo inteiro.

A 8 MiB/s com 25 ms por GET, as quatro sessões L sem teto individual precisaram de 732 a 751 ms para montar 1,5 s de cobertura desde o primeiro byte. Sob teto de 2 MiB/s por conexão, as outras quatro precisaram de 1.004 a 1.019 ms. Só as primeiras quatro passaram na triagem otimista de tempo. N não passou em nenhuma. A versão contínua [C](../partes/README.md) havia levado entre 922 e 953 ms no perfil com teto. As duas baterias ocorreram separadamente.

Até 2,5 s de cobertura, L pediu duas faixas e escreveu 5,98 MiB a menos na mediana pareada. Ao terminar a sessão, a mediana foi de zero pedidos adicionais e 8 KiB a mais, com extremos de −176 e +224 KiB. L abriu um pedido especulativo adicional em seis pares, empatou em onze e abriu um a menos em sete. Os dois braços mantiveram de 13 a 14 GETs por sessão e um pico de até sete por segundo.

As sessões L fizeram 7.770 a 7.772 chamadas ao leitor contra 7.758 de N. Entre 1.155 e 1.157 chamadas de L consumiram dados do prefixo parcial. Foram 15 avisos do produtor e 13 a 15 ampliações de janela vistas pelo consumidor. Os 3,75 MiB anteriores à faixa final saíram pelo prefixo em todas as sessões.

Nos dois perfis a 2 MiB/s, a CPU subiu nos oito pares e a mediana relativa de cada perfil ultrapassou 5%. Somando os seis perfis regulares, o aumento mediano pareado foi de 4,075 ms ou 3,78%, com 20 aumentos em 24 pares. No subconjunto de dez pares com o mesmo número final de GETs e mesmo volume de vetores, a variação mediana foi +3,71%, com oito aumentos. Depois de descontar as alocações dos vetores, L alocou 33 a 152 KiB adicionais por sessão regular, com mediana de 84 KiB.

Todos os 32 pares mantiveram o teto calculado de vetores em 36 MiB e o pico de quatro conexões. Esse resultado só vale para os vetores das respostas. As alocações adicionais e os aumentos de CPU impedem concluir equivalência de custo.

### Controle de alta taxa

Nos [oito pares a 49,19 Mb/s](alta.csv), a primeira amostra exigiu 236.554 bytes. Para cobrir 1,5 s, o extrator já depende do segundo bloco depois da sonda. Para 2,5 s precisa do quarto. A cobertura de 16 s exigiu as mesmas 27 faixas e 97.912.715 bytes em todas as sessões.

O ganho mediano pareado no marco principal foi de 0,063 ms, com quatro vitórias e quatro perdas. Sem limite por conexão, a espera pelo primeiro trecho do bloco caiu de 2.135 para 287 ms, porém a maior espera de cada sessão continuou em torno de 2,19 s. A partida teórica sem reserva melhorou 645 ms na mediana pareada. Ao exigir a cobertura de 2,5 s o benefício caiu para 4 ms.

Com teto individual, L chegou ao marco de 2,5 s **11 ms depois** na mediana dos pares. Partir nesse instante deixaria entre 453 e 544 ms de déficit em todas as quatro sessões L e entre 496 e 569 ms nas quatro N. Todas teriam cobertura suficiente até 16 s se partissem apenas no marco de 5 s.

No perfil sem teto, a mediana pareada de CPU somada aumentou **11,93%** e três pares registraram aumento, acionando o critério de investigação. Os quatro valores foram −8,44%, +6,24%, +41,89% e +17,63%. No par extremo, os trabalhadores responderam por 118,7 dos 128,5 ms adicionais. Essa amostra não isola a causa. Com teto individual, a mediana pareada subiu 0,57%. Nos oito pares, os vetores tiveram o mesmo volume acumulado. As demais alocações de L superaram as de N em 190 a 222 KiB, cerca de 28 KiB na leitura e o restante nos trabalhadores.

L fez 8.947 chamadas ao leitor contra 8.940 de N. Das chamadas de L, 360 usaram a janela parcial. O servidor recebeu 30 a 31 GETs por sessão, com um pedido especulativo a menos em um par e igualdade nos demais. A variação de escrita final foi de −496 a +592 KiB, com mediana de +8 KiB.

### Controles de integridade

A conferência dos 12 controles com extrator detectou, antes da série de desempenho, dois rótulos invertidos no primeiro cabeçalho CSV. O gravador Python passou a identificar, na ordem emitida pela JVM, as esperas na trava e as ampliações de janela. A versão compilada, as mídias e as asserções permaneceram iguais. Os 12 controles foram executados de novo em outra pasta. Só a recaptura entra nas tabelas. Os 86 testes diretos usam cabeçalho independente emitido pelo próprio Kotlin.

As 86 execuções diretas passaram, com 22 leituras válidas, 54 rejeições esperadas e 10 cancelamentos. Cada uma das 12 recuperações dirigidas terminou após a leitura de 5.275.648 bytes verificados, incluindo 32 KiB do bloco seguinte. Todas utilizaram um único vetor para o primeiro bloco. Quando faltou um byte no corpo de 4 MiB, a tentativa seguinte confirmou todos os 3.932.160 bytes publicados antes de preencher o final do mesmo vetor. Uma resposta 503 intermediária permitiu a terceira tentativa dentro do limite existente.

O servidor que alterou apenas o último byte de um prefixo de 256 KiB na repetição, conservando a ETag, provocou falha nos dois sentidos da série. O consumidor de teste recebeu exatamente 1.310.720 bytes íntegros, a sonda e o prefixo inicial. O corte repetido no mesmo ponto também se encerrou ali após três tentativas. Não houve conexão com a segunda origem.

Nos dez cancelamentos sincronizados, o retorno mais demorado levou 2,171 ms e a sequência de fechamentos terminou em até 3,155 ms. Dois ocorreram enquanto a repetição comparava bytes antigos. O servidor de controle liberou os bloqueios assim que o consumidor parou. São tempos locais e não estimam a drenagem de uma conexão móvel ou remota.

As 12 sessões com o extrator incluíram quatro reproduções com sonda reduzida a 256 KiB. L adiantou a cobertura de 2,5 s em 384 e 329 ms nos dois pares. Aos 16 s, a diferença caiu para 18 e 2 ms. Em um par L abriu um pedido especulativo a mais e no outro abriu um a menos.

Nas quatro respostas com intervalo final encurtado em um byte, o leitor esgotou três tentativas sem entregar prefixo. O servidor escreveu entre 9.372.600 e 9.438.136 bytes por sessão nesses casos por causa dos pedidos paralelos em andamento. Nos quatro cancelamentos do extrator, o fechamento do leitor levou no máximo 0,282 ms. O servidor terminou em até 373 ms adicionais. O extrator recebeu 1.050.296 bytes em cada uma das oito sessões interrompidas ou rejeitadas.

## Versões

O [manifesto de versões](versoes.csv) compara os recortes do leitor da revisão K e da correção posterior `8384650711db97ffb3db945e8322fe3d98066ffa`. Entre elas os hashes de `ParaleloDataSource`, `ProgressiveBodyReader`, `MediaHttpBudget`, `PassivoMedidor` e `ThumbnailTimeline` são iguais. A bancada executa o recorte K com a instrumentação N/L derivada de [partes](../partes/README.md). As duas revisões mudam somente `HttpPreparo` e o recorte `OrigemPlayer` extraído de `NvPlayer` entre esses sete arquivos.

A correção posterior verifica o fim de um init MP4 adaptativo quando a resposta da ficha é transferida à reprodução. A condição exige fluxo não progressivo e troca de fábrica. As sessões aqui são MKV progressivos diretos, sem adoção e sem troca de fábrica. A comparação de código não identificou mudança nesse percurso. Esta coleta não executa o pacote pós-K nem valida a correção do MP4.

Na revisão K, `NvPlayer.kt` linhas 532–580 configura no controle de carga os parâmetros de 2.500 ms para partida e 5.000 ms para recuperação. O caminho de 1.500 ms em `PartidaPlayer.kt` também requer, entre outras condições, resposta rápida da origem conhecida, medição anterior de pelo menos quatro vezes o bitrate declarado, rede livre, ausência de incidente recente e autorização nativa. A contagem real começa na resposta HTTP, antes do primeiro byte entregue ao extrator. A TCL de 2,4 GB está no grupo de pouca memória pelas regras de `NvPlayer.kt` linhas 1799–1811 e 1876–1886, que impedem essa antecipação. O ensaio não sugere reduzir as reservas ou eliminar essas regras.

## Hipótese e protocolo

A [bateria anterior](../partes/README.md) antecipou o marco de 2,5 s em 32 pares. Também revelou que a publicação contínua pode gerar milhares de leituras parciais e que um corpo truncado depois de publicado perde a recuperação automática. Esta prova reduz o trabalho a uma única faixa e testa a repetição segura da mesma requisição.

O controle **N** usa a política de leitura de quatro conexões do aplicativo. A sonda de 1 MiB flui diretamente e o consumidor aguarda o resultado completo de cada pedido posterior de 4 MiB. A variante **L** libera no máximo quinze prefixos crescentes, alinhados a 256 KiB, somente no primeiro bloco completo da fila progressiva. Os demais resultados dependem da conclusão do `Future`. O número de trabalhadores, o limiar de 128 KiB para abrir o pool, as posições e o tamanho das requisições são os mesmos. Tanto o controle quanto a variante usam os mesmos observadores.

A [montagem](ajustar.py) reaproveita as verificações de identidade da bateria anterior, evita coleções temporárias na leitura comum de cabeçalhos e opera apenas no recorte temporário. A participação exige abertura direta do início com perfil de requisição conhecido, mesma fábrica, URL exata, resposta 206, comprimento e faixa consistentes e uma ETag forte. Sem confirmação na abertura, prevalece N. Alteração do pedido, mudança de versão ou redirecionamento posterior são recusados. O provedor continua responsável pela validade da ETag nas faixas sem sobreposição.

Na mídia regular da coleta anterior, o marco de 2,5 s atravessava 2.608.467 bytes do primeiro bloco de 4 MiB. O décimo aviso atende a essa demanda, com 12.973 bytes além do marco. A reserva de 1,5 s passava por 1.202.432 bytes desse bloco, 108.288 bytes antes do quinto aviso. Na mídia de alta taxa, a reserva de 2,5 s já entra no quarto bloco, portanto esse arquivo serve como controle da limitação de escopo.

Mantivemos a [matriz de redes](serie_l.py) e os arquivos físicos 4K sintéticos de 48 s com H.264, AAC estéreo silencioso e Cues no fim. Os limites agregados são 2 ou 8 MiB/s e o atraso é de 25 ou 350 ms antes de cada resposta. Os casos limitados acrescentam teto de 2 MiB/s por conexão em 8 MiB/s agregados. A mídia regular cobre as seis redes. A de alta taxa usa os dois perfis de 8 MiB/s com 350 ms. Cada condição tem quatro pares adjacentes, dois N-L e dois L-N, nas ordens N-L-L-N e L-N-N-L, com as redes em ordem inversa na segunda rodada. Há aquecimento separado. O servidor é HTTP em loopback com um único relógio para os corpos.

O desfecho principal é o tempo até **2,5 s contínuos nas duas trilhas**, preservando os mesmos bytes, PTS, ordem de decodificação e hashes. Para detectar espera deslocada, a comparação inclui primeira amostra, 1,5, 5 e 16 s e início ideal até 16 s. O início ideal é o maior valor de tempo de chegada menos a cobertura disponível antes de cada amostra para reprodução a 1×. O déficit adicional de cada marco é a parte positiva de início ideal menos o instante do marco. A partida sustentável com reserva de 2,5 s exige o maior dos dois instantes. A triagem de 1.001 ms desde o primeiro byte até 1,5 s de reserva é apenas um limite otimista de uma das condições de `PartidaPlayer`. As sessões estão sem cache, navegação, adoção de ficha ou alocador do player.

A comparação inclui os pedidos necessários, os pedidos especulativos, o volume escrito até cada marco e o custo após fechamento. As escritas da aplicação servidora não medem tráfego TCP ou energia. Uma visão agregada pode ocultar regressão em um perfil. São quatro pares por condição. As medianas e as contagens de vitórias têm caráter descritivo.

## Integridade e recuperação

O [produtor](Primeiro.kt) mantém o vetor de 4 MiB que já pertence ao pedido. A escrita progride depois da fronteira publicada. A trava protege os avanços e as esperas nessa fronteira. Uma vez liberada uma região, o consumidor pode fazer várias leituras sem voltar à trava. Só o `Future` de sucesso libera a faixa final de 256 KiB. A fila só consome o pedido uma vez. O prazo de espera de 60 s é compartilhado por todos os avisos desse bloco.

Quando o corpo termina cedo, L conserva o limite de três tentativas. Após nova conferência de URL, status, intervalo, total, ausência de codificação e ETag, a repetição do mesmo Range precisa reproduzir **cada byte já publicado**. O comparador usa até 64 KiB do final ainda invisível do próprio vetor. Só após a comparação inteira pode preencher e publicar o sufixo. Em divergência, a identidade é invalidada. O leitor mede no socket os bytes repetidos, entregando cada posição ao extrator uma única vez. Essa estratégia pode repetir tráfego como já faria N. Não resolve origens que truncam todas as respostas no mesmo ponto.

Os [controles diretos](defesas.csv) executam 43 casos nos dois sentidos. Incluem abertura sem ETag, ETag fraca ou ausente depois, redirecionamento, alteração da solicitação, status 200 e 416, 206 ambíguo, codificação, multipart, metadados ICY, leitura zero, EOF e fechamento repetido. Também incluem corte em 128 KiB, em 256 KiB, com progresso maior em uma terceira tentativa, faltando um byte no final do bloco, troca de ETag, mesmo validador com um byte alterado na repetição, 503 transitório durante a retomada, mudança de intervalo e cancelamento durante a comparação. Os [controles no extrator](controles.csv) medem sonda curta válida, bloco com fim incorreto e cancelamento. Os testes verificam os eventos do leitor, a devolução das quatro vagas e o término das tarefas.

## CPU, memória e limites

O [observador](Cpu.kt) usa [ThreadMXBean do JDK 17](https://docs.oracle.com/en/java/javase/17/docs/api/java.management/java/lang/management/ThreadMXBean.html#getCurrentThreadCpuTime()) na thread que executa o extrator e em cada trabalhador do leitor. A soma exclui a aplicação servidora, a geração dos hashes após a sessão e threads de coleta de lixo. O tempo de CPU tem unidade de nanossegundos, com exatidão dependente da JVM. A [extensão do JDK](https://docs.oracle.com/en/java/javase/17/docs/api/jdk.management/com/sun/management/ThreadMXBean.html) registra bytes alocados cumulativos nessas threads quando suportada. A unidade de um aviso é um avanço publicado. `entregas` conta as ampliações de janela vistas pelo consumidor. `leituras_sessao` conta chamadas que usaram o prefixo.

`bytes_vetores` soma solicitações de vetores para respostas. `teto_vetores` calcula o limite de carga útil da fila observado ao enfileirar, reservando 4 MiB por pedido e mais um bloco se o leitor retém um vetor já retirado da fila. O prefixo em uso pertence ao próprio pedido e conta só uma vez. O teto teórico é de oito pedidos mais um bloco, 36 MiB. Essa conta não representa pico do heap, PSS, objetos auxiliares ou memória do decodificador. A alocação cumulativa também depende de quantos pedidos especulativos chegaram à etapa de baixar o corpo antes de cancelar.

O objetivo é buscar ganho de reserva sem acréscimo de CPU, memória ou tráfego. Para orientar revisão, uma elevação mediana de pelo menos 5% na CPU somada em uma condição e aumento de CPU em pelo menos três dos quatro pares merecem investigação específica. Variações menores ou sinais mistos não demonstram equivalência. A medição usa a JVM do JDK 17 e substitutos mínimos para as interfaces Android exigidas pelo extrator. A estimativa em TV exigiria medir CPU, memória, energia, tempo até o quadro apresentado e pausas em reprodução real.

L acrescenta a verificação de identidade nas respostas da sessão e a liberação gradual na primeira faixa de 4 MiB. A comparação com N mede essas duas alterações em conjunto. O custo de validar cabeçalhos e ETags pode persistir nos blocos seguintes. Os controles de interrupção fazem a limpeza da sessão antes de iniciar a próxima. Não exercitam uma reabertura durante o encerramento de um trabalhador antigo, o cancelamento de uma conexão externa com TLS ou a concorrência com miniaturas e legendas.

Um próximo ensaio restrito à bancada pode distinguir esses custos com um terceiro braço que verifica os mesmos cabeçalhos e a mesma identidade de L, mas continua aguardando o bloco inteiro. A comparação desse braço com N mede o trabalho de verificação. A comparação com L isola a mudança de entrega e seus efeitos sobre o momento dos pedidos. Convém manter a ordem balanceada dos três braços, separar mídia de alta taxa e medir também o caso sem validador forte, em que o serviço parcial não deve entrar.

## Conferência e reprodução

Com Python 3 e biblioteca padrão, nesta pasta, confira as cinco capturas, a identidade de pacotes com a coleta anterior e as quatro tabelas. A pasta de saída precisa ser nova.

```bash
python3 -S -B resumo_l.py --referencia ../partes --saida /caminho/novo
diff -rq tabelas /caminho/novo
```

Na raiz da cópia do projeto, [prepare](preparar.sh) apenas a bancada. Para compilar e gerar as mídias, use um host de testes com os [pré-requisitos do ensaio anterior](../partes/README.md) em cache.

```bash
umask 077
pasta=$(mktemp -d)
bash tools/play-lab/promocao-android/matroska/bloco/primeiro/preparar.sh "$pasta/lab"
cd "$pasta/lab"
bash executar.sh preparar
bash executar.sh gerar_alta
bash executar.sh perfis.csv
bash executar.sh defesas.csv
bash executar.sh controles.csv
bash executar.sh alta.csv
bash executar.sh regular.csv
python3 -S -B resumo_l.py --saida tabelas
```

Cada captura contém a CPU e o custo ao fechar a sessão repetidos nos dez marcos. Somar apenas uma observação por sessão. A [análise](resumo_l.py) oferece [sessões](tabelas/sessoes.csv), [pares](tabelas/pares.csv), [medianas por braço](tabelas/resumo.csv) e [efeitos pareados](tabelas/efeitos.csv). `ganho` é o tempo N menos L. `delta` é o custo L menos N. Para obter porcentagens por par, divida `delta_ppm` por 10.000. As medianas das diferenças e as diferenças entre medianas podem divergir.
