# Janelas HTTP pequenas na abertura e na busca

Experimento isolado de 30 de dezembro de 2026 no leitor Android. O objetivo é medir quando um único GET limitado economiza a espera de uma segunda abertura e quando o custo de perder o paralelismo supera esse ganho. O aplicativo, os testes de regressão e os laboratórios anteriores permanecem inalterados.

**Preservar a divisão da cauda e manter os dois candidatos no laboratório.** H1 acelerou a primeira leitura em todos os 64 pares elegíveis e atrasou a conclusão em 37. H2 antecipou a conclusão em todos os 48 pares elegíveis no meio do arquivo. Os dois ganhos foram observados apenas nas janelas artificiais de comprimento explícito.

## Aplicabilidade na reprodução

**Nenhuma das duas regras se ativou ao abrir os MKVs diretamente.** Nas [seis aberturas na JVM do MacBook](mkv.csv), os 18 DataSpecs usaram comprimento `-1`, inclusive após o leitor aprender o tamanho do arquivo. O índice de 952 ou 961 bytes já coube em um único GET. O extrator retornou ao byte 768. A primeira amostra consumiu 96.178 bytes e três GETs no arquivo regular, 236.554 bytes e seis GETs no de alta taxa. Os hashes dos dois marcos coincidem com os da bancada de tamanhos para a respectiva mídia.

O [cache do aplicativo](../../../../../../android/app/src/main/java/space/nuvio/nativelegacy/CacheMidia.kt) fornece uma chave de sessão. No bytecode do Media3 1.8.0 de teste, `CacheDataSource.open` chama `buildCacheKey` e `setKey` antes de passar o DataSpec resultante a `openNextSource`. Este cria a faixa a partir de `buildUpon`, ajustando posição e comprimento. O caminho de cache com essa chave fica fora das condições experimentais mesmo se houver uma lacuna de tamanho explícito. O teste com chave fictícia verifica a recusa no leitor. Não executamos o cache de disco do Android.

Para conferir a interpretação com o mesmo JAR no diretório preparado, o SHA-256 de `jars/media3-datasource-1.8.0.jar` foi `752dce39b51bcf5c6bc63adf77b1487a868485fb94f085f1f9990d8df1a92ff0`.

```bash
javap -p -c -classpath jars/media3-datasource-1.8.0.jar androidx.media3.datasource.cache.CacheDataSource
```

## Casos comparados

| Lado | Regra na cópia temporária |
| --- | --- |
| N | Leitor da revisão `8bd42225dbc4e53d01d1d0a74184fb55a8c34c50` com blocos de 4 MiB, sonda de até 1 MiB e divisão normal da cauda. |
| H1 | No final do arquivo, para pedido explícito maior que 256 KiB e de até 1 MiB, conservar a sonda se a resposta 206 validada cobrir a janela inteira. |
| H2 | No meio do arquivo, para pedido explícito maior que 1 MiB e de até 2 MiB, pedir a janela inteira no GET inicial. Essa faixa já segue pela rota serial em N, que primeiro solicita 1 MiB e depois reabre desde o mesmo offset. |

A [instrumentação](instrumentar.py) confere hashes ao adaptar somente a cópia do laboratório de [tamanhos](../tamanhos/README.md). Os dois candidatos exigem GET sem corpo, sem chave de cache nem dados personalizados, com o cabeçalho ICY do leitor e posição positiva. O tamanho precisa ter sido confirmado na mesma fábrica e para a mesma URL direta. Nenhuma das regras usa um índice pequeno para encurtar um pedido sem limite declarado.

O servidor local fornece uma única mídia imutável e um ETag de teste. A primeira resposta candidata precisa validar URL, ETag, status, comprimento e faixa. Se o servidor anunciar um 206 válido mais curto, o leitor usa a política anterior de divisão ou reabertura. A marca de imutabilidade é uma condição da bancada, não uma forma de inferir a identidade de uma mídia arbitrária. As respostas subsequentes do caminho de recuperação mantêm as validações originais. Não há garantia nova contra substituição tardia do conteúdo com mesmo tamanho no caminho de recuperação.

## Resultados das janelas explícitas

Medianas dos [ganhos pareados](pares.csv), em ms. Os valores positivos indicam chegada antecipada. A última coluna conta os pares em que a leitura inteira terminou antes da referência.

| Regra | Teto por GET | Atraso | Primeira leitura | Fim da janela | Fim com confirmação prévia | Conclusões antecipadas |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| H1 | Livre | 25 | 42,94 | −35,42 | −30,81 | 3/16 |
| H1 | Livre | 350 | 34,69 | 282,99 | 287,16 | 16/16 |
| H1 | 2 MiB/s | 25 | 122,26 | −333,13 | −332,59 | 0/16 |
| H1 | 2 MiB/s | 350 | 116,23 | −15,18 | −15,51 | 8/16 |
| H2 | Livre | 25 | 32,63 | 33,59 | 32,41 | 12/12 |
| H2 | Livre | 350 | 353,36 | 352,79 | 352,14 | 12/12 |
| H2 | 2 MiB/s | 25 | 33,47 | 37,87 | 34,22 | 12/12 |
| H2 | 2 MiB/s | 350 | 353,66 | 356,98 | 357,68 | 12/12 |

