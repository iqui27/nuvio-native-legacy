# Decisões de Design — Nuvio 2.1 Multiplataforma (FECHADAS)

> **Status:** **12 / 12 decisões fechadas e aprovadas pelo Henrique em 2026-12-30** (`"sim para tudo"`) · **0 bloqueantes restantes.**
> **Base:** `origin/integracao/2.1` (`379043d6d`, com PR `#1547` *Página corrida* já mergeado) · **Versão canônica:** `2.1.2`
> **Regra:** todas as decisões abaixo já foram incorporadas como **padrão vinculante** em [`PADRAO-NUVIO-2.1.md`](PADRAO-NUVIO-2.1.md) e [`TOKENS-CANONICOS.json`](TOKENS-CANONICOS.json).

---

## Quadro-Resumo das 12 Decisões Aprovadas (2026-12-30)

| ID | Prio | Assunto | Decisão Aprovada (Henrique, 2026-12-30) | Impacto Direto |
|---|:---:|---|---|---|
| **P0-1** | P0 | Sincronia bidirecional de tokens | **Opção A:** `TOKENS-CANONICOS.json` como fonte única multiplataforma; atualizar os 12 `$ac-*` + importar os 92 tokens faltantes para `pencil-vars.json`/`nv_tokens.h`; levar os tokens ativos do C (`aj-*`, `home21-*`, etc.) de volta à lib; remover `peach*` dos arquivos brutos; travar `libMd5` no CI. | Pipeline de tokens (`tools/tokens/` + `componentes2.lib.pen`) e todas as 7 frentes |
| **P0-2** | P0 | Modelo único de foco em TV | **Opção A:** **`Claro` (padrão) / `Discreto` sem contorno colorido** em todas as TVs (incluindo tvOS M2, VIDAA e Roku FHD); **Acetinado OKLCH** (`src/acetinado.h`) mantido nos botões de ação da **Página do Título**; cartaz `1.08–1.10×` sem aro + atenuação suave dos vizinhos; Ajustes sem sombra (`A2`); fallback simples (placa clara ou borda sem sombra) apenas em Roku 720p/TVs muito fracas. | TVs base + tvOS M2 + VIDAA + Roku |
| **P0-3** | P0 | Altura padrão dos botões TV | **Opção A:** **2 alturas oficiais** — **Ação `56 px`** e **Fino `44 px`** (com área de clique/hit-box `≥ 56 px` para Magic Remote). Migrar gradualmente `src/botoes.h` (`72 → 56`). | Núcleo C + todas as TVs |
| **P1-1** | P1 | Limiar único de segurar `OK` | **Opção A:** **`700 ms`** (`NV_HOLD_OK_MS == NV_HOLD_MS`) com feedback progressivo visual a partir de **`180 ms`**. | `nv_tokens.h`, Dock (`D2-08`), tvOS, VIDAA, Roku |
| **P1-2** | P1 | Luminância dos 3 sólidos (`D04` Leve) | **Opção A:** adotar os valores mais claros da lib Pencil: **`$glass-solid #1F2127`**, **`$solid-key #2D2F36`**, **`$solid-seg #272930`**. | `nv_tokens.h`, D04 Leve, VIDAA, Roku |
| **P1-3** | P1 | Escopo do tema claro (`light-*`) | **Opção A:** palco de catálogo/mídia **sempre escuro** (`#09060D`); `light-*` restrito ao **chrome nativo claro do sistema** (sidebar macOS Aqua) e telas auxiliares do **Companion** em modo claro. | macOS, Windows, iOS, Android, Companion |
| **P1-4** | P1 | iOS 27 / Duo & Dobrável Android | **Opção A:** CTA *Reproduzir* **Acetinado / cor da arte** no retrato compacto e **branco `#F4F5F7` (ou Acetinado)** no modo aberto; **layout 2 colunas** (arte à esquerda, Fontes/Episódios/Ajustes à direita respeitando dobra) no **iPhone Duo aberto** e **Android dobrável/tablet paisagem (M2)**. | iOS 2.1 + Android Mobile M2 |
| **P1-5** | P1 | Nomenclatura de GPU (`D04` × `gpunivel.h`) | **Opção A:** escada de **5 degraus (0..4)** oficializada dentro de **Automático**; UI expõe **Automático / Completo / Leve / Mínimo** (`720p` independente); VIDAA/Roku mapeiam para Leve/Sólido. | Ajustes TV + VIDAA + Roku |
| **P2-1** | P2 | Margem horizontal padrão TV | **`96 px`** como margem editorial padrão nas novas telas TV, mantendo **`48 px`** como safe area mínima absoluta (`y ≤ 1032`) e preservando `120 px` onde a Home já usa. | tvOS, VIDAA, Roku FHD, novas telas TV |
| **P2-2** | P2 | Escala tipográfica | **Manter `15 papéis TV + 8 papéis Mobile (m-txt-*)`** (não compactar para 4 degraus); atualizar os estilos `InterDisplay` do Sketch para espelhar `TOKENS-CANONICOS.json`. | Pencil, Sketch, todas as frentes |
| **P2-3** | P2 | Promoção de `src/motion_nuvio.h` | **Sim:** após validação de frame time (`p95 ≤ 16.7 ms`) na C9 e na TCL, promover `src/motion_nuvio.h` como tabela canônica única (derivada de `TOKENS-CANONICOS.json`) e aposentar `NV_MOTION_GLIDE_W` / `FOCUS_K`. | Núcleo C + C9/TCL |
| **P2-4** | P2 | Temas extras, Pessoa e Ilha | **(1) Sim:** oficializar os **6 temas extras** (`Champagne`, `Sálvia`, `Lavanda`, `Vinho`, `Petróleo`, `Índigo`) na lib e plataformas; **(2) Sim:** unificar rosto/pessoa em foco com **pílula branca**; **(3) Sim:** **omitir relógio fixo no Desktop** (só toasts discretos) e incluir **cápsula leve de aviso no Roku M2**. | `componentes2.lib.pen`, Desktop, Roku M2, Assistir Juntos |

