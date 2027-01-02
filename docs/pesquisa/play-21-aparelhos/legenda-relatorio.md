# Preservar a legenda manual entre episódios

Em 30/12/2026 a bancada comparou `56682f71b` com `248038363` usando a mesma versão de `tests/legmem_ordem.c`, `tests/legmem_ordem.sh` e `tests/legmemoria.c`. Os arquivos comuns da bancada variaram apenas em `src/faixas.c` e no comentário da estrutura em `src/legmemoria.h`. A implementação de persistência, a classificação de idiomas e o formato do arquivo de preferências permaneceram idênticos.

## Resultado por ramo do seletor

| Ramo | Modo | Passaram antes | Passaram depois |
| --- | --- | --- | --- |
| Comum | normal | 10/35 | 35/35 |
| Comum | asan_ubsan | 10/35 | 35/35 |
| TPK | normal | 10/37 | 37/37 |
| TPK | asan_ubsan | 10/37 | 37/37 |
| webOS | normal | 10/37 | 37/37 |
| webOS | asan_ubsan | 10/37 | 37/37 |

A matriz foi construída para revelar conflitos conhecidos. A taxa de falhas da referência não estima a frequência desses conflitos em filmes reais. A coluna de plataforma identifica a compilação em Linux com os ramos C da interface da TV. Não houve execução em TV, uso de SDK ou medição do tempo até a imagem neste teste.

## O que mudou

* O número da faixa e o idioma não bastam quando o episódio seguinte usa aquele número para uma função diferente. Uma legenda completa salva não é substituída por letreiros ou forçada. Uma escolha manual de forçada tenta a mesma classe no idioma desejado mesmo com áudio diferente ou com a ativação automática de forçadas desativada.
* SDH e completa usam a indicação salva `c`. A troca entre elas requer um rótulo anterior inequívoco, um destino identificado e um único melhor resultado no idioma desejado. A seleção usa a afinidade regional do aplicativo e evita substituir uma faixa pt-BR por uma de Portugal de menor afinidade nessa comparação.
* Nas TVs que informam primeiro o número e o idioma, a decisão continua pendente até chegarem os tipos ou vencer o limite de seleção já existente. O código age depois de `player_com_video` e mantém a leitura de MKV existente. A bancada exercitou as chamadas em 1000, 1016, 1032, 1048 e 1064 ms, com o início idempotente da sonda modelado como nos backends. A leitura simulada conclui em 1500 ms no caso de resposta tardia.
* As três verificações finais cobrem o último milissegundo antes do limite e o próprio limite, uma troca manual durante a espera e a opção de desligar a legenda. Cada verificação inclui a pré-condição de não decidir antes da chegada dos metadados. Uma falha desses controles na base, sozinha, não demonstra que uma ação manual já registrada foi desfeita.
* Registros antigos sem indicação de tipo, faixas sem nome conclusivo, duplicatas empatadas, PGS, perfil e memória de add-ons conservam seus caminhos anteriores. A suíte de TV inclui também duas verificações de ocultação de uma faixa ASS quando a imagem contém a legenda gravada.

O CSV mostra índices iniciados em zero, com -1 quando nenhuma legenda foi selecionada no instante avaliado. As linhas `prazo`, `manual` e `desligar` são condições booleanas. O valor 1 indica que todas as pré-condições e o resultado foram atendidos.

## Reprodução

Linux ARM64, GCC 15.2.0, SDL2 2.32.10, Bash, Python 3, pkg-config, pthreads, libm e sanitizadores de endereço e de comportamento indefinido. Uma compilação por vez em diretório privado isolado, sem rede. O tempo de cada script abaixo inclui compilação e execução.

```bash
export ASAN_OPTIONS=detect_leaks=1:halt_on_error=1
export UBSAN_OPTIONS=halt_on_error=1
for modo in 0 1
do
  SANITIZE="$modo" bash tests/legmem_ordem.sh
  SANITIZE="$modo" LEGMEM_ALVO=tpk bash tests/legmem_ordem.sh
  SANITIZE="$modo" LEGMEM_ALVO=webos bash tests/legmem_ordem.sh
  SANITIZE="$modo" bash tests/legpre.sh
done
```

Os sete demais roteiros existentes foram executados com um adaptador temporário de compilador para Linux. O adaptador troca `-Wl,-dead_strip` por `-Wl,--gc-sections`, inclui `-DNV_LINUX_DESKTOP -I/usr/include/SDL2 -pthread -g -lm` e acrescenta `-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all` no modo instrumentado. Nenhuma asserção foi removida. Os scripts de ordem e pré-carregamento já suportam Linux diretamente.

| Script e alvo | Antes normal | Antes ASan/UBSan | Depois normal | Depois ASan/UBSan |
| --- | --- | --- | --- | --- |
| legmem_ordem.sh (Comum) | 4,597 s | 8,757 s | 4,765 s | 9,203 s |
| legmem_ordem.sh (TPK) | 4,920 s | 9,375 s | 5,100 s | 9,880 s |
| legmem_ordem.sh (webOS) | 4,835 s | 9,422 s | 5,009 s | 9,582 s |
| legmemoria.sh | — | — | 1,760 s | 3,725 s |
| legmem_383.sh | — | — | 1,725 s | 3,709 s |
| legmem_pgs_legacy.sh | — | — | 0,214 s | 0,455 s |
| linguas.sh | — | — | 0,267 s | 0,461 s |
| legenda_sdh743.sh | — | — | 0,420 s | 0,740 s |
| legenda_auto_regional.sh | — | — | 2,074 s | 3,998 s |
| legia_faixas.sh | — | — | 2,957 s | 5,692 s |
| legpre.sh | — | — | 6,152 s | 12,258 s |

## SHA-256 dos arquivos centrais

```text
antes  3420d1c8250c7570ef3713ae7cfa0f488c94471835b2050888b118bb5a88af6c  src/faixas.c
antes  a9275b714482924f27c3e7610ea0bfdab763d97d2a4ac3b2d5d35320a65a48eb  src/legmemoria.h
ambos  607c91124a82b4017ddb6794fb7c1857fc99d5d28e1ad2f07d9fed0aab42e740  tests/legmem_ordem.c
ambos  3dd091db9f71016df1e7e564682c6ce75c81135681bbf64db9e3a91375d55a25  tests/legmem_ordem.sh
ambos  923d79e986a0580df4c66d123428771fcc8a97e67806553eda4d1554b3a75e83  tests/legmemoria.c
depois a1f2c4da9bfcab1a7e43d3c92c698f126af2b6e48826d4f8afb0bc1dff2170c8  src/faixas.c
depois c7eef034ae5d67bc57bbdade2a39e05f472aa54ed3fccc1e9bb26bff335d2ff2  src/legmemoria.h
ambos  f927e8cae29bacd61bd13e1cc0b3d361308a8f297debdd7682c36c7d79407415  src/legmemoria.c
ambos  d1b1e000974411ed0e7c87cee3b4150652b6ef5989ad14cec522b37840c2fff9  src/linguas.c
ambos  7afb7c67e8ee80fbfaf2452910f337ba7b877c8493e02ebded70251fff7ea0cb  src/audioescolha.h
depois 58abd90f5051db13ba5785b81959ffc48f4f1123d4c55546f8fab6119068111c  tests/legpre.c
depois d75e1c20de5b6cee521dae4651ba7fa4ecfaec07d6af1b8d8fcb82192aa88de8  tests/legpre.sh
```
