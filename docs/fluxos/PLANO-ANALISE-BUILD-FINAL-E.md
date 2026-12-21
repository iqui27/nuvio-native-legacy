# Plano de Análise da Build Final — Nuvio TV (Redesign DS 2.1)

**Data:** 2026-12-11 · **Branch-alvo:** `integracao/2.1` · **Escopo:** somente TV (LG webOS, Android TV / Google TV e Samsung Tizen `.wgt` / `.tpk`)  
**Objetivo central:** garantir, com evidência objetiva e reproduzível, (1) fidelidade integral de materiais (**Vidro** e **Sólido**), componentes e motion às pranchas `[spec]` do Pencil e ao `DESIGN.md`, e (2) performance impecável em hardware real de TV frente à build pré-redesign, sem nenhum corte ou simplificação sem aprovação explícita do dono.

---

## 1. Premissas e Restrições Inegociáveis

1. **Escopo exclusivo de TV:** celular, desktop, retrato, Duo e tvOS permanecem pausados até liberação do dono.
2. **Carga pesada fora do MacBook Pro:** compilações, suites completas, capturas em lote, sanitizers e análise de vídeo rodam na `ibm-ephemeral` (48 CPUs, 188 GiB RAM), no PC Henrique (emuladores Tizen `5.0–10.0`) ou na Oracle VPS (KVM Tizen 10 / `tpk-testa.sh`). O MacBook Pro fica restrito a orquestração leve e despacho para as TVs físicas da LAN (`LG OLED C9` e `TCL Android TV`).
3. **Sigilo de `.pen` e de dados privados:** nenhuma sessão de análise ou gate abre nem lê arquivos `.pen` diretamente (somente a sessão de desenho/curadoria opera via Pencil MCP no Mac mini). Capturas, relatórios e logs jamais armazenam credenciais, tokens, cookies ou URLs de M3U.
4. **Idioma e fluxo de entrega:** todas as capturas e pranchas de validação rodam em português (`pt`); a tradução para inglês e demais 28 idiomas entra no merge com o Devin. Toda correção ou ferramenta nova entra via Pull Request para `integracao/2.1` (nunca push direto).
5. **Governança de modelos e gate:**
   - **Neon (`gemini-4-neon`, T3):** implementação de código C delimitado (com revisão `sonnet`), paridade visual Pencil × App (`nv-revisor-png`) e primeira passada de revisão de motion (sempre conferida por `sonnet`). Por ser 5–15× mais lento, fica fora do caminho crítico síncrono.
   - **Subagente `sonnet`:** gate final `/impeccable` recebendo **somente PNG** (nunca URI de `.pen`), revisão de diff C crítico e veredito final de motion. **Apenas P0 e P1 bloqueiam**; P2 e P3 geram lista acionável para a rodada seguinte.
   - **Subagente `haiku`:** verificações mecânicas (MD5 de `componentes2.lib.pen` e PNGs aprovados, execução de manifestos, logs, conferência de resolução/idioma e ausência de segredos).
6. **Zero redução de escopo:** nenhuma tela, material, animação, prova ou métrica pode ser adiada, simplificada ou convertida em "nota no PR" sem OK explícito do dono (Regra R4).

---

## 2. Arquitetura de Frentes Independentes e Cadência

As Frentes **1 a 6** têm contratos de entrada e saída isolados em JSON e podem rodar em paralelo. A **Frente 7** agrega os resultados, gera o relatório único e dispara o gate final.

```text
[Frente 1: Paridade Visual] ───────┐
[Frente 2: Componentes & Tokens] ──┤
[Frente 3: Materiais Vidro×Sólido] ┼──> [Frente 7: Consolidação, Relatório Único & Gate Final]
[Frente 4: Motion & Reduzido] ─────┤         ├── Camada A: Todo PR (integracao/2.1)
[Frente 5: Performance TV × Base] ─┤         ├── Camada B: Pós-merge por Lote / Render
[Frente 6: Funcional & Controle] ──┘         └── Camada C: Auditoria da Build Final (RC)
```

| Cadência | Quando dispara | Frentes executadas | Bloqueia merge/release? |
|---|---|---|---|
| **Camada A (Por PR)** | Todo PR aberto/atualizado em `integracao/2.1` | F2 completa; F6 estática + testes afetados; F1/F3/F4 apenas nas telas/módulos tocados; F7 consolidação + gate `sonnet` (só PNG) | Sim (P0/P1) |
| **Camada B (Pós-merge / Lote)** | Ao fechar lote/fluxo ou tocar `gfx*`, `anim*`, `gpunivel*`, shaders ou listas | F3 matriz de degraus GPU; F4 contratos completos de motion; F5 benchmark A/B na C9 e TCL; F6 `testa-tudo.sh --sanitizers` + crawler D-pad | Sim para fechar o fluxo |
| **Camada C (Build Final / RC)** | Antes de cortar a release 2.1 | F1 a F6 em 100% das telas, fluxos (F00–F12 + Hub AIOStreams), materiais, curvas e matriz de TVs reais/emuladores + F7 relatório de liberação | Sim (release bloqueada sem veredito `APROVADO`) |

---

## 3. Frentes Independentes de Análise

### Frente 1 — Paridade Visual Tela a Tela (Build × `[spec]`)

- **Objetivo:** assegurar cobertura de 100% das telas e estados do redesign DS 2.1 (todos os fluxos de `fluxo00` a `fluxo12` e `hub-aiostreams`, cruzados com as 18 telas `TELA_*` de `src/app.h` e todos os overlays/modais), provando paridade visual e de copy em **Vidro** e **Sólido** e nos estados de foco do controle remoto.
- **Método e ferramenta:**
  - *Existente:* `cap.py` na `ibm-ephemeral` com slots isolados (`--slot teste` para `deslogado`, `preview`, `teste`, Kids e overrides; `--slot conta` para biblioteca/add-ons reais); agente `nv-revisor-png` (modo `PARIDADE_PENCIL`); `tools/vidro_pixel_diff.py` (12 telas C9); `tools/vidroc9_pixel_diff.py` (3 telas C9).
  - *A criar:*
    1. **Catálogo mestre de cobertura (`docs/fluxos/catalogo-cobertura-tv.json`):** inventário fechado cruzando cada `TELA_*`/subestado do C com o ID `[spec]`, o fluxo dono, o PNG de referência (Vidro e Sólido) e o script de navegação no `cap.py`.
    2. **Orquestrador de paridade (`tools/visual/paridade_suite.py`):** substitui o obsoleto `tools/uicompare/capture_map.json`; sobe `cap.py`, captura cada tela em `1920×1080` (`pt`) nos dois materiais (`vidro=1` e `vidro=0`) e nos estados de foco obrigatórios (inicial, navegação de grade/fileira, item focado com anel `3 px` e escala `1.06`, estado vazio, estado de erro, modal aberto), gera pranchas lado a lado (`[spec] × Build × Mapa de Diff`) e emite `frente1-paridade.json`.
    3. **Comparador métrico com máscaras (`tools/visual/diff_metrico.py`):** calcula `SSIM`, `% de pixels divergentes` e `ΔE2000` separando **região estática/cromo** (máscara exclui posters dinâmicos, relógio e QR) de **região de blur sobre arte**, além de verificar se há tela preta, corte ou deslocamento de geometria.
    4. **Verificador de paridade de copy (`tools/visual/copy_parity.py`):** gera a tabela obrigatória `spec × app` por material exigida em `DESIGN.md:322` a partir das strings extraídas do runtime/log de captura contra o manifesto do `[spec]`.
