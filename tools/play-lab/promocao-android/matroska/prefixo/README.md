# M, um único read de até 4 KiB na abertura de MKV

**Na abertura adotada, M entregou a primeira amostra 659 ms antes de B com 650 ms de atraso por GET.** Foi preciso receber o cabeçalho até o primeiro salto em uma única leitura. Em quatro cenários de resposta curta o ganho desapareceu. O protótipo fica restrito à bancada.

## O que mudou

[O patch](prefixo.patch) só se aplica sobre a cópia isolada do leitor B extraída de `4f737ec9a`. [A série principal A/B](../README.md) permanece inalterada. A condição de B já exige a promoção válida de uma ficha em preparo, mesma rede, origem HTTP direta e resposta validada. M ainda exige a primeira leitura de exatamente 4 bytes em arquivo de extensão MKV, maior que 1 MiB, desde a posição zero, sem chave, cache, faixa limitada ou dados personalizados.

M pede até 4.096 bytes nessa única leitura serial. Entrega ao extrator no máximo os 4 solicitados. Só retém a sobra se encontrar a assinatura EBML `1A45DFA3`. Cada leitura seguinte confere a carga, a rede e a fábrica de destino. Esgotada a sobra, apenas nova demanda permite reabrir, no contador lógico entregue ao extrator. Trocas de fonte, rede, abertura e fechamento descartam a sobra. Uma assinatura incorreta também descarta a sobra e pode custar até 4.092 bytes adicionais. A assinatura comprova o cabeçalho EBML. O próprio Media3 continua validando o contêiner.

## Resultados de 30 de dezembro de 2026

A [série completa](prefixo.csv) usa a mesma amostra de 48 s do ensaio principal. São 144 rodadas B/M com respostas HTTP válidas e 30 controles A/B/M com servidor configurado para ecoar um limite inválido. Os 172 sucessos entregaram a mesma amostra, com SHA-256, PTS e posição de salto constantes. As duas rejeições esperadas ocorreram em A, ao adotar o GET do índice no servidor que ecoa o fim de faixa além do arquivo. B e M limitaram corretamente o pedido no mesmo caso. Essa vantagem de compatibilidade já existe em B.

Medianas de quatro observações por lado na adoção durante o GET de abertura, ordens BMMB e MBBM. Os bytes escritos pelo servidor são cumulativos até a primeira amostra e incluem todas as conexões.

| Atraso por GET | Taxa por conexão | B até amostra | M até amostra | GETs B → M | Bytes no socket B → M |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0 ms | 16 MiB/s | 8,33 ms | 7,85 ms | 4 → 3 | 133.569 → 117.185 |
| 200 ms | 16 MiB/s | 730,76 ms | 522,85 ms | 4 → 3 | 133.569 → 125.377 |
| 650 ms | 16 MiB/s | 2.305,25 ms | 1.646,45 ms | 4 → 3 | 133.569 → 117.185 |
| 200 ms | 1 MiB/s | 808,08 ms | 600,44 ms | 4 → 3 | 133.569 → 117.185 |

Com 650 ms por GET, os quatro valores em B ficaram entre 2.302,5 e 2.309,6 ms, os de M entre 1.633,5 e 1.654,5 ms. As contagens do `TransferListener` mostram o custo. O extrator recebeu 97.715 bytes nos dois lados. Em M a fonte transferiu 101.051 bytes, pois 3.336 dos 4.096 voltaram a ser lidos no retorno ao Cluster. O servidor escreveu menos na mediana porque um GET inteiro deixou de existir. As duas métricas observam pontos diferentes do fluxo. Todos os eventos de início tiveram encerramento e o orçamento de conexões voltou ao limite livre.

### Primeiro bloco seguido de pausa

O GET de preparo envia apenas o bloco indicado e espera 700 ms. As demais requisições mantêm 50 ms de atraso por GET e 16 MiB/s. Cada linha inclui quatro observações por lado.

| Bloco inicial | B até amostra | M até amostra | GETs em M |
| ---: | ---: | ---: | ---: |
| 2 B | 203,43 ms | 197,01 ms | 4 |
| 4 B | 198,19 ms | 206,30 ms | 4 |
| 256 B | 200,39 ms | 199,00 ms | 4 |
| 759 B | 198,62 ms | 197,89 ms | 4 |
| 760 B | 208,86 ms | 152,21 ms | 3 |
| 4.096 B | 201,31 ms | 139,75 ms | 3 |

Em M a leitura inicial levou no máximo 34,71 ms e a primeira amostra chegou em até 215,34 ms nesses controles. O leitor não esperou pelo fim da pausa para completar o prefixo. O limiar de 760 bytes pertence a esta mídia e não aparece no patch. Outros arquivos podem levar mais de 4 KiB até o primeiro salto. O caso de 4 bytes ficou 8,11 ms mais lento na mediana, com a mesma quantidade de GETs.

Os controles sem preparo, com 4 bytes já lidos e com adoção no índice ou no retorno preservaram o padrão de GETs de B. As pequenas diferenças não sustentam benefício geral. O experimento usa JVM e HTTP local sem cache. As medições não estimam a incidência da janela na TV nem o tempo até imagem. A pilha HTTP do aparelho pode devolver outra quantidade de bytes no primeiro read.

## Reprodução

Na raiz do projeto, faça a preparação em pasta privada.

```bash
umask 077
pasta=$(mktemp -d)
bash tools/play-lab/promocao-android/matroska/prefixo/preparar.sh "$pasta/lab"
```

No host de ensaio use os [pré-requisitos da série principal](../README.md), JUnit 4.13.2 e Hamcrest Core 1.3 em cache. A preparação requer também o utilitário `patch`. É possível copiar o `source.mkv` sintetizado pelo ensaio principal para a pasta antes de executar. Sem esse arquivo a ferramenta gera uma amostra nova.

```bash
cd "$pasta/lab"
bash executar.sh testes
bash executar.sh prefixo.csv
```

Os 110 testes existentes passaram sem alterações e os [dez controles novos](PrefixoTest.kt) cobrem esgotamento, cancelamento, reabertura, troca de rede e fábrica, assinatura incorreta, cache, chave e pedido de outro tamanho. A análise do CSV arquivado pode ser repetida com `python3 -B analise.py prefixo.csv` na pasta preparada, junto ao `rodadas.py` da série principal.
