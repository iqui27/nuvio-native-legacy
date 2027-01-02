// EPISODIOS NO PLAYER DA TV (Fluxo 11, 26/12/2026). Incluido por episodios.c. As linhas ficam
// quietas; a que tem foco cresce e mostra foto grande, resumo e quanto falta.
#define EPT_W 760.0f
#define EPT_JANELA 696.0f
static FtvViva epv = { .fechada = 60.0f, .aberta = 188.0f, .vao = 4.0f };
static FtvMola epvAba, epvLuz;
static int epTv(void) { return layout_tv_ativo() && !telefoneui_ativo() && !vmSo && player_visivel() && player_osd_novo() && NV_TELA_W >= 1800.0f; }
static float epTvJanela(void) { float h = ftv_viva_altura(&epv, nLinhas()); return h < 1.0f ? EP_VAZIO : h < EPT_JANELA ? h : EPT_JANELA; }
static float epTvAltura(void) {
  float h = 12.0f + 60.0f + 12.0f + epTvJanela() + 24.0f;
  if (vmAberto) { float m = VM_TOPO_ILHA - 64.0f + menuAltura() + 40.0f; if (m > h) h = m; }
  return h;
}
static void epTvLinha(int i, const CatItem *ci, GfxRect r, float f, float topo, float base, int ptr, float a) {
  const CatEp *ep = epLinha(i);
  float F, luz, cur, com, forca;
  int atual, visto, travQuem[8], travN = 0, travado;
  char num[48], b[200], dur[32];
  const char *arte, *nome;
  if (!ep) return;
  atual = ep->temporada == atualT && ep->episodio == atualE;
  visto = ci ? vistoep_estado(ci->imdb, ep->temporada, ep->episodio) == 1 : 0;
  travado = ci && ci->imdb[0] && travaui_segura(ci->imdb, titulo, ep->temporada, ep->episodio, travQuem, &travN);
  if (ptr) { float t = r.y < topo ? topo : r.y, z = r.y + r.h > base ? base : r.y + r.h; if (z > t) ponteiro_alvo(r.x, t, r.w, z - t, ponteiroEpLinha, NULL, i, 0); }
  ftv_viva_textos(f, &cur, &com);
  luz = anim_clamp(epvLuz.x, 0, 1); F = anim_clamp(f, 0, 1); ftv_viva_luz(r, F * luz, a);
  forca = grupo == 1 && ajustes_player_foco == 2 ? 0.62f + 0.38f * F : 1.0f;   // Discreto: as outras recuam
  snprintf(num, sizeof num, "%d", ep->episodio);
  { char n2[48]; snprintf(n2, sizeof n2, i18n("Episódio %d"), ep->episodio); snprintf(b, sizeof b, "%s", n2); }
  nome = travado ? b : ep->nome[0] ? ep->nome : b;
  // a foto e a mesma, so muda de tamanho
  arte = ep->thumb[0] && !tex_falhou(ep->thumb) ? ep->thumb : ci ? (ci->backdrop[0] ? ci->backdrop : ci->poster) : "";
  { GfxRect p = ftv_mistura((GfxRect){ r.x + 10, r.y + 5, 89, 50 }, (GfxRect){ r.x + 14, r.y + 14, 284, 160 }, F);
    int borra = travado || (ajustes_desfocar_nao_assistidos() && !atual && !visto);
    float raio = 10.0f + 6.0f * F, q = a * forca * (visto && !atual ? 0.55f + 0.45f * F : 1.0f);
    if (borra) { GLuint t = tex_obter_larg_qualquer(arte, 480); if (t) t = gfx_desfocado(t, arte);
      gfx_cor(p, raio / p.h, GFX_TOK_RGB(NV_C_SOLID_INFO), q);
      if (t) { gfx_tex_aspect_atual = tex_aspecto(arte); gfx_rect(p, t, GFX_ARTE_M6, 0, 0, 0, raio / p.h, 1, 1, 1, q); gfx_tex_aspect_atual = 0; } }
    else ftv_foto(p, raio, arte, q);
    if (travado) gfx_icone((GfxRect){ p.x + p.w * .5f - 10, p.y + p.h * .5f - 10, 20, 20 }, "aj_lock", 1, 1, 1, .92f * a);
    else if (com > 0.01f) { char chave[96]; ProgRegistro pr; float k = 0;
      if (atual && player_duracao_seg() > 1.0) k = (float)(player_posicao_seg() / player_duracao_seg());
      else if (ci && !visto) { prog_chave(chave, sizeof chave, ci->imdb, ep->temporada, ep->episodio); if (prog_por_chave(chave, &pr) && pr.durSeg > 1.0) k = (float)(pr.posSeg / pr.durSeg); }
      if (k > 0.005f) { k = anim_clamp(k, 0, 1); gfx_cor((GfxRect){ p.x + 12, p.y + p.h - 16, p.w - 24, 5 }, .5f, 1, 1, 1, .34f * a * com); gfx_cor((GfxRect){ p.x + 12, p.y + p.h - 16, (p.w - 24) * k, 5 }, .5f, 1, 1, 1, a * com); } }
  }
  if (cur > 0.01f) {
    float cy = r.y + 30.0f, q = a * cur * forca, z = visto && !atual ? .62f : 1.0f;
    float x = ftv_viva_texto_x(r, F);
    GfxRecorteAnt texto = gfx_recorte_dentro(r.x, r.y, r.w - 64, r.h);
    ftv_texto(TXT_G22M, num, x, cy, 40, 0, F * luz, .74f * z, q);
    ftv_texto(TXT_V2_LN, nome, x + 34, cy, r.w - 150 - 64, 0, F * luz, z, q);
    gfx_recorte_voltar(texto);
    if (atual) { gfx_sobre_claro = 0; equalizador(r.x + r.w - 40, cy + 7, q); }
    else if (visto) ftv_icone("pl_check", r.x + r.w - 46, cy, 24, 0, .74f, q);
  }
  if (com > 0.01f) {
    float x = r.x + 322, w = r.w - 322 - 22, y = r.y + 34 + 14 * (1 - com), q = a * com, h; char t1[24], t2[24];
    GfxRecorteAnt texto = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
    PLRUI_SOBRE_FOCO(F * luz > .5f);
    gfx_opacidade_grupo = plruiSobre_.opac;   // so a tinta: quem cresce aqui e a propria linha
    desc_duracao_txt(ep->duracao, dur, sizeof dur);
    if (atual && player_duracao_seg() > 1.0) { plrui_tempo(t1, sizeof t1, player_posicao_seg()); plrui_tempo(t2, sizeof t2, player_duracao_seg()); snprintf(b, sizeof b, "E%d \xc2\xb7 %s / %s", ep->episodio, t1, t2); }
    else snprintf(b, sizeof b, "E%d%s%s%s%s", ep->episodio, visto ? " \xc2\xb7 " : "", visto ? i18n("Assistido") : "", dur[0] ? " \xc2\xb7 " : ep->data[0] ? " \xc2\xb7 " : "", dur[0] ? dur : ep->data);
    txt_desenhar_alpha(txt_linha_corta(TXT_G22M, b, 180, 180, 178, 255, w), x, y - 13, q);
    { char tn[160]; if (travado) travaui_esperando(travQuem, travN, tn, sizeof tn); else snprintf(tn, sizeof tn, "%s", nome);
      h = txt_bloco_corta(TXT_G28B, tn[0] ? tn : nome, 243, 242, 239, x, y + 18, w, 34, q, 2); }
    if (!travado && ep->sinopse[0]) sinopse_bloco_corta(TXT_G20M, ep->sinopse, 180, 180, 178, x, y + 24 + h, w, 26, q, h > 40.0f ? 2 : 3);
    gfx_recorte_voltar(texto);
  }
}
static void epTvCorpo(GfxRect c, float a, void *u) {
  (void)u;
  const CatItem *ci; int ptr, n, i, ns = 0, ini, sel = 0; const char *rot[4]; char nomes[4][40];
  GfxRect ilha = { c.x, c.y - 64.0f, c.w, c.h + 64.0f }; float X = c.x + c.w - EPT_W, topo = c.y + 84.0f, jan, dt; static Uint32 t0; Uint32 t = SDL_GetTicks();
  revalidar();
  dt = t0 && t - t0 < 200 ? (float)(t - t0) / 1000.0f : .016f; t0 = t; if (dt > .05f) dt = .05f;
  ci = cat_item(titulo); n = nLinhas(); jan = epTvJanela();
  ptr = aberto && a > .5f && !vmAberto && ponteiro_ativo();
  plrilha_rect(&ilha);
  if (grupo < 0) grupo = 0;
  ini = temporada > 1 ? temporada - 1 : 0; if (ini > nTemporadas() - 4) ini = nTemporadas() - 4; if (ini < 0) ini = 0;
  for (i = ini; i < nTemporadas() && ns < 4; i++) { snprintf(nomes[ns], sizeof nomes[ns], i18n("Temporada %d"), numTemporada(i)); rot[ns] = nomes[ns]; if (i == temporada) sel = ns; ns++; }
  { GfxRect s = { X + 28, c.y + 12, 704, 60 };
    ftv_abas(s, rot, ns, sel, &epvAba, grupo == 0, dt, a);
    if (ptr) for (i = 0; i < ns; i++) { ponteiro_alvo(s.x + s.w / ns * i, s.y, s.w / ns, s.h, NULL, ponteiroEpTemporada, ini + i, 0); ponteiro_alvo_segurar(ponteiroEpTemporada); } }
  ftv_viva_passo(&epv, titulo * 1000 + temporada, n, foco < n ? foco : n - 1, jan);
  ftv_foco(&epvLuz, grupo == 1, dt);
  { GfxRecorteAnt rec = gfx_recorte_dentro(c.x, topo - 2, c.w, jan + 4);
    for (int pass = 0; pass < 2; pass++) for (i = 0; i < n && i < FTV_LV_MAX; i++) {   // a que cresce por cima
      float h, y; int viva = epv.f[i] > 0.02f;
      if (viva != pass) continue;
      y = topo + ftv_viva_y(&epv, i, &h);
      if (y + h < topo - 4 || y > topo + jan + 4) continue;
      epTvLinha(i, ci, (GfxRect){ X + 28, y, 704, h }, epv.f[i], topo, topo + jan, ptr, a);
    }
    if (!n) txt_bloco(TXT_ILHA_TEXTO, desc_episodios_carregando(titulo) ? "Carregando episódios…" : "Episódios indisponíveis. Selecione a temporada e pressione OK para tentar novamente.", 196, 198, 204, X + 44, topo + 12, 672, 30, a, 3);
    gfx_recorte_voltar(rec); }
  if (!vmSo) menuDesenhar(ilha, a);
}
