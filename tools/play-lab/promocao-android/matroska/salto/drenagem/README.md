# Drenagem limitada da resposta inicial durante a leitura de Cues

Esta experiência de JVM complementa os ensaios de [reutilização direta](../README.md) e de [consulta de disponibilidade](../disponivel/README.md). O objetivo é testar a vantagem de reutilizar apenas uma faixa cujo corpo chegou inteiro enquanto o índice estava sendo lido. Não há preparo na ficha, mudança no aplicativo ou troca de qualidade.

**Manter D no laboratório.** Na origem de 16 MiB/s, a cópia inteira ficou pronta em 88,43 a 91,58 ms nas oito aberturas aproveitadas. O ganho na primeira amostra se manteve na 24ª. Nas conexões com resposta rápida, lentidão ou pausa, D recuou sem o atraso de centenas de milissegundos observado em S. Mas D também permitiu tráfego adicional e alocou memória, até quando a leitura não foi aproveitada.

## Resultado de 30 de dezembro de 2026

O [CSV bruto saneado](drenagem.csv) cobre 128 sessões e 472 marcos. Foram 112 aberturas completas, oito interrupções e oito rejeições por faixa inválida. Os bytes, PTS, hash do conteúdo e hash cumulativo das amostras 1, 8, 24 e das três buscas explícitas coincidiram entre N e D. As 120 buscas preservaram o mapa e os quadros-chave. O orçamento teve no máximo quatro vagas em uso e retornou sempre às quatro vagas livres.

| Índice e atraso | Uso de D | Tempo à 1ª N → D | Tempo à 24ª N → D | GETs na 1ª N → D | Bytes escritos na 1ª N → D |
| --- | ---: | ---: | ---: | ---: | ---: |
| Final, 0 ms | 0/4 | 7,88 → 7,75 | 260,44 → 260,06 | 3 → 3 | 115.640 → 132.024 |
| Final, 50 ms | 0/4 | 174,31 → 177,44 | 484,63 → 491,05 | 3 → 3 | 115.640 → 787.384 |
| Final, 200 ms | 4/4 | 632,58 → 421,93 | 1.091,61 → 880,64 | 3 → 2 | 115.640 → 1.049.528 |
| Final, 650 ms | 4/4 | 1.983,08 → 1.314,91 | 2.892,88 → 2.219,50 | 3 → 2 | 115.640 → 1.049.528 |
| Frontal, 200 ms | 0/4 | 214,85 → 209,47 | 672,23 → 670,49 | 1 → 1 | 98.304 → 98.304 |

Tempos em milissegundos, em medianas por lado. Entre o salto do extrator e a chegada do GET do índice, a mediana nas aberturas completas com Cues ao fim foi de 1,079 ms em N e 1,215 ms em D. A decisão de retorno em D, incluindo o fechamento das fontes dispensadas, teve mediana de 0,106 ms e máximo de 0,885 ms. O tráfego é o volume de corpo escrito pela origem, incluindo antecipação do pool e buffers de transporte.

### Custos por par

A [tabela dos 64 pares](pares.csv) usa tentativas consecutivas da mesma condição e bloco. As duas tabelas abaixo mostram medianas de diferenças dentro do par. O ganho em tempo mede N menos D. Diferenças positivas de GETs ou bytes significam mais custo em D. A mediana de uma contagem pode terminar em 0,5 quando o número de pares é par.

| Grupo | Pares | Ganho na 1ª, 8ª, 24ª em ms | Δ GETs na 1ª, 8ª, 24ª e fim |
| --- | ---: | ---: | ---: |
| Adoção a 200 ms | 4 | 212,36 · 236,02 · 212,09 | −1 · −4 · −0,5 · −0,5 |
| Adoção a 650 ms | 4 | 667,13 · 690,68 · 666,48 | −1 · −4 · −2,5 · −1,5 |
| Todas as adoções | 8 | 437,12 · 460,85 · 441,79 | −1 · −4 · −1,5 · −1 |
| Reaberturas completas | 44 | 0,05 · 0,52 · −0,04 | 0 · 0 · 0 · 0 |
| Frontal | 4 | 3,37 · 2,55 · 3,64 | 0 · 0 · 0 · −1,5 |

| Grupo | Δ bytes na 1ª | Δ bytes na 8ª | Δ bytes na 24ª | Δ bytes no fim |
| --- | ---: | ---: | ---: | ---: |
| Adoção a 200 ms | 933.888 | 524.288 | 1.015.808 | 974.848 |
| Adoção a 650 ms | 933.888 | 524.288 | 753.664 | 778.240 |
| Todas as adoções | 933.888 | 524.288 | 933.888 | 909.312 |
| Reaberturas completas | 81.920 | 81.920 | 106.496 | 114.688 |
| Frontal | 0 | 0 | −131.072 | −122.880 |

O último tempo cronometrado é a 24ª amostra. O fim inclui também as requisições e escritas observadas até encerrar a fase de abertura. A captura não registrou o tempo do fechamento nem a reprodução do arquivo inteiro. Parte dos bytes antecipados já é usada na 8ª amostra, mas nas oito adoções ainda sobraram 909.312 bytes adicionais no fechamento em mediana. O leitor entregou exatamente 1.337.361 bytes até a 24ª em ambos os lados. Não é possível afirmar se o excesso seria útil em uma sessão mais longa.

