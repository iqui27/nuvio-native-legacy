# Reserva de vídeo na LG C9

O [estudo dos aparelhos](../../../docs/pesquisa/play-aparelhos-21.md#onde-a-imagem-parou-na-c9) registrou sete das oito novas esperas perto de um fim de intervalo de 3 s, obtido de valores arredondados. Para saber se o dado do uMS já estava velho e se o proxy ainda tinha bytes seguidos para entregar, o [patch de diagnóstico](reserva.patch) acrescenta uma linha por início de espera. A causa desses episódios continua em aberto.

## Como repetir

Usar uma máquina Linux autorizada. Estes comandos foram executados na VM IBM AArch64 a partir da raiz do projeto. O núcleo 7 foi reservado por afinidade nesta rodada e pode ser substituído por um núcleo disponível.

```sh
nice -n 17 taskset -c 7 bash tools/play-lab/webos-reserva/rodar.sh
nice -n 17 taskset -c 7 bash tools/play-lab/webos-reserva/rodar.sh --sanitizers
NV_LAB_CPU=7 nice -n 17 taskset -c 7 bash tools/play-lab/webos-reserva/armv7.sh
```

- [rodar.sh](rodar.sh) usa Bash, Bubblewrap com isolamento de rede, GCC, pkg-config, SDL2 de desenvolvimento, GNU patch, diffutils e Python 3. Na VM havia GCC 15.2, SDL 2.32.10 e Bubblewrap 0.11.1. A segunda execução requer AddressSanitizer e UndefinedBehaviorSanitizer.
- [armv7.sh](armv7.sh) requer Docker com a imagem local `nuvio-webos-sdk:latest`, cabeçalhos do SDK webOS, libass e FFmpeg. O script usa `--pull=never`, rede desligada, arquivos de entrada só para leitura e objetos descartáveis. Executa os compiladores em série.
- Os dois scripts aplicam o patch em cópia temporária e limpam a cópia ao sair. Não há instalação, acesso a perfil, seleção de conteúdo, contato com TV ou envio ao serviço de mídia. A árvore de produção e os testes do projeto ficam intactos.

## Leitura do registro

O patch requer `NV_WEBOS` e `-DNV_HTTP_BUFFER_DIAG`. A primeira notificação de `bufferingStart` da sequência emite `[webos-reserva]`. A rotina existente `bufferandoFim` rearma a coleta, inclusive quando o relógio avança sem aviso explícito de fim. Uma nova carga zera os dados. O relatório filtra apenas o formato novo. Os demais logs do player podem conter dados privados e devem permanecer fora de relatórios compartilhados.

| Campos | Significado |
|---|---|
| `pos_ms`, `pos_age_ms` | Último `currentTime` válido do uMS, em milissegundos, e idade da notificação. A posição exibida na interface pode incluir uma busca ainda sem confirmação. |
| `end_ms`, `range_age_ms` | Último `bufferRange.endTime` válido, convertido de segundos e arredondado para o milissegundo mais próximo, e idade da notificação. |
| `ahead_ms` | Fim menos posição, sem corrigir o sinal. Uma diferença negativa pode resultar de notificações em momentos distintos. A ausência de um deles produz `na`. |
| `track_changes` | Trocas de índice informadas por `trackSelected`, acumuladas na carga e separadas internamente por áudio, vídeo e legenda. Primeira seleção e repetições do mesmo índice valem zero. Só aparece a soma, sem índices. |
| `cache_age_ms`, `sample_span_ms` | Tempo desde o início da coleta do cache e duração da leitura. O primeiro é um limite superior da idade da amostra no instante da notificação. |
| `read_pos_bytes` | Posição informada pelo leitor nativo. Indica o deslocamento no arquivo, sem afirmar que a imagem correspondente foi decodificada ou exibida. |
| `contiguous_bytes`, `ready_bytes`, `capacity_bytes` | Bytes legíveis até o primeiro buraco, bytes disponíveis incluindo blocos fora de ordem, e capacidade do cache. A [implementação do leitor](../../../src/dts/dts_engine.c) distingue essas grandezas. |

Posição e fim usam a escala temporal do uMS antes do deslocamento de retomada do proxy. As idades contam da chegada da informação ao aplicativo, sem medir quanto o uMS levou para produzi-la. Um valor ausente vale `-1` nos campos de posição, fim, idades, duração e bytes. Zero é um valor medido. Um exemplo sintético com posição de 3.101 ms e fim em 3.000 ms gera `ahead_ms=-101`. O cache pode ter 6.291.456 bytes prontos e zero contíguos. O teste não converte esses bytes em segundos.

### Estados de cache

O fio que iniciou a carga registra sua identidade internamente. Somente esse fio chama [moviebuffer_info](../../../src/moviebuffer.c) pelo ponto de coleta de [video_bombear](../../../src/video.c), no máximo uma vez a cada 100 ms. Uma trava protege a vida do leitor durante a coleta. A invalidação da sessão descarta a amostra antes de liberar o leitor. Uma segunda trava protege apenas o estado do diagnóstico. Durante uma leitura em curso, o callback LS2 pode consultar a última cópia concluída. Nunca chama o leitor nativo.

| `cache` | Leitura |
|---|---|
| `ok` | Amostra utilizável. Os quatro campos de bytes são publicados, inclusive se a reserva contígua for zero. |
| `none` | A carga seguiu sem cache nativo. Não descreve o buffer interno do uMS. |
| `pending` | Ainda não foi publicada uma amostra desta carga com cache. |
| `missing` / `fallback` | O leitor respondeu, respectivamente, sem cache ativo ou com desistência da leitura pelo proxy. |
| `invalid` | Capacidade ausente, posição ou reserva negativas, ou contagens incompatíveis. |
| `stale` | Mais de 250 ms desde o início da coleta ou amostra ainda indisponível na hora do evento. A idade aparece como `-1` quando a leitura começou depois do evento ou ultrapassou meia volta do relógio. |

Os quatro campos de bytes ficam em `-1` fora de `ok`. Os valores de 100 e 250 ms são escolhas de instrumentação para ensaios curtos. Não definem o prazo do Play nem provocam espera inicial. Uma coleta pode disputar tempo com outras operações do player, e uma amostra válida pode ter mudado entre as duas notificações. O relógio usa diferenças modulares de 32 bits. A coleta foi desenhada para intervalos curtos, inclusive na passagem por zero.

## Verificações na IBM em 30 de dezembro de 2026

**Eventos simulados.** O [teste ACB original](../../../tests/video_acb_lg.c) passou antes do patch e com o diagnóstico ligado. Com o patch desligado, o pré-processado permaneceu idêntico. O [ensaio de eventos](ensaio.c) usa a abertura, a parada e o despacho de eventos reais do módulo com relógio e serviços sintéticos. Uma cópia do teste intercepta os três substitutos de cache e a trava de teste. O ponto de chamada em `video_bombear` é conferido no código e o ensaio chama diretamente a função de coleta. O ciclo gráfico completo depende de outros serviços e ficou fora desse teste.

O [verificador](conferir.py) compara os 13 campos de cada uma das 21 observações, na ordem, incluindo os valores ausentes. Foram três passagens normais e três com ASan e UBSan no ensaio. Os casos incluem duplicação, retomada por avanço, posição acima de 4 GiB, mudança de faixa, campos ausentes ou inválidos, leitura simultânea, atraso de coleta, eventos anteriores à troca da fonte, encerramento, falha, DTS e volta do relógio por zero. O teste falha se o fio do callback consultar o leitor.

**Objetos para webOS.** A revisão `b4f5a3d970f43e312ad81dc80513082692b9d5e1` compilou com GCC 14.2.0 do Buildroot 2025.02.1. A imagem usada tinha SHA-256 `34d01e420d336af6c4afe6bfff1e6effcf5065f6ad7df433ca4d5255f6b31905`. Os cabeçalhos vieram do SDK previamente disponível na VM. Nenhum cabeçalho foi extraído da TV. Os objetos são ELF32 ARMv7 EABI5 com convenção de argumentos base `__ARM_PCS`. As duas unidades do Play incluíram o mesmo `streams.h` e passaram pela ligação parcial `ld -r`.

| Artefato | SHA-256 |
|---|---|
| `src/streams.c` | `9d2634a19e54f81583416dc79096b7cbd2e575d2368031d3ff1ae3574ac53eb5` |
| `src/streams.h` | `39fe718161b69ca49effbcb1aa59205ddf047ef7412a83fe005170e7f22303d3` |
| `src/fontepref.c` | `7bcd51ed59fd5a060bebad3fe7931f9f95bc45a6d4b8b20a07d219dab8f0b295` |
| `src/video.c` | `5d405d785ddc7dae1853e250e80189c3530283b5126bd3e298cf4c3057686e87` |
| `reserva.patch` | `f1c75c751e5a9a4d452694d296cf7c3e68e8bd657e56389e3eb10ebe88a641f3` |
| `streams.o` | `0a4716fa20c151a23a2c0a14d03df13014b8562a772890c2dff4290b166cd518` |
| `fontepref.o` | `99862a2b68d2577dd29d50db05cd01d3ee4536ea32c8fc4b2438a1590d1bc6da` |
| Ligação parcial | `0aabb83265566e03bf0d9c071cca4d5ae43f6d9f2001f60b5969791f453802d2` |
| Vídeo original e com patch desligado, idênticos por `cmp` | `b321b53f574057ed4dd0b22b7b005630d917b2a864aab9477ca1ef1359b06726` |
| Vídeo com diagnóstico no SDK | `5ca485c1f8f75d79b47b27588421d27d0cc14d0e66c5b7524342008ad78a2f41` |

Na revisão anterior `f919974d9`, os módulos `streams.o` e `fontepref.o` também passaram pela compilação e ligação parcial. Os hashes foram `d2aec1a62604a955468874d94bc04d1e3fd54d44c8572e8b0b70d0a79c93cccc` e `45b281ce5b290344a3d6fb56c4f49aed9b63e43c9acf20212dc92b57b181e995`. A revisão posterior mudou `streams.c` e `streams.h`, motivo para recompilar ambas as unidades.

**Limites.** A compilação dos objetos deixa pendentes a ligação do aplicativo, a conferência das importações dinâmicas, o empacotamento e a execução na TV. O [ensaio anterior do daemon](../../../docs/pesquisa/play-aparelhos-21.md#por-que-manter-o-prazo-da-sonda-por-enquanto) mediu separadamente a sonda inicial de 256 bytes, com 25 casos ARMv7 e 25 AArch64 na VM. Aqui a pergunta é o estado do buffer durante uma nova espera. A medição física exige repetir a mesma mídia, trilhas e origem na C9 e correlacionar a nova linha com a imagem e os eventos do uMS. Nenhuma duração até a imagem pode ser deduzida destes ensaios.
