// INFORMACOES DE REPRODUCAO NO PLAYER DA TV (Fluxo 11, 27/12/2026). Incluido por playinfo.c.
// Os mesmos dados do cartao de sempre, na folha que nasce da Ilha: a taxa do ultimo minuto num
// grafico, a folga do buffer e os quadros perdidos em cartoes, o resto em linhas. O que o
// aparelho nao informa nao ganha linha vazia.
#define PTV_N 44
static struct {
  int v[PTV_N], n, medido;      // o anel: v[n-1] e o mais novo
  Uint32 em, t; FtvMola f; void (*volta)(void);
} ptv;
static int ptvLigada(void) { return player_aberto() && player_osd_novo() && layout_tv_ativo(); }
// Uma amostra por segundo com o player aberto, para a folha ja abrir com historia.
static void ptvAmostrar(Uint32 agora) {
  VideoInfo in; int est, k, med = 0;
  if (ptv.em && agora - ptv.em < 1000u) return;
  ptv.em = agora;
  video_informacoes(&in);
  if (in.kbps > 0) { k = in.kbps; med = 1; } else k = estatvivo_kbps(&est);
  if (med != ptv.medido) { ptv.n = 0; ptv.medido = med; }   // sao medidas diferentes: nao se misturam
  if (k < 0) return;
  if (ptv.n == PTV_N) { memmove(ptv.v, ptv.v + 1, sizeof ptv.v - sizeof ptv.v[0]); ptv.n--; }
  ptv.v[ptv.n++] = k;
}
// O nome por extenso: "AAC 2.0 · Ingles", nunca "aac · 2 ch · eng".
static void ptvAudio(char *b, size_t n) {
  const VideoFaixa *f = video_audio(video_audio_atual()); const char *c, *h, *i;
  if (!f) return;
  c = audioinfo_codec(f->codec); h = audioinfo_canais(f->canais); i = f->idioma[0] && strcasecmp(f->idioma, "und") ? i18n(ling_nome(f->idioma)) : "";
  if (!c[0]) c = f->codec;
  snprintf(b, n, "%s%s%s%s%s", video_tem_atmos() ? "Dolby Atmos" : c, h[0] ? " " : "", h, i[0] ? "  \xc2\xb7  " : "", i);
}
static void ptvLegenda(char *b, size_t n) {
  int at = faixas_legenda_ativa(), fora = faixas_legenda_externa_id()[0] != 0; const VideoFaixa *f = video_legenda(at); const Legenda *s;
  if (at < 0 && !fora) return;
  if (fora) { s = addons_legenda(at - video_n_legenda()); if (s) snprintf(b, n, "%s  \xc2\xb7  %s", i18n(ling_nome(s->idioma)), s->provedor[0] ? s->provedor : i18n("Legenda externa")); }
  else if (f && f->idioma[0] && strcasecmp(f->idioma, "und")) snprintf(b, n, "%s  \xc2\xb7  %s", i18n(ling_nome(f->idioma)), i18n("Embutida"));
}
typedef struct { const char *rot; char val[256]; } PtvLinha;
static int ptvLinhas(PtvLinha *l) {
  static const struct { int id; const char *rot; } D[] = { { PI_MODE, "Modo" }, { PI_SOURCE, "Fonte" }, { PI_RESOLUTION, "Resolução" }, { PI_CODEC, "Codec de vídeo" },
    { PI_BITRATE, "Taxa de vídeo" }, { PI_AUDIO, "Áudio" }, { PI_SUBTITLE, "Legenda" }, { PI_CONTAINER, "Contêiner" }, { PI_FILE, "Arquivo" }, { PI_PEERS, "Pares P2P" }, { PI_DOWNLOAD, "Baixando" } };
  int n = 0;
#define TEM(i) (model.value[i][0] && strcmp(model.value[i], "—"))
  for (size_t i = 0; i < sizeof D / sizeof *D; i++) {
    int id = D[i].id, par = id == PI_RESOLUTION ? PI_FPS : id == PI_CODEC ? PI_HDR : -1;
    if (id == PI_BITRATE && ptv.medido) continue;   // ja esta no grafico
    if (id >= PI_PEERS && !model.p2p) continue;
    if (!TEM(id) && (par < 0 || !TEM(par))) continue;
    l[n].rot = D[i].rot;
    snprintf(l[n].val, sizeof l[n].val, "%s%s%s", TEM(id) ? model.value[id] : "", par >= 0 && TEM(id) && TEM(par) ? "  \xc2\xb7  " : "", par >= 0 && TEM(par) ? model.value[par] : "");
    if (id == PI_AUDIO) ptvAudio(l[n].val, sizeof l[n].val);
    else if (id == PI_SUBTITLE) ptvLegenda(l[n].val, sizeof l[n].val);
    if (id == PI_CODEC && !TEM(id)) l[n].rot = "HDR";   // sem o codec, sobra so a faixa dinamica
    plrui_decimal(l[n].val);
    n++;
  }
#undef TEM
  return n;
}
static float ptvAltura(void) { PtvLinha l[PI_N]; return 12 + 188 + 12 + 100 + 22 + 42.0f * ptvLinhas(l) + 14 + 64 + 24; }
static void ptvFechar(int voltar) { void (*v)(void) = ptv.volta; opened = 0; ptv.volta = NULL; if (voltar && v) v(); }
static void ptvEstat(void) {
  int on = estatvivo_aberto() || estatvivo_fixado();
  if (on) { estatvivo_fechar(); return; }
  ptvFechar(0); estatvivo_abrir();
}
static int ptvTecla(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  if (nv_tecla_voltar(e)) { if (!e->key.repeat) ptvFechar(1); }
  else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && !e->key.repeat) ptvEstat();
  return 1;
}
static void ptvPtFora(int a, int b) { (void)a; (void)b; ptvFechar(1); }
static void ptvPtEstat(int a, int b) { (void)a; (void)b; ptvEstat(); }
static void corpoPlayinfoTv(GfxRect c, float a, void *u) {
  PtvLinha l[PI_N]; int n = ptvLinhas(l), est = 0, max = 1, at; float X = c.x + c.w - 760, y = c.y + 12, dt, fase; Uint32 t = SDL_GetTicks(); char b[96], v[32]; GfxRect r;
  char sep = idioma_ponto_decimal(ajustes_idioma()) ? '.' : ',';
  (void)u;
  if (a < .01f) return;
  dt = ptv.t && t - ptv.t < 200 ? (t - ptv.t) / 1000.0f : .016f; if (dt > .05f) dt = .05f; ptv.t = t;
  if (opened && a > .5f && ponteiro_ativo()) { ponteiro_camada(); ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ptvPtFora, 0, 0); ponteiro_alvo(c.x, c.y - 64, c.w, c.h + 64, NULL, NULL, 0, 0); }
  // 1. a taxa: o numero de agora e o ultimo minuto
  r = (GfxRect){ X + 28, y, 704, 188 }; ftv_cartao(r, 24, 0, 0, a);
  at = ptv.n ? ptv.v[ptv.n - 1] : -1; if (!ptv.medido) estatvivo_kbps(&est);
  ftv_texto(TXT_G22M, i18n(ptv.medido ? "Taxa de vídeo" : "Velocidade"), r.x + 24, r.y + 37, 250, 0, 0, .66f, a);
  if (at >= 0) { ev_fmt_mbps(v, sizeof v, at, sep); snprintf(b, sizeof b, "%s%s Mbps", est ? "\xe2\x89\x88 " : "", v); } else snprintf(b, sizeof b, "—");
  ftv_texto(TXT_PAPEL_DISPLAY, b, r.x + 24, r.y + 79, 256, 0, 0, 1, a);
  ftv_texto(TXT_G22M, i18n("Último minuto"), r.x + 24, r.y + 122, 250, 0, 0, .66f, a);
  for (int i = 0; i < ptv.n; i++) if (ptv.v[i] > max) max = ptv.v[i];
  fase = ajustes_animacoes_reduzidas() ? 1.0f : anim_suave(anim_clamp((t - ptv.em) / 420.0f, 0, 1));   // a barra nova entra pela direita e empurra as outras
  { GfxRecorteAnt rec = gfx_recorte_dentro(r.x + 290, r.y + 30, 392, 130);
    static float topo; topo = topo > 1 ? anim_mola(topo, (float)max, dt, 6.0f) : (float)max;
    for (int i = 0; i < PTV_N; i++) {
      int k = i - (PTV_N - ptv.n); float bx = r.x + 290 + i * 8.93f + 8.93f * (1 - fase), h = k < 0 ? 5 : fmaxf(5, 112.0f * ptv.v[k] / topo), ult = i == PTV_N - 1;
      if (h > 122) h = 122;
      gfx_cor((GfxRect){ bx, r.y + 152 - h, 5, h }, 2.5f / h, 1, 1, 1, a * (k < 0 ? .10f : ult ? 1.0f : .34f + .40f * i / PTV_N));
    }
    gfx_recorte_voltar(rec); }
  y += 200;
  // 2. a folga e o que se perdeu
  { int dois = strcmp(model.value[PI_DROPPED], "—") != 0;
    for (int i = 0; i < 1 + dois; i++) {
      r = (GfxRect){ X + 28 + 358 * i, y, dois ? 346 : 704, 100 }; ftv_cartao(r, 24, 0, 0, a);
      ftv_texto(TXT_G22M, i18n(i ? "Quadros perdidos" : "Buffer à frente"), r.x + 22, r.y + 32, 300, 0, 0, .66f, a);
      snprintf(b, sizeof b, "%s", model.value[i ? PI_DROPPED : PI_BUFFER]); plrui_decimal(b);
      ftv_texto(TXT_V2_LN_B, b, r.x + 22, r.y + 66, 300, 0, 0, 1, a);
    } }
  y += 122;
  // 3. o resto, em pares
  for (int i = 0; i < n; i++, y += 42) {
    ftv_texto(TXT_G22M, i18n(l[i].rot), X + 50, y + 16, 190, 0, 0, .66f, a);
    ftv_texto(TXT_G23B, l[i].val, X + 250, y + 16, 460, 0, 0, 1, a);
  }
  y += 6; gfx_cor((GfxRect){ X + 36, y, 688, 1 }, 0, 1, 1, 1, .08f * a); y += 8;
  r = (GfxRect){ X + 28, y, 704, 64 }; ftv_foco(&ptv.f, 1, dt);
  if (opened && a > .5f && ponteiro_ativo()) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, ptvPtEstat, 0, 0);
  ftv_item_ini(r, ptv.f.x); ftv_linha(r, 24, ptv.f.x, a);
  ftv_icone("aj_gauge", r.x + 22, r.y + 32, 28, ptv.f.x, 1, a);
  ftv_texto(TXT_V2_LN, i18n("Estatísticas na tela"), r.x + 72, r.y + 32, 400, 0, ptv.f.x, 1, a);
  ftv_icone("pl_chevron-right", r.x + r.w - 46, r.y + 32, 24, ptv.f.x, .66f, a);
  ftv_texto(TXT_G22M, i18n(estatvivo_aberto() || estatvivo_fixado() ? "Ligado" : "Desligado"), r.x + r.w - 60, r.y + 32, 200, 1, ptv.f.x, .66f, a);
  ftv_item_fim();
}
void playinfo_ilha(Uint32 agora) {
  PlrIlhaPedido p;
  if (!player_aberto()) { memset(&ptv, 0, sizeof ptv); return; }
  if (!ptvLigada()) return;
  ptvAmostrar(agora);
  if (!opened) return;
  coletar(agora);
  memset(&p, 0, sizeof p);
  p.direita = i18n("Informações de reprodução"); p.cabFontes = 1; p.semFim = 1; p.aberta = 1; p.video = 1;
  p.w = 760; p.h = ptvAltura(); p.corpo = corpoPlayinfoTv;
  plrilha_pedir(&p);
}
void playinfo_abrir_de(void (*volta)(void)) { playinfo_open(); ptv.volta = volta; }
