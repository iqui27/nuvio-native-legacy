# MKV a frio com a conexão inicial aberta durante a leitura de Cues

Experimento isolado, sem mudança no aplicativo. O marco inicial é a chamada que abre o arquivo após o clique simulado. O marco de vídeo é a chegada de uma amostra comprimida em `sampleMetadata`. A medição exclui a escolha da fonte, a resolução de URL, o decoder, a exibição na tela e os critérios de reserva do player.

**Não ativar S.** Manter a conexão inicial eliminou um GET quando o índice estava no fim. No cenário de 650 ms por pedido, a mediana do ganho por par foi de 659 ms na primeira amostra e 660 ms na 24ª. Porém a conexão retida pôde parar após a primeira amostra e falhou em quatro das quatro respostas truncadas que a reabertura normal contornou. O [controle de disponibilidade](disponivel/README.md) recuou em todas as tentativas. O [teste de drenagem limitada](drenagem/README.md) evitou as falhas com um custo adicional de memória e tráfego.

## Resultado em 30 de dezembro de 2026

O [CSV validado](salto.csv) tem 120 sessões e 464 marcos. A tabela traz as medianas em milissegundos para cada lado. O ganho por par é a mediana das quatro diferenças N menos S entre execuções vizinhas de cada bloco. Um valor positivo favorece S.

| Índice | Atraso por GET | 1ª N → S | 8ª N → S | 24ª N → S | Ganho por par na 1ª | GETs na 1ª N → S |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Final | 0 | 8,26 → 6,80 | 32,31 → 30,73 | 262,36 → 259,87 | 1,22 | 3 → 2 |
| Final | 200 | 631,15 → 415,68 | 655,53 → 416,67 | 1.089,85 → 873,85 | 213,49 | 3 → 2 |
| Final | 650 | 1.973,81 → 1.313,90 | 1.997,81 → 1.314,71 | 2.878,54 → 2.220,71 | 659,43 | 3 → 2 |
| Frontal | 0 | 6,91 → 6,76 | 30,75 → 31,31 | 259,52 → 259,92 | 0,23 | 1 → 1 |
| Frontal | 200 | 209,74 → 214,57 | 233,40 → 238,92 | 669,21 → 673,38 | −2,06 | 1 → 1 |
| Frontal | 650 | 661,73 → 666,15 | 686,25 → 690,26 | 1.572,31 → 1.575,38 | −4,66 | 1 → 1 |

Nos dois lados com índice final, o extrator pediu o offset 68.300.298, leu os 952 bytes do índice e voltou ao byte 768. A primeira faixa foi `0-1048575`, e a do índice foi `68300298-68301249`. A reabertura em N pediu `768-1049343`. S manteve o cursor na posição original e usou duas vagas simultâneas durante a consulta, contra uma em N. Com o índice frontal o extrator seguiu em linha e S nunca entrou.

Economizar um GET não reduziu necessariamente o tráfego. A 650 ms, o servidor escreveu 115.640 → 394.168 bytes antes da primeira amostra e 16.671.672 → 17.572.792 até a 24ª, em medianas. Essas escritas incluem a antecipação normal do leitor paralelo e dados ainda em buffers. O extrator recebeu exatamente 96.178, 496.884 e 1.337.361 bytes até cada marco. O primeiro quadro-chave AVC teve 94.447 bytes, PTS zero e SHA-256 `696aebe535e1f07f045e2aeb108f00c291688878c78f699c6ad2182c2e911b2b`. PTS, hashes individuais e hashes cumulativos foram iguais nas 100 aberturas concluídas. O PTS da 24ª amostra foi de 917 ms.

As 144 buscas explícitas alcançaram os três pontos físicos esperados, com PTS de 17, 24 e 47 s. Os dois primeiros destinos exigiram um GET cada, enquanto o último usou quatro GETs do leitor paralelo. Todas as sessões terminaram com zero transferências ativas, quatro vagas disponíveis e igual número de eventos de início e fim.

### Espera deslocada e falhas

O ganho por par muda de sinal em alguns perfis. A pausa após 96 KiB ocorre depois de entregar a primeira amostra, onde medir apenas o início sugeriria uma vantagem até nos dois casos em que houve uma perda expressiva depois.

