# Primeiro bloco de um MKV com banda compartilhada

Experimento de abertura a frio no leitor progressivo Android. O objetivo é medir se encurtar o primeiro pedido do pool entrega mais cedo uma sequência de amostras utilizáveis ou apenas desloca a espera para o complemento. O ensaio opera em cópias temporárias do código, fora do aplicativo, sem preparo de vídeo, cache ou alteração do Media3.

**Vale testar outra política de agendamento. Manter B no laboratório.** A divisão antecipou 1 s de áudio e vídeo nos 16 pares normais. A maior parte dessa vantagem desapareceu quando o leitor bloqueou à espera do complemento. A primeira amostra continuou exigindo três GETs nas duas versões porque ela chega antes do primeiro bloco do pool. Não há evidência aqui para antecipar o início de reprodução com somente 1 s de reserva.

## Resultado de 30 de dezembro de 2026

A [captura](bloco.csv) contém 56 sessões e 216 marcos. Quarenta sessões completaram os 5 s de conteúdo. As outras 16 são rejeições e cancelamentos intencionais. A primeira amostra exigiu 96.178 bytes no extrator em todas as tentativas. A mídia e os hashes se conservaram em todos os marcos.

| Capacidade · atraso | 1ª amostra N → B | 1 s N → B | 1,5 s N → B | 2,5 s N → B | 5 s N → B |
| --- | ---: | ---: | ---: | ---: | ---: |
| 2 MiB/s · 25 ms | 188 → 175 | 8.237 → 1.705 | 8.237 → 7.045 | 8.238 → 7.046 | 8.274 → 8.036 |
| 2 MiB/s · 350 ms | 1.154 → 1.149 | 9.410 → 2.447 | 9.411 → 8.232 | 9.416 → 8.232 | 9.432 → 9.108 |
| 8 MiB/s · 25 ms | 130 → 129 | 2.151 → 493 | 2.151 → 1.871 | 2.152 → 1.872 | 2.162 → 2.109 |
| 8 MiB/s · 350 ms | 1.095 → 1.100 | 3.404 → 1.656 | 3.405 → 3.033 | 3.405 → 3.033 | 3.414 → 3.222 |

Tempos em ms, medianas por lado. Cada coluna marca o tempo decorrido desde a abertura até haver continuidade nas duas trilhas. Na tabela a seguir, o ganho é a mediana das diferenças N menos B dos [pares vizinhos](pares.csv). A mediana da diferença pode divergir da diferença entre as medianas.

| Capacidade · atraso | Ganho na 1ª | A 1 s | A 1,5 s | A 2,5 s | A 5 s | Ao fechar |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 2 MiB/s · 25 ms | 14,71 | 6.519,36 | 1.197,26 | 1.196,78 | 236,87 | 240,73 |
| 2 MiB/s · 350 ms | 4,65 | 6.961,82 | 1.183,52 | 1.187,42 | 320,18 | 301,45 |
| 8 MiB/s · 25 ms | 0,85 | 1.657,45 | 280,25 | 280,46 | 45,00 | 41,32 |
| 8 MiB/s · 350 ms | −5,10 | 1.757,01 | 370,26 | 370,13 | 184,03 | 185,03 |

### Onde a espera reapareceu

O extrator recebeu 1.528.782 bytes para completar 1 s nas duas trilhas. A combinação de sonda e primeiro bloco curto cobre esse trecho por pouco. Para chegar a 1,5 s o extrator precisou de 2.252.728 bytes. O pedido de 3,5 MiB precisa terminar inteiro antes de o consumidor ter acesso a qualquer parte dele. Em 2 MiB/s a espera no complemento foi superior a 5 s. Em 8 MiB/s superou 1,3 s. Um player que começasse com apenas 1 s poderia esgotar a reserva mesmo no cenário mais rápido.

| Capacidade · atraso | Contato 1º futuro N → B | Espera 1º futuro N → B | Espera complemento B | Espera bloco seguinte N → B |
| --- | ---: | ---: | ---: | ---: |
| 2 MiB/s · 25 ms | 1.869 → 1.696 | 6.367 → <1 | 5.340 | 34 → 985 |
| 2 MiB/s · 350 ms | 2.245 → 2.218 | 7.174 → 221 | 5.798 | 14 → 881 |
| 8 MiB/s · 25 ms | 523 → 493 | 1.629 → <1 | 1.377 | 1 → 238 |
| 8 MiB/s · 350 ms | 1.268 → 1.274 | 2.137 → 380 | 1.381 | <1 → 192 |

