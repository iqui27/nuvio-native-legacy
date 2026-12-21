# Fluxo 05 · inventário de capturas

## Estado da validação

Os contratos de comportamento e motion do Fluxo 05 passam no WSL2 `Nuvio-UI`.
As capturas abaixo foram geradas pelo harness headless com resolução 1920×1080 e assets locais do kit visual quando aplicável.

## Live TV, Guia, Esportes e Match Center

A rodada principal contém 38 PNGs em `f05-onda2-shots`.

- Guia e Doca: `G-01`, `G-02`, `G-04`, `G-04-solido`, `G-07`, `G-08`, `G-10`, `G-11`, `G-14`, `G-15`
- Live Player e estados relacionados: `D-05`, `D-06`, `D-07`, `E-04`
- Multiview, DVR e Companion: `M-01`, `M-02`, `M-03`, `M-06`, `D-01`, `D-01-confirm`, `D-02`, `D-04a`, `D-04c`
- Esportes e Match Center: `E-01`, `E-02`, `E-03`, `E-04`, `E-05`, `C-01`, `C-03`, `C-06`, `C-08`
- VOD inicial: `V-01`, `V-05`, `V-06`, `V-10`, `V-13`, `V-17`
- Reduced motion: `F05-REDUZIDO`

## Pilotos VOD adicionais

O harness `tests/fluxo05_lote6_shot.c` gerou capturas adicionais em Vidro e Sólido.

- `V-01`: `KxNf8`, `kiGo9`
- `V-03`: `iDjFj`
- `V-06`: `gEhQj`, `xSDLc`
- `V-10`: `tJ3Bl`, `vPYjk`
- `V-10b`: `R2eFub`
- `V-11`: `N7WE0R`, `R9qxoe`
- `V-12`: `x5L0u5`, `A8jTY`
- `V-14`: `CcjhF`
- `V-15`: `n7qvL3`
- `V-16`: `kirNR`
- `V-17`: `kkPRY`
- `V-18`: `CTm1e`

Os estados de erro e atualização preservam `Rua sem Saída` como herói, conforme a prancha. `V-10` usa a dica `Retomar ou recomeçar`.

## Gates executados

- `f05_mov`: 45/45 contratos OK
- `f05_1a_guia`: failures=0
- `f05_1b_liveplayer`: passou
- `f05_1c_mv_dvr`: 0 failures
- `f05_1d_esportes_match`: passou integralmente
- `f05_1e_vod`: PASS=145 FAIL=0
- `tests/fluxo05_motion_contract.sh`: passou
- `git diff --check`: passou

## Limite da declaração de paridade

Os PNGs de referência da prancha e os PNGs do app ainda não formam um conjunto completo um-para-um para todos os 17 estados de Guia, 7 de Multiview, 9 de DVR, 9 de Esportes, 9 de Match Center e os pilotos adicionais de `qvkex`.

A validação visual completa precisa de um relatório pareado por estado com foco, pose, motion, dimensões, textos, assets e SHA-256 dos dois lados. Os testes headless comprovam contratos e comportamento, mas não substituem esse relatório.
