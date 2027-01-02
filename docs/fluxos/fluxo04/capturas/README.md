# Capturas prancha × app — lote fluxo04-v2 (21/12)

Rodadas na esteira IBM (`cap.py`, conta real do Henrique, ephemeral copy, build
`284c30ea8390` = HEAD `fe333ea90` + 3 fixes empilhados pela outra sessão).
Resolução 1920×1080, dois materiais.

## Material

| arquivo | estado | material |
| --- | --- | --- |
| `03-dock-salvos-conta.png` | Dock aberto em Salvos (D1-01/02 em ação: `ultima`) | vidro |
| `08-dock-salvos-solido.png` | idem | sólido |
| `05-dock-sense-vidro.png` | Sense hero (SFMT_DESTAQUE) | vidro |
| `07-dock-sense-solido.png` | idem | sólido |
| `cmp-salvos-vidro-peq.png` | comparativo prancha piloto v2 × app vidro | — |
| `cmp-sense-vidro-peq.png` | comparativo prancha piloto v2 × app vidro | — |

## Como os materiais foram capturados

- **vidro**: estado natural da conta (automático).
- **sólido**: `--set vidroLocal=1` aplicado somente na cópia efêmera
  `run-dados` (patch local do `cap.py` na IBM, fonte intacta). A aba Sense foi
  ligada injetando `salvos-abas-p1.txt` na fonte durante o up e revertendo na
  saída — verificado limpo ao final.

## Veredito por estado

1. **Salvos vidro/sólido** — linhas com ar (pitch 144), poster 64×96 r12,
   título 25/500, meta 21/400, barra `#A4BBFF` no foco com trilho `$glass-seg`,
   foco de superfície cheia sem filete azul. Paridade com o piloto.
2. **Sense vidro/sólido** — gradiente de leitura em 4 paradas legível sobre arte
   clara, aurora contida no véu (não sangra atrás dos ícones), chapa
   `#0A101FBF` em "Why this?" legível sobre o poster.
3. **Sólido** — painel `#0F1012→#131417→#1A1B1F` coeso, sem caixa preta.
4. **D1-01/02** — o dock abriu na aba persistida (`ultima`) nas duas rodadas,
   provando o comportamento novo.

## Lote v2-2 · topo (21/12, sha `e5092965be3a`)

| arquivo | estado | veredito |
| --- | --- | --- |
| `13-v22-repouso-sense.png` | D1-07 repouso na aba Sense (abertura na última aba) | ✓ paridade |
| `14-v22-titulo-focado.png` | D1-08 título focado em pilula **+ chevron** à direita | ✓ paridade — chevron novo visível |
| `15-v22-faixa-expandida.png` | D1-09 → a partir do título | ✓ **PROVADO** — o → trocou para a aba seguinte com a faixa expandida e o foco na aba ativa, exatamente o contrato |
| `16-v22-salvos-selo.png` | D1-01 abre em Salvos **com selo de contagem** (68) na pilula ativa | ✓ paridade — selo novo visível |

Notas da rodada v2-2:
- O `azul` antes da home estabilizar é engolido — capturas de topo precisam de
  ~6 s de espera após o `up`.

## Pendências de prova (não cobertas aqui)

- FPS na TV C9 (LG) — precisa de aparelho.
- Explorar / Overlay / Ilha — lotes v2-3..v2-8.

## Lote v2-3 · Salvos grade/paisagem/pops (21/12, sha `b15057117538`)

| arquivo | estado | veredito |
| --- | --- | --- |
| `17-v23-pop-ordenar.png` | D3-01 pop Ordenar com foco na opção atual | ✓ paridade — 352 r24 `#202023`, header 21/600 esmaecido, marcada 20/600 + check, pilula `$solid-row-focus` |
| `18-v23-grade.png` | D2-02 grade de 3 colunas | ✓ paridade — sem barra sobre o poster, título 21/600, colunas 212/vão 30 |
| `19-v23-paisagem.png` | D2-03 paisagem de 2 colunas | ✓ paridade — cartões 16:9, título + apoio 16/500, sem barra sobre a arte |

Notas: o foco da célula (aro fino + sombra `#80ACFF70` + título 700) depende de
percurso de setas que o harness não reproduz com estabilidade — verificação
interativa fica para a TV. D2-05/D4 sem captura: harness não tem OK longo nem
dados de categorias.

## Lote v2-4 · abas sociais (21/12, mesmo sha do v2-3 — sem mudança de código)

| arquivo | estado | veredito |
| --- | --- | --- |
| `20-v24-atividade.png` | D5-01 feed por dia, foco no mais recente | ✓ paridade — grupos Today/Yesterday/data, avatar, pôster, linha em foco |
| `21-v24-avisos.png` | D5-05 lista de avisos | ✓ paridade |
| `22-v24-agenda.png` | D7-01 grupos This week/Later, 1º item em foco, selo 5 na aba | ✓ paridade |

**Adiados para lote próprio (documentados aqui como decisão de escopo):**
- D7 «Abrir agenda completa» mês a mês **dentro do painel** (hoje navega para a
  tela Agenda; exige calendário completo no backend — `agenda.c` só monta os
  próximos itens). Lote: v2-4b.
- D7 «Ocultar série» no menu em linha (não existe no backend). Lote: v2-4b.
- D5 «Ver perfil» some no próprio evento — depende de id próprio que o painel
  não conhece hoje. Lote: v2-4b.
- D6 fluxo de consentimento/vínculo com QR — sem caminho de captura interativa.

## Lotes v2-5/v2-6/v2-7 (21/12)

- **v2-5 Overlay e v2-6 Ilha**: verificação de código — todos os comportamentos
  dos contratos já implementados (ver matriz no canvas). Sem captura: o overlay
  exige microfone ou pedido ao Sense, fora do alcance do harness.
- **v2-7 Explorar** (sha `5180391b499e`): barra de ações ganhou o glifo de cada
  entrada (F-05). O Explorar abriu ao vivo pela rota dock→Sense→«See more»;
  o percurso interativo por setas é instável no harness (foco do Sense depende
  de timing), então a cobertura fina F-01..F-30 fica para a revisão na TV.
