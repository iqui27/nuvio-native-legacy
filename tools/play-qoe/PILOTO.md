# Quando a evidência do piloto permite avançar

Esta calculadora atende ao cenário de **um primeiro Play elegível por instalação**, com grupos independentes atribuídos antes de observar o resultado. Ela só lê contagens locais. Não inicia coleta nem distribui uma versão. Os [ensaios em TVs e emulador](../../docs/pesquisa/play-aparelhos-21.md) repetem cliques nos mesmos aparelhos e não são entradas válidas para esta comparação de instalações.

## Pergunta de produto

Há evidência de que mais pessoas conseguem assistir de primeira, com a mesma qualidade e sem responder a perguntas técnicas? A regra numérica abaixo é uma **proposta conservadora** para o objetivo principal do [plano](../../docs/pesquisa/play-instantaneo-21.md#5-como-decidir-se-vale-publicar). Defina a família, os tamanhos, as datas de avaliação e a comparação de interesse antes do piloto. Separe modelos, condições de preparo e formatos quando fizerem parte da pergunta. Garanta que a origem da atribuição, os critérios de entrada e a cobertura de medição sejam equivalentes nas duas versões.

1. Sortear a variante por instalação e mantê-la fixa. Escolher o primeiro pedido elegível segundo regras comuns anteriores ao tratamento. Não selecionar usuários a partir do sucesso, da presença do quadro ou da chegada da reserva.
2. Garantir que o denominador venha da intenção de assistir, inclusive se o aplicativo fechar antes de criar o player. Conferir a proporção sorteada e o número de intenções comparáveis. Se houver perda diferencial, investigar antes de interpretar o ensaio.
3. Conferir a primeira cena com marca de tempo reconhecível, o episódio, edição, ponto, qualidade, áudio e legenda no início e após 30 s. O sinal do player e [os eventos de QoE](README.md) ajudam no diagnóstico. Sozinhos não atestam a saída. Uma estimativa sem validação, uma observação interrompida e a falta de um marco obrigatório ficam em incompletos.
4. Separar alterações deliberadas da pessoa e exigências de PIN, sala e perfil. Nunca dispensar uma autorização para responder à meta. Erro de perfil, título, ponto ou qualidade requer ação mesmo se a média melhorar.

## Contagens de cada grupo

| Campo | Interpretação |
|---|---|
| `total` | Instalações com primeiro pedido elegível atribuído ao grupo, incluindo as sem resultado. |
| `diretos` | Cena certa em até 2 s, mesma carga por 30 s sem pausa de rede, pergunta técnica ou troca, com todos os atributos confirmados. |
| `falhas` | Pedido definitivamente encerrado sem conseguir exibir a cena. Se não for possível decidir, registrar como incompleto. |
| `pausas` | Ao menos uma interrupção por falta de dados nos 30 s após obter a cena. Contar uma vez por instalação. |
| `incompletos` | Observação insuficiente para classificação. Inclui desistência sem diagnóstico conclusivo. |
| `violacoes` | Instalações com violação conhecida de autorização, conteúdo, posição ou qualidade. É uma anotação adicional sobre os casos fora de `diretos`. |

Os quatro desfechos depois de `total` são mutuamente exclusivos. O restante contém as demais saídas completas, por exemplo, uma cena correta com continuidade que chegou em 3 s. Um mesmo pedido com várias pausas entra apenas uma vez. As taxas de interrupção e falha usam todas as instalações elegíveis. O contador de violações pode coincidir com uma dessas saídas.

As contagens aceitas são números inteiros de 0 a 100 milhões, com pelo menos uma instalação em cada grupo. Esse teto delimita a precisão numérica testada no roteiro. O atributo `avaliacoes` cobre **todas** as oportunidades planejadas de tomar decisão, incluindo cortes, famílias, comparações e momentos. Um resultado para uma família em uma data usa 1. Quatro datas em três famílias com uma comparação por família usam 12. Repetir a análise até conseguir o resultado desejado invalida a interpretação. As contagens devem vir de um protocolo de teste válido. O arquivo não comprova sorteio, independência nem qualidade de captura.

## Executar

Na raiz do repositório, Python 3.10 ou superior. Tome como referência o [JSON sintético](piloto-sintetico.json). Não exporte identificadores, títulos, URLs ou eventos brutos.

```sh
python3 -B -E tools/play-qoe/piloto.py --zero-eventos 4
python3 -B -E tools/play-qoe/piloto.py --contagens tools/play-qoe/piloto-sintetico.json
python3 -B -E tools/play-qoe/test_piloto.py
```

No exemplo **inventado**, há 20 mil instalações em cada grupo e quatro avaliações planejadas. Com 12 mil sucessos no controle e 13.800 na variante, o ganho observado é de 9 pontos percentuais. O limite inferior simultâneo é de 7,063 pontos. Com zero falhas e pausas nos dois grupos, o superior do aumento de cada risco é de 0,0309 ponto. Nenhum desses números descreve a base instalada do Nuvio.

## Como interpretar

A diferença é variante menos controle em pontos percentuais. Para a taxa de sucessos, usar o limite inferior da variante menos o superior do controle. Para cada risco, usar o superior da variante menos o inferior do controle. Conservadoramente, a calculadora dá sucesso a todos os incompletos do controle e a nenhum incompleto da variante. Na avaliação separada de cada risco, cada incompleto pode ser um evento na variante e fica sem evento no controle. Essas análises de sensibilidade representam cenários distintos.

As seis margens unilaterais usam a [inversão binomial exata descrita pelo NIST](https://www.itl.nist.gov/div898/handbook/prc/section2/old.prc271.htm). A calculadora resolve a cauda por bisseção. Distribui 5% entre seis margens por avaliação e todas as avaliações planejadas pelo [método de Bonferroni](https://www.itl.nist.gov/div898/handbook/prc/section4/prc473.htm). A cobertura simultânea é de pelo menos 95% sob o modelo binomial, sem exigir independência entre os três indicadores. Instalações dependentes, produtos de origens compartilhadas com falhas em bloco e medições repetidas de um domicílio pedem análise por grupos. Os testes incluem inversão independente por somas diretas e conferência de cobertura em grades pequenas.

O parecer de metas sustentadas exige limite inferior de pelo menos +5 pontos para sucessos e superiores estritamente menores que +0,1 ponto para falhas e +0,2 ponto para pausas. Os limites são aplicados antes do arredondamento. Violações na variante têm prioridade. Casos incompletos ou problemas conhecidos no controle pedem revisão. Um resultado inconclusivo não demonstra regressão. O código não estima o efeito sobre p95 ou outras famílias. A liberação permanece uma decisão separada.

### Por que 30 cliques não bastam para eventos raros

Se nenhum grupo tiver um evento e os dados estiverem completos, o limite superior da diferença é `1 − alfa^(1/n)`, com `n` instalações da variante e `alfa = 0,05 / (6 × avaliações)`. A tabela mostra apenas o mínimo para satisfazer a margem do respectivo risco nesse caso particular.

| Avaliações planejadas | Falha antes da imagem | Pausa inicial |
|---:|---:|---:|
| 1 | 4.786 | 2.392 |
| 4 | 6.171 | 3.084 |
| 12 | 7.269 | 3.633 |

Com 30 instalações independentes, zero eventos e uma avaliação, o limite ainda seria 14,75 pontos percentuais. As repetições nos aparelhos locais servem para encontrar defeitos e identificar etapas caras. Para escolher o tamanho real do piloto, estimar antes as taxas de base, o efeito que importa, o poder desejado e a perda esperada. Com eventos reais ou uma análise de cauda, o cálculo muda.
