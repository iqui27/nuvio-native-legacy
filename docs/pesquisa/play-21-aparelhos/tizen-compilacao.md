# Tizen · compilação de conferência do núcleo integrado

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

Em 30/12/2026, a revisão `5e842f17b2c2952a6f41c57360b15daae9cf518d` gerou a biblioteca nativa e o host .NET Release para **emulador x86-64**, versão 2.1.0. A conferência parte dos 4.120 arquivos permitidos da revisão (178.872.595 bytes), validados contra os identificadores dos blobs. Nenhum arquivo de perfil, credenciais ou instrumentação do ensaio foi fornecido ao build. Das variáveis de produto, só a versão recebeu um valor.

## Alcance

- Núcleo em Linux amd64 com GCC 8.3.0, `-O2 -fPIC`, dependências locais isoladas e ligação com `--no-undefined`, seguindo a etapa C de `tools/tpk/x64.sh`. O maior requisito de GLIBC encontrado foi 2.28. O ELF64 x86-64 é uma biblioteca compartilhada. Embora o utilitário `file` do contêiner tenha impresso `pie executable`, os cabeçalhos mostram `ET_DYN`, `SONAME=libnuvio.so`, sem `PT_INTERP` e sem `DF_1_PIE`.
- Host .NET SDK 10.0.402, Samsung Tizen SDK 10.0.126, `net6.0-tizen8.0`, perfil TV API 8. O PE traz o cabeçalho CLI. As 35 funções distintas importadas de `libnuvio.so` identificadas nos fontes usados pelo host estão no binário gerenciado e têm símbolo de função exportado no ELF. Isso verifica nomes, sem comprovar assinaturas e comportamento em execução.
- MSBuild limitado a `_TizenPrepareTpkPackage` para a etapa de pacote. O ZIP de conferência foi montado com `zipfile` a partir de `tpkroot`, ordem determinada pelo caminho, horário fixo e DEFLATE 6. Todos os 2.137 arquivos passaram em CRC e SHA-256 contra a árvore da compilação. Foram verificados 12 itens obrigatórios, incluindo o manifesto. Também foram comparados os bytes da biblioteca e da DLL com as saídas de compilação e examinados os nomes de arquivos para evitar inclusão de contas, chaves e assinaturas.

## Avisos de compilação

O GCC compilou 632 arquivos C e registrou cinco avisos. Dois envolvem a redefinição de `_GNU_SOURCE` em `fontesonda.c` e `miniatura_android.c`. Os outros três tratam dos intervalos possíveis de tamanho para `malloc` em `guia.c`, linhas 4984–4986. O host registrou oito ocorrências de CS0162 (código inacessível), uma de CS0649 (campo sem atribuição) e três do mesmo NETSDK1138, que alerta para o fim de suporte do framework de destino. Essa conferência não avaliou os efeitos desses avisos em execução.

## SHA-256

| Item | SHA-256 |
| --- | --- |
| ZIP de conferência sem assinatura, 80.947.152 bytes | `789efd41cd5e2479ba1f31cf243d9dcaa99f6c15ed627e3bdb1a88913dc823f9` |
| `lib/libnuvio.so` | `68fcf41d12f3bf64ec74f02c68a7c7138788663a49662852277e5e085bc56814` |
| `bin/NuvioTpk.dll` | `5271d9fd0dc0684e60949441e759e443a11f184581cdc876fae4510b61bbfaf9` |
| `tizen-manifest.xml` | `dd0cb3aae14e0263a971fcc2d808112337d609899f257a812a658b0a0292500c` |
| Cópia TAR das dependências nativas | `f16e5fe7001eea5e6846557fbf9802a671fd7c3236ee728dce6e4af7d50c1666` |

O ZIP representa o conteúdo preparado localmente. O hash identifica só esse arquivo temporário e pode variar em outra compilação. Não houve assinatura, publicação, instalação, teste em TV, validação ARM ou teste de P2P. Os tempos de clique até imagem pertencem às revisões P e T da bateria anterior. Esta compilação não mede a latência de `5e842f17b`.

A pasta temporária, a cópia das dependências e o ZIP foram removidos após a conferência. A remoção foi verificada. As evidências conservadas são este registro, as [contagens dos arquivos de entrada](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-arquivos.json) e os [metadados de integridade](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-integridade.json).
