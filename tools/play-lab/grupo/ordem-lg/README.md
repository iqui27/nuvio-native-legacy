# Ordem de MP4 na LG

Experimento local à bancada em `b4f5a3d97`. O aplicativo continua usando `mp4PrimeiroNasFontes` de `src/streams.c`. A [alternativa](alternativa.h) agrupa por regra, faixa de resolução e multa. Ordena os MP4 de cada grupo por classe, pontuação anterior e posição de exibição inversa. Assim a posição já informa quantos MP4 ficam abaixo. Mantém a exceção do perfil 5 diante de HDR10.

## Tempo de CPU por chamada

As 2.249 comparações deram resultados idênticos, inclusive a contagem das mudanças que reduziram a pontuação. Cada coluna traz a mediana do tempo de CPU de uma chamada em milissegundos.

| Fontes | Variada, original | Variada, alternativa | Um MKV, original | Um MKV, alternativa |
| ---: | ---: | ---: | ---: | ---: |
| 16 | 0,009 | 0,006 | 0,072 | 0,006 |
| 64 | 0,049 | 0,028 | 1,343 | 0,025 |
| 128 | 0,160 | 0,056 | 5,355 | 0,077 |
| 512 | 2,424 | 0,243 | 93,556 | 0,351 |

Na lista variada, cerca de um terço dos arquivos são MP4. Há três resoluções, dois grupos, exclusões e multas diferentes. O ganho até 64 itens foi inferior a 0,021 ms. Com 512 itens sem MP4 houve uma piora de 0,005 ms. O ganho expressivo aparece na faixa com muitos MP4 elegíveis juntos. Mesmo sem outra versão para promover, a rotina original percorre os pares. Na preferência de grupo, o atalho de `stream_grupo_sem_perda` já pode dispensar a ordenação de uma lista só de MP4.

Os tamanhos e as misturas são sintéticos. Para priorizar uma mudança no aplicativo, ainda é preciso saber com que frequência essas listas aparecem e medir no aparelho. A alternativa reserva 32 bytes por item nesta arquitetura, contra 8 na original, além do que `qsort` puder usar. Ela também pressupõe que não chegou uma nova medida de rede durante a ordenação.

## Como conferir

Em Linux, com as dependências da [bancada de grupos](../README.md), execute na raiz do repositório.

```sh
bash tools/play-lab/grupo/ordem-lg/executar.sh
```

O [teste](medir.c) compara todos os bytes do vetor de pontos e a contagem de alterações. Inclui um caso com valores esperados para SDR, HDR10, Dolby Vision perfis 5 e 8 e empate, mais 2.048 listas com semente fixa. Varia as faixas, grupos, exclusões, ordem física e de exibição, sinalização de MP4 por metadado, URL ou rótulo, multas de origem e cache, tela e argumentos opcionais. A comparação pressupõe metadados e rede estáveis durante cada chamada.

A [receita](executar.sh) usa os 56 objetos de `../objetos-o2.txt`, mais `fontepref.c`, com `-O2` e `NV_STREAMS_LG=1` na bancada. Uma CPU em Linux ARM64, GCC 15.2, prioridade nice 15, sem rede externa. Em cada linha do [CSV](tempos.csv), a mediana de nove pares alternando a ordem de execução vem após um aquecimento. Cada par também exige igualdade dos resultados. O relógio de CPU do fio abrange a função completa, incluindo a alocação temporária. Não inclui gerar os pontos iniciais, verificar URLs ou decodificar o vídeo.
