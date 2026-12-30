# Padrão Mestre Unificado de Design — Nuvio 2.1 Multiplataforma

> **Versão:** 2.1.2 (**Aprovado e Vinculante** · 12/12 decisões fechadas + `fluxo-detalhes.pen` / **Página corrida** incorporada) · **Data:** 2026-12-30
> **Base de código:** `origin/integracao/2.1` (`379043d6d`, incluindo PR `#1547` *Página corrida* mergeado em `6a24aea13`)
> **Fontes consolidadas:** Biblioteca Pencil `componentes2.lib.pen` (DS `q9Z0u`, v2.28, 432 variáveis, 241 componentes reutilizáveis) + 17 fluxos `.pen` (`Fluxo00..fluxo13`, `fluxo-detalhes`, `hub-aiostreams`, `degraus-gpu`, `polimento-final`) + `nuvio-ios27.sketch` (78 páginas, 292 artboards/símbolos, 333 PNGs) + código real (`src/nv_tokens.h`, `src/gfx.h`, `src/acetinado.h`, `src/corviva.h`, `src/motion_nuvio.h`, `src/gpunivel.h`, `src/layout.h`, `src/ajustes.c`, `src/desktop_mac.m`, `ios/ios.m`, `android/`) + docs das frentes multiplataforma.
> **Tokens estruturados:** [`TOKENS-CANONICOS.json`](TOKENS-CANONICOS.json) · **Mapa de paridade:** [`MAPA-PENCIL-APP.md`](MAPA-PENCIL-APP.md) · **Registro de decisões fechadas:** [`DECISOES-ABERTAS.md`](DECISOES-ABERTAS.md)

---

## 1. Estrela Polar e Princípios Invioláveis

> **Estrela Polar ("The Couch-Side Gallery"):**
> *"Galeria escura para a sala; a arte do usuário é a luz, a interface é vidro, só o foco acende."*

O acabamento do Nuvio 2.1 mira o patamar **Netflix / Apple TV+** com apelo minimalista e identidade única. Todas as plataformas compartilham a **mesma alma visual**, traduzida de forma idiomática para o modelo de entrada, janelas e ergonomia de cada sistema.

### 1.1 Princípio Supremo do Produto (dono, 05/12/2026)
1. **Coesão:** a mesma coisa tem a mesma forma em todo o app. Sidebar, Dock, Ilha, Sense, botões, modais e folhas são sempre os mesmos componentes, nunca cópias aproximadas.
2. **Constância:** a mesma ação gera o mesmo gesto e a mesma curva de movimento em qualquer tela. Tudo o que abre por cima nasce da Ilha (em TV) ou da âncora de origem (em Desktop/Mobile). `Voltar` sempre restaura origem (`D11`).
3. **Sentido:** cada tela mostra de onde veio e para onde leva. Modais aparecem sobre a tela real que os chamou; nada surge solto ou genérico.
4. **História:** quem aprendeu uma tela reconhece a seguinte sem precisar de tutorial.
5. **Regra de desempate:** entre uma tela nova "mais bonita" e "igual ao resto", **vence igual ao resto**. Divergências só entram com decisão registrada do dono.

### 1.2 Regras Nomeadas e Proibições Globais
- **The Rosa-Is-Focus Rule:** `$accent` (`#D93FB5`, padrão) e o acento ativo do perfil marcam exclusivamente **foco, ação primária, toggle ligado e marcador ativo** — nunca decoração solta.
- **The Variable-Only Rule:** zero hex solto em `src/*.c`, `src/*.h` ou nos clientes nativos; toda cor, tipografia, raio e espaçamento sai de [`TOKENS-CANONICOS.json`](TOKENS-CANONICOS.json) / `src/nv_tokens.h`. *(Exceção única documentada em `REVIEW.md`: gradiente oficial do logo da marca Nuvio `#079DFB`, `#1F62FE`, `#584DFD`, `#793CFF`, `#9717FF`, `#65BBFE`, `#4D88FCA2`, `#3B66FC00`.)*
- **The Couch Legibility Rule:** piso absoluto de **14 px** em TV 10-foot (1080p; 10 px em 720p Roku), texto principal entre **20–25 px** em TV e mínimo **15 pt** em metadados/sidebar no Desktop.
- **The Glass-Over-Art Rule:** superfícies translúcidas deixam a arte respirar atrás do vidro; o repouso permanece neutro e calmo, e somente o item focado se ilumina.
- **Zero `peach*`:** tokens de pêssego foram rejeitados permanentemente pelo Henrique e filtrados em `gen-nv-tokens.py`. Nunca reintroduzir em nenhum alvo.
- **Tizen WGT descontinuado:** Samsung suporta **exclusivamente `.tpk` nativo** (`NV_TPK` / `NV_TPK40`). Nunca manter, testar ou especificar fallback WGT.
- **i18n obrigatório:** toda string nova de UI no núcleo C entra via `i18n()` nas tabelas sincronizadas (`python3 -I tools/idiomas.py`).

---

## 2. Paleta, Acento Dinâmico e Cores Semânticas

### 2.1 Superfícies Base e Neutros

