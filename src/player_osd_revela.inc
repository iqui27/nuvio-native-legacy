// Fluxo 11, LCq17 e K9DTW. Os dois arranjos leem os mesmos dados do player.
// As medidas vêm da prancha a 1080p. A faixa da direita nunca cobre o episódio.
#define OSDN_ACAO_D 72.0f
#define OSDN_ACAO_PASSO 92.0f
#define OSDN_INFO_INTERVALO 34.0f
#define OSDN_EP_CY (NV_VTELA_H - 230.0f)
#define OSDN_INFO_MAX 738.0f
#define OSDN_MINI_W 104.0f
#define OSDN_MINI_H 60.0f

typedef struct {
  char acao[160], valor[384];
  GLuint mini;
  int reservarMini;
  float aspecto;
} OsdnLeitura;

static void osdnLegenda(char *s, size_t tam) {
  int i = faixas_legenda_ativa(), n = video_n_legenda();
  const Legenda *ext = i >= n && i >= 0 ? addons_legenda(i - n) : NULL;
  const VideoFaixa *f = i >= 0 && i < n ? video_legenda(i) : NULL;
  const char *ling = ext ? ext->idioma : f ? f->idioma : "";
  if (ling[0] && strcasecmp(ling, "und")) snprintf(s, tam, "%s", i18n(ling_nome(ling)));
  else if (f && f->rotulo[0]) snprintf(s, tam, "%s", f->rotulo);
  else snprintf(s, tam, "%s", i18n(i >= 0 || legenda_ligada_em(legenda_geracao()) ? "Ligada" : "Desligada"));
  if (f && f->tipoLeg == LING_LEG_SDH) metaAdicionar(s, tam, "SDH");
  else if (f && f->tipoLeg == LING_LEG_FORCADA) metaAdicionar(s, tam, i18n("Forçada"));
  else if (f && f->tipoLeg == LING_LEG_LETREIROS) metaAdicionar(s, tam, i18n("Letreiros"));
}

static void osdnLeitura(OsdnLeitura *l, int id, int mini) {
  char tmp[80];
  memset(l, 0, sizeof *l);
  snprintf(l->acao, sizeof l->acao, "%s", i18n(rotuloBotao(id)));
  if (id == PLR_CC) osdnLegenda(l->valor, sizeof l->valor);
  else if (id == PLR_AUDIO) {
    const VideoFaixa *f = video_audio(video_audio_atual());
    metaAdicionar(l->valor, sizeof l->valor, faixas_audio_resumo());
    metaAdicionar(l->valor, sizeof l->valor, video_tem_atmos() ? "Atmos" : f ? audioinfo_canais(f->canais) : "");
    if (!l->valor[0]) metaAdicionar(l->valor, sizeof l->valor, rotuloAudioOsd());
  } else if (id == PLR_OPTIONS) {
    vel_rotulo(tmp, sizeof tmp, player_velocidade_efetiva());
    plrui_decimal(tmp);
    metaAdicionar(l->valor, sizeof l->valor, tmp);
    metaAdicionar(l->valor, sizeof l->valor, i18n(player_aspecto_rotulo(player_aspecto())));
  } else if (id == PLR_FONTES) {
    FormatoMarca img[2];
    int n = formatoImagem(img);
    for (int i = 0; i < n; i++) metaAdicionar(l->valor, sizeof l->valor, marca_formato_nome(img[i]));
    if (!n) {
      const Stream *st = stream_item(stream_atual());
      if (st) metaAdicionar(l->valor, sizeof l->valor, st->provedor);
    }
  } else if (id == PLR_EPISODIOS && epE > 0) {
    int n = 0, tot = 0, pos = 0;
    const CatEp *lista = cat_episodios(idxAtual(), &n);
    for (int k = 0; lista && k < n; k++) {
      const CatEp *e = &lista[k];
      if (e->temporada == epT) { tot++; if (e->episodio <= epE) pos++; }
    }
    if (tot && pos) {
      snprintf(l->valor, sizeof l->valor, i18n("T%d"), epT);
      snprintf(tmp, sizeof tmp, i18n("%d de %d"), pos, tot);
      metaAdicionar(l->valor, sizeof l->valor, tmp);
    } else snprintf(l->valor, sizeof l->valor, i18n("T%d E%d"), epT, epE);
  } else if (id == PLR_PROXIMO) {
    const CatEp *e = player_proximo_episodio();
    if (!e) snprintf(l->valor, sizeof l->valor, "%s",
                     cat_n_episodios(idxAtual()) > 0 ? i18n("Fim da temporada") : i18n("Indisponível"));
    else {
      snprintf(tmp, sizeof tmp, i18n("T%d E%d"), e->temporada, e->episodio);
      snprintf(l->acao, sizeof l->acao, "%s", i18n("A seguir"));
      if (e->nome[0]) metaAdicionar(l->acao, sizeof l->acao, tmp);
      snprintf(l->valor, sizeof l->valor, "%s", e->nome[0] ? e->nome : tmp);
      if (mini && e->thumb[0]) {
        l->mini = tex_obter_larg_qualquer(e->thumb, 480);
        // O título mantém a posição enquanto a miniatura chega.
        l->reservarMini = l->mini || !tex_falhou(e->thumb);
        if (l->mini) l->aspecto = tex_aspecto(e->thumb);
      }
    }
  } else if (id == PLR_PARTE_ANT || id == PLR_PARTE_PROX) {
    metaAdicionar(l->valor, sizeof l->valor, partesRotulo());
  }
}