- **Entradas:** binário compilado do PR/RC; PNGs oficiais dos `[spec]` exportados em `/Volumes/Cache - 2/Nuvio/review-exports/` com respectivos MD5; `docs/fluxos/catalogo-cobertura-tv.json`; `capture-map` e `specs.md` de cada fluxo; `DESIGN.md`.
- **Critério aprovado / reprovado mensurável:**
  - **Cobertura:** `100%` das telas do catálogo mapeadas a um `[spec]` e capturadas em Vidro e Sólido (`0` telas órfãs no código, `0` `[spec]` sem captura).
  - **Cromos estáticos, layout e tipografia (máscara dinâmica ativa):** `SSIM >= 0.985`, pixels divergentes `<= 0.5%`, `ΔE2000 <= 2.0` (Vidro) e `<= 1.5` (Sólido), deslocamento estrutural `<= 1 px` em `1920×1080`.
  - **Superfícies translúcidas sobre arte (Mesa `llvmpipe` × `[spec]`):** `SSIM >= 0.94` e `ΔE2000 médio <= 3.5` na tinta de superfície (complementado por prova de hardware na Frente 3).
  - **Estados de foco:** `100%` dos estados com anel `NV_FOCUS_RING_W (3 px)` na cor do acento ativo e escala `NV_FOCUS_SCALE (1.06)` sem recorte de borda.
  - **Copy (`DESIGN.md:322`):** `0` divergências estruturais de copy na tabela `spec × app` (qualquer divergência estrutural = **P1 bloqueante**).
  - **Julgamento visual:** `0` achados P0 e `0` achados P1 no `nv-revisor-png` e no gate `/impeccable` (só PNG).
- **Máquina onde roda:** `ibm-ephemeral` (capturas headless `1920×1080` e diff métrico); amostra de confirmação final na `LG OLED C9` e `TCL Android TV` via MacBook Pro (somente envio/coleta) e no PC Henrique (Tizen emulador).
- **Quem executa:** `haiku` confere MD5 dos PNGs `[spec]`, resolução `1920×1080`, idioma `pt` e completude do catálogo; **Neon (T3)** executa `nv-revisor-png` (paridade visual + tabela de copy); **subagente `sonnet`** executa o gate `/impeccable` recebendo apenas PNG.
- **Custo e tempo estimado:** Por PR (3–12 telas afetadas): `6–12 min` de máquina IBM + ~`$0,40–$1,20` em tokens (`haiku` + Neon + `sonnet`). Build Final completa (todos os fluxos, Vidro + Sólido): `45–75 min` em paralelo na IBM + ~`$8–$15` em tokens (lotes paginados de 15 telas no `sonnet`).
- **Dependências:** correção do bug `d8bce6cbb` em `src/app.c` (`NUVIO_UI_PREVIEW=1` que zera a Home no `--slot teste`); fechamento dos `capture-map`/`specs.md` pendentes (`F01`, `F08`, `F09`, `F12` e definição do `F03`).

---

### Frente 2 — Fidelidade de Componentes, Mestres da Lib e Tokens

- **Objetivo:** provar estaticamente que o código C usa os mesmos tokens da `componentes2.lib.pen` (`src/nv_tokens.h`), sem literais divergentes (hex, floats RGB/RGBA, raios, espaçamentos ou tamanhos fora da escala) e com rastreabilidade explícita até o **ID de mestre** da biblioteca compartilhada, proibindo componentes soltos duplicados ou mestres do DS antigo.
- **Método e ferramenta:**
  - *Existente:* `tools/tokens/gen-nv-tokens.py --check` (compara `tools/tokens/pencil-vars.json` × `src/nv_tokens.h`, filtra `$peach` e detecta colisões); `tools/run-gates.py --strict-hex --require-tokens` (varre hex literais no diff); `tests/acentos.sh`; `tools/idiomas.py` e `tools/varredura-i18n.py`.
  - *A criar:*
    1. **Exportador de manifesto no Mac mini (`tools/tokens/export-lib-manifest.py`):** rodado apenas pela sessão de curadoria/orquestrador com Pencil MCP ao vivo (sem expor `.pen` a outras sessões); gera `tools/tokens/pencil-vars.json`, `tools/tokens/masters-manifest.json` (lista oficial dos mestres canônicos — `BmjKt`, `UWhIr`, `U2RMx`, `mbVcC`, `rngsC`, `tBzUc`, `QyxZE`, `yM60R`, `nflOs`, `cwiSO`, `k1u06`, `lkqIl`, `e51DcC`, `qE9CD`, `LzkfI`, `hMMUV`, `K3WVV`, `x7TZJ`, `m3cM3G`, `jdivB`, `v4d3f`, `z0Q34`, `HgB6U`, `C7Nms`, etc. — e a lista de banidos `n3MxIM`, `U42qOy`) e grava o MD5 da `componentes2.lib.pen`.
    2. **Auditor completo de tokens no C (`tools/tokens/audit-code-tokens.py`):** expande a auditoria de hex do `run-gates.py` para detectar: (a) cores float literais em `gfx_cor`, `gfx_vidro`, `gfx_vidro_ou_solido` e `gfx_rect` fora de macros `NV_*`; (b) raios/espaçamentos mágicos fora de `NV_R_*` (`8/12/16/20/22/24/28/32/36/999`) e `NV_SP_*` (`4/8/12/16/24/40/48`); (c) tamanhos de fonte `< 14 px` (`NV_TXT_MIN_*`) em código TV; (d) uso de `$peach` ou paleta removida; (e) verificação matemática de contraste WCAG (`>= 4,5:1`) entre cada um dos 13 acentos (`ajustes_acento`) e `$accent-ink`.
    3. **Rastreador de IDs de mestre (`tools/tokens/audit-master-trace.py` + `docs/tokens/master-map.json`):** exige anotação padronizada `/* @nv-master: <ID> */` na implementação canônica de cada componente compartilhado em `src/` e confere (via AST/call-graph semelhante ao `estatica.py`) que telas dos fluxos chamam o componente canônico em vez de redesenhar Dock, Ilha, Cápsula, Relógio, Card ou Modal à mão. Emite `frente2-tokens.json`.
- **Entradas:** árvore `src/`, `src/nv_tokens.h`, `tools/tokens/pencil-vars.json`, `tools/tokens/masters-manifest.json`, `docs/tokens/master-map.json`, MD5 registrado da `componentes2.lib.pen`, `DESIGN.md` e `lib-compartilhada.md`.
- **Critério aprovado / reprovado mensurável:**
  - `python3 -I tools/tokens/gen-nv-tokens.py --check` retorna `0` e o MD5 de `pencil-vars.json` coincide com o último manifesto publicado da `componentes2.lib.pen`.
  - `0` literais hex ou floats de cor/raio/espaçamento divergentes em linhas adicionadas/modificadas (e `0` nos arquivos de UI TV migrados para DS 2.1 no RC).
  - `0` referências a `$peach` ou a IDs banidos do DS antigo (`n3MxIM`, `U42qOy`).
  - `100%` dos mestres usados nos fluxos mapeados em `docs/tokens/master-map.json` para exatamente 1 símbolo C canônico (`0` implementações duplicadas de Dock/Ilha/Cápsula/Modal/Relógio).
  - `13/13` temas de acento com contraste `$accent-ink >= 4,5:1`; `0` fontes TV abaixo de `14 px` (`NV_TXT_MIN_*`).
- **Máquina onde roda:** GitHub Actions (CI) e `ibm-ephemeral`; exportação do manifesto da lib exclusivamente no Mac mini (via Pencil MCP).
- **Quem executa:** `haiku` executa verificações mecânicas (MD5, sincronia de manifestos, saída JSON dos linters); **Neon (T3)** cria/mantém `audit-code-tokens.py`, `audit-master-trace.py` e migra literais em C; **subagente `sonnet`** revisa diffs dos scripts e exceções justificadas (como stops do gradiente do logo).
- **Custo e tempo estimado:** `20–45 s` por PR em CI/IBM; custo de tokens `~$0,05` (`haiku`) por PR. Criação das 3 ferramentas: `1–2 dias` de engenharia (`Neon` + revisão `sonnet`).
- **Dependências:** atualização de `tools/tokens/pencil-vars.json` e `src/nv_tokens.h` (defasados desde 01/12 frente às alterações da `componentes2.lib.pen` até 10/12) e resolução da contradição sobre `n3MxIM` entre `DESIGN.md` e `lib-compartilhada.md`.

