# Contratos adicionais da reprodução na VM IBM

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

Em 30 de dezembro de 2026, as **44 suítes adicionais passaram em duas rodadas completas** na revisão `d27c0d818bc57520dafe393275e2e6d07172dd10`. A primeira rodada só serve para conferir o código de saída. O relógio civil da VM produziu um intervalo negativo no teste curto da prévia. A segunda mediu todas as durações com o relógio monotônico.

[Resultados, comandos e tempos de cada suíte](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/ibm-contratos.csv) · [Comparação dos onze problemas de execução](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/ibm-correcoes.csv)

**Como ler o tempo.** Cada linha mede a execução inteira do comando, incluindo a compilação, a geração dos arquivos de teste e as esperas intencionais. As suítes rodaram em até dois processos paralelos. O tempo de cada uma depende da carga da VM. O tempo até a imagem precisa ser medido em outro ensaio.

| Grupo | Passaram | Suítes |
|---|---:|---|
| VIDAA | 3 de 3 | `tests/vidaa-abertura.sh`, `tests/vidaa_recarregar.sh`, `tests/vidaa-video-contract.cjs` |
| Prévia | 1 de 1 | `tests/trailer-hero-contract.sh` |
| Apple C | 1 de 1 | `tests/video_apple_contract.sh` |
| webOS | 6 de 6 | `tests/webos_fundo.sh`, `tests/video_acb_lg.sh`, `tests/video_moviebuffer.sh`, `tests/farol_produtores_lg.sh`, `tests/video_buffering_state.sh`, `tests/moviebuffer.sh` |
| Desktop Linux | 1 de 1 | `tests/video_desktop_mpv.sh` |
| Play | 10 de 10 | `tests/player_foracache.sh`, `tests/f07_rotas_sociais.sh`, `tests/player_loading.sh`, `tests/player_recuperacao.sh`, `tests/player_vod_parado.sh`, `tests/retomar_copias.sh`, `tests/proximo.sh`, `tests/inicio_trilhas.sh`, `tests/fontevolta_persistir.sh`, `tests/capfonte.sh` |
| Áudio e legendas | 7 de 7 | `tests/player_audio_lembrar.sh`, `tests/legtemp_faixas.sh`, `tests/faixas_canal.sh`, `tests/faixas_audioext_tv.sh`, `tests/video_faixa_rotulo.sh`, `tests/video_audio_mkv.sh`, `tests/video_arq_pedida.sh` |
| Guia e fontes | 9 de 9 | `tests/guia_stream_headers.sh`, `tests/addons_proveniencia.sh`, `tests/addonslista.sh`, `tests/addonurl.sh`, `tests/stalker_scheduler.sh`, `tests/guia_publicacao.sh`, `tests/guiacache.sh`, `tests/guia_conta_desligada.sh`, `tests/guia_fonte_so.sh` |
| TPK C | 6 de 6 | `tests/tpk-fundo.sh`, `tests/tpk_60_65_gate.sh`, `tests/tpk-preso.sh`, `tests/tpk-escolha.sh`, `tests/tpk-dts-reabrir.sh`, `tests/tpk-dts-legendas.sh` |

## O que ficou coberto

- **Retomada.** Os casos específicos estão em `retomar_copias`, `video_apple_contract`, `webos_fundo`, `tpk-fundo`, `tpk_60_65_gate`, `vidaa-abertura`, `vidaa-video-contract` e `video_desktop_mpv`. O controle da Apple em C prioriza a posição em segundos, valida percentuais e rejeita destinos fora da duração. No webOS, o teste suspende e reabre pausado no ponto, com uma carga anterior tardia e a legenda externa. No TPK, o código em C espera o avanço do relógio quando exigido pelo perfil. O ensaio cobre reconexão e retorno do segundo plano. No VIDAA, o pedido de posição recebido antes do manifesto só deve ser aplicado uma vez.
- **Áudio e legendas.** Os casos principais estão em `player_audio_lembrar`, `legtemp_faixas`, `faixas_canal`, `faixas_audioext_tv`, `video_arq_pedida`, `tpk-escolha`, `tpk-dts-reabrir`, `tpk-dts-legendas` e `video_desktop_mpv`. A escolha de faixa de outro arquivo expira na troca de episódio. A legenda temporária não sobrescreve uma escolha manual. O TPK envia o áudio no primeiro avanço e aguarda a janela própria da legenda. A troca para o conversor DTS manteve uma legenda SRT em português antes e depois da resposta do conversor. A memória de áudio externo só é atualizada com a identidade válida e a faixa em reprodução.
- **Tempo de espera.** No teste `inicio_trilhas`, as variantes de Android e TPK recebem as primeiras trilhas aos 14 s. Aos 15.004 ms, ainda esperam o vídeo. O caso continua aguardando aos 30.000 ms e encerra a espera aos 30.001 ms. A variante de host mantém o prazo menor da LG. Quando a próxima fonte não garante qualidade equivalente, todos os modos recusam a mudança antecipada. Esses números vêm do relógio simulado.
- **Imagem e controle.** O desktop executou SDL, libmpv e OpenGL com tela Xvfb de 1024 × 768 e renderização por software. O teste usa vídeo sintético de 320 × 180, duas faixas de áudio e legendas. Confere pixels da textura, orientação, transparência, recorte, presença da legenda, mudança de faixa, busca, retomada, recarga e fim. Uma textura antiga não basta para confirmar uma nova carga.
- **Pausa e erro.** O bloco real do VOD registra uma única linha por parada. Os casos cobrem pausa da pessoa, diálogo, salto, troca de fonte e 249 contra 250 ms de espera. O ensaio do servidor local confere leituras de trechos, cancelamento e o transporte HTTP no próprio ambiente.