| Papel | Token Pencil | Constante C (`src/nv_tokens.h`) | RGBA | Equivalente Sólido (`D04` Leve) |
|---|---|---|---|---|
| Fundo principal | `$bg` | `NV_C_BG` | `#09060DFF` | `#09060DFF` |
| Fundo neutro / preto | `$bg-neutral` | `NV_C_BG_NEUTRAL` | `#080809FF` | `#080809FF` |
| Painel sólido base | `$panel` | `NV_C_PANEL` | `#141415FF` | `#141415FF` |
| Base escura sob vidro / tinta escura | `$glass-bg` | `NV_C_GLASS_BG` | `#0B0C0EFF` | `#0B0C0EFF` |
| Vidro sólido de fallback | `$glass-solid` | `NV_C_GLASS_SOLID` | `#1F2127FF` *(aprovado P1-2; migrar C de `#15161A`)* | `#1F2127FF` |
| Ilha / Dock / Painel | `$glass-island` | `NV_C_GLASS_ISLAND` | `#0E0F12CC` | `#16181DFF` (`$island-solid-fill`) / `#1B1C21FF` (`$solid-info`) |
| Modal / Folha | `$glass-modal` | `NV_C_GLASS_MODAL` | `#0E0F12DB` | `#16181DF2` (`$island-solid-fill-modal`) |
| Caixa info (5%) | `$glass-info` | `NV_C_GLASS_INFO` | `#FFFFFF0D` | `#1B1C21FF` (`NV_C_SOLID_INFO`) |
| Trilho segmentado (6%) | `$glass-seg` | `NV_C_GLASS_SEG` | `#FFFFFF0F` | `#272930FF` (`NV_C_SOLID_SEG`, *aprovado P1-2; migrar de `#1D1E23`*) |
| Tecla OSK / disco (7%) | `$glass-key` | `NV_C_GLASS_KEY` | `#FFFFFF12` | `#2D2F36FF` (`NV_C_SOLID_KEY`, *aprovado P1-2; migrar de `#202127`*) |
| Chip / Botão repouso (8%) | `$glass-chip` | `NV_C_GLASS_CHIP` | `#FFFFFF14` | `#24262CFF` (`NV_C_SOLID_CHIP`) |
| Divisor (8%) | `$glass-divider` | `NV_C_GLASS_DIVIDER` | `#FFFFFF14` | `#FFFFFF14` |
| Fio superior de brilho (10%) | `$glass-highlight` | `NV_C_GLASS_HIGHLIGHT` | `#FFFFFF1A` | omitido em Leve |
| Linha em foco / hover (12%) | `$glass-row-focus` | `NV_C_GLASS_ROW_FOCUS` | `#FFFFFF1F` | `#2B2D34FF` (`NV_C_SOLID_ROW_FOCUS`) |
| Segmento ativo / caminho (14%) | `$glass-seg-on` | `NV_C_GLASS_SEG_ON` | `#FFFFFF24` | `#34363EFF` (`NV_C_SOLID_SEG_ON`) |
| Borda suave 1 px | `$stroke-soft` | `NV_C_STROKE_SOFT` | `#FFFFFF24` | `#FFFFFF24` |
| Texto primário sobre vidro | `$glass-fg` | `NV_C_GLASS_FG` | `#F3F2EFFF` | `#F3F2EFFF` |
| Texto secundário forte (88%) | `$glass-fg-88` | `NV_C_GLASS_FG_88` | `#F3F2EFE0` | `#F3F2EFE0` |
| Texto secundário / apoio (66%) | `$glass-fg-66` | `NV_C_GLASS_FG_66` | `#F3F2EFA8` | `#F3F2EFA8` |
| Metadados (55%) / Auxiliar (45%) | `$glass-fg-55` / `-45` | `NV_C_GLASS_FG_55` / `_45` | `#F3F2EF8C` / `#F3F2EF73` | iguais |
| Desabilitado (38%) / Mínimo (32%) | `$glass-fg-38` / `-32` | `NV_C_GLASS_FG_38` / `_32` | `#F3F2EF61` / `#F3F2EF52` | iguais |
| Texto muted opaco | `$glass-mut` | `NV_C_GLASS_MUT` | `#A3A19CFF` | `#A3A19CFF` |
| Texto primário / secundário geral | `$text-primary` / `$text-secondary` | `NV_C_TEXT_PRIMARY` / `_SECONDARY` | `#FFFFFFFF` / `#D2CBD9FF` | iguais |
| Placa de foco Claro | `$cta-focus-base` → `$aj-foco-claro-2` | *(lib)* / `NV_C_AJ_FOCO_CLARO_2` | `#F4F5F7FF` (`#FFFFFF` → `#ECEEF2`) | tinta `#0B0C0EFF` |

### 2.2 Acento Dinâmico e os 12 + 6 Temas Oficiais

**Regra central:** `$accent` (`#D93FB5FF`) é **exclusivamente o valor padrão/fallback**. Em tempo de execução, toda plataforma lê a preferência ativa (`ajustes_acento` / uniform `uAcento` em `src/gfx.h`, com contraste obrigatório **≥ 4,5:1** para texto/ícone via `ajustes_acento_tinta` e **≥ 3,0:1** para anéis/indicadores).

A auditoria direta de `componentes2.lib.pen` × `src/ajustes.c` (`TEMA_ACENTO[]`, linhas 1627–1652) confirmou que **os 12 temas da conta coincidem 100% hex a hex** entre a biblioteca Pencil e o código C em execução (enquanto `tools/tokens/pencil-vars.json` ainda guarda valores saturados antigos — pendente de ressync em [`DECISOES-ABERTAS.md`](DECISOES-ABERTAS.md)):

| # | Token | Nome | Família (tinta) | Fill (Lib == `ajustes.c`) | Marca (sobre escuro) | HDR | Luz (`Imersiva`) |
|---:|---|---|---|---|---|---|---|
| 0 | `$ac-branco` | Branco | Clara (`#0B0C0E`) | `#F4F2EE` | `#F4F2EE` | `#CCCAC5` | `#4E4D49` |
| 1 | `$ac-carmesim` | Carmesim | Profunda (`#FFFFFF`) | `#D53B45` | `#FEB5B1` | `#D0ABA7` | `#7E2F31` |
| 2 | `$ac-oceano` | Oceano | Profunda (`#FFFFFF`) | `#1276CE` | `#A5CFFE` | `#A4B8CD` | `#154E87` |
| 3 | `$ac-violeta` | Violeta | Profunda (`#FFFFFF`) | `#9B54C8` | `#E0B8FE` | `#C1ACCD` | `#5F3979` |
| 4 | `$ac-esmeralda` | Esmeralda | Profunda (`#FFFFFF`) | `#218649` | `#92E0A7` | `#9AC0A1` | `#015D2D` |
| 5 | `$ac-ambar` | Âmbar | Profunda (`#FFFFFF`) | `#B85A09` | `#FFB88E` | `#D1AD95` | `#783904` |
| 6 | `$ac-rosa` | Rosa | Profunda (`#FFFFFF`) | `#C93C87` | `#FEAFD1` | `#D1A8B7` | `#782F53` |
| 7 | `$ac-dourado` | Dourado | Clara (`#0B0C0E`) | `#F2CD64` | `#F2CD64` | `#CBB780` | `#5F4A06` |
| 8 | `$ac-jade` | Jade | Clara (`#0B0C0E`) | `#83E5BC` | `#83E5BC` | `#93C3AC` | `#065B41` |
| 9 | `$ac-ouro-rose` | Ouro rosé | Clara (`#0B0C0E`) | `#F1BDAB` | `#F1BDAB` | `#CAAFA4` | `#6B4031` |
| 10 | `$ac-azul-artico` | Azul ártico | Clara (`#0B0C0E`) | `#88E0F6` | `#88E0F6` | `#96C1C9` | `#025766` |
| 11 | `$ac-grafite` | Grafite | Clara (`#0B0C0E`) | `#A6ABB2` | `#A6ABB2` | `#A4A6A7` | `#494D54` |

- **6 temas extras promovidos a oficiais (`TEMA_ACENTO[16..21]`, aprovado P2-4 em 2026-12-30):** Champagne `#E6D3B5` (clara), Sálvia `#B2D5B8` (clara), Lavanda `#C7BBF0` (clara), Vinho `#AA5E68` (profunda), Petróleo `#038191` (profunda), Índigo `#6468D9` (profunda) — sincronizar em `componentes2.lib.pen` e demais plataformas.
- **Modos Dinâmicos (`src/corviva.h`):**
  - `Da arte` (`CORVIVA_SIMPLES = 1`): extrai a cor da arte/logo na grade 32×18 em OKLab (croma `0.08–0.24`; amarelos `70–115°` viram claros `L >= 0.86`; demais profundos com contraste `>= 4.6:1`; transição suave de `450 ms` após dwell de `150 ms`; prioridade `Player > Detalhe > Home`).
  - `Gradiente` (`CORVIVA_GRADIENTE = 3`): 3 paradas animadas em `GFX_COR_GRAD` / `GFX_ANEL_GRAD`.
  - `Imersiva` (`CORVIVA_IMERSIVA = 4`, `docs/imersivo-acentos.md`): luz ambiente 4 regiões (`GFX_AMBIENTE`) + vidro tingido em 16% do matiz (`nv_luz_viva`, `L = 0.42`, croma `<= 0.11`) + espalhamento sutil do matiz em barras de progresso, trilho do player, chips em repouso (lavagem 8–12%) e linha de rolagem — preservando contraste branco e nunca pintando sobre arte.
  - `Textura` / `Textura sutil` (`5` / `6`): recorte `3.2:1` da arte/logo na pílula focada, com véu automático em passos de 5% até contraste `>= 4.5:1`.