---

### Frente 3 — Materiais: Vidro (Blur, Tinta, Contorno Desligado) × Fallback Sólido por Plataforma/GPU Fraca

- **Objetivo:** comprovar que o material **Vidro** reproduz fielmente blur (`40 px` `NV_BLUR_SURFACE` em Ilha/Modal/Menu de Contexto `#141518F5` e `32 px` `NV_BLUR_CAPSULE` na Cápsula), tinta e **contorno desligado** (`gfx_vidro_sem_aro`), e que o **fallback Sólido** e toda a escada automática de `gpunivel` (`degraus 0..4`, `foscoVetado`, `efeitos_leves`, `efeitos_minimos`, vídeo sob vidro e redução 4K→1080p/720p) funcionam com paridade visual e estabilidade em todas as TVs suportadas, inclusive GPUs fracas.
- **Método e ferramenta:**
  - *Existente:* `src/gpunivel.{h,c}` (escada 0..4, veto de fosco persistido em `gpu-nivel.txt` por `20` arranques, bloqueio de `Mali-4*`, `Mali-G31`, `Mali-G51` Android e fragment shaders sem `GL_HIGH_FLOAT`); `src/gfx.h` (telemetria `gfx_vidro_capturas`, `gfx_vidro_passadas`, `gfx_vidro_fill`, `gfx_vidro_copia`, `gfx_vidro_chapados`, `gfx_vidro_area`, `gfx_vidro_degradado()`); `tools/vidro_pixel_diff.py`; `tools/vidroc9_pixel_diff.py`; `tools/tpk-testa.sh`.
  - *A criar:*
    1. **Suite de contratos de material em C (`tests/vidro_contratos.sh`):** testa em modo determinístico os 5 degraus do `gpunivel`, persistência/expiração de `foscoVetado` (chave `djb2` + 20 arranques), transição por jank (3 janelas `< min(refresh,60)-5` avançam 1 degrau; ganho `< 10%` ou `< 3 fps` reverte; 10 janelas `>= alvo-2` recuperam), `gfx_vidro_fosco_bloquear()` com vídeo por baixo, e overrides manuais (`efeitos_minimos` e `vidro=0`).
    2. **Matriz automatizada de materiais (`tools/material/material_matrix.py`):** executa capturas e coleta de telemetria `gfx_vidro_*` nas telas-chave (Login, Home + Dock/Ilha, Detalhe, Modal, Menu de Contexto, Player Overlay com furo de vídeo, Ajustes) sob 7 perfis: `(a) Vidro degrau 0 (2-pass Kawase)`, `(b) Vidro degrau 1 (1-pass)`, `(c) Fosco vetado degrau 2`, `(d) Efeitos leves degrau 3`, `(e) Vidro chapado degrau 4`, `(f) Sólido manual (vidro=0)`, `(g) Simulação GPU fraca (Mali-400 / Mali-G31 / sem GL_HIGH_FLOAT)`.
    3. **Detector de contorno indesejado e tinta (`tools/material/check_rim_tint.py`):** amostra o anel de `1–2 px` na borda externa de ilhas, cápsulas, modais e barra superior (incluindo `gfx_chrome`, hoje documentado com `#1A1C21 + 1 px rim .22` sem vidro) para detectar vazamento de borda clara/aro 1 px quando `stroke {enabled:false}` está especificado, e compara a cor resultante no modo Sólido contra `$solid-*`.
    4. **Validação cruzada de shader em hardware real:** estender `tools/vidroc9_pixel_diff.py` (removendo o caminho hardcoded `/Volumes/ExternalSSD` e cobrindo todas as superfícies de vidro/sólido) para comparar o render GLES real na `LG C9`, `TCL Android TV`, emuladores `Tizen 5.0–10.0` (PC Henrique) e `tools/tpk-testa.sh` (Oracle VPS). Emite `frente3-materiais.json`.
- **Entradas:** build do PR/RC; tabela de superfícies Vidro/Sólido por tela (`NV_BLUR_SURFACE`, `NV_BLUR_CAPSULE`, `$glass-*`, `$solid-*`); telemetria `gfx_vidro_*` por quadro; capturas dos 7 perfis.
- **Critério aprovado / reprovado mensurável:**
  - **Orçamento de vidro por quadro:** `gfx_vidro_capturas <= 1`, `gfx_vidro_passadas <= 3` em 100% das telas; `gfx_vidro_capturas == 0` quando Dock oculta ou quando `gfx_vidro_fosco_bloquear()` está ativo (vídeo por baixo).
  - **Contorno desligado:** `0` detecções de aro/borda clara de `1 px` (`ΔLuma > 8` no perímetro externo) em superfícies marcadas `stroke {enabled:false}` tanto em Vidro quanto em Sólido.
  - **Fidelidade de tinta e blur:** modo Sólido dentro de `ΔE2000 <= 1.5` do token `$solid-*` correspondente; modo Vidro no degrau 0 com energia de alta frequência atenuada compatível com blur `40 px` (Ilha/Modal/Context Menu) e `32 px` (Cápsula), e degrau 1 visivelmente fosco sem artefato de faixa/preto.
  - **Fallback de GPU fraca:** perfis simulados `Mali-4*`, `Mali-G31` Android e `sem GL_HIGH_FLOAT` acionam `gpun_upscale_suportado() == 0` e caem no degrau seguro sem erro GL (`glGetError() == 0`), sem tela preta e mantendo legibilidade (`contraste texto/superfície >= 4,5:1`).
- **Máquina onde roda:** `ibm-ephemeral` (testes C + matriz de 7 perfis em Mesa GLES); `LG C9` e `TCL` (via MacBook Pro); PC Henrique (emuladores Tizen `5.0–10.0` para `.wgt`); Oracle VPS (`tpk-testa.sh` ARM e Tizen 10 KVM).
- **Quem executa:** **Neon (T3)** escreve `tests/vidro_contratos.sh`, `material_matrix.py` e `check_rim_tint.py` e faz triagem visual; `haiku` valida contadores `gfx_vidro_*` e `glGetError`; **subagente `sonnet`** revisa diffs C/shader e julga as pranchas Vidro × Sólido em PNG.
- **Custo e tempo estimado:** Por PR que toca `gfx*`/materiais/UI: `5–10 min` na IBM (`~$0,30`). Rodada completa na matriz de hardware/emuladores (Camada B/C): `30–45 min` (`~$1,50`).
- **Dependências:** alinhamento sobre `gfx_chrome` (`#1A1C21 + 1 px rim .22`) com o dono; build `.tpk` / `.ipk` operacional fora do MacBook.

---

### Frente 4 — Motion: Curvas, Durações e Movimento Reduzido

