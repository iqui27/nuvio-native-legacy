# Fluxo 05 · Plano de ajustes UX e paridade

## Objetivo

Consolidar os contratos da prancha `JVCsq`, corrigir a troca de partida do Hub de Esportes em reduced motion e preparar evidência suficiente para revisar a paridade com `JVCsq` e `qvkex`.

## Implementação

- [x] Preservar a partida anterior durante o crossfade do hero.
- [x] Usar `F05_DUR_VEU_MS` para o fade normal de 160 ms.
- [x] Usar `F05_DUR_REDUZIDO_MS` para o fade reduced motion de 120 ms.
- [x] Remover a mola da agenda em reduced motion sem remover a troca visual.
- [x] Registrar os contratos de foco, placar, reversão e safe area.
- [x] Adicionar gate estático para os contratos do Hub.

## Validação

1. Executar `bash tests/fluxo05_motion_contract.sh`.
2. Executar os testes `f05_mov`, `f05_1a_guia`, `f05_1b_liveplayer`, `f05_1c_mv_dvr`, `f05_1d_esportes_match` e `f05_1e_vod`.
3. Executar o gate portátil do repositório no ambiente Unix com Python compatível.
4. Capturar os estados definidos em `JVCsq` e `qvkex` em 1920×1080.
5. Registrar PNGs pareados, hashes, foco e estado de motion no relatório da PR.

## Limites

Sem captura pareada da prancha e do app, a PR deve declarar a paridade visual como pendente. Sem compilador C, SDL2 ou `pkg-config`, os testes headless devem ser marcados como bloqueio de ambiente, sem transformar a falha de ferramenta em aprovação.
