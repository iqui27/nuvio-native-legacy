# Plano B · Análise da build final do Nuvio TV (redesign DS 2.1)

Objetivo: provar, com evidência mensurável e reprodutível, que a build final em
`integracao/2.1` (1) reproduz fielmente os materiais **Vidro** e **Sólido** e os
componentes das pranchas `[spec]` do Pencil, e (2) roda com performance impecável
na TV. Este documento é **só o plano** — nada aqui é executado nesta sessão.

Fonte da verdade: `/Volumes/Cache - 2/Nuvio/DESIGN.md` (coesão acima de tudo;
motion obrigatório; Vidro e Sólido com paridade 1:1). Lib de mestres:
`componentes2.lib.pen` (md5 `616722bdb3b9b4b4e8d5b13513d9118a`). Specs e atlas em
`docs/fluxos/fluxoNN/specs-fluxoNN.md` + `atlas-fluxoNN.json` + `capture-map/`;
PNGs de referência em `review-exports/fluxoNN/` com `md5.txt`. Os `.pen` são
criptografados: nenhuma frente abre `.pen` — só a sessão de desenho escreve, e o
orquestrador lê via Pencil MCP no Mac mini.

## Princípios operacionais (valem para todas as frentes)

- **Nada pesado no Mac.** Build, harness, capturas em lote, extração de frames e
  diffs rodam na IBM Ephemeral ou na VPS/PC de testes. O Mac (este checkout e o
  MacBook Pro) fica só com Pencil, orquestração e o preview leve (`tools/mac.sh`).
  A C9 é dirigível a partir do MacBook Pro, mas o build ARM roda em container.
- **Papéis por modelo** (REGRA-agilizar-0912 / REGRA-neon-0812):
  - **Neon** (`gemini-4-neon`, esforço alto, no T3) assume a paridade Pencil×App
    sozinho, escreve código C delimitado (Claude revisa o diff) e faz o 1º passe
    de motion. É 5–15× mais lento: roda em segundo plano, fora do caminho crítico.
  - **Subagente `sonnet`**: gate `/impeccable` (só PNG), revisão de motion e de diff.
  - **Subagente `haiku`**: md5, manifesto, conferência de arquivos/logs (mecânico).
  - **Opus**: só desenho de UI (ou Neon extra-alto para telas novas).
- **Gate:** só **P0/P1 bloqueiam**. P2/P3 viram lista para a rodada seguinte.
  Decisão pequena = «auto · recomendação» no `DESIGN.md`. **Variável nova, apagar
  algo e cortar/adiar/simplificar escopo exigem OK do dono.** Motion nunca é
  opcional. Capturas em **pt**; tradução en+28 só no merge (Devin).
- **Avaliador recebe só PNG**, nunca URI de `.pen`. Tudo via PR para
  `integracao/2.1`; Devin confere e mergeia. Nunca push direto.
- **Sigilo:** nunca gravar tokens, credenciais, URLs de M3U nem dados reais em
  Git. Evidência privada fica em `/home/ubuntu/nuvio-capturas-privado/` (700/600).

## Inventário de cobertura (entrada comum a F1–F6)

Fluxos com specs: `00, 01, 02, 04, 05, 06, 07, 08, 09, 10, 11, 12` e
`hub-aiostreams`. **`fluxo03` não tem diretório de specs** — lacuna a confirmar
com o dono (existe? foi renomeado/fundido?). F08 é o maior (~321 telas; gate
historicamente bloqueado, ver `gate-f08-r7-bloqueado`). Antes de qualquer frente,
um subagente `haiku` congela o **manifesto de cobertura**: para cada fluxo, a
lista de `specId` × estado × material (Vidro/Sólido) × foco esperado, extraída de
`specs-fluxoNN.md` + `CAPTURE-MAP.*.json`, cruzada com os PNGs em `review-exports/`
(conferindo `md5.txt`). Saída: `manifesto-cobertura.json` com, por tela,
`{fluxo, code, specId, estado, material, foco, refFile, md5, temCaptureMap}`.
Tela sem `[spec]` ou sem `CAPTURE-MAP` entra como **lacuna explícita**, não como
aprovação silenciosa.

---

## F1 · Paridade visual tela a tela (build × `[spec]`)

**Objetivo.** Cada tela de cada fluxo, em **Vidro e Sólido**, com o **foco
esperado**, reproduz a prancha `[spec]` dentro de uma tolerância definida.

**Método e ferramenta.**
1. `haiku` valida o `manifesto-cobertura.json` e a integridade dos PNGs de
   referência (md5 de `review-exports/fluxoNN/md5.txt`).