- **Objetivo:** medir objetivamente, em sequências de quadros a `60 fps`, se todas as transições e microinterações do `DESIGN.md` e de `lib-compartilhada.md` respeitam curva, duração, amortecimento sem overshoot, portões de foco e política de **movimento reduzido** (`ajustes_animacoes_reduzidas()` / `anim_politica_reduzida`).
- **Método e ferramenta:**
  - *Existente:* motor de animação centralizado `src/anim.h` (`anim_mola`, `anim_mola2`, `anim_suave`, `anim_saida`, `anim_rampa`, `anim_atraso`, `anim_expande`, `AnimBorda`, `anim_politica_reduzida`); `ffmpeg` no host da `ibm-ephemeral`; logs de frame `/tmp/nuvio-quadros` na C9.
  - *A criar:*
    1. **Modo de captura determinística quadro a quadro (`--step-ms 16.6667` em `cap.py` / flag de teste no host SDL):** avança o relógio virtual exatamente `16,6667 ms` por quadro e salva PNGs numerados + vídeo `60 fps` via `ffmpeg`, eliminando o jitter do renderizador por software `llvmpipe` na medição das curvas.
    2. **Suite C determinística (`tests/motion_contratos.sh`):** valida matematicamente `anim_mola2` (0 overshoot, clamp `dt <= 0.05f`), `anim_atraso` (stagger limitado a 8 itens), `anim_expande` (2 fases: largura da pílula antes do rótulo), `AnimBorda` (`32.0f` ida / `NV_MOTION_GLIDE_W` volta), `NV_HOLD_OK_MS = 520` e todos os caminhos sob `anim_politica_reduzida = 1`.
    3. **Analisador de curvas em vídeo/frames (`tools/motion/analisa_curva.py`):** extrai posição `(x, y)`, escala e opacidade de regiões-alvo em cada quadro e compara contra a curva teórica especificada para cada contrato:
       - **VM6 (Dock G-04):** saída `180 ms` (`cubic-bezier(.4,0,1,1)`, `+24 px` Y, `0` capturas oculta), retorno `320 ms` (`1-2^(-10t)`, `1` captura `<=3` passadas/quadro), portão de foco `alpha >= 0.5` em `32 ms` (expo) / `60 ms` (reduzido), reduzido fade linear `120 ms`.
       - **VM4 (Lateral):** abrir `280 ms` (`cubic-bezier(.16,1,.3,1)`), fechar `140 ms`, reduzido snap + fade `120 ms`.
       - **F00 (Boot & Login):** `T2–T13`, `revela_arte` `220 ms`, prévia parada `180 ms`, foco `1.06`, tremor PIN `12 px`, véus do Boot `1,5 s` (pulável em `<= 100 ms`).
       - **F05 (VOD/Kids/DVR):** `VM13..VM16` e crossfade de áudio `120 ms`.
       - **Hub AIOStreams (`MV-01..10`):** abrir `320 ms`, fechar `140 ms`, reduzido `120 ms`.
       - **F12 (`M3/M4/M5/M7`):** transições de diagnóstico/estado conforme spec.
       Emite `frente4-motion.json` + tiras de contato (`contact sheets`) a cada `33 ms` para inspeção visual.
- **Entradas:** build do PR/RC; contratos numéricos de motion do `DESIGN.md` e `lib-compartilhada.md`; roteiro de gatilhos de tecla por transição; perfis `animacoes_reduzidas=0` e `animacoes_reduzidas=1`.
- **Critério aprovado / reprovado mensurável:**
  - **Duração:** dentro de `±1 quadro (±17 ms)` ou `±8%` do valor especificado no `DESIGN.md` (o que for maior).
  - **Fidelidade de curva:** `RMSE normalizado <= 0.05` contra a função teórica (`cubic-bezier`, `1-2^(-10t)` ou criticamente amortecida); `0,0%` de overshoot em `anim_mola2` e em transições que proíbem rebote.
  - **Portões e prazos críticos:** `alpha >= 0.5` do foco na VM6 entre `17–50 ms` (normal) e `43–77 ms` (reduzido); skip do Boot responde em `<= 100 ms`; crossfade de áudio em `120 ms ± 17 ms`.
  - **Movimento reduzido (`animacoes_reduzidas=1`):** `0 px` de translação/escala de entrada (snap imediato de geometria) e fade linear de `120 ms ± 17 ms` em 100% das transições contratuais.
  - **Custo de vidro durante motion:** `0` capturas quando Dock oculta e `<= 1` captura / `<= 3` passadas durante retorno VM6.
  - **Fluidez em hardware real (Camada B/C):** `>= 55 fps` médios e `0` quadros `> 50 ms` durante VM6, VM4 e Boot na `LG C9`.
- **Máquina onde roda:** `ibm-ephemeral` (testes C + captura determinística `60 fps` + `analisa_curva.py`); validação de fluidez em tempo real na `LG C9` e `TCL` (via MacBook Pro).
- **Quem executa:** **Neon (T3)** implementa `analisa_curva.py`/`tests/motion_contratos.sh` e faz a primeira revisão das tiras de contato; **subagente `sonnet`** valida obrigatoriamente todos os achados de motion (corrigindo inflação de severidade/falsos positivos) e emite o veredito com base nas tiras PNG; `haiku` checa integridade dos logs e contagem de quadros.
- **Custo e tempo estimado:** Por PR com alteração de motion: `4–8 min` na IBM (`~$0,40`). Suite completa de todos os contratos + C9 (Camada B/C): `25–40 min` (`~$2,00`).
- **Dependências:** implementação do modo de passo determinístico (`--step-ms`) no harness de captura; fechamento dos lotes de movimento de F00–F12.

---

### Frente 5 — Performance em Hardware Real de TV × Baseline Pré-Redesign e Orçamento por Tela

- **Objetivo:** garantir fluidez impecável (`60 fps` na LG C9 e TCL, operação estável nas TVs mais fracas suportadas), tempos rápidos de abertura e transição, uso controlado de RAM/VRAM e **zero regressão fill-bound** como a já comprovada em `fps-c9/RELATORIO.md` (02/12/2026: queda de `58 → 19–23 fps` na Home e `60 → 32 fps` no Login devido a overdraw de `4,83x–13,39x` telas/quadro nos modos `GFX_VINHETA`, `GFX_TELA_ARTE`, `GFX_GRAD4` e `GFX_ARTE_M6`).
- **Método e ferramenta:**
  - *Existente:* telemetria `[perf-tv]` (`src/perftv.c`, `src/main.c`); jank detalhado `/tmp/nuvio-quadros` (`[qd]`, `[quadro-des]`, `[qd-fill]`, `[qd-rect]`); injeção de teclas `/tmp/nuvio-key` na C9; `tools/perf-tv.sh` (ADB Android TV); `tools/perf-compara.py`; `[gpu-tempo]` (`src/gputempo.h`, `GL_EXT_disjoint_timer_query` só Android); `[art-draw]` (`src/arte_medida.c`, opt-in).
  - *A criar:*
    1. **Baseline congelada pré-redesign:** compilar e arquivar os binários imutáveis (`.ipk` LG, `.apk` Android release assinado, `.wgt` e `.tpk` Samsung) a partir da tag **`v2.0.8`** (ou `merge-base` `7cac4f25d`, conforme decisão do dono) com flags idênticas às da build `2.1`, garantindo comparação pareada balanceada (`A1, B1, B2, A2, A3, B3`) com `NUVIO_DADOS` copiado e isolado em cada execução.
    2. **Expansão de `[perf-tv]` (`src/perftv.c` + `src/main.c`):** adicionar campos `p99_ms`, `over50`, `fill_max`, `rss_mb`, `tex_mb`, `cold_start_ms` e `switch_ms`, e mapear todas as `18` `TELA_*` + overlays (`boot`, `login`, `escolha-perfil`, `home-*`, `explorar`, `guia`, `busca`, `osk`, `biblioteca`, `perfil`, `ajustes`, `diagnostico`, `detail`, `player`, `player-overlay`, `context-menu`, `stats-panel`, `social`, `addons`, `agenda`, `plugins`, `esportes`, `hub-aiostreams`).
    3. **Driver automatizado da LG C9 (`tools/perf-c9.sh`):** padroniza o protocolo de `fps-c9/RELATORIO.md` (ordem A/B balanceada, `/tmp/nuvio-key`, `/tmp/nuvio-quadros`, offsets `.marks`, captura de controle de paridade de rota, restauração completa da árvore do app — não só binário — e limpeza automática) cobrindo todas as telas.
    4. **Comparador com gate de orçamento (`tools/perf-compara.py --budget docs/performance/orcamento-tv.json --json-out`):** adiciona validação automática de limiares e deltas contra a baseline, retornando `exit 1` em qualquer violação P0/P1 e emitindo `frente5-perf.json`.
    5. **Toolchain ARM de build fora do MacBook:** imagem Docker/cross-compile na `ibm-ephemeral` (ou Oracle ARM VPS) com `nuvio-webos-sdk` (corrigindo `_GNU_SOURCE` para `strcasestr` em `jellyfin.c`/`plex.c` e incluindo `nuvio-audio-config` para DTS) e toolchain `NuvioTpk40`/`.wgt`, eliminando qualquer compilação no MacBook Pro.
    6. **União `[art-draw]` + `[tex-trace]` em modo benchmark:** remover o teto de 48 linhas quando `NV_ART_DRAW_MEASURE=2` e gravar CSV de `px_per_texel_milli` para flagrar posters superdimensionados desperdiçando VRAM.