static float osdnLargInfo(void) {
  return fminf(OSDN_INFO_MAX, NV_VTELA_W * 0.5f - OSDN_MARGEM - OSDN_INFO_INTERVALO);
}

static void osdnInformacao(int id, int n, int esq, float dy, float a) {
  int acima = ajustes_player_info_acima() || osdnVar != 0;
  float borda = OSDN_MARGEM + (n - 1) * OSDN_ACAO_PASSO + OSDN_ACAO_D + OSDN_INFO_INTERVALO;
  float max = acima ? osdnLargInfo() : fminf(OSDN_INFO_MAX, NV_VTELA_W - borda - OSDN_MARGEM);
  int dir = acima || !esq;
  float x = acima ? NV_VTELA_W - OSDN_MARGEM : esq ? borda : NV_VTELA_W - borda;
  float y = (acima ? OSDN_EP_CY : OSDN_BTN_CY) + dy;
  OsdnLeitura l;
  osdnLeitura(&l, id, !acima && max >= 480.0f);
  if (l.reservarMini) {
    GfxRect r = {dir ? x - OSDN_MINI_W : x, y - OSDN_MINI_H * 0.5f, OSDN_MINI_W, OSDN_MINI_H};
    if (l.mini) {
      float ant = gfx_tex_aspect_atual;
      gfx_tex_aspect_atual = l.aspecto;
      gfx_rect(r, l.mini, GFX_ARTE_M6, 0, 0, 0, 10.0f / OSDN_MINI_H, 1, 1, 1, a);
      gfx_tex_aspect_atual = ant;
    } else {
      gfx_cor(r, 10.0f / OSDN_MINI_H, GFX_TOK_RGB(NV_C_GLASS_FG), 0.08f * a);
    }
    max -= OSDN_MINI_W + 18.0f;
    x += (dir ? -1 : 1) * (OSDN_MINI_W + 18.0f);
  }
  if (!l.valor[0]) {
    osdnTexto(TXT_PA_GEN, l.acao, x, y, max, dir, a);
    return;
  }
  if (acima && id != PLR_PROXIMO) {
    float wa = (float)txt_largura(TXT_V2_LN, l.acao), wv = (float)txt_largura(TXT_PA_GEN, l.valor);
    if (wa + 33.0f + wv <= max) {
      osdnTexto(TXT_V2_LN, l.acao, x - wv - 33.0f, y, wa, 1, plrui_apoio(0.86f) * a);
      gfx_cor((GfxRect){x - wv - 17.0f, y - 11.0f, 1, 22}, 0, GFX_TOK_RGB(NV_C_GLASS_FG), 0.37f * a);
      osdnTexto(TXT_PA_GEN, l.valor, x, y, wv, 1, a);
      return;
    }
  }
  // Duas linhas também quando a tradução não cabe na linha do episódio.
  if (acima) y -= 15.0f;
  osdnTexto(TXT_G22M, l.acao, x, y - 18.0f, max, dir, plrui_apoio(0.81f) * a);
  osdnTexto(id == PLR_PROXIMO ? TXT_PA_GEN : TXT_VOD_29B, l.valor, x, y + 15.0f, max, dir, a);
}

// Revela deixa os três atalhos da ponta imóveis. Só os demais entram,
// de dentro para fora. A área do ponteiro não acompanha a mola da Lente.
static const char *osdnNomeSimbolo(int id, int cheio_) {
  switch (id) {
    case PLR_OPTIONS:   return cheio_ ? "pl_revela-sliders-f" : "pl_revela-sliders";
    case PLR_FONTES:    return cheio_ ? "pl_revela-layers-f" : "pl_revela-layers";
    case PLR_EPISODIOS: return cheio_ ? "pl_revela-episodes-f" : "pl_revela-episodes";
    case PLR_CC:        return cheio_ ? "pl_revela-captions-f" : "pl_revela-captions";
    case PLR_AUDIO:     return cheio_ ? "pl_revela-audio-f" : "pl_revela-audio";
    case PLR_PROXIMO:   return cheio_ ? "pl_revela-next-f" : "pl_revela-next";
    default:            return iconeBotao(id);
  }
}