2. Capturas da build final via harness `cap.py` na IBM
   (`/home/ubuntu/nuvio-capturas-privado/cap.py`), 1920×1080, slot `teste`
   (perfil sintético, sem tocar na conta real) e slot `conta` onde a tela exige
   dados reais. Navegação por `cap.py key/keys` e portas diretas (`abrir:<id>`,
   `guia`, `farol`, `azul`, `spotlight`…). Cada captura grava `binarySha`,
   `materialEffective`, `effectsLevel`, `locale`, `expectedFocus` no `observed`
   do `CAPTURE-MAP`.
3. **Prova de GPU real** para vidro: as telas flutuantes (ilhas, painéis, modais,
   menus) são recapturadas na **C9** e na **TCL/Tizen**, porque o blur do
   `llvmpipe` headless difere do GPU real (ver lacuna L1).
4. Julgamento: agente **`nv-revisor-png`** em modo `PARIDADE_PENCIL` (Neon assume
   a visão PNG×spec; `sonnet` confere o diff e os bloqueios automáticos). Exige
   `CAPTURE-MAP` 1:1; `specId`/locale/foco/resolução divergentes = **P1**.
5. Diff pixel complementar: `tools/vidroc9_pixel_diff.py` **generalizado**
   (hoje fixo em home/detail/settings e num caminho/máscara de relógio) para
   varrer todas as telas do manifesto, com máscara por tela das regiões
   dinâmicas (relógio, contadores, arte). Métrica PAE (canal máximo).

**Entradas.** `manifesto-cobertura.json`; PNGs `[spec]` em `review-exports/`;
`CAPTURE-MAP.*.json`; build final (`origin/integracao/2.1`, SHA pinado).

**Critério aprovado/reprovado (mensurável).**
- Cobertura: **100%** dos `specId` do manifesto com captura pareada ao `specId`
  correto, em Vidro **e** Sólido, no foco esperado. Tela sem par = P1.
- Estrutura: layout, hierarquia, ritmo de espaçamento, raio, papel tipográfico
  (`NV_TXT_*`), anel/superfície de foco e contraste (`$accent-ink ≥ 4,5:1`,
  foco `≥ 3:1`) conferem com a prancha. Elemento `[spec]` ausente/errado = P1.
- Pixel build×spec: **não** usar PAE cru ≤ 2/255 aqui — o render do Pencil e o
  do app diferem (fonte, blur, arte), então esse limiar (do `vidroc9_pixel_diff`,
  que compara o **mesmo** render antes×depois) daria falso P1. Medir por
  **regiões-âncora**: offset de geometria ≤ T px e cor ΔE ≤ T nos elementos-chave
  (T = tolerância, decisão D3), + julgamento perceptual do `nv-revisor-png`.
  PAE ≤ 2/255 fica reservado a diffs do **mesmo render** (F3 Vidro×Sólido, F6
  regressão). Divergência estrutural confirmada pelo revisor = P1.
- Cópia: tabela spec×app por material; rótulo estrutural diferente da spec = P1
  (regra «Paridade cobra a cópia», DESIGN.md G-04).
- Veredito `nv-revisor-png`: `VEREDITO PARIDADE PENCIL OK` com `p0p1` vazio.

**Máquina.** IBM (capturas em lote + diff); C9 + TCL + emulador Tizen (prova de
GPU real do vidro); Mac mini/central só orquestra.

**Quem executa.** `haiku` (manifesto/md5) → harness IBM (capturas) → **Neon**
(visão PNG×spec) + **`sonnet`** (diff/bloqueios) via `nv-revisor-png`.

**Custo/tempo.** Manifesto+md5: minutos (haiku). Capturas: ~2–4 s de settle por
tela; ~321 telas só do F08 ⇒ lote de horas na IBM, paralelizável por fluxo (≤4
sessões pesadas simultâneas). Revisão Neon: 5–15× mais lento, em segundo plano.
Diff generalizado: 1 ferramenta a criar (L2), ~1 dia.

**Dependências.** Manifesto de cobertura; `CAPTURE-MAP` completo por fluxo;
generalização do `vidroc9_pixel_diff.py` (L2); decisão D3 (tolerância) e D1
(baseline). F08 pode bloquear a cobertura total (L4).

---

## F2 · Fidelidade de componentes e tokens (rastreável por ID de mestre)

**Objetivo.** O código usa os **mesmos mestres/tokens** da lib, sem literal
divergente, e cada componente é rastreável ao `specId`/ID de mestre da lib.

