static void compCopiar(char *dst, size_t n, const char *src) {
  size_t k;
  if (!dst || n == 0) return;
  if (!src) { dst[0] = '\0'; return; }
  k = strlen(src);
  if (k >= n) {
    k = n - 1;
    while (k && (((unsigned char)src[k] & 0xc0u) == 0x80u)) --k;
  }
  memcpy(dst, src, k);
  dst[k] = '\0';
}

static int compIgualSemCaso(const char *a, const char *b) {
  unsigned char ca, cb;
  if (!a || !b) return 0;
  while (*a && *b) {
    ca = (unsigned char)*a++;
    cb = (unsigned char)*b++;
    if (ca >= 'A' && ca <= 'Z') ca += 'a' - 'A';
    if (cb >= 'A' && cb <= 'Z') cb += 'a' - 'A';
    if (ca != cb) return 0;
  }
  return *a == *b;
}

// O celular envia o rótulo exibido (limitado a COMP_TRACK_MAX) ou, em
// versões antigas, a sigla do idioma. Nunca confundir "Português" com
// "Português SDH", nem trocar para a próxima se uma faixa saiu da lista.
static int compFaixaConfere(const char *valor, const char *rotulo, const char *idioma, int porIdioma) {
  if (porIdioma) return compIgualSemCaso(idioma, valor);
  char item[COMP_TRACK_MAX];
  compCopiar(item, sizeof item, rotulo[0] ? rotulo : idioma);
  return compIgualSemCaso(item, valor);
}

static void compTrocarLegenda(const char *valor) {
  int nEmb, nExt, tot, prox = -2, i;
  Legenda selecionada;
  if (!player_aberto() || !player_com_video()) return;
  nEmb = video_n_legenda();
  nExt = addons_n_legendas();
  tot = nEmb + nExt;

  if (valor && (compIgualSemCaso(valor, "off") || compIgualSemCaso(valor, "desligar") ||
                strcmp(valor, "-1") == 0)) {
    faixas_escolher_embutida(-1);
    player_toast_ex(i18n("Legenda desligada"), 2200u, "aj_captions-off", PLR_TOM_INFO);
    return;
  }

  if (valor && valor[0]) {
    for (int idioma = 0; idioma <= 1 && prox < 0; ++idioma) {
      for (i = 0; i < nEmb && prox < 0; i++) {
        const VideoFaixa *f = video_legenda(i);
        if (f && compFaixaConfere(valor, f->rotulo, f->idioma, idioma)) prox = i;
      }
      for (i = 0; i < nExt && prox < 0; i++) {
        const Legenda *lg = addons_legenda(i);
        if (lg && lg->url[0] && compFaixaConfere(valor, lg->rotulo, lg->idioma, idioma)) {
          // A lista muda enquanto os addons respondem. Conservar a identidade
          // encontrada, sem interpretar o mesmo índice uma segunda vez.
          selecionada = *lg;
          prox = nEmb + i;
        }
      }
    }
    if (prox < 0) return;
  }

  if (prox == -2) {
    int cur = faixas_legenda_ativa();
    prox = (cur < 0) ? 0 : cur + 1;
    if (tot <= 0 || prox >= tot) prox = -1;
  }

  if (prox < 0 || tot <= 0) {
    faixas_escolher_embutida(-1);
    player_toast_ex(i18n("Legenda desligada"), 2200u, "aj_captions-off", PLR_TOM_INFO);
  } else if (prox < nEmb) {
    const VideoFaixa *f = video_legenda(prox);
    faixas_escolher_embutida(prox);
    if (f) player_toast_ex(f->rotulo[0] ? f->rotulo : f->idioma, 2200u, "aj_captions", PLR_TOM_INFO);
  } else {
    const Legenda *lg = valor && valor[0] ? &selecionada : addons_legenda(prox - nEmb);
    if (lg && lg->url[0]) {
      faixas_escolher_externa(lg);
      player_toast_ex(lg->rotulo[0] ? lg->rotulo : lg->idioma, 2200u, "aj_captions", PLR_TOM_INFO);
    }
  }
}

static void compTrocarAudio(const char *valor) {
  int nAud, prox = -1, i;
  if (!player_aberto() || !player_com_video()) return;
  nAud = video_n_audio();
  if (nAud <= 0) return;

  if (valor && valor[0]) {
    for (int idioma = 0; idioma <= 1 && prox < 0; ++idioma) {
      for (i = 0; i < nAud && prox < 0; i++) {
        const VideoFaixa *f = video_audio(i);
        if (f && compFaixaConfere(valor, f->rotulo, f->idioma, idioma)) prox = i;
      }
    }
    if (prox < 0) return;
  }
  if (prox < 0) prox = (video_audio_atual() + 1) % nAud;

  if (prox >= 0 && prox < nAud) {
    const VideoFaixa *af = video_audio(prox);
    legsync_audio_trocou();
    video_escolher_audio(prox);
    if (af) player_toast_ex(af->rotulo[0] ? af->rotulo : af->idioma, 2200u, "aj_audio-lines", PLR_TOM_INFO);
  }
}