Os 44 recuos que completaram a reprodução descartaram 9.763.632 bytes de cópias. A mediana descartada foi de 679.116 bytes em respostas normais com atraso de 50 ms e de 687.360 bytes quando só a primeira conexão estava limitada a 1 MiB/s com 650 ms de atraso. A pausa após 512 KiB descartou 523.520 bytes por execução. O corpo truncado após 4 KiB foi recuperado em todas as quatro tentativas de D. Os ganhos medianos na 24ª permaneceram entre −8,53 e 3,51 ms nos perfis de recuo. Não se deve projetar a taxa de adoção dessa matriz artificial sobre usuários.

As quatro rejeições de índice inválido em D descartaram a cópia completa de 1.047.808 bytes em cada tentativa. Mesmo sem produzir vídeo, cada uma permitiu 1.051.432 bytes na origem contra 19.240 em N. Os quatro pares cancelados imediatamente deram duas requisições e 17.336 bytes escritos por lado, com 15.616 bytes na cópia descartada de D.

## Como D decide

1. O extrator pede o índice ao final do MKV. D aplica as mesmas verificações de cursor, posição, URI e comprimento de S. O leitor de reprodução já abriu e validou uma faixa inicial HTTP 206 de 1 MiB. A posição atual deve permanecer antes do disparo do pool de 128 KiB.
2. Um único auxiliar recebe a entrada da resposta aberta e até o restante de 1 MiB de memória. O fio do extrator abre imediatamente o índice em outra fonte da mesma fábrica. O auxiliar consulta a disponibilidade e lê blocos de até 16 KiB da resposta existente. Enquanto não há bytes, somente o auxiliar aguarda, em ciclos de 1 ms. Ele não usa a API de leitura do pool e não abre requisições.
3. Quando o extrator pede o retorno, D aceita a cópia publicada integralmente até aquele instante. Só o fio do extrator pode substituir a entrada pela cópia. Assim a entrega ao consumidor continua no cursor original. O leitor paralelo só passa a solicitar outras faixas quando o extrator de fato atingir o disparo normal.
4. Se faltar qualquer byte na volta, o auxiliar é interrompido e D segue o caminho N de fechar e reabrir no cursor. Não há prazo adicional para completar o corpo. A latência de fechar a entrada está incluída na decisão. A falha do índice e a interrupção do carregador fecham as duas fontes. A confirmação de término do auxiliar, com limite de 3 s, acontece após encerrar a sessão e fora da medição.

O [adaptador](instrumentar.py) trabalha apenas sobre cópias descartáveis e confere seus hashes antes das mudanças. O [auxiliar](SondaPronta.kt) não conhece offsets do arquivo. O tamanho de trabalho vem do fim da sonda validada e do cursor lógico que o extrator alcançou. Nos arquivos utilizados, o limite adicional de memória de corpo é de 1.047.808 bytes. Isso não inclui o custo de uma thread, objetos, buffers HTTP e dados do leitor principal.

## Protocolo

Cada caso alterna NDDN e DNND, com quatro tentativas por lado. N reabre normalmente a fonte. D pode usar a cópia completa. As medições usam o [mesmo protocolo de HTTP, mídia, aplicação e extrator](../README.md). O caso de 50 ms por GET sem pausa testa uma janela menor que o tempo de transferência de 1 MiB a 16 MiB/s. Uma pausa adicional aos 512 KiB testa uma interrupção depois da oitava amostra. Em `lenta`, apenas a primeira conexão tem a taxa reduzida para 1 MiB/s. A consulta ao índice, uma eventual reabertura e as faixas seguintes continuam a 16 MiB/s.

O [CSV](drenagem.csv) preserva os campos de N/S. `esperados` é o restante da sonda. `disponiveis` conta bytes copiados no instante da decisão, `copiados` inclui eventual leitura já em curso quando o cancelamento foi pedido. `janela_ns` é o tempo desde a suspensão até a consulta na volta. `completa_ns` marca a publicação da cópia completa a partir da suspensão. `consulta_ns` mede a decisão sobre a cópia. `decisao_ns` inclui as verificações e o fechamento das fontes antes de retomar ou reabrir. `ate_indice_ns` mede do salto pedido pelo extrator à chegada desse GET na origem. `apos_cancelar_ns` mede quanto o auxiliar permaneceu ativo depois do pedido de parada. `erro_auxiliar` vale 1 para fim prematuro ou leitura sem progresso e 2 para erro de entrada. Disponibilidade zero por si só não identifica EOF. Tempos e contagens com -1 indicam marcos ausentes. As métricas do auxiliar referem-se à abertura e se repetem nas linhas de busca da sessão.

## Reprodução

No checkout, a partir de `salto/`, confira a tabela com a biblioteca padrão do Python.