**Método e ferramenta.**
1. **Tokens:** `python3 tools/tokens/gen-nv-tokens.py --check` falha (rc=1) se
   `src/nv_tokens.h` difere do gerado a partir de `tools/tokens/pencil-vars.json`
   (dump de `GetVariables()` da lib). `haiku` confere o md5 da lib
   (`616722bdb3b9b4b4e8d5b13513d9118a`) e que `pencil-vars.json` corresponde a
   esse dump (145 variáveis ativas, sem `$peach`).
2. **Hex/pixel literal:** auditoria de hex no diff do `tools/run-gates.py`
   (`--strict-hex`, allowlist de stops do logo e bitmasks) + regra
   Variable-Only do `nv-revisor-png` (P1 em hex/pixel cru fora de
   `nv_tokens.h`/`NV_*`).
3. **Acento dinâmico:** todo destaque por `ajustes_acento`/`uAcento`, tinta
   `$accent-ink ≥ 4,5:1`; bypass = P1.
4. **Rastreabilidade por mestre:** reusar `tools/rastreio/grafo.py` +
   `guarda.py`/`travar.py` para mapear `specId`/ID de mestre → símbolos C
   (`NV_*`, componentes). Onde o grafo não cobre um mestre, `haiku` gera a
   tabela faltante e o `sonnet` confere. Dock/sidebar devem ser **ref da lib,
   0 override** (memória `pencil-componente-compartilhado`); override visual em
   componente compartilhado = P1.
5. **i18n:** `tools/idiomas.py` + `tools/varredura-i18n.py` (diferencial) — texto
   novo sem `i18n()`/tradução nas 29 tabelas = P1 (tradução efetiva só no merge).

**Entradas.** `src/nv_tokens.h`, `tools/tokens/pencil-vars.json`, md5 da lib,
diff `origin/integracao/2.1...HEAD`, `tools/rastreio/*`, `docs/tokens-c.md`
(mapa papel→constante; **confirmar existência** — lacuna L3 se ausente).

**Critério aprovado/reprovado.**
- `gen-nv-tokens.py --check` rc=0; md5 da lib confere; 0 variável `$peach`.
- Auditoria de hex do `run-gates.py`: **0 FAIL** fora das exceções documentadas.
- **0 literal divergente** de cor/raio/fonte/peso/mola fora de `NV_*`.
- Cada componente do manifesto tem linha rastreável `mestre → código`; **0
  override** em componente compartilhado da lib.
- `varredura-i18n` diferencial limpo.

**Máquina.** IBM (ou qualquer host com o checkout) para o estático; `haiku`/
`sonnet`/Neon conforme o papel. Nada pesado no Mac.

**Quem executa.** `haiku` (md5/checks mecânicos) + **Neon** (patch C delimitado,
se houver correção) com **`sonnet`** revisando o diff; `nv-revisor-png` para as
regras de token/i18n.

**Custo/tempo.** Checks: minutos por PR. Grafo de rastreabilidade: reuso do
existente; preencher lacunas ~horas. Correções de literal: por lote, Neon+sonnet.

**Dependências.** Dump de variáveis sincronizado com a lib; `tools/rastreio`
cobrindo os mestres (L3); `docs/tokens-c.md` presente.

---

## F3 · Materiais: Vidro × fallback Sólido por plataforma / GPU fraca

**Objetivo.** Vidro (blur, tinta, **contorno desligado**) e o fallback Sólido
`$solid-*` são **paridade 1:1** em geometria, e cada plataforma/GPU fraca cai no
degrau correto sem quebrar a leitura.

**Método e ferramenta.**
1. **Vidro:** conferir blur 32–40 px só em superfícies flutuantes (ilhas,
   painéis, modais, menus), tinta `$glass-tinta`/`$glass-bg`, borda suave 1 px
   `$stroke-soft`/`$glass-divider`. **Contorno desligado** = `stroke
   {enabled:false}` no `.pen` (memória `pencil-stroke-desligar`: `strokeWidth 0`
   não remove) — o orquestrador confere no MCP; a build não deve desenhar aro
   onde a spec desligou. Regressão de transparência/shader vs baseline (mesmo
   render): `vidroc9_pixel_diff.py` generalizado (L2), PAE ≤ 2/255 nas regiões
   de vidro.
2. **Sólido:** capturar a **mesma pose** com `materialEffective=solido` e
   comparar geometria 1:1 com a pose Vidro (só o material muda). Família
   `$solid-*` equivalente (`$solid-info/seg/key/chip/row-focus/seg-on`),
   `$panel` #141415 onde não há vidro.
