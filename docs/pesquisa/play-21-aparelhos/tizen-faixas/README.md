# Tizen · conferência de compilação sem instrumentação

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

A revisão `2480383638907a524b4bc88e212a4e1c0ae16f39` gerou a biblioteca nativa e o host .NET Release para **emulador x86-64**, versão 2.1.0. A conferência partiu de 4.109 arquivos permitidos (178.782.851 bytes) comparados com os identificadores Git. Não foram incluídos materiais do ensaio instrumentado, dados de conta ou credenciais. Das variáveis de produto, somente a versão recebeu um valor.

## Áudio e legendas

A árvore de compilação começou vazia. As 632 unidades C da receita do emulador foram recompiladas, cada uma com um objeto novo e um arquivo de dependências do GCC. Os arquivos `.d` apontaram 11 unidades distintas dependentes dos três cabeçalhos alterados. Os SHA-256 dos cabeçalhos conferem com os da revisão selecionada.

| Cabeçalho | Quantidade | Unidades recompiladas incluindo dependências indiretas |
|---|---:|---|
| `src/audioescolha.h` | 10 | `src/ajustes.c`, `src/app.c`, `src/audioescolha.c`, `src/audiomemoria.c`, `src/faixas.c`, `src/modonoite.c`, `src/player.c`, `src/sync.c`, `src/video.c`, `src/video_tpk.c` |
| `src/audiomemoria.h` | 4 | `src/ajustes.c`, `src/app.c`, `src/audiomemoria.c`, `src/sync.c` |
| `src/legmemoria.h` | 5 | `src/ajustes.c`, `src/faixas.c`, `src/legmemoria.c`, `src/player.c`, `src/sync.c` |

## Integridade

- Núcleo Linux amd64, GCC 8.3.0, `-O2 -fPIC`, dependências nativas locais e `--no-undefined`, seguindo a etapa C de `tools/tpk/x64.sh`. O maior requisito de GLIBC foi 2.28. O utilitário `file` informou `pie executable`. A verificação adicional do ELF confirmou uma biblioteca compartilhada x86-64 com `ET_DYN` e `SONAME=libnuvio.so`, sem `PT_INTERP` ou `DF_1_PIE`.
- Host .NET SDK 10.0.402, Samsung Tizen SDK 10.0.126, `net6.0-tizen8.0`, perfil TV API 8. O PE contém o cabeçalho CLI. As 35 importações distintas de `libnuvio.so` verificadas no host correspondem a funções exportadas pela biblioteca. Essa verificação cobre os nomes. A compatibilidade das assinaturas em execução requer um teste próprio.
- A montagem no MSBuild parou em `_TizenPrepareTpkPackage`. A partir de `tpkroot`, uma rotina local com `zipfile` montou o ZIP de conferência em ordem determinada pelo caminho, hora fixa e DEFLATE 6. Os 2.137 arquivos passaram em CRC e SHA-256 contra a árvore de compilação. Foram conferidos 12 itens obrigatórios, incluindo o manifesto, além da correspondência dos bytes da biblioteca e da DLL.
- Avisos do compilador C, 5 ocorrências. O host registrou 8 × `CS0162`, 1 × `CS0649`, 3 × `NETSDK1138`. O GCC indicou duas redefinições de `_GNU_SOURCE` em `fontesonda.c` e `miniatura_android.c` e três alertas sobre possíveis tamanhos de alocação nas linhas 4984 a 4986 de `guia.c`. O SDK alertou sobre o fim de suporte do framework de destino e o compilador C# apontou código inacessível e um campo sem atribuição. O efeito desses avisos em execução não foi avaliado.

## SHA-256

| Item | SHA-256 |
|---|---|
| ZIP sem assinatura, 80.955.499 bytes | `42b8090d7dc8d6657c7531ebbb38f36d1971d53b41505728adc028f2a42ba041` |
| `lib/libnuvio.so` | `5c75dcdcdf8261204c6c34d85161d55a3b6c945c0f405adc224815a62d228663` |
| `bin/NuvioTpk.dll` | `d41439b41f4d502ec727e869a6e6926144287828ade8990b0f529314e791a826` |
| `tizen-manifest.xml` | `dd0cb3aae14e0263a971fcc2d808112337d609899f257a812a658b0a0292500c` |
| Cópia TAR das dependências nativas | `f16e5fe7001eea5e6846557fbf9802a671fd7c3236ee728dce6e4af7d50c1666` |

Veja os registros de [fontes](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-faixas/source-check.json), [dependências](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-faixas/headers.json) e [integridade](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-faixas/integrity.json). O hash identifica o ZIP temporário desta compilação. Nenhuma assinatura, instalação, publicação, execução em emulador, validação ARM ou TV física ocorreu para **esta revisão**. A conferência de compilação não mede reprodução ou seleção efetiva das faixas. O ensaio de clique até imagem usou a revisão instrumentada `109b50a74` e a referência `9d62925c3`.
