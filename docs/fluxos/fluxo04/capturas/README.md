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

## Pendências de prova (não cobertas aqui)

- FPS na TV C9 (LG) — precisa de aparelho.
- Explorar / Overlay / Ilha — lotes v2-2..v2-8.
- Navegação interativa por setas dentro do painel (a esteira captura estados
  via arquivo de abas; o percurso por teclas não foi estabilizado).
