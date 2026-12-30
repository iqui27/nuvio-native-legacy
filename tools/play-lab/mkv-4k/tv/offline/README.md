# Controle de vídeo local 4K na TCL

Este APK executa uma sessão por OK sem acessar a rede. Não lê links, perfis,
dados de outros aplicativos nem parâmetros de lançamento. Os quatro vídeos
sintéticos são arquivos internos do APK, armazenados sem compactação ZIP
e lidos pelo mesmo `AssetDataSource` do Media3 1.8.0. Cada tentativa cria
um `ExoPlayer` padrão e uma `SurfaceView` novos. O áudio é AAC-LC estéreo
silencioso de 48 kHz e o volume do player é zero.

## Reprodução da compilação

Trabalhe em uma cópia privada e descartável da receita, fora do Git. O ensaio
usa JDK 17, Android SDK 35, Build Tools 35.0.0, Python 3, FFmpeg com libx264 e
libx265 e FFprobe. A montagem requer o cache Gradle 8.9 da aplicação com AGP
8.7.3 e Kotlin 2.0.21. O Gradle é executado em modo offline.

```bash
umask 077
bash prepare-media.sh
bash package.sh
```

O primeiro script cria a amostra base com `generate.sh` do laboratório HTTP.
O segundo executa `verify_media.py`, compila a variante release, assina o APK
com chave descartável e valida o resultado com `sign.py`. Os nomes dos arquivos
de saída são `media.json` e `PlayLab-4k-local-release.apk`. O verificador compara
os quatro assets do APK com os arquivos verificados antes da compilação.
Recusa permissões, exportações adicionais e mídia compactada em ZIP.

Os scripts não instalam, desinstalam, abrem nem enviam teclas para aparelhos.
A chave não é reutilizável. O identificador `space.nuvio.playlab.ab301226`
é exclusivo do laboratório. Esta variante tem `versionCode=2` e atividade
`.LabActivity`.

## Ordem de teste

Cada arquivo tem 48 segundos, 1.152 quadros 3840 × 2160 a 24 fps, cor SDR
e matriz BT.709. A cada bloco de oito tentativas, os quatro casos se repetem
em ordem inversa.

| Tentativas | Identificador | Condição |
| --- | --- | --- |
| 1 e 8 | `avc_mkv` | AVC High 5.1 no contêiner MKV da bancada anterior |
| 2 e 7 | `hevc_mkv` | HEVC Main em MKV a partir do mesmo padrão |
| 3 e 6 | `avc_mp4` | Cópia direta dos fluxos do primeiro MKV, com `moov` antes de `mdat` |
| 4 e 5 | `avc_nob_mkv` | AVC em MKV com `-bf 0` e sem reordenação |

O controle MP4 isola a troca do contêiner. Os ensaios HEVC e AVC sem
quadros B exigem novas codificações. A distribuição dos bytes e a complexidade
do fluxo mudam. Nenhum desses resultados autoriza inferir equivalência visual
entre encoders. A seleção de idioma, o HDR, a rede pública e o áudio audível
ficam fora do ensaio.

## Cronologia da sessão

A tag é `PlayLab4K`. O aplicativo entra em `event=idle` ao abrir. Cada OK com
foco e sem outra sessão ativa inicia o cronômetro no `KeyEvent.eventTime`.
São registrados `ok`, `state`, `size`, `frame`, seis eventos `window` aos
5, 10, 15, 20, 25 e 30 segundos após `frame`, e `finish` aos 33 segundos.
A sessão também termina ao perder a atividade, receber erro ou exceder
20 segundos sem o primeiro quadro. O aplicativo retorna a `idle` e aguarda
novo OK.

A primeira passagem pode ser feita só com os logs de bancada. A seguinte
pode incluir a medição do compositor para detectar custo da instrumentação.
No caso de diferenças relevantes, alterne a instrumentação em novos blocos
de oito. Não use servidor HTTP ou encaminhamento de portas.

## Campos e interpretação

`ms`, `first_ms` e `ready_ms` medem o tempo desde o OK. O evento
`frame` é o aviso de primeiro quadro do Media3. A primeira apresentação real
da superfície exige o relógio do compositor. O tempo físico do painel requer
outro instrumento.

| Campo de `window` e `finish` | Medição |
| --- | --- |
| `media_ms`, `buffer_ms` | Posição da mídia e duração total já armazenada à frente |
| `queued` | `queuedInputBufferCount` |
| `drop_input` | `droppedInputBufferCount` |
| `drop_key` | `droppedToKeyframeCount`, em eventos |
| `dropped` | `droppedBufferCount`, já inclui descartes de entrada |
| `rendered` | `renderedOutputBufferCount` |
| `offset_us`, `offset_n` | `totalVideoFrameProcessingOffsetUs` e `videoFrameProcessingOffsetCount` |
| `stalls`, `stalled_ms` | Transições para BUFFERING depois do primeiro READY e duração acumulada |
| `pauses`, `paused_ms` | Interrupções de `isPlaying` após começar e duração acumulada, incluindo possíveis paradas de buffer |
| `width`, `height`, `decoder` | Dimensão e família de decoder observadas |

Os contadores são cumulativos. Para comparar janelas, subtraia duas leituras.
Use a diferença de `rendered` por segundo de mídia e também por segundo
de relógio. Para o atraso médio, divida a diferença de `offset_us` pela de
`offset_n`, apenas com denominador positivo. Descartes de entrada fazem
parte de `dropped`. Pausas e paradas podem se sobrepor. O valor −1 indica
um campo ainda indisponível, exceto em `offset_us`, cujo sinal faz parte
da medição. A família de decoder usa só `mtk`, `software`, `vendor` ou
`unknown`.
