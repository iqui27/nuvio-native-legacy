# Quando cabem o primeiro quadro em 2 s e os 30 s seguintes sem pausa?

Com vazão útil constante de **36 Mb/s**, um fluxo uniforme de **52 Mb/s** precisa
de **51 MB úteis antes do clique**. Em 32 s chegam 144 MB e a reprodução de
30 s exige 195 MB. Com 4 MiB já prontos, ainda seria preciso aguardar 12,402 s
desde o clique, mesmo sem outros atrasos.

Os valores de 23 e 36 Mb/s representam os extremos informados para a entrega.
As taxas de 49,46 e 52 Mb/s representam demandas declaradas. O ensaio mede
os arquivos sintéticos e **simula** a entrega. Não contém medição de rede,
decoder, áudio, compositor ou tela de TV.

## Quanto precisa estar disponível antes do clique

| Vazão útil | Demanda constante de 49,46 Mb/s | Demanda constante de 52 Mb/s |
| --- | ---: | ---: |
| 23 Mb/s | 93,475 MB | 103 MB |
| 36 Mb/s | 41,475 MB | 51 MB |
| 52 Mb/s | 0 MB | 0 MB |
| 80 Mb/s | 0 MB | 0 MB |

O piso uniforme supõe dados divisíveis e ignora cabeçalho e variação por quadro.
Nele, a reserva mínima é `máx(0, 30 × demanda − 32 × vazão) / 8` em MB.
Com demanda e entrega iguais, um início em 2 s deixa 2 s de conteúdo de
reserva. Qualquer consumo dessa reserva exige vazão maior para recuperá-la.

## O primeiro quadro e a primeira cena têm prazos diferentes

No AVC variável, 371.241 bytes bastam para trazer o cabeçalho e o primeiro
quadro. A 36 Mb/s, isso consome cerca de 83 ms. Para mostrar sem interrupção
a primeira cena de 120 quadros são necessários 2,387 s de antecedência.
A coluna de 30 s inclui a primeira cena. Cada tempo é contado desde o clique.

| Entrega em Mb/s | Chegada do 1º quadro | Iniciar 5 s contínuos | Iniciar 30 s contínuos | Idem com 1 MiB | Idem com 4 MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| 23 | 130 ms | 6,491 s | 38,516 s | 38,151 s | 37,057 s |
| 36 | 83 ms | 2,387 s | 13,819 s | 13,586 s | 12,887 s |
| 52 | 58 ms | 0,214 s | 0,781 s | 0,620 s | 0,136 s |
| 80 | 38 ms | 0,121 s | 0,121 s | 0,084 s | 0,084 s |
| 52 com interrupção | 58 ms | 0,214 s | 4,781 s | 4,620 s | 4,136 s |
| 80 caindo a 23 | 38 ms | 0,121 s | 26,125 s | 25,760 s | 24,666 s |

A interrupção zera a entrega entre 6 e 10 s após o clique. A queda começa em
80 Mb/s e passa a 23 Mb/s aos 5 s. Esses relógios continuam correndo durante a
espera. Quando há preparo, os primeiros 1 ou 4 MiB do **mesmo arquivo** estão
disponíveis no instante zero. Ambas as reservas já cobrem o primeiro quadro.
A 52 Mb/s uniformes, 1 MiB compra apenas 161 ms de conteúdo e 4 MiB, 645 ms.

A 52 Mb/s constantes, os 0,781 s deixam até 1,219 s de folga no prazo de
início do AVC variável. No instante mais apertado, o orçamento de entrega
ainda cobre 7,924 MB além do exigido se o vídeo começar em 2 s. Essa folga
é teórica. Uma interrupção de quatro segundos a transforma em um déficit de
18,076 MB. A entrega de 52 Mb/s também fica abaixo da média deste trecho.
Um resultado favorável em 30 s não garante a reprodução inteira.

## Vazão constante mínima para começar aos 2 s

| Demanda | Sem preparo | Com 1 MiB | Com 4 MiB |
| --- | ---: | ---: | ---: |
| Uniforme a 49,46 Mb/s | 46,369 | 46,107 | 45,321 |
| Uniforme a 52 Mb/s | 48,750 | 48,488 | 47,702 |
| AVC variável | 49,364 | 49,094 | 48,297 |
| AVC com controle VBV de 52 Mb/s | 49,620 | 49,356 | 48,567 |

Vazões em Mb/s arredondadas para cima a 0,001. Um MB vale 1.000.000 bytes
e um MiB vale 1.048.576 bytes. A taxa é de dados úteis recebidos. Sem medir
o custo de busca, conexão e início de decodificação no aparelho, estes
limites servem para excluir tentativas inviáveis e orientar a próxima medição.

## Dados medidos e modelo

