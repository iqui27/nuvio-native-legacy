# Verificação independente do Play na IBM e dos gestos TPK

Em 30 de dezembro de 2026, a bancada Linux ARM64 comparou a busca completa e a busca antecipada e reproduziu os atrasos de leitura do controle. Os ensaios usaram mídia sintética e eventos controlados. Nenhum deles mede a hora em que a tela de uma TV acende ou o som sai dos alto-falantes.

## Primeira imagem 4K decodificada

Na revisão `b266012ce8959882c67b19ae443c5b64a5b77099`, a mediana do início da busca até a leitura do primeiro quadro completo caiu de **3.177 ms para 1.651 ms**, redução de **48,0%**. A mediana das economias calculadas dentro de cada par foi **1.505 ms**. São três repetições locais, sem estimativa para tráfego externo ou para o percentil 95.

| Par | Busca completa (ms) | Antecipada (ms) | Economia no par (ms) | Dados iguais no quadro |
| --- | ---: | ---: | ---: | ---: |
| 1 | 3.183 | 1.726 | 1.457 | 12.441.600 bytes |
| 2 | 3.145 | 1.640 | 1.505 | 12.441.600 bytes |
| 3 | 3.177 | 1.651 | 1.526 | 12.441.600 bytes |

O cenário de `tests/fontes_parcial.sh --quadro` combinou quatro provedores sintéticos. Rapido devolveu duas opções 1080p em 400 ms, Lento devolveu uma 4K em 1.500 ms, Quebrado falhou com HTTP 500 e Tardio devolveu uma 720p em 3.000 ms. A antecipação escolheu a mesma fonte 4K de índice 2 antes do retorno da 720p. As duas rotas buscaram o mesmo MP4 H.264 sem áudio, de 3.840 × 2.160 a 24 fps com índice no início, tamanho de 7.142.377 bytes e leitura parcial HTTP 206.

A mediana da decisão caiu de 3.026 para 1.527 ms. O tempo de decodificação pelo FFmpeg variou entre 115 e 187 ms. O teste conferiu todos os bytes do primeiro quadro YUV. A equivalência do restante do vídeo, a qualidade do áudio e a apresentação no painel ficam fora da medição. Três pares adicionais passaram com ASan e UBSan. Os tempos instrumentados ficaram fora da tabela.

O CSV `ibm-integracao-b266012ce.csv` preserva seis leituras e as etapas observadas. O início do processo, registrado em `spawn_ms`, está incluído em `ffmpeg_ate_quadro_ms`. A soma de `ffmpeg_ate_4kib_ms` e `restante_yuv_ms` recompõe esse intervalo.

## Seleção e recuperação de fontes

A revisão `8607a675daa37c8968b30496e955169f6618929e` passou nos 31 roteiros listados em `play-31.txt`, tanto em execução normal quanto com ASan e UBSan. Vinte e três roteiros aceitaram instrumentação nativa. O compilador recebeu as opções diretamente para `fonteauto`, `fonteia`, `inicio_trilhas`, `player_foracache`, `player_vod_parado`, `playinicio`, `redefit` e `stalker_scheduler`. O arquivo `play-tsan.txt` registra três verificações adicionais com TSan.

A cobertura inclui 96 casos na decisão de troca e 16 integrações em `troca_fonte_app`, sendo 12 MP4 e quatro HLS. As listas mostram o nome do ensaio e o código de saída. Elas cobrem a seleção exercitada na VM. O conjunto completo de verificações de todas as plataformas continua dependendo dos respectivos ambientes.

## OK curto e longo na ficha TPK

O ensaio de `db53729c1ed432ff53681876c4754f0888e6f4dc` usa o tradutor de teclas e a ficha de produção com `NV_TPK`, depois com `NV_TPK` e `NV_TPK40`. O suporte ao restante do aplicativo vem do Linux. A ficha recebe um filme sem retomada, com a ação primária em foco. O ensaio controla a marca SDL da chegada à fila e o relógio do despacho em separado, então verifica os pedidos de Play e de Fontes. Os eventos são sintéticos e reproduzem a sequência observada no emulador.

| Código de produção | TPK | TPK40 | Total em modo normal | Total com ASan, UBSan e detecção de vazamentos |
| --- | ---: | ---: | ---: | ---: |
| `8607a675d` | 8/11 | 8/11 | 16/22 | 16/22 |
| `109b50a74` | 11/11 | 11/11 | 22/22 | 22/22 |

- No caso G49LC, as marcas na fila foram 1.000 e 1.013 ms. Os despachos em 1.005 e 2.038 ms fizeram a versão antiga interpretar 1.033 ms e abrir Fontes. A correção pediu Play. Os 13 ms entre marcas não representam a duração física do toque.
- Uma soltura de tecla diferente não deve concluir a ação armada. A correção classificou corretamente a soltura posterior da tecla original.
- Um comando de 700 ms processado com 1 ms de intervalo voltou a abrir Fontes. Os limites normais de 699 e 700 ms, repetição, ausência de marcas, perda de foco, cancelamento e o gesto seguinte passaram nas duas versões.

Em Linux com SDL2, SDL2_image, SDL2_ttf, GLESv2, EGL e zlib, use `bash tests/okprimario_tpk.sh` e `SANITIZE=1 bash tests/okprimario_tpk.sh`. Para comparar os dois pontos, mantenha os mesmos dois arquivos `tests/okprimario_tpk.c` e `tests/okprimario_tpk.sh` de `db53729c1` nas duas referências de produção. O ensaio tem seu próprio ponto de entrada. A asserção anterior de `tests/detail21.c` sobre a quantidade de botões permaneceu intacta e fora desta contagem.

Cada `okprimario-*.txt` guarda as linhas de alvo e os resultados na ordem de execução. O conteúdo foi idêntico nas execuções normal e instrumentada da respectiva revisão. As 12 verificações auxiliares de gesto no host e nas duas variantes TPK, foco com tecla ou toque e preparo do trailer passaram. Em `gestos-12.txt`, o sufixo 0 representa execução normal e o sufixo 1 representa a instrumentada.

## Identidade dos dados

Os arquivos de referência foram verificados individualmente por SHA-256. Cada soma do manifesto usa as linhas ordenadas pelo caminho relativo, com o hash hexadecimal do arquivo, dois espaços, o caminho relativo e fim de linha LF. Os conjuntos TPK incluem os dois arquivos do ensaio. A segunda referência inclui também os roteiros auxiliares.

| Conjunto | Arquivos | SHA-256 do manifesto |
| --- | ---: | --- |
| 4K `b266012ce` | 1.701 | `4309628c85e974f61058159df1550248a2f74d9644543d8baf46d2af737bbb71` |
| Recuperação `8607a675d` | 837 | `f3c660ab36ebcaef984c6d9f9452885a790798d5632d5390b61397e989a8a883` |
| Ficha anterior `8607a675daa37c8968b30496e955169f6618929e` | 1.696 | `44ce0f7966162f6ceaca5aa0cc798874e64cde7af1eb10da423c70a53bf00778` |
| Ficha corrigida `109b50a74123491bd91ed7ccf4dde1e9703acdff` | 1.703 | `041f25ab32a30227ea6bfc5e85b62d15fde5c8c2c222a73eb0ad7676d3f5b83d` |

O arquivo `SHA256SUMS` cobre esta nota e os seis arquivos de resultados. A conferência é feita com `shasum -a 256 -c SHA256SUMS` dentro da pasta.
