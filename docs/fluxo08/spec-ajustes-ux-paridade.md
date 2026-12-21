# Fluxo 08 · Ajustes — spec de implementação e prova

**Base:** `integracao/2.1`
**Prancha:** `fluxo08.pen`, atlas `l7BJA`, aprovado no gate R10c
**Lote:** `lote/fluxo08-ajustes-ux-paridade`

## Objetivo

Manter a arquitetura nativa de três ilhas e o Palco, corrigindo os pontos que afetam leitura a 3 m, controle remoto e previsibilidade do movimento. A implementação preserva `AJ_*`, `CHAVE[]`, arquivos `ajustes.txt` e `ajustes-p<N>.txt`, sincronização, perfis e rotas existentes.

## Contratos

- A base visual das ilhas termina antes da faixa de dicas em `y=1000` no quadro 1920×1080.
- Todo chip, botão ou ação tocável mantém pelo menos 56 px de altura visual. O chip do cabeçalho usa 62 px.
- A navegação por foco não grava valor. O valor só muda após confirmação com OK.
- A cena anterior continua visível até a nova textura estar pronta. A troca normal do inspetor usa 220 ms com smoothstep.
- Reduced motion remove deslocamento e mola, preserva a ordem de estados e usa fade de 120 ms quando houver troca visual.
- Uma transição interrompida retoma da pose exibida e não reinicia a partir da origem.
- Textos longos devem reflowar ou usar marquee, sem cortar o alvo de foco.

## Áreas cobertas

| Área | Prova automatizada | Prova visual restante |
|---|---|---|
| Catálogo e cobertura | `tests/ajustes_catalogo21.sh`, `tests/ajustes_tela_cobre_enum.sh` | lista completa do atlas |
| Navegação, foco e OK | `tests/ajustes_tri.sh`, `tests/ajustes_tri_p1.sh`, `tests/ajustes_ux_interacao.sh` | captura D-pad e Magic Remote |
| Dependências e segurança | `tests/ajustes_dependencia.sh`, `tests/seguro_ajustes.sh` | leitura em TV a 3 m |
| Persistência e perfil | `tests/ajustes_escopo.sh`, `tests/ajustes_sync.sh`, `tests/ajustes_perfil.sh` | troca entre perfis reais |
| Layout e motion | `tests/ajustes_tri_review.sh`, `tests/fluxo08_ajustes_contract.sh` | Pencil × App 1920×1080 e C9 |

## Critério de pronto

1. Os testes de Ajustes listados passam na base e no lote.
2. `run-gates.py --repo . --layer portable --strict-hex` passa sem novos hex literais na UI.
3. A prova de paridade deve registrar `specId`, estado, material, foco, PNG da prancha, PNG do app e hash. Sem essa captura, o resultado fica como **pendente de paridade visual**.
4. Movimento normal e reduzido devem ser medidos com quadros intermediários, interrupção e retorno. Uma foto final não aprova o motion.
5. O PR deve separar claramente `PARIDADE_PENCIL` de `REGRESSAO`.

## Pendências declaradas

A captura na TV C9, Tizen, webOS, Android TV e Magic Remote depende das sessões de plataforma. A máquina deste checkout não substitui essas provas. O lote pode entregar os contratos e os gates locais, mas não deve declarar `VEREDITO PARIDADE PENCIL OK` sem os PNGs pareados e o gate de movimento correspondente.

## Evidência executada no PR 1294

`tests/fluxo08_visual_gate.sh` passa com quatro pares 1920×1080 e hashes estáveis. O gate também confirma 34 sequências de motion, fases normal, reduzida, interrupção e Back, além dos tokens 220 ms, 320 ms e fade reduzido de 120 ms.

A captura SDL nativa fresca não rodou nesta sessão. `SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER)` ficou sem sessão gráfica. Os quatro PNGs do lado app são baseline nativo anexado com proveniência explícita em `docs/fluxo08/paired-captures.json`. O veredito visual permanece `PAIR_BASELINE_ATTACHED_NATIVE_REFRESH_REQUIRED` até nova captura no host gráfico.
