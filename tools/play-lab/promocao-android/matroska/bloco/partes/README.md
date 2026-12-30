# Entrega parcial dos blocos HTTP de 4 MiB

Experimento Android em JVM com o leitor progressivo de `4dfdf63fb9905c58faaaee0507b4934dda975091`. Os dois braços começam no primeiro GET da reprodução. Nenhum deles busca conteúdo na ficha. O relógio vai da abertura pelo extrator até a chegada das amostras de áudio e vídeo. O ensaio não mede o clique, a seleção, o decodificador, a apresentação na tela ou o consumo de energia da TV.

## Resultado

**A variante merece uma avaliação controlada em aparelho.** Nos 32 pares, o extrator formou 2,5 s de cobertura mais cedo usando prefixos já recebidos dos mesmos blocos HTTP de 4 MiB. O ganho mediano pareado foi de 882 ms nessa combinação de arquivos e redes. Para a primeira amostra de vídeo, a diferença mediana foi de apenas 3 ms, com ganhos em 20 pares e perdas em 12. O efeito principal ocorre ao formar a reserva de áudio e vídeo.

O ganho caiu para 10 ms na mediana aos 5 s e 56 ms aos 16 s. Em sete pares o marco de 16 s chegou depois. As 64 sessões completaram os 640 marcos com a mesma sequência de bytes, amostras e PTS dentro de cada mídia. Também se confirmaram os hashes de pacotes e de ordem da [série anterior](../tamanhos/perfis.csv). O hash de cada contêiner físico mudou com o novo remux. O pico permaneceu em quatro vagas por sessão.

**Manter fora do produto por enquanto.** Uma prova em Android precisaria medir do clique ao primeiro quadro apresentado, pausas posteriores, carga de CPU e energia. Também seria necessário conhecer a presença real de ETags fortes e testar fluxos de recuperação. Reduzir o critério de partida para 1,5 s sem respeitar as proteções do player geraria um risco concreto nas redes mais lentas da bancada.

### Taxa regular de 11,38 Mb/s

Nas [48 sessões](regular.csv), a primeira amostra exigiu três GETs e 96.178 bytes no extrator. A cobertura de 2,5 s exigiu 3.658.763 bytes, chegando a aproximadamente 62% do primeiro bloco do pool. Aos 16 s, foram 22.977.735 bytes, 386 amostras de vídeo e 751 de áudio. Cada par exigiu as mesmas nove faixas HTTP para chegar a esse ponto.

As medianas abaixo estão em milissegundos na ordem **N / C**. A rede indica teto agregado em MiB/s, atraso por GET em ms e teto por conexão em MiB/s.

| Rede | 1,5 s | 2,5 s | 5 s | 16 s | Início ideal até 16 s |
| --- | ---: | ---: | ---: | ---: | ---: |
| 2 / 25 / livre | 8.181 / 2.508 | 8.182 / 5.187 | 8.209 / 8.212 | 16.222 / 16.187 | 7.497 / 4.648 |
| 2 / 350 / livre | 9.387 / 3.697 | 9.388 / 6.400 | 9.403 / 9.401 | 17.596 / 17.633 | 8.704 / 5.837 |
| 8 / 25 / livre | 2.148 / 719 | 2.149 / 1.394 | 2.158 / 2.141 | 4.154 / 4.114 | 1.465 / 129 |
| 8 / 350 / livre | 3.408 / 1.967 | 3.409 / 2.631 | 3.410 / 3.376 | 5.717 / 5.654 | 2.725 / 1.113 |
| 8 / 25 / 2 | 2.850 / 994 | 2.850 / 1.872 | 2.856 / 2.861 | 5.521 / 5.481 | 2.166 / 259 |
| 8 / 350 / 2 | 4.134 / 2.278 | 4.135 / 3.154 | 4.146 / 4.140 | 7.118 / 7.113 | 3.451 / 1.225 |

