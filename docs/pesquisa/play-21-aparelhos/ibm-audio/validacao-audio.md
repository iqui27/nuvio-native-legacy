# Áudio do Play na IBM

A bancada Linux ARM64 reproduziu três falhas de seleção usando dados sintéticos. A revisão `122195f4684f8f15b06603fc74b8eb582e7cfdc9` passou nos sete roteiros principais e em sete consumidores. As contagens foram iguais em execução normal e com ASan e UBSan, com a detecção de vazamentos ligada. Os ensaios não medem o início do som audível nem comparam a qualidade acústica de dispositivos.

## Regressões e controles

Cada par usou as mesmas entradas de teste antes e depois da correção. A coluna “Com teste novo” indica o resultado da revisão anterior ao receber aquele teste.

| Cenário | Código anterior | Com teste novo | Correção | Depois |
| --- | --- | ---: | --- | ---: |
| Mudança da posição da faixa escolhida à mão | `109b50a74` | 41/43 | `6783237cc` | 43/43 |
| Escolha automática entre áudio principal e comentário | `6783237cc` | 56/62 | `ed92eb1ae` | 62/62 |
| Perfil com rótulo Android de 49 bytes | `4b5c633fc` | 19/21 | `122195f46` | 21/21 |

- **Escolha manual.** A faixa principal e o comentário do diretor eram AC3, em português, com dois canais e no mesmo grupo de episódios. Quando a ordem mudou, cada escolha intencional acompanhou o rótulo completo. As situações de ambiguidade, indisponibilidade e metadados divergentes continuaram protegidas.
- **Escolha automática.** Os seis controles que antes falharam cobrem o primeiro e o segundo idiomas, o idioma original, rótulo em inglês, empate regional e empate entre faixas DTS. O teste mantém a única faixa disponível no idioma e não força conversão para evitar um comentário. Audiodescrição e expressões como “sem comentários” mantêm a ordem.
- **Perfil.** Após reiniciar, o rótulo de 49 bytes voltou completo e o comentário escolhido foi encontrado na nova posição. Os dois controles do arquivo antigo de 47 bytes e uma tabela de 150 registros no limite passaram. O campo atual comporta 111 bytes de texto e o terminador.
- **Higiene dos testes.** `4b5c633fc` liberou uma cópia de 103 bytes em `tests/audiomemoria.c` e separou os campos de origem e destino usados em `tests/video_audio_mkv.c`. A versão anterior já reproduzia ambos os problemas na instrumentação. A correção preservou os avisos e as asserções.

Os sete roteiros principais são `audioescolha`, `audiomemoria`, `audio_regional`, `modonoite`, `audioinfo`, `video_audio_mkv` e `player_audio_lembrar`. Os consumidores são `legtemp_faixas`, `video_acb_lg`, `video_arq_pedida`, `tpk-dts-reabrir`, `tpk_faixas_saida`, `tpk-dts-legendas` e `tpk-escolha`. Cada roteiro é um arquivo `.sh` de `tests/`. Para os que não oferecem instrumentação própria, o compilador recebeu as opções de ASan e UBSan.

## Cabeçalhos e limites de plataforma

O GCC, com a opção `-H`, confirmou a inclusão de `src/audioescolha.h` da cópia verificada em cada um dos sete consumidores, nos dois modos. A revisão combinada `2480383638907a524b4bc88e212a4e1c0ae16f39` usa os mesmos dois cabeçalhos. Nela, o ensaio nativo de retomada Android também confirmou a inclusão de `src/audioescolha.h` em `src/video_android.c`. O ambiente Linux usou `JNI_ONLY=1`, C GNU11, SDL2 do sistema e o cabeçalho JNI compatível fornecido pelo Emscripten. O comando padrão do compilador em C23 não define `ATOMIC_VAR_INIT`, usado pelo código Android. O ensaio nativo passou em ambos os modos sem executar o aplicativo Android.

