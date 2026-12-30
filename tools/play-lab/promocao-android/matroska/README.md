# Adoção durante a leitura real de um MKV 4K

**A correção B adiantou a primeira leitura. A primeira amostra de vídeo continuou levando cerca de 2,30 s com 650 ms de atraso por GET.** O extrator pediu 4 bytes para começar e precisou de mais 237 leituras para conhecer o endereço do índice. A reabertura saiu do offset zero em A e passou ao byte 4 em B. Continuou no caminho até o primeiro salto.

Esta primeira comparação usa um pedido mínimo. O [controle do pedido do Media3 1.8.0](pedido-real/README.md) identificou uma diferença relevante no cabeçalho e nas flags. Para a versão do aplicativo, consulte [a integração, os intervalos e o corpo lento](integrado/README.md). As séries de [índice frontal](remux/README.md) e [índice frontal com a primeira integração](remux/integrado/README.md) separam custo de leitura de custo de empacotamento.

## Resultados de 30 de dezembro de 2026

A [série ABBA e BAAB](resultados.csv) reúne 120 execuções, quatro por lado em cada combinação de atraso e momento do clique. As 120 entregaram a mesma amostra AVC, com 94.447 bytes e o mesmo SHA-256. As diferenças pequenas, de poucos milissegundos, não bastam para separar efeito da variação local. Não há medida de imagem na tela.

Medianas do clique à primeira amostra, em milissegundos. Cada célula mostra A → B.

| Clique | 0 ms por GET | 200 ms por GET | 650 ms por GET | GETs em A e B |
| --- | ---: | ---: | ---: | ---: |
| Abertura em voo | 8,44 → 8,33 | 724,51 → 726,31 | 2.304,63 → 2.301,24 | 4 |
| Após ler 4 bytes | 8,51 → 8,14 | 633,33 → 627,83 | 1.981,23 → 1.981,59 | 4 |
| Índice em voo | 7,64 → 7,49 | 521,88 → 533,39 | 1.641,20 → 1.642,97 | 4 |
| Retorno em voo | 6,90 → 6,48 | 312,86 → 313,58 | 990,47 → 988,36 | 4 |
| Sem preparo | 8,66 → 9,19 | 628,41 → 632,88 | 1.980,90 → 1.983,90 | 3 |

Ao adotar o GET de abertura com 650 ms de atraso, a primeira leitura passou de 984,64 para 326,52 ms. O salto ao índice ocorreu em 984,87 e 983,19 ms. A mediana escrita no socket até a amostra foi de 133.569 bytes nos dois lados. Só na janela de índice a segunda abertura dessa região começou um byte à frente em B. Nesse caso a mediana foi de 119.682 para 119.681 bytes. O clique mais tardio já encontrou trabalho feito na ficha. Comparar as linhas entre si sem considerar `preparo_ns` favorece artificialmente essas janelas.

| Trecho | Offset | Primeiro pedido | Leituras positivas | Bytes entregues |
| --- | ---: | ---: | ---: | ---: |
| Início até o primeiro salto | 0 | 4 | 238 | 760 |
| Cues até o segundo salto | 5.490.452.775 | 1 | 776 | 2.497 |
| Retorno até a primeira amostra | 760 | 1 | 15 a 17 | 94.458 |

O total entregue ao extrator foi de 97.715 bytes. Os GETs da abertura em B começaram em 0, 4, 5.490.452.775 e 760. A [leitura sintética de 8 bytes seguida de salto](../latencia/README.md) retrata apenas uma carga que salta imediatamente. O resultado favorável desse caso não se repete no MKV testado.

Esta coleta usou FFmpeg 9.0.2. A fonte física tinha 68.301.242 bytes e SHA-256 `0e36adb2a5c9a54e0a1ab47164aa848c3cec98c2caf2b5bb7be5d0e07aab0953`. Uma nova geração pode mudar metadados ou tamanhos. As verificações comparam a mídia e a amostra entre lados dentro da mesma série.

## Protocolo

O leitor A vem de `354509832` e B de `4f737ec9a`. O [preparo anterior](../latencia/preparar.sh) separa os mesmos leitores e os mesmos trechos de publicação de `NvPlayer`. O ensaio controla apenas o estado da ficha, a disponibilidade da rede e as classes de plataforma usadas pela JVM. A ficha é elegível, progressiva, sem pausa, com zero milissegundos de reserva informada. Não há cache de mídia, UI, decoder ou aparelho.