3. **GPU fraca / ladder:** `src/gpunivel.c`/`.h` define os degraus automáticos:
   **0** vidro cheio, blur 2 passadas; **1** blur 1 passada (ainda fosco);
   **2** fosco off (`foscoVetado` persiste em `gpu-nivel.txt`); **3** orçamento
   gfx leve (dither, realces decorativos; motion fica, reduzido é manual);
   **4** vidro off. 720p é separado, nunca automático. O «mínimo global» é
   manual-only. Regra do ladder: 3 janelas limpas com FPS < min(refresh,60)−5
   sobem 1 degrau (~9 s); ganho ≥ 10% **e** ≥ 3 FPS por 3 janelas aceita o
   degrau, senão reverte; recuperação com 10 janelas FPS ≥ min(refresh,60)−2.
   Forçar cada degrau (`gpu-nivel.txt`/ajustes) na **Tizen** mais fraca suportada
   e na **TCL**, capturar e confirmar que o fallback Sólido mantém geometria e
   contraste. O ladder compila para Tizen/Android/webOS — verificar que webOS e
   Android também degradam sem blur quando o GPU não suporta (não só Tizen).
4. Julgamento `nv-revisor-png` `PARIDADE_PENCIL` por material; tabela de cópia
   spec×app **em cada material** (G-04).

**Entradas.** Manifesto (poses Vidro+Sólido), `gpunivel.h` (contrato do ladder),
capturas por `effectsLevel` na C9/TCL/Tizen, refs `[spec]` de cada material.

**Critério aprovado/reprovado.**
- Vidro: blur/tinta/borda conferem; **0 aro** onde a spec desligou contorno;
  PAE ≤ 2/255 nas regiões de vidro (telas estáveis, mascaradas).
- Sólido: **geometria idêntica** à pose Vidro (diff estrutural = 0 fora do
  material); contraste `$accent-ink ≥ 4,5:1` mantido.
- Ladder: em cada degrau forçado, a tela permanece legível (piso 14 px,
  contraste) e o material efetivo é o esperado; **0 tela quebrada/preta**.
- `nv-revisor-png` OK por material, `p0p1` vazio.

**Máquina.** **C9** (GPU webOS real), **TCL** (Android TV), **emulador Tizen**
5.0–10.0 no PC Henrique / KVM na VPS. IBM só para o diff/estático. O diff de
vidro da C9 **não** roda no sandbox da IBM (memória `lote4-ibm-reteste`:
`sandbox-exec` ausente quebrou `vidro_c9`).

**Quem executa.** Harness IBM + sessões fixas de teste (C9/TCL/Tizen) para
capturas por degrau; **Neon** paridade; **`sonnet`** confere; `haiku` md5.

**Custo/tempo.** Capturas por degrau × tela: horas (Tizen é o gargalo). Diff
generalizado: L2. Forçar ladder e recapturar: ~1 dia de setup por plataforma.

**Dependências.** F1 (capturas/manifesto); L2 (diff generalizado); acesso às TVs
físicas (C9 pode estar em standby — avisar o dono, não loopar); decisão D2
(piso de TV suportada) e D6 (llvmpipe conta como prova de vidro?).

---

## F4 · Motion: curvas e durações medidas em vídeo/frames

**Objetivo.** As transições medidas na build batem com as curvas/durações do
`DESIGN.md`, em Vidro e Sólido, e o **movimento reduzido** anima só o alfa.

**Método e ferramenta.**
1. **Registro de curvas (fonte DESIGN.md):** dock sai 180 ms
   `cubic-bezier(.4,0,1,1)` (alfa 1→0, +24 px); dock volta 320 ms expo
   `1−2^(−10t)` (alfa 0→1, base y1032); reduzido = alfa linear 120 ms/direção;
   Orbit `cubic-bezier(0.22,1,0.36,1)` 650 ms (`eo-ease`, `eo-step-ms`=650);
   Hub MV-01…10 abrir 320 ms expo / fechar 140 ms / reduzido 120 ms. VM5/VM6
   (`A698H`), VM13/14/15/16 e M3/M4/M5/M7 do F12. Foco da pílula «Opções» aos
   32 ms (expo) / 60 ms (reduzido), limiar alfa ≥ 0,5.
2. **Captura de vídeo** das transições na C9/TCL (GPU real, fps real) e/ou
   gravação de frames no harness IBM (`ffmpeg` disponível no host).
3. **Extração e medição:** ferramenta **a criar** `tools/motion-frames.py`
   (L5): `ffmpeg` explode o clipe em frames com timestamp; rastreia alfa/
   posição/escala da região animada por frame; ajusta a curva e a duração
   medidas e compara com o registro do DESIGN.md (tolerância de timing).