Em 24 de 24 pares, a reserva de 2,5 s ficou pronta entre 727 e 3.046 ms antes em C. A mediana pareada foi de 974 ms. A partida nesse marco cobriria os 16 s em todas as sessões dos dois braços. Os ganhos medianos caíram para 9 ms aos 5 s e 37 ms aos 16 s. Em seis pares o marco final atrasou, no máximo 61 ms.

A partida assim que houvesse 1,5 s de cobertura deixaria déficit entre 2.100 e 2.174 ms nas oito sessões C a 2 MiB/s. Nenhuma dessas oito passou na triagem otimista de tempo do player. Em oito sessões C a 8 MiB/s e 25 ms, a mesma cobertura se formou em 659 a 953 ms desde o primeiro byte, sem déficit previsto. Nenhuma sessão N entrou nessa janela.

Aos 2,5 s, o servidor tinha recebido dois pedidos a menos e escrito 5,99 MiB a menos na mediana pareada. Ao encerrar, a diferença caiu para um pedido e 0,11 MiB a menos. O total, incluindo antecipação, variou de 13 a 14 GETs em N e de 11 a 14 em C. Em quatro pares C fez um pedido a mais, todos no link de 2 MiB/s. O pior aumento de tráfego na mídia regular foi de 96 KiB. O pico em um segundo chegou a sete GETs em ambos os braços. C fez de 4.120 a 6.829 entregas parciais por sessão.

### Alta taxa de 49,19 Mb/s

Nas [16 sessões](alta.csv), a primeira amostra exigiu 236.554 bytes e seis GETs. O primeiro pacote de vídeo supera o limiar de antecipação de 128 KiB. Aos 16 s, o extrator recebeu 97.912.715 bytes, 386 amostras de vídeo e 751 de áudio. Os 27 GETs necessários foram idênticos em cada par. Com os pedidos antecipados, o total ficou em 30 ou 31, sem aumento em nenhum dos oito pares.

Cada célula mostra as medianas por braço **N / C**, em milissegundos. O teto agregado foi de 8 MiB/s com 350 ms de atraso por GET.

| Teto por conexão | 1,5 s | 2,5 s | 5 s | 16 s | Início ideal até 16 s | Déficit ao iniciar em 2,5 s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Livre | 3.403 / 3.405 | 3.492 / 3.421 | 5.730 / 5.717 | 14.994 / 14.821 | 3.265 / 2.488 | 0 / 0 |
| 2 MiB/s | 4.191 / 4.171 | 4.724 / 4.185 | 7.197 / 7.167 | 19.690 / 19.145 | 5.285 / 4.534 | 562 / 362 |

O marco de 2,5 s chegou antes nos oito pares. Sem teto individual, as medianas das diferenças por par foram 72 ms aos 2,5 s, 16 ms aos 5 s e 195 ms aos 16 s. Em um par o marco de 16 s atrasou 203 ms. Até o fechamento, o volume enviado aumentou 0,27 MiB na mediana pareada, chegando a 0,58 MiB a mais em um par. O mínimo teórico de partida melhorou 783 ms. Ao exigir 2,5 s de reserva, o ganho de partida sustentável limitou-se a 72 ms.

Com teto individual, os ganhos pareados medianos foram 543 ms aos 2,5 s, 21 ms aos 5 s e 541 ms aos 16 s. O mínimo de partida sustentável com 2,5 s de reserva melhorou 751 ms e os bytes enviados caíram 1,48 MiB na mediana pareada. **Ainda faltaram de 243 a 428 ms em C para sustentar a reprodução até 16 s partindo assim que se formassem 2,5 s de reserva.** As quatro sessões de N também tiveram déficit, entre 527 e 586 ms. Ambas as variantes cobriram os 16 s em todas as sessões se a reprodução começasse só no marco de 5 s.

A espera individual máxima por sessão caiu de 2.242 para 285 ms na mediana sem teto e de 2.497 para 16 ms com teto. Com este último, a soma das esperas só passou de 17,90 para 17,37 s. C teve entre 7.402 e 8.377 entregas parciais por sessão de alta taxa. Antecipar a entrega do que já chegou distribui a espera entre mais chamadas. O custo de sincronização e o aumento das chamadas pequenas no aparelho continuam sem medição.

