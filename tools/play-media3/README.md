# Android · laboratório Media3

**Decisão em 29/12/2026** — manter Media3 1.8.0 durante a medição da partida. Uma troca isolada para 1.11.2 quebra a compilação do player. Os testes abaixo verificam compatibilidade de código. Ganho de tempo até a primeira imagem ainda exige medição em aparelho.

## Como repetir

Na raiz do projeto, a primeira verificação funciona com Python 3 e sem rede. Ela compara as versões declaradas no [Gradle](../../android/app/build.gradle.kts), a versão do decoder Jellyfin e o SHA-256 usado na [recompilação do JNI](../android/ffmpeg-android.sh) com o [arquivo de versões e hashes](artifacts.lock).

```sh
python3 tools/play-media3/check.py --pins-only
```

Para compilar, use JDK 17 em `JAVA_HOME` ou no `PATH`, Android SDK em `ANDROID_HOME` ou `ANDROID_SDK_ROOT`, com a plataforma 35 para produção e 36 para o ensaio. O código Java do [SDL 2.30.9](https://github.com/libsdl-org/SDL/releases/tag/release-2.30.9) deve estar em `${NUVIO_ANDROID_CACHE:-$HOME/.cache/nuvio-android}/src/SDL2-2.30.9/android-project/app/src/main/java`. O [build padrão do Android](../android.sh) já usa essa árvore de fontes.

No laboratório sem SDK instalado por inteiro, use os arquivos oficiais das plataformas 35 e 36 em `android/build/play-media3/android.jar` e `android/build/play-media3/android-36.jar`, respectivamente. Também é possível extrair a pasta `SDL2-2.30.9` em `android/build/play-media3/`. A verificação de produção só precisa da plataforma 35.

```sh
python3 tools/play-media3/check.py --fetch
python3 tools/play-media3/check.py --candidate --fetch
```

O parâmetro `--fetch` usa curl para buscar as dependências Maven ausentes, inclusive o compilador Kotlin 2.0.21. O verificador confere os hashes antes de executar o compilador. As próximas execuções podem omitir o parâmetro para trabalhar offline com os arquivos de `android/build/play-media3`, `android/build/play-jvm` ou do cache Gradle. O comando da candidata deve retornar erro até a migração.

A última compilação de produção usou as dependências em cache e o comando abaixo no macOS.

```sh
JAVA_HOME=/opt/homebrew/opt/openjdk@17 python3 -B tools/play-media3/check.py
```

## Evidência

| Verificação | Resultado observado |
| --- | --- |
| Versões e integridade | 1.8.0 com Jellyfin 1.8.0+1. Os 27 artefatos da compilação passaram na verificação SHA-256. O verificador rejeitou quatro alterações simuladas em memória. Elas afetavam a versão do HLS, a versão do decoder, o hash esperado do AAR de áudio e uma segunda declaração conflitante do ExoPlayer. |
| Produção, SDK 35 | O compilador Java aceitou a classe HLS local. A remoção afetou apenas as seis classes de `HlsChunkSource` e preservou o conteúdo das 95 outras entradas de `classes.jar`. Os 91 arquivos Kotlin compilaram com esse HLS, incluindo as alterações em `HttpPreparo`, `PartidaPlayer` e `PassivoMedidor`. Os hashes dos 92 fontes Java e Kotlin eram iguais antes e depois da compilação. |
| Candidata, SDK 36 | A propriedade `minCompileSdk` dos AARs de ExoPlayer, HLS e DASH exige 36, acima dos 35 do projeto. Mesmo com a plataforma 36, falharam o HLS local e, separadamente, a compilação Kotlin com HLS original. O ensaio usou os 89 arquivos anteriores à inclusão de `PartidaPlayer.kt` e `HttpPreparo.kt`. |

A inspeção do bytecode com `javap -c -p` em `HlsChunkSource.getNextMediaSequenceAndPartIndex` mostrou uma diferença útil para a migração. No AAR 1.8.0 original há acesso direto a `segments.get`. Em 1.11.2, `segments.isEmpty()` desvia para `trailingParts` antes do acesso. A versão nova já inclui essa proteção. Ainda é preciso reproduzir o cenário LL-HLS com uma playlist que tenha somente partes.

A comparação da candidata mantém o FFmpeg publicado do aplicativo. A [lista da Jellyfin no Maven Central](https://repo.maven.apache.org/maven2/org/jellyfin/media3/media3-ffmpeg-decoder/maven-metadata.xml) consultada indicou 1.9.0+1 como versão mais recente e nenhum artefato 1.11.2. Compilar o Kotlin com um decoder antigo não demonstraria compatibilidade binária.

## Ordem de migração em ambiente isolado

1. Subir o SDK de compilação para 36 e conferir o projeto com Gradle. Repetir o caso de playlist sem segmentos antes de retirar a [correção local do HLS](../../android/app/src/main/java/androidx/media3/exoplayer/hls/HlsChunkSource.java). Na versão candidata, `HlsMediaChunk.createInstance` exige um argumento `String` adicional após a URI.
2. Adaptar `DefaultLoadControl` e `PreloadMediaSource.Factory` em `NvPlayer.kt`. O construtor mudou, o acesso direto a `allocator` falha e a fábrica espera `LoadControl`. Validar sob limite de memória, com cancelamento e adoção de fonte já preparada.
3. Migrar `MediaExtractorCompat` para o módulo Inspector em `AudioDeOutraFonte.kt`, `CasadorAudio.kt` e `AudioSpotSampler.kt`. Corrigir a assinatura de `selectAllTracks` e os dois usos de `ForwardingAudioSink.configure` em `SaidaAudioSink.kt` e `PlaybackAudioTap.kt` conforme as [notas oficiais do Media3](https://developer.android.com/jetpack/androidx/releases/media3).
4. Alinhar decoder e JNI, conferir páginas de 16 KB e testar em TV e telefone, inclusive DTS, TrueHD, E-AC-3, áudio alternativo e sincronismo. Só comparar a primeira imagem e as pausas após o início quando as duas compilações reproduzirem as mesmas fontes, faixas e resolução.

O laboratório gera um `BuildConfig` temporário com o experimento de atraso de áudio habilitado e fornece o Java do SDL ao compilador Kotlin. Ficam fora do teste os recursos Android, o empacotamento de APK, a execução JNI, o comportamento em aparelho e a latência real.
