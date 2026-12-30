# Tizen x86-64 · compilação limpa da integração

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

A revisão `4dfdf63fb9905c58faaaee0507b4934dda975091` produziu a biblioteca compartilhada e o host .NET Release `2.1.0` do emulador Tizen x86-64. Esta verificação terminou na montagem temporária sem assinatura. Não houve instalação, envio para loja ou execução da revisão em equipamento ou emulador.

## Fontes e recompilação

A transferência privada incluiu 4.111 arquivos permitidos, 178.805.306 bytes. Cada arquivo foi verificado contra o identificador do objeto Git da revisão. O conjunto contém os módulos e recursos de produto necessários ao alvo. Valores de configuração externa permaneceram vazios. Somente a versão recebeu um valor. A medição de imagem e continuidade R/J usou cópias instrumentadas de outras revisões. Seu resultado não certifica a velocidade desta compilação.

Desde `248038363`, os arquivos de produto alterados nesta seleção foram `src/ajustes.c`, `src/app.c`, `src/detail.c`, `src/fileiras.c`, `src/fontepref.c`, `src/ialegtrad.c`, `src/ialegtrad_base.c`, `src/ialegtrad_lote.c`, `src/mdbimport.c`, `src/mdbprevia.c`, `src/player.c`, `src/streams.c`, `src/ajustes_r2_icones.inc`, `src/ajustes_tri_dados.inc`, `src/ajustes_ux_dados.inc`, `src/ajustes_ux_fileiras.inc`, `src/ajustes_ux_interacao.inc`, `src/ajustes_ux_tela.inc`, `src/ajustes_ux_visual.inc`, `src/cinemab.inc`, `src/corrida.inc`, `src/fileiras.h`, `src/fontepref.h`, `src/ialegtrad_base.h`, `src/ialegtrad_lote.h`, `src/mdbimport.h`, `src/mdbprevia.h`, `src/player.h`, `src/streams.h`. A árvore de saída começou vazia. A compilação gerou 633 objetos e outros tantos arquivos de dependências para 633 unidades C. Os registros do compilador indicam 103 unidades distintas que incluem pelo menos um arquivo de inclusão alterado, direta ou indiretamente. Incluindo os 12 arquivos C alterados, o conjunto abrange 103 unidades. Todas foram recompiladas. Os SHA-256 dos 29 arquivos alterados conferem com a revisão.

| Cabeçalho ou arquivo de inclusão | Unidades recompiladas |
|---|---:|
| `src/ajustes_r2_icones.inc` | 1 |
| `src/ajustes_tri_dados.inc` | 1 |
| `src/ajustes_ux_dados.inc` | 1 |
| `src/ajustes_ux_fileiras.inc` | 1 |
| `src/ajustes_ux_interacao.inc` | 1 |
| `src/ajustes_ux_tela.inc` | 1 |
| `src/ajustes_ux_visual.inc` | 1 |
| `src/cinemab.inc` | 1 |
| `src/corrida.inc` | 1 |
| `src/fileiras.h` | 23 |
| `src/fontepref.h` | 6 |
| `src/ialegtrad_base.h` | 1 |
| `src/ialegtrad_lote.h` | 3 |
| `src/mdbimport.h` | 2 |
| `src/mdbprevia.h` | 1 |
| `src/player.h` | 45 |
| `src/streams.h` | 70 |

A lista completa está em [dependências](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-continuar/headers.json), incluindo os consumidores dos cabeçalhos de áudio e legenda conferidos na compilação anterior. Veja também o [inventário verificado](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-continuar/source-check.json).

## Integridade e limites

- A etapa nativa seguiu a receita de `tools/tpk/x64.sh` com o SDK Linux amd64 local, GCC 8.3.0, `-O2 -fPIC` e `--no-undefined`. A biblioteca é ELF64 x86-64 `ET_DYN` com nome `libnuvio.so`, sem `PT_INTERP` ou `DF_1_PIE`. A maior versão GLIBC exigida foi 2.28.
- O host usou .NET SDK 10.0.402, Tizen SDK 10.0.126, `net6.0-tizen8.0`, perfil TV API 8 e dependências locais. A DLL contém um cabeçalho CLI e metadados gerenciados. O código C# selecionado declara 35 nomes distintos de funções nativas. A tabela `ImplMap` da DLL contém 35 nomes de funções da biblioteca. Todos os nomes verificados correspondem a exportações ELF. A conferência de nomes não garante assinaturas ou funcionamento em execução.
- O MSBuild parou em `_TizenPrepareTpkPackage`. A partir da mesma pasta `tpkroot`, duas montagens independentes com `zipfile` produziram o mesmo SHA-256, em ordem de caminho, hora fixa e DEFLATE 6. Trata-se de repetição da compactação sobre a mesma árvore. Os 2.137 arquivos passaram em CRC e SHA-256 e foram conferidos 12 itens obrigatórios, incluindo o manifesto. A biblioteca e a DLL correspondem aos arquivos originais de saída.
- O compilador nativo registrou cinco avisos. Houve duas redefinições de `_GNU_SOURCE` em `fontesonda.c` e `miniatura_android.c` e três alertas de possível tamanho excessivo de alocação em `guia.c`, linhas 4984–4986. O host registrou 8 × `CS0162`, 1 × `CS0649`, 3 × `NETSDK1138`. O SDK informou o fim de suporte do alvo e o C# registrou código inacessível e um campo sem atribuição. O efeito em execução não foi medido. Esta prova não cobre ARM, P2P ou TV física.

## Recibos de verificação

| Item | SHA-256 |
|---|---|
| ZIP temporário sem assinatura, 80.960.689 bytes | `2d5fde4d400dde03ce730e5377179076ff35356cb4641ab66f5ad7bfedf35eed` |
| `lib/libnuvio.so` | `866d5b33d938b1f78d83ca66556f89d8321d186e4761d0adbfa72e25e6c03989` |
| `bin/NuvioTpk.dll` | `8ce14d074db20713654a6278a5cff80de52875edf97e4c706a77d4fe55925fa6` |
| `tizen-manifest.xml` | `dd0cb3aae14e0263a971fcc2d808112337d609899f257a812a658b0a0292500c` |
| Dependências nativas, cópia TAR | `f16e5fe7001eea5e6846557fbf9802a671fd7c3236ee728dce6e4af7d50c1666` |

Os [dados de integridade](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-continuar/integrity.json) identificam o artefato desta verificação. A primeira passagem do verificador precisou de uma correção na importação de `Counter`. A conferência foi repetida sobre a mesma árvore compilada. Após as verificações, a área temporária exclusiva do produto e o ZIP sem assinatura foram removidos.
