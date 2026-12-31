# Regressão integrada do Play na IBM

Em 30 de dezembro de 2026, a revisão `2480383638907a524b4bc88e212a4e1c0ae16f39` passou nos **31 roteiros do Play** em execução normal e com ASan e UBSan. Três deles passaram também com TSan. A ficha TPK acertou os **22 gestos** nos dois modos. Na revisão `7c56df9cd3649f42761a402b7b086c1ca221db1c`, os seis roteiros webOS passaram nos dois modos, incluindo os 22 casos de áudio DTS. Entre essas revisões, os únicos arquivos modificados dentro de `src/` e `tests/` foram quatro arquivos de teste da LG.

A VM Linux ARM64 executou os testes em espaços de rede isolados, com código montado somente para leitura e diretórios privados de trabalho. Não houve acesso aos aparelhos. Este ciclo verifica o comportamento do código e mantém separadas as medições de tempo até a primeira imagem, feitas em outras bancadas.

## Cobertura

| Grupo no CSV | Execução normal | Com ASan e UBSan | O que foi verificado |
| --- | ---: | ---: | --- |
| `play` | 31/31 | 31/31 | Prioridade, pedidos, cache, disponibilidade, recuperação, HLS e pré-busca |
| `extras` | 13/13 | 13/13 | Áudio, legenda, gestos, faixas TPK e escolha de arquivo |
| `farol` | 1/1 | 1/1 | Produtores de rede, decisão manual, teto, tamanho e corrida |
| `corte` | 1/1 | 1/1 | Execução explícita de `fonteia_qualidade.sh --exigir-mesmo-corte` |
| `ficha` | 1/1 | 1/1 | Onze ações da ficha em TPK e TPK40 |
| `tpk` | 5/5 | 5/5 | Abertura, fundo, reprodução presa, recorte e legenda gravada na imagem |
| `leg-tpk` e `leg-webos` | 2/2 | 2/2 | Ordem de preferência de legenda nas duas configurações |
| `linux` | 1/1 | 1/1 | Memória de legenda com a opção equivalente do vinculador Linux |
| `jni` | 1/1 | 1/1 | Lógica nativa de retomada Android com eventos simulados |
| `webos` | 6/6 | 6/6 | Áudio DTS, APIs webOS, buffer e referências da interface na versão de distribuição |

O CSV `execucoes-integracao.csv` reúne 62 execuções por modo e três com TSan. Essas 127 linhas representam execuções de roteiros e variantes. Várias percorrem o mesmo código. Uma célula vazia indica que o roteiro não forneceu aquela contagem.

- `troca_fonte` verificou 96 casos. `troca_fonte_app` completou 16 casos integrados, sendo 12 MP4 e quatro HLS. O roteiro de integração, `stalker_scheduler` e `fonteia_qualidade` também passaram com TSan.
- `tests/farol_produtores_rede.sh` terminou com sucesso no Linux, incluindo o vínculo de `src/farolacao_fonte.c`. Na segunda rodada, os produtores receberam opções ASan e UBSan em `CFLAGS`. Os testes auxiliares de provedores mantiveram as opções próprias do roteiro. A verificação de tamanho usa também `float-cast-overflow` e a de concorrência usa TSan em ambas as rodadas. Este resultado não valida o vinculador do macOS.
- A ficha repetiu 22/22 em `tests/okprimario_tpk.sh`. A sequência com 13 ms entre marcas de entrada e 1.033 ms entre despachos pediu Play. O gesto de 700 ms despachado em 1 ms abriu Fontes. O SHA-256 das linhas de alvo, PASS e FAIL foi `d6341efb7822c658f7a459a9ffb245392680e8c7e011f40206bbebd13c07fc45` nos dois modos, igual ao observado em `109b50a74`.
- `audioescolha` passou nas 62 verificações, `audiomemoria` em 21. A definição do rótulo de áudio e a memória de perfil são as mesmas de `122195f46`. A compilação com `-H` confirmou os caminhos do cabeçalho de escolha nos consumidores de áudio, inclusive os adaptadores nativos de Android, webOS e TPK.

## Antes e depois no webOS