- **Material Acetinado (`src/acetinado.h`, escolhido em 25/12):** equaliza qualquer cor de destaque em OKLCH — modo profundo `L = 0.52`, `C = min(0.86·C, 0.15)`, degradê vertical `+0.018 / -0.022`, tinta branca; modo claro `L = 0.86` (neutros limitados a `0.74..0.955`), `C = min(0.78·C, 0.095)`, tinta `#15161A`.

### 2.3 Cores Semânticas, Barra do Player, Marcas e Tema Claro
- **Status:** Sucesso `$green` (`#3DDC84`) / `$mint` (`#3DD9A0`), Info/Progresso `$blue` (`#5B9BFF`) / `$sky` (`#5AA9F0`), Alerta `$amber` (`#E8A84B`) / `$gold` (`#F5B93E`) / `$status-warn` (`#FFB52E`), Erro `$status-red` (`#EE4D4D`) / `$v3-erro` (`#FF5A52`), Social `$avatar-violet` (`#7C5CFF`), Telemetria de dispositivo `$pressure-ok` (`#4CC38A`) / `$pressure-warn` (`#E8B84A`) / `$pressure-crit` (`#E5534B`).
- **Barra de progresso do Player (decisão 08/12/2026, app inteiro):** altura **4 px** (não mais 6 px), neutra **cinza/branca sem acento**: progresso `$player-bar-progress-high` (`#FAFAFC`) / `-low` (`#D6D9E0`), buffer `$player-bar-buffer` (`#FFFFFF3D`), capítulos `$player-bar-chapter` (`#00000099`).
- **Marcas (`marca-*`, 16 tokens na lib):** IMDb `#F5C518`, TMDB `#01B4E4`, Trakt `#ED1C24`, Rotten Tomatoes `#FA320A`, Metacritic `#FFCC00`, Letterboxd `#00E054`, Plex `#F7C600`, Jellyfin `#00A4DC`, Emby `#52B54B`, Real-Debrid `#B8D995`, AllDebrid `#FAC333`, TorBox `#04BF8A`, Premiumize `#AA0000`, MDBList `#4284CA`, AIOStreams `#FFFFFF`, Simkl `#FFFFFF`.
- **Tema Claro (`light-*`, 17 tokens na lib — política aprovada P1-3 em 2026-12-30):** `$light-bg` `#F3F2EF`, `$light-glass` `#FFFFFFB8`, `$light-solid` `#FFFFFF`, `$light-fg` `#0B0C0E` (80%/66%/60%), `$light-chip` `#0B0C0E0D`, `$light-divider` `#0B0C0E14`, `$light-ok` `#1E7A4C`, `$light-warn` `#8A5A00`, `$light-crit` `#B42318`. **O palco de mídia/catálogo é sempre escuro em todas as plataformas**; `light-*` aplica-se exclusivamente ao **chrome nativo claro do sistema** (sidebar macOS Aqua) e telas auxiliares do **Companion** em modo claro.

---

## 3. Materiais e Profundidade

### 3.1 Glass-Over-Art e Regra Backdrop-Only (`docs/fosco-nova.md`)
- O vidro fosco no renderer C/GL (`NV_VIDRO_SO_FUNDO = 1`) **jamais borra cartazes ou texto rolando sob ele**. Ele captura exclusivamente a **camada de fundo** (`vidFundo`: arte do hero/detalhe + rampas + luz + véus) apenas nos quadros em que o fundo muda — resultando em **0 capturas por quadro** durante rolagem e navegação de foco.
- Painéis da família Ilha (`NV_MAT_CHROME`, `NV_MAT_ILHA`, `NV_MAT_MODAL`, `NV_MAT_PAINEL`) **não recebem contorno/aro desenhado** (`vidro_borda = 0u`). A separação contra fundos escuros vem de sombra curta (`y6, blur 18`) e da luz de canto sutil de 1 px nos cantos da cápsula (`u_rim`: `0.15` em Vidro, `0.19` em Sólido).
- `src/nv_tokens.h` expõe 6 especificações estáticas em `nv_material_spec(NvMaterialId)`:

| Material (`NvMaterialId`) | Vidro | Densidade | Blur | Borda Vidro | Sólido (`D04` Leve) | Borda Sólido |
|---|---|---:|---:|---|---|---|
| `NV_MAT_CHROME` | `$glass-island` `#0E0F12CC` | 0.80 | 32 px | nenhuma | `$solid-info` `#1B1C21FF` | nenhuma |
| `NV_MAT_ILHA` | `$glass-island` `#0E0F12CC` | 0.80 | 32 px | nenhuma | `$island-solid-fill` `#16181DFF` | nenhuma |
| `NV_MAT_MODAL` | `$glass-modal` `#0E0F12DB` | 0.86 | 40 px | nenhuma | `$island-solid-fill-modal` `#16181DF2` | nenhuma |
| `NV_MAT_PAINEL` | `$glass-island` `#0E0F12CC` | 0.80 | 40 px | nenhuma | `$solid-info` `#1B1C21FF` | nenhuma |
| `NV_MAT_CHIP` | `$glass-chip` `#FFFFFF14` | 0.08 | 32 px | `$stroke-soft` | `$solid-chip` `#24262CFF` | `$stroke-soft` |
| `NV_MAT_BOTAO` | `$glass-chip` `#FFFFFF14` | 0.08 | 32 px | `$stroke-soft` | `$solid-chip` `#24262CFF` | `$stroke-soft` |

### 3.2 Perfis GPU (`D04`) e Escada Adaptativa Real (`src/gpunivel.h`)
A preferência **Sólido** do usuário vale no app inteiro sem exceção de tela (inclusive Login e Teclado, preservando 100% da geometria). Em hardware limitado, o modelo conceitual de **2 perfis (`D04`: Completo vs Leve)** opera na prática sobre a escada automática de **5 degraus** de `src/gpunivel.h`:
- **Degrau 0 (Completo):** vidro completo, 2 passadas Kawase, orçamento cheio.
- **Degrau 1:** 1 passada Kawase (ainda fosco).
- **Degrau 2:** fosco desligado (`foscoVetado` persistido por `GPUN_VETO_ARRANQUES = 20` arranques se ganho ≥ 10% e ≥ 3 FPS).
- **Degrau 3 (Leve):** dither Bayer barato, sem realces decorativos; movimento continua.
- **Degrau 4 (Sólido completo):** vidro desligado, fallback 1:1 para `$solid-*`.
- **Resolução `720p` e `Mínimo`** são escolhas manuais independentes (nunca acionadas automaticamente).

