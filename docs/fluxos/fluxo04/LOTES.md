# Fluxo 04 · LOTES — cobertura das [spec]

Atlas: `VdQGs` (Fluxo 04 · Dock + Sense [spec]) no `fluxo04.pen`.
Regra: cada lote é dono da **reconstrução visual completa** das suas [spec]
(superfície, fundo, geometria, hierarquia, tipografia) — nunca só tokens ou comportamento.

## Lote v2-2 · Topo Sense + Dock — ESTE PR

Specs: D1 (`MfjRB`), D8 (`zu6I2`) — topo da Dock nos dois materiais.

**Constatação central (21/12):** a comparação estado a estado das faixas D1-01..D1-13
e D8-01..D8-14 com o `salvospainel.c` mostrou o topo já implementado — aurora contida
240 px/0,85 (lote v2-1), faixa recolhida/expandida com foco por etapas, Editar abas,
subtítulos, campo «Pergunte ao Sense» com fluido e a coreografia D8→O1 (recolhe em
420 ms / reabre em 320 ms) já em `sense_movimento.h`. O que restava da prancha eram
dois sinais visuais:

- **Chevron no título focado** (D1-08, `W8vEpV`): 20 px à direita da pilula do título,
  só quando o foco está nele — avisa que ←/→ já trocam de aba sem entrar na faixa.
- **Selo de contagem na aba ativa** (`Sf7XR`/`vgCDw`): ícone a +15,5 e número 16/600
  `#D5EDFF` a +42,5, pilula cresce com o número (piso 68). A atualização 15/12
  (`FIqiM`) tinha reduzido a aba ativa a ícone puro 44×40; a spec final v2 mostra o
  selo — revertido o encurtamento.

Capture map: `capture-map/CAPTURE-MAP.lote-v2-2.json`.

Verificação interativa pendente de aparelho: o percurso ↑↑↑ (conteúdo → título →
faixa expandida → lápis) com prova de foco em cada etapa — a esteira captura por
teclas mas o foco da faixa não apareceu nas imagens do merge (investigar no build
deste lote: pode ser o ritmo das teclas do harness, pode ser regressão).

## Lote v2-1 · Salvos + hero do Sense (coesão sólido/vidro) — mergeado #1296

Specs: `DXgyV`, `dL87H` (Salvos sólido/vidro), `UuMC9`, `gfPpk` (Sense sólido/vidro).

Regiões cobertas:
- Lista do Salvos: métricas, tipografia `TXT_PAPEL_ROW`/`TXT_PAPEL_BODY`,
  foco `$solid-row-focus`/`$glass-row-focus` sem filete, progresso `#A4BBFF`/`$glass-seg`.
- Hero `SFMT_DESTAQUE` do Sense: gradiente de leitura v2 (4 paradas) e
  placa `#0A101FBF` do botão secundário fora de foco.

Capture map: `capture-map/CAPTURE-MAP.lote-v2-1.json`.

## Lotes seguintes (planejamento — não implementados neste PR)

| Lote | Specs (atlas) | Escopo visual |
|---|---|---|
| v2-2 · Topo Sense + Dock | D1 (`MfjRB`), D8 (`zu6I2`) | chevron do título focado, selo de contagem na aba ativa — o resto do topo já estava implementado |
| v2-3 · Salvos grade/paisagem/chips/pops | D2 (`ikhYb`), D3 (`VQGp3`), D4 (`CwmT7`) | grade, paisagem, chips, pops, categorias, vazio, sem Simkl |
| v2-4 · Atividade/Avisos/Amigos/Agenda | D5 (`FtlHr`), D6 (`jgTZb`), D7 (`EsNuL`) | abas sociais do Dock nos dois materiais |
| v2-5 · Overlay | O1–O7 (`Gmmve`, `GZL0P`, `esFMl`, `QN8aX`, `TYgqN`, `Y0eoTK`, `r3hj4`) | estados, formatos, ação, sofá, avaliar, mix, pergunta guiada |
| v2-6 · Ilha | I1 (`TjZf9`), I2 (`FzLdN`) | pílula/cartões/modal/avisos/player/navegação |
| v2-7 · Explorar | F (`L5BhqP`) + grades F-01..F-30 | fileira do Sense, climas, trilha, resultados, mix, escolha guiada |
| v2-8 · Movimento | `JoGPj` | prova de motion T* + FPS na TV |

Pendência estrutural do canvas (não é lote): F-01 e vizinhas estão assadas como
bitmap (filhos editáveis `enabled:false`, "rodada 13"); as grades vivas F-01..F-30
estão em 3 sets sobrepostos na raiz — o dono decide qual vira a fonte antes do v2-7.
