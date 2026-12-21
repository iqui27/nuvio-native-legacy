# Comparação dos cinco planos de análise da build final · Nuvio TV DS 2.1

Data: 11/12/2026. Planos lidos inteiros: A (`PLANO-ANALISE-BUILD-FINAL.md`), B (`-B`), C (`-C`), D (`-D`), E (`-E`).
Nenhum `.pen` foi aberto. Nenhum plano foi editado. As afirmações marcadas «conferido» foram checadas nesta sessão no checkout (`integracao/2.1`, HEAD `86d59fe21`) e em `/Volumes/Cache - 2/Nuvio/`.

---

## 1. Notas por frente × plano

Cada célula traz três notas de 0 a 5: **cobertura / mensurabilidade / viabilidade**. Máximo por plano: 120.

| Frente | A | B | C | D | E |
|---|---|---|---|---|---|
| 1 · Paridade tela a tela (Vidro, Sólido, foco, tolerância) | 5/4/4 | 3/2/4 | 4/4/4 | 5/4/3 | 4/4/3 |
| 2 · Componentes e tokens por ID de mestre | 5/5/4 | 3/3/3 | 4/4/4 | 5/4/3 | 5/5/4 |
| 3 · Vidro × Sólido, GPU fraca | 5/5/4 | 3/2/3 | 4/4/4 | 5/4/3 | 4/4/3 |
| 4 · Motion em quadros + reduzido | 5/5/4 | 3/3/3 | 4/4/3 | 5/5/2 | 4/4/4 |
| 5 · Performance (fps, abertura, memória/GPU, base, orçamento) | 5/5/4 | 2/2/3 | 4/3/4 | 5/5/2 | 5/3/3 |
| 6 · Regressão e navegação por controle | 5/4/4 | 3/3/4 | 4/4/4 | 5/4/3 | 5/4/4 |
| 7 · Relatório único, gate final, automação por PR | 5/4/4 | 3/2/3 | 4/4/3 | 5/5/3 | 5/4/3 |
| Lacunas, decisões do dono, resumo ≤15 linhas | 5/5/5 | 3/3/4 | 4/4/4 | 3/3/3 | 4/4/4 |
| **Total (máx. 120)** | **110** | **70** | **93** | **94** | **96** |

Como ler:
- **A** é o único que fecha todos os campos do brief em todas as frentes, com números conferíveis e custo realista.
- **D** é o mais rigoroso em método (estatística, calibração, falso verde), mas o mais caro de executar e o menos organizado por campo do brief. As decisões do dono estão diluídas no texto.
- **E** traz o ferramental mais concreto e três achados de código que ninguém mais viu. Perde nota pelos orçamentos de performance inventados e pelos custos otimistas demais.
- **C** é enxuto e correto na maior parte. Tem um erro factual grave no md5 e estimativas de volume baixas.
- **B** é o mais fraco: critérios sem número (limiar «T» em aberto), afirmações falsas sobre ferramentas e build ARM no MacBook.

---

## 2. Pontos fortes que só um plano trouxe

**A**
- Tabela de estados por fluxo e de material declarado nos mapas. Conferido: F00 82, F01 154, F02 58, F04 116, F05 45, F06 54, F07 219 (121 com material), F08 167 (só Vidro), F10 81 e F11 62 (pares Vidro/Sólido), Hub 0.
- Achado: o `DESIGN.md` atual não tem as seções «Princípio do produto», «Material e foco» nem Motion, embora outros documentos citem essas seções. Conferido: os `##` vão de Overview a Do's and Don'ts, sem nenhuma delas.
- Degrau 4 automático tem de ser idêntico ao Sólido escolhido pelo usuário (D6). Degraus 1 a 3 e a qualidade «Desempenho» não têm prancha (L5/D5).
- Limites do Linux da IBM declarados como «não pode virar OK»: stub de vídeo (F11, F10), F05 sem IPTV e IME/QR só em TV.
- O agente `teste-lg-webos` compila no MacBook, contra a regra (L11). Isso já causou o desvio de 02/12 (conferido em `fps-c9/RELATORIO.md:16`).
- Linha «IBM × C9 ≤ 6/255: a TV manda», que cobre a diferença de GPU.
- Varredura de literais na árvore inteira, com base de dívida que só diminui. Conferido: o `pr-gates.yml` não passa `--strict-hex`, então hex no diff vira só WARN.

