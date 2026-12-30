# TPK nativo · alvo de retomada no MKV com legendas ocultas

Base `567e14c56fb97df2dd386e874c72812a51af1d90`. O primeiro patch foi conferido contra os três arquivos de `88662c315c6dca6f84d78ea97b901574307fae6a`. A revisão `b5b4a09b8` reforçou somente o teste C desse último commit. O [roteiro de teste](../../../../tests/tpk_mkvfix_busca.sh) e os [resultados por caso](resultados.csv) usam a publicação antecipada de legendas.

## Resultado

No mesmo milissegundo par, ao passar de uma abertura direta para a sessão local com legendas ocultas, o host original recebia 459.000 ms e a nova sessão podia perder o ponto de retomada. No perfil TPK 10 com relógio de reprodução em zero, a posição mantida era zero e o segundo host não recebia busca. Com a alteração, a posição mantida foi 459.000 ms e a sessão local recebeu uma única busca a 459.000 ms após o início. No TPK 6.5 e no TPK40, com relógio em 200 ms, a nova sessão aguardou o primeiro avanço antes de receber a busca.

| Perfil simulado | Casos | Falhas na base | Falhas após alterar | Falhas após alterar com ASan e UBSan |
| --- | ---: | ---: | ---: | ---: |
| NV_TPK, 10.0 | 18 | 7 | 0 | 0 |
| NV_TPK, 6.5 | 18 | 6 | 0 | 0 |
| NV_TPK + NV_TPK40, 4.0 | 18 | 6 | 0 | 0 |
| Total | 54 | 19 | 0 | 0 |

O CSV tem uma linha por caso e perfil. Os valores de tempo do pedido e do relógio são entradas sintéticas. `busca_ms = -1` indica ausência de chamada na sessão local. Uma busca para o início usa o início natural do novo player, sem enviar seek a zero. Na base, as execuções com e sem sanitizadores reproduziram os mesmos erros de asserção. Os resultados da candidata foram idênticos com e sem sanitizadores. A ordem de preferência por reabertura e pedido pendente também foi verificada por duas asserções da função de prioridade em cada binário.

## Causa e alcance

`SDL_GetTicks() | 1u` guarda o próximo milissegundo quando o contador é par. A subtração sem sinal nesse mesmo instante resulta em UINT32_MAX e expira a busca recém-feita. Exatamente 10.000 ms depois, o erro inverso deixa a idade em 9.999 ms. `mf.temBusca` passou a registrar a presença de uma busca e `mf.buscaEm` mantém o valor integral de SDL. Os resets de `mf` em `video_tocar` e `video_parar` já limpam os dois campos. A regra de idade continua estritamente menor que 10.000 ms. Nenhuma alteração em diagnósticos, preferência de origem, gate de quadro, buffer ou duração da janela.

As provas usam `video_tocar → video_buscar → video_bombear → mfBombear → mfLigar`, observam a posição mantida em `video_pos()` e zeram o contador de buscas do host original antes de medir a sessão local. O host e o mkvfix respondem com dados sintéticos às aberturas e buscas. O teste inclui milissegundo zero, pares e ímpares, 1, 9.999, 10.000 e 10.001 ms, passagem de UINT32_MAX a zero, pedido mais novo, busca ao início, ausência de pedido, troca direta de fonte, parada e reabertura. As duas variantes com gate cobrem ainda a busca retida antes do primeiro quadro. O teste de virada cobre a diferença curta através do limite de 32 bits.

A primeira fixture usou o dublê de URL MP4, onde o estado era NADA e a publicação de duas legendas vinha entre o pedido e o próximo bombeamento. A versão recomendada abre um MKV, verifica SONDANDO, publica NORMAL e duas legendas ocultas *antes* do pedido e só então bombeia a reabertura. Esse detalhe reproduz a visibilidade de `mkvfix_ocultas` em `src/mkvfix.c` na saída da sonda. Um pedido em SONDANDO seguiria `mf.pend`, um caminho distinto já protegido. As saídas dos 54 casos coincidiram entre as duas fixtures em todas as quatro condições.

A prova é de correção funcional. Não estima a frequência em uso, a latência até o primeiro quadro, a reprodução visual ou o comportamento do firmware numa TV física.

## Reprodução

Em Linux com Clang, SDL2 e os cabeçalhos do projeto, a partir da raiz de cada revisão com os dois arquivos de teste adicionados, use os comandos abaixo.

```bash
CC=clang bash tests/tpk_mkvfix_busca.sh
CC=clang SANITIZE=1 bash tests/tpk_mkvfix_busca.sh
```

Na IBM Linux ARM64, os testes ficaram restritos à CPU 4 e nice 19, com Bubblewrap, rede isolada, ambiente limpo, fontes somente para leitura, executáveis e temporários descartáveis. O host das versões nativas, o relógio de SDL e o retorno de mkvfix foram simulados. Não houve uso de aparelho, Windows ou compilação no Mac mini.

## Controles de regressão

Os scripts originais `tests/tpk_60_65_gate.sh`, `tests/tpk-fundo.sh`, `tests/tpk728_ack.sh` e `tests/tpk-tbqueima.sh` passaram na base e com a correção. Cobrem o primeiro avanço, a retomada inicial e após suspensão, a confirmação da geração de busca e a transição de legendas com reabertura. A execução usou `CC=clang` e, para os scripts que pedem `cc` diretamente, um atalho temporário ao mesmo Clang no ambiente isolado.

As chamadas de `tests/tpk-mp4-mkvfix-legendas.sh` e `tests/seekretry.sh` não ligam todos os símbolos necessários nesta revisão. O problema se reproduziu na base. O [script auxiliar de bancada](controles-legados.sh), executado com `CC=clang bash tools/play-lab/tizen-tpk/mkvfix/controles-legados.sh` na raiz, compila os mesmos arquivos C sem alterar asserções. Acrescenta apenas os símbolos neutros de idioma de `tests/tpk_ling_stub.h`, evita duplicar os dois definidos pelo teste MP4, fornece os três dublês de antecipação do próprio teste MP4 ao teste de busca retida e inclui as dependências de Farol e a configuração de doador de testes. As duas fixtures passaram antes e depois da correção com essa adaptação. Os roteiros originais de produto permanecem intactos.

## Integridade

| Arquivo | SHA-256 |
| --- | --- |
| src/video_tpk.c base | `ee9a969ab5234951de666495efd258c6bed7fb4a194877747a1e1e80c2e72546` |
| src/video_tpk.c corrigido | `6c08e540c7680dd62abb5aedb105c9e617941e5fdd5a2cbc7d9dd5ace834db65` |
| tests/tpk_mkvfix_busca.c com publicação antecipada | `6a2636acb7b41233a2e0dbb4ad6a74777c7cf2287b5ac0eb2dcc63b9ca300edf` |
| tests/tpk_mkvfix_busca.sh | `ba250ce08ffc3605fbfb304677c859caeaef395f36058e2b2b5d0d7671b98f74` |
| Manifesto de entrada da base com teste MKV | `3be1555d68ab1cf2bbc9875b9fb5167eb7674f2a6cf400702eb36019feaf625b` |
| Manifesto de entrada da candidata com teste MKV | `fe41cac09d42412a1cef4adca5dc93e8c0af2c5929b510b62eaef4d9bdbb341d` |

Os patches passaram por `git apply --check --whitespace=error` e foram reaplicados em cópia temporária para confirmar a igualdade byte a byte com os arquivos ensaiados.