### Controles

Os [60 controles de leitura direta](defesas.csv) passaram nos dois sentidos da sequência. Houve dez leituras válidas, 44 rejeições esperadas e seis cancelamentos. A leitura completa conferiu byte a byte os 68.301.250 bytes da mídia regular, inclusive o EOF e a reabertura na posição final sem novo pedido. O servidor da segunda origem recebeu zero conexões. Os casos de truncamento e troca de versão após a entrega do prefixo pararam em 1.114.112 bytes, exatamente a sonda mais 65.536 bytes válidos. O bloco truncado foi solicitado uma única vez. Quando a primeira resposta do bloco falhou sem corpo, o leitor repetiu uma vez e só aceitou a segunda versão se a ETag fosse idêntica.

Nos seis cancelamentos sincronizados, o leitor retornou em até 0,429 ms e a sequência de fechamentos terminou em até 0,892 ms. Todas as vagas foram devolvidas e verificou-se o término dos executores. O servidor aguardava explicitamente a interrupção e liberou o corpo assim que o consumidor parou. Esses valores não estimam o prazo de desconexão de um socket remoto em Android.

Os [12 controles no extrator](controles.csv) confirmaram quatro sequências completas com sonda reduzida a 256 KiB, quatro recusas de bloco curto e quatro cancelamentos. Com sonda curta, o marco de 2,5 s chegou 382 e 369 ms antes em C. A diferença até 16 s ficou abaixo de 2 ms nos dois pares. As quatro respostas de bloco curto esgotaram as três tentativas sem expor prefixos. O servidor ainda escreveu entre 9.339.832 e 9.487.288 bytes por sessão nessas falhas, devido aos demais pedidos já em curso. Nas quatro interrupções do extrator, o fechamento do leitor levou no máximo 0,285 ms e a drenagem do servidor chegou a 384 ms adicionais. O extrator consumiu 1.050.296 bytes em cada uma das oito sessões interrompidas ou rejeitadas.

## O que muda entre os braços

O controle **N** mantém o comportamento do leitor atual. A sonda de 1 MiB flui para o extrator. Depois dela, cada `Future<ByteArray>` de 4 MiB precisa terminar antes de qualquer byte daquele bloco chegar ao extrator. A variante **C** testa a entrega do prefixo já escrito nesse mesmo vetor. [A instrumentação](instrumentar.py) opera apenas na cópia de bancada. A fila, as posições, o tamanho dos pedidos, o limiar de 128 KiB e as quatro vagas do orçamento HTTP são os mesmos. O número de pedidos especulativos ao encerrar pode variar porque o leitor chega ao último marco em outra fase do bloco. O verificador exige faixas idênticas para todos os dados necessários até 16 s.

O produtor do [protótipo](Partes.kt) escreve em intervalos crescentes e anuncia o limite já preenchido sob um monitor. O consumidor usa o mesmo monitor para copiar apenas bytes preenchidos. A entrega parcial dispensa um segundo armazenamento de 4 MiB por bloco. O pedido continua na fila até a confirmação do `Future` e sua última posição só pode ser entregue após essa confirmação. O prazo de 60 s é compartilhado pelas chamadas que aguardam o mesmo bloco. O encerramento sinaliza consumidores e cancela os `Future` pendentes. A sincronização adicional e o volume de chamadas pequenas têm um custo que precisa ser medido em hardware real.

