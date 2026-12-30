# MKV de origem controlada com o índice antes do primeiro Cluster

**Mover Cues para o início eliminou dois GETs até a primeira amostra de vídeo.** Com 650 ms por GET, o ganho na bancada foi de 1,31 s, tanto na abertura direta quanto na adoção de um preparo em andamento. A operação exige controle do arquivo antes da distribuição. Não há remux no clique nem alteração do aplicativo.

## Resultados de 30 de dezembro de 2026

O [CSV saneado](remux.csv) cobre 48 aberturas e 144 saltos explícitos. Cada configuração tem quatro medições por layout, em ordens TFFT e FTTF. T mantém o índice no fim e F o coloca na frente. Para cada layout o leitor é B, revisão `4f737ec9a`, com o [pedido progressivo verificado no Media3 1.8.0](../pedido-real/README.md). As tabelas mostram medianas do clique à primeira amostra de vídeo em `sampleMetadata`. A comparação não mede decodificação, reserva contínua ou exibição na tela.

| Clique | Atraso por GET | T final | F frontal | GETs T → F | Bytes escritos T → F |
| --- | ---: | ---: | ---: | ---: | ---: |
| Sem preparo | 0 ms | 8,50 ms | 6,79 ms | 3 → 1 | 115.640 → 98.304 |
| Sem preparo | 200 ms | 626,03 ms | 213,52 ms | 3 → 1 | 115.640 → 106.496 |
| Sem preparo | 650 ms | 1.979,19 ms | 664,63 ms | 3 → 1 | 123.832 → 98.304 |
| Abertura adotada | 0 ms | 8,73 ms | 7,27 ms | 4 → 2 | 132.024 → 114.688 |
| Abertura adotada | 200 ms | 721,54 ms | 316,86 ms | 4 → 2 | 148.408 → 114.688 |
| Abertura adotada | 650 ms | 2.303,81 ms | 990,75 ms | 4 → 2 | 132.024 → 114.688 |

O extrator recebeu os mesmos 96.178 bytes em todos os inícios. Em T, leu 768 bytes, saltou ao offset 68.300.298, leu os 952 bytes do índice e voltou ao offset 768. Em F, consumiu os dados consecutivamente. A amostra AVC de PTS zero teve 94.447 bytes e o mesmo SHA-256 nas 48 tentativas.

O pedido da preparação está incluído nas contagens. Em B, o cabeçalho `Icy-MetaData` do carregador progressivo impede aproveitar a primeira leitura. O clique em voo, após metade do atraso imposto ao primeiro GET, ainda deixa uma reabertura no byte zero nos dois layouts. O perfil sem preparo dispensou essa reabertura.

| Abertura sem preparo | Primeira faixa | Índice | Retorno |
| --- | --- | --- | --- |
| T | `0-1048575` | `68300298-68301249` | `768-1049343` |
| F | `0-1048575` | dispensado | dispensado |

### Busca real

Em cada reprodução o mesmo extrator forneceu o mapa de busca. O adaptador pediu o ponto de acesso anterior ou igual ao alvo, verificou o offset físico do Cluster, chamou `seek`, reabriu a fonte e extraiu o quadro-chave. A busca foi cronometrada separadamente da abertura. As 144 buscas devolveram o PTS indicado pelo mapa e o mesmo SHA-256 por destino. Não houve novo salto interno em nenhuma busca.

| Alvo | PTS do quadro-chave | Offset T → F | GETs por busca | Bytes entregues | Tempo T → F a 650 ms, sem preparo |
| --- | --- | --- | ---: | ---: | ---: |
| 17,25 s | 17 s | 24.141.169 → 24.142.121 | 1 | 113.709 | 667,12 → 664,28 ms |
| 24,25 s | 24 s | 34.193.046 → 34.193.998 | 1 | 114.487 | 660,47 → 663,35 ms |
| 47,25 s | 47 s | 66.849.987 → 66.850.939 | 4 | 114.524 | 675,31 → 679,83 ms |

Os dois layouts mantiveram o custo do leitor paralelo no fim do arquivo. O salto para 47,25 s abriu quatro GETs, com sobreposição da primeira faixa pedida e dos trechos seguintes. A mediana escrita no socket até a amostra, sem preparo a 650 ms, foi de 376.832 para 385.024 bytes. Com atraso zero, passou de 1.458.176 para 1.462.435 bytes. As escritas incluem dados especulativos. As diferenças de poucos milissegundos nos saltos não sustentam vantagem geral do índice frontal após a abertura.

## Integridade

O [remux](remux.py) usou FFmpeg 9.0.2 sobre o padrão sintético de 48 s do [laboratório 4K](../../../mkv-4k/README.md). Os dois comandos usam `-copyts -map 0 -c copy -avoid_negative_ts disabled -write_crc32 0`. Só varia `-cues_to_front 0` ou `-cues_to_front 1`. A saída precisa ser um arquivo gravável com busca, conforme a [documentação do muxer Matroska](https://ffmpeg.org/ffmpeg-formats.html#matroska). As mídias são locais e descartáveis.

Ambas as saídas físicas mediram 68.301.250 bytes. O índice de 952 bytes mudou do offset 68.300.298 para 761. O primeiro Cluster mudou de 761 para 1.713. O código verifica o SeekHead e os 48 pares de ponto de índice e Cluster. A comparação por `ffprobe` conferiu os 1.152 pacotes AVC 3840 × 2160 e os 2.251 AAC estéreo de cada saída contra a mesma fonte. Bateram ordem, trilha, tamanho, flags, timestamps, duração, base de tempo e hashes de conteúdo e configuração do codec. O SHA-256 do relatório normalizado foi `ed84945656e35deb1ce9b8a1cf54229de0e97ce6b319b2e9af076a8153714413`.

O servidor e a configuração de carga vêm do [ensaio principal](../README.md). O tempo por GET é fixo e a taxa é de 16 MiB/s por conexão. A diferença para o MKV virtual de 5,49 GB é que aqui se testam dois arquivos físicos do mesmo tamanho e com o mesmo conteúdo em memória. Este índice pequeno cabe na resposta inicial. Arquivos longos, muitas trilhas ou índices maiores precisam de novas medições. Não se deve aplicar o ganho observado a catálogos de terceiros.

## Reprodução

Na raiz do projeto, prepare os arquivos em pasta privada.

```bash
umask 077
pasta=$(mktemp -d)
bash tools/play-lab/promocao-android/matroska/remux/preparar.sh "$pasta/lab"
```

No host de ensaio use os mesmos [pré-requisitos da série principal](../README.md) e FFmpeg com suporte a `cues_to_front`. Opcionalmente copie o `source.mkv` sintético daquela série para a pasta preparada. Sem ele a geração ocorre localmente. Execute em pasta nova para mudar qualquer fonte ou binário.

```bash
cd "$pasta/lab"
bash executar.sh remux.csv
```

A tabela pode ser validada sem JVM com `python3 -B analise.py remux.csv`. Cada linha corresponde a uma amostra. Em `alvo_us`, zero identifica a abertura e os demais valores identificam os saltos solicitados. Os tempos são relativos à ação da linha. `posicoes` e `consumos` listam os saltos internos solicitados pelo extrator e os bytes acumulados até cada um. `faixas` registra os intervalos pedidos até a amostra, inclusivos. O corpo inteiro do preparo aparece como `0-68301249`. Os totais de fechamento incluem requisições que poderiam continuar após a amostra.