### 3.3 Material Seda do Nuvio Sense (decisão 26/12/2026)
- Somente a aba **Sense** recebe cor (as demais abas da Dock permanecem na casca neutra).
- Material **Seda** (`shaders/painel-sense-material-v1.glsl`, modo 0; em C `gfx_sense_pano_assado`, assado em textura pequena para custo zero em repouso), usando a paleta fixa do Sense (azul/turquesa/violeta/rosa independente do acento do perfil; marca/onda `#A4BBFF`; tinta sobre azul `#101934`).
- **Comportamento:** nasce no ícone do Sense (`w 5.2`) e recolhe de volta para ele (`w 8.5`); `vel = 0` em repouso (luz para!) e `vel = 1.1` apenas em *Ouvindo / Pensando / Buscando / Criando*; no painel grande, a dobra ocupa apenas os `760 px` direitos com `fio = 0`; sobre vidro `fundo = 0.62`. Em movimento reduzido: `still = 1` e fade apenas de opacidade.
- **Campo do Sense em foco:** nunca fica branco — acende por dentro no gradiente azul `$sense-campo-1..4` (`#2B5CB8 → #244491 → #1D2C62 → #1B2350`), texto branco e microfone em disco branco, **sem contorno**.

---

## 4. Tipografia (`Inter` / `$font-ui`)

Família única **Inter** (`NV_FONT_UI = "Inter"`; pranchas Sketch usam `InterDisplay-*`). Hierarquia construída por tamanho, peso e opacidade — nunca por mistura de fontes.

| Papel | Token Pencil | C (`src/nv_tokens.h`) | TV 1080p (px / peso) | Desktop (`pt`, 1280×800) | Mobile (`m-txt-*` / `pt` / `sp`) | Uso |
|---|---|---|---:|---:|---:|---|
| Metric | `$txt-metric-*` | `NV_TXT_METRIC_*` | 88 / 700 | 56 | 56 / 700 | Número grande de métrica do mês |
| Hero | `$txt-hero-*` | `NV_TXT_HERO_*` | 52 / 700 | 32–36 | 34 / 700 (`28–34`) | Título principal no Hero / estado vazio |
| Stat | `$txt-stat-*` | `NV_TXT_STAT_*` | 44 / 800 | 30 | 26–28 | Estatística de painel |
| Display | `$txt-display-*` | `NV_TXT_DISPLAY_*` | 40 / 700 | 26–28 | 28 / 700 (`24–28`) | Título de página / modal / ilha expandida |
| Title | `$txt-title-*` | `NV_TXT_TITLE_*` | 28 / 700 | 20–22 | 22 / 700 (`20–22`) | Cabeçalho de seção grande / modal |
| Num | `$txt-num-*` | `NV_TXT_NUM_*` | 26 / 600 | 18 | 17 | Relógio, tempo, episódio, OSD |
| Row | `$txt-row-*` | `NV_TXT_ROW_*` (`focus` 600) | 25 / 500 | 15–16 | 16 | Linha de lista, sidebar, ajustes |
| Section | `$txt-section-*` | `NV_TXT_SECTION_*` | 24 / 700 | 16–18 | 17–18 | Cabeçalho de fileira / grupo |
| Label | `$txt-label-*` | `NV_TXT_LABEL_*` | 22 / 600 | 15 | 15 | Botão, aba, chip |
| Body L / Strong | `$txt-body-l-*` | `NV_TXT_BODY_L_*` | 22 / 500 (`600` strong, `700` sel.) | 15 | 17 / 500 (`15–17`) | Valor de linha, título de card |
| Body | `$txt-body-*` | `NV_TXT_BODY_*` | 21 / 400 | 14–15 | 16 / 400 (`15–16`) | Sinopse, descrições |
| Label S | `$txt-label-s-*` | `NV_TXT_LABEL_S_*` | 18 / 700 | 13 | 13 | Kicker forte, aba pequena, tecla |
| Caption / Strong | `$txt-caption-*` | `NV_TXT_CAPTION_*` | 16 / 500 (`600` strong) | 12–13 *(meta ≥15)* | 13 / 500 (`12–13`) | Metadados, canal, código |
| Minimum | `$txt-min-*` | `NV_TXT_MIN_*` | 14 / 700 | 11–12 | 11 / 700 | Piso absoluto TV 10-foot (selos, badges) |

*Fora da escala de UI por propósito:* sinopse/legenda configurável pelo usuário (`TXT_SINOPSE_*`, `TXT_LEG_*`), monospace de log (`TXT_MONO*`), arte tipográfica (`64–104 px`) e miniaturas de preview em escala 1/3 (`PT Preview Panel`).

---

## 5. Raios, Espaçamento e Geometria

- **Escala rígida de raios (@1080p):** `NV_R_BADGE` **8** · `NV_R_COMPACT` **12** · `NV_R_CARD` **16** · `NV_R_TILE` **20** *(Rail Poster 22)* · `NV_R_CONTAINER` **24** · `NV_R_PANEL` **28** · `NV_R_ISLAND_MODAL` **30** · `NV_R_PANEL_LG` **32** · `NV_R_ISLAND` **36** · `NV_R_PILL` **999** (metade exata da altura).
- **Ritmo de espaçamento (@1080p):** `NV_SP_ICON_LABEL` **4** · `NV_SP_IN_BADGE` **8** · `NV_SP_BUTTONS` **12** · `NV_SP_ITEMS` **16** · `NV_SP_BLOCKS` **24** · `NV_SP_COLUMNS` **40** · `NV_SP_TV_SAFE` **48**.
- **Margens seguras e editoriais de TV (aprovado P2-1 em 2026-12-30):** **`48 px`** é a **safe area mínima absoluta** (`NV_SP_TV_SAFE` em 1080p; `96 px` em 4K 2×; nenhum chrome/toast fora de `y ≤ 1032`); **`96 px`** é a **margem editorial padrão** para novas telas TV (`tvOS`, `VIDAA`, `Roku` FHD), preservando `NV_CONTENT_PAD = 120 px` onde a Home já o utiliza (`MM6l2`).

---

## 6. Foco, Estados e Interação

