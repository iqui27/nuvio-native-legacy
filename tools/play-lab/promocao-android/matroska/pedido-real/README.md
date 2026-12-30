# Controle do pedido progressivo no Media3 1.8.0

**Com o pedido original da biblioteca, o protótipo M não foi acionado.** A, B e M voltaram ao byte zero após o clique na abertura. As três versões entregaram zero bytes pelo leitor serial em cada uma dessas tentativas. O ganho da [janela de prefixo](../prefixo/README.md) depende de a condição de elegibilidade aceitar o pedido efetivo.

## Resultados de 30 de dezembro de 2026

A [série com flags e cabeçalho](pedido.csv) tem 48 tentativas em ordens ABM e MBA. Cada combinação tem duas observações por versão. As 42 tentativas com HTTP válido produziram o mesmo SHA-256 da primeira amostra. As seis com eco de limite inválido durante a adoção do índice foram rejeitadas por `IOException`, duas por versão. A presença do cabeçalho também impediu B e M de registrar o tamanho validado nessa janela.

Medianas em milissegundos do clique à amostra, enquanto o GET inicial aguardava resposta.

| Atraso por GET | A | B | M | GETs |
| --- | ---: | ---: | ---: | ---: |
| 0 ms | 8,37 | 8,71 | 8,72 | 4 |
| 200 ms | 723,79 | 722,64 | 739,08 | 4 |
| 650 ms | 2.305,60 | 2.310,08 | 2.301,91 | 4 |

Nos três casos, os offsets foram 0, 0, 5.490.452.775 e 760. As pequenas diferenças entre medianas têm pouca utilidade com duas observações. A evidência principal é a sequência idêntica de pedidos, acompanhada dos eventos de transferência.

## Como foi medido

Esta verificação usa as mesmas JVMs de [A, B e M](../prefixo/README.md) e muda somente o `DataSpec` criado pelo adaptador do extrator. As séries originais permanecem como controles do cenário elegível, sem cabeçalhos. A comparação aqui trata da aplicabilidade ao fluxo progressivo de um MKV direto em uma revisão anterior à integração do suporte explícito ao pedido do Media3.

[O verificador](perfil.py) examina os JARs 1.8.0 já usados pelo ensaio com `javap`. `ProgressiveMediaPeriod.ExtractingLoadable.buildDataSpec` define a URI, a posição, a chave opcional, as flags 6 e os cabeçalhos. O teste assume a chave nula de `NvPlayer.itemMidia`. O valor 6 reúne `FLAG_DONT_CACHE_IF_LENGTH_UNKNOWN` e `FLAG_ALLOW_CACHE_FRAGMENTATION`. O único campo de `createIcyMetadataHeaders` é `Icy-MetaData` com valor `1`. Não se coleta qualquer header de usuário.

O leitor de reprodução pode tratar o mapa de cabeçalhos de forma diferente do preparador. A verificação observa a elegibilidade à troca na origem que recebe o `DataSpec`. O servidor oferece VOD sem metadados intercalados. Permanecem fora do ensaio o aplicativo inteiro, o decoder e o tempo até a imagem.

## Reprodução

Primeiro prepare [a bancada de prefixo](../prefixo/README.md) e rode `bash executar.sh testes` nela para produzir as classes em diretório privado. No mesmo host de ensaio, com as ferramentas desta pasta disponíveis, execute o comando abaixo apontando para a bancada preparada e um CSV novo.

```bash
bash executar.sh "$pasta/lab" pedido.csv
```

A classe do adaptador é compilada em diretório temporário privado separado e removida ao final. O comando `python3 -B conferir.py pedido.csv` revalida a série arquivada sem JVM.
