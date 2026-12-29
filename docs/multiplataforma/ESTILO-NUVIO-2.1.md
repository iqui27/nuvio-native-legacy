# Constituição de Estilo — Nuvio 2.1 Multiplataforma

> **Base de código:** `origin/integracao/2.1` (`f3a8bddb5e2496fb2c2b30631034ab79dfd23172`, 2026-12-29)
> **Fontes canônicas:** Design System `q9Z0u` (`componentes2.lib.pen`), `src/nv_tokens.h` (295 constantes geradas de `tools/tokens/pencil-vars.json`), `DESIGN.md`, `docs/DECISOES.md`, `docs/tokens-c.md`, `docs/motion/README.md`, `docs/fosco-nova.md`, `docs/imersivo-acentos.md`, `docs/desktop*.md` e `nuvio-ios27.sketch` (78 páginas, 292 artboards/símbolos, 333 PNGs).
> **Estrela Polar:** *"Galeria escura para a sala; a arte do usuário é a luz, a interface é vidro, só o foco acende."*

---

## 1. Invariantes da Identidade Nuvio 2.1 (valem em TODAS as 7 plataformas)

Toda adaptação de plataforma pode — e **deve** — falar a língua nativa do seu sistema operacional, mas **nunca** pode perder a identidade compartilhada abaixo.

### 1.1 Tipografia (`Inter` / `$font-ui`)

A família canônica é **Inter** (`NV_FONT_UI = "Inter"`; em pranchas Sketch usa `InterDisplay-*`). Onde o SO não carrega Inter ou impõe fonte de sistema por acessibilidade (Dynamic Type / ClearType / Roku default), usar Inter embarcada sempre que viável e manter os papéis e pesos equivalentes.

| Papel (`pencil-vars`) | Constante C (`src/nv_tokens.h`) | px @ 1080p (TV / VIDAA / Roku 1080p) | Peso | Desktop (`pt`, base 1280×800) | Mobile (`pt` iOS / `sp` Android) | Uso |
|---|---|---:|---:|---:|---:|---|
| `$txt-hero` | `NV_TXT_HERO_*` | 52 | 700 | 32–36 | 28–32 | Título principal no Hero |
| `$txt-stat` | `NV_TXT_STAT_*` | 44 | 800 | 30 | 26 | Métrica destacada |
| `$txt-display` | `NV_TXT_DISPLAY_*` | 40 | 700 | 26–28 | 24–26 | Título de página / ilha |
| `$txt-title` | `NV_TXT_TITLE_*` | 28 | 700 | 20–22 | 20 | Cabeçalho de modal/seção grande |
| `$txt-num` | `NV_TXT_NUM_*` | 26 | 600 | 18 | 17 | Números de destaque / episódios |
| `$txt-row` | `NV_TXT_ROW_*` (`focus`: 600) | 25 | 500 | 15–16 | 16 | Linhas de lista / ajustes |
| `$txt-section` | `NV_TXT_SECTION_*` | 24 | 700 | 16–18 | 17–18 | Título de fileira / seção |
| `$txt-label` | `NV_TXT_LABEL_*` | 22 | 600 | 15 | 15 | Rótulo de botão / chip |
| `$txt-body-l` / `strong` | `NV_TXT_BODY_L_*` | 22 | 500 / 600 | 15 | 15 | Corpo em destaque |
| `$txt-body` | `NV_TXT_BODY_*` | 21 | 400 | 14–15 | 15 | Sinopse, descrição |
| `$txt-label-s` | `NV_TXT_LABEL_S_*` | 18 | 700 | 13 | 13 | Kicker, atalho, tecla |
| `$txt-caption` / `strong` | `NV_TXT_CAPTION_*` | 16 | 500 / 600 | 12–13 | 12–13 | Metadados, subtítulos |
| `$txt-min` | `NV_TXT_MIN_*` | 14 | 700 | 11–12 | 11 | Piso absoluto em TV 10-foot (nunca < 14 px em 1080p) |

