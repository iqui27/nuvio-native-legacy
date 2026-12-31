# webOS ARMv7 após a correção dos relógios
30/12/2026 · 8f88ff8eaa38e8dc12d8fa74e8c6ea8b7f530c18 · árvore src 9539546e7e07b36387b9d4684c62c6a568a65c15.

## Compilação e ligação parcial

Na IBM AArch64 usei um núcleo com nice 19, SDK webOS Buildroot 2025.02.1 e GCC 14.2.0. O SDK compilou app.c, detail.c, player.c, video.c e perdi.c com -O2, NV_WEBOS, NV_RUST_MKVCORE, NV_ASS_LIBASS, NV_DTS_FFMPEG, NV_DTS_WEBOS_RECOVERY, NV_DV7_CONVERSION e NV_MP4_BD_TEST. Acrescentei -Werror=return-local-addr. O player passou sem o aviso de capítulo. O objeto do player tem o mesmo SHA-256 da proposta testada. A cópia temporária preservou os fontes da revisão, com apenas duas linhas de comentário de src/qr.h em branco.

| Resultado | HLS desativado | NV_WEBOS_HLS_TEST |
| --- | ---: | ---: |
| Novos símbolos externos de video.o contra o pai, no mesmo modo | 0 | 0 |
| Referências atômicas externas em video.o | 0 | 0 |
| Chamadas ou saltos para video_bufferando_ms no conjunto | 31 | 31 |
| Nomes externos no conjunto de quatro módulos | 3.305 | 3.319 |

O pai `b5b4a09b80d07f773696c8a1e300ba49f1f0325e` difere da candidata em um único arquivo de src, video.c. As duas variantes foram recompiladas com e sem a macro. bufferandoInicioEm está nos dois objetos finais. Só o objeto com a macro contém seekFimValido e bufferandoFimEm.

A ligação `arm-webos-linux-gnueabi-ld -r` de app, detail, player e video produziu ELF32 ARMv7 EABI5 nas duas configurações. As 31 referências ao relógio somam cinco do app e 26 do player. Os seis símbolos anteriores de pedido e retomada continuam resolvidos. O GCC informou __GCC_ATOMIC_INT_LOCK_FREE=2. Não há chamadas __atomic ou __sync a resolver em nenhum dos objetos nem nas ligações parciais antes ou depois de incluir perdi.o e libatomic.a.

## Execução simulada

Com o mesmo roteiro webos_espera_seek.sh sob ASan e UBSan no Linux, troquei somente video.c entre o pai e a candidata. As falhas caíram de 63/237 para 0/237. A janela de espera antiga foi herdada em seis de seis trocas no pai e em zero de seis na candidata. As seis trocas preservaram a capacidade de iniciar uma janela própria. O relógio sintético cobriu nove pontos, incluindo zero e a volta do contador de 32 bits.

Passaram video_buffering_state, video_acb_lg, player_momentos_capitulo, passagem_ponte_lg (10/10) e passagem_verificador_lg (5/5).

A prova cobre os objetos e o comportamento simulado. Ficaram fora a ligação do aplicativo completo, serviços de TV, IPK, a observação de vídeo decodificado e o tempo até a imagem. O teste de símbolos não comprova a ausência de corridas entre threads.