#### Orçamento de Performance por Tela e por Tier de Hardware

| Tela / Trecho | LG C9 & TCL (Tier Principal, 1080p drawable) | TVs Fracas (Tizen 4.0 Mali-400 / 793 MB · Android Mali-G31) | Teto `fill_max` (telas/quadro) | Latência de Transição / Abertura |
|---|---|---|---|---|
| **Boot / Véus (`boot`)** | `>= 55 fps` · `p95 <= 20 ms` · `>50 ms = 0` | `>= 30 fps` (modo compacto / sólido) | `<= 2.5x` | Cold start `<= 1800 ms` (C9) / `<= 3000 ms` (fraco); skip `<= 100 ms` |
| **Login parado / foco / OSK (`login`, `osk`)** | `>= 58 fps` parado · `>= 55 fps` foco/OSK · `p95 <= 20 ms` | `>= 45 fps` parado · `>= 30 fps` OSK | `<= 2.0x` parado · `<= 3.0x` OSK | Abertura OSK `<= 150 ms` |
| **Escolha de Perfil (`escolha-perfil`)** | `>= 58 fps` · `p95 <= 18 ms` · `>50 ms = 0` | `>= 45 fps` | `<= 2.2x` | Troca de perfil até 1º quadro `<= 350 ms` |
| **Home (Moderna, Dinâmica, Rico, Kids) — rolagem rápida** | `>= 55 fps` · `p95 <= 22 ms` · `p99 <= 33 ms` · `>50 ms = 0` | `>= 35 fps` (degrau `gpunivel` estável) · `p95 <= 33 ms` | `<= 2.5x` parado · `<= 3.5x` rolagem | Retorno à Home `<= 200 ms` |
| **Explorar, Biblioteca, Busca, Perfil, Social, Esportes, Agenda** | `>= 55 fps` · `p95 <= 22 ms` · `>50 ms = 0` | `>= 35 fps` · `p95 <= 33 ms` | `<= 2.5x` parado · `<= 3.5x` rolagem | Abertura da tela `<= 250 ms` |
| **Guia / EPG (`guia`) — grade ao vivo** | `>= 55 fps` · `p95 <= 22 ms` · `>50 ms = 0` | `>= 30 fps` · `p95 <= 35 ms` | `<= 2.5x` | Abertura Guia `<= 300 ms` |
| **Detalhe (`detail`) — crossfade e episódios** | `>= 55 fps` · `p95 <= 22 ms` · `>50 ms = 0` | `>= 35 fps` | `<= 3.0x` | Home → Detalhe `<= 250 ms` |
| **Ajustes, Diagnóstico, Addons, Plugins, Hub AIOStreams** | `>= 58 fps` · `p95 <= 20 ms` · `>50 ms = 0` | `>= 45 fps` | `<= 2.5x` | Abertura / troca aba `<= 180 ms` |
| **Ilha/Dock, Menu de Contexto, Modais (`context-menu`, VM6/VM4)** | `>= 55 fps` · `blur_pf <= 3` · `glass_pf <= 1` | `>= 35 fps` (`foscoVetado`/sólido automático) | `<= 3.0x` | Abertura/fechamento dentro do contrato de motion |
| **Player e Player Overlay (`player`, `player-overlay`, `stats-panel`)** | `>= 58 fps` UI · `0` drops de vídeo · `gfx_vidro_capturas = 0` | `>= 30 fps` overlay · `0` drops de vídeo · `gfx_vidro_capturas = 0` | `<= 2.0x` overlay | Detalhe → 1º quadro de vídeo (excl. rede) `<= 400 ms`; toggle OSD `<= 80 ms` |
| **Memória Global (RSS / Texturas)** | `RSS <= 280 MB` · `tex_mb <= 140 MB` · `0` crescimento monotônico (leak) após 15 min | `RSS <= 160 MB` (Tizen 4.0 793 MB) · `tex_mb <= 64 MB` | — | `px_per_texel_milli <= 2500` em 95% das artes (`[art-draw]`) |

- **Entradas:** build `2.1` + build baseline `v2.0.8` (pacotes `.ipk`, `.apk`, `.wgt`, `.tpk`); `docs/performance/orcamento-tv.json`; cópias sanitizadas de `NUVIO_DADOS`.
- **Critério aprovado / reprovado mensurável:**
  - `100%` das telas dentro da tabela de orçamento acima (média de 3 execuções balanceadas `A/B`).
  - **Regressão máxima contra baseline `v2.0.8`:** queda máxima `<= 5%` no FPS médio (e nunca abaixo de `55 fps` na C9/TCL), aumento máximo `<= +2,0 ms` em `p95_ms`, `<= +15%` em `RSS` (sem estourar o teto de `160 MB` no Tizen 4.0) e `<= +10%` em `cold_start_ms`.
  - `0` crashes, `0` quadros `> 50 ms` nos trechos da C9/TCL e `fill_max <= 3.5x` em todos os trechos (impedindo retorno da regressão de `4,8x–13,4x`).
- **Máquina onde roda:** compilação na `ibm-ephemeral` / Oracle VPS; execução real na `LG OLED C9` e `TCL Android TV` (orquestrada levemente pelo MacBook Pro via LAN); emuladores Tizen `5.0–10.0` no PC Henrique e Tizen 10 KVM / `tpk-testa.sh` na Oracle VPS.
- **Quem executa:** **Neon (T3)** implementa a expansão de `[perf-tv]`, `perf-c9.sh` e `--budget` no `perf-compara.py` (com revisão `sonnet`); `haiku` agrega CSVs/JSONs e confere limpeza das TVs; **subagente `sonnet`** audita causas de regressão e valida o veredito de performance.
- **Custo e tempo estimado:** Benchmark completo A/B (3 execuções × 2 braços) na C9 + TCL + Tizen: `45–70 min` de tempo de parede (principalmente execução nas TVs); custo de tokens `~$0,30–$0,80` (`haiku` + `sonnet`).
- **Dependências:** congelamento do commit da baseline (decisão do dono); provisionamento de cross-compile ARM fora do MacBook; correção prévia da regressão fill-bound documentada em `fps-c9/RELATORIO.md`.

---

### Frente 6 — Regressão Funcional e Navegação por Controle Remoto