Em `248038363`, o roteiro `dvaudio_dts_dv_lg` não encontrava oito funções de serviços do webOS no momento do vínculo. Outra falha de vínculo em `video_buffer_test_osd` envolvia cinco símbolos do Farol. A lista exata está em `webos-controles.csv`, junto dos códigos de saída. A revisão `7c56df9cd` resolveu os dois casos sem alterar o código do aplicativo.

O cabeçalho de teste `video_servicos_webos.h` compartilha os oito dublês usados para a proteção de tela e o proxy de vídeo. A compilação confirmou que as seis suítes incluíram esse mesmo cabeçalho. O roteiro do OSD passou a vincular `src/farolanel.c`, `src/farolerro.c` e `src/fontesonda.c`. Além dos contadores do buffer, ele conferiu os símbolos de distribuição de `player.c`, `video.c` e `ramoverlay.c`.

Os testes webOS usam o código de vídeo e o fluxo DTS reais com serviços de plataforma simulados. A presença de imagem, HDR, saída de áudio e tempos de exibição na TV física exigem medição no aparelho.

## Condições da execução

Os roteiros com suporte a `SANITIZE=1` receberam essa opção. Nos demais, o compilador recebeu as opções de verificação de endereço e comportamento indefinido diretamente. A detecção de vazamentos estava ligada. `fontevolta_persistir` foi repetido com a variável removida no modo normal porque o roteiro habilita instrumentação com qualquer valor não vazio, inclusive zero.

Alguns roteiros exigiram ajustes do ambiente Linux antes de executar. `inicio_trilhas`, `stalker_scheduler` e `guia_stream_headers` precisaram do diretório de inclusão do SDL2. `i613` e `video_android_retomada` usaram o cabeçalho JNI compatível do Emscripten disponível na VM e C GNU11. Para `i613`, os nomes das estruturas JNI foram alinhados aos do cabeçalho disponível. O teste de retomada usou `JNI_ONLY=1`. Para `legmemoria`, a opção Darwin `-Wl,-dead_strip` foi convertida para `-Wl,--gc-sections` e a ligação incluiu a biblioteca matemática. O CSV registra as execuções após configurar essas dependências. Não houve instalação de SDK, compilação de aplicativo móvel, execução do Media3 ou acionamento de uma TV.

## Integridade

Cada arquivo foi conferido por SHA-256 contra a revisão indicada. Para os manifestos de origem, as linhas foram ordenadas por caminho relativo e contêm o hash hexadecimal de cada arquivo, dois espaços, o caminho e fim de linha LF. Os conjuntos se sobrepõem.

| Conjunto | Arquivos | SHA-256 do manifesto |
| --- | ---: | --- |
| Integração `248038363` | 1.891 | `70e2e6bce513802cea4f92a687189d84b5144aef10628afde19060883bbd5324` |
| Ensaios adicionais TPK `248038363` | 331 | `6de6c23625d89dd946ed4ff4c7742baecb7cd25f170a757b10bd6a81aba6a818` |
| Controle LG `248038363` | 320 | `2e85f670207a1b7439df3686d1ed90e21eb60d18886a7b533e1c6be977f71dac` |
| Verificação LG `7c56df9cd` | 321 | `f64d68f7155b23a91c6a6e42a3b8788bf184e7780e6e26247909d712a07783ab` |

| Arquivo do reparo LG | SHA-256 |
| --- | --- |
| `tests/video_servicos_webos.h` | `b9226b946728e03f79ee47803ad2c56ec712d31d35f60fb24613e6ed6655904c` |
| `tests/dvaudio_dts_dv_lg.c` | `1fb5416e0bf06b3948345ca1fed184a80c627e035373407ac5ee407e7ade6790` |
| `tests/video_acb_lg.c` | `10ca6222ca5bd7e113741d10452638d34a84e55d5734d3c1d4f6af34e4a51e7d` |
| `tests/video_buffer_test_osd.sh` | `cea2716554ef6427a15db6b12487ac175781ebd5612730df82b2f6e02fd68866` |

Os arquivos de resultados podem ser conferidos com `shasum -a 256 -c SHA256SUMS` nesta pasta.