> **Regra de legibilidade:** em TV 10-foot (`VIDAA`, `tvOS`, `Roku` 1080p) **nada abaixo de 14 px** (10 px em 720p Roku); em Desktop mínimo de `15 pt` em metadados/sidebar conforme `docs/desktop-polish.md`.

### 1.2 Cor, Superfícies e Acento Dinâmico

**Proibições globais:**
- **Zero hex solto em `src/*.c` e `src/*.h`**: usar sempre macros `NV_C_*` de `src/nv_tokens.h`.
- **Zero uso de `peach*`**: rejeitado pelo dono e removido de todas as pranchas ativas.
- **Zero `$accent` decorativo**: magenta (`#D93FB5`, padrão) marca **foco, ação e marcador ativo** — nunca decoração solta.

**Acento dinâmico:**
- `NV_C_ACCENT` (`#D93FB5FF`) é apenas o **valor padrão**. O destaque real vem do ajuste do usuário (`ajustes_acento` / uniform `uAcento` em `src/gfx.h`).
- **Contraste obrigatório:** tinta sobre acento/botão focado `>= 4.5:1` (`$accent-ink`, ou escura `#0B0C0E` sobre `$cta-focus-base` `#F4F5F7`); anel de foco `>= 3:1`.
- **Modo Imersiva (`docs/imersivo-acentos.md`):** espalha apenas o **matiz** da luz ambiente (`L 0.42`, croma `<= 0.11`) com contraste branco preservado em barras de progresso, trilhos e lavagem suave de chips (8–12%), sem pintar botões inteiros nem sobrepor arte.

**Tokens base de superfície e texto (`src/nv_tokens.h`):**

| Papel | Token (`NV_C_*`) | Valor RGBA | Equivalente sólido (`$solid-*`, D04 modo Leve) |
|---|---|---|---|
| Fundo principal | `NV_C_BG` | `#09060DFF` | `#09060DFF` |
| Fundo neutro / preto | `NV_C_BG_NEUTRAL` | `#080809FF` | `#080809FF` |
| Fundo de vidro (base) | `NV_C_GLASS_BG` | `#0B0C0EFF` | `#15161AFF` (`NV_C_GLASS_SOLID`) |
| Painel / Ilha | `NV_C_GLASS_ISLAND` | `#0E0F12CC` | `#1B1C21FF` (`NV_C_SOLID_INFO`) |
| Modal | `NV_C_GLASS_MODAL` | `#0E0F12DB` | `#15161AFF` |
| Chip / Botão vidro | `NV_C_GLASS_CHIP` | `#FFFFFF14` | `#24262CFF` (`NV_C_SOLID_CHIP`) |
| Linha em foco (repouso vidro) | `NV_C_GLASS_ROW_FOCUS` | `#FFFFFF1F` | `#2B2D34FF` (`NV_C_SOLID_ROW_FOCUS`) |
| Segmento ativo | `NV_C_GLASS_SEG_ON` | `#FFFFFF24` | `#34363EFF` (`NV_C_SOLID_SEG_ON`) |
| Divisor | `NV_C_GLASS_DIVIDER` | `#FFFFFF14` | `#FFFFFF14` |
| Borda suave | `NV_C_STROKE_SOFT` | `#FFFFFF24` | `#FFFFFF24` |
| Texto primário | `NV_C_GLASS_FG` | `#F3F2EFFF` | `#F3F2EFFF` |
| Texto secundário | `NV_C_GLASS_FG_88` / `NV_C_TEXT_SECONDARY` | `#F3F2EFE0` / `#D2CBD9FF` | — |
| Texto muted / apoio | `NV_C_GLASS_FG_66` / `NV_C_GLASS_MUT` | `#F3F2EFA8` / `#A3A19CFF` | — |
| CTA foco claro | `NV_C_CTA_FOCUS_BASE` (tinta: `NV_C_GLASS_BG`) | `#F4F5F7FF` | `#F4F5F7FF` |
| Acento padrão | `NV_C_ACCENT` | `#D93FB5FF` | `#D93FB5FF` |
| Glow / Bloom acento | `NV_C_ACCENT_GLOW` / `NV_C_ACCENT_BLOOM` | `#D93FB559` / `#D93FB52E` | omitido em modo Leve |
| Status OK / Alerta / Erro | `NV_C_GREEN` / `NV_C_AMBER` / `NV_C_STATUS_RED` | `#3DDC84` / `#E8A84B` / `#EE4D4D` | iguais |