**B**
- O único a avisar que PAE ≤ 2/255 entre Pencil e app dá falso P1 (renderers diferentes). Esse limite só vale para diff do mesmo render (Vidro×Sólido, regressão).
- Varredura i18n diferencial (`idiomas.py`, `varredura-i18n.py`) dentro da frente de tokens.
- C9 pode estar em standby: avisar o dono, não repetir em laço.

**C**
- Frente 0 de inventário própria, cruzada com as rotas de `src/app.c`.
- Gabarito com ≥ 10 divergências plantadas antes da rodada em massa.
- Vidro medido sobre um fundo de teste (aresta de contraste e cinza chapado), com a sessão de desenho exportando os mesmos mestres sobre o mesmo padrão. Mede rampa do blur, tinta, contorno e decaimento da sombra.
- Troca de material em execução (Vidro↔Sólido, Desempenho↔Alta) com painel aberto: sem travar e sem sobra de textura.
- Lacuna «sem índice do PNG vigente por `specId`». Conferido: `review-exports/fluxo08` tem 8.458 PNGs.
- Número do benchmark do Neon (9/9 tiras com defeito, 5 falsos positivos). Justifica o Neon só como segundo olho.

**D**
- **Falso verde do `run-gates.py`**: script ausente vira `SKIP` e o processo sai com 0. Conferido em `tools/run-gates.py:606–610` e `:716`. Exige validar o `PASS` de cada subteste no `--json-out`.
- Denominador `(caseId, alvoId, tomadaId)`: duas poses em duas TVs são quatro provas. TV indisponível vira `AGUARDANDO PROVA`, nunca verde.
- Parecer preso ao `testedMergeSHA`: push, troca de base ou mudança de R invalida a aprovação. Matriz integral sem reuso no candidato final.
- Importa as réguas já aprovadas pelo dono em vez de inventar. Conferido: F05 `LOTES.md:66–75` (±1 quadro, ±33 ms, ±8/±2/±1 px, α ±0,05) e `:101–107` (20.000 reamostragens, seed 983).
- Três relógios separados: desenho do app, apresentação da UI e vídeo. A `SurfaceView` do Android fica atrás da SDL (conferido em `src/video_android.c:1–3`).
- Estatística de A/B: blocos pareados, IC95%, 14 blocos para detectar defeito em 20% dos blocos e 59 aberturas para o p95.
- Casos que exigem mudar o dado: V-06 «1 temporada/2 temporadas», Hub «Voltar conserva / Concluir grava», QR do F09 lido a 3 m.
- Proíbe fabricar referência Sólido recolorindo a de Vidro.
- Recibo com o modelo efetivamente executado no gate: substituição automática do Sonnet não vale.
- WGT nunca no F11 (conferido em `fluxo11/HANDOFF.md:94`).