- **Objetivo:** garantir zero regressões nos fluxos de produto (autenticação, perfis/PIN/Kids, catálogos/CW/Salvos, busca/OSK, Guia/EPG/Live TV/DVR, Detalhe, Player/legendas/áudio/DTS, Ajustes, Addons/Hub AIOStreams, Social, Esportes) e ergonomia impecável de controle remoto 10-foot em todas as plataformas TV.
- **Método e ferramenta:**
  - *Existente:* `tools/testa-tudo.sh` (1.835 scripts `tests/*.sh`, incluindo `nav21.sh`, `cache_contrato.sh` e `--sanitizers` via `tools/sanitiza.sh` com ASan/UBSan/TSan); `tools/auditoria/estatica.py` (contratos 1–6 via AST: entradas de página, troca de perfil sem vazamento, proveniência de fonte, corrida, I/O no quadro e duplicação); `tools/rastreio/guarda.sh` (testes-trava por issue ligada em `docs/issues/mapa.json`); `tools/auditoria-release.sh` (chama `estatica.py`, 14 testes focados e `smoke_mac.py`).
  - *A criar:*
    1. **Crawler de grafo D-pad (`tools/nav/dpad_crawler.py`):** roda na `ibm-ephemeral` via `cap.py` (`--slot teste` e `--slot conta`), percorre sistematicamente todas as 18 `TELA_*`, Ilha/Dock, OSK (9 colunas e-mail / 10 colunas senha / "TV keyboard"), modais e menus de contexto testando: (a) navegação direcional sem *focus trap* e sem perda de foco; (b) `AnimBorda` sem wrap indevido; (c) pilha de `Back` (OSK → Modal → Folha → Ilha → Origem; `Back` no passo 1 do Começar volta à tela inicial); (d) `Hold-OK` (`520 ms`, menu de contexto; bloqueio de OK repetido no Login; remoção do hold legado de `700 ms`); (e) troca de perfil + PIN + Kids sem vazamento de dados do perfil anterior.
    2. **Smoke de release na IBM (`tools/auditoria/smoke_ibm.py`):** substitui a execução pesada de `smoke_mac.py` no MacBook, usa seed sintético + servidor local de mídia de teste (HLS/MP4 sintético em loopback) para validar também abertura/pausa/seek/legenda/saída do player sem depender de credenciais nem de rede externa.
    3. **Job dedicado para testes de fluidez hoje pulados:** desbloquear e isolar `fluidez_perf_player.sh`, `fluidez_perf_guia.sh` e `salvospainel_perf.sh` (hoje pulados em `testa-tudo.sh` e com falha histórica em `salvospainel` registrada em 07/12/2026).
    4. **Checklist automatizado/guiado de controle remoto em hardware real:** validar peculiaridades de host que o `cap.py` não emula — Tizen `ecore_wl2_window_keygrab_set` para teclas de mídia (`#196`), webOS Magic Remote + `Back` nativo na C9, e Android TV `DPAD_CENTER`/`KEYCODE_BACK` + IME nativo na TCL. Emite `frente6-funcional.json`.
- **Entradas:** build do PR/RC; suite `tests/*.sh`; `tools/auditoria/base.txt`; `docs/issues/mapa.json` e `tools/rastreio/falhas-conhecidas.txt`; seed sintético de `cap.py` + clipe de vídeo local sintético.
- **Critério aprovado / reprovado mensurável:**
  - `tools/testa-tudo.sh`: `100%` dos testes aplicáveis aprovados (`0` falhas novas).
  - `tools/sanitiza.sh` (ASan + UBSan + TSan): `0` violações de memória, UB ou data race.
  - `tools/auditoria/estatica.py`: `0` falhas nos contratos 1–3 e `0` entradas novas acima de `tools/auditoria/base.txt` nos contratos 4–6.
  - `tools/rastreio/guarda.sh`: `0` issues quebradas fora de `falhas-conhecidas.txt`.
  - `dpad_crawler.py` e `smoke_ibm.py`: `0` crashes (`SIGSEGV`/`SIGABRT`), `0` *focus traps*, `100%` de retorno determinístico por `Back`, `100%` de isolamento na troca de perfil e `100%` de passagem no ciclo de player sintético.
  - Hardware real (Camada C): `100%` de passagem nas teclas de mídia, `Back`, `Hold-OK` e IME na C9, TCL e emulador Tizen.
- **Máquina onde roda:** `ibm-ephemeral` (toda a suite C, sanitizers, `estatica.py`, `guarda.sh`, `dpad_crawler.py` e `smoke_ibm.py`); confirmação de controle remoto real na `LG C9`, `TCL` e PC Henrique (Tizen emulador).
- **Quem executa:** **Neon (T3)** cria `dpad_crawler.py`, `smoke_ibm.py` e corrige testes quebrados (`salvospainel`); `haiku` executa varredura de logs e valida `guarda-ultimo.json`; **subagente `sonnet`** revisa novos testes, mudanças de navegação em C e falhas de contrato do `estatica.py`.
- **Custo e tempo estimado:** Por PR (Camada A): `3–6 min` (`estatica.py` + `guarda.sh` + testes afetados; `~$0,10`). Suite completa + sanitizers + crawler (Camada B/C): `20–35 min` na IBM (`~$0,50`).
- **Dependências:** correção do bug `NUVIO_UI_PREVIEW=1` (`d8bce6cbb`) para o crawler cobrir a Home no `--slot teste`; diagnóstico e correção da falha de `salvospainel_perf.sh`.

---

### Frente 7 — Consolidação num Relatório Único e Gate Final Automatizado por PR

- **Objetivo:** concentrar os vereditos e evidências das Frentes 1 a 6 num único artefato estruturado (`relatorio-final.json` + `RELATORIO-FINAL.md`), automatizar o pipeline a cada PR para `integracao/2.1`, garantir o gate final `/impeccable` em subagente `sonnet` (somente PNG, bloqueando apenas P0/P1) e entregar ao Devin e ao dono um painel objetivo sem omissões.
- **Método e ferramenta:**
  - *Existente:* `.github/workflows/pr-gates.yml` (atualmente roda apenas `tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1`); `tools/run-gates.py --json-out`; contrato JSON `graphify-out/issues/guarda-ultimo.json`; formato de entrega de PR definido em `.claude/agents/impl-pencil.md`.
  - *A criar:*
    1. **Schema e consolidador (`docs/fluxos/schema-relatorio-final.json` + `tools/relatorio/consolidar_pr.py`):** lê `frente1-paridade.json` a `frente6-funcional.json` + saída de `run-gates.py --json-out`, calcula o veredito global (`APROVADO`, `APROVADO_COM_PENDENCIA_TV` quando um PR aguarda Camada B, ou `BLOQUEADO`), valida a lista de MD5 dos PNGs (Regra R5), bloqueia qualquer tentativa de remover item do checklist (Regra R4), passa filtro anti-segredos (bloqueia tokens, cookies, chaves e URLs M3U) e gera `RELATORIO-FINAL.md` + comentário sticky no PR.
    2. **Endurecimento de `.github/workflows/pr-gates.yml`:** passa a exigir `--strict-hex --require-tokens --json-out`, executa `audit-code-tokens.py`, `audit-master-trace.py`, `estatica.py` e `guarda.sh origin/integracao/2.1` em todo PR, e dispara o job de capturas/motion na `ibm-ephemeral` sempre que o diff tocar `src/` de UI, `gfx*`, `anim*`, `gpunivel*` ou `nv_tokens.h`.
    3. **Despacho padronizado do Gate Final `/impeccable` (`tools/relatorio/gate_impeccable_brief.py`):** empacota **exclusivamente os PNGs** (Antes × Depois + `[spec]` + tiras de motion + tabela de copy), os MD5 verificados por `haiku` e o resumo numérico das Frentes 2–6 — **jamais incluindo caminho ou URI de `.pen`** — para o subagente `sonnet`. Classifica achados em `P0/P1` (bloqueia PR/RC) e `P2/P3` (lista para próxima rodada, sem reabrir gate sozinho).
    4. **Gatilho de merge do Devin:** o relatório inclui a seção fixa `Pendências sem prova em TV real` e confirma prontidão para o Devin rodar a tradução (`en` + 28 idiomas) no merge em `integracao/2.1`.