*(Logos de marca documentados em `REVIEW.md`: `#079DFB`, `#1F62FE`, `#584DFD`, `#793CFF`, `#9717FF`, `#65BBFE`, `#4D88FCA2`, `#3B66FC00` são exceção permitida.)*

### 1.3 Materiais e Profundidade ("Glass-Over-Art" + 2 perfis D04)

- **Regra do vidro:** painéis deixam a arte respirar atrás do vidro; a superfície só acende no foco. Repouso mantém translucidez controlada e fio superior sutil (`#FFFFFF1A`).
- **Backdrop-only (`docs/fosco-nova.md`):** no renderer C/GL, o vidro **não** borra cartazes/texto que passam rolando por baixo; ele captura apenas a camada de fundo (`vidFundo`) quando o fundo muda (0 capturas/quadro durante rolagem!).
- **2 perfis gráficos (`D04`):**
  1. **Completo:** `$glass-*` com blur (`NV_BLUR_SURFACE = 40`, `NV_BLUR_CAPSULE = 32`), recuo suave do palco e borda/brilho sutil.
  2. **Leve:** fallback 1:1 para `$solid-*`, escurecimento simples sem FBO/blur e anel estático.

### 1.4 Geometria e Espaçamento (`src/nv_tokens.h`)

| Tipo | Tokens | Valores @ 1080p |
|---|---|---|
| **Raios** | `NV_R_BADGE`, `NV_R_COMPACT`, `NV_R_CARD`, `NV_R_TILE`, `NV_R_CONTAINER`, `NV_R_PANEL`, `NV_R_PANEL_LG`, `NV_R_ISLAND`, `NV_R_PILL` | `8`, `12`, `16`, `20`, `24`, `28`, `32`, `36`, `999` px |
| **Espaçamento** | `NV_SP_ICON_LABEL`, `NV_SP_IN_BADGE`, `NV_SP_BUTTONS`, `NV_SP_ITEMS`, `NV_SP_BLOCKS`, `NV_SP_COLUMNS`, `NV_SP_TV_SAFE` | `4`, `8`, `12`, `16`, `24`, `40`, `48` px |
| **Foco / Hold** | `NV_FOCUS_RING_W`, `NV_FOCUS_SCALE`, `NV_HOLD_OK_MS` | `3 px`, `1.06`, `520 ms` |

### 1.5 Motion e Acessibilidade (`docs/motion/README.md`)

As **5 regras** do movimento Nuvio:
1. **O objeto se move, o destaque não viaja** — o foco ergue o próprio botão/cartaz/rosto (sem pílula deslizante entre cartões).
2. **Sair é 2× mais rápido que chegar** — entrada em cascata (`NV_MOTION_STAGGER_MS = 40 ms`, máx. 8 itens); saída conjunta e sem atraso (`NV_MOTION_EXIT_MS = 180 ms`).
3. **Tudo parte de onde está** — molas contínuas (`NV_MOTION_GLIDE_W = 11.5`, `NV_MOTION_FOCUS_K = 25`). A primeira tecla/toque **nunca** espera animação.
4. **Cada coisa nasce da sua origem** — folha/aviso/barra crescem da Ilha e voltam para ela.
5. **Repique só onde há contato** — foco, toque e confirmação repicam de leve; texto, folha e página não repicam.

**Movimento reduzido:** posição, escala e blur vão direto ao valor final; apenas alfa transita em `NV_MOTION_FADE_REDUCED_MS` (`120 ms`); foco continua visível por cor/anel sem crescer; brilho/onda/gestos ficam desligados.

**Internacionalização:** todo texto novo de UI no núcleo C usa `i18n()` com as 29 tabelas completas (`python3 -I tools/idiomas.py`).

### 1.6 Gramática Compartilhada de Telas