**H1.** Na janela de 612.132 bytes, com limite de 2 MiB/s por conexão e 25 ms por GET, a mediana do ganho pareado até o fim foi de −241,6 ms. Com 350 ms por GET houve ganho de 74,1 ms nessa mesma janela e perda de 124,3 ms na de 1 MiB. A redução de dois GETs em 16 pares e de três em 48 pares não compensou de forma consistente o custo de serializar a cauda.

**H2.** Pedir diretamente o intervalo inteiro economizou um GET e 16.384 bytes escritos em cada um dos 48 pares. Na primeira resposta descartada por N, o servidor registrou a escrita de um pacote. Seria necessário confirmar a ocorrência de janelas internas desse tipo em um consumidor real antes de considerar a mudança. Fazer um GET adicional apenas para aprender o tamanho poderia consumir a economia observada.

Nos 56 pares fora dos limites a contagem de GETs permaneceu igual. Ao terminar as 336 leituras comparadas, os comprimentos, bytes, hashes, eventos e devoluções de vagas passaram pelas verificações. O teste não determina quando a TV exibe o primeiro quadro.

## Medição

O [roteiro de janelas delimitadas](Faixas.kt) começa com uma leitura de um byte na mesma fábrica para reproduzir o estado de tamanho conhecido. Esse GET comum é contado à parte em `gets_previos`, `bytes_previos` e `tempo_previo_ns`. Não há leitura na ficha nem uso de rede externa. O cenário com o [extrator físico](mkv.csv) começa a frio, sem essa leitura de confirmação.

A [série](serie.py) usa origens HTTP de loopback novas a cada sessão, com 8 MiB/s agregados, e atraso de 25 ou 350 ms antes dos cabeçalhos de cada resposta. Na rede `limitada`, uma conexão recebe no máximo 2 MiB/s. A rede `normal` só aplica o teto compartilhado. A sonda também ocupa uma das quatro vagas HTTP. São usadas as mesmas políticas de limitação e de drenagem da [bancada anterior](../prioridade/README.md).

As taxas são tetos. O relógio do servidor reserva pacotes de até 16 KiB e não recupera crédito perdido em pausas. O agendamento das threads pode reduzir a taxa efetiva de uma conexão isolada mesmo no cenário sem teto individual. Os resultados não estimam um valor universal de latência a partir do qual o pedido único seria melhor.

* [Janelas](janelas.csv) reúne 336 sessões e [168 pares](pares.csv) adjacentes. Há 14 combinações de posição e comprimento em quatro redes. A primeira rodada usa NHHN e a segunda HNNH, com a lista de casos em ordem inversa. A segunda rodada abrange somente os comprimentos elegíveis. Cada combinação elegível gera quatro pares por rede. Há 64 pares elegíveis em H1, 48 em H2 e 56 pares fora das duas regras.
* [Controles](controles.csv) reúne 120 sessões, com N antes e depois da variante em duas condições. O teste de 206 curto declara apenas 77.465 bytes na primeira resposta. Outra origem encurta todas as respostas. Há testes de corpo incompleto após declaração integral, offset errado, tamanho alterado, resposta 200 que ignora o Range, troca de ETag, recurso mutável, tamanho desconhecido, chave de sessão fictícia, interrupção após 65.536 bytes e abandono após a abertura.
* [Extrator](mkv.csv) usa o MatroskaExtractor do Media3 1.8.0 sobre os arquivos físicos de [11,38 e 49,19 Mb/s](../tamanhos/perfis.csv). O DataSpec usa `Icy-MetaData: 1` e flags 6. Em cada arquivo, N, H1 e H2 percorrem o cabeçalho, o salto ao índice e a volta exata ao cursor. O ensaio verifica a primeira amostra de vídeo, a sequência até 1,5 s de cobertura contínua de áudio e vídeo, os PTS, as trilhas, a duração e o mapa de busca. É uma verificação de aplicabilidade, com uma sessão por braço e arquivo.

O controle `legado` reproduz os comprimentos e posições lógicas dos testes `indiceMenorQueASondaTambemSeDivide` e `fimDoArquivoMinusculoSegueNaConexaoUnica`. A posição fica no fim de um recurso virtual de 54.212.259.960 ou 24.891.962.527 bytes. A cauda de 612.132 bytes precisa usar quatro GETs com 153.033 bytes úteis de cada um. A cauda de 200 KiB precisa usar um. Há também o caso de 2.497 bytes em 5.490.455.272. O servidor só lê os bytes correspondentes do fim do arquivo físico regular. O controle `aberta` repete os comprimentos sem limite explícito após a confirmação do tamanho. As duas situações devem ignorar H1.

### Resultado dos controles

Todas as 120 sessões tiveram o desfecho esperado, com quatro vagas disponíveis ao final. Houve 60 leituras completas, 44 rejeições, oito interrupções e oito encerramentos sem consumir a janela.