O contato mede o instante desde a abertura. As esperas são durações em milissegundos dentro de `get`. Nos 16 pares normais o ganho até 5 s ficou entre 30,94 e 327,77 ms. O cenário de 8 MiB/s com atraso de 25 ms teve apenas 45 ms de ganho mediano nesse marco. Há quatro pares por configuração e uma única mídia. A posição em que cada marco cruza o limite do bloco varia com o bitrate e com o entrelaçamento de áudio e vídeo.

### Tráfego, integridade e controles

A origem escreveu em mediana 115.640 bytes antes da primeira amostra em ambos os lados dos quatro perfis normais. Até 5 s havia 7.259.522 bytes consumidos no extrator. O tráfego acima disso inclui as faixas em antecipação. Diferenças abaixo são medianas por par de B menos N. A mediana de uma contagem pode cair entre inteiros.

| Capacidade · atraso | Δ bytes a 1 s | Δ bytes a 1,5 s | Δ bytes a 2,5 s | Δ bytes a 5 s | Δ bytes ao fim | Δ GETs a 5 s e fim |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 2 MiB/s · 25 ms | −13.656.064 | −2.473.984 | −2.473.984 | −466.944 | −499.712 | −0,5 · 0 |
| 2 MiB/s · 350 ms | −14.622.720 | −2.457.600 | −2.449.408 | −647.168 | −581.632 | −1 · 0 |
| 8 MiB/s · 25 ms | −13.910.016 | −2.383.872 | −2.383.872 | −401.408 | −360.448 | 0 · 0,5 |
| 8 MiB/s · 350 ms | −14.712.832 | −3.063.808 | −3.063.808 | −1.589.248 | −1.556.480 | −0,5 · 0 |

A divisão exige um GET a mais para cobrir os mesmos 4 MiB. A contagem também inclui pedidos especulativos que chegam em momentos diferentes. Por isso esse acréscimo lógico não equivale sempre a mais um GET observado no fechamento da sessão curta. A taxa de escrita após retornar do índice até os 5 s variou de 1,97 a 1,99 MiB/s no link de 2 e de 7,03 a 7,92 MiB/s no de 8. Ainda é preciso investigar limites por conexão e políticas de requisições da origem.

| Marco | Pacotes AVC | Pacotes AAC | Cobertura de vídeo · áudio | Bytes no extrator |
| --- | ---: | ---: | ---: | ---: |
| 1ª amostra | 1 | 0 | 42 · 0 ms | 96.178 |
| 1 s | 26 | 48 | 1.042 · 1.003 ms | 1.528.782 |
| 1,5 s | 38 | 72 | 1.542 · 1.515 ms | 2.252.728 |
| 2,5 s | 62 | 119 | 2.542 · 2.517 ms | 3.658.763 |
| 5 s | 122 | 236 | 5.042 · 5.013 ms | 7.259.522 |

Todas as oito sondas curtas avançaram a partir da última posição realmente servida. Os oito primeiros blocos curtos foram rejeitados após três tentativas. Houve oito cancelamentos na matriz e mais oito [interrupções com resultado ainda pendente](cancelamento.csv). Nesse lote separado, o maior tempo observado de fechamento da fonte foi 1,544 ms em N e 0,510 ms em B. Esses limites observados não garantem cancelamento equivalente com TLS ou pilha de transporte diferente. Todas as sessões devolveram as quatro vagas, com eventos de início e fim equilibrados.

| Arquivo | SHA-256 |
| --- | --- |
| `bloco.csv` | `73e311abebcc8d1a7ec5660959c73917e97b042bffab3511d6af80535fa5c0fc` |
| `pares.csv` | `75e86ad57eedd34b5eb055ce77ebcb01bf766288b93da42ea2e1090e1a1e558e` |
| `cancelamento.csv` | `7bb2769f3f79c46d1298cea758b09f9bf4967325e8d9557ac56d358448b3be47` |

## Uma única mudança

A [instrumentação](instrumentar.py) verifica o SHA-256 do leitor de reprodução na revisão R, `8bd42225dbc4e53d01d1d0a74184fb55a8c34c50`. Os dois lados passam pelos mesmos relógios e pelo mesmo `OrigemPlayer`. A sonda de 1 MiB, o disparo ao atingir 128 KiB, o orçamento de quatro conexões e os critérios da janela progressiva permanecem iguais.

