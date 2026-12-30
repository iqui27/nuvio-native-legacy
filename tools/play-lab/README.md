# Laboratório local de início de vídeo

Rode a partir da raiz. Os ensaios são independentes. Os arquivos são temporários e os servidores escutam apenas em `127.0.0.1`. Nenhum teste usa conta, provedor real ou telemetria do app.

## Conferência sem aparelhos

O [roteiro de conferência](conferir-medicoes.sh) usa Bash e a biblioteca padrão do Python 3.10+. Ele lê as medições salvas e compara o [painel](../../docs/pesquisa/play-21-aparelhos/painel.html) com os dados. Não compila nem busca a mídia. Para mostrar as tabelas intermediárias, use `DETALHAR=1`.

```bash
bash tools/play-lab/conferir-medicoes.sh
```

## Áudio e legenda na retomada

A [matriz de faixas](faixas/README.md) troca a ordem das trilhas de 17 MKVs sintéticos. Ela confere os canais do áudio e o conteúdo das legendas em 34 controles, com e sem preferência manual. As duas formas de nomear uma faixa usam o mesmo material. A leitura de metadados e a medição na saída da TV são etapas distintas.

## MKV 4K com índice no fim

O [ensaio de leitura e extração no Android](mkv-4k/README.md) compara três revisões de `ParaleloDataSource`. Usa um arquivo virtual de 5,49 GB e o extrator Matroska do Media3. Verifica a mídia lida, os saltos até o índice, as amostras de áudio e vídeo e as recusas de respostas incoerentes.

O [controle de 4K na TCL](mkv-4k/tv/README.md) separa arquivo local, HTTP no aparelho e ponte. A [adoção no Android](promocao-android/matroska/integrado/README.md) mede o instante em que a reprodução assume o GET da ficha, inclusive com o corpo atrasado. Para mídia própria, o [ensaio de remultiplexação](promocao-android/matroska/remux/README.md) compara a posição do índice, os pacotes e os saltos de reprodução.

Quando não há preparo anterior, o [ensaio de salto do extrator](promocao-android/matroska/salto/README.md) compara reabrir a mídia e conservar uma conexão enquanto o leitor busca o índice. O [modelo de reserva 4K](reserva-4k/README.md) usa os prazos de cada pacote para estimar quanto precisa chegar antes da reprodução.

O [diagnóstico de reserva da C9](webos-reserva/README.md) relaciona posição, fim do intervalo, idade das notificações e bytes contíguos durante uma nova espera. Fica desativado no produto.

A [simulação do preparo webOS](webos-preparo/README.md) mede a reutilização de 256 bytes em um arquivo de identidade conhecida. A prova só vale depois de concluída a verificação na ficha.

A [matriz de prioridade](prioridade/README.md) compara antecipação e coleta completa em 24.192 combinações. Os [controles de retomada](retomada-qualidade/README.md) verificam qual link chega ao player quando uma fonte 4K falha. Ambos usam as rotinas de seleção de produção com respostas sintéticas.

A [retomada temporária de filmes](retomada-qualidade/temporaria/README.md) avaliou a procedência da escolha e a [espera de 150 ms](retomada-qualidade/temporaria/espera150/README.md). Os dados reprovam deixar de verificar a reserva para sondar uma 4K. As variantes só existem nas cópias de laboratório.

A [comparação com 100 ms para escolher](reserva100/README.md) testou 3.822 retomadas. Uma resposta 404 da HD não deve descartar uma 4K que já está a caminho. Esperar também atrasou a HD válida. O teste encerra na entrega da URL. As variantes permaneceram fora do produto.

O [teste do primeiro bloco](promocao-android/matroska/bloco/README.md) aplica um teto de banda compartilhado pelos pedidos. Mede quando há áudio e vídeo contínuos para 1, 1,5, 2,5 e 5 segundos. Os controles incluem respostas curtas, interrupção da leitura e devolução das quatro conexões.

A [prioridade do primeiro bloco](promocao-android/matroska/bloco/prioridade/README.md) preserva o tamanho dos pedidos e altera a ordem. As 104 sessões incluem a comparação com uma conexão de cada vez, respostas curtas e cancelamento. O verificador recompõe o resumo e as diferenças pareadas sem executar a JVM.

A [comparação dos tamanhos de bloco](promocao-android/matroska/bloco/tamanhos/README.md) repete a leitura com 4, 2 e 1 MiB. Há 108 sessões com 11,38 Mb/s e 36 com 49,19 Mb/s. A verificação compara trilhas, bytes, tempos de apresentação e hashes e separa a formação da reserva do instante da primeira amostra.