1. **Home:** Hero cinematográfico com scrim escuro de leitura → **Continuar assistindo** (`OK` retoma direto em TV; abre/retoma conforme contexto) → fileiras de pôsteres (`OK` abre Detalhes; segurar `OK` 520 ms / clique direito abre menu contextual).
2. **Navegação primária:** *Busca, Início, Biblioteca, Guia de TV* em primeiro plano; destinos secundários agrupados (*Explorar, You/Perfil, Serviços*).
3. **Detalhes do Título:** arte de fundo com leitura clara, título, metadados, botão principal *Assistir/Continuar*, *Fontes*, resumo e episódios/abas; `Voltar` sempre retorna ao item de origem (`D11`).
4. **Busca:** campo em destaque no topo (ou teclado nativo/OSK conforme plataforma), resultados em cascata sem bloqueio.
5. **Player:** controles sobre scrim escuro com legenda legível, pausa/retomada/seek, seleção de áudio/legenda e retorno limpo à origem.

---

## 2. Tradução Idiomática por Plataforma (mesma alma, corpo nativo)

Cada plataforma aplica a Constituição acima **segundo a ergonomia, o material e o modelo de entrada do seu sistema**:

| Plataforma | Material / Vidro | Navegação Primária | Foco / Interação | Escala & Área Segura | Regras Específicas de Hoje (M1) |
|---|---|---|---|---|---|
| **Windows Desktop** (`_WIN32`, `NV_DESKTOP_UI`) | DWM System Backdrop (Mica/Acrylic no Win11) + fallback sólido/GL legível no Win10 | Sidebar esquerda persistente + toolbar superior com busca; colapsa com `Ctrl+B` e reabre por hover na borda | Mouse hover (foco + escala `1.025` sem contorno), clique direito (popover vidro), teclado (`Ctrl+F`, `F11`, `Esc`), gamepad SDL | Janela padrão `1280×800`, Full HD e 4K; DPI `100% / 125% / 150%`; breakpoint `1000 pt` (largo ↔ estreito) | Controles de janela Windows nativos; **sem** barra de dicas de controle remoto; **sem** alterar `%APPDATA%\Nuvio` |
| **macOS Desktop** (`__APPLE__`, `NV_DESKTOP_UI`, `src/desktop_mac.m`) | Barra de título unificada transparente + `NSGlassEffectView` (macOS 26+) com fallback `NSVisualEffectView` (Sidebar/BehindWindow); segue aparência clara/escura do sistema | Sidebar AppKit nativa (`18 pt` ícone, coluna `24 pt`, texto `15 pt`, linha `35 pt`), `⌘B` persistente + swipe borda | Trackpad com delta preciso (sem inércia duplicada!), mouse hover, `NSSearchField` (acentos, Enter, Esc), `⌃⌘F` fullscreen | Retina `1×` e `2×`; `1280×800` e `1920×1080`; transição `999↔1000 pt` | Cantos arredondados da janela, semáforos preservados; **player fora do M1**; **sem** alterar `~/.nuvio` |
| **iOS 2.1** (`NV_IOS`, `NV_TOUCH_UI`, `ios/`) | UIKit Liquid Glass nas barras/folhas nativas + conteúdo C/SDL2 em canvas com safe areas independentes | `UITabBarController`/barra vertical em compacto; expansão adaptativa no Duo aberto | Toque direto + gestos nativos UIKit sem ações duplicadas; teclado nativo do iOS | **iPhone 17** (`402×874 pt`), **Duo fechado** (`466×678 pt`), **Duo aberto** (`951×669 pt`, dobra em `475.5 pt`) — conforme `nuvio-ios27.sketch` | Fluxo Início → Detalhes → Voltar preservando título/seleção/rolagem ao abrir e fechar o Duo |
| **Android Mobile 2.1** (`android/`, `NV_TOUCH_UI`) | Vidro GL backdrop-only (perfil Completo) + fallback `$solid-*` (perfil Leve) + barras do sistema edge-to-edge | Barra inferior em retrato / lateral em paisagem (respeitando `WindowInsets` e cutouts) | Toque vs arraste horizontal em fileira vs rolagem vertical; `Voltar` fecha teclado antes de voltar tela | Celular + dobrável (`nv-celular`, `nv-dobravel`), **retrato e paisagem** (destravados somente em Mobile!) | Preservar 100% o comportamento **Android TV** em `NuvioActivity`; nunca regredir TV |
| **Apple TV (tvOS)** (`tvos/`, `NV_TVOS`) | Liquid Glass / vidro escuro tvOS + recuo suave sobre arte cinematográfica | Menu lateral / ilha adaptada ao Focus Engine em `1920×1080` e 4K | Siri Remote (clique + deslize via Focus Engine, foco único `1.06×`, zero ação duplicada, `Back/Menu` restaura cartão) | Overscan / safe zone tvOS (`48+ px` em 1080p, `2×` em 4K); piso `14 px` @1080p | Alvo independente construído do zero sobre `origin/integracao/2.1`; player fica para M2 |
| **VIDAA OS** (`tools/vidaa-*`, `__EMSCRIPTEN__`) | WebGL leve: painel translúcido com fallback `$solid-*` automático para GPUs Hisense modestas | Sidebar/Nav 10-foot idêntica à TV 2.1 (`1920×1080`, safe area `48 px`) | Setas, `OK`, `Voltar` (`keyCode 8` e `461`), Play/Pause sem eventos duplicados | `1920×1080` lógico; boot MT (`SharedArrayBuffer`) com fallback automático ST sem loop/tela preta | Player HTML5 (MP4 H.264/AAC + HLS HTTPS); persistência local; zero dependência de `libcurl` |
| **Roku** (`roku/`, BrightScript / SceneGraph) | Sem blur pesado em tempo real: superfícies `$solid-*` translúcidas (`#0E0F12E6` / `#15161A`), bordas `#FFFFFF24`, destaque `#D93FB5` | `RowList` / `PosterGrid` + menu lateral leve 10-foot | D-pad + `OK` + `Back`, anel de foco `3 px` + escala `1.06` (ou equivalente SceneGraph nativo sem travar), restauração de foco garantida | `1280×720` (HD) e `1920×1080` (FHD) com overscan safe zone nativa Roku | **100% isolado em `roku/`** (zero alterações em `src/` C); M1 usa catálogo controlado + HLS nativo (`Video`) |