### 6.1 Gramática Unificada de Foco (Oficial — aprovado P0-2 / P0-3 / P2-4 em 2026-12-30)
O Nuvio 2.1 oficializa o sistema **Claro / Discreto sem contorno colorido** em **todas as TVs** (incluindo tvOS M2, VIDAA e Roku FHD), onde **um único item acende por tela**:
1. **Branco é onde você está (Estilo `Claro`, padrão de fábrica):** superfície `#FFFFFF → #ECEEF2` (`$cta-focus-base` `#F4F5F7`), texto/ícone `#0B0C0E` (secundário a 72%), **sem contorno colorido**. Sombra curta `0 12 30 #0000006B` (suprimida nos Ajustes por decisão `A2`). Em Roku 720p/TVs muito fracas, admite-se placa clara ou borda simples sem sombra cara.
2. **Estilo `Discreto` (opção em Ajustes › Aparência › Cores e vidro):** item mantém a superfície de repouso e cresce até `6%` (máx. `16 px` por lado), enquanto vizinhos recuam para `70%` (linhas) ou `52%` (cartões). Em folhas e teclas, usa vidro branco a 17%. `AJ_FOCO_ACENTO` foi removido nesse modelo.
3. **Cinza é de onde você veio (caminho/aberto):** `$glass-seg-on` (`#FFFFFF24`) / `$solid-seg-on` (`#34363E`).
4. **Sinal de certo (`✓`) marca seleção/escolha** (pode coexistir com o foco).
5. **Página do Título:** botões de ação usam o material **Acetinado OKLCH** (`src/acetinado.h`) na cor do título/perfil (onde a arte do filme comanda). Dentro da Ilha, foco é sempre branco.
6. **Cartazes, fotos e rostos:** nunca são pintados por dentro — cartazes crescem **`1.08–1.10×` sem aro** com atenuação suave dos vizinhos (`#080B1466`) e afastamento de `5–8 px`; **rostos/pessoas em foco** crescem `1.15–1.16×` com o nome unificado em **pílula branca** em todo o app (`P2-4`). *(tvOS e Roku migram do anel `D02` do M1 para este padrão no M2.)*
7. **Duas alturas oficiais de botão em TV (`P0-3`):** **Ação `56 px`** (Hero, Título, ações de folha) e **Fino `44 px`** (abas, chips, filtros, temporadas — mantendo **hit-box mínimo de `56 px`** para Magic Remote/ponteiro).
8. **Desktop (mouse/trackpad):** hover destaca com escala `1.025×` sem contorno (cards) ou `$glass-row-focus` (linhas) sem mover rolagem; teclado/gamepad mostra foco distinto e rola suavemente.

### 6.2 Controle Remoto, Atalhos e `Voltar`
- **Regra D03:** `M`/segurar `OK` abre menu contextual (`g4E0T`), `C`/Amarela abre Central na ilha (`980 px`, grade `4×2`), `K`/Azul abre filtros, Verde abre Nuvio Sense. **Toda ação de atalho deve permanecer 100% alcançável apenas por D-pad + `OK` + `Voltar`.**
- **Segurar `OK` (aprovado P1-1 em 2026-12-30):** limiar canônico único de **`700 ms`** (`NV_HOLD_OK_MS == NV_HOLD_MS`) com feedback visual progressivo iniciando em **`180 ms`** para resposta imediata sem cliques duplos acidentais.
- **Retorno e saída:** `Voltar` do Título sempre retorna ao item de origem (`D11`); duplo `Voltar` na Home limpa mostra cápsula *"Voltar de novo para sair"* por 3 s (`D08`); `OK` em *Continuar assistindo* retoma direto, em catálogo abre Título (`D17`); no Guia TV `OK` abre o Player ao vivo direto (`D54`).

---

## 7. Motion e Acessibilidade (`src/motion_nuvio.h`)

### 7.1 As Cinco Regras do Movimento Nuvio
1. **O objeto se move, o destaque não viaja** — o foco ergue o próprio item (sem placa viajando entre controles).
2. **Sair é duas vezes mais rápido que chegar** — entrada em cascata (`34 ms` entre itens, máx. 8); saída conjunta e imediata (`w = 30`).
3. **Tudo parte de onde está** — molas contínuas (`nv_mola_vai` preserva posição e velocidade). A entrada do controle **nunca** é bloqueada (salvo `130 ms` do afundar no OK; no teclado a letra entra instantaneamente).
4. **Cada coisa nasce da sua origem** — folhas, avisos e barras crescem da Ilha e voltam para ela, com recorte pela forma.
5. **Repique só onde há contato** — foco (`z = 0.72`), toque (`z = 0.50`) e confirmação (`z = 0.55`) têm leve repique; texto, folha e página são criticamente amortecidos (`z = 1.0`).

### 7.2 Tabela dos 15/16 Padrões (`src/motion_nuvio.h`)

| Padrão | Curva C | `w` (rad/s) | `z` | Metade | Assenta (1%) | Parâmetros |
|---|---|---:|---:|---:|---:|---|
| Chegar em cascata | `NV_MV_CHEGAR` | 15.0 | 1.00 | 112 ms | 442 ms | `dy 16→0`, `esc 0.965→1`, `blur 9→0`, `alfa 0→1`; 34 ms/item (máx. 8) |
| Sair junto | `NV_MV_SAIR` | 30.0 | 1.00 | 56 ms | 221 ms | `dy 0→-8`, `alfa 1→0`, sem atraso |
| Subir com o foco | `NV_MV_FOCO` | 22.0 | 0.72 | 66 ms | 300 ms | botão 1.06, círculo 1.10, rosto 1.15, emoji 1.30; sobe 2.5 px (3 px C); chega 9 px do lado da seta |
| Perder o foco | `NV_MV_DESFOCO` | 22.0 | 1.00 | 77 ms | 301 ms | volta a 1.0 sem repique |
| Afundar no toque | `NV_MV_TOQUE` | 26.0 | 0.50 | 50 ms | 337 ms | parte de `0.93`; ação dispara aos `130 ms` |
| Vizinhos abrem espaço | `NV_MV_VIZINHO` | 20.0 | 0.90 | 80 ms | 260 ms | afastam `5–8 px` em fileira, `3 px` entre linhas |
| Resistir no limite | `NV_MV_LIMITE` | 20.0 | 0.86 | 78 ms | 229 ms | impulso `190 px/s`, desloca ~3.8 px |
| Trocar o texto | `NV_MV_TEXTO` | 18.0 | 1.00 | 94 ms | 368 ms | novo sobe 12 px; velho sai com `w 26` |
| Crescer a Ilha | `NV_MV_ILHA_L` / `_A` | 16.0 | 0.84 / 0.86 | 97 ms | 286 ms | raio = metade da altura (máx. 36 px) |
| Recuar a página | `NV_MV_RECUO` | 13.0 | 1.00 | 130 ms | 510 ms | `esc 0.965`, `alfa 0.5`, `blur 5` |
| Puxar o foco (filme) | `NV_MV_LENTE` | 3.6 | 1.00 | 467 ms | 1843 ms | `blur 34→20→9→3→0`, véu `46%→0` (1× por sessão) |
| Voar até o lugar | `NV_MV_VOO` | 10.0 | 0.90 | 159 ms | 512 ms | `x` e `y` em molas independentes |
| Confirmar (selo) | `NV_MV_SELO` | 18.0 | 0.55 | 74 ms | 478 ms | selo `0→1`, onda `1→1.55` uma vez |
| Abrir o rótulo | *(barra curta)* | 18.0 | 0.90 | 89 ms | 284 ms | rótulo aparece após 45% da largura |
| Chegar palavra por palavra | `anim_suave` | — | — | — | — | 60 ms/palavra, 340 ms cada, `dy 9` |
| Dar um gesto / Percorrer tempo | `seno·e^(-2.2t)` / misto | — | — | — | — | reação 1.2 s; linha de episódio 2.9 s |

- **Movimento reduzido:** posição, escala e blur saltam direto ao destino no 1º quadro; **apenas opacidade** transita em `NV_MOTION_FADE_REDUCED_MS = 120 ms`; foco permanece visível por contraste/superfície sem crescer; brilho (`900 ms`), onda, shimmer, Seda animada e emojis ficam desligados.
- **Orçamento na TV:** meta `p95 ≤ 16.7 ms`, `p99 ≤ 33.3 ms`, teto absoluto `50 ms` (C9 e TCL). Desfoque de item é o primeiro corte automático; desfoque de imagem usa 3 texturas pré-desfocadas `480×270`.

