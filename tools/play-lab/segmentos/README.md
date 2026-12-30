# 4K no primeiro quadro e na retomada

30/12/2026 · Linux ARM64 na VM IBM · FFmpeg 8.0.1 · origem HTTP sintética isolada

**Começar do zero e voltar a um ponto do filme pedem ações diferentes.** No início, o maior ganho foi evitar pedidos repetidos e preparar os índices. Na retomada, importou a distância entre o ponto desejado e o começo do trecho solicitado. Os testes só alteraram a bancada. A origem e a pilha de reprodução do produto continuam inalteradas.

A [série principal](PROTOCOLO.md) teve 300 aberturas e a [série de inicialização](INICIALIZACAO.md) teve 132. As 432 produziram o quadro completo esperado, verificado por SHA-256. O filme de 48 s tem H.264 SDR 3840 × 2160, 24 fps, AAC estéreo a 48 kHz e uma qualidade. MP4 com índice inicial, HLS e DASH usaram os mesmos pacotes. Cada grade usa os mesmos fragmentos fMP4 para os dois manifestos. O [empacotador DASH do FFmpeg](https://ffmpeg.org/ffmpeg-formats.html#dash-2) também gera as listas HLS.

O relógio vai da criação do processo até chegar o último byte do primeiro quadro YUV420p. Ele inclui a entrega de 12.441.600 bytes ao programa de teste. O quadro local obtido pela busca teve de coincidir com a decodificação sequencial independente. Essa medição não usa tela, alto-falante, controle remoto, renderizador da TV ou seleção automática de bitrate. A saída de áudio foi desativada na bateria de tempo. A qualidade sonora precisa de verificação separada.

## Onde vale encurtar o segmento

Em cada célula, dez pares. A origem adicionou 40 ou 300 ms antes de cada resposta e limitou todas as conexões juntas a 8 MiB/s. As colunas de duração medem medianas em segundos. A diferença é a mediana de 2 s menos 6 s em cada par, em milissegundos. O MP4 é um controle com a mesma busca. Não há uma competição entre serviços comerciais.

| Espera por GET | Posição | MP4 | HLS 6 s | HLS 2 s | Dif. HLS | DASH 6 s | DASH 2 s | Dif. DASH |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 40 ms | 0 s | 0,215 | 1,131 | 1,128 | −2 ms | 0,708 | 0,694 | −12 ms |
| 40 ms | 10,5 s | 0,394 | 2,392 | 1,270 | −1.121 ms | 1,777 | 0,814 | −964 ms |
| 40 ms | 12,5 s | 0,396 | 1,271 | 1,269 | −3 ms | 0,827 | 0,819 | −8 ms |
| 300 ms | 0 s | 0,474 | 3,974 | 3,973 | −2 ms | 2,374 | 2,363 | −9 ms |
| 300 ms | 10,5 s | 0,918 | 5,061 | 4,092 | −970 ms | 3,455 | 2,485 | −968 ms |
| 300 ms | 12,5 s | 0,917 | 4,099 | 4,099 | +3 ms | 2,501 | 2,492 | −8 ms |

Em 10,5 s, o leitor solicitou o fragmento 6 da grade curta, iniciado em 10 s, e o 2 da longa, iniciado em 6 s. A grade curta venceu nos 40 pares, nas duas ordens. Em HLS com atraso de 300 ms, a mediana dos bytes escritos pelo servidor caiu de 15.403.987 para 7.445.621. Em 12,5 s, os dois destinos começam em 12 s. As diferenças ficaram abaixo de 12 ms nesse ponto e no início. Bytes escritos incluem dados adiantados que o processo pode dispensar.

A grade de acesso aleatório do vídeo foi mantida a cada 2 s. A [especificação de HLS para Apple](https://developer.apple.com/streaming/hls-authoring-specification-for-apple-devices.html) recomenda esse intervalo para quadros IDR, exige IDR no começo do segmento e recomenda duração alvo de 6 s. A grade de 2 s é uma experiência. Este teste não certifica conformidade com toda a especificação.

## Quanto custa preparar antes do clique

Um controle separado examinou a busca explícita em zero usada no ensaio acima. Manter o processo sem esse salto evitou três GETs em HLS, de 12 para 9, e dois em DASH, de 7 para 5. No MP4 direto houve um GET nas duas rotas. A mediana pareada da antecipação foi de 911–912 ms em HLS e 617–623 ms em DASH, com 300 ms de atraso por resposta. O efeito é específico deste leitor. No [NvPlayer do Android](../../../android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt), a partida comum do início já usa `C.TIME_UNSET`. Uma busca de retomada real continua necessária.

O preparo posterior baixa apenas os metadados da própria apresentação. O HLS pede o manifesto principal, as duas listas de mídia e as duas inicializações indicadas por [EXT-X-MAP](https://www.rfc-editor.org/rfc/rfc8216.html#section-4.3.2.5). O DASH pede o MPD e as duas inicializações. Os pares de listas e de inicializações podem chegar em paralelo. A memória é privada da tentativa. O servidor verifica cada resposta antes de entregá-la dessa memória. Nenhum fragmento com quadros de vídeo é requisitado na preparação.

Seis repetições de cada opção. O campo **Após** supõe que a ficha já ficou aberta pelo tempo de preparo. A **Soma** inclui a preparação inteira. Ela é a mediana das somas individuais. A última coluna mostra quanto seria desperdiçado se a pessoa desistisse após preparar, sem contar os cabeçalhos.

| Perfil | Posição | Direto | Preparo | Após | Soma | Até 2 s após preparo | GETs e bytes prévios |
|---|---:|---:|---:|---:|---:|---:|---:|
| HLS 2 s | 0 s | 3,063 s | 908 ms | 1,564 s | 2,472 s | 6/6 | 5 · 6.692 B |
| HLS 6 s | 0 s | 3,062 s | 907 ms | 1,560 s | 2,467 s | 6/6 | 5 · 3.620 B |
| DASH 2 s | 0 s | 1,744 s | 604 ms | 0,845 s | 1,449 s | 6/6 | 3 · 3.739 B |
| DASH 6 s | 0 s | 1,750 s | 604 ms | 0,852 s | 1,456 s | 6/6 | 3 · 3.594 B |
| HLS 2 s | 10,5 s | 4,101 s | 907 ms | 2,285 s | 3,192 s | 0/6 | 5 · 6.692 B |
| HLS 6 s | 10,5 s | 5,050 s | 907 ms | 3,249 s | 4,155 s | 0/6 | 5 · 3.620 B |
| DASH 2 s | 10,5 s | 2,480 s | 605 ms | 1,580 s | 2,186 s | 6/6 | 3 · 3.739 B |
| DASH 6 s | 10,5 s | 3,452 s | 604 ms | 2,533 s | 3,138 s | 0/6 | 3 · 3.594 B |

Preparar não garante menos bytes. Na partida do HLS de 2 s houve nove GETs de origem com e sem preparo. O servidor escreveu 4.692.281 bytes na mediana direta e 4.725.049 com preparo. Houve sobreposição de parte das esperas. Quando o clique chega cedo, não condicionar o início ao fim de uma busca especulativa.

A abstração [PreloadManager do Media3](https://developer.android.com/media/media3/exoplayer/preloading-media/preloadmanager/concepts) é uma referência de integração. Confirmar com o extrator da plataforma se o trabalho anterior é adotado. Limitar qualquer piloto a conteúdo permitido. Revalidar recurso, perfil, autenticação, faixa, validade, versão do manifesto e restrições de cache, inclusive [no-store](https://www.rfc-editor.org/rfc/rfc9111.html#section-5.2.2.5). O laboratório conhece exatamente os arquivos imutáveis. As cargas reais podem mudar de servidor, token, episódio, idioma ou apresentação.


## Onde a imagem certa ainda engana

O [controle de qualidade](QUALIDADE.md) decodificou 30 s de som e vídeo juntos a partir das mesmas entradas locais. O [framehash](https://ffmpeg.org/ffmpeg-formats.html#framehash-1) identificou cada bloco de PCM estéreo e cada quadro YUV. A comparação de sequência usa o SHA-256 da concatenação ordenada dos hashes dos blocos completos de cada faixa. Os tempos ficam em unidades de 1/48.000 s. A janela começa no primeiro bloco **de cada faixa**. A diferença entre os dois inícios aparece separadamente em [av.csv](av.csv).

| Empacotamento e leitura | Aberturas | Sequência de vídeo igual ao MP4 | Lacunas de áudio por abertura | Amostras ausentes em 30 s |
|---|---:|---:|---:|---:|
| MP4 | 4 | 4/4 | 0 | 0 |
| HLS 2 s e 6 s | 8 | 8/8 | 0 | 0 |
| DASH 2 s | 4 | 4/4 | 14 a 15 | 14.336 a 15.360 |
| DASH 6 s | 4 | 4/4 | 4 a 5 | 4.096 a 5.120 |

Em cada conjunto de quatro, houve início direto, busca explícita em zero e retornos a 10,5 e 12,5 s. Nos 20 casos, todos os 720 quadros completos coincidiram com o MP4 do mesmo ponto e a cadência foi preservada. O HLS coincidiu também no PCM ao começar do zero. Na retomada com HLS, o início do vídeo ficou 1.023 unidades depois do áudio, cerca de 21,3 ms. O primeiro bloco e a sequência de som diferiram. Comparar blocos não mede audibilidade nem identifica sozinho a causa da diferença.

Os pacotes comprimidos conferiram nas duas grades de 48 s. Os dados laterais de descarte chegaram de formas distintas. MP4 e HLS apresentaram uma única indicação inicial. Em DASH apareceram 24 indicações na grade de 2 s e oito na grade de 6 s. Cada lacuna da saída PCM mediu 1.024 amostras. A soma das ausências no DASH de 2 s chegou a 320 ms por janela. Isso descreve esta combinação de empacotador e leitor. Não é uma falha universal de DASH, nem um relato de silêncio ouvido na TV.

**Retirar todas as listas de edição foi reprovado.** Nos quatro controles adicionais de início direto, `-format_options use_editlist=0` conservou os pacotes e tirou as lacunas. Mudou o primeiro bloco PCM e esticou o primeiro intervalo do vídeo de 2.000 para 3.027 unidades. Todos ainda tiveram o primeiro quadro correto e 720 inícios de quadro. Só 719 quadros terminaram dentro da janela de 30 s. A diferença no hash acumulado nesse caso decorre também do recorte e não comprova alteração de pixels. A [descrição do atraso inicial do AAC](https://developer.apple.com/documentation/quicktime-file-format/appendix_g_audio_priming_handling_encoder_delay_in_aac) explica por que o começo da faixa exige cuidado.

Há outro limite no fim do arquivo. A [contraprova de duração](fim.csv) compara o áudio de filmes de 24, 36 e 48 s em leitura conjunta e isolada. Na cópia de 36 s, o FFprobe lendo as duas faixas deixou de relatar o último pacote AAC de 310 bytes em ambos os DASH. Lendo só áudio, viu os 1.689 pacotes. Os outros 28 controles tiveram a sequência completa. A série de tempo foi feita com o filme de 48 s.

**Decisão.** Medir primeiro o aproveitamento dos índices da apresentação selecionada pelo player real. Para conteúdo próprio, alinhar os pontos de acesso e ensaiar a busca perto e longe da fronteira de segmento. Verificar a primeira palavra, a posição, a continuidade do PCM, a legenda e a apresentação HDR com o mesmo arquivo. Nenhum resultado autoriza migrar todo o catálogo para DASH, retirar listas de edição ou abrir outra qualidade.

## Conferir sem acessar a rede

A partir de `tools/play-lab/segmentos`, com Python 3.10 ou superior, os três comandos leem apenas os dados registrados. O conjunto inclui [metadados e quadros de referência](midia.json), [aberturas](aberturas.csv), [GETs](pedidos.csv), [inicialização](inicializacao.csv), [GETs da segunda série](http.csv), [pares](resumo.csv) e [dados de qualidade por abertura](av.jsonl). Os arquivos de mídia não entram no repositório.

```sh
python3 -B -E conferir.py
python3 -B -E conferir_av.py
python3 -B -E test_segmentos.py
```

## Repetir o ensaio em máquina de teste

Usar um diretório privado novo e FFmpeg e FFprobe da mesma versão com libx264 e AAC. Reservar um núcleo e rodar com baixa prioridade. A origem escuta apenas em loopback. Os tempos, a quantidade de bytes adiantados e os hashes da mídia gerada podem mudar entre ambientes. Os verificadores da nova série usam a própria referência da execução. Os testes de regressão acima se referem aos registros desta edição.

```sh
set -eu
umask 077
dir=$(mktemp -d)
python3 -B -E preparar.py "$dir/filme" > "$dir/midia.json"
python3 -B -E medir.py "$dir/filme" "$dir/midia.json" "$dir/principal"
python3 -B -E inicializacao.py "$dir/filme" "$dir/midia.json" "$dir/inicial"
python3 -B -E fim_audio.py "$dir/fim.csv" --reusar-48 "$dir/filme"
python3 -B -E qualidade.py "$dir/filme" "$dir/av.jsonl"
cp "$dir/principal/"*.csv "$dir/inicial/"*.csv "$dir/"
python3 -B -E conferir.py "$dir" --gerar
python3 -B -E conferir_av.py "$dir" --gerar
printf '%s\n' "$dir"
```