* As 24 aberturas de comprimento indefinido preservaram a política de N. O índice de 612.132 bytes manteve quatro GETs em todas as sessões. Os comprimentos de 2.497 e 204.800 bytes mantiveram um. Mesmo com comprimento explícito, os controles de tamanho desconhecido, recurso mutável e chave de sessão recusaram os atalhos.
* Quando apenas a primeira resposta 206 veio encurtada para 77.465 bytes, os oito casos concluíram com os bytes exatos pelo caminho anterior. Quando todas vieram curtas, os oito falharam. Os oito corpos truncados falharam mesmo após validação dos cabeçalhos. Algumas falhas já tinham entregado o prefixo correto. Não houve sucesso com bytes faltando.
* Os 24 casos com offset, total ou status 200 incompatíveis foram recusados. No teste de ETag trocado, o servidor devolveu os mesmos bytes e o mesmo comprimento. N concluiu os quatro casos. As duas variantes recusaram as quatro respostas candidatas de versão não confirmada.
* As oito interrupções pararam em 65.536 bytes. O tempo máximo de fechamento do leitor foi 6,08 ms em N e menos de 0,18 ms nas variantes. O servidor ainda levou até 286 ms após o fechamento de N. Nas oito aberturas abandonadas, o consumidor recebeu zero bytes e o servidor escreveu entre 16.384 e 196.608 bytes. O controle interrompe a thread antes do próximo `read`. Ele não demonstra o tempo para interromper um socket bloqueado em outra thread.

## Como ler os CSVs

Os tempos são em nanossegundos desde o início de `open` da janela medida. `abriu_ns` termina ao retornar de `open`, `primeiro_ns` na primeira leitura positiva, `fim_ns` ao concluir, interromper ou rejeitar a leitura, `fechou_ns` após o fechamento do leitor e `encerrou_ns` após as tarefas do servidor. Zero na primeira leitura significa que ela não ocorreu. `ampliou` marca a mudança do Range inicial de H2. `usou` marca a aceitação dos cabeçalhos para uma faixa inteira, inclusive se o corpo posteriormente falhar.

Cada segmento de `faixas` contém início e fim inclusivos pedidos, fim inclusivo oferecido, instante do GET, início da reserva para o corpo, última escrita bem-sucedida e total escrito. Um traço separa os números e um sublinhado separa os GETs. O controle `sem_range` retorna 200 a partir do byte zero. As colunas `gets` e `escritos` incluem atividades até a drenagem do servidor. `bytes` mede o que o consumidor recebeu. `pico` conta pedidos ativos do leitor ao receber os GETs, sem considerar conexões ociosas do sistema.

O [analisador](analise.py) exige a mesma sequência de testes, o mesmo conteúdo nos braços comparáveis, EOF exato, eventos de transferência coerentes e quatro vagas devolvidas. Um ganho é o tempo de N menos o da variante. O custo é a variante menos N. `ganho_com_previo_ns` inclui também o tempo de confirmação em cada braço.

## Reprodução

Para validar as capturas nesta pasta basta Python 3 com a biblioteca padrão.

```bash
python3 -S -B analise.py mkv.csv
python3 -S -B analise.py controles.csv
python3 -S -B analise.py janelas.csv
python3 -S -B conferir_series.py . ../tamanhos
```

A [conferência conjunta](conferir_series.py) verifica as caudas comuns às duas baterias, os hashes da primeira amostra e da sequência até 1,5 s dos dois arquivos físicos. O cruzamento se aplica às capturas do mesmo arquivo de teste. Não se exige que uma nova geração de mídia tenha metadados binários idênticos.

Para novas medições use os [pré-requisitos Android](../../README.md), o FFmpeg e uma área privada de testes. A sequência abaixo começa na raiz do projeto. Se as duas mídias de tamanhos já estiverem disponíveis no mesmo host, reutilize o diretório `midia` e comece na preparação de `lab`.

```bash
umask 077
pasta=$(mktemp -d)
base=tools/play-lab/promocao-android/matroska/bloco
bash "$base/tamanhos/preparar.sh" "$pasta/midia"
(cd "$pasta/midia" && bash executar.sh preparar && bash executar.sh gerar_alta)
bash "$base/janelas/preparar.sh" "$pasta/lab"
cd "$pasta/lab"
bash executar.sh preparar ../midia
bash executar.sh vincular_alta ../midia/alta
bash executar.sh --verificar
bash executar.sh mkv.csv
bash executar.sh controles.csv
bash executar.sh janelas.csv
python3 -S -B analise.py janelas.csv pares.csv
```

Os arquivos de saída usam criação exclusiva. A compilação e as medições rodam no host de ensaio com uma JVM de um processador ativo por vez. O protocolo não mede a seleção da fonte, um cache em disco real, o ciclo de vida do Android ou o comportamento de provedores externos. A coleta desta revisão teve os hashes conferidos nos dois hosts. Após as validações, as pastas privadas de preparação e de execução foram removidas, incluindo os MKVs e as classes temporárias.