**E**
- `gfx_chrome` usa «opaque `#1A1C21` + 1 px rim .22» sem vidro: possível violação do contorno desligado. Conferido em `src/gfx.h:695`.
- Contradição de mestre banido: `DESIGN.md:146` diz que `n3MxIM` e `U42qOy` não se usam, e `DESIGN.md:412` ainda define o Orbit Episode Card como `n3MxIM`. Conferido.
- `pencil-vars.json` e `nv_tokens.h` sem mudança desde 01/12 (`86d59fe21`), enquanto a lib mudou até 10/12. Conferido o lado do Git.
- `fill_max` (telas pintadas por quadro) como teto de orçamento. Ataca a causa medida em 02/12 (4,83× no Login, 13,39× na Home; conferido).
- Toolchain ARM na IBM/VPS com as correções conhecidas (`strcasestr`/`_GNU_SOURCE`, `nuvio-audio-config`).
- Sanitizers (`tools/sanitiza.sh`) no lote. `smoke_ibm.py` com HLS sintético em loopback para cobrir o player.
- Testes C determinísticos de contrato: `gpunivel` (5 degraus, veto de 20 arranques, ganho ≥10% e ≥3 fps) e `anim_*`, mais captura com passo fixo `--step-ms 16.6667`.
- Lista das teclas próprias de cada host (keygrab do Tizen #196, Magic Remote, `DPAD_CENTER`).
- Cadência em três camadas (PR, lote, RC) com veredito `APROVADO_COM_PENDENCIA_TV`.

---

## 3. Erros e afirmações falsas

**A** (poucos e menores)
- «Não houve atribuição por PR» da queda de 02/12: falso em parte. O `RELATORIO.md:79–82` atribui por modo de desenho a #891 (`GFX_VINHETA`, `GFX_TELA_ARTE`) e a #914 (`GFX_GRAD4` e outros), com o limite declarado.
- «Manifesto R3 só existe para Dock e Botão-pílula do F06»: incompleto. `fluxo05/pilotos-vod/` tem `manifesto-estrutural-R4…R6*.json`.
- «F03 · Entrada ainda não aberto»: não achei registro disso em `docs/fluxos`. Não confirmado.
- `ed19ed754` como «build de antes do redesign»: o commit é anterior ao #878, mas fica 2.995 commits dentro da `integracao/2.1` e não é uma release. A escolha é defensável, mas o rótulo precisa dessa ressalva.
- Conferidos e corretos: contagens dos mapas, `locale: en` nos mapas antigos, 302 constantes no header, 3 cenas do `fps-cena`, números da C9, ausência de `--strict-hex` no CI e caminho de `docs/tokens-c.md`.

**B**
- «`tools/rastreio/grafo.py` mapeia specId/ID de mestre → símbolos C»: **falso**. O grafo liga issue→commit→função→teste e não tem nenhuma menção a mestre.
- «`docs/tokens-c.md` não encontrado»: o arquivo existe em `/Volumes/Cache - 2/Nuvio/docs/tokens-c.md`.
- «Fluxos com specs: 00, 01, 02, 04…12»: F01, F09 e F12 não têm arquivo de specs. O F00 tem `spec-fluxo00-oficial.md`.
- «Build ARM em container (MacBook Pro), não no Mac host»: **viola a regra** «nada pesado no Mac». Foi exatamente o desvio de 02/12.
- Base «`v2.0.5`»: a última tag é `v2.0.8`.
- Frente 2 só audita hex no diff, então não prova «0 literal divergente» na árvore.
- Ladder testado «na Tizen mais fraca» via emulador: os emuladores usam GPU NVIDIA e não representam a GPU fraca (C e D apontam isso).

**C**
- MD5 da lib `616722bdb3b9b4e8d5b13513d9118a` «conferido agora»: tem 30 caracteres, faltando `b4`. O correto é `616722bdb3b9b4b4e8d5b13513d9118a`. Além disso, conferir o md5 implicaria ler o `.pen`.
- «1044 entradas somando os mapas de lote»: somando os lotes dá 2.033. Só os mapas por fluxo dão 1.038. A estimativa de «500 a 700 estados distintos» fica abaixo do que os mapas de fluxo já listam.
- Cor build×prancha a 2/255 por canal em superfície chapada: cai no falso P1 que B descreve, se o Sólido do Pencil e o do app forem rasterizados diferente. Precisa de calibração, que o próprio C propõe.
- p95 ≤ 18 ms afrouxa a meta já aprovada para o F10 (16,7 ms), sem dizer isso.
- «3 a 5 dias» no total: otimista para 2.000 pares com o Neon 5–15× mais lento.
- Conferidos e corretos: `v2.0.8` = `87c8b8909` (21/10), 19 `NV_MOTION_*`, 1.747 testes `.c`, `estatica.py` com 7 verificações, `gen-nv-tokens --check` já roda no PR, atlas só nos fluxos 04–08.

**D** (quase todas as citações batem)
- Conferidos: F05 `LOTES.md:66–75` e `:101–107`; F11 `HANDOFF.md:29–33` (6+3+7 lotes, 12+6+14+18+12 = 62 poses) e `:94`; F09 `HANDOFF.md:124–127` (480×270, 2 passadas); F10 `motion-contratos:18–21`; F02 `LOTES.md:71`; `manifesto-ref-dock` (`wtsUM` → `bslcz`); `run-gates.py:606–610/716`; `gpunivel.h:60–81`.
- `LICOES-implementacao.md:38` citado como exceção «branco no rosa de marca»: a linha fala da tinta branca do acento (`86d59fe21`). O sentido é próximo, mas a citação é imprecisa.
- `cap.py --no-chaves`: não verificável daqui (o `cap.py` está na IBM).
- O problema do D não é erro factual, é custo. Exige câmera externa a 120 fps, emissor de teclas sincronizado, Samsung física com operador, segunda TCL e 1–2 semanas só de preparação.

**E**
- «12 de 1.240 arquivos em `src/` incluem `nv_tokens.h`»: são 9 de 1.245. A ordem de grandeza está certa.
- «`estatica.py` contratos 1–6»: são 7 (`v7_pipefail`).
- «Corrigir a falha de `salvospainel_perf.sh`»: o script é só de medida e é pulado de propósito. Segundo `testa-tudo.sh:8–9`, «não passa nem falha; a trava é `salvospainel.sh`». O alvo certo é `salvospainel.sh`.
- «`perf-compara.py` sempre retorna exit 0»: impreciso. Ele sai com 1 quando falta dado, mas de fato não checa orçamento nem falha por `MISSING`.
- Orçamentos absolutos inventados (Home ≥ 55 fps, p95 ≤ 22 ms; RSS ≤ 280/160 MB): mais frouxos que a meta aprovada do F10 e sem base medida.
- Custos irreais: paridade completa em 45–75 min e US$ 8–15, gate do RC em 15–25 min. Isso não fecha com cerca de 2.000 pares nem com o Neon 5–15× mais lento.
- «Simulação de GPU fraca» no Mesa só prova o caminho do código (string do renderer), não o visual nem o fps.
- Gate Sonnet em todo PR (Camada A): caro e não pedido. O brief fala em gate final.
- Conferidos e corretos: 18 `TELA_*`, `gfx.h:695`, `n3MxIM`, `pencil-vars` de 01/12, `/Volumes/ExternalSSD` fixo no `vidroc9_pixel_diff.py`, 1.835 `.sh`, `fill_max`, merge-base `7cac4f25d`, commit `d8bce6cbb` (o efeito descrito não foi verificado).

---

## 4. Convergências (≥ 3 planos; provavelmente certo)

1. O `llvmpipe` da IBM prova geometria, cópia, foco e Sólido, mas **não** o blur do vidro. A prova de vidro sai da C9/TCL (todos os cinco).
2. Os diffs de vidro existentes comparam a build com ela mesma, em 3 ou 12 telas, com caminho fixo. É preciso um comparador novo prancha × app com máscara declarada (A, B, C, D, E).
3. Faltam ferramentas: comparador de paridade, medidor de motion por quadro, agregador do relatório, varredura de D-pad e roteiro de performance das telas novas (todos).
4. Motion: ±1 quadro (16,7 ms) nos marcos. No reduzido, geometria na pose final e alfa linear de 120 ms. Contrato sem prova é bloqueio (todos).
5. A base pré-redesign precisa ser fixada pelo dono antes de medir (todos).
6. F09 e F12 sem `capture-map`; Hub com mapa vazio (A, C, E; conferido).
7. `fluxo03` não existe em `docs/fluxos` (B, D, E; conferido).
8. A lista `EXPECTED` do `perf-compara.py` tem 16 telas de antes do redesign (A, C, E; conferido).
9. Não há Samsung física fraca na bancada, e o emulador não mede fps nem vidro (A, C, D, E).
10. O CI de PR roda só a camada portátil; falta `--strict-hex` e a parte visual/TV (A, C, D, E; conferido).
11. Rastreio por mestre exige marcação no C mais um mapa mestre → função → telas (A, C, D, E).
12. Varredura de literais na árvore inteira com base de dívida, não só no diff (A, C, D, E).
13. Build ARM fora do Mac, na IBM/VPS (A, D, E).
14. Tabela de cópia spec × app por material obrigatória na paridade (A, B, D, E).
15. Papéis: Neon na paridade e no código delimitado; Sonnet no gate `/impeccable` só com PNG; Haiku no md5. Só P0/P1 bloqueiam (todos).
16. Meta de frame-time do F10/F11 (p95 ≤ 16,7 ms, p99 ≤ 33,3 ms, 0 quadros > 50 ms) já aprovada (A e D explícitos; E usa o «0 > 50 ms»).

---

## 5. Divergências que pedem decisão do dono

| # | Ponto | Posições | Recomendação |
|---|---|---|---|
| 1 | **Base de performance** | A: `ed19ed754` (antes do #878, já medida na C9). C e E: tag `v2.0.8` (`87c8b8909`). B: `v2.0.5`. D: último pacote de produção por plataforma. | **`v2.0.8` como braço oficial** «antes do redesign», por ser release real e ancestral da 2.1 (conferido). **`ed19ed754` como braço de diagnóstico** na C9, porque já tem números e isola os lotes do redesign. |
| 2 | **Orçamento absoluto de frame-time** | A e D: estender a meta do F10 a todas as telas. C: p95 ≤ 18 ms. E: ≥ 55 fps e p95 ≤ 20–22 ms. | **A/D.** A meta do F10 já tem OK do dono e afrouxar sem OK contraria a regra de não cortar. TV fraca tem piso próprio (decisão 5). |
| 3 | **Tolerância de cor/estrutura build × prancha** | A: Sólido 1/255 do token, Vidro 4/255, ±2 px. C: 2/255 e ±2 px. E: SSIM ≥ 0,985 e ΔE2000 ≤ 1,5/2,0. D: SSIM ≥ 0,990 e ≤ 1% > 8/255. B: «T» em aberto. | Ponto de partida de A. **Calibrar antes** com o gabarito de defeitos plantados (C) e um par Pencil × app já aceito (D). Os números finais voltam ao dono. |
| 4 | **Tela sem prancha Sólido** | A: vale «mesma geometria, material trocado» conferido por token. D: proíbe fabricar a referência Sólido recolorindo a de Vidro. | **D.** Pedir o par exportado à sessão de desenho; a regra por token serve só de triagem. Fica mais coerente com «nada simplificado sem OK». |
| 5 | **Piso de TV fraca e Samsung** | A: canário informa, C9 e TCL bloqueiam. D: Samsung física com operador. E: simulação mais canário. C: dono diz quais TVs. | Dono nomeia o piso por família. Recomendo **reservar uma Samsung física** (Tizen 5.0 ou TPK40) para a rodada do RC. Até lá, a linha fica `AGUARDANDO PROVA`, não verde. |
| 6 | **Prova de motion** | A: traço em memória + vídeo Xvfb + cadência física. E: passo determinístico na IBM + fluidez na C9. C: só a C9 mede tempo. D: câmera externa a 120 fps para todas. | **Traço em memória com passo fixo (A+E) como prova principal.** Câmera externa só em ~10 transições-âncora (D8 de A). |
| 7 | **Degraus 1–3 da escada e qualidade «Desempenho» sem prancha** | Só A levanta. | Uma prancha-âncora por degrau visível, feita pela sessão de desenho. |
| 8 | **`gfx_chrome` com aro de 1 px e `n3MxIM` no `DESIGN.md`** | Só E levanta. | Migrar o `gfx_chrome` para `$solid-*` sem contorno e tirar o `n3MxIM` da linha 412 (decisões de design: entram no `DESIGN.md` antes). |
| 9 | **Seções faltantes do `DESIGN.md`** (Princípio, Material e foco, Motion) | Só A levanta. | Central confere se o texto foi perdido e restaura **antes** da análise, porque as frentes 3 e 4 dependem disso. |
| 10 | **Automação por PR** | A: degraus A/B/C, com B disparado por pedido. E: três camadas com gate Sonnet em todo PR. C: runner self-hosted ou webhook. D: status por `testedMergeSHA` e check obrigatório. | **Degraus de A** com as regras de invalidação e de «nada de SKIP verde» de D. Gate Sonnet só por lote e no RC, não em todo PR. Runner self-hosted na IBM fica a critério do dono (custo). |
| 11 | **Mapas e pranchas antigas em inglês** | A (D2b) e C. | Capturar em pt; geometria e material contra a prancha, cópia contra a tabela i18n. |
| 12 | **Base A/B na TCL** | D: não desinstalar nem limpar dados; usar segunda unidade se precisar. | Aceitar a regra de D: sem par limpo, «sem prova», nunca adivinhado. |

---

## 6. Recomendação: base A, com enxertos

**Usar o plano A como base.** Ele é o único completo campo a campo nas sete frentes, com números conferidos e custo plausível (8–10 dias de ferramenta, 4–5 de execução). Os erros dele são menores e fáceis de corrigir.

**Correções no próprio A**
1. Trocar «não houve atribuição por PR» pela atribuição por modo do `RELATORIO.md:79–82` (#891, #914). Manter o bisect como pendência.
2. Corrigir L14: há manifestos estruturais também em `fluxo05/pilotos-vod/`.
3. Conferir a origem de «F03 · Entrada ainda não aberto» ou trocar pela formulação de D («reconciliar a numeração, sem inventar nem excluir tela»).
4. Reescrever D1 conforme a divergência 1 acima (`v2.0.8` oficial, `ed19ed754` de diagnóstico).

**Enxertar de D**
5. Validar cada subteste do `run-gates.py --json-out` por nome e estado; `SKIP`/ausente reprova (falso verde de `:606–610/:716`).
6. Chave `(caseId, alvoId, tomadaId)` no `CAPTURE-MAP.final.json`; estado `AGUARDANDO PROVA` para TV indisponível.
7. Parecer preso ao `testedMergeSHA`, invalidado por push, base ou R; matriz integral sem reuso no RC.
8. Importar as réguas já aprovadas por fluxo (F05 `LOTES.md:66–75` e `:101–107`; F10/F11) e marcar as propostas como propostas.
9. Três relógios no coletor de performance; A/B em blocos pareados com IC95%; 59 aberturas para o p95 de abertura.
10. Casos que mudam o dado (V-06, seletores do Hub) e o QR do F09 a 3 m na Frente 6.
11. Recibo com o modelo efetivamente executado no gate; Neon não assina o próprio gate.
12. Proibição de referência Sólido fabricada (divergência 4).

**Enxertar de E**
13. Linhas novas na Frente 2: `gfx_chrome` (`gfx.h:695`), contradição `n3MxIM` e re-sync de `pencil-vars.json` com a lib de 10/12, antes da análise.
14. `fill_max` por tela no orçamento da Frente 5, com `[art-draw]`/`[tex-trace]` para VRAM.
15. Toolchain ARM na IBM/VPS com as correções de `strcasestr` e `nuvio-audio-config` (fecha a L11 de A).
16. `tests/vidro_contratos.sh` e `tests/motion_contratos.sh` determinísticos; captura com `--step-ms`.
17. Sanitizers no lote; `smoke_ibm.py` com HLS sintético local (substitui o porte do smoke de A).
18. Lista das teclas por host (keygrab Tizen #196, Magic Remote, `DPAD_CENTER`) no passo 6.8.
19. Lista de IDs banidos (`n3MxIM`, `U42qOy`) no `mestres.py`.

**Enxertar de C**
20. Fundo de teste para o vidro (aresta e cinza) com export do Pencil sobre o mesmo padrão; medir blur, tinta, contorno e **sombra**.
21. Troca de material em execução com painel aberto (Frente 3).
22. Rajada de 10 setas em 100 ms e OK/Voltar a 85 ms (Frente 6).
23. Índice do PNG vigente por `specId` em `review-exports/` (F08 tem 8.458 PNGs).
24. Gabarito com ≥ 10 divergências plantadas antes da rodada em massa (junto com o piloto de D).

**Enxertar de B**
25. Regra explícita: PAE ≤ 2/255 só entre capturas do mesmo render; build × prancha usa a tolerância calibrada.
26. Varredura i18n diferencial no degrau A do CI.

**Não enxertar:** os orçamentos absolutos e os custos de E, o p95 de 18 ms de C, o build ARM no MacBook de B e a câmera externa para todas as transições de D.