4. **Revisão:** agente **`impeccable-motion-reviewer`** / subagente `sonnet`
   (só frames/PNG) para continuidade, timing, craft e reduzido; **Neon** faz o
   1º passe em paralelo para achar tiras que o Claude perde (Claude confere
   cada achado — Neon infla severidade).

**Entradas.** Clipes/frames das transições; registro de curvas do DESIGN.md;
`eo-ease`/`eo-step-ms` e `NV_MOLA_*` em `nv_tokens.h`; poses VM/MV por fluxo.

**Critério aprovado/reprovado.**
- Duração medida dentro de **±1 frame** (≈±16,6 ms a 60 fps) da duração alvo;
  curva medida com erro de forma ≤ limiar (a definir, D3) vs bezier/expo alvo.
- Último quadro fixa o estado final (alfa 1, deslocamento 0); sem wrap/overshoot
  não previsto.
- **Movimento reduzido:** só alfa, linear, 120 ms/direção; geometria faz snap.
- Toda transição VM/MV do manifesto tem **frames + prova** (motion nunca
  opcional; falta de prova = P1).
- Revisor de motion: 0 P0/P1.

**Máquina.** C9/TCL (vídeo fps real); IBM (extração/medição com ffmpeg). Mac só
orquestra.

**Quem executa.** Sessões de teste (vídeo) → IBM (`motion-frames.py`) →
**`sonnet`** (motion reviewer) + **Neon** (1º passe). `haiku` confere contagem
de frames/manifesto.

**Custo/tempo.** `motion-frames.py` a criar: ~1–2 dias. Medição por transição:
minutos de ffmpeg + análise; dezenas de transições ⇒ horas. Neon em 2º plano.

**Dependências.** L5 (ferramenta de frames inexistente hoje); clipes das TVs;
registro de curvas completo no DESIGN.md; D3 (tolerância de timing/curva).

---

## F5 · Performance: fps, abertura/transição, memória/GPU vs build anterior

**Objetivo.** A build final não regride contra a build **de antes do redesign**
e cumpre um **orçamento por tela** na C9 e nas TVs mais fracas suportadas.

**Método e ferramenta.**
1. **Telemetria:** flag `perf-tv` no `dados_dir()` da C9 → linhas `[perf-tv]`
   (`screen, frames, p50_ms, p95_ms, max_ms, over33, uploads_pf, text_pf,
   blur_pf, glass_pf`). Android: `tools/perf-tv.sh <adb-serial> [out]` (âncoras
   perf-only, restaura a property, não reseta dados). Coletar o **mesmo
   roteiro**, perfil/conteúdo/resolução/tema e cache quentes nas duas builds.
2. **Comparação:** `python3 tools/perf-compara.py --capture perf.log out/`
   gera `perf.csv`/`summary.txt`; `perf-compara.py a.csv b.csv` dá o delta
   B−A por tela. `over33` = frames > 33 ms (abaixo de 30 fps). `EXPECTED` cobre
   home, home-stage/round, collection-* (grid/timeline/cover-flow/ranking/saga/
   decades/wall/showcase), detail, context-menu, settings, player-overlay,
   stats-panel — **conferir cobertura** (`MISSING:` lista telas não observadas).
3. **Memória/GPU:** telemetria de pressão (`$pressure-ok/warn/crit` em Ajustes)
   e `gpunivel` (FPS por degrau, `gpu-nivel.txt`). Nas TVs fracas, confirmar que
   o ladder mantém fps estável sem estourar memória.
4. **Baseline:** build de antes do redesign (tag `v2.0.5` ou commit «2.1 base»
   — **D1**), mesmo roteiro, mesmas condições.

**Entradas.** `perf.log`/`perf.csv` das duas builds (final e baseline) por
plataforma; roteiro fixo de navegação; `gpunivel.txt`; leitura de pressão.

**Critério aprovado/reprovado (mensurável, orçamento por tela).**
- **C9 (GPU forte):** p95 ≤ **16,6 ms** (60 fps) nas telas de navegação;
  `over33 = 0` em repouso/scroll; abertura/transição dentro do alvo de motion
  (F4). Regressão vs baseline: **p95 não piora > limiar** (D2) em nenhuma tela.
- **TV fraca suportada (Tizen/TCL piso, D2):** fps estável ≥ **30** via ladder
  (sem trancos sustained); `over33` dentro do orçamento por tela; memória sem
  crescimento sustentado (sem leak) ao navegar o roteiro repetido.
