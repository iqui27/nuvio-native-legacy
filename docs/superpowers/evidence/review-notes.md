# Revisão final da entrega

## Escopo

Paridade visual e de interação do player VOD do Fluxo 11, com foco em folhas de áudio, legendas, fontes, pós-créditos, foco remoto, estados reduzidos e motion documentado. Fluxos 05 e 08 não entram nesta branch porque não há código correspondente no diff atual.

## Pontos confirmados

- `fluxo11.pen` agora tem 32 refs Vidro no node `b5D6T` e 32 refs Sólido no node `UeE36`. As 15 refs Sólido que faltavam foram criadas a partir das telas Vidro, com os overrides `material: sólido` e véus sólidos.
- `docs/superpowers/evidence/fluxo11-parity-matrix.tsv` vincula cada estado F11, módulo de código e teste. `tests/f11_parity_matrix.sh` entra no gate portátil para impedir regressão de cobertura.
- `src/faixas.c` e `src/streams.c` compartilham a grade de áudio entre desenho, foco e ponteiro.
- `tests/f10_lote1_streams_core.c` cobre fontes do Fluxo 11, detalhes, arquivos e filtro.
- `tests/faixas_audioext_tv.c` cobre confirmação, cancelamento, retorno de foco, repetição de OK e reduced motion.
- `src/legendasui.c` mantém o foco por identidade durante atualização tardia e calcula a folha ampliada com rolagem por linha inteira.
- `src/posplay.c` guarda o restante do temporizador em `fecharRestaMs` durante a avaliação e limpa a pausa ao fechar.
- `src/reacao.c` libera a pausa em fechamento, Salvo e Desfazer.
- `tests/f11_lote1_render.sh` gerou capturas 1920×1080 em Vidro e Sólido e quadros de motion, incluindo `reduced-120ms-mid.png`.
- O erro de compilação tratado como `-Werror` em `fonteProxyEq` foi corrigido com comprimentos `size_t` nomeados antes da comparação.

## Evidência executada no WSL

- `bash tests/faixas_audioext_tv.sh` — PASS em webOS, Tizen, desktop e touch.
- `bash tests/f10_lote1_core.sh` — PASS em UI e motor.
- `bash tests/legendasui.sh` — PASS em identidades, resultados tardios, segunda legenda, AutoSync, busca e candidatos.
- `bash tests/f11_lote2_core.sh` — PASS em Sense D6, mapa de foco M5, iniciais, sem Ilha, botão Continuar e M5 120 ms.
- `bash tests/f11_lote1_render.sh` — OK, com PNGs de estados Vidro/Sólido e provas de motion.
- `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1` — `SUMMARY: PASS=26 WARN=1 SKIP=0 FAIL=0`.
- `git diff --check` — PASS.

## Aviso do gate

`diff-hex-audit` permanece como `WARN` por 2107 literais hex no diff carregado pela base. O gate não registrou falhas. Os testes imprimem warnings de compilador já existentes, sem falha de execução.

## Validações ainda fora desta sessão

- Captura em TV física e medição de frame-time em C9/TCL.
- Gate `macos` e provas específicas de webOS/Tizen em dispositivo real.
- Paridade de Fluxo 05 e Fluxo 08. Esta PR fica restrita ao Fluxo 11 para manter o diff revisável.