| Pausa de 700 ms após | Atraso por GET | Ganho na 1ª | Ganho na 8ª | Ganho na 24ª |
| --- | ---: | ---: | ---: | ---: |
| 4 KiB | 50 | −587,22 | −585,93 | −586,30 |
| 4 KiB | 200 | −287,88 | −283,17 | −285,67 |
| 4 KiB | 650 | 616,77 | 619,24 | 619,23 |
| 96 KiB | 50 | 67,05 | −584,67 | −591,01 |
| 96 KiB | 200 | 209,54 | −289,67 | −293,43 |
| 96 KiB | 650 | 664,29 | 613,97 | 610,37 |

Com o encerramento após 4 KiB, N abriu nas quatro tentativas e S falhou nas quatro após entregar 5.048 bytes ao extrator, contando o índice. Nas oito respostas com total inválido, os dois lados rejeitaram o índice depois de três GETs da faixa. Durante essas tentativas, S permitiu 396.072 bytes escritos pela origem, contra 19.240 em N. As oito interrupções controladas impediram a volta à fonte suspensa.

O SHA-256 de `salto.csv` é `2b7096f57d9543b608d280a191ea65d4ce1983a7b8034ce2c47cba1ce1cf1e6a`.

## O que varia

Os dois lados usam `OrigemPlayer` e `ParaleloDataSource.Factory` da mesma revisão R, `8bd42225dbc4e53d01d1d0a74184fb55a8c34c50`. Não há cache ou preparo na ficha. A sessão começa com um GET de um arquivo MKV direto em uma origem HTTP local. O [adaptador](ExtracaoSalto.java) executa `sniff`, `read` e `seek` do `MatroskaExtractor` real no Media3 1.8.0. Ele reproduz o [DataSpec da carga progressiva](../pedido-real/README.md), com posição, tamanho desconhecido, chave nula, `Icy-MetaData: 1` e flags 6. O ouvinte valida esse pedido na interface da fonte. O leitor paralelo configura por conta própria os cabeçalhos da conexão HTTP.

- **N** fecha e reabre a mesma fonte em cada `RESULT_SEEK`.
- **S** mantém a fonte e o `DefaultExtractorInput` iniciais ao receber o primeiro salto do extrator para frente, antes da primeira amostra. O índice é lido em uma segunda fonte criada pela mesma fábrica, somente após o salto. A fonte inicial serve novamente se o extrator pedir a volta exata, se a segunda leitura chegar ao fim do recurso e se coincidirem URI, comprimento, posição lógica, posição de espiada e quantidade efetivamente lida. Fora dessas condições o adaptador fecha as fontes e volta à abertura comum. Erros e interrupções fecham ambas. Nenhum salto do usuário faz essa reutilização.

A posição de Cues vem do extrator. O layout físico serve para conferir o resultado, sem determinar o destino. Para cada abertura normal, o mesmo extrator usa o mapa real e reabre a posição de acesso indicada para 17,25 s, 24,25 s e 47,25 s. O ensaio verifica quadro-chave, PTS, offset de Cluster e SHA-256 do conteúdo. Para a abertura, compara também os tempos e os bytes de todas as amostras até os marcos 1, 8 e 24 por um hash cumulativo.

## Separação entre reprodução e busca

Uma série piloto de 120 sessões foi descartada. Em 16 das 48 buscas para 17,25 s, surgiram requisições anteriores de 4 MiB na janela da busca. A fonte já havia devolvido as vagas do orçamento HTTP. O servidor de teste fechava sockets especulativos antes de responder, o que pode gerar nova tentativa por parte do cliente. O verificador rejeitou a série ao observar um início de faixa diferente do destino esperado. O SHA-256 do CSV descartado foi `cb1e181d9ec7959f76c5410edba20c12f2527a308abc7ea7d29fae504dd42dd3`.

O [servidor](ServidorSalto.kt) agora aguarda a entrega do primeiro pacote de cada GET ou a saída da tarefa e confirma que não há conexões pendentes de aceitação antes de fechar os sockets daquela fase. Essa barreira acontece após a amostra medida e antes de iniciar o cronômetro da busca seguinte. Nenhuma faixa é excluída do registro. O verificador exige também um único GET em toda a fase de cada busca para 17,25 e 24,25 s. Este controle não mede a latência de uma busca feita enquanto o usuário interrompe uma carga ativa.

## Desenho e controles