[Extracao.java](Extracao.java) usa `MatroskaExtractor` e `DefaultExtractorInput` do Media3 1.8.0 sem modificar as bibliotecas. A chamada inicial é `sniff`, seguida de `resetPeekPosition` e `read`. Só `RESULT_SEEK` permite reabrir o leitor, na posição de `PositionHolder`. O adaptador valida os dois saltos, o mapa navegável, AVC 3840 × 2160, AAC estéreo, o primeiro quadro-chave e seu tamanho. O relógio para na entrada de `sampleMetadata` da primeira amostra de vídeo. O SHA-256 dessa amostra já empacotada pelo extrator é calculado após fechar a leitura.

A [mídia do laboratório](../../mkv-4k/README.md) contém 48 segundos de padrão 4K/24 SDR e áudio silencioso. A geração limita os filtros e o encoder a um núcleo. A rotina `layout` confere os 48 pontos do índice. O arquivo lógico mede 5.490.455.272 bytes. A mídia física, os cabeçalhos dos seis elementos Void e os 2.497 bytes de Cues formam os trechos usados pela JVM. As lacunas são zeros. Ambas as versões leem a mesma mídia em memória.

O [servidor da série anterior](../latencia/Medir.kt) responde em localhost, com 16 MiB/s por conexão e escrita em blocos de até 16 KiB. Atrasos de 0, 200 e 650 ms se aplicam **a cada GET**. A rota é direta, com 200 para o corpo inteiro e 206 com fim ajustado ao arquivo quando há Range. A bancada não simula a rota que ecoa um fim inválido de faixa. Os experimentos de compatibilidade estão na [série de índice 4K](../../mkv-4k/README.md).

| Tipo | Momento do Play simulado |
| --- | --- |
| `abertura` | Primeiro GET em voo, antes dos cabeçalhos |
| `lido` | Logo após o primeiro retorno positivo da fonte, antes de outro pedido do extrator |
| `indice` | GET disparado pelo primeiro salto do extrator, antes dos cabeçalhos |
| `retorno` | GET disparado pelo segundo salto, antes dos cabeçalhos |
| `frio` | Início da abertura direta no leitor de reprodução, sem adoção |

Nas três janelas com GET em voo, o clique ocorre após metade do atraso imposto. Uma barreira permite executar a mesma ordem de eventos com atraso zero. O trabalho anterior ao clique é registrado separadamente. Cada JVM é aquecida por tipo e só um lado mede de cada vez.

## Reprodução

Na raiz do repositório, separe apenas os arquivos de ensaio em um diretório privado novo.

```bash
umask 077
pasta=$(mktemp -d)
bash tools/play-lab/promocao-android/matroska/preparar.sh "$pasta/lab"
```

Em host de ensaio com o diretório preparado, JDK 17, Android SDK 35, Python 3, FFmpeg com libx264 e as [dependências já em cache](../../mkv-4k/ab/core.sh), execute os comandos abaixo. O ensaio recusa substituir um CSV existente. Havendo alteração nos fontes, repita a preparação em diretório novo.

```bash
cd "$pasta/lab"
bash executar.sh resultados.csv --blocos 2
```

O comando `python3 -B resumir.py resultados.csv` também valida a tabela arquivada sem JVM. O CSV traz tempos monotônicos em nanossegundos relativos ao clique. Um valor negativo em uma fase indica que ela já ocorreu. `preparo_ns` mede o intervalo entre a chegada do primeiro GET ao servidor e o clique, negativo no controle frio. `cursor` é a posição lógica antes do primeiro salto. `pos17` é o destino do mapa para 17,25 s, sem disparar outro salto.

As colunas por fase (`cab`, `indice`, `retorno`) incluem a posição de abertura, o tamanho solicitado e o devolvido na primeira leitura positiva, o instante dessa leitura, a quantidade de leituras positivas, os bytes entregues na fase e seu instante final. GETs e bytes escritos no socket são cumulativos até o instante final de cada fase. Os GETs incluem o preparo anterior ao clique. As últimas colunas registram os totais ao fechar e os offsets dos GETs vistos até a amostra. Escrita concluída no socket mede custo aproximado do servidor. O cliente pode ter consumido menos, em especial ao interromper faixas antecipadas.