- `blur_pf`/`glass_pf`/`uploads_pf`/`text_pf` por frame não sobem acima do
  orçamento por tela (a fixar com o dono, D2).
- **0 tela `MISSING`** no `summary.txt` do roteiro combinado.
- Os números absolutos de orçamento são **decisão do dono** (D2); até lá, o
  critério bloqueante é «não regride vs baseline» + `over33=0` na C9.

**Máquina.** **C9** (webOS), **TCL** (Android), **Tizen** fraca (PC/VPS). IBM
para agregar CSVs/deltas. Build ARM em container (MacBook Pro), não no Mac host.

**Quem executa.** Sessões fixas de teste (C9/TCL/Tizen) coletam; `haiku` agrega
e confere cobertura; `sonnet`/Neon interpretam regressões; dono fixa orçamento.

**Custo/tempo.** Coleta por roteiro × plataforma × 2 builds: horas (C9 ~30 s de
build + navegação manual; Tizen é o gargalo). Agregação: minutos. Baseline
exige pinar a ref (D1) e recoletar nas mesmas condições.

**Dependências.** D1 (ref baseline), D2 (orçamento/piso de TV); roteiro fixo
reprodutível; TVs alcançáveis; `perf-tv.sh`/`perf-compara.py` (existentes).
Lacuna L6: sem orçamento absoluto definido hoje.

---

## F6 · Regressão funcional e navegação por controle remoto

**Objetivo.** Nenhuma regressão de comportamento/navegação por D-pad fora do
escopo do redesign; foco, Back por camada, OK longo e portas diretas funcionam.

**Método e ferramenta.**
1. **Roteiros de navegação** no harness IBM (`cap.py key/keys`: up/down/left/
   right/ok/back/ok:hold, `abrir:<id>`, `guia`, `farol`, `azul`, `verde`,
   `spotlight`, `ime:*`) e nas TVs físicas (controle real). Conferir foco
   esperado por tela (do `CAPTURE-MAP`), Back por camada, bloqueio de OK
   repetido, hold, e que a ilha/relógio nativa não se move.
2. **Regressão pixel** fora do escopo visual: `nv-revisor-png` em modo
   **`REGRESSAO`** (App Antes × Depois) para lotes internos não-redesign;
   `paridade_pencil:null` obrigatório nesse modo. Para telas redesign, usar
   `PARIDADE_PENCIL` (F1) — `REGRESSAO` não substitui paridade.
3. **Funcional:** suítes C existentes via `run-gates.py --lote-tests`
   (comecar.sh, acentos.sh, regressão Darwin na IBM/Mac de teste) e
   `tools/testa-tudo.sh`/`tpk-testa.sh` (sanity headless). Sem mutação de dados
   reais (logout/excluir/avaliar/add-on) — slot `teste` para estados sintéticos.
4. **Plataforma:** isolar mudanças TV sob o predicato de plataforma; confirmar
   que não vazam para outras plataformas indevidamente.

**Entradas.** `CAPTURE-MAP` (foco esperado), roteiros de teclas do
`CATALOGO-CAPTURAS.md`, build final + baseline, suítes C.

**Critério aprovado/reprovado.**
- **0 regressão** de foco/Back/OK/portas diretas vs comportamento esperado;
  Back por camada correto; ilha/relógio na posição de amostra.
- `REGRESSAO`: **0 pixel** não intencional fora do escopo do lote; se o lote
  muda layout, `REGRESSAO` bloqueia (P1) e exige `PARIDADE_PENCIL`.
- Suítes C e `run-gates.py`: **0 FAIL**.
- **0 P0** (crash, perda de dados reais `~/.nuvio`/TCL, quebra de outra
  plataforma).

**Máquina.** IBM (roteiros headless + suítes); C9/TCL/Tizen (controle real).
Mac de teste só para a camada macOS do gate, em worktree limpa.

**Quem executa.** Harness IBM + sessões de teste; **`sonnet`**/Neon
(`nv-revisor-png`); `haiku` confere logs/suítes.

**Custo/tempo.** Roteiros: horas por fluxo (paralelizável). Suítes C: minutos.
Regressão pixel: reuso do harness `compare`.

**Dependências.** F1 (capturas/manifesto); baseline (D1); roteiros reprodutíveis;
slot `teste` configurado.

---

## F7 · Consolidação num relatório único + gate final automatizado por PR

**Objetivo.** Um relatório único por build/PR reunindo F1–F6, e o gate final
rodando **automaticamente a cada PR** para `integracao/2.1`.