| Arquivo | SHA-256 |
| --- | --- |
| `src/audioescolha.h` | `7afb7c67e8ee80fbfaf2452910f337ba7b877c8493e02ebded70251fff7ea0cb` |
| `src/audiomemoria.h` | `90811acff420b69aa6a483db5ab363725e79aa246f2cf41172a4cd4d68f5939a` |
| Teste de troca manual em `tests/audioescolha.c` | `5c634c6d139f5181d10fe56f51baf36d217562c9b3ba4623fb8f162c6b393992` |
| Teste de comentário em `tests/audioescolha.c` | `026497a277066eb6564aef6f76c2ea20b6a0246aaf253f511d6e2f61cb513eb3` |
| Teste de perfil em `tests/audiomemoria.c` | `076964f144effcc07c49b1a98f7d2dff9ebb6cb744338aa1a3261cc5aa4efdbd` |

## Controle adicional do webOS

O roteiro original `tests/dvaudio_dts_dv_lg.sh` não vinculou em Linux nas revisões `109b50a74`, `6783237cc` e `ed92eb1ae`. Faltaram os mesmos oito símbolos nos três casos.

| Origem dos dublês em `tests/video_acb_lg.c` | Símbolos |
| --- | --- |
| Linhas 22–28 | `nv_lunaapp_chamar`, `nv_lunaapp_assinar`, `nv_lunaapp_cancelar_assinatura` |
| Linhas 92–96 | `proxyts_e_url`, `proxyts_vod_seek_url`, `proxyts_vod_ativo`, `proxyts_vod_deslocamento`, `proxyts_vod_duracao` |

Um controle isolado acrescentou apenas uma unidade temporária com os oito dublês de cada revisão e os cabeçalhos `stddef.h`, `lunaapp.h` e `proxyts.h`. Esse controle passou nas revisões `ed92eb1ae` e `248038363`, em execução normal e instrumentada. Esse resultado fica fora da contagem das 14 suítes e não atesta a execução do roteiro original ou de uma TV LG.

## Rastreabilidade

`execucoes-audio.csv` registra o código de saída de cada roteiro do núcleo e dos consumidores, por revisão e modo. O retorno 1 é esperado nos controles anteriores à correção. Apenas os roteiros de seleção e de memória apresentam a contagem de verificações usada acima. As colunas ficam em branco quando a contagem não foi coletada. Na etapa de seleção automática, a revisão de produção foi `ed92eb1ae` e os dois ajustes de higiene foram os incorporados em `4b5c633fc`.

Cada arquivo enviado foi comparado individualmente com a referência esperada. Para calcular o SHA-256 de um manifesto, as linhas são ordenadas por caminho relativo e contêm o hash hexadecimal do arquivo, dois espaços, o caminho e fim de linha LF.

| Conjunto | Arquivos | SHA-256 do manifesto |
| --- | ---: | --- |
| controle-manual | 8 | `b9397f02d63a1ee35724e65f23aa93824a285456531f1f9a83bae7dc46d4155b` |
| manual | 8 | `7beeef167c1bf7d78e83b45d209daee9f0b227a2d6efa2909a3e4e2303ca3ad3` |
| controle-automatico | 8 | `bebe39ad4aba7f105a68fbc9c52ef6aba390a9fbcc5c2be309035304356030cc` |
| automatico | 41 | `e6670cab8ee667edf5eccc67f39598fc831c02d9c59dbfcc23db07dda0a70e2e` |
| controle-rotulo | 11 | `1d9760ebdeecd2b35736f29c60dfb2883cf0ada9692810b97d1072df34e8b978` |
| rotulo | 41 | `24aa968860967d8a828d1b614dab9f6eba1efb0ace789eb0bff51f6207cf8cfc` |
| consumidores | 212 | `fa9072c9b8d27071d3c8c09279d9cb9823cb902763937741c63834d2161721a8` |

A conferência dos arquivos de entrega usa `shasum -a 256 -c SHA256SUMS` na pasta do relatório.