Foram gerados dois MP4 sintéticos com o mesmo padrão animado, em AVC 3840 ×
2160 a 24 fps, SDR BT.709, 32 s, sem áudio. A faixa ciano desaparece aos 5 s.
Cada arquivo tem 768 quadros e cortes em quadros-chave aos 5 e 30 s. Os dois
preservam a mesma sequência de PTS e DTS. Cada perfil de rede lê os mesmos
bytes de cada arquivo. As duas codificações têm cargas e qualidade próprias.

| Arquivo | Alvo do encoder | Média medida em 30 s | Mínimo e máximo por segundo inteiro |
| --- | ---: | ---: | ---: |
| `vbr` | 49,46 Mb/s | 52,430 Mb/s | 49,316 a 59,929 Mb/s |
| `vbv52` | 52 Mb/s com CBR e VBV | 52,717 Mb/s | 48,906 a 61,804 Mb/s |

As médias são das cargas dos pacotes. O verificador confirmou 52.000.000 bits/s
e modo CBR no cabeçalho AVC de `vbv52`. Mesmo nesse modo, pacotes individuais
variam e o buffer do encoder permite oscilações. O controle matemático
`fluido_52` consome exatamente 52 Mb/s.

O [ffprobe](https://ffmpeg.org/ffprobe.html#Main-options) fornece a posição,
o tamanho, o [prazo de decodificação e o instante de apresentação](https://ffmpeg.org/doxygen/trunk/structAVPacket.html)
de cada pacote. O MP4 usa [faststart](https://ffmpeg.org/ffmpeg-formats.html#mov_002c-mp4_002c-ismv)
e um único fluxo contíguo. Para cada pacote, `B = posição + tamanho` inclui
todo o prefixo necessário, na ordem do arquivo. Com `P` bytes preparados,
`A(B − P)` é o tempo até a chegada desse volume desde o clique, ou zero
se ele já estiver pronto. A espera mínima antes da apresentação é o maior
valor de `A(B − P) − DTS`, limitado abaixo por zero. A vazão constante
necessária é o maior `8 × (B − P) / (2 + DTS)` em bits por segundo.

A linha do tempo usa PTS inicial zero e DTS inicial de −2/24 s. Os 84 ms
nas condições com muitos bytes prontos vêm da antecedência do DTS, sem
pré-decodificação. O piso adicional por PTS admite decodificação instantânea
até a apresentação e mantém a ordem dos bytes. Nenhuma amostra é descartada
ou alterada para cumprir o prazo. O modelo supõe leitura sequencial,
transferência contínua enquanto há demanda, memória suficiente e ausência
de RTT, redirecionamentos, DRM ou disputa de rede.

A [tabela completa](limites.csv) reúne 24 combinações. Os campos de tempo
estão em ms, arredondados para cima. `saldo_min_0_B` é a menor diferença
entre capacidade de entrega e demanda em bytes sem preparo, iniciando em
2 s. `preparo_min_B` é o déficit a cobrir antes do clique. A partir de 4 MiB,
`espera_extra_4MiB_ms` indica a espera além dos 2 s se a rede seguir o perfil.
`preparo_extra_4MiB_ms` indica a alternativa de antecipar mais bytes antes
do clique, supondo a vazão inicial durante esse período. Os tempos são
alternativas e não se somam. No modelo uniforme, o campo do primeiro
quadro fica vazio porque não existem pacotes discretos.

## Reprodução

Execute em uma pasta privada de uma máquina de teste com Bash, Python 3.10+,
FFmpeg com libx264 e o filtro `trace_headers`, FFprobe e sha256sum. O gerador usa um fio de codificação
por vez e prioridade baixa. Os arquivos MP4 ficam no diretório temporário.

```bash
umask 077
pasta=$(mktemp -d)
python3 -B -m unittest -v test_reserva.py
bash gerar.sh "$pasta/amostras"
python3 -B reserva.py "$pasta/amostras" "$pasta/limites.csv"
python3 -B verificar.py "$pasta/amostras" "$pasta/limites.csv"
diff -u limites.csv "$pasta/limites.csv"
```

O verificador recalcula os saldos com aritmética inteira, confirma os hashes
e testa se cada prazo funciona no ms publicado e falha um ms antes.
A referência usou FFmpeg e FFprobe 8.0.1-3ubuntu2 e Python 3.14.4. Outras
versões do encoder podem alterar a distribuição de bytes. Compare os hashes
em `amostras/somas.txt` antes de atribuir uma mudança ao modelo.

| Arquivo | SHA-256 da referência |
| --- | --- |
| `vbr.mp4` | `a945294e389b1abce692c2689f3a5623d790a700cd1c5f07c5cf17e3bd292e06` |
| `vbv52.mp4` | `bf837e91b0977c86159fc903dc26a19d31fd135716452766eaebdff4bf799671` |