---

## Checklist de Execução para a Coordenação e as Frentes de Código

*(Este agente atua somente em `docs/design-system/`; a execução em código segue pelas sessões correspondentes.)*

1. **PR dedicado de sincronia de tokens (P0-1 + P1-1 + P1-2 + P2-4):**
   - Atualizar `tools/tokens/pencil-vars.json` e regenerar `src/nv_tokens.h` a partir de `TOKENS-CANONICOS.json` v2.1.2 (12 `$ac-*` corrigidos + 6 temas extras + 3 sólidos claros `#1F2127`/`#2D2F36`/`#272930` + 92 tokens da lib + `NV_HOLD_OK_MS = 700` + `libMd5` preenchido; avaliar renomear os 12 novos `corrida-c-*` de nomes literais de hex para nomes semânticos).
   - No Mac mini (sessão Pencil), espelhar de volta para `componentes2.lib.pen` os tokens ativos do C (`aj-*`, `motion-aj-*`, `home21-*`, `corrida-*`, etc.) + os 6 temas extras e apagar os 3 tokens legados `peach*` do arquivo bruto.
2. **Pendências registradas da Página corrida (`fluxo-detalhes.pen` / PR `#1547` já mergeado em `379043d6d`):**
   - Atualizar a prévia do ajuste (`ajustes_ux_cenas_titulo.inc`) que ainda desenha a Órbita (agora substituída pela Página corrida).
   - Remover o código morto da Órbita após validação final em TV.
   - Exportar foto real de capítulo no Android (`miniatura_android.c`) e redesenhar *"Ver todos"* de episódios (série) no padrão da Página corrida.
2. **Alinhamento M2 nas 7 frentes:**
   - **tvOS (`tvos/`):** migrar foco do M1 (anel `D02`) para `Claro/Discreto` sem contorno (`P0-2`) + Acetinado no Título + margem editorial `96 pt` (`P2-1`).
   - **Roku (`roku/`):** derivar `roku/source/NuvioTokens.brs` de `TOKENS-CANONICOS.json` v2.1.1 (com sólidos `#1F2127`/`#2D2F36`/`#272930`), foco `P0-2` (fallback simples em 720p) e cápsula leve de aviso no M2 (`P2-4`).
   - **VIDAA (`tools/vidaa-*`):** alinhar sólidos `P1-2`, foco `P0-2`, hold OK `700 ms` (`P1-1`) e perfil `Leve/Sólido` (`P1-5`).
   - **Windows & macOS (`NV_DESKTOP_UI`):** manter palco escuro + `light-*` apenas no chrome Aqua (`P1-3`) e omitir cápsula fixa de relógio (`P2-4`).
   - **iOS 2.1 & Android Mobile (`NV_TOUCH_UI`):** aplicar `P1-4` (CTA retrato Acetinado/arte, aberto branco/Acetinado + layout 2 colunas em Duo aberto e dobrável/tablet Android no M2).
3. **Núcleo TV C (pós-PR `#1547` e medição C9/TCL):**
   - Consolidar `src/botoes.h` para `56/44 px` (`P0-3`), estender `Claro/Discreto` (`FOCO.md`) ao restante do app (`P0-2`), unificar rosto focado com pílula branca (`P2-4`) e aposentar macros antigas de motion após validação na C9/TCL (`P2-3`).