O contrato de [DataReader no Media3 1.8.0](https://raw.githubusercontent.com/androidx/media/1.8.0/libraries/common/src/main/java/androidx/media3/common/DataReader.java) permite uma leitura parcial. Para pedidos positivos, o consumidor aguarda ao menos um byte, fim de entrada ou falha. A [interface DataSource](https://raw.githubusercontent.com/androidx/media/1.8.0/libraries/datasource/src/main/java/androidx/media3/datasource/DataSource.java) prevê fechamento inclusive após erro na abertura.

## Integridade e falhas

A participação é conservadora. A primeira abertura precisa ser um GET direto do início com comprimento desconhecido no `DataSpec`, flags 6 e apenas `Icy-MetaData: 1` no mapa desse pedido. A fábrica do ensaio não injeta outros cabeçalhos. A resposta inicial precisa ser um 206 válido com extensão e total conhecidos, uma única faixa, um único comprimento coerente e ETag forte. São recusadas representações codificadas, multipart, ICY intercalado ou enquadramento por `Transfer-Encoding`. Só blocos completos de 4 MiB na fila progressiva podem publicar um prefixo.

A sessão guarda resumos da URL exata e da ETag, além do tamanho. Uma vez fixada, a identidade é exigida nas novas respostas inclusive na ida ao índice e na volta do extrator. Trocar de pedido, alterar ou perder o validador ou redirecionar para outra origem invalida a sessão. O código recusa o redirecionamento antes de seguir o novo endereço. Uma origem sem identidade inicial elegível conserva o caminho N durante a sessão. Esse recuo preserva as limitações de N com arquivos que mudam sem mudar de tamanho.

A [RFC 9110, seção 15.3.7.3](https://www.rfc-editor.org/rfc/rfc9110.html#section-15.3.7.3) exige um validador forte comum para combinar trechos de uma representação. A prova depende de o servidor respeitar essa identidade. Uma origem que troque o conteúdo e repita indevidamente uma ETag forte não é detectável por esses cabeçalhos. Os hashes das amostras são controles da bancada sobre arquivos conhecidos.

Antes de publicar qualquer byte, uma falha de conexão pode repetir a tentativa conforme a política anterior com nova validação. Depois de uma publicação, truncamento encerra aquele pedido com erro. Essa decisão vale até se o produtor tiver anunciado o prefixo internamente e o consumidor ainda não tiver usado nenhum byte do bloco. Nesse caso há uma possível perda de recuperação automática. Uma aplicação real precisaria avaliar a propagação do erro ao Loader e a compatibilidade com cache, promoção de ficha, mudanças de rede e origens assinadas.

## Protocolo

O [preparo](preparar.sh) reaproveita [tamanhos](../tamanhos/README.md) e confere a revisão K. Os relógios e o seletor N/C estão na cópia de bancada. O `MatroskaExtractor`, o `DefaultExtractorInput` e o `DataSpec` são da versão 1.8.0 do Media3. A classe de carga e as APIs Android exigidas pela JVM usam substitutos locais. A leitura é contínua, sem pausas do alocador ou do player. Cada sessão abre o arquivo, atende ao salto do extrator para Cues e retorna ao cursor informado por ele. O servidor usa HTTP em loopback, porta efêmera e um relógio agregado para todos os corpos. Cada requisição sofre o atraso indicado antes dos cabeçalhos. O perfil limitado também impõe a cada resposta um teto de um quarto da taxa total.

Os [dois arquivos físicos](perfis.csv) são sintéticos, H.264 3840 × 2160 a 24 quadros por segundo com AAC estéreo silencioso e Cues no fim. O [roteiro](execucao.py) alterna N-C-C-N e C-N-N-C, invertendo também a sequência de redes. Cada uma das oito condições produz quatro pares adjacentes, dois em cada sentido. Há aquecimento de ambos os braços fora da coleta. As medianas são descritivas. Quatro pares por condição não permitem estimar percentis de cauda de uma população de redes ou aparelhos.

Cada sessão fornece dez marcos. O primeiro é a primeira amostra de vídeo. Os demais exigem cobertura mínima contínua das duas trilhas por PTS, considerando a ordem de decodificação. O início ideal até 16 s é o máximo, em todas as amostras recebidas, do tempo de chegada menos a cobertura disponível **antes** dessa amostra. O déficit para uma partida no marco de 2,5 s é a parte positiva da diferença entre o início ideal e o instante desse marco. O início sustentável de 2,5 s é o maior desses dois tempos. Trata-se de um limite retrospectivo para consumo a 1× segundo o traço observado.

Os marcos de 1,5, 2,5 e 5 s são registrados separadamente. `abaixo_1001_ms` sinaliza somente sessões que levaram menos de 1.001 ms para formar 1,5 s de cobertura desde o primeiro byte entregue ao extrator. Essa triagem otimista não simula as demais condições de `PartidaPlayer`. As quatro vagas são de uma origem comum do ensaio. O limite de três vagas de certas origens e a disputa com miniaturas e legendas ficaram fora da medição.

## Registros e testes

- [Mídia regular](regular.csv) e [mídia de alta taxa](alta.csv) guardam as marcações por sessão. `faixas` contém início e fim solicitados, fim servido, tempo do pedido, tempo da última escrita, bytes escritos e início do corpo. `esperas` contém posição, início da espera, duração do primeiro contato, indicador de resultado já pronto, duração acumulada, maior espera, leituras parciais e bytes parciais por bloco. Os dois campos ficam na primeira linha da sessão.
- A espera acumulada de C inclui a cópia do prefixo e a notificação de bytes ao observador. A primeira espera mede quando o leitor deixou de aguardar a primeira parte do bloco. Os tempos até os marcos e o déficit são os critérios principais.
- `escritos` conta bytes enviados pela aplicação servidora até aquele marco. `escritos_fim` inclui a drenagem após o fechamento. `bytes_eventos` conta bytes aceitos pelo extrator em toda a sessão. Os contadores não medem tráfego TCP, cabeçalhos, retransmissões ou energia.
- [Controles com o extrator](controles.csv) usam uma sonda válida encurtada para 256 KiB, um bloco do pool cujo fim é um byte menor e uma interrupção durante a primeira espera. [Defesas](Defesas.kt) fazem leituras adicionais de tamanhos diversos com sentinelas ao redor do destino, conferência direta com o arquivo físico, leitura zero, EOF, tentativas antes do prefixo, truncamento posterior, troca de versão e pedido, respostas inválidas, encerramento concorrente e `close` repetido. Os [registros](defesas.csv) incluem eventos, duração de cancelamento, término dos executores e vagas devolvidas.
- A [validação das capturas](medicoes.py) e as [comparações por par](resumo.py) não exigem ganho. Nas tabelas derivadas, `ganho` é o tempo N menos C. `delta` é o custo C menos N. Os sufixos de marco indicam milissegundos. Os relógios nas tabelas estão em nanossegundos, os volumes em bytes e os campos de PTS e cobertura em microssegundos.

As tabelas derivadas registram as [64 sessões](tabelas/sessoes.csv), os [32 pares](tabelas/pares.csv), as [medianas por braço](tabelas/resumo.csv) e as [medianas das diferenças pareadas](tabelas/efeitos.csv). Subtrair as medianas por braço pode produzir valores diferentes da mediana das diferenças.

## Reprodução

Para conferir capturas existentes e comparar os hashes com a coleta anterior, use Python 3 com a biblioteca padrão nesta pasta. O argumento `--saida` é opcional e cria uma pasta nova com os arquivos `sessoes.csv`, `pares.csv`, `resumo.csv` e `efeitos.csv`.

```bash
python3 -S -B resumo.py --referencia ../tamanhos --saida /caminho/novo
```

Para repetir a experiência, execute o preparo abaixo a partir da raiz do repositório. O comando cria um diretório novo com somente os fontes e as ferramentas necessárias para a bancada.

```bash
umask 077
pasta=$(mktemp -d)
bash tools/play-lab/promocao-android/matroska/bloco/partes/preparar.sh "$pasta/lab"
```

Dentro do diretório gerado, em host de ensaio com JDK 17, SDK Android 35, dependências da bancada em cache, Python 3 e FFmpeg com libx264, use os comandos em sequência. A geração de mídia e a JVM são limitadas a um processador. O servidor atende somente o loopback. Os arquivos de mídia, classes e dependências não fazem parte da entrega.

```bash
bash executar.sh preparar
bash executar.sh gerar_alta
bash executar.sh perfis.csv
bash executar.sh defesas.csv
bash executar.sh controles.csv
bash executar.sh alta.csv
bash executar.sh regular.csv
python3 -S -B resumo.py --saida tabelas
```