---

## 8. Catálogo Canônico de Componentes (Pencil ↔ C ↔ Plataformas)

| Família | Componente Pencil (ID) | Medidas TV (1080p) | Código C Real (`src/`) | Adaptação Multiplataforma |
|---|---|---|---|---|
| **Botão Ação / Vidro** | `Action Button` (`UNmlY`), `Glass Button` (`p6Ua7`), `Watch Button` (`yFhnG`), `U2RMx` | `h 56` (26/12) ou `60` (08/12), pílula (`999`), pad `22/26` ou `0 32`, texto `22/600–700` | `src/botoes.h` (`botao_pilula`, `BOTAO_H_PRIMARIO 72`), `src/detail_troca.inc` (`bt()`), `src/acetinado.h` | **iOS/macOS:** pill branco `#F4F5F7` ou cor da arte no Detalhe; AppKit `NSButton` em painéis nativos. **Android:** alvo `≥48 dp`. **tvOS/Roku:** pill `56–60` com foco claro/anel. |
| **Botão Fino / Chip** | `Glass Chip` (`KMFGx`), `Chip` (`xeDUQ`), `Filter Chip` (`VDhxg`) | `h 44` (fino 26/12; hit target 56 Magic Remote) ou `56` (`KMFGx`), raio `28`/pílula | `NV_MAT_CHIP`, `plFino`, `chipTextos` | **Desktop/Mobile:** altura `32–40 pt/dp`, padding horizontal `14–16`. **Roku:** retângulo sólido `#24262C` com raio 20–28. |
| **Botão Circular / Disco** | `Glass Action Button` (`W3He24`), `Glass Disc Button` (`O1e412`), `Icon Button` (`sXLGs`) | `56×56`, `60×60` ou `64×64`, foco `1.10×` | `botao_disco()`, `plBotao`, `GFX_OLHO`, `GFX_FONTES` | **iOS Duo:** pílula vertical agrupando `+`, `✓`, compartilhar. **macOS:** `NSBezelStyleCircular` + SF Symbols. |
| **Toggle / Interruptor** | `Toggle` (`a0u0P` acento) e `rTBUI` (neutro F08/F09/Hub) | `60×34`, raio `18`, pad `4`, knob `26` | `src/ajustes.c`, `src/aiostreamsui.c`; `NSSwitch` em `desktop_mac.m` | **macOS:** `NSSwitch` nativo. **iOS:** `UISwitch`. **Android/Compose:** Switch com trilha neutra/acento. **TV Hub/F08:** neutro (`rTBUI`). |
| **Segmentado** | `Glass Segmented` (`xhkaV`) / `Glass Segment` (`u1GhE`) | `h 56–64`, trilho `$glass-seg`, ativo `$glass-seg-on` | `src/ajustes.c`, `src/biblioteca.c` | **iOS/macOS:** `UISegmentedControl` / `NSSegmentedControl` ou pill GL. **Roku:** faixa de botões planos sólidos. |
| **Pôster de Fileira** | `Rail Poster` (`W8WPww` / `Fwsz8`), `Poster Card` (`LVHbV`) | `212×322` (r 22) ou `184` (r 20); foco `1.06–1.10×` | `src/home.c`, `src/fileiras.c`, `GFX_CARD` | **Desktop:** hover `1.025×` sem aro + popover clique direito. **Mobile:** toque direto + swipe horizontal. **Roku:** `RowList` com `Poster` 2:3. |
| **Card de Episódio** | `Orbit Episode Card` (`n3MxIM`), linha `Cinema B` | `420×264`, raio `16`, pad `18×22`, `GFX_VEU_CARD` | `src/detail.c`, `src/episodios.c`, `src/cinemablista.inc` | **iOS/Android:** card 16:9 com barra de progresso na base (como `ip17-home.png`). **Desktop:** lista ou grade fluida. |
| **Ilha · Cápsula Relógio** | `Island Capsule` (`l7Y61` / `sJWmY`), `RPskZ` (`w9PvI`) | `155×64` (só hora), pílula, `NV_MAT_ILHA`, sombra `y6 b18`, `u_rim 0.15/0.19` | `src/ilha.c`, `src/ilhacart.c` (`ilha_avisar`, `ilha_atividade`) | **iOS Duo:** cápsula Liquid Glass no canto superior direito (`H 9:41`). **iPhone 17:** substitui pela Dynamic Island / barra de status. **Desktop:** opcional/suprimida (relógio do SO). **Roku:** opcional leve no canto superior direito. |
| **Ilha · Folha / Modal** | `Glass Island` (`Q8Fl5S`), `Glass Panel` (`zIC2k`), `Glass Modal` (`bz7Ot`), `rngsC`, `W1WJJ` | `w 560 / 640 / 760`, raio `32–36`, pad `28–44`, `NV_MAT_MODAL` | `src/folhatv.h`, `src/ilha.c`, `plCasca` | **iOS Duo aberto:** painel na metade direita (`inner-detalhe-fontes.png`). **iPhone/Android retrato:** bottom sheet nativo ou modal full-width. **Desktop:** popover/sheet ancorado. |
| **Menu Contextual** | `Context Menu` (`EtWis`, `g4E0T`, `RNN9V`), `Wzv2l` (`…` Cinema B) | `w 560` (global) / **`400` no `"…"` Cinema B (Vitrine + Corrida, foco branco, `"Puxar o fio"`, `"Ler sinopse"` condicional)**, raio `32`, fundo `#141518F5`, blur 40 | `src/ctxmenu.c`, `src/detmais.c`, `src/corrida.inc` | **Desktop:** popover vidro ancorado ao cursor (clique direito / `…` hover). **Mobile:** action sheet / menu nativo. **TV:** segurar `OK` ou `M`. |
| **Página do Título — Página Corrida (`fluxo-detalhes.pen`)** | `Página corrida` (`fluxo-detalhes.pen`, 29/12/2026 — substitui Órbita) | Margem **`96 px`** (`CR_X 96`, `CR_LARG 1728`), logo topo até `280×72` (`11.000 px²`, `x 96`, `cy 63`), **8 telas Filme / 9 telas Série** agrupando 2–3 partes (`↑↓` percorrem zonas internas antes de trocar tela); **Progresso** com anel `168×168` (`9 px` em `uAcento`) + fita de capítulos/7 cenas; **Avaliações** alternável `Lista \| Régua` na cor do filme + louros (`louro_{e,d}.png`) + até 3 notas no Hero; **Sobre** com fotos da equipe (`equipe.c`); **Música + Resenhas** com vinil saindo da capa e estrelas; **Quando falta algo** (`corrida_falta.inc`) expande o bloco presente | `docs/pagina-corrida.md`, `src/corrida.inc`, `src/corrida_aval.inc`, `src/corrida_falta.inc`, `src/corrida_telas.inc`, `src/capitulos_titulo.{c,h}`, `src/movfoco.h` (reflexo segue canto da peça no app todo) | **TVs base + tvOS/VIDAA/Roku:** os 2 estilos oficiais de Detalhe agora são **Vitrine (Cinema B)** e **Página corrida** (Órbita descontinuada). **iOS Duo / Android dobrável M2:** traduzir o agrupamento editorial e Fontes/Episódios para layout 2 colunas (`P1-4`). **Desktop:** rolagem contínua preservando a mesma ordem de seções e notas. |
| **Sidebar / Navegação** | `Sidebar Rail` (`MFmwI` `105×688`), `Sidebar Expanded` (`d4j9G` `384×688`), `Sidebar Nav Item` (`T5CZlp`/`xRvkM` `352×74`) | Rail fixa + expandida (`D67` padrão) ou `Nav na ilha` | `src/menu.c`, `src/desktop_mac.m`, `ios/ios.m` | **macOS:** sidebar AppKit (`NSGlassEffectView`, 35 pt/linha, `⌘B`). **Windows:** sidebar GL + DWM Mica (`Ctrl+B`). **iOS:** `UITabBarController` Liquid Glass (inferior no iPhone 17; vertical recolhível no Duo). **Android Mobile:** barra inferior (retrato) / lateral esquerda (paisagem). **tvOS/VIDAA/Roku:** sidebar 10-foot. |
| **Dock & Sense** | `Dock Panel` (`m75hz` `760×1000`), `Dock Tab Bar` (`E2mCq`), `NEYGp` (Sense Seda) | `760×938–1000`, raio `38`, pad `32`, Seda só na aba Sense | `src/salvospainel.c`, `src/dockpapel.h`, `src/farol*.c`, `gfx_sense_pano_assado` | **TV:** painel lateral direito com 6 abas + Sense Seda. **Mobile/Desktop:** tela/sheet dedicada com teclado nativo + microfone do SO. |
| **Busca & OSK** | `Search Pill Glass` (`IQmUs`), `OSK Key` (`mE4hf`/`S0s54R` `82×82` r20), `KHguV` (`72×72`) | Campo `504–760 × 84–88`; teclado só em TV | `src/busca.c`, `src/teclado.c`, `src/tecladocel.c` | **Desktop:** zero OSK/QR; `NSSearchField` (Mac) ou campo GL + `SDL_TEXTINPUT` (Win), `⌘F`/`Ctrl+F`. **iOS/Android Mobile:** teclado nativo do SO (`Voltar` fecha teclado primeiro). **Roku:** `KeyboardDialog` nativo. |
| **Ajustes (Colunas)** | `Glass Settings Row` (`KRBR0`), `Glass Inspector Island` (`UFEJa`), `ZXWmL` | Coluna `640×880`, Inspetor `736×880`, raio `36`; escolha abre na própria linha (`E2`); sem contorno (`A1`), sem sombra (`A2`) | `src/ajustes.c`, `src/ajustes_r2.inc`, `src/ajustes_desktop.inc` | **Desktop:** filtra opções de TV (`ajustes_desktop.inc`), densidade `0.78` (~13 pt). **Mobile:** lista agrupada em coluna única. **TV:** 2 colunas + inspetor com antes/depois. |
| **Player (Barra + Folhas)** | `qYT2N` (`1728×24`), `Folhas do player` (`fluxo11.pen`) | Barra 4 px cinza/branca; controles com gesto único; folha orientada ao problema | `src/player.c`, `src/folhaplr.c`, `src/faixas.c`, `src/legendasui_tv.inc` | **Desktop:** controles por mouse/teclado + libmpv. **Android/iOS:** controles de toque + Media3/AVPlayer. **VIDAA:** HTML5 `<video>`. **Roku:** `Video` SceneGraph nativo. |
| **Toast & Feedback** | `Undo Toast` (`zCJtd`), `Sync Pill` (`sC9zq`) | Pílula (`999`), base `y 1032` (dentro de `48 px` TV safe), 5 s desfazer | `src/ilha.c`, `src/avisos.c` | **Todas as plataformas:** pílula discreta acima da barra de gestos/safe area com ação Desfazer quando aplicável. |