static void osdnCaminho(const char *nome, char *caminho, unsigned n) {
  char rel[96];
  snprintf(rel, sizeof rel, "icones/%s.png", nome);
  gfx_arte_caminho(rel, caminho, n);
}

static const char *osdnSimbolo(int id, int cheio_) {
  const char *nome = osdnNomeSimbolo(id, cheio_);
#ifdef NV_TPK
  // A atualização do núcleo pode manter a arte do TPK anterior. Confira
  // cada arquivo uma única vez e use o ícone instalado se faltar o novo.
  static signed char existe[PLR_NBTNS][2];
  if (id >= 0 && id < PLR_NBTNS && !strncmp(nome, "pl_revela-", 10)) {
    signed char *estado = &existe[id][!!cheio_];
    if (!*estado) {
      char caminho[640];
      osdnCaminho(nome, caminho, sizeof caminho);
      FILE *f = fopen(caminho, "rb");
      *estado = f ? 1 : -1;
      if (f) fclose(f);
    }
    if (*estado < 0) return iconeBotao(id);
  }
#endif
  return nome;
}

// Peça os dois estados ao cache enquanto a barra entra. Assim o primeiro
// foco não troca um contorno pronto por um ícone cheio ainda em decodificação.
static void osdnPrepararIcones(int id) {
  if (osdn.pediu[id]) return;
  osdn.pediu[id] = 1;
  for (int cheio_ = 0; cheio_ <= 1; cheio_++) {
    char caminho[640];
    osdnCaminho(osdnSimbolo(id, cheio_), caminho, sizeof caminho);
    tex_obter_larg(caminho, 43);
  }
}

static GfxRect osdnCaixaAcao(int pos, int n, int esq) {
  float x = esq ? OSDN_MARGEM + pos * OSDN_ACAO_PASSO
                : NV_VTELA_W - OSDN_MARGEM - OSDN_ACAO_D - (n - 1 - pos) * OSDN_ACAO_PASSO;
  return (GfxRect){x, OSDN_BTN_CY - OSDN_ACAO_D * 0.5f, OSDN_ACAO_D, OSDN_ACAO_D};
}

static GfxRect osdnDisco(float cx, float cy, float d) {
  return (GfxRect){cx - d * 0.5f, cy - d * 0.5f, d, d};
}

static void osdnLente(int id, float cx, float f, float pressionado, int habilitada, int red, float a) {
  float z = 1.0f - (red ? 0 : 0.06f * pressionado);
  float d = OSDN_ACAO_D * z, cy = OSDN_BTN_CY;
  float luz = red ? f : fminf(1, f * 1.15f);
  float ic = 39.0f * z * (red ? 1 : 1 + 0.10f * f);
  GfxRect base = osdnDisco(cx, cy, d);
  GfxRect simbolo = osdnDisco(cx, cy, ic);
  unsigned tinta = movfoco_tinta(f, 1);
  if (!habilitada) a *= 0.45f + 0.55f * f;
  if (f < 0.996f) {
    float repouso = (1 - f) * a;
    plr_botao_repouso(base, repouso);
    movfoco_fio(base, 0.17f, repouso);
  }
  if (luz > 0.004f) {
    float diam = red ? d : d * (0.8f + 0.2f * f);
    movfoco_acetinado(osdnDisco(cx, cy, diam), 0, 1, a * luz);
  }
  // As duas poses já estão no cache. Cruze somente enquanto o foco muda.
  float cheio = anim_suave(anim_clamp((f - 0.25f) * 2, 0, 1));
  const char *linha = osdnSimbolo(id, 0), *solido = osdnSimbolo(id, 1);
  if (cheio < 1) {
    GfxRect sombra = simbolo;
    sombra.y += 1.5f;
    gfx_icone(sombra, linha, 0, 0, 0, a * 0.45f * (1 - cheio));
  }
  float tintaA = a * (habilitada ? 1.0f : 0.58f);
  if (cheio > 0 && cheio < 1 && !strcmp(linha, solido)) cheio = 1;
  if (cheio < 1) gfx_icone(simbolo, linha, GFX_TOK_RGB(tinta), tintaA * (1 - cheio));
  if (cheio > 0) gfx_icone(simbolo, solido, GFX_TOK_RGB(tinta), tintaA * cheio);
}

