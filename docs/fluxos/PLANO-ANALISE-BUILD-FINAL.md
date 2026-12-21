# Plano de análise da build final · Nuvio TV, redesign DS 2.1

Data: 11/12/2026. Autor: sessão de planejamento, que só leu e escreveu este arquivo. Nenhum build, captura, `.pen`, código ou outro documento foi tocado. Nada aqui foi executado.

**Objetivo.** Provar, na build candidata final de `integracao/2.1`, duas coisas:
1. materiais (Vidro e Sólido) e componentes fiéis às pranchas `[spec]` do Pencil;
2. desempenho na TV igual ou melhor que o da build anterior ao redesign.

**Regras que este plano respeita.**
- Escopo só TV. Celular, desktop, retrato, Duo e tvOS ficam fora.
- Nada pesado no Mac: build, harness, capturas e lotes rodam na IBM ou na VPS. O MacBook só repassa o `.ipk`/`.apk` pronto para a TV da LAN.
- Nenhum `.pen` é aberto por quem analisa. A referência é PNG exportado mais manifesto gerado pela sessão de desenho.
- Nada é cortado, adiado ou simplificado sem OK do dono com data. Prova faltante fica **BLOQUEADA** ou **PENDENTE com dono e data**, nunca «OK por herança».
- Capturas em pt. Nenhum token, credencial ou URL de M3U entra em relatório, log ou PNG versionado.
- Tudo que virar código entra por branch + PR para `integracao/2.1`. O Devin revisa e mergeia.

**Papéis.**

| Quem | Faz |
|---|---|
| Neon (`gemini-4-neon`, T3) | código C delimitado das ferramentas novas e paridade Pencil × App (`nv-revisor-png`) |
| Subagente `sonnet` | gate `/impeccable` só com PNG, revisão de motion por quadros, revisão de diff do que o Neon escreveu |
| Subagente `haiku` | md5, contagem, conferência de manifesto, coerência entre mapas e índices |
| Sessões fixas de teste | `capturas-ibm`, `capturas-ibm-teste`, `teste-lg-webos`, `teste-android-tv`, `teste-tizen` |
| Central | orquestra, abre PRs, leva decisões ao dono |

---

## 0. Pré-requisitos comuns (antes de qualquer frente)

| # | Item | Como | Quem | Custo |
|---|---|---|---|---|
| P1 | **Congelar a candidata.** SHA único `RC` em `integracao/2.1`, com a lista dos lotes mergeados por fluxo. | `git log --first-parent`, tabela «fluxo/lote → PR → SHA». | haiku | 15 min |
| P2 | **Congelar a referência.** md5 da lib (`616722bdb3b9b4b4e8d5b13513d9118a`) e de cada `fluxoNN.pen`, mais `md5.txt` dos PNGs de `review-exports/<fluxo>/`. | Conferir contra os md5 registrados no `DESIGN.md` e nos `LOTES.md`. | haiku | 20 min |
| P3 | **Mapa-mestre único** `CAPTURE-MAP.final.json`: união dos `CAPTURE-MAP` de `/Volumes/Cache - 2/Nuvio/docs/fluxos/*/capture-map/`, uma linha por estado × material. | Script novo `tools/auditoria/mapa-final.py` (a criar). | Neon; sonnet revisa | 0,5 dia |
| P4 | **Definir a base de comparação** de desempenho (decisão D1). | — | dono | — |
| P5 | **Perfil sintético fixo** para captura e medição: mesmas fileiras, mesmas artes identificadas por hash, idioma pt, sem conta real. | Semente em `dados-teste/` do `cap.py`; hashes das artes no mapa (regra C das lições). | sessão `capturas-ibm-teste` | 0,5 dia |

Estado dos mapas hoje (contado nos JSON em 11/12):

| Fluxo | Estados mapeados | Material declarado no mapa |
|---|---|---|
| F00 Entrada/login | 82 | nenhum |
| F01 Home | 154 | nenhum |
| F02 Detalhe | 58 | nenhum |
| F04 Dock/Sense | 116 | nenhum |
| F05 TV ao vivo/VOD | 45 (+25 no lote VOD) | Vidro; 1 Sólido |
| F06 Biblioteca | 54 | nenhum |
| F07 Perfil | 219 | Vidro em 121; 98 sem |
| F08 Ajustes | 167 | só Vidro |
| F09 Modais | **sem mapa** | — |
| F10 Juntos | 81 | Vidro e Sólido em pares |
| F11 Player | 62 | Vidro e Sólido em pares |
| F12 Celular (lado TV) | **sem mapa** | — |
| Hub AIOStreams | mapa com 0 entradas | — |

Total aproximado: 1.040 estados mapeados. Com a dupla Vidro/Sólido completa, a análise final tem cerca de 2.100 pares «prancha × app».

---

## Frente 1 · Paridade visual tela a tela, build × `[spec]`

**Objetivo.** Cada estado de cada fluxo, em Vidro e em Sólido, com o foco certo, bate com a prancha.

**Método, em três camadas.** A camada barata filtra; só a última dá veredito.

1. **Mecânica (haiku + script).** Para cada linha do mapa-mestre: existe o PNG da prancha, existe o PNG do app, os dois têm 1920×1080, `locale` = pt, `specId` e `expectedFocus` coerentes entre mapa do lote, mapa agregado e índice. Falha aqui é P1 automático (regra do `nv-revisor-png`).
2. **Triagem por pixel (script novo `tools/auditoria/paridade-pixel.py`).** Com ImageMagick, como já fazem `vidro_pixel_diff.py` e `vidroc9_pixel_diff.py`:
   - mascara o que varia por natureza (dígitos do relógio, arte de catálogo, spinner);
   - mede cor em pontos de amostra declarados por tela (`checkRegion` do mapa);
   - mede caixas dos elementos estruturais por detecção de borda;
   - calcula SSIM da tela mascarada, só para ordenar a fila.
3. **Veredito (`nv-revisor-png`, modo `PARIDADE_PENCIL`, Neon).** Em passes de no máximo 20 pares (R7), com a **tabela de cópia** spec × app por material (regra do `DESIGN.md` depois do #983). Todos os pares passam pelo revisor; a triagem só define a ordem e marca os suspeitos.

**Captura.** `cap.py` na IBM, slot `teste` para tudo que não exige conta e slot `conta` só onde a prancha depende de dado real. Material forçado por `NUVIO_SHOT_VIDRO` / `NUVIO_SHOT_VIDRO_QUAL`. Cada captura grava no mapa os campos `observed`: `binarySha`, `materialEffective`, `effectsLevel`, `artIds`, `captureSource` (app ou harness).

**Entradas.** `RC`, `CAPTURE-MAP.final.json`, PNGs de `review-exports/<fluxo>/` com md5, receitas de navegação do `CATALOGO-CAPTURAS.md`.

**Critério (proposta de tolerância; calibrar antes, ver D3).**

| Medida | Aprovado | Reprovado |
|---|---|---|
| Cobertura | 100% das linhas do mapa com captura do app no material pedido | qualquer linha sem captura = P1 |
| Foco | elemento focado = `expectedFocus`, e só ele | foco em outro elemento, dois focos ou nenhum = P1 |
| Geometria | caixas estruturais a ±2 px; raio e espessura de anel a ±1 px | acima disso = P1; entre 1 e 2 px em elemento secundário = P2 |
| Cor em Sólido | ponto de amostra a ≤ 1/255 por canal do token `$solid-*` (medida exata, como no #956) | > 1/255 = P1 |
| Cor em Vidro | duas amostras por superfície (sobre faixa clara e sobre fundo escuro), erro médio ≤ 4/255 com a arte fixada por hash | acima = P1; arte diferente da prancha = «não comparável», refazer |
| Cópia | 100% dos rótulos iguais à prancha | rótulo estrutural diferente = P1 |
| Regressão fora do escopo (app antes × depois) | diferença máxima ≤ 2/255 (limite já usado no `vidroc9_pixel_diff.py`) | acima = P1 |
| SSIM | só ordena a fila | nunca aprova nem reprova sozinho |

**Máquina.** IBM (`ibm-ephemeral`), dois slots em paralelo.
**Quem.** Captura: sessões `capturas-ibm-teste` e `capturas-ibm`. Mecânica: haiku. Script de pixel: Neon, com diff revisado por sonnet. Veredito: Neon.
**Custo (estimativa).** Captura: ~25 s por estado com navegação, ~2.100 estados, cerca de 7 h com os dois slots. Revisor: ~105 passes de 20 pares; o Neon é 5 a 15 vezes mais lento, então 1 a 2 dias corridos em segundo plano. Scripts: 1 dia.
**Dependências.** P1, P2, P3, P5; D2 e D3.

**Limites conhecidos, que não podem virar «OK».**
- O build Linux da IBM usa stub de vídeo: as telas do F11 sobre filme e os painéis do F10 sobre o player não mostram o quadro decodificado. Essas linhas precisam de captura na C9 ou na TCL (pedido de captura do próprio app) ou de um quadro-fixture declarado.
- A conta de captura não tem fonte IPTV. O F05 (Guia, Multiview, DVR) precisa de fixture sintética local, sem URL real.
- Estados de IME do sistema e leitura de QR a 3 m só existem em TV física (regra B das lições).
- llvmpipe não é a GPU da TV. A cor do vidro medida na IBM precisa de amostra de controle na C9 (Frente 3).

---

## Frente 2 · Fidelidade de componentes e tokens

**Objetivo.** O código desenha com os mesmos mestres e tokens da lib. Nenhum literal divergente. Cada componente rastreável pelo ID do mestre.

**Método.**

| Passo | Ferramenta | Existe? |
|---|---|---|
| 2.1 Header de tokens igual ao canvas | `python3 tools/tokens/gen-nv-tokens.py --check` | sim |
| 2.2 `pencil-vars.json` igual às variáveis da lib no md5 congelado | novo dump feito pela curadoria (única que lê a lib) + comparação de md5/chaves por haiku | dump a refazer |
| 2.3 Literal fora de token na **árvore inteira**, não só no diff | `tools/auditoria/literais.py` (a criar): varre `src/*.c` e `src/*.h` atrás de cor hex, raio, tamanho/peso de fonte e duração em ms fora de `NV_*`, com base de dívida que só diminui, no molde de `tools/auditoria/base.txt` | **não** (hoje `run-gates.py --strict-hex` só audita o diff, e o `pr-gates.yml` nem passa `--strict-hex`) |
| 2.4 Token órfão e token duplicado | no mesmo script: `NV_*` sem uso; dois literais iguais a um token existente | não |
| 2.5 Rastreio por mestre | `tools/tokens/mestres.json` (a criar): `ID do mestre → função C dona → arquivos que a chamam`. No código, marca `// [mestre:RPskZ]` na função dona. `tools/auditoria/mestres.py` confere os dois lados | **não** |
| 2.6 Tela usa o mestre, não cópia à mão | cruza `mestres.json` com o manifesto estrutural R3 de cada fluxo (lista de `ref` por tela): se a prancha usa o mestre X, o arquivo C da tela chama a função dona de X | depende do manifesto |
| 2.7 Acento e tinta | testes existentes `tests/foco_acento.sh`, `tests/ajustes_acento.sh`, `tests/vidro_acento.sh` nos 12 temas `$ac-*`; `$accent-ink` ≥ 4,5:1 | sim |
| 2.8 Tipografia | todo texto das telas redesenhadas usa papel `NV_TXT_*`; nada abaixo de 14 px | parte do 2.3 |

**Entradas.** `RC`, `src/nv_tokens.h`, `tools/tokens/pencil-vars.json`, `docs/tokens-c.md` (em `/Volumes/Cache - 2/Nuvio/docs/`), manifestos R3 dos fluxos, lista de mestres da lib exportada pela curadoria.

**Critério.**

| Medida | Aprovado | Reprovado |
|---|---|---|
| `gen-nv-tokens.py --check` | rc 0 | rc 1 = P1 |
| Variáveis da lib × `pencil-vars.json` | mesmas chaves e valores | qualquer diferença = P1 |
| Literais em arquivos de telas redesenhadas | 0 fora das exceções documentadas (stops do gradiente do logo) | ≥ 1 = P1 |
| Literais no resto da árvore | ≤ base registrada, e a base nunca cresce | crescimento = P1 |
| Mestres da lib com função dona | 100% dos mestres usados em alguma `[spec]` de TV | mestre sem dono = P1 |
| Tela × mestre | 100% das telas chamam a função dona dos mestres que a prancha usa | desenho à mão de um mestre = P1 (coesão) |
| Contraste | ≥ 4,5:1 texto, ≥ 3:1 foco, nos 12 acentos | abaixo = P1 |

**Máquina.** IBM (testes C no Docker `nuvio-build:2.1`) e GitHub Actions para 2.1, 2.3 e 2.5.
**Quem.** Scripts e marcação no código: Neon; diff revisado por sonnet. Comparações de md5 e chaves: haiku. Dump e lista de mestres: sessão de curadoria da lib.
**Custo (estimativa).** Scripts: 1,5 dia. Marcação `[mestre:…]` e `mestres.json`: 2 a 3 dias, em PRs por fluxo. Execução: minutos.
**Dependências.** P2; manifestos R3 de todos os fluxos; D4.

---

## Frente 3 · Materiais: vidro × fallback sólido

**Objetivo.** O Vidro sai como na prancha (blur, tinta, contorno desligado). O Sólido tem paridade 1:1 de geometria. A degradação automática em GPU fraca termina num visual que existe em prancha.

**O que o código faz hoje (lido nos headers).**
- Preferência «Interface de vidro» (`ajustes_vidro`), «Contorno do vidro» (`ajustes_vidro_contorno`), opacidade 0,60–0,92, qualidade 0 Automática / 1 Desempenho (fumê, sem blur) / 2 Alta.
- Escada automática (`gpunivel.h`): 0 vidro cheio, 2 passadas; 1 uma passada; 2 fosco desligado; 3 orçamento leve (dither, sem realces); 4 vidro desligado. Sobe um degrau com 3 leituras abaixo de min(refresh,60)−5 fps; desce com 10 leituras boas.
- Níveis de efeito do `.tpk` Samsung: 0, 1 (leves), 2 (mínimos).

**Método.**

| Passo | Como | Ferramenta |
|---|---|---|
| 3.1 Matriz de material | capturar um conjunto-âncora (1 tela por família de superfície: ilha, painel, modal, menu contextual, folha, dock, OSK, cápsula, toast; ~30 telas) em cada combinação: Vidro Alta; Vidro Automática degraus 0–4; Desempenho; Sólido por preferência | `cap.py` com `NUVIO_SHOT_VIDRO`, `NUVIO_SHOT_VIDRO_QUAL`, `NUVIO_GPU_NIVEL` |
| 3.2 Sólido forçado = Sólido escolhido | degrau 4 × preferência Sólido, mesmo estado | `paridade-pixel.py`, limite 2/255 |
| 3.3 Geometria Vidro × Sólido | diferença das caixas entre as duas capturas do mesmo estado | `paridade-pixel.py`, modo geometria |
| 3.4 Blur e tinta | duas amostras por superfície (faixa clara, fundo escuro) contra a prancha; registrar raio no espaço final, tamanho do alvo e área composta (regra complementar do #956) | `paridade-pixel.py` + log `[perf-tv]` (`blur_pf`, `glass_pf`) |
| 3.5 Contorno desligado | em repouso, nenhuma linha de 1 px na borda das superfícies onde a prancha não tem; conferir por perfil de luminância na borda | `paridade-pixel.py`, modo borda; testes `tests/menu_vidro_borda.sh` |
| 3.6 Orçamento do vidro | passadas de blur e capturas por quadro dentro do que o `DESIGN.md` fixa por tela (ex.: dock na volta, 1 captura e até 3 passadas; F04, alvo 320×180 e 2 passadas) | `tests/vidro_orcamento.sh`, `[perf-tv]` |
| 3.7 Controle em GPU real | o conjunto-âncora capturado na C9 e na TCL pelo pedido de captura do app, comparado com a captura da IBM | `tools/vidroc9_pixel_diff.py`, `tests/vidro_c9.sh` |
| 3.8 Escada em TV | forçar carga, registrar em log cada troca de degrau e conferir que o visual final é um estado da matriz 3.1 | log do governador na C9 e na TCL |

**Entradas.** `RC`, conjunto-âncora (a escolher com a sessão de desenho), pranchas Vidro e Sólido das âncoras, tokens `$glass-*` e `$solid-*`.

**Critério.**

| Medida | Aprovado | Reprovado |
|---|---|---|
| Geometria Vidro × Sólido | 0 px de diferença nas caixas | qualquer deslocamento = P1 |
| Sólido | ponto de amostra ≤ 1/255 do token | acima = P1 |
| Degrau 4 × Sólido por preferência | diferença máxima ≤ 2/255 | acima = P1 |
| Vidro × prancha | erro médio ≤ 4/255 nas duas amostras | acima = P1 |
| Contorno | 0 superfícies com fio onde a prancha não tem | ≥ 1 = P1 |
| Orçamento | passadas e capturas ≤ limite do `DESIGN.md` em 100% dos quadros medidos | estouro = P1 |
| IBM × C9/TCL | amostras de cor a ≤ 6/255 (GPU e dither diferentes) | acima = investigar; a TV manda |
| Escada | termina num estado da matriz, sem piscar entre degraus (≤ 1 troca a cada 9 s) | estado fora da matriz ou oscilação = P1 |

**Máquina.** IBM para 3.1–3.6; C9 e TCL para 3.7–3.8, com o `.ipk`/`.apk` compilado na IBM.
**Quem.** Capturas: sessões fixas. Scripts: Neon. Comparação de arquivos e md5: haiku. Leitura dos pares: Neon (paridade) e sonnet (gate).
**Custo (estimativa).** ~30 âncoras × 8 combinações = 240 capturas, ~2 h na IBM. C9 + TCL: meio dia com a TV livre. Scripts: incluídos na Frente 1.
**Dependências.** Frente 1 (script de pixel), build ARM fora do Mac, acesso à C9; D5 e D6.

**Lacuna central desta frente.** Os degraus 1, 2 e 3 e a qualidade «Desempenho» (vidro fumê sem blur) não têm prancha. Hoje não há contra o que comparar.

---

## Frente 4 · Motion

**Objetivo.** Cada transição contratada roda com a curva e a duração do contrato, em Vidro e Sólido, com interrupção correta e com o modo reduzido sem geometria intermediária.

**Fonte do contrato.** `DESIGN.md` (ex.: dock 180 ms `cubic-bezier(.4,0,1,1)` na saída e 320 ms `1−2^(−10t)` na volta; Hub abrir 320 ms expo, fechar 140 ms; reduzido alfa 120 ms), `motion-fluxo00.md`, `motion-contratos-fluxo10.md`, boards `[motion-frames]` exportados em PNG (quadros de 384×216, um por 1/60 s) e tokens `NV_MOTION_*`.

**Método, em três provas independentes.**

| Prova | Mede | Como | Ferramenta |
|---|---|---|---|
| 4.1 Curva calculada | o que o renderer calculou, quadro a quadro, com `dt` fixo de 1/60 s | traço em memória opt-in: id da transição, tempo, progresso `g`, retângulo, alfa, dono do input; descarrega ao sair da tela | **a criar**: `NUVIO_MOTION_TRACE` no produto (generalizar o patch privado `f06-frame-trace-test-only.patch`) + `tools/motion-mede.py` (generalizar o `measure-frame-trace.py` da IBM) |
| 4.2 Quadros exibidos | continuidade visual e foco em cada quadro | vídeo da saída Xvfb a 60 Hz nominal com carimbo de envio e consumo da tecla; tira de quadros comparada com o board `[motion-frames]` | `cap.py` + `ffmpeg` na IBM; revisão por sonnet (Neon faz primeiro passe em paralelo) |
| 4.3 Cadência física | frame-time real durante a transição | Frente 5, janela por transição | C9 e TCL |

Para cada transição, o roteiro cobre: abrir, fechar, reverter no meio (segunda tecla entre 60 e 120 ms), Back durante a animação, tecla repetida, e o mesmo em reduzido (`--set animacoes=1`).

**Entradas.** `RC`, tabela única `motion-contratos.json` (a criar a partir dos documentos acima: id, evento, curva, duração, marcos, tolerância, comportamento reduzido), boards de quadros em PNG.

**Critério.**

| Medida | Aprovado | Reprovado |
|---|---|---|
| Cobertura | 100% das transições contratadas com as três provas | transição sem prova = BLOQUEADA |
| Duração | dentro de ±1 quadro (16,7 ms) do contrato | fora = P1 |
| Curva | erro máximo de `g` ≤ 0,03 contra a função do contrato em todos os quadros | acima = P1 |
| Posição | ±2 px por quadro (±1 px onde o contrato pede) | acima = P1 |
| Entrega do input | no quadro contratado ±1 (ex.: foco na pílula a alfa ≥ 0,5) | fora = P1 |
| Reversão | parte da pose visível, sem salto (> 2 px ou > 0,05 de alfa entre quadros consecutivos) | salto = P1 |
| Foco durante a saída | o destaque nunca some antes do conteúdo (defeito do OSK no F00) | some = P1 |
| Reduzido | 0 quadros com geometria intermediária; fade de 120 ms ±1 quadro | qualquer quadro intermediário = P1 |
| Token | duração e curva vêm de `NV_MOTION_*`, não de literal | literal = P1 (Frente 2) |

**Máquina.** IBM para 4.1 e 4.2. C9 e TCL para 4.3.
**Quem.** Traço no produto e `motion-mede.py`: Neon, diff revisado por sonnet. Tabela de contratos: sonnet a partir dos documentos, conferida pela sessão de desenho do fluxo. Revisão de tiras: sonnet dá o veredito; Neon só aponta.
**Custo (estimativa).** Ferramenta: 2 dias. Tabela de contratos: 1 dia. Execução: ~3 min por transição com as variações; para ~150 transições, cerca de 8 h de IBM. Revisão: 1 dia.
**Dependências.** Frente 5 para a prova física; D7 e D8.

---

## Frente 5 · Performance

**Objetivo.** Na C9 e nas TVs mais fracas suportadas, a build final não é pior que a de antes do redesign e cabe num orçamento por tela.

**Ponto de partida conhecido.** O ensaio de 02/12 (`verificacao-pos-merge/fps-c9/RELATORIO.md`) mediu queda entre `ed19ed754` e `93b202490` na C9: Login parado 59,9 → 32,5 fps; Home 57,6–58,4 → 19,0–22,6 fps; p99 até 95,7 ms na descida. Hipótese registrada: sobreposição de camadas em tela cheia. Não houve atribuição por PR. Esta frente precisa confirmar que a candidata saiu dessa situação.

**Método.**

| Passo | Mede | Ferramenta | Existe? |
|---|---|---|---|
| 5.1 Build ARM dos dois braços fora do Mac | `.ipk` da base e da `RC` com o mesmo SDK e as mesmas flags; `.apk` release assinado | `tools/arm.sh --ipk --build` na imagem `nuvio-webos-sdk` da IBM; `tools/android.sh --release-only` | sim (a IBM já fez A/B em 06/12) |
| 5.2 Frame-time por tela | p50, p95, p99, pior, quadros > 33,3 ms e > 50 ms, uploads | `fps-cena` + `fps-cena-base` (`src/fpscena.h`), `tests/fps_gate.sh` | cenas só de Home, título e OSD do player |
| 5.3 Custo por tela | uploads, texto, blur e vidro por quadro | flag `perf-tv` na C9, `tools/perf-tv.sh` na TCL, `tools/perf-compara.py` | lista de telas esperadas é a antiga |
| 5.4 Amostra completa por janela | todos os intervalos de quadro de uma janela nomeada (hoje `[perf-tv]` agrega 3 s sem p99 e `[qd]` só mostra > 25 ms) | coletor em memória idêntico nos dois braços, descarga ao sair da rota | **não**; mesmo coletor da Frente 4.1 |
| 5.5 Abertura a frio | do lançamento ao primeiro quadro interativo da Home | carimbo no log do app + relógio do lançador (`ares-launch` / `am start -W`) | a confirmar |
| 5.6 Abertura de tela | da tecla ao primeiro quadro completo da tela de destino | coletor 5.4 com marca de tecla | não |
| 5.7 Memória | RSS no pico e depois de 30 min de roteiro; orçamento de textura | webOS: `/proc/<pid>/status` por SSH; Android: `dumpsys meminfo`; `NUVIO_TEX_LOG` | sem script |
| 5.8 GPU | tempo de GPU por quadro onde a plataforma dá | Android: `dumpsys gfxinfo framestats`, `debug.nuvio.gputempo`; webOS: só indireto (espera no `glClear`) | parcial |
| 5.9 Vídeo tocando | as transições sobre o player com decodificação de hardware ativa | cena `player-osd` e roteiros do F10/F11 | parcial |

Protocolo de cada medição (das lições): mesmo perfil sintético, mesmas artes, mesmo material e nível de GPU, cache frio e quente, três rodadas por braço em ordem A–B–A, TV em uso exclusivo, um teste por vez, hashes dos executáveis conferidos. Nenhuma leitura de framebuffer durante a corrida de desempenho.

**Entradas.** `RC`, SHA da base (D1), roteiro fixo de teclas por tela, perfil sintético, `fps-cena-base` gravado na base.

**Critério (60 Hz).**

| Medida | Aprovado | Reprovado |
|---|---|---|
| Repouso, por tela | p95 ≤ 16,7 ms; 0 quadros > 33,3 ms | acima = P1 |
| Transição e rolagem, por janela | p95 ≤ 16,7 ms; p99 ≤ 33,3 ms; 0 quadros > 50 ms (meta que o dono aprovou para o F10 em 08/12; generalizar depende de D9) | acima = P1 |
| Contra a base | p95 ≤ base × 1,10 + 0,5 ms (regra do `fps_gate`); uploads ≤ base × 1,25 + 2 | pior = P1 |
| Custo por quadro | blur e vidro ≤ orçamento do `DESIGN.md` da tela | estouro = P1 |
| Abertura a frio | ≤ base + 10% | acima = P1 |
| Abertura de tela | ≤ base + 10% **e** ≤ limite absoluto a definir depois da primeira medição | acima = P1 |
| Memória | pico ≤ base + 10%; crescimento ≤ 5% entre o minuto 5 e o minuto 30 do roteiro | acima = P1; queda por falta de memória = P0 |
| TV fraca | o governador estabiliza em ≥ min(refresh,60)−5 fps, e o degrau final é um estado aprovado na Frente 3 | não estabiliza = P1 |
| Cobertura | 100% das telas do orçamento medidas nos dois braços | tela «MISSING» no `perf-compara.py` = BLOQUEADA |

**Máquina.** Build na IBM. Medição na C9 (webOS 4, 2019) e na TCL Android TV. Samsung: ver lacuna L8.
**Quem.** Build e medição: sessões `teste-lg-webos` e `teste-android-tv`, mas com o pacote vindo da IBM (o agente hoje compila no MacBook; isso contraria a regra e já causou o desvio de 02/12). Cenas novas, tags de tela e coletor: Neon, diff revisado por sonnet. Tabelas e conferência de hashes: haiku. Leitura e atribuição: sonnet.
**Custo (estimativa).** Ferramentas: 3 dias. Build dos dois braços: ~1 h na IBM. Rodada completa na C9: ~15 telas × frio/quente × 3 rodadas × 2 braços, cerca de 4 a 5 h de TV exclusiva. TCL: mais 3 h. Reteste depois de correção: 1 a 2 h.
**Dependências.** D1, D9, D10, D11; acesso à C9 pela LAN a partir do MacBook (em 06/12 a rota Tailscale recusava e a autenticação no MacBook falhou); janela exclusiva das TVs.

---

## Frente 6 · Regressão funcional e navegação por controle remoto

**Objetivo.** Nada que funcionava parou. Toda tela é alcançável e abandonável só com D-pad, OK e Back, com um foco visível por vez.

**Método.**

| Passo | Como | Ferramenta | Existe? |
|---|---|---|---|
| 6.1 Suíte portátil | i18n, tokens, testes C | `tools/run-gates.py --layer portable --strict-hex` | sim |
| 6.2 Suíte completa de testes C | `tests/*.sh` no Docker da IBM | `tools/testa-tudo.sh` | sim |
| 6.3 Trava por issue | só os testes das issues que dependem dos arquivos mudados | `bash tools/rastreio/guarda.sh <base>` (`--tudo` na candidata) | sim |
| 6.4 Contratos estáticos | entradas de página pedem o próprio dado, corrida, I/O no quadro | `tools/auditoria/estatica.py` | sim |
| 6.5 Auditoria de release | etapas de `tools/auditoria-release.sh` | idem | sim |
| 6.6 Smoke do app real | abrir, perfil, Home, título, sem apertar Reproduzir | `tools/auditoria/smoke_mac.py` roda no Mac; portar para o `cap.py` na IBM | **porte a criar** |
| 6.7 Varredura de D-pad | em cada estado do mapa: ↑ ↓ ← → OK Back, tecla repetida e pressão longa; registrar tela e foco antes e depois | `tools/auditoria/dpad-varre.py` sobre `cap.py key` (a criar) + porta de diagnóstico que devolve `tela` e `id do foco` | **não**; o `cap.py status` hoje só dá a tela |
| 6.8 Teclas próprias de cada TV | Back do webOS, teclas de cor, ponteiro do Magic Remote, teclas de mídia da Samsung, IME do sistema | roteiro manual curto nas sessões `teste-lg-webos`, `teste-android-tv`, `teste-tizen` | manual |
| 6.9 Pacotes | ABI webOS, `.tpk` em host falso, `.wgt` nos emuladores 5.5–10.0 | `tools/webos-abi-check.sh`, `tools/tpk-testa.sh`, `nv-tizen-emu.ps1` | sim |
| 6.10 Inventário de telas | cada tela/estado do código mapeado a uma `[spec]` ou marcado FALTANDO | `COBERTURA-telas.md` (pedido do dono em 05/12) | a concluir |

**Entradas.** `RC`, `docs/issues/mapa.json`, mapa-mestre, contratos de interação dos fluxos (ex.: `dHvSJ` do F05, «OK marca, ▶ Concluir grava, Voltar sai» do Hub).

**Critério.**

| Medida | Aprovado | Reprovado |
|---|---|---|
| 6.1–6.5 | 0 FAIL novo; falha conhecida só se listada em `falhas-conhecidas.txt` | FAIL novo = P1; queda = P0 |
| Foco | exatamente 1 foco visível em 100% dos estados, salvo o estado «origem selecionada sob modal» do contrato | 0 ou 2 focos = P1 |
| Armadilha | 0 estados sem saída por Back | ≥ 1 = P0 |
| Retorno | Back volta à tela de origem com o foco no elemento de origem em 100% dos casos | foco perdido = P1 |
| Borda | tecla no limite não dá volta nem perde o foco, salvo onde o contrato manda | diverge = P1 |
| Tecla durante animação | comportamento do contrato de motion (fila, descarte ou reversão) | diverge = P1 |
| Inventário | 0 telas do código sem `[spec]` ou sem decisão registrada | tela FALTANDO = PENDENTE do dono |

**Máquina.** IBM e GitHub Actions; TVs físicas e PC Windows (emuladores Tizen) para 6.8 e 6.9.
**Quem.** Ferramentas: Neon, diff revisado por sonnet. Execução: sessões fixas. Leitura dos relatórios e cruzamento de inventário: haiku para a parte mecânica, sonnet para o parecer.
**Custo (estimativa).** Varredura e porta de foco: 2 dias. Porte do smoke: 1 dia. Execução: suíte completa ~1 h; varredura de ~1.040 estados × 6 teclas ≈ 6 a 8 h com dois slots. Roteiros físicos: meio dia por TV.
**Dependências.** P3, P5; Frente 4 para a linha «tecla durante animação».

---

## Frente 7 · Consolidação, gate final e automação por PR

**Objetivo.** Um relatório só, um veredito só, e o mesmo conjunto de provas rodando sozinho a cada PR.

**Relatório único.** Cada frente grava `frente-N.json` em `build/analise-final/<sha>/` com o mesmo esquema: `{frente, sha, base, itens:[{id, specId, fluxo, material, medida, valor, limite, resultado, severidade, evidencia}]}`. O script `tools/auditoria/relatorio-final.py` (a criar) gera `docs/fluxos/RELATORIO-BUILD-FINAL.md` com:
- matriz fluxo × frente (verde, P0/P1, PENDENTE);
- lista de P0 e P1 com evidência e dono;
- lista de pendências com responsável e data (R9);
- md5 de todos os PNGs que o gate viu (R5).

O relatório versionado traz só caminhos e números. PNGs da conta real, logs e dados ficam na IBM, fora do Git.

**Gate final.** Subagente `sonnet` com `/impeccable`, só PNG, em pares «prancha × app» de no máximo 20 por passe, com o checklist de coerência entre fluxos das lições. Entra só o que passou nas Frentes 1 a 6. Só P0 e P1 bloqueiam; P2 e P3 viram lista. Parecer que não chegou conta como «sem parecer». O dono vê apenas a versão que passou, com md5.

**Automação em três degraus.**

| Degrau | Quando | Roda | Onde | Tempo-alvo |
|---|---|---|---|---|
| A | todo PR para `integracao/2.1` | `run-gates.py --layer portable --strict-hex`, `gen-nv-tokens.py --check`, `literais.py`, `mestres.py`, validação de esquema dos `CAPTURE-MAP` e de `motion-contratos.json`, `guarda.sh` | GitHub Actions (`pr-gates.yml`, hoje só a camada portátil sem `--strict-hex`) | ≤ 10 min |
| B | PR que toca `src/` de tela, material ou motion | captura só dos estados afetados (arquivo mudado → telas, pelo `mestres.json` e pelo mapa), triagem de pixel, traço de motion das transições afetadas, `nv-revisor-png` nos pares que mudaram, varredura de D-pad nessas telas | IBM | ≤ 40 min, mais o revisor em segundo plano |
| C | PR que muda composição, blur, shader ou motion; e toda candidata a release | `fps-cena` com gate contra `fps-cena-base`, `perf-tv`, memória | C9 e TCL, pacote da IBM | 1 a 2 h, com TV exclusiva |

O degrau B precisa de um disparador na IBM (D12). O resultado de B e C entra no PR como comentário único atualizado, no formato que o `impl-pencil` já exige: capturas antes × depois, IDs `[spec]` atendidos, gates, veredito e pendências sem prova em TV.

**Critério.**

| Medida | Aprovado | Reprovado |
|---|---|---|
| Relatório | 100% das linhas do mapa com resultado em cada frente aplicável | linha vazia = BLOQUEADA |
| Gate | 0 P0 e 0 P1 | qualquer P0/P1 |
| Pendências | todas com responsável e data; nenhuma decidida sem o dono | pendência órfã = BLOQUEADA |
| Degrau A | obrigatório para merge | FAIL bloqueia |

**Máquina.** GitHub Actions, IBM, TVs.
**Quem.** `relatorio-final.py` e workflow: Neon, diff revisado por sonnet. Agregação e md5: haiku. Gate: subagente sonnet. PRs: central; merge: Devin.
**Custo (estimativa).** Script e esquema: 1 dia. Workflow A: meio dia. Degrau B: 2 dias. Gate final: ~2.100 pares em passes de 20 dá ~105 passes; com 4 subagentes em paralelo, 1 dia.
**Dependências.** Todas as frentes; D12 e D13.

---

## Ordem e paralelismo

| Onda | Em paralelo | Sai com |
|---|---|---|
| 0 | P1–P5, decisões D1–D4 | candidata, referência e base congeladas |
| 1 | Frente 2 inteira; ferramentas das Frentes 1, 4, 5 e 6; build ARM dos dois braços | scripts mergeados por PR; pacotes na IBM |
| 2 | Frentes 1, 3 (parte IBM), 4 (4.1 e 4.2) e 6 na IBM; Frente 5 na C9 | `frente-N.json` |
| 3 | Frente 3 em TV, Frente 4.3, Frente 5 na TCL, roteiros físicos da Frente 6 | provas físicas |
| 4 | Frente 7: relatório, gate final, correções e reteste só do que mudou | veredito |

Limite de carga: no máximo dois jobs pesados na IBM ao mesmo tempo (os dois slots do `cap.py`) e um teste por vez em cada TV.

Total estimado, sem contar correções: 8 a 10 dias de ferramenta (Neon, em PRs pequenos) e 4 a 5 dias de execução e revisão.

---

## Lacunas

| # | Lacuna | Afeta | Proposta |
|---|---|---|---|
| L1 | O `DESIGN.md` atual (lido em 11/12) não tem as seções «Princípio do produto», «Material e foco» nem uma seção de Motion; outros documentos citam essas seções por nome e por linha (`DESIGN.md:287`). Os contratos de motion estão espalhados por fluxo. | Frentes 3 e 4 | A central confere se o texto foi movido ou perdido e restaura antes da análise. |
| L2 | F09 e F12 sem `CAPTURE-MAP`; Hub AIOStreams com mapa vazio. | Frente 1 | Gerar os mapas com a sessão de desenho de cada fluxo. |
| L3 | Material não declarado nos mapas de F00, F01, F02, F04 e F06; F08 só Vidro; F07 pela metade. Falta a pose Sólido, ou a declaração «mesma geometria, material trocado», por tela. | Frentes 1 e 3 | Completar os mapas; onde não há prancha Sólido, decisão D2. |
| L4 | Mapas antigos com `locale: en`; a regra de 08/12 pede capturas em pt. Pranchas de F00–F04 podem estar em inglês. | Frente 1 | Decisão D2b. |
| L5 | Degraus 1–3 da escada de GPU e a qualidade «Desempenho» sem prancha. | Frente 3 | Decisão D5. |
| L6 | Telas sobre vídeo (F11, parte do F10) e Guia/Multiview/DVR (F05) não saem na IBM: stub de vídeo e conta sem IPTV. | Frente 1 | Fixture sintética local e captura em TV. |
| L7 | Ferramentas inexistentes: `mapa-final.py`, `paridade-pixel.py`, `literais.py`, `mestres.py` + `mestres.json`, `NUVIO_MOTION_TRACE` + `motion-mede.py`, `motion-contratos.json`, cenas `fps-cena` e tags `perf-tv` dos fluxos novos, coletor de amostra completa, script de memória, `dpad-varre.py` + porta de foco, porte do smoke para a IBM, `relatorio-final.py`, disparador do degrau B. | todas | Onda 1, um PR por ferramenta. |
| L8 | Nenhuma Samsung física. Os emuladores Tizen são x86 e não medem desempenho; o `.tpk` ARM só roda em host falso. A TV mais fraca documentada (Tizen 5.0, Mali, 1108 MB, 22–29 fps já antes do redesign) fica sem medição. | Frentes 3 e 5 | Decisão D10. |
| L9 | Métricas sem base: abertura a frio, abertura de tela, memória, tempo de GPU no webOS, e frame-time das telas que não existiam antes (Juntos, Hub, Guia novo). | Frente 5 | Medir a base primeiro; para tela nova, vale só o limite absoluto. |
| L10 | Não há como filmar a tela da C9 a 60 Hz sem câmera externa; a captura assíncrona do driver atrasa 80–150 ms. | Frente 4.3 | Traço em memória como prova principal; decisão D8 para vídeo físico. |
| L11 | O agente `teste-lg-webos` compila no MacBook, contra a regra «nada pesado no Mac». | Frente 5 | Receita nova: pacote da IBM, MacBook só instala. Atualizar o agente depois do OK. |
| L12 | Acesso à C9 instável em 06/12 (Tailscale recusando, autenticação no MacBook falhando). | Frentes 3, 4, 5 | Conferir a rota antes de abrir a janela; não contornar política. |
| L13 | `pencil-vars.json` pode estar atrás da lib (o `DESIGN.md` fala em 145 variáveis; o header tem 302 constantes, que incluem derivados). | Frente 2 | Novo dump pela curadoria no md5 congelado. |
| L14 | Lista de mestres da lib e manifesto R3 por tela não existem para todos os fluxos (há só para Dock e Botão-pílula do F06). | Frente 2 | Curadoria e sessões de desenho exportam. |
| L15 | F03 · Entrada ainda não aberto; inventário `COBERTURA-telas.md` não concluído. | Frente 6.10 | Fechar o inventário antes de chamar a build de «final». |
| L16 | Muitos lotes ainda não estavam mergeados no último corte auditado (02/12). | P1 | Este plano só roda inteiro com a candidata fechada; a Frente 2 e as ferramentas podem começar já. |

---

## Decisões do dono

| # | Decisão | Recomendação |
|---|---|---|
| D1 | Qual é a «build de antes do redesign» para comparar desempenho: a última release pública ou `ed19ed754` (base medida em 02/12)? | `ed19ed754`, por já ter números na C9; a release pública como segundo braço só na Home e no Detalhe. |
| D2 | Telas sem prancha Sólido: desenhar a pose ou valer «mesma geometria, material trocado» conferido por token? | Regra por token onde a prancha Vidro existe; prancha nova só onde o Sólido muda a hierarquia. |
| D2b | Pranchas antigas em inglês: recapturar o app em en só para esses fluxos, ou reexportar as pranchas em pt? | Capturar em pt e comparar geometria e material; cópia comparada contra a tabela i18n. |
| D3 | Tolerâncias de pixel da Frente 1 (±2 px, 1/255 no Sólido, 4/255 no Vidro). | Calibrar em 10 pares já aprovados e trazer os números finais para OK. |
| D4 | Marcar `// [mestre:ID]` no código e manter `mestres.json` como regra de PR. | Sim; é o que torna a coesão verificável por máquina. |
| D5 | Degraus intermediários da escada e «Desempenho»: ganham prancha, ou vale só «Vidro cheio» e «Sólido» como estados de referência? | Uma prancha-âncora por degrau visível (fumê sem blur), feita pela sessão de desenho. |
| D6 | O degrau 4 automático deve ser idêntico ao Sólido escolhido pelo usuário? | Sim, pixel a pixel. |
| D7 | Tolerância de motion: ±1 quadro e ±2 px para todos, ou o valor de cada contrato? | Valor do contrato quando existir; ±1 quadro e ±2 px como padrão. |
| D8 | Vídeo físico da C9: aceitar o traço em memória como prova, ou o dono grava com celular a 240 fps as transições-âncora? | Traço como prova; gravação só de ~10 transições-âncora. |
| D9 | Estender a meta de frame-time do F10 (p95 ≤ 16,7 ms, p99 ≤ 33,3 ms, 0 > 50 ms) a todas as telas. | Sim. |
| D10 | TV fraca Samsung: Remote Test Lab, canário com usuários, ou aceitar C9 + TCL como piso medido? | Canário com log de `[fps-cena]` enviado pelo usuário, sem dado pessoal; C9 + TCL bloqueiam, Samsung informa. |
| D11 | Limites de memória e de abertura (base + 10%). | Confirmar depois da primeira medição da base. |
| D12 | Disparador do degrau B na IBM: runner próprio do GitHub ou pedido da central/Devin por PR? | Pedido por PR no começo; runner depois, se a fila pesar. |
| D13 | O degrau C (TV física) bloqueia merge de PR de motion/composição ou só a candidata a release? | Bloqueia os dois, como a revogação de 06/12 já exige prova de frame-time por lote. |
| D14 | Ordem de ataque se o tempo de TV for curto. | C9 primeiro: Home, Login, Detalhe, Guia, Ajustes, Player. |

---

## Resumo

1. Sete frentes independentes: paridade tela a tela, componentes e tokens, materiais, motion, performance, regressão e navegação, consolidação.
2. Referência: PNGs das pranchas com md5 e um mapa-mestre de ~1.040 estados, ~2.100 pares com Vidro e Sólido.
3. Paridade: triagem por pixel na IBM e veredito do Neon em passes de 20 pares; Sólido medido a 1/255 do token, Vidro a 4/255, geometria a ±2 px.
4. Componentes: `gen-nv-tokens.py --check`, varredura de literais na árvore inteira e rastreio `mestre → função C` (a criar).
5. Materiais: matriz Vidro/escada/Sólido em ~30 telas-âncora, com controle na C9 e na TCL.
6. Motion: traço por quadro, tira de quadros contra os boards e cadência física; ±1 quadro, ±2 px, reduzido sem geometria intermediária.
7. Performance: dois braços compilados na IBM, medidos na C9 e na TCL; p95 ≤ 16,7 ms, p99 ≤ 33,3 ms, 0 quadros > 50 ms, e nunca pior que a base + 10%.
8. Regressão: suítes existentes, mais uma varredura de D-pad que exige um foco por tela e Back sempre com saída.
9. Consolidação: `RELATORIO-BUILD-FINAL.md` gerado por script, gate `/impeccable` em sonnet só com PNG, e três degraus de automação por PR.
10. Maior risco conhecido: a queda na C9 medida em 02/12 (Home de ~58 para ~20 fps), ainda sem atribuição.
11. Lacunas principais: `DESIGN.md` sem as seções de material e motion citadas; F09, F12 e Hub sem mapa; Sólido não declarado em seis fluxos; degraus de GPU sem prancha; nenhuma Samsung física.
12. Ferramentas a criar: cerca de 13, em PRs pequenos escritos pelo Neon e revisados por sonnet.
13. Custo estimado: 8 a 10 dias de ferramenta e 4 a 5 dias de execução, sem contar correções.
14. O dono precisa decidir 14 pontos; os que travam o início são a base de comparação (D1), o Sólido sem prancha (D2) e as tolerâncias (D3).
15. Nada foi executado: este arquivo é só o plano.