- **Entradas:** artefatos JSON das Frentes 1 a 6; PNGs capturados e MD5s validados; diff do PR contra `origin/integracao/2.1`; parecer do gate `sonnet` (`/impeccable`).
- **Critério aprovado / reprovado mensurável:**
  - `100%` dos JSONs das frentes aplicáveis presentes e válidos contra `schema-relatorio-final.json`.
  - `0` bloqueios **P0** e `0` bloqueios **P1** somando todas as frentes e o gate `/impeccable` (`sonnet`).
  - `100%` de correspondência entre o MD5 dos PNGs anexados ao relatório/PR e o MD5 dos PNGs avaliados pelo `sonnet` (Regra R5).
  - `0` itens de checklist omitidos ou marcados "fora do escopo" sem registro de decisão do dono (Regra R4).
  - `0` ocorrências de segredos, credenciais ou URLs de M3U na varredura final de logs, JSONs e comentários de PR.
  - No RC final (Camada C): seção `Pendências sem prova em TV real` vazia (ou com exceção explicitamente assinada pelo dono).
- **Máquina onde roda:** GitHub Actions (CI portátil) + `ibm-ephemeral` (consolidação, empacotamento de PNGs e disparo de subagentes); zero carga pesada no MacBook Pro.
- **Quem executa:** `haiku` roda `consolidar_pr.py`, confere MD5s, integridade do schema e filtro anti-segredos; **Neon (T3)** implementa os scripts de consolidação e o workflow CI (com revisão `sonnet`); **subagente `sonnet`** executa o gate final `/impeccable` (só PNG) e assina o veredito de liberação antes do Devin revisar e mergear.
- **Custo e tempo estimado:** Consolidação + comentário PR: `< 30 s` (`~$0,05` em `haiku`). Gate final `/impeccable` (`sonnet`, só PNG): `2–4 min` por PR (`~$0,30–$0,80`); no RC completo (lotes de 15 telas), `15–25 min` em paralelo (`~$4–$8`).
- **Dependências:** existência dos emissores JSON das Frentes 1 a 6 e endurecimento do `.github/workflows/pr-gates.yml`.

---

## 4. Mapa de Lacunas Encontradas no Estado Atual do Repositório

### 4.1 Ferramentas inexistentes ou incompletas

| Lacuna | Evidência verificada | Impacto | Frente que resolve |
|---|---|---|---|
| CI de PR brando | `.github/workflows/pr-gates.yml` roda apenas `run-gates.py --layer portable` sem `--strict-hex`, sem `--require-tokens`, sem `estatica.py` e sem `guarda.sh` | Literais hex, regressões de contrato AST e quebra de issues antigas passam no CI | F2, F6, F7 |
| Sem auditor de floats/raios/mestres no C | `run-gates.py` checa apenas hex no diff; não existe mapeamento código ↔ ID de mestre da lib | Componentes podem ser redesenhados à mão com `gfx_cor` float ou raios mágicos sem falhar no gate | F2 |
| Sem orquestrador visual completo build × `[spec]` | `/Volumes/Cache - 2/Nuvio/tools/uicompare/` só tem um `capture_map.json` antigo (18/11); `vidro_pixel_diff.py` cobre 12 telas e `vidroc9_pixel_diff.py` cobre 3 telas com caminho `/Volumes/ExternalSSD` hardcoded | Impossível medir paridade sistemática de todos os fluxos em Vidro e Sólido | F1, F3 |
| Zero ferramenta de captura/análise de motion 60 fps | Não há modo `--step-ms` determinístico no `cap.py` nem analisador de curvas/duração/movimento reduzido em `tools/` | Contratos `VM6`, `VM4`, `T2–T13`, `MV-01..10` e `M3–M7` ficam sem prova mensurável | F4 |
| `perf-compara.py` desatualizado e sem gate | `EXPECTED` lista só 16 tags pré-redesign e o script sempre retorna exit `0`, sem checar orçamento | Regressões severas de FPS ou telas novas não quebram o gate | F5 |
| `perf-tv.sh` só automatiza Android TV | Na C9 exige flag manual `perf-tv`; falta driver versionado `perf-c9.sh` com `/tmp/nuvio-key` + `/tmp/nuvio-quadros` | Medições na C9 ficam artesanais e propensas a erro de higiene | F5 |
| Build ARM fora do Mac não provisionado | `fps-c9/RELATORIO.md` registra que `ibm-ephemeral` (x86_64) não tem `nuvio-webos-sdk`/binfmt, gerando desvio com build no MacBook Pro; além de `strcasestr` exigir `-Wno-error` e faltar `nuvio-audio-config` | Bloqueia a regra do dono de não compilar no MacBook | F5 |
| Sem crawler D-pad e `smoke_mac.py` no Mac sem playback | `smoke_mac.py` roda no Mac, lê `~/.nuvio` e pula playback; `testa-tudo.sh` pula `fluidez_perf_*` e `salvospainel_perf.sh` (que falhou no reteste IBM de 07/12) | Lacuna em navegação de controle remoto, playback e regressão do Painel Salvos | F6 |
| Sem consolidador único de relatório por PR | Resultados ficam espalhados em logs, pastas de `pedidos/` e comentários manuais | Risco de perder evidências, MD5s ou pendências de TV real antes do merge | F7 |

### 4.2 Telas sem `[spec]`, divergências de design e dívida de código

1. **`fluxo03` inexistente:** não há pasta em `/Volumes/Cache - 2/Nuvio/docs/fluxos/`, nem `.pen`, nem `review-exports/fluxo03`.
2. **Fluxos sem `capture-map` ou `specs.md`:** `fluxo09` (0 `capture-map`, 0 `specs.md`), `fluxo12` (0 `capture-map`, 0 `specs.md`) e `fluxo01` (0 `specs.md`).
3. **Fluxo 08 bloqueado na rodada R7:** 321 telas, `0` PNG aprovado no último registro (08/12/2026), com motion e itens D37/P-04 pendentes.
4. **Cobertura parcial de implementação em `integracao/2.1`:** apenas 8 de 33 lotes de F00–F05 estavam mergeados em 07/12, com F06–F12 e Hub AIOStreams ainda em desenho/fila; apenas `12` de `1.240` arquivos em `src/` incluem `nv_tokens.h` (`74` citam `NV_*`).
5. **Defasagem da tabela de tokens:** `componentes2.lib.pen` sofreu atualizações sucessivas até 10/12 (`lib-compartilhada.md` lista novos MD5s em 09/12), enquanto `tools/tokens/pencil-vars.json` e `src/nv_tokens.h` permanecem no estado de 01/12 (Fluxo 04).
6. **Contradição de mestre banido:** `lib-compartilhada.md` proíbe `n3MxIM` e `U42qOy` (DS antigo), mas `DESIGN.md` ainda cita `n3MxIM` para o componente Orbit.
7. **Possível desvio de contorno em `gfx_chrome`:** `src/gfx.h:695` documenta fallback `#1A1C21 + 1 px rim .22` sem vidro, potencialmente violando o contorno desligado e os tokens `$solid-*` do DS 2.1.
8. **Regressão de preview no harness IBM:** commit `d8bce6cbb` em `src/app.c` mantém `perfilSessaoAplicada == 0` com `NUVIO_UI_PREVIEW=1`, zerando os 40 itens da Home no `--slot teste` até correção no Lote 7/8 do Fluxo 00.

### 4.3 Métricas sem baseline ou sem coleta em TV real