---

## 9. Regras Idiomáticas por Plataforma (7 Frentes + 3 TVs Base)

### 9.1 As 3 TVs Base (Núcleo C/GL 10-foot — `1920×1080`)
1. **LG webOS:** GLES + vidro backdrop-only (`vidFundo`) + escada `gpunivel.h`. Magic Remote exige área clicável `≥ 56 px` (mesmo em botões finos de 44 px). Atalhos webOS (`NV_SCANCODE_BACK 482`, `GREEN 487`, `YELLOW 488`, `BLUE 489`, `CH± 480/481`) sempre espelhados no D-pad.
2. **Samsung TPK (`NV_TPK` / `NV_TPK40`):** exclusivamente `.tpk` nativo (**Tizen WGT está permanentemente descontinuado**). Mesma linguagem visual webOS; atenção especial a Mali-TDVX (Tizen 5.0) onde `gpunivel.h` gerencia os 5 degraus automaticamente e `glInvalidateFramebuffer`/`glDiscardFramebufferEXT` reduz custo de tile. Sem Tailscale (`libnuviotail.so`).
3. **Android TV (`NuvioActivity`, `interfaceModoLocal = 0`):** `LANDSCAPE` travado, Media3 sob a superfície SDL, D-pad 10-foot completo. **Regra crítica:** qualquer ajuste de Android Mobile **nunca** pode regredir o caminho TV em `NuvioActivity`.

### 9.2 As 7 Frentes Multiplataforma