**Método e ferramenta.**
1. **Relatório único:** agregador (a criar, `tools/relatorio-build-final.py`,
   L7) lê `manifesto-cobertura.json`, vereditos `nv-revisor-png` (JSON),
   `perf.csv`/`summary.txt`/deltas, resultado de motion (`motion-frames.py`),
   `gen-nv-tokens --check`, auditoria de hex/i18n e suítes C. Emite
   `RELATORIO-BUILD-FINAL.md` + `relatorio.json` com, por tela/fluxo:
   paridade Vidro/Sólido, tokens, material/ladder, motion, perf vs baseline,
   regressão, e o veredito agregado (0 P0/P1 ⇒ APROVADO).
2. **Gate final por PR:** pipeline = `run-gates.py` (portable + macos) →
   `nv-revisor-png` (`PARIDADE_PENCIL`/`REGRESSAO`) → **`/impeccable`** em
   subagente `sonnet` **só PNG** → agregador. Só **P0/P1 bloqueiam**; P2/P3
   viram lista. Automatizar via hook de PR (a criar, L8) que dispara o pipeline
   na IBM e posta o veredito no PR; Devin confere e mergeia.
3. **Rastreabilidade:** cada linha do relatório liga `specId` → captura →
   veredito → métrica, para auditoria de cobertura (memória
   `nuvio-auditoria-cobertura-telas`: inventário de telas do código × `[spec]`
   de todos os fluxos, conferido com orquestrador e Devin).

**Entradas.** Saídas de F1–F6; `run-gates.py`; vereditos JSON; PNGs (gate
sonnet só recebe PNG).

**Critério aprovado/reprovado.**
- Relatório cobre **100%** do manifesto; **0 tela sem veredito**.
- Gate agregado: **0 P0/P1** em todas as frentes ⇒ `APROVADO`; qualquer P0/P1
  ⇒ `BLOQUEIA` com a lista de achados e a frente responsável.
- Pipeline roda a cada PR sem intervenção manual; veredito postado no PR.
- `/impeccable` final em `sonnet` só PNG; `.pen` nunca exposto ao avaliador.

**Máquina.** IBM (pipeline pesado + agregação); Mac mini/central orquestra e
posta; gate sonnet em subagente. Nada pesado no Mac host.

**Quem executa.** `haiku` (agrega/confere) + **`sonnet`** (gate/impeccable) +
**Neon** (paridade); orquestrador (Mac mini) dispara; Devin mergeia.

**Custo/tempo.** Agregador + hook de PR a criar (L7/L8): ~2–3 dias. Por PR:
minutos (estático) + o tempo das frentes visuais/perf já rodadas. Gate sonnet:
por lote, só PNG.

**Dependências.** F1–F6 produzindo saídas estruturadas; L7/L8; decisão D4
(F08) e D5 (automatização do gate por PR).

---

## Lacunas (ferramenta inexistente, tela sem `[spec]`, métrica sem baseline)

- **L1 · Vidro headless ≠ GPU real.** O `llvmpipe` da IBM renderiza blur
  diferente do GPU da C9/Tizen. Capturas headless provam geometria/cópia, mas
  **não** o vidro real. Prova de vidro exige C9/TCL/Tizen. (Decisão D6.)
- **L2 · `vidroc9_pixel_diff.py` é fixo.** Hoje só home/detail/settings, caminho
  e máscara de relógio hardcoded. Generalizar para todas as telas/materiais do
  manifesto, com máscara por tela. (~1 dia.)
- **L3 · Rastreabilidade por mestre / `docs/tokens-c.md`.** Confirmar que
  `tools/rastreio/grafo.py` cobre todos os mestres e que `docs/tokens-c.md`
  existe (não encontrado neste checkout). Preencher o que faltar.
- **L4 · F08 (~321 telas) historicamente bloqueado.** Cobertura total pode
  travar no F08; sequenciar e tratar como risco (memória `gate-f08-r7-bloqueado`).
- **L5 · Sem ferramenta de medição de motion.** `perf-compara.py` mede fps, não
  curva/duração. Criar `tools/motion-frames.py` (ffmpeg + rastreio de
  alfa/posição + ajuste de curva). (~1–2 dias.)
- **L6 · Sem orçamento absoluto de perf.** `perf-compara.py` dá deltas, não
  passe/falha absoluto. Definir orçamento por tela e piso de TV (D2).
- **L7/L8 · Sem agregador nem gate automático por PR.** `run-gates.py` é
  manual/por agente. Criar `relatorio-build-final.py` (L7) e o hook de PR (L8).
