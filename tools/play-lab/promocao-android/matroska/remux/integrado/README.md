# Índice frontal com o leitor integrado

O ganho de [índice frontal](../README.md) e o do prefixo EBML incidem em parte sobre os mesmos pedidos. Esta série compara o leitor B (`4f737ec9a`) e a integração `2df47e742`, que reconhece o cabeçalho padrão do carregador progressivo. Ela verifica se ainda há um GET a economizar quando o extrator consome o índice logo no início do arquivo.

## Resultados de 30 de dezembro de 2026

**Os ganhos não se somam.** Com o índice no fim, o integrado evita reabrir a mídia para ler o cabeçalho antes do primeiro salto. Com o índice na frente, o extrator continua lendo até completar a amostra de 94.447 bytes. Assim, após os 4.096 bytes iniciais ele volta a abrir a fonte antes de entregar a amostra. O primeiro pedido de reprodução passa do byte zero ao 4.096, mas continuam existindo dois GETs quando a ficha é adotada.

Medianas em milissegundos até a amostra de vídeo, em quatro rodadas por célula. [Resultados B](../remux.csv) e [resultados da integração](combinado.csv) incluem os saltos posteriores.

| Atraso por GET | Clique | B final | Integrado final | B frontal | Integrado frontal |
| --- | --- | ---: | ---: | ---: | ---: |
| 0 ms | Sem preparo | 8,50 | 8,96 | 6,79 | 7,17 |
| 0 ms | Adoção na abertura | 8,73 | 7,81 | 7,27 | 7,40 |
| 200 ms | Sem preparo | 626,03 | 634,79 | 213,52 | 213,77 |
| 200 ms | Adoção na abertura | 721,54 | 519,60 | 316,86 | 314,58 |
| 650 ms | Sem preparo | 1.979,19 | 1.978,64 | 664,63 | 664,29 |
| 650 ms | Adoção na abertura | 2.303,81 | 1.643,36 | 990,75 | 995,65 |

Sem preparo os dois leitores fizeram três GETs com índice final e um com frontal. Com adoção, de B para o integrado a quantidade passou de quatro para três com índice final e ficou em dois com frontal. A 650 ms, a mediana dos bytes escritos no socket até a amostra na adoção com índice frontal subiu de 114.688 para 131.072. Essa diferença equivale a um bloco do servidor e inclui bytes que o leitor pode descartar. No índice final ficou em 132.024 bytes nos dois leitores.

As 48 aberturas desta nova série e os 144 saltos para 17,25 s, 24,25 s e 47,25 s mantiveram o mapa, os bytes entregues, os PTS e os hashes das amostras de B. As faixas iniciais das buscas também conferiram. O teste cobre o padrão sintético de 48 s em HTTP local. Não extrapole estas diferenças para catálogos com arquivos distintos ou para a imagem na tela.

## Método

O [script](executar.sh) exige as duas bancadas já compiladas em pastas privadas, com a mesma amostra física. Ele valida os hashes dos dois leitores modificados e a igualdade dos cinco demais arquivos Kotlin de produção. O classpath carrega as classes da aplicação da revisão integrada, o servidor de arquivos físicos e o mesmo adaptador do Media3 1.8.0. O código da aplicação e os diretórios compilados ficam intactos.

Apenas o leitor mudou entre as duas séries de 48 aberturas e 144 saltos cada. As comparações entre leitores foram executadas em janelas consecutivas, sem intercalar B e a integração. Dentro de cada janela os dois layouts foram intercalados em TFFT e FTTF. Diferenças de poucos milissegundos são descritivas. O efeito mais robusto é a sequência de faixas pedidas. São medições até a amostra de vídeo, sem decoder e sem tela.

## Reprodução

Na raiz do projeto, prepare as duas bancadas.

```bash
umask 077
pasta=$(mktemp -d)
lab=tools/play-lab/promocao-android/matroska
bash "$lab/remux/preparar.sh" "$pasta/remux"
bash "$lab/prefixo/preparar.sh" "$pasta/integrado"
rev=2df47e742da4454b719df002759f78cd65287243
bash "$lab/../preparar.sh" "$pasta/produto" "$rev"
cp "$pasta/produto/common/"*.kt "$pasta/integrado/M/"
printf '%s\n' "$rev" > "$pasta/integrado/revisao.txt"
```

No host de ensaio execute os comandos abaixo com as pastas preparadas e o diretório deste script disponíveis. Use os [pré-requisitos do remux](../README.md) e JUnit 4.13.2 com Hamcrest Core 1.3 em cache.

```bash
bash "$pasta/remux/executar.sh" remux.csv
cp "$pasta/remux/source.mkv" "$pasta/integrado/"
bash "$pasta/integrado/executar.sh" testes
bash executar.sh "$pasta/remux" "$pasta/integrado" "$pasta/combinado.csv"
python3 -B comparar.py "$pasta/remux/remux.csv" "$pasta/combinado.csv"
```

O comando `python3 -B comparar.py ../remux.csv combinado.csv` revalida as duas séries arquivadas sem recompilar.