1. **Ausência de baseline limpa congelada pré-redesign:** `docs/performance/artwork-draw-measurement.md` registra que logs antigos da `2.0.8` têm commit exato desconhecido e não servem como baseline oficial; é obrigatório gerar e congelar a baseline de `v2.0.8` (ou `7cac4f25d`) nas TVs antes da bateria final.
2. **Regressão fill-bound já detectada na C9 sem bisect fechado:** `fps-c9/RELATORIO.md` mediu queda de `-61%` a `-67%` na Home e `-46%` no Login (`fill_max` até `13,39x`), atribuída visualmente a `GFX_VINHETA`/`GFX_TELA_ARTE`/`GFX_GRAD4`/`GFX_ARTE_M6`, ainda sem bisect dos lotes intermediários.
3. **Métricas ausentes em `[perf-tv]`:** sem coleta automatizada de tempo de abertura (`cold_start_ms`), latência de transição entre telas (`switch_ms`), `p99_ms`, `over50`, `fill_max` e memória (`RSS` / `tex_mb`).
4. **Limitações de telemetria por plataforma:** `[gpu-tempo]` só existe no Android TV (e apresenta bug na Xiaomi MiTV-AFKR0 Mali-G31; é no-op em webOS e Tizen `.tpk`); `[art-draw]` nunca rodou em TV real, tem cap de 48 linhas e não se correlaciona com `[tex-trace]`.
5. **Hardware de tier mínimo fora da LAN:** não há TV física Samsung Tizen 4.0 (`NuvioTpk40`, Mali-400 MP / 793 MB) nem box Android TV `Mali-G31` integrados na automação contínua de LAN (apenas emuladores Tizen x86, `tpk-testa.sh` em software ARM e simulação `gpunivel`).

---

## 5. Decisões que Precisam do OK do Dono

| # | Decisão | Opções | Recomendação |
|---|---|---|---|
| **D1** | **Commit oficial da baseline pré-redesign (F5)** | (a) Tag `v2.0.8` (última release de produção pré-2.1) vs. (b) `merge-base` `7cac4f25d` (`master` × `integracao/2.1`) | **(a) `v2.0.8`** como régua oficial de produto, usando `7cac4f25d` apenas em caso de diagnóstico de mudança de infraestrutura |
| **D2** | **Status oficial do `fluxo03` e congelamento do inventário (F1)** | Confirmar se `fluxo03` foi extinto/absorvido por outro fluxo ou se precisa ser especificado antes da auditoria de cobertura | Confirmar extinção/absorção no `DESIGN.md` e travar `catalogo-cobertura-tv.json` com 100% das 18 `TELA_*` |
| **D3** | **Limiares bloqueantes de diff visual e orçamento de performance (F1, F5)** | Aprovar os limiares numéricos propostos (`SSIM >= 0.985`, `ΔE <= 2.0/1.5`, C9 `>= 55 fps`, `fill_max <= 2.5x–3.5x`, regressão `<= 5%`, RSS `<= 280/160 MB`) ou ajustar | Aprovar os limiares propostos como P1 bloqueante no gate |
| **D4** | **Estratégia para TVs mais fracas no RC (F3, F5)** | (a) Rodada física manual do dono/voluntário em Samsung Tizen 4.0 (`NuvioTpk40`) e box Mali-G31 antes do release vs. (b) Validar no RC com `C9 + TCL + simulação gpunivel + emuladores Tizen 5.0–10.0 + tpk-testa.sh` e abrir canário | **(a) + (b)**: automação completa nos perfis simulados/emuladores no PR/Lote + validação real em canário/hardware fraco antes do corte final |
| **D5** | **Resolução de `n3MxIM` e re-sync de `nv_tokens.h` (F2)** | Remover a menção antiga a `n3MxIM` do `DESIGN.md` (alinhando à proibição de `lib-compartilhada.md`) e autorizar sincronização de `pencil-vars.json` / `src/nv_tokens.h` com o estado atual da `componentes2.lib.pen` | Aprovar limpeza de `n3MxIM` e re-sync via PR dedicado de tokens (sem criar variáveis novas) |
| **D6** | **Fallback de `gfx_chrome` sem vidro (F3)** | Migrar `gfx_chrome` (`src/gfx.h:695`) de `#1A1C21 + 1 px rim .22` para `$solid-*` com contorno desligado, ou manter exceção documentada | Migrar para `$solid-*` com contorno desligado, mantendo 100% de coesão com o DS 2.1 |
| **D7** | **Provisionar build ARM (`nuvio-webos-sdk` / `.tpk`) na IBM ou Oracle VPS (F5)** | Autorizar configurar container/toolchain de cross-compile ARM na `ibm-ephemeral` ou Oracle ARM VPS | Aprovar imediatamente para encerrar de vez qualquer compilação ARM no MacBook Pro |
| **D8** | **Cadência de 3 camadas para automação por PR (F7)** | Aprovar separação entre Camada A (todo PR), Camada B (pós-merge de lote/render) e Camada C (RC completo) | Aprovar — evita gargalo de hardware físico por PR sem cortar nenhuma verificação antes da release |

---

## Resumo

1. O plano estrutura a validação da build final do Nuvio TV (DS 2.1) em **7 frentes independentes**, mantendo escopo exclusivo de TV e carga pesada fora do MacBook Pro.
2. **F1 (Paridade Visual):** cobre 100% das 18 `TELA_*` e fluxos em Vidro e Sólido (`pt`, `1920×1080`) com máscaras (`SSIM >= 0.985`, `ΔE <= 2.0/1.5`), estados de foco e tabela de copy (`DESIGN.md:322`).
3. **F2 (Componentes & Tokens):** valida `nv_tokens.h` sincronizado à `componentes2.lib.pen`, bloqueia literais hex/float/raio/fonte `<14 px`, garante contraste `$accent-ink >= 4,5:1` e rastreia cada componente por ID de mestre (proibindo `n3MxIM`/`U42qOy`).
4. **F3 (Materiais):** testa Vidro (blur `40/32 px`, tinta, contorno desligado) × Sólido e os 5 degraus de `gpunivel` (`foscoVetado`, vídeo sob vidro, `Mali-4*`/`Mali-G31`), com `capturas <= 1` e `passadas <= 3`.
5. **F4 (Motion):** mede curvas e durações (`VM6`, `VM4`, `T2–T13`, `Boot`, `MV-01..10`, `M3–M7`) em captura determinística `60 fps` (`±17 ms`, `RMSE <= 0.05`, `0` overshoot) e valida movimento reduzido (`120 ms`, `0 px`).
6. **F5 (Performance TV):** compara C9, TCL e tier fraco (`Tizen 4.0` 793 MB / `Mali-G31`) em ordem A/B contra baseline congelada `v2.0.8`, com orçamento por tela incluindo teto de overdraw `fill_max <= 2.5x–3.5x` (atacando a regressão já medida de `58→19 fps` na C9), cold-start, transições e RSS/VRAM.
7. **F6 (Funcional & Controle):** combina `testa-tudo.sh --sanitizers`, `estatica.py`, `guarda.sh`, novo crawler D-pad/Back/Hold-OK (`520 ms`) e `smoke_ibm.py` com playback sintético, mais conferência de controle real nas TVs.
8. **F7 (Consolidação & Gate):** endurece `.github/workflows/pr-gates.yml`, gera `relatorio-final.json` + `RELATORIO-FINAL.md` por PR em 3 camadas (PR, Lote, RC) e roda gate `/impeccable` em `sonnet` **só com PNG** (P0/P1 bloqueiam; MD5 conferido por `haiku`; Neon no T3 fora do caminho crítico).
9. **Lacunas críticas:** faltam orquestrador visual/motion, crawler D-pad, `perf-c9.sh`, `--budget` no `perf-compara.py`, toolchain ARM fora do Mac, baseline limpa `v2.0.8`, specs de `F01/F03/F08/F09/F12`, re-sync de `nv_tokens.h` e fix de `NUVIO_UI_PREVIEW=1`.
10. **Decisões do dono (D1–D8):** fechar commit da baseline, status do `fluxo03`, limiares bloqueantes, prova em hardware fraco, limpeza de `n3MxIM`/`gfx_chrome`, build ARM na IBM/VPS e cadência em 3 camadas.
