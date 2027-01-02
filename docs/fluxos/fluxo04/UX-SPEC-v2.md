# Fluxo 04 · Piloto v2 — Coesão sólido + vidro (UX e movimento)

Fonte: `fluxo04.pen`, frame **Piloto v2 · Sense e Dock · coesão sólido + vidro [proposta]** (`qtiZh`),
com as notas `B4cUr5` ao lado. Referências 1920×1080 em `refs/`:

| specId | Tela | PNG |
|---|---|---|
| `DXgyV` | Aba comum · Salvos · Sólido · v2 | `refs/DXgyV.png` |
| `dL87H` | Aba comum · Salvos · Vidro · v2 | `refs/dL87H.png` |
| `UuMC9` | Sense · Sólido · v2 | `refs/UuMC9.png` |
| `gfPpk` | Sense · Vidro · v2 | `refs/gfPpk.png` |

## 1 · Os dois materiais

**Sólido e vidro são as duas variações do mesmo app.** Geometria, ordem, tipografia,
foco e movimento são idênticos; o que muda é só a matéria da superfície.

| | Sólido | Vidro |
|---|---|---|
| Painel | gradiente opaco `#0F1012→#1A1B1F`, sombra, **sem blur de fundo** | `$glass-modal` + `background_blur $blur-surface` + sombra |
| Foco de linha | `$solid-row-focus` (`NV_C_SOLID_ROW_FOCUS`) cheio, sem filete | `$glass-row-focus` (`NV_C_GLASS_ROW_FOCUS`) cheio, sem filete |
| Chips em repouso | `$solid-chip` | `$glass-chip` |

Regra D2-01 mantida: foco de linha **sem filete/aro** — a superfície cheia é o foco.

## 2 · Acento e azul do Sense

- `$accent` (destaque dos Ajustes, tinta `$accent-ink`): **só CTA primário**.
  Nunca no foco de linha, nunca no progresso.
- Progresso de episódio: preenchimento **`#A4BBFF`** (azul do Sense) sobre trilho
  `$glass-seg`, comprimento proporcional ao restante.
- Glifo do Sense em `#A4BBFF`; seleção, foco e texto são neutros.

## 3 · Linha do Salvos (v2)

Medidas reais da prancha (1920×1080):

- linha 696 × 124, raio `$r-tile` (20), padding 14/16;
- poster 64 × 96, raio `$r-compact` (12), em x local 16;
- texto em x local 98 (16 + 64 + 18);
- título `$txt-row-size/$txt-row-weight` (25/500) — papel `TXT_PAPEL_ROW`;
- meta `$txt-body-size/$txt-body-weight` (21/400) — papel `TXT_PAPEL_BODY`;
- passo 144 (124 + 20 de ar entre linhas, o gap do pai vertical da prancha);
- barra de progresso 200 × 6 em `#A4BBFF` sobre `$glass-seg`.

## 4 · Hero do Sense (v2)

- Conteúdo ancorado na base (flex vertical, justify end, padding 26/24/26).
- **Gradiente de leitura profundo** sobre a arte, 4 paradas:
  `#060A131F` em 0 → `#060A1359` em 0,38 → `#070B16C9` em 0,68 → `#05080FF5` em 1.
  Motivo: arte clara (a névoa de A Chegada) apagava título e botões.
- Crop da arte alto (transform y 0,14): a criatura fica visível acima do título.
- Botões em fileira: `Assistir` primário claro `#F4F7FF` em foco;
  `Por que este?` fora de foco em placa escura translúcida **`#0A101FBF`**
  (nunca branco a 12 % sobre arte clara).

## 5 · Véu aurora e onda

- Véu aurora: 240 px, opacidade 0,85, contido no topo — nunca atrás dos chips.
- Onda Ouvindo: ciclo 1,6 s, pontos a cada 10 px. Pensando: 3,2 s, passo 12 px.
- A faixa ocupa só o topo; o texto fica acima do efeito.

## 6 · Movimento (tokens — nunca ms soltos)

| Papel | Token |
|---|---|
| foco (opacidade/cor) | 1ª ordem `$motion-focus-k` (25) |
| deslocamento | mola `$motion-glide-w` (11,5) |
| entrada | dy `$motion-enter-dy` (24) + cascata `$motion-stagger-ms` (40) |
| saída | rampa `$motion-exit-ms` (180) |
| movimento reduzido | geometria em snap, opacidade em rampa 120 ms (`$motion-fade-reduced-ms`) |

## 7 · O que este lote implementa (escopo)

1. Linha do Salvos na Lista: métricas §3, tipografia §3, foco por material §1.
2. Hero `SFMT_DESTAQUE` do Sense: gradiente §4 e placa do botão secundário §4.
3. Painel sólido da Dock: gradiente `#0F1012→#131417(78%)→#1A1B1F` e aro
   `$glass-seg` 1 px (antes `#151C2C→#0D1018` com aro branco 12 %).
4. Véu seda da aba Sense contido em 240 px a 0,85 (antes 300 px a 1,0 —
   sangrava atrás dos chips).
5. **D1-01/D1-02**: abertura na última aba usada (linha `ultima` na folha
   `salvos-abas-pN.txt`, por perfil), com fallback para a 1ª aba ligada.

## 8 · Nota de direção de gradiente (medida no canvas, 21/12)

Em rotation 0 a parada de posição 0 fica **embaixo**; rotation 180 a coloca
**no topo**. O gradiente de leitura do hero precisa da parada transparente no
topo → **rotation 180** nas pranchas. No shader `gfx_degrade` do C (vUv.y
crescendo para baixo) a ordem das paradas já sai correta sem inversão.
Várias pranchas antigas estavam com rotation 0 — corrigidas nesta rodada.

## 9 · Cobertura verificada 21/12

Revisão dos ~80 estados dos contratos contra o C: a grande maioria já existe
(D3 pops completo, D8 14/14 com evidência, F-M1 implementado em
`farolilha_fm1_amostrar` + coreografia em `home.c`, curva do recolher 420 ms
`1−u²(3−2u)` em `sense_movimento.h`, F-01..F-03 em `home.c`). Os achados desta
rodada foram as divergências listadas em §7 — não lacunas de estado.
Matriz publicada no canvas: quadro `Cobertura v2 · pranchas × app (21/12)`.

**Fora do escopo deste lote** (ficam para lotes seguintes): formatos
SFMT_DUPLA/RETOMAR/CLIMAS em v2, Overlay O1–O7 em v2, Ilha I1–I2 e Explorar
F-01..F-30 em v2 — ver `LOTES.md`. Prova visual prancha×app e FPS TV C9 rodam
na esteira IBM/Mac: **este PR não deve mergear sem as capturas**.