---

## 3. Regras de Arquitetura e Fronteira de Código Compartilhado

1. **Checkout raiz intocável:** `/home/ubuntu/nuvio-native-legacy` permanece em `feat/fluxo11-polido`. Toda frente usa **worktree limpa** criada a partir de `origin/integracao/2.1` (`f3a8bddb5`).
2. **Branches isoladas:** `feat/mp-<plataforma>-m1`. Nenhum merge/push direto em `integracao/2.1` ou `master`.
3. **Respeito ao PR aberto `#1547` (*Página corrida*):** o PR `#1547` modifica `src/detail.c`, `src/app.c`, `src/ajustes.c`, `src/corrida*.inc` e `src/idioma_*.h`. Frentes devem **evitar** editar esses arquivos fora de guardas `#ifdef` mínimas de plataforma e **sinalizar explicitamente** qualquer necessidade de contrato compartilhado.
4. **Respeito ao Android TV e Tizen `.tpk`:** alterações de Android Mobile ficam isoladas fora do caminho TV; **Tizen WGT está permanentemente descontinuado** (nunca testar, manter ou citar como requisito).
5. **Higiene de repositório:** nunca commitar PNGs/capturas temporárias, logs, `local.properties`, keystores ou `.claude/agents/`. Todas as capturas vão para `/home/ubuntu/nuvio-multiplatform/evidencias/<plataforma>/`.
6. **Portões de verificação:**
   - Linux (IBM): `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1`
   - macOS (MacBook Pro): `TMPDIR=/tmp python3 -I tools/run-gates.py --repo /tmp/wt-mp-<plat> --layer macos --base origin/integracao/2.1`
   - Roku: validação XML + sintaxe BrightScript + empacotamento ZIP sideload fora do git.
