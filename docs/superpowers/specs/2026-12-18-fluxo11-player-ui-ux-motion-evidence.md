# Fluxo 11 Player · Evidências da PR

## Escopo conferido

A branch `fix/fluxo11-paridade-tv` contém a implementação atualizada do player VOD do Fluxo 11. O diff funcional está concentrado em:

- `src/faixas.c` e `src/streams.c` para folhas de áudio, fontes externas, grade, foco, dimensões e Back/OK.
- `src/legendasui.c` para estados de legendas, identidade de candidatos, busca online e atualização tardia.
- `src/posplay.c` e `src/reacao.c` para avaliação nos créditos, pausa do temporizador e retomada.
- `src/streams_desktop.inc` para a variante desktop.
- `tests/f10_lote1_streams_core.c`, `tests/faixas_audioext_tv.c` e `tests/legendasui.c` para as regressões de layout e interação.

## Contratos de UI e UX

| Área | Estados cobertos | Prova no código |
| --- | --- | --- |
| Fontes | repouso, foco, detalhes, arquivos, filtro, vazio | `test_f11_fontes_player` em `tests/f10_lote1_streams_core.c` |
| Áudio externo | linha, lista de versões, seleção, cancelamento, retorno à chave | sequência P4c em `tests/faixas_audioext_tv.c` |
| Motion de chave | transição normal e salto em reduced motion | sequência P4c em `tests/faixas_audioext_tv.c` |
| Legendas | recomendadas, lista completa, segunda legenda, AutoSync, busca e resultado tardio | `tests/legendasui.c` |
| Avaliação | foco, mapa de ações, Sense, ambiente e motion reduzido | `tests/f11_lote2_core.c` |

## Comandos e resultado observado

Os logs completos estão em `docs/superpowers/evidence/`. As suítes foram executadas no WSL Ubuntu 24.04, em uma cópia temporária LF do worktree Windows. Isso evita que o CRLF do checkout montado em `/mnt/c` seja interpretado pelo Bash como parte dos comandos.

| Comando | Resultado no WSL |
| --- | --- |
| `bash tests/faixas_audioext_tv.sh` | PASS. Variantes webOS, Tizen, desktop e touch passaram. |
| `bash tests/f10_lote1_core.sh` | PASS. UI core, motor e streams do Fluxo 11 passaram. |
| `bash tests/legendasui.sh` | PASS. Identidades, busca tardia, AutoSync e escala passaram. |
| `bash tests/f11_lote2_core.sh` | PASS. Sense, foco, semIlha e motion M5 passaram. |
| `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1` | PASS. 27 PASS, 0 WARN, 0 FAIL. |
| `git diff --check` | PASS no checkout Windows. Exit 0. |

O gate portátil foi executado com o `.git` copiado para a cópia temporária, permitindo que `varredura-i18n` e `diff-hex-audit` comparassem corretamente contra `origin/integracao/2.1`.

## Capturas visuais

Nenhuma captura de TV real foi produzida nesta sessão. A spec exige 1920×1080 para aceite visual, e os fixtures headless existentes não certificam paridade com LG C9, TCL ou Tizen. Essa validação permanece pendente na fila física indicada em `docs/STATUS-2.1.md`.

## Decisão de entrega

O código atualizado existente foi mantido porque implementa os contratos descritos e as suítes confirmaram geometria P4b/P4c, foco de fontes do Fluxo 11, altura escalada de legendas, reduced motion e pausa de avaliação. Não foi adicionado um segundo patch de comportamento sem uma falha reproduzível adicional.

## Pendências antes do merge

1. Capturar os estados Fluxo 11 em 1920×1080 nos dispositivos da fila física.
2. Conferir motion normal e reduzido em TV real, incluindo confirmação, cancelamento e avaliação aberta.
3. Preservar a ressalva de que os testes automatizados foram executados na cópia LF do WSL, enquanto a branch continua no checkout Windows original.
