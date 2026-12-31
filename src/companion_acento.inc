// O Companion recebe so as tres cores. Nunca o identificador do ultimo
// video, o historico ou a URL da arte usada para chegar a elas.
static unsigned compRgb(const float c[3]) {
  return ((unsigned)(c[0] * 255.0f + 0.5f) << 16) |
         ((unsigned)(c[1] * 255.0f + 0.5f) << 8) | (unsigned)(c[2] * 255.0f + 0.5f);
}

static int compPaletaFilme(const CatItem *c, CorvivaPaleta *p) {
  if (!c) return 0;
  // Mesma escolha do player. Ler o cache por titulo impede que a transicao
  // da Home, a ficha de outro filme ou um canal ao vivo emprestem a cor.
  if (ajustes_cor_logo() && c->logo[0] && corviva_paleta(artehero_logo_sessao(c), p) && p->ok) return 1;
  if (c->backdrop[0] && corviva_paleta(artehero_url(c), p) && p->ok) return 1;
  if (c->logo[0] && corviva_paleta(artehero_logo_sessao(c), p) && p->ok) return 1;
  return c->poster[0] && corviva_paleta(c->poster, p) && p->ok;
}

static const CatItem *compUltimoVisto(void) {
  ProgRegistro ultimos[8];
  int n = prog_ler(ultimos, 8);
  for (int i = 0; i < n; i++) {
    const ProgRegistro *r = &ultimos[i];
    if (r->posSeg <= 0 || !r->contentId[0]) continue;
    int j = cat_indice_por_imdb_tipo(r->contentId, r->tipo);
    return j >= 0 ? cat_item(j) : NULL;
  }
  return NULL;
}

static void companionAcento(CompEstadoTela *st) {
  static CompAcento a;
  static uint64_t sessao;
  static uint32_t consulta;
  static unsigned tinta, marca;
  static int consultou, indicePlayer = -1;
  uint64_t atual = nv_perfil_sessao_ler();
  uint32_t agora = SDL_GetTicks();
  int modo = ajustes_cor_viva();
  if (sessao != atual || a.perfil != st->perfil || a.modo != modo) {
    sessao = atual;
    a = (CompAcento){ .perfil = st->perfil, .modo = modo };
    consultou = 0;
  }
  if (modo == CORVIVA_IMERSIVA) {
    int player = player_tocou_real(NULL);
    int indice = player ? player_indice() : -1;
    // Uma cor em cache e do ultimo visto. Nao a identificar como a paleta
    // do proximo titulo enquanto o player ou a arte ainda estao abrindo.
    if (indice != indicePlayer) {
      if (player) a.temValor = 0;
      indicePlayer = indice;
      consultou = 0;
    }
    if (!player && player_aberto()) return;
    // A paleta ja e a cor final. Reconsultar enquanto a imagem decodifica,
    // sem percorrer o progresso nem fazer conversoes OKLCH a cada quadro.
    if ((player || !a.temValor) &&
        (!consultou || agora - consulta >= (player ? 600u : 5000u))) {
      CorvivaPaleta p;
      consulta = agora;
      consultou = 1;
      if (compPaletaFilme(player ? cat_item(indice) : compUltimoVisto(), &p) &&
          (!a.temValor || a.rgb != compRgb(p.acento))) {
        CorvivaTokens t;
        corviva_tokens(p.acento, &t);
        a.rgb = compRgb(p.acento);
        a.temValor = 1;
        tinta = (t.tintaBranca ? NV_C_ACCENT_INK : NV_C_AJ_FOCO_TINTA) >> 8;  // RRGGBBAA -> RRGGBB
        marca = compRgb(t.marca);
      }
    }
  } else {
    float c[3];
    int seguir = !modo || player_aberto() || detail_aberto();
    ajustes_acento(&c[0], &c[1], &c[2]);
    if (comp_acento_assentar(&a, st->perfil, modo, compRgb(c), seguir, agora)) {
      tinta = ajustes_tinta_sobre_acento();
      ajustes_acento_marca(&c[0], &c[1], &c[2]);
      marca = compRgb(c);
    }
  }
  if (!a.temValor) return;
  st->acentoImersivo = modo == CORVIVA_IMERSIVA;
  snprintf(st->acento, sizeof st->acento, "%06x", a.rgb & 0xffffffu);
  snprintf(st->acentoTinta, sizeof st->acentoTinta, "%06x", tinta & 0xffffffu);
  snprintf(st->acentoMarca, sizeof st->acentoMarca, "%06x", marca & 0xffffffu);
}