- **N** mantém o primeiro bloco do pool de 4 MiB.
- **B** divide apenas esse intervalo em 512 KiB e 3,5 MiB. O terceiro pedido volta ao mesmo byte absoluto do segundo pedido de N. Nenhum byte é omitido ou repetido nessa divisão. Uma faixa curta na sonda, uma leitura com comprimento limitado ou uma janela sem espaço para os 4 MiB não entram na variante.

O leitor pede a próxima faixa assim que abre espaço na fila. Em B, entregar os 512 KiB ocupa menos tempo, mas o complemento usa uma vaga e um GET. A contagem total inclui também a antecipação de faixas que podem acabar canceladas. O ensaio captura o instante e a duração de cada chamada a `Future.get`, além da posição e de o resultado já estar disponível ao entrar.

## Prova dos marcos de mídia

A mídia é o [MKV físico sintético](../remux/README.md) de 48 s com Cues no fim. Na preparação, o `ffprobe` confere os pacotes, as configurações de AVC e AAC, os 48 Clusters e os pontos do índice em relação à fonte. O [extrator](ExtracaoBloco.java) usa `MatroskaExtractor` do Media3 1.8.0 com reconhecimento de formato e busca real até Cues e de volta ao cursor inicial. Ele também valida o mapa, o AVC 3840 × 2160 e o AAC estéreo a 48 kHz. Cada abertura usa o [pedido progressivo](../pedido-real/README.md) com flags 6 e `Icy-MetaData: 1` na interface da fonte.

A [referência independente](referencia.py) ordena por apresentação os PTS de cada trilha, mas só avança a cobertura até o primeiro timestamp ainda ausente. Durante a leitura, cada amostra precisa bater com o PTS do respectivo pacote na ordem de demux. Quadros B só completam o intervalo quando todos os tempos anteriores já chegaram. As referências com PTS posterior que já foram recebidas para decodificá-los permanecem na contagem. Os marcos positivos exigem áudio e vídeo contíguos. O marco de 1 s foi incluído para revelar o que chega antes do complemento de 3,5 MiB.

Na verificação inicial, o primeiro AAC tinha PTS de −21 ms segundo o `ffprobe` e 0 ms no Media3. A trilha declara `CodecDelay` de 21.333.333 ns, equivalente a 1.024 amostras a 48 kHz. A referência lê o atraso e os tempos físicos de `SimpleBlock` diretamente do arquivo e exige que a diferença entre as duas bases de tempo seja o atraso arredondado à unidade do contêiner. O extrator é conferido contra os tempos físicos. A cobertura de áudio usa os tempos já compensados para não contar os 21 ms iniciais como áudio disponível ao usuário. O SHA-256 da sequência binária de referência é `150a0e5245bf02ea804bce81f5ee5b68c06af264cc2e6d5e35a22235ac622c9c`.

O relógio começa antes de `DataSource.open`. O alvo zero é a primeira amostra de vídeo comprimida em `sampleMetadata`. Os demais alvos são a disponibilidade de 1, 1,5, 2,5 e 5 s no extrator. Os SHA-256 individuais e cumulativos são calculados depois dos marcos e conferidos entre tentativas. Os tempos excluem a escolha e resolução de fonte, o carregador completo do ExoPlayer, a decodificação, a reserva efetiva do player e a imagem na tela.

## Um teto para todos os GETs

O [servidor HTTP local](ServidorBloco.kt) aguarda o atraso configurado antes dos cabeçalhos de cada GET. Todas as respostas, inclusive as canceladas, disputam um único relógio de saída. Cada conexão reserva um pacote de até 16 KiB por vez. O intervalo reservado começa no maior valor entre o horário atual e o término da reserva anterior. A duração é o tamanho do pacote dividido pela capacidade total, arredondada para cima em nanossegundos. A escrita só pode ocorrer após esse intervalo. O servidor não acumula crédito ocioso. A captura confere o teto por tempo decorrido e os bytes de slots que podem ter sido perdidos por cancelamento.

O limite vale para os corpos HTTP. Uma reserva pode não resultar em bytes escritos se o cliente desconectar. As taxas de 2 e 8 MiB/s equivalem a 16,78 e 67,11 Mbit/s, frente aos cerca de 11,38 Mbit/s médios do arquivo. Os atrasos de 25 e 350 ms modelam uma espera fixa por requisição. Não há simulação de DNS, TLS, perdas, controle de congestionamento ou CDN. O escalonamento da JVM e a granularidade de pacotes podem deixar o fluxo abaixo do teto. A capacidade não aumenta quando são abertas mais conexões.

## Desenho e controles

