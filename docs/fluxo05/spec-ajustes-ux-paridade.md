# Fluxo 05 · Ajustes de UX, motion e paridade

**Pranchas de referência:** `fluxo05.pen`, frame `JVCsq` e frame relacionado `qvkex`
**Escopo:** Guia TV, Live Player, Multiview, DVR/timeshift, Esportes, Match Center e VOD

## Contratos de experiência

- O foco inicial do Hub de Esportes cai em `Assistir ao vivo` quando há agenda disponível.
- A agenda preserva a partida selecionada ao sincronizar novos dados. Uma partida que saiu da lista retorna ao primeiro item válido.
- O hero mantém a partida anterior visível durante a troca e cruza para a nova partida usando 160 ms.
- Reduced motion remove a mola da agenda e mantém a mesma ordem de estados com fade de 120 ms.
- Uma troca interrompida parte da pose exibida. O estado anterior só é descartado ao concluir o fade.
- Placar e detalhes respeitam `Ocultar placares`. Estados ao vivo, encerrado e futuro continuam distinguíveis por texto e status.
- A coluna Agenda e os CTAs do hero permanecem navegáveis pelo D-pad. O botão de reprodução é o foco padrão.
- Match Center preserva T0, T0b, T0b-R e T0b-Exit durante abertura, reversão e saída. A reversão congela a geometria corrente.
- Controles visuais mantêm área mínima de 56 px e a faixa de dicas permanece fora do conteúdo principal.

## Matriz de prova

| Área | Prova automatizada | Prova visual restante |
|---|---|---|
| Motion compartilhado | `tests/f05_mov.sh` | quadros intermediários e interrupção |
| Esportes e Match Center | `tests/f05_1d_esportes_match.sh` | `JVCsq` pareado com captura 1920×1080 |
| Guia, Live Player e Multiview | `tests/f05_1a_guia.sh`, `tests/f05_1b_liveplayer.sh`, `tests/f05_1c_mv_dvr.sh` | foco e leitura em TV |
| VOD | `tests/f05_1e_vod.sh` | `qvkex` pareado com captura 1920×1080 |
| Contratos de implementação | `tests/fluxo05_motion_contract.sh` | revisão de densidade e safe areas |

## Evidência e limite de conclusão

Cada comparação de paridade deve registrar `specId`, estado, foco, PNG da prancha, PNG do app e hash dos arquivos. Uma captura final isolada não aprova motion. O veredito `PARIDADE_PENCIL OK` permanece pendente até existirem PNGs pareados de `JVCsq` e `qvkex`, incluindo pelo menos um estado reduced motion e uma reversão.

A prova local de C depende de `cc`, SDL2 e `pkg-config`. O runner Python de gates depende do módulo `resource`, disponível em ambientes Unix. Falhas por ausência dessas ferramentas devem ser classificadas como bloqueio de ambiente, separadas de regressões.