O [ensaio das janelas de leitura](promocao-android/matroska/bloco/janelas/README.md) confere 168 pares, 120 controles e seis aberturas pelo extrator. As duas propostas para intervalos de comprimento explícito não entraram em nenhuma dessas aberturas.

A [entrega em partes do mesmo bloco](promocao-android/matroska/bloco/partes/README.md) adiantou a reserva de 2,5 s nos 32 pares. Os 640 marcos e os controles de leitura curta foram conferidos. Em quatro pares houve uma solicitação especulativa extra. Variante isolada, sem ativação no app.

O [primeiro bloco em passos de 256 KiB](promocao-android/matroska/bloco/primeiro/README.md) acrescenta comparação de todos os bytes já entregues se faltar o final da resposta. O ganho de 986 ms até 2,5 s concentrou-se no arquivo de taxa regular. A CPU aumentou em 26 de 32 pares. A conferência recompõe as tabelas de 64 sessões e valida os 98 controles sem executar a JVM.

O [laboratório do TPK nativo](tizen-tpk/README.md) descreve a captura de vídeo no emulador. A [prova da duração de OK](../../docs/pesquisa/play-21-aparelhos/tizen-gestos/README.md) separa o instante em que o comando entra na fila daquele em que a ficha o processa. A [bateria de 32 cliques](../../docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/MEDICAO.md) mede a imagem e os 30 s seguintes na mesma abertura. O [controle do relógio](../../docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/relogio.md) separa a decisão de mostrar o vídeo do instante observado na tela.

A [comparação com a integração de 2.1](../../docs/pesquisa/play-21-aparelhos/tizen-integracao/README.md) inclui 32 cliques com dois provedores e 12 gestos com a correção ativa. As janelas de captura e os intervalos alinhados dos relógios podem ser conferidos sem o emulador.

Os [controles com uma fonte e na configuração padrão](../../docs/pesquisa/play-21-aparelhos/tizen-padrao/README.md) acrescentam 32 tentativas com as mesmas revisões. Em D, houve sete pares completos e uma falha de abertura. O cálculo de prazo conserva os oito cliques de cada versão.

## MP4, HLS e DASH em 4K

A [comparação de 432 aberturas](segmentos/README.md) usa os mesmos pacotes de vídeo e áudio em três apresentações. Mede início, retomada e o custo de preparar os índices. As [24 verificações de 30 s](segmentos/av.csv) separam a igualdade do vídeo, o alinhamento com o som e as lacunas de PCM. Todas rodam com filme sintético e origem local. A [bancada da inicialização no Android](promocao-android/init-adaptativo/fim/README.md) verifica separadamente a passagem do preparo para o extrator real de fMP4.

## MP4 e retomada

```sh
python3 tools/play-lab/startup.py --runs 3 --delay-ms 20
```