Cada caso roda em duas sequências consecutivas de quatro tentativas, NBBN e BNNB, com rotação dos casos no segundo bloco. A JVM passa antes por duas leituras de aquecimento fora da tabela. Cada tentativa usa sessão HTTP, leitor, fábrica e extrator novos. São quatro pares vizinhos por caso. A única mídia servida no loopback é a fonte sintética, sem URL de usuário ou credenciais.

| Perfil | Configurações | Verificação |
| --- | --- | --- |
| `normal` | 2 e 8 MiB/s, 25 e 350 ms | Cobertura contínua até 5 s |
| `sonda_curta` | 8 MiB/s, 25 ms | A origem responde 206 de 256 KiB à sonda, o pool parte do fim recebido e não divide o primeiro bloco |
| `bloco_curto` | 8 MiB/s, 25 ms | A primeira faixa do pool vem um byte curta nas três tentativas, o leitor deve rejeitar o intervalo |
| `cancelar` | 8 MiB/s, 25 ms | Interrupção no contato com o primeiro `Future.get`, fechamento das transferências e recuperação das vagas |

## Como reproduzir

Para validar o [CSV](bloco.csv) já capturado, use a biblioteca padrão do Python no diretório `bloco/`.

```bash
python3 -B analise.py bloco.csv
python3 -B cancelar.py cancelamento.csv
```

Para repetir a captura, na raiz do projeto prepare uma pasta privada nova. No host de ensaio use os [pré-requisitos da bancada](../README.md) com JDK 17, SDK Android 35, cache de dependências, Python 3 e FFmpeg com `cues_to_front`. Opcionalmente passe o diretório com os três MKVs físicos do ensaio de remux como segundo argumento de `executar.sh --verificar`. Sem esse diretório a geração é local.

```bash
umask 077
pasta=$(mktemp -d)
bash tools/play-lab/promocao-android/matroska/bloco/preparar.sh "$pasta/lab"
cd "$pasta/lab"
bash executar.sh --verificar
bash executar.sh bloco.csv
python3 -B analise.py bloco.csv pares.csv
bash cancelar.sh cancelamento.csv
python3 -B cancelar.py cancelamento.csv
```

O comando de verificação compila a bancada uma vez e executa a série curta fora do CSV. Ao alterar os fontes, prepare um diretório novo. Os arquivos de captura são criados em modo exclusivo.

O [lote separado de interrupção](cancelar.py) usa 350 ms por GET para conferir o encerramento enquanto o primeiro resultado ainda está pendente. Em uma origem de 25 ms, o primeiro bloco curto de B pode já ter terminado quando o leitor toca o futuro. A validação separada exige que o futuro estivesse pendente, que nenhum byte do pool fosse entregue após a interrupção e que as quatro vagas fossem devolvidas.

## Campos de leitura

- `alvo_us`, `video_us` e `audio_us` medem a cobertura de apresentação em microssegundos. `pts_video_us` é o PTS do último vídeo recebido em ordem de decode, que pode ser anterior à fronteira contínua.
- `instante_ns` e `primeira_ns` são relativos à abertura. `bytes` é a quantidade entregue ao extrator. `escritos` e `gets` incluem o que a origem já escreveu e recebeu até o marco, inclusive antecipação e o pedido descartado do cabeçalho.
- `fim_sonda` é exclusivo. Em `faixas`, cada item traz início, fim pedido, fim respondido, chegada do GET em ns, última escrita em ns e bytes escritos, nessa ordem. Ambos os fins de faixa são inclusivos. Os itens são separados por sublinhado e seus números, por hífen.
- `esperas` registra posição, início em ns, duração em ns e indicador de resultado pronto, no mesmo formato. `contatos` conta as esperas iniciadas até o marco.
- `inicio_close_ns` e `fechado_ns` delimitam o fechamento da fonte. `ultimo_pacote_ns` marca a última escrita concluída na origem. `encerrado_ns` inclui a espera para terminar as tarefas HTTP. `gets_fim` e `escritos_fim` incluem esse período.
- `inicio_link_ns`, `fim_link_ns` e `reservados` registram o intervalo de serviço agregado e os bytes com tempo reservado. `inicio_retorno_ns` e `escritos_retorno` isolam as escritas a partir da reabertura de reprodução.
- Na [tabela pareada](pares.csv) o ganho de tempo é N menos B e as diferenças de custo são B menos N. Os campos de fechamento por sessão se repetem nos marcos. Nos controles interrompidos e rejeitados permanece registrado o primeiro quadro comprimido que já havia chegado antes da falha.