static void osdnRevelar(Uint32 agora, float dt, float a) {
  PlrAcao itens[PLR_NBTNS];
  int esq = ajustes_player_botoes_esquerda(), n = transporteAcoes(itens);
  int red = playerAnimReduzida(), aberto_ = !barraFoco && !capFoco && !scrubbing && !skipFoco;
  int foco = aberto_ ? botao : -1, ptr = visivel && ponteiroNoTransporte() && a > 0.3f;
  if (foco != osdn.botao) {
    osdn.toque = (OsdnM){0};
    if (osdn.botao < 0) osdn.abriu = agora;
    osdn.anterior = osdn.botao;
    osdn.saida = foco < 0 && barraFoco ? 1.0f : 0.0f;
    osdn.infoA = red || (osdn.botao >= 0 && agora - osdn.trocou < 95) ? 1 : 0;
    osdn.trocou = agora;
    osdn.botao = foco;
  }
  int press = osdnPressao && osdnPressionado == foco && agora - osdnPressao < 90;
  if (red || !aberto_) osdn.toque = (OsdnM){0};
  else osdnMola(&osdn.toque.x, &osdn.toque.v, press, dt, press ? 70 : 24, press ? 1 : 0.8f);
  for (int k = 0; k < n; k++) {
    int id = itens[k].id, on = id == foco, ordem = (esq ? k : n - 1 - k) - 3;
    GfxRect r = osdnCaixaAcao(k, n, esq);
    float cx = r.x + r.w * 0.5f, alfa = a;
    OsdnM *m = &osdn.foco[id];
    osdnPrepararIcones(id);
    if (ordem >= 0) {
      float *extra = &osdn.extra[id];
      if (!aberto_) *extra = passoFadeReduzido(*extra, 0, dt);
      else if (on || red) *extra = 1;
      else {
        float ms = (float)(agora - osdn.abriu) - 34.0f * ordem;
        float t = 1.0f - fmaxf(*extra, anim_clamp(ms / 220.0f, 0, 1));
        cx += (esq ? -22.0f : 22.0f) * t * t * t;
        *extra = fmaxf(*extra, anim_clamp(ms / 150.0f, 0, 1));
      }
      if (*extra <= 0.004f) { *m = (OsdnM){0}; continue; }
      alfa *= *extra;
    }
    if (red) { m->x = (float)on; m->v = 0; }
    else osdnMola(&m->x, &m->v, on, dt, on ? 32 : 38, 1);
    osdnLente(id, cx, anim_clamp(m->x, 0, 1), on ? osdn.toque.x : 0, itens[k].habilitada, red, alfa);
    if (ptr && (ordem < 0 || aberto_) && alfa > 0.3f) {
      ponteiro_alvo(r.x, r.y, r.w, r.h, transporteFocavel(itens[k]) ? ponteiroBotao : NULL,
                    itens[k].habilitada ? ponteiroAtivarBotao : ponteiroBotaoInativo, id, 0);
    }
  }
  if (!aberto_ && n > 3 && !capFoco && !scrubbing && !skipFoco) {
    GfxRect ultimo = osdnCaixaAcao(esq ? 2 : n - 3, n, esq);
    float x = esq ? ultimo.x + ultimo.w + 7.0f : ultimo.x - 65.0f;
    float seta = fmaxf(0, 1 - 2 * osdn.extra[itens[esq ? 3 : n - 4].id]);
    gfx_icone(osdnDisco(x + 29.0f, OSDN_BTN_CY, 30.0f), "pl_chevron-down", GFX_TOK_RGB(NV_C_GLASS_FG), 0.94f * a * seta);
    if (ptr && seta > 0.3f) ponteiro_alvo(x, OSDN_BTN_CY - 33.0f, 58.0f, 66.0f, NULL, ponteiroRevelar, 0, 0);
  }
  if (foco >= 0) {
    osdn.infoA = red ? 1.0f : fminf(1, osdn.infoA + dt / 0.165f);
    float t = 1.0f - osdn.infoA;
    osdnInformacao(foco, n, esq, 6.0f * t * t * t, a * (1.0f - 0.42f * t * t * t));
  } else if (osdn.saida > 0) {
    // Acima, a informação sai na primeira metade e o capítulo entra na segunda.
    osdn.saida = passoFadeReduzido(osdn.saida, 0, dt);
    float info = ajustes_player_info_acima() ? 2 * osdn.saida - 1 : osdn.saida;
    if (info > 0) osdnInformacao(osdn.anterior, n, esq, 0, a * info);
  }
}