## Comparação e correções

Na integração `07389a4d0`, 33 suítes passaram e 11 falharam ao compilar ou vincular. A repetição dessas 11 em `3c531dbc8` encontrou 10 falhas preexistentes. Por isso só uma delas é uma regressão da alteração. O teste `player_vod_parado` precisava declarar os estados novos da reprodução que o trecho extraído de `player.c` passou a observar. As primeiras tentativas de libmpv nas duas revisões usaram os mesmos arquivos C do roteiro e a vinculação equivalente para Linux, sem os frameworks do macOS.

As correções de teste em `5a4c34279` e `d27c0d818` ajustaram as dependências de link, os recursos disponíveis em Linux e as simulações. O controle do guia continua usando a lógica real de roteamento. A simulação de TPK mantém a configuração de idioma da própria suíte. O controle de recuperação testa a variável atômica do miniplayer sem tratá-la como ponteiro comum. O agendador de Stalker usou Clang, que elimina o caminho da interface que a simulação nunca abre.

## Como reproduzir

1. Em uma árvore de testes isolada da revisão indicada, use Linux ARM64 com GCC 15.2.0, Clang 21.1.8, SDL 2.32.10, SDL_image 2.8.8, SDL_ttf 2.24.0, biblioteca mpv 2.5.0 segundo `pkg-config`, Node 22.23.5, Python 3.14.4, FFmpeg 8.0.1, OpenSSL 3.5.5, Xvfb, Xauth, `ripgrep` 15.1.0, zlib e cabeçalhos de desenvolvimento de OpenGL, FFmpeg e SDL. Os comandos individuais constam no CSV.
2. A execução usou Bubblewrap 0.11.1 com rede isolada. Mantenha só a interface local de rede e diretórios vazios separados por suíte para `HOME`, `TMPDIR`, `NUVIO_DADOS` e `XDG_RUNTIME_DIR`. Use `umask 077`, `C_INCLUDE_PATH=/usr/include/SDL2`, `CPATH=/usr/include/SDL2`, `LP_NUM_THREADS=1`, `OMP_NUM_THREADS=1` e `OPENBLAS_NUM_THREADS=1`. Limite a execução a dois processos. Use até 160 s por suíte, ou 330 s para `moviebuffer`.
3. No controle `guiacache`, a chamada `git show ba0639cf0:src/guia.c` precisa ler aquela versão integral. Na VM, uma função local entregou o conteúdo exato desse arquivo só para esse comando. Nenhum histórico Git foi transferido. O próprio teste exige a falha esperada do controle antigo e falha se o controle não compilar.
4. Execute os comandos com `time.monotonic_ns()` imediatamente antes e depois da chamada do processo. Arredonde a diferença ao milissegundo. Confira a saída de cada teste, inclusive recusas esperadas e mensagens de execução parcial.

A amostra enviada à VM para as 44 suítes continha 826 arquivos de fontes, cabeçalhos e testes. O SHA-256 do pacote verificado na entrada era `68e159f0382967afe0f5bdd77e43257b48e8032d2c29e7d3c9582b5d6d7abd7f`. Os diretórios privados foram removidos ao fim de cada rodada.

## Limites

O ensaio não incluiu um aparelho novo, tráfego público, som audível ou uma tela física em HDR. As simulações do TPK, webOS, Apple e VIDAA exercitam contratos de software. A etapa em C da Apple não executou AVPlayer. O Android entrou nos caminhos portáteis de C, sem substituir o APK e os testes JNI. O teste de mpv simulou o recebimento dos capítulos pela ficha. O resultado em Linux não valida empacotamento, assinatura ou execução no Windows ou no macOS.
