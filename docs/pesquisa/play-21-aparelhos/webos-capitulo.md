# Nome dos capítulos na TV
30/12/2026 · base 567e14c56fb97df2dd386e874c72812a51af1d90 · prova isolada na IBM AArch64, um núcleo em prioridade 19, sem aparelho e sem rede externa.

Ao selecionar uma cena, mtvCapitulo devolvia o endereço de c[i].nome de um vetor local. A proposta copia esse nome no destino de quem chamou. Sem nome, capituloNome escreve diretamente no destino, sem autocópia. Sem capítulo, a função continua devolvendo texto vazio. Em capacidades menores que 64 bytes, perdi_utf8_aparar retira um eventual caractere UTF-8 incompleto no fim.

A composição da linha de momentos cortava o nome após 60 bytes. Os 15 bytes do horário, 4 do separador, 63 do capítulo e 1 do terminador cabem nos 96 disponíveis. Por isso retirei o corte.

> **Depois da mescla com a `integracao/2.1`:** a base corrigiu o mesmo defeito guardando a lista de capítulos na folha até o fim do desenho. Ficou a versão da base, com o teste `tests/momentos_capitulos.sh`. O script abaixo saiu da árvore. Os resultados e hashes são da prova original.

## Prova reproduzível
Rodar `SANITIZE=1 bash tests/player_momentos_capitulo.sh`. O teste usa as funções reais de player.c e player_momentos_tv.inc, a rotina de UTF-8 de perdi.c e uma lista MKV em memória. Para testar a base, acrescentar somente o script à revisão de referência.

| Roteiro | Referência | Proposta |
| --- | --- | --- |
| Nome de 63 bytes com acento no limite de 60 | Destinos de 64 e 96 bytes sem o nome, linha cortada | Dois destinos e linha completos |
| GCC 15.2 e Clang 21.1.8, com e sem ASan e UBSan | 4/4 saíram com o erro esperado | 4/4 passaram |
| GCC 14.2.0 do SDK ARMv7 com -O2 -Werror=return-local-addr | Erro único na linha 108 | Compilou sem o aviso |

O teste descarta o retorno na primeira prova e compara só os bytes do destino. Ele confere a linha com um nome independente. A referência encerra nesse ponto sem observar o endereço inválido. A proposta também passou em chamadas consecutivas com buffers distintos, capítulo sem nome, destino de 0, 1, 5 ou 6 bytes, caractere incompleto e ausência de capítulo.

Passaram os controles player_chapter_credits, capmkv, marcacena, cenas e perdi. A ligação parcial de app, detail, player e video manteve os seis símbolos e as dez referências do fluxo do Play. Os objetos de app, detail e video ficaram idênticos. Uma segunda ligação com perdi.o também resolveu perdi_utf8_aparar. Esses testes não medem tempo de abertura, imagem exibida ou renderização em TV.

## SHA-256
- Original src/player_momentos_tv.inc `78f59416ff8b95733f95d63a1acb8d3f853d8e26410c449127cff5e477a9d027`
- Proposta src/player_momentos_tv.inc `88545bd80c31b67d4b298d9bf3a9809299db12a2b8e3d3f464d14255143f5708`
- tests/player_momentos_capitulo.sh `d42cdca5ef27f1101bc268c7c4d320f6a4bae3b82038f379582834b350967449`
- Conjunto ARMv7 original `96bcb038f0e5fe71a2e4f365eb1e092c3e3f8dda284e9f854994d975b4accacd`
- Conjunto ARMv7 proposto `f6cdc293ccede81ed3fe4398649080e598b86acd98c2b2d11c3a001ac93f17d8`
- Conjunto proposto com perdi.o `778cf371f6cc230ef644c0871436bf13bfbe535ca7b949de56f1951647ba4942`