| Frente | Material & Janela | Navegação & Ergonomia | Foco, Entrada & Movimento | Escala, Safe Area & Isolamento |
|---|---|---|---|---|
| **1. Windows Desktop** (`_WIN32`, `NV_DESKTOP_UI`) | Moldura nativa Win32 (fechar/minimizar/maximizar/snap), dark mode + `DWMSBT_MAINWINDOW` (Mica Win11); fallback GL vidro / `NV_C_SOLID_INFO` no Win10 | Sidebar esquerda persistente (`336 u`, `Ctrl+B` salvo em `desktop-sidebar.txt`, reabre por hover na borda esquerda) + toolbar superior (`84 u`); zero dicas de controle remoto | Hover escala `1.025×` sem aro; clique direito abre popover vidro junto ao cursor; `Ctrl+F` busca (sem OSK), `F11` fullscreen, `Esc` volta, gamepad SDL | Janela `1280×800 pt` (`permonitorv2`, DPI `100/125/150%`); breakpoint `1000 pt` (largo ↔ estreito); piso `15 pt` em sidebar/meta; nunca tocar `%APPDATA%\Nuvio` |
| **2. macOS Desktop** (`__APPLE__`, `src/desktop_mac.m`) | Titlebar transparente unificada, cantos arredondados e semáforos preservados; `NSGlassEffectView` (macOS 26+) com fallback `NSVisualEffectView` (Sidebar/BehindWindow); segue Aqua/DarkAqua | Sidebar AppKit nativa (ícone `18 pt` em coluna `24 pt`, rótulo `15 pt`, linha `35 pt`, grupos *Navegar / Você / Serviços*), `⌘B` + swipe borda; `NSSearchField` na Busca (`⌘F`) | Trackpad com `scrollingDeltaX/Y` nativo (**zero inércia duplicada**), mouse hover, `⌃⌘F` fullscreen, `Esc` volta; controles nativos via AppKit | `1280×800` e `1920×1080 pt` em `1×` e `2×` Retina; breakpoint `999↔1000 pt`; nunca tocar `~/.nuvio`; player fora do M1 |
| **3. iOS 2.1** (`NV_IOS`, `NV_TOUCH_UI`, `ios/ios.m`) | UIKit Liquid Glass nas barras/folhas nativas + conteúdo C/SDL2 em canvas com `safeAreaInsets` repassados a `layout.c` | **iPhone 17 (`402×874 pt`):** tab bar horizontal flutuante + CTA Detalhe Acetinado/cor da arte; **iPhone Duo (`466×678` fechado / `951×669` aberto, dobra `x=475.5`):** `UITabBarController` vertical recolhível + cápsula Ilha superior direita + CTA branco `#F4F5F7`/Acetinado + **layout 2 colunas** (arte à esquerda, Fontes/folha à direita, `P1-4`) | Toque direto e gestos nativos sem ações duplicadas; rolagem recolhe cápsula vertical; teclado nativo iOS; preservar título/seleção/rolagem ao abrir e fechar Duo | Arte corre até a borda sob barras/recortes; chrome e texto respeitam `nv_inset_*`; escala `m-txt-*` (`11–34 pt`) |
| **4. Android Mobile 2.1** (`NV_ANDROID`, `NV_TOUCH_UI`, modo Mobile `1`) | Vidro GL backdrop-only (Completo) + fallback `$solid-*` (Leve) + barras do sistema edge-to-edge com `WindowInsets` (nunca descontar duas vezes!) | Barra cápsula na base em retrato, à esquerda em paisagem (`48×48 dp` mínimo por alvo, ícone `24 dp`, reserva `72 dp`); **no M2 adotar layout 2 colunas em dobrável aberto e tablet paisagem (`P1-4`)** | Toque único abre título; arraste horizontal percorre fileira; arraste vertical rola página; `Voltar` fecha teclado nativo antes de voltar tela; rotação `FULL_USER` (player `SENSOR_LANDSCAPE`) | Lado curto virtual `1080`, preserva proporção em celular (`nv-celular`) e dobrável (`nv-dobravel`) sem recriar Activity/fio SDL; preserva 100% Android TV |
| **5. Apple TV (tvOS)** (`tvos/`, `NV_TVOS`) | Alvo SwiftUI independente importando `src/nv_tokens.h`; Liquid Glass escuro no tvOS 26+ (fallback escuro); Reduzir Transparência → `NV_C_GLASS_SOLID` (`#1F2127`) | Sidebar lateral filtrando destinos + Home (`ckGbJ`/`vx9ts`) + Detalhes (`HBZm3`); Home mantida montada atrás de Detalhes preservando rolagem | Siri Remote (clique + deslize) 100% via Focus Engine, 1 foco por vez, zero ação duplicada, `Menu/Back` restaura origem (`D11`); **M2 migra do anel `D02` para `Claro/Discreto` sem contorno + Acetinado no Título (`P0-2`)** | `1920×1080 pt` (`2×` em 4K), safe area `≥48 pt` (`NV_SP_TV_SAFE`), margem editorial `96 pt` (`P2-1`); piso `14 pt`; player fica para M2 |
| **6. VIDAA OS** (`tools/vidaa-*`, `__EMSCRIPTEN__`) | WebGL leve: mapeia para perfil **Leve / Sólido (`P1-5`)** com sólidos `#1F2127`/`#2D2F36`/`#272930` (`P1-2`) sem blur pesado | Sidebar/Nav 10-foot idêntica à TV 2.1 (`1920×1080`, safe area `48 px`, margem editorial `96 px`) | Setas, `OK`, `Voltar` (`keyCode 8` e `461`), Play/Pause sem duplicação; foco `Claro/Discreto` sem contorno (`P0-2`), segurar `OK` `700 ms` (`P1-1`) | `1920×1080` lógico; boot MT (`SharedArrayBuffer`) com fallback automático ST sem loop; player HTML5 (MP4 H.264/AAC + HLS HTTPS); zero `libcurl` |
| **7. Roku** (`roku/`, BrightScript / SceneGraph) | **Zero blur em tempo real (`P1-5`):** superfícies `$solid-*` translúcidas (`#0E0F12E6` / `#1F2127` / `#2D2F36`, `P1-2`), destaque dinâmico / `#D93FB5` | `RowList` / `PosterGrid` + menu lateral leve 10-foot + **cápsula leve de aviso no M2 (`P2-4`)**; **100% isolado em `roku/`** (zero alterações em `src/` C) | D-pad + `OK` + `Back`; foco `Claro/Discreto` sem contorno em FHD e fallback simples (placa clara/borda sem sombra) em 720p (`P0-2`); restauração de foco garantida | `1280×720` (HD, escala `2/3`, piso `10 px`) e `1920×1080` (FHD, piso `14 px`, margem `96 px`) com overscan safe zone nativa Roku; tokens derivados em `roku/source/NuvioTokens.brs` |

---

## 10. Derivação Multiplataforma de Tokens e Fronteira de Código

[`TOKENS-CANONICOS.json`](TOKENS-CANONICOS.json) é a fonte estruturada única para derivar constantes em todos os ecossistemas:
- **C (`src/nv_tokens.h`):** `kebab-case` → `NV_<UPPER_SNAKE>` / `NV_C_<UPPER_SNAKE>` em `0xRRGGBBAAu` (gerador `tools/tokens/gen-nv-tokens.py`).
- **Swift (iOS / macOS / tvOS):** `lowerCamelCase` em `NuvioTokens` (ou importação direta de `src/nv_tokens.h` via bridging header, já adotada em `tvos/`).
- **Android (Kotlin / Compose):** `PascalCase` em `object NuvioTokens`, **invertendo `RRGGBBAA` → `0xAARRGGBB`** (`Color(0xAARRGGBB)`), unidades `sp` / `dp` e alvos `≥ 48.dp`.
- **Roku (`roku/source/NuvioTokens.brs`):** strings `"0xRRGGBBAA"` (compatível 1:1 com SceneGraph), com multiplicador `2/3` para `720p`.
- **VIDAA (CSS / WebGL):** CSS custom properties `--nv-<kebab-case>` no shell HTML + compilação direta de `src/nv_tokens.h` no WASM.
- **Windows (Win32 / DWM):** `src/nv_tokens.h` no núcleo GL + `RGB(r,g,b)` (`COLORREF`) para `DWMWA_USE_IMMERSIVE_DARK_MODE` / `DWMSBT_MAINWINDOW`.

> **Status do PR `#1547` (*Página corrida*):** **já mergeado em `origin/integracao/2.1` (`6a24aea13` → HEAD `379043d6d`)**, substituindo a Órbita por `src/corrida*.inc`, `src/capitulos_titulo.{c,h}`, `docs/pagina-corrida.md` e 12 tokens `corrida-c-*`. Frentes que tocam `src/detail.c`, `src/app.c` ou `src/ajustes.c` devem considerar `379043d6d` (ou superior) como referência atual de Detalhes.
