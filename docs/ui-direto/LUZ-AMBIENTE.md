# Home Dinâmica · Luz ambiente (Fluxo 01, piloto B)

Pacote: `docs/fluxos/fluxo01/luz-ambiente/README.md` (fora do repo). Rodada de 15/12/2026.

## Feito (provado no app, cópia dos dados, Mac)

- **Paleta da arte** — `src/homeluz.c` lê a grade 16×16 que o `tex_cache` já guarda (`tex_cores`) e aplica `src/f01paleta.h` (cópia de `paleta.h`). Não baixa, decodifica nem lê a GPU de novo. O cache usa a identidade da arte (32 entradas). Sem a grade, mantém as cores da tela e tenta no próximo quadro. Nunca grava neutro por falta. Abaixo de 7:1, usa o par neutro.
- **Troca** — 180 ms com easing cúbico, partindo das cores visíveis. Com movimento reduzido, 120 ms linear. Provado por log de quadros (t 0 → 1 em ~175 ms); o log foi removido.
- **Fundo B** — a arte em cover (sem as rampas do `GFX_VITRINE`), depois três camadas:
  - véu lateral F5/B8/24/00;
  - véu vertical do destaque 00/45/DA/FF;
  - luz radial luz@49, sombra@66, base@00, centro (0,08; 0,93), semieixos 0,625 × 0,61.
  
  O radial é novo no `GFX_GRAD4` (`gfx_degrade_radial`). As camadas andam com a arte na rolagem e também cobrem o trailer.
- **Cápsula «View title ›»** — 254 × 64, r32, sem contorno. Em foco: preenchimento `botao`, tinta `base`, sombra luz@35 (y+6, blur 36). Em repouso: #FFFFFF21 e texto branco. Rótulo 25/700 (`TXT_LUZ_BTN`) em (54, 17), chevron 28 × 28, vão 11. Uma tradução longa alarga o botão.
- **Indicador** — a marca ativa tem 30 × 7, na cor `luz`.
- **Escopo** — só Dinâmica na TV sem M6 (`luzB()` em `home.c`). Moderna, Padrão, mobile (`NV_TOUCH_UI`), desktop e M6 ficam como estavam.
- **Validação** — `validar.sh` do pacote passa. Capturas: Shawshank (âmbar), Wildwood (azul), Clayface (vermelho).

## Divergências e decisões para o dono

1. **Foco na fileira com o hero visível** (texto y114, fileira em y541, capa 233 × 353, luz seguindo a capa): conflita com a rolagem da 2.0.8, escolhida em 14/12. Hoje, descer leva o hero embora. `homeluz_fundo` já aceita `pFileira`/`cxFileira`; falta a decisão de navegação.
2. **Indicador em y1000** — nessa altura, a fileira que espia (2.0.8) desenha o contador dela, e os dois se sobrepõem. O indicador ficou na altura do botão, à direita.
3. **Ponto 8 × 8 da Home** — a ilha atual mostra o ícone de casa, não um ponto. O pacote pede para preservar a ilha, então ela não mudou.
4. **Tracking −0,4 no rótulo** — o `txt_tracking` desenha glifo a glifo e perde o kerning, então o rótulo saiu sem tracking (diferença de ~4 px na largura).