A mídia vem do [remux físico](../remux/README.md), com os mesmos 48 s de AVC 3840 × 2160 a 24 fps e AAC estéreo nos dois arquivos. O preparo revalida os pacotes, a configuração dos codecs, os 48 Clusters, o SeekHead e os CuePoints. Dois processos JVM aquecidos, um por layout, atendem tentativas em série. Cada tentativa cria servidor, leitor, fábrica, conexão e extrator novos. A origem usa loopback, HTTP/1.1 com faixa 206 e conexão fechada ao terminar cada resposta. A vazão imposta é de 16 MiB/s por conexão, em escritas de até 16 KiB, sem limite agregado. Cada caso tem quatro tentativas por lado em duas sequências, NSSN e SNNS, com rotação dos casos no segundo bloco.

| Perfil | Índice | Atraso por GET | Evento na origem |
| --- | --- | --- | --- |
| `normal` | final e frontal | 0, 200 e 650 ms | Nenhum |
| `pausa4` | final | 50, 200 e 650 ms | Pausa de 700 ms após 4 KiB na primeira conexão |
| `pausa96` | final | 50, 200 e 650 ms | A mesma pausa após 96 KiB |
| `truncado` | final | 0 ms | A primeira conexão termina após 4 KiB sem completar o corpo prometido |
| `invalido` | final | 0 ms | O total de Content-Range do índice encolhe um byte |
| `cancelar` | final | 0 ms | A thread é interrompida entre abrir o índice e começar a lê-lo |

As pausas afetam apenas a conexão aberta no byte zero. A reabertura na posição do retorno segue sem pausa. Essa assimetria intencional investiga o custo de depender de uma resposta antiga. A interrupção é coordenada, fora de uma chamada HTTP bloqueada. O servidor e os auxiliares Android para JVM não modelam a rede de uma TV.

## Reprodução

Na raiz do repositório, extraia os fontes para um diretório privado novo. Essa etapa não executa a JVM.

```bash
umask 077
pasta=$(mktemp -d)
bash tools/play-lab/promocao-android/matroska/salto/preparar.sh "$pasta/lab"
```

No host de ensaio, use os [pré-requisitos do laboratório](../README.md) com Java 17, SDK Android 35, bibliotecas já disponíveis no cache, Python 3 e FFmpeg com `cues_to_front`. O script não instala dependências. A opção `--verificar` executa uma rodada curta fora do CSV. Pode receber como segundo argumento o diretório de uma série de remux local já concluída com os três arquivos físicos. Sem essa pasta a mídia é gerada no diretório do ensaio. A compilação usa os fontes extraídos em `R/`. Uma segunda execução reaproveita as classes e os MKVs. Ao trocar os fontes, crie um diretório novo.

```bash
cd "$pasta/lab"
bash executar.sh --verificar
bash executar.sh salto.csv
python3 -B analise.py salto.csv
```

O CSV é criado em modo exclusivo. A validação da tabela independe da JVM e do FFmpeg. Em `alvo_us`, zero é a abertura. Os demais valores são buscas explícitas cronometradas separadamente. `primeira_ns` é o tempo até a primeira leitura útil. `amostra_ns` é o tempo até a entrega ao consumidor. `bytes` são os bytes entregues ao extrator naquela fase. `escritos` são os bytes de corpo escritos pelo servidor até o marco, inclusive os destinados a buffers. `gets` e `faixas` contam requisições vistas na origem até o marco. Os campos com sufixo `_fim` contam até o fechamento da fase ou, no caso de vagas e atividade, mostram o estado final da sessão. A fase de abertura segue até a 24ª amostra. As buscas encerram na primeira amostra. `pico_visto` amostra as vagas ocupadas na chegada de cada GET. O código também verifica o pico global do orçamento ao final. `inicios` e `encerramentos` são contagens de eventos da sessão. A linha de falha tem amostra zero e guarda os pedidos e bytes até o encerramento.

## Limites da hipótese

O ciclo de vida das fontes é controlado pelo adaptador. No app, o carregador progressivo do Media3 é responsável pelo fechamento da fonte nos saltos. Ainda seria necessário integrar esse comportamento com cancelamentos, cache, mudanças de rede e identidade da mídia. O teste usa mídia estática com tamanho conhecido pelo verificador, origem única e sem redirecionamentos. Conferir URI e tamanho não prova que uma versão com os mesmos bytes de comprimento continua sendo a mesma. O teste não avalia concorrência com miniaturas, negociação TLS, políticas de CDN, efeitos sobre outros perfis de usuário ou uma rede sujeita a congestionamento. Um ganho nestas condições não autoriza ativação em produção.