- **L9 · `fluxo03` sem specs.** Confirmar existência/escopo com o dono.
- **L10 · Baseline não pinada.** «Build de antes do redesign» precisa de ref
  exata (D1) e recoleta nas mesmas condições.
- **L11 · Sandbox IBM sem `sandbox-exec`.** O diff de vidro da C9 não roda no
  sandbox da IBM (memória `lote4-ibm-reteste`); rodar no Mac/C9.

## Decisões que precisam do dono

- **D1 · Ref baseline.** Qual é a «build de antes do redesign»: tag `v2.0.5`,
  um commit «2.1 base», ou outro? Pinar o SHA.
- **D2 · Orçamento de perf + piso de TV.** Números absolutos por tela (p95,
  `over33`, `blur_pf`/`glass_pf`/memória) e quais TVs fracas são o piso suportado
  (Tizen 5.0? modelo TCL?). Sem isso, só «não regride vs baseline» bloqueia.
- **D3 · Tolerância de diff e de motion.** Build×spec: offset de geometria ≤ T px
  e cor ΔE ≤ T nas regiões-âncora (fixar T) + perceptual; PAE ≤ 2/255 só para
  diffs do mesmo render (Vidro×Sólido, regressão). Motion: erro de forma de
  curva e ±frames de timing. Confirmar/ajustar.
- **D4 · F08.** Sequenciamento e desbloqueio das ~321 telas (risco de cobertura).
- **D5 · Gate automático por PR.** Autorizar o hook que dispara o pipeline na
  IBM e posta veredito (nada de Workflow sem OK do dono).
- **D6 · llvmpipe conta como prova de vidro?** Ou só GPU real (C9/TCL/Tizen)
  vale para material Vidro?
- **D7 · `fluxo03`.** Existe? Está no escopo da build final?

Nenhuma frente corta/adia/simplifica escopo, cria variável nova ou apaga algo
sem OK do dono. Motion é obrigatório em todas as telas com transição.

---

## Resumo (≤15 linhas)

1. 7 frentes independentes: F1 paridade visual, F2 tokens/componentes, F3 materiais Vidro×Sólido, F4 motion, F5 perf, F6 regressão/navegação, F7 consolidação+gate por PR.
2. Entrada comum: `manifesto-cobertura.json` (specId×estado×material×foco) de todos os fluxos + md5 dos PNGs `[spec]`; tela sem spec = lacuna, não OK.
3. F1: 100% cobertura Vidro+Sólido no foco certo; build×spec por geometria/ΔE+perceptual (não PAE cru); `nv-revisor-png` OK (0 P0/P1). Neon julga, sonnet confere.
4. F2: `gen-nv-tokens --check` rc=0, md5 lib confere, 0 literal divergente, rastreável por mestre, 0 override em componente compartilhado.
5. F3: contorno desligado, blur só em flutuantes, Sólido geometria 1:1, ladder `gpunivel` 0→4 por degrau na Tizen/TCL/C9 sem tela quebrada.
6. F4: curvas/durações do DESIGN.md medidas em frames (±1 frame), reduzido só alfa 120 ms; criar `motion-frames.py`.
7. F5: `perf-tv`/`perf-compara.py` vs baseline; C9 p95 ≤ 16,6 ms e `over33=0`; TV fraca ≥ 30 fps via ladder; orçamento absoluto = D2.
8. F6: foco/Back/OK/portas diretas sem regressão; `REGRESSAO` PAE ≤ 2/255 fora do escopo; suítes C 0 FAIL; 0 P0.
9. F7: relatório único + gate `run-gates`→`nv-revisor-png`→`/impeccable` (sonnet só PNG) automático por PR; só P0/P1 bloqueiam.
10. Máquinas: pesado IBM/VPS/PC testes; C9/TCL/Tizen GPU real; Mac só Pencil/orquestração/preview leve; vidro real não se prova no llvmpipe.
11. Papéis: Neon paridade+C delimitado; sonnet gate/motion/diff; haiku mecânico; Opus só desenho; tudo via PR, Devin mergeia; capturas pt, tradução no merge.
12. Lacunas: diff vidro fixo (L2), sem ferramenta motion (L5), sem orçamento absoluto (L6), sem agregador/hook PR (L7/L8), fluxo03 (L9), F08 ~321 telas (L4).
13. Decisões do dono: baseline (D1), orçamento/piso TV (D2), tolerâncias (D3), F08 (D4), gate automático (D5), llvmpipe como prova (D6), fluxo03 (D7).
14. Nada cortado/adiado/simplificado, variável nova ou apagar sem OK do dono; motion obrigatório; avaliador só recebe PNG.