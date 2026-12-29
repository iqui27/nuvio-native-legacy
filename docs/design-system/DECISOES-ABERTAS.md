# Decisões de Design Abertas — Alinhamento com o Henrique

> **Objetivo:** resolver rapidamente (por resposta curta nesta thread, ex.: `P0-1: A`, `P0-2: B`) os pontos reais onde **Pencil (`componentes2.lib.pen` + fluxos)**, **Sketch (`nuvio-ios27.sketch`)** e **código atual (`origin/integracao/2.1`)** divergem ou onde as **7 frentes multiplataforma** precisam de direção única antes do M2.
> **Base:** `origin/integracao/2.1` (`2741c9e3f8`) · **Data:** 2026-12-29

---

## P0 — Bloqueantes de Coesão (impactam todas as frentes e o pipeline de tokens)

### P0-1 · Sincronia bidirecional de tokens (`componentes2.lib.pen` 432 vars × `pencil-vars.json` 838 vars)
- **Conflito real:** hoje existem **92 variáveis só no Pencil** (incluindo `$cta-focus-base`, 17 `$light-*`, 16 `$m-txt-*`, 16 `$marca-*`, 5 `$player-bar-*`, `$shadow-*`, `$status-warn*`), **498 variáveis só no C** (`home21-*`, `flow00-*`, `aj-*`, `sense-*`, `av-*`, `p8-*`) que seriam apagadas numa exportação direta do Pencil, **todos os 12 `$ac-*` desatualizados em `pencil-vars.json` / `nv_tokens.h`** (apesar de `componentes2.lib.pen` e `src/ajustes.c` já baterem 100%!), e os 3 tokens rejeitados `peach*` ainda existem nos arquivos brutos.
- **Opções:**
  - **A (Recomendada):** Adotar `TOKENS-CANONICOS.json` como fonte única multiplataforma: (1) atualizar os 12 `$ac-*` + importar os 92 tokens faltantes para `pencil-vars.json`/`nv_tokens.h`, (2) importar os tokens ativos do C (`aj-*`, `motion-aj-*`, `home21-*`, etc.) de volta para `componentes2.lib.pen`, (3) remover `peach*` definitivamente da lib e do JSON, e (4) travar `libMd5` no CI.
  - **B:** Manter `componentes2.lib.pen` apenas com tokens globais (~200–450) e mover tokens específicos de tela (`home21-*`, `flow00-*`, `aj-*`, `p8-*`) para um JSON secundário separado do export da lib (evitando sobrescrita sem inflar o Pencil).
- **Decisão:** `[ ] A` · `[ ] B`

### P0-2 · Modelo Único de Foco em TV (`D02` anel 3 px vs `Claro / Discreto` sem contorno) e Página do Título
- **Conflito real:** convivem 3 modelos: (1) `D02` (23/11) — cartaz `1.06×` + anel `3 px $accent` (hoje em `nv_tokens.h`, `tvos/` M1 e `roku/` M1); (2) `FOCO.md` / `Fluxo 04` / `Fluxo 08` (24–26/12) — **dois estilos globais (`Claro` branco `#FFFFFF→#ECEEF2` e `Discreto`) sem nenhum contorno/anel colorido**, cartaz `1.10×` sem aro, sem sombra em Ajustes (`A2`), removendo `AJ_FOCO_ACENTO`; (3) Página do Título — `docs/motion/README.md` usa **Acetinado (`src/acetinado.h`) na cor do título**, enquanto `docs/padroes/README.md` propõe botão branco com apenas o ícone na cor do título.
- **Opções:**
  - **A (Recomendada):** Consagrar **`Claro` (padrão) / `Discreto` sem contorno colorido** como padrão oficial de todas as TVs (inclusive tvOS M2, VIDAA e Roku FHD), com **Acetinado (`src/acetinado.h`)** mantido apenas nos botões de ação da **Página do Título** (onde a arte do filme manda) e **cartaz `1.08×` (ou `1.10×`) sem aro** + escurecimento suave dos vizinhos. Exceção única para Roku 720p/TVs muito fracas: placa clara ou borda simples sem sombra cara.
  - **B:** Manter `Claro/Discreto` sem contorno em listas/folhas/Ajustes/Dock/Player, mas manter o anel `3 px` (`D02`) apenas em cartazes de fileiras e grades (Home/Biblioteca/tvOS/Roku).
  - **C:** Aplicar `padroes/README.md` integralmente (tudo branco no Claro, inclusive Página do Título, deixando a cor do título só no ícone e no progresso).
- **Decisão:** `[ ] A` · `[ ] B` · `[ ] C`

### P0-3 · Altura Padrão dos Botões em TV (`72/56` vs `60` vs `56/44`)
- **Conflito real:** `src/botoes.h` usa `72 px` / `56 px`; `DESIGN.md` (08/12) fixa `60 px`; `docs/motion/README.md` + `docs/padroes/README.md` (26/12) + `src/detail_troca.inc` padronizam **dois tamanhos únicos**: **Ação `56 px`** e **Fino `44 px`** (com área de clique de `56 px` para Magic Remote).
- **Opções:**
  - **A (Recomendada):** Consolidar **2 alturas oficiais** no app inteiro: **Ação `56 px`** (Hero, Título, ações de folha) e **Fino `44 px`** (abas, chips, filtros, temporadas, ações inline, mantendo hit-box de `56 px` para ponteiro/Magic Remote), migrando gradualmente `src/botoes.h` (72→56).
  - **B:** Manter `60 px` para botão primário (`DESIGN.md` 08/12) e `44 px` para fino/chip.
- **Decisão:** `[ ] A` · `[ ] B`

---

## P1 — Alinhamento Multiplataforma e Consistência Visual (antes do M2)

### P1-1 · Limiar Único de Segurar `OK` (`450 ms` vs `520 ms` vs `700 ms`)
- **Conflito real:** `NV_HOLD_OK_MS` / `D03` / `D23` dizem **`520 ms`**, `docs/motion/README.md` (`D2-08` na Dock) usa **`450 ms`**, mas o runtime C real (`src/layout.h` L234) usa **`NV_HOLD_MS = 700 ms`** porque `500 ms` gerava cliques duplos em controles físicos de TV.
- **Opções:**
  - **A (Recomendada):** Promover **`700 ms`** (ou **`650 ms`**) como limiar único canônico em TV (`NV_HOLD_OK_MS` = `NV_HOLD_MS`), alinhando feedback progressivo da barra a partir de `180 ms` para parecer responsivo sem disparar acidentalmente.
  - **B:** Manter `520 ms` (ou `450 ms` na Dock) e ajustar o debounce de soltura por plataforma.
- **Decisão:** `[ ] A` · `[ ] B`

### P1-2 · Luminância das 3 Superfícies Sólidas no Perfil Leve (`D04` / Roku / VIDAA)
- **Conflito real:** `componentes2.lib.pen` clareou 3 tokens sólidos (`$glass-solid #1F2127`, `$solid-key #2D2F36`, `$solid-seg #272930`) em relação a `nv_tokens.h` (`#15161A`, `#202127`, `#1D1E23`).
- **Opções:**
  - **A (Recomendada):** Adotar os valores mais claros de `componentes2.lib.pen` (`#1F2127` / `#2D2F36` / `#272930`) para melhorar separação sobre fundos pretos `#09060D` em TVs LCD/OLED sem blur (Roku, VIDAA, perfil Leve).
  - **B:** Manter os valores mais escuros atuais de `nv_tokens.h` (`#15161A` / `#202127` / `#1D1E23`) e revertê-los na lib.
- **Decisão:** `[ ] A` · `[ ] B`

### P1-3 · Escopo do Tema Claro (`light-*`, 17 tokens na lib) no Desktop e Mobile
- **Conflito real:** `componentes2.lib.pen` já tem 17 tokens `light-*` (`#F3F2EF`, `#FFFFFFB8`), e no macOS a sidebar AppKit já alterna entre `Aqua` (claro) e `DarkAqua` (escuro), mas o catálogo GL permanece sempre escuro (`#09060D`).
- **Opções:**
  - **A (Recomendada):** Manter o **palco de catálogo/mídia sempre escuro** em todas as plataformas (preservando a Estrela Polar *"galeria escura"*), usando `light-*` apenas no **chrome nativo claro do sistema** (sidebar macOS Aqua) e telas auxiliares do **Companion web/mobile** quando o sistema estiver em modo claro.
  - **B:** Suportar tema claro completo (inclusive catálogo/Ajustes) em macOS, Windows, iOS e Android Mobile no M2+.
- **Decisão:** `[ ] A` · `[ ] B`

### P1-4 · iOS 27 / Duo & Dobrável Android: CTA do Detalhe, Barra e Layout 2 Colunas
- **Conflito real:** nos PNGs de `nuvio-ios27.sketch`, o **iPhone 17** (`ip17-detalhe-topo.png`) usa CTA *Reproduzir* na **cor da arte** (vermelho) e tab bar horizontal inferior, enquanto o **Duo aberto** (`inner-detalhe.png`) usa CTA *Reproduzir* **branco `#F4F5F7`**, barra vertical direita + Ilha no canto superior direito + **Folha de Fontes em 2 colunas (metade direita)** (`inner-detalhe-fontes.png`). No Android dobrável M1 ainda não há 2 colunas para a dobradiça.
- **Opções:**
  - **A (Recomendada):** Adotar o comportamento do Sketch como padrão unificado de **Mobile + Dobráveis (iOS e Android M2)**: (1) botão *Reproduzir* em foco/destaque **Acetinado na cor da arte** no retrato compacto e **branco `#F4F5F7` (ou Acetinado)** no modo aberto/horizontal; (2) **layout 2 colunas** (arte à esquerda, Fontes/Episódios/Ajustes à direita respeitando a dobra) tanto no **iPhone Duo aberto** quanto em **Android dobrável/tablet paisagem**.
  - **B:** Padronizar o CTA *Reproduzir* sempre branco `#F4F5F7` em iPhone, Duo e Android Mobile (mais neutro sobre qualquer arte).
- **Decisão:** `[ ] A` · `[ ] B`

### P1-5 · Alinhamento da Nomenclatura de GPU (`D04` 2 perfis × `gpunivel.h` 5 degraus)
- **Conflito real:** `D04` comunica "2 perfis (Completo / Leve)" enquanto o motor real (`src/gpunivel.h`) tem **5 degraus automáticos (0..4)** + **3 níveis manuais (`Completo`, `Leve`, `Mínimo`)** + resolução `720p` independente.
- **Opções:**
  - **A (Recomendada):** Atualizar o contrato oficial para documentar a **escada de 5 degraus automáticos** como mecanismo interno da opção **Automático**, expondo ao usuário apenas **Automático / Completo / Leve / Mínimo** (e mapeando VIDAA/Roku diretamente para `Leve`/`Sólido` sem prometer blur em tempo real).
  - **B:** Simplificar a UI de Ajustes para apenas 2 opções visíveis (Completo / Leve) mantendo os 5 degraus ocultos no automático.
- **Decisão:** `[ ] A` · `[ ] B`

---

## P2 — Refinamentos de Escala, Motion e Paridade (planejamento M2)

### P2-1 · Margem Horizontal Padrão em TV (`48` vs `80` vs `96` vs `120 px`)
- **Conflito:** `NV_SP_TV_SAFE = 48` (safe area mínima), `NV_MARGEM_X = 80`, `NV_CONTENT_PAD = 120` (Home `MM6l2`), `padroes/README.md` sugere `96 px`.
- **Recomendação:** manter **`48 px`** como **safe area mínima absoluta** (nunca encostar chrome/toast fora dela, `y ≤ 1032`) e definir **`96 px`** (ou manter `120 px` na Home) como **margem editorial padrão** das novas telas TV (`tvOS`, `VIDAA`, `Roku` FHD). Confirmar preferência: `[ ] 96 px` · `[ ] 120 px` · `[ ] 48 px + por tela`.

### P2-2 · Escala Tipográfica: Manter 15 Papéis Mistos ou Compactar (`padroes/README.md`)?
- **Conflito:** `nv_tokens.h` e `componentes2.lib.pen` já convergiram 429/466 nós na escala de **15 papéis** (`52..14 px`), enquanto `padroes/README.md` (26/12) sugere reduzir tamanhos ≤32 px para apenas 4 degraus (`18 / 22 / 26 / 32`), e `nuvio-ios27.sketch` ainda usa `InterDisplay` com tamanhos antigos (`40 / 24 / 19 / 16 / 15`).
- **Recomendação:** **manter a escala de 15 papéis já convergida** em TV (`nv_tokens.h`) + a escala **`m-txt-*` (8 papéis)** em Mobile (`TOKENS-CANONICOS.json`), e atualizar os estilos do Sketch para espelhar `TOKENS-CANONICOS.json` em vez de quebrar 429 nós no Pencil. Confirmar: `[ ] Manter 15+8` · `[ ] Compactar para 4 degraus`.

### P2-3 · Promover `src/motion_nuvio.h` para Tokens Canônicos + Deprecar `NV_MOTION_GLIDE_W`/`FOCUS_K`
- **Conflito:** `src/nv_tokens.h` ainda gera os tokens de motion antigos (`GLIDE_W 11.5`, `FOCUS_K 25`, `EXIT_MS 180`), enquanto `src/motion_nuvio.h` (já na codebase) implementa as 15/16 curvas com amortecimento `z` (`NV_MV_FOCO 22/0.72`, `NV_MV_SAIR 30/1`, cascata `34 ms`), pendentes de medição final na C9 e na TCL.
- **Recomendação:** após validação de frame time (`p95 ≤ 16.7 ms`) na C9 e na TCL, promover `src/motion_nuvio.h` como única tabela de motion (gerada a partir de `TOKENS-CANONICOS.json`) e aposentar as macros antigas de `nv_tokens.h`. Confirmar: `[ ] Sim (após medição C9/TCL)` · `[ ] Manter ambos`.

### P2-4 · 6 Temas Extras de Acento (`Champagne..Índigo`), Ilha no Roku/Desktop e Pessoa (Pílula Branca)
- **Pontos curtos para bater o martelo:**
  1. **6 temas extras em `src/ajustes.c` (`Champagne`, `Sálvia`, `Lavanda`, `Vinho`, `Petróleo`, `Índigo`):** incluir oficialmente em `componentes2.lib.pen` e nas demais plataformas? *(Recomendação: **Sim**, já estão no C e enriquecem a paleta sem custo.)*
  2. **Rosto/Pessoa em foco (`padroes/README.md`):** no Assistir Juntos o nome só acende, na Dock vira pílula branca. Unificar em **pílula branca** em todo o app? *(Recomendação: **Sim**.)*
  3. **Ilha do Relógio no Roku e Desktop:** no Desktop o SO já mostra relógio (manter apenas toasts/avisos discretos, sem cápsula fixa de relógio); no Roku, incluir cápsula simplificada de relógio/aviso no canto superior direito no M2 ou omitir? *(Recomendação: **Omitir relógio fixo no Desktop; incluir cápsula leve de aviso no Roku M2**.)*

---

### Cola rápida para resposta do Henrique
```text
P0-1: A | P0-2: A | P0-3: A
P1-1: A | P1-2: A | P1-3: A | P1-4: A | P1-5: A
P2-1: 96px | P2-2: Manter 15+8 | P2-3: Sim | P2-4: Sim / Sim / Omitir Desktop + Roku M2
```