Requer Python 3.8+ e FFmpeg com `lavfi` e encoder `mpeg4`. Cria um vídeo sintético sem áudio de 24 s e move o índice para o início com [faststart](https://ffmpeg.org/ffmpeg-formats.html#mov_002c-mp4_002c-ismv), sem recodificar. Alterna a ordem dos casos. Cada resposta HTTP espera o atraso configurado e envia blocos de 32 KiB com ritmo nominal de 4 MiB/s por conexão.

A saída JSON registra o status HTTP e os bytes escritos pelo servidor em cada pedido. O tempo inclui a criação e o encerramento do processo FFmpeg. O quadro decodificado deve coincidir byte a byte com o do arquivo local no instante pedido. O script falha se divergir ou se uma origem com Range não decodificar. Para a origem que ignora Range, falhas de decodificação aparecem no JSON, fora da mediana de sucessos.

Amostra no Mac com FFmpeg 9.0.2 em 29/12/2026, três repetições por caso.

| Posição | Range | Índice no fim | Índice no início |
|---|---|---:|---:|
| 0 s | Sim | 101,49 ms | 77,79 ms |
| 12 s | Sim | 134,92 ms | 117,34 ms |
| 0 s | Ignorado | 0/3 sucessos | 56,91 ms |
| 12 s | Ignorado | 0/3 sucessos | 355,31 ms |

O índice no início ajudou nesses arquivos. Sem Range, alcançar 12 s ainda exigiu ler os dados anteriores. Estes tempos não medem clique, firmware, imagem na TV ou ganho do Nuvio.

## Renderização com o player do macOS

```sh
python3 -B tools/play-lab/render_mpv.py --runs 3 --delay-ms 20
python3 -B tools/play-lab/render_mpv.py --runs 6 --delay-ms 100
```

Requer macOS com contexto OpenGL, SDL2, libmpv e FFmpeg com libx264. O prefixo padrão é `/opt/homebrew`. Para outro prefixo, defina `NUVIO_DESKTOP_PREFIX`. O [ensaio](render_mpv.c) compila o [backend da aplicação](../../src/video_mpv.c) com saída de áudio nula, cria uma janela oculta e solicita o MP4 via HTTP local. A imagem sintética H.264 de 18 s em 1280 × 720 a 24 fps tem marca central vermelha no início e azul a partir de 10 s. A cópia com índice inicial usa remux, sem recodificação. O cliente alterna a ordem dos arquivos entre rodadas.

O relógio começa em `video_tocar` ou `video_tocar_retomada` depois da criação do player. `pixels_ms` termina com a leitura do pixel central da primeira imagem reconhecida pelo backend. `swap_ms` inclui a troca dos buffers. `tocando_ms` exige ainda estado de reprodução, resolução 1280 × 720 e posição entre 0,1 s antes e 1 s depois do alvo. O teste falha se a cor dessa primeira imagem estiver errada, se o player não retornar a resolução esperada ou se a posição não estiver na janela. Receber a dimensão do arquivo pode levar mais um ciclo após a imagem. Não se mede o tempo até o monitor exibir esse quadro.

Em 29/12/2026 passaram 36 aberturas completas em duas baterias. Todos os pedidos de vídeo receberam HTTP 206. O MP4 com índice no fim usou três pedidos por abertura. Com índice inicial, o início usou um e a retomada usou dois. O tempo até os pixels variou com o atraso imposto pelo servidor. [Amostras em CSV](../../docs/pesquisa/play-21-mpv.csv).

| Atraso por resposta | Posição | Pares | Índice no fim, p50 | Índice no início, p50 |
|---|---:|---:|---:|---:|
| 20 ms | 0 s | 3 | 411 ms | 348 ms |
| 20 ms | 12 s | 3 | 370 ms | 441 ms |
| 100 ms | 0 s | 6 | 589 ms | 392 ms |
| 100 ms | 12 s | 6 | 627,5 ms | 483,5 ms |

Menos requisições não garantem economia em toda abertura. Na retomada com 20 ms, o índice inicial teve mediana 71 ms pior. O teste cobre um arquivo progressivo completo e um player já inicializado. Os fluxos fragmentados do remux DTS usam outra estrutura. Nenhuma mudança de empacotamento é aplicada durante o Play.

## HTTP com TLS

```sh
python3 tools/play-lab/transport.py
```

Requer Python 3.8+, Caddy 2 e curl. Compara seis GETs por versão usando conexões novas, em ordem alternada. Confere [versão negociada e tempo até o primeiro byte](https://curl.se/docs/manpage.html#-w), status 206 e conteúdo exato de 64 KiB. A autoridade TLS é temporária. [Caddy não instala a raiz](https://caddyserver.com/docs/caddyfile/options#skip-install-trust) e só o curl do teste a recebe.

Na primeira máquina, com Caddy 2.11.9 e curl 8.14.1, HTTP/1.1 e HTTP/2 passaram. Aquele curl não anunciava HTTP/3. Na IBM, o mesmo script confirmou também HTTP/3 com Caddy 2.6.2 e curl 8.24.0. A [comparação com reuso](transporte/README.md) verificou 2.160 faixas em duas rodadas. A [análise por caminho do player](../../docs/pesquisa/play-transporte-21.md) explica a diferença entre o ensaio local e a entrega de imagem na TV.

## Estimativa de vazão do servidor

```sh
sh tools/play-lab/cmsd.sh
```

Usa o compilador C local, [StreamFit](../../src/streamfit.c) e [vazão](../../src/vazao.c) sem rede. A entrada simula o sinal `etp` de [CMSD](https://dashif.org/dash.js/pages/usage/cmsd.html), sem implementar o protocolo. Compara p20 local, média simples e menor estimativa para vídeo de 15 Mb/s. A última coluna do CSV é um futuro hipotético. O valor -1 indica dado ausente.

Nos seis cenários, a média foi otimista demais com Wi-Fi lento e o mínimo foi pessimista quando a estimativa do servidor ficou baixa. Sem observação local, o resultado permanece desconhecido. Os casos não alteram qualidade, seleção ou histórico do aplicativo.

## Próximo e Continuar

A [matriz de episódios](proximo-episodio/README.md) verifica o arquivo e a tela resultante em 276 situações. O [controle de custo](grupo/README.md) mede quantas vezes a seleção de grupo precisou consultar as regras. A [matriz de resolução](proximo-episodio/resolucao/README.md) cobre 1.232 rotas por revisão completa. As três verificações fazem parte de `conferir-medicoes.sh`. O [ensaio de preparo](proximo-episodio/preparo-4k/README.md) compara a revisão da lista em uso antes e depois de resolver e renovar o episódio em separado.

## Custo de montar a fila de recuperação

```sh
sh tools/play-lab/fila.sh f3a8bddb5
```

Requer o histórico Git local com a revisão indicada. O programa compila a função original de [fonteauto.c](../../src/fonteauto.c) e a atual com as mesmas opções. Primeiro compara a sequência inteira de índices para 360 entradas determinísticas. Se uma ordem divergir, a medição é interrompida. Depois alterna as implementações em cinco rodadas por tamanho. O CSV registra o hash da base e do arquivo de trabalho.

Amostra de 29/12/2026 no Mac com blob de trabalho `058b79a2d`. Os tempos representam a mediana do tempo de CPU por fila em milissegundos.

| Fontes | Base | Atual |
|---:|---:|---:|
| 64 | 0,0373 | 0,0080 |
| 128 | 0,2514 | 0,0259 |
| 256 | 2,1020 | 0,1154 |
| 512 | 15,3810 | 0,6440 |
| 1.024 | 118,0360 | 2,1340 |

O ganho vem de guardar os índices usados em vez de pesquisar a fila inteira a cada comparação. Listas curtas dispensam alocação e a falta de memória preserva o caminho anterior. O ensaio mede apenas a montagem da fila. Rede, cálculo de notas, regras de elegibilidade e player ficam fora do cronômetro.

## Busca parcial com add-ons locais

```sh
REPETICOES=5 NJOBS=2 bash tests/fontes_parcial.sh
REPETICOES=5 NJOBS=2 bash tests/fontes_parcial.sh --quadro > /tmp/ensaio-quadro.log &&
  python3 -B tools/play-lab/pares.py /tmp/ensaio-quadro.log
python3 -B tools/play-lab/test_pares.py
```

A [integração](../../tests/fontes_parcial.c) usa a busca, a lista, a política e o decisor de produção. O [servidor local](../../tests/fontes_parcial.sh) simula quatro respostas. Uma falha com HTTP 500, outra chega em 400 ms com 1080p, a fonte prioritária chega em 1.500 ms com 2160p e a última em 3.000 ms com 720p. O teste exige a mesma rota com busca parcial e completa. Num segundo cenário, há prioridade explícita para a resposta tardia e o app precisa esperá-la.

O modo `--quadro` requer FFmpeg e FFprobe. Ele gera um MP4 local sem áudio em 3840 × 2160 a 24 fps e valida o primeiro quadro decodificado contra a referência. O cronômetro começa com a busca e inclui a criação do subprocesso e a entrega dos pixels. Para validar a exibição, medir o renderizador nativo e conferir o painel físico. Separe os ensaios de arquivos sob controle da equipe das origens externas em que o app não decide onde fica o índice.

O [analisador de pares](pares.py) aceita o arquivo de saída ou a entrada padrão. Use `--json` para obter os tempos individuais e as diferenças de cada rodada. A mediana de economia é calculada sobre essas diferenças. O script mostra também as rodadas em que antecipar foi mais lento. Ele recusa sequências truncadas, campos duplicados, tempos incoerentes e tamanhos de quadro inesperados. A comparação dos pixels acontece no teste em C, antes que ele imprima cada linha.

A soma de `ffmpeg_ate_4kib_ms` e `restante_yuv_ms` corresponde a `ffmpeg_ate_quadro_ms`. A primeira parte começa antes da criação do processo e termina quando a aplicação recebe 4 KiB de pixels decodificados. A segunda mede até completar o quadro. O primeiro trecho inclui HTTP, inicialização e decodificação. O segundo pode incluir trabalho do FFmpeg e espera pelo processador. A referência temporal não é a chegada dos primeiros bytes HTTP. As capturas anteriores à divisão continuam válidas separadamente.