```bash
python3 -B drenagem/analise_drenagem.py drenagem/drenagem.csv
python3 -B drenagem/cancelar.py drenagem/cancelamento.csv
python3 -B drenagem/pares.py drenagem/drenagem.csv
```

Para refazer a captura, extraia os arquivos na raiz do repositório. Use o mesmo host e os mesmos [pré-requisitos do ensaio N/S](../README.md).

```bash
umask 077
pasta=$(mktemp -d)
bash tools/play-lab/promocao-android/matroska/salto/drenagem/preparar.sh "$pasta/lab"
cd "$pasta/lab"
bash executar.sh --verificar
bash executar.sh drenagem.csv
python3 -B analise_drenagem.py drenagem.csv
bash cancelar.sh cancelamento.csv
python3 -B cancelar.py cancelamento.csv
python3 -B pares.py drenagem.csv pares.csv
```

## Cancelamento independente

O [controle isolado](cancelar.py) usa uma nova JVM e as classes já compiladas. A interrupção ocorre depois de abrir o índice e antes da leitura de Cues. A origem aguarda 0, 5, 30 ou 100 ms por GET, o que permite testar diferentes quantidades de dados já copiadas pelo auxiliar no instante da interrupção. São quatro medições por lado e atraso, além de dois aquecimentos fora da tabela. A validação exige duas faixas, duas transferências abertas e encerradas, nenhuma amostra entregue e todas as vagas devolvidas. A própria JVM verifica o término do fio de carga, do auxiliar, do receptor HTTP e das tarefas do servidor. O tempo restante do auxiliar é contado a partir do sinal de parada. Este protocolo não simula a interrupção de um `read` nativo que ignora o fechamento do socket.

Os [32 cancelamentos independentes](cancelamento.csv) passaram. Em D a mediana descartada foi de 15.616, 130.304, 482.508 e 1.047.808 bytes nas quatro latências. Três das quatro cópias a 100 ms já haviam terminado. O maior tempo residual observado do auxiliar foi de 0,083 ms. Não há garantia desse limite fora da JVM local, sob TLS, troca de rede ou bloqueio de entrada nativa.

| Arquivo | SHA-256 |
| --- | --- |
| `drenagem.csv` | `02baa58370ea0c19e314ab04d58b48beb6e19a59d815c0c752c33bf746ce3c58` |
| `cancelamento.csv` | `2457fa328fa2e1c7e0aea8b4b1217f93ebc501eb3252ad036c99280ad419b6a0` |
| `pares.csv` | `e6dd49193211abb0c7fc6f710695e18fd64eee9ba5cc74fe7afaa69b23a7124f` |

## Limites de integração

O ensaio altera o momento das leituras físicas. O `TransferListener` continua refletindo a entrega pelo leitor ao consumidor, e o servidor registra o tráfego em separado. A telemetria passiva de uma integração real precisaria considerar o momento da leitura de rede, descontar a reprodução em memória e contar também os descartes. Outra diferença é que a vaga da sonda só é devolvida pelo ciclo de vida normal da fonte, mesmo quando a cópia já foi feita. É necessário examinar custo na TV, tempo de encerramento de leitura em curso, memória, identidade da mídia e disputa com outras tarefas antes de considerar esse comportamento para produção.

### Viabilidade de uma próxima investigação

- A primeira faixa do pool começa em 1.049.344 em N e em 1.048.576 em D. Os trechos seguintes avançam 4 MiB em ambos. É viável alinhar o fim absoluto ajustando o primeiro comprimento de D pelo cursor real de retorno. Isso alteraria 768 bytes nesta mídia. Não há quatro blocos inteiros duplicados no início de D. A diferença de 768 bytes não explica os custos de centenas de KiB. Com a cópia em memória, o pool pode obter a quarta vaga mais cedo. Ao esperar o primeiro futuro, a fila também pode crescer até o dobro da capacidade. Seria necessário testar um teto de antecipação que preserve as amostras posteriores.
- No grupo D com Cues finais, a primeira leitura ocorreu até 61,40 ms nos perfis de 0 e 50 ms e a partir de 201,17 ms nos de 200 e 650 ms. Um filtro retrospectivo de 100 ms antes de suspender a fonte excluiria 20 dos 44 recuos completos, responsáveis por 3.212.080 bytes descartados, sem excluir as oito adoções. Esse corte foi escolhido depois de observar os dados. Um primeiro byte lento não garante vazão suficiente, identidade de versão ou ausência de pausas.
- No aplicativo, `ProgressiveMediaPeriod` fecha a fonte quando o extrator devolve `RESULT_SEEK`. Para testar sem alterar o Media3, um possível adaptador seletivo em `ExtratoresSemRange` teria de atender a consulta do índice por uma fonte irmã no mesmo fio, preservando a entrada original até a volta e devolvendo o controle ao carregador. `NvPlayer` precisaria fornecer o contexto da sessão. Isso exige integração com a política de erros do Loader, orçamento, cancelamento, cache, rede, ausência de Range, áudio, legendas e telemetria. Outra via exigiria uma implementação própria de extrator progressivo ou alterar o ciclo de vida do carregador. A captura não demonstra nenhuma dessas integrações.
