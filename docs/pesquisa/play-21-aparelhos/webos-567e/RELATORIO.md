# Verificação webOS de 567e14c56

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

30/12/2026 · revisão 567e14c56fb97df2dd386e874c72812a51af1d90 · árvore src 926212152c546372ce97ee4c65b1e56913d20969.

Na IBM AArch64 um núcleo com nice 17 executou a prova sem rede externa. O espelho continha 638 fontes e testes com SHA-256 verificado. Omiti apenas duas linhas de comentário de src/qr.h. As sete entradas src/ no [inventário SHA-256](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/webos-567e/SHA256.txt) são idênticas à revisão. Os objetos permaneceram em memória temporária.

## SDK webOS
O GCC 14.2.0 do Buildroot 2025.02.1 compilou app, detail, player e video com -O2, NV_WEBOS e os mesmos perfis de libass, DTS, conversão DV7, MP4 e MKV do laboratório. A ligação parcial arm-webos-linux-gnueabi-ld -r gerou ELF32 ARMv7 EABI5. Cada símbolo abaixo tem uma definição global no objeto de destino e no conjunto.

| Origem | Definição | Chamadas ou saltos ARM |
| --- | --- | ---: |
| app | detail_retomar_explicito | 1 |
| app | detail_pedido_usuario_pendente | 3 |
| app | player_retomar_decidido | 1 |
| app | player_inicio_pedido | 2 |
| player | video_webos_avancou | 1 |
| player | video_seek_desistiu | 2 |

SHA-256 do conjunto `96bcb038f0e5fe71a2e4f365eb1e092c3e3f8dda284e9f854994d975b4accacd`. O [mapa de ligação](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/webos-567e/ligacao.txt) identifica as referências. A ligação parcial deixou 3.305 símbolos a resolver fora destes módulos. O compilador repetiu o aviso -Wreturn-local-addr em src/player_momentos_tv.inc:108, em mtvCapitulo.

## Controles com serviços simulados
- `video_acb_lg.sh` passou, incluindo nova sessão, retomada curta, reancoragem e recusa de salto.
- `passagem_ponte_lg.sh` passou em 10 de 10 e `passagem_verificador_lg.sh` em 5 de 5 com ASan e UBSan. Um salto já confirmado pelo uMS simulado não se repete. Uma recusa definitiva invalida a confirmação do ponto pedido, mesmo se o relógio voltar a avançar.
- `farol_produtores_lg.sh`, `play_pedido.sh` e os quatro grupos de `farol_dica.sh` passaram. Os cenários de app cobrem Reassistir, Comparar e liberação manual de outro episódio com pedido antigo do cartão.
- `detail-retomar.c` e `play_pedido.c` passaram também com -DNV_WEBOS no host e ASan/UBSan. Antes de identificar a obra e o episódio o primeiro gesto conserva o Play comum.

Os [controles executados](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/webos-567e/controles.txt) passaram, sem necessidade de repetir K. O teste exercitou respostas simuladas e o roteamento do app. Não foi produzido IPK nem medido o primeiro quadro em aparelho, o tempo até a imagem ou a qualidade decodificada. O teste de ligação é independente dos controles de execução no Linux.
