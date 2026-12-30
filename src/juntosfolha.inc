// A FOLHA DA SALA (prancha «Folha da sala · movimento», docs/motion/folha-sala.html):
// uma casca so, que nasce da pilula em repouso e muda de altura. Ajustes, Fontes,
// Espera e Controle sao paginas da mesma Ilha; a hora e o avatar nao saem do lugar.
enum { FS_AJUSTES, FS_ESPERA, FS_CONTROLE };
static int fsPag, fsFoco, fsFocoAj;
static float fsW, fsWv, fsH, fsHv, fsA, fsAv, fsArco, fsArcoV;
static Uint32 fsEm, fsVoltaEm;
static MovFoco fsMov;
static const int FS_SEG[3] = { 10, 20, 60 };

static int fsAberta(void) { return f10.camada == F10_CAM_AJUSTES && !f10.cinemaAtivo && !f10.countdown.active; }
static int plFsViva(void) { return fsAberta() || fsW > ilhaCompactaW() + 6 || fsH > 67; }
static void fsIr(int pag, int foco) {
  fsPag = pag; fsFoco = foco; fsVoltaEm = 0;
  if (pag == FS_AJUSTES) {
    F10FocusItem itens[6];
    int n = f10s_ajustes_build_items(&f10, itens);
    if (foco < 0 || foco >= n || !itens[foco].enabled) {
      fsFoco = 0;
      while (fsFoco < n && !itens[fsFoco].enabled) fsFoco++;
    }
  }
  fsEm = agoraUlt ? agoraUlt : 1;
  if (pag == FS_ESPERA) { fsArco = 0; fsArcoV = 0; }
}
static int fsItens(const JsMotor *m) {
  (void)m;
  if (fsPag == FS_AJUSTES) {
    F10FocusItem it[6];
    return f10s_ajustes_build_items(&f10, it);
  }
  return fsPag == FS_ESPERA ? 3 : 2;
}
static int fsHabilitado(int i) {
  F10FocusItem it[6];
  int n;
  if (fsPag != FS_AJUSTES) return 1;
  n = f10s_ajustes_build_items(&f10, it);
  return i >= 0 && i < n && it[i].enabled;
}
static void fsVoltar(void) { fsIr(FS_AJUSTES, fsFocoAj); }
static void fsOk(void) {
  const JsMotor *m = juntos_motor();
  if (!m) return;
  if (fsPag == FS_AJUSTES) {
    F10FocusItem it[6];
    int n = f10s_ajustes_build_items(&f10, it);
    int act;
    if (fsFoco < 0 || fsFoco >= n || !it[fsFoco].enabled) return;
    act = it[fsFoco].action_id;
    fsFocoAj = fsFoco;
    if (act == F10_ACT_ESPERA_CHEGADA) fsIr(FS_ESPERA, m->sala.espera == 10 ? 0 : m->sala.espera == 60 ? 2 : 1);
    else if (act == F10_ACT_CONTROLE) fsIr(FS_CONTROLE, m->sala.controleAnf ? 1 : 0);
    else {
      f10_focus_capture(&f10.focoAjustes, it, n, fsFoco);
      f10s_executar_ajustes_ok(&f10, m, f10AgoraMs());
      if (f10.pediuEscolherFilme) f10.escolhendoFilme = 1;
    }
  } else {
    int r = fsPag == FS_ESPERA ? juntos_definir_espera(FS_SEG[fsFoco])
                               : juntos_controle_anfitriao(fsFoco == 1);
    if (r == 1) fsVoltaEm = agoraUlt ? agoraUlt : 1;
  }
}
// 1 = a tecla foi da folha. Voltar na primeira pagina fica com a sala (fecha).
static int fsTecla(const SDL_Event *e, SDL_Keycode k, int voltar, int ok) {
  const int n = fsItens(juntos_motor()), vert = fsPag == FS_AJUSTES;
  if (voltar) {
    if (fsPag == FS_AJUSTES) return 0;
    if (e->type == SDL_KEYDOWN) fsVoltar();
    return 1;
  }
  if (e->type != SDL_KEYDOWN) return 1;
  int d = vert ? (k == SDLK_DOWN) - (k == SDLK_UP) : (k == SDLK_RIGHT) - (k == SDLK_LEFT);
  if (d) {
    int alvo = fsFoco + d;
    while (alvo >= 0 && alvo < n && !fsHabilitado(alvo)) alvo += d;
    if (alvo >= 0 && alvo < n) fsFoco = alvo; else movfoco_borda(&fsMov, d);
  } else if (ok && !e->key.repeat) fsOk();
  return 1;
}
static void fsPont(int i, int b) { (void)b; if (fsAberta() && fsHabilitado(i)) fsFoco = i; }
static void fsPontOk(int i, int b) { (void)b; if (fsAberta() && fsHabilitado(i)) { fsFoco = i; fsOk(); } }
static float fsAltura(const JsMotor *m) {
  return fsPag == FS_AJUSTES ? 76 + fsItens(m) * 64.0f + 20 : fsPag == FS_ESPERA ? 488 : 384;
}
static void fsPasso(float dt) {
  const int aberta = fsAberta();
  static int antes;
  const JsMotor *m = juntos_motor();
  if (aberta && !antes) { fsIr(FS_AJUSTES, 0); fsW = ilhaCompactaW(); fsH = 64; fsWv = fsHv = 0; }
  antes = aberta;
  fsW = mov_mola_assenta(&fsWv, fsW ? fsW : ilhaCompactaW(), aberta ? 640 : ilhaCompactaW(), dt, aberta ? 16 : 24, aberta ? 0.84f : 1);
  fsH = mov_mola_assenta(&fsHv, fsH ? fsH : 64, aberta ? fsAltura(m) : 64, dt, aberta ? 16 : 24, aberta ? 0.86f : 1);
  fsA = mov_mola_assenta(&fsAv, fsA, aberta, dt, aberta ? 15 : 30, 1);
  fsArco = mov_mola_assenta(&fsArcoV, fsArco, aberta && fsPag == FS_ESPERA ? FS_SEG[fsFoco] / 60.0f : 0, dt, 13, 0.86f);
  movfoco_passo(&fsMov, aberta ? fsFoco : -1, okLobby, dt);
  if (fsVoltaEm && plSeg(fsVoltaEm) > (fsPag == FS_CONTROLE ? 0.75f : 0.55f)) fsVoltar();
}
// Linha da folha: em foco fica branca, com a letra escura.
static void fsLinha(GfxRect r, int i, const char *icone, const char *rot, const char *val,
                    int interruptor, int ligado, int desab, float a) {
  const float f = anim_clamp(fsMov.x[i], 0, 1);
  const unsigned tinta = f > 0.5f ? NV_C_GLASS_BG : NV_C_GLASS_FG;
  GfxTransforma ant = movfoco_ini(r, movfoco_pose_faixa(&fsMov, i, 1.0f, 0, fsItens(juntos_motor()) - 1));
  float vw = interruptor ? 96.0f : val && val[0] ? fminf(txt_largura(TXT_PAPEL_BODY, val), 270) : 0;
  const float conteudoA = desab ? a * 0.52f : a;
  if (f > 0.01f) {
    gfx_sombra_caixa(r, 18, 0, 8, 22, movfoco_cor(0, 0, 0, 0.40f * f * a));
    movfoco_volume_raio(r, 18, 0.975f, 0.98f, 0.985f, plSeg(fsEm), f * a);
  }
  { float cr, cg, cb, ca; unpackTok(tinta, &cr, &cg, &cb, &ca);
    movfoco_icone((GfxRect){ r.x + 16, r.y + (r.h - 24) * 0.5f, 24, 24 }, icone, cr, cg, cb, conteudoA, fsMov.k[i], 0); }
  textoTok(TXT_PAPEL_BODY_L_STRONG, rot, r.x + 54, r.y + (r.h - 28) * 0.5f, tinta, conteudoA, r.w - 80 - vw);
  if (interruptor) f10s_desenhar_switch(r.x + r.w - 80.0f, r.y + 12.0f, ligado, f10s_vidro(&f10), f, desab, a);
  else if (vw > 0) textoTok(TXT_PAPEL_BODY, val, r.x + r.w - 16 - vw, r.y + (r.h - 24) * 0.5f, tinta, conteudoA * 0.68f, 270);
  movfoco_fim(ant);
}
#define FS_ITEM(i_, cy_) PL_ITEM(plForma(plSeg(fsEm) - 0.09f - (i_) * 0.045f, 15, 1) * fsA, 1552, (cy_))
static void fsDesenhar(void) {
  const JsMotor *m = juntos_motor();
  const float x = 1872 - fsW, bx = 1264, a = 1;
  static PlRolo titulo;
  const char *tit[3];
  GfxRecorteAnt cl;
  char b[200];
  int i;
  if (!m || !plFsViva()) return;
  tit[0] = i18n("Ajustes da sala"); tit[1] = i18n("Espera por quem chega"); tit[2] = i18n("Controle");
  if (fsAberta()) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, f10s_ptr_fechar_ajustes, 0, 0);
    ponteiro_alvo(x, 31, fsW, fsH, NULL, f10s_ptr_sem_acao, 0, 0);
  }
  plVidro((GfxRect){ x, 31, fsW, fsH }, 1);
  cl = gfx_recorte_dentro(x, 31, fsW, fsH);
  if (fsA > 0.02f) plRolo(&titulo, tit[fsPag], TXT_PAPEL_TITLE, bx, 46, 0, NV_C_GLASS_FG, fsA, 400);
  if (fsPag == FS_AJUSTES) {
    static const char *const IC[6] = { "aj_film", "aj_layers", "aj_timer", "aj_lock", "aj_users", "aj_image" };
    const JsMembro *eu = jsm_membro(m, m->eu);
    const char *rot[6], *val[6];
    F10FocusItem itens[6];
    const int vid = f10s_vidro(&f10), n = f10s_ajustes_build_items(&f10, itens);
    char vt[220], vf[80], ve[24];
    int t = 0, e = 0;
    const char *sep = strchr(m->sala.ep, ':');
    if (sep && sscanf(sep + 1, "%d:%d", &t, &e) == 2 && t > 0 && e > 0) snprintf(vt, sizeof vt, "%s · T%d E%d", plTitulo(m), t, e);
    else snprintf(vt, sizeof vt, "%s", plTitulo(m));
    if (stream_atual() >= 0 && stream_item(stream_atual())) stream_qualidade_texto(stream_item(stream_atual()), vf, sizeof vf);
    else snprintf(vf, sizeof vf, "%s", eu && eu->altura > 0 ? "" : i18n("Procurando…"));
    snprintf(ve, sizeof ve, i18n("%d s"), m->sala.espera > 0 ? m->sala.espera : 20);
    rot[0] = i18n("Escolher título"); rot[1] = i18n("Fontes"); rot[2] = i18n("Espera por quem chega"); rot[3] = i18n("Controle"); rot[4] = i18n("Entrar com código"); rot[5] = i18n("Arte do título no fundo");
    val[0] = vt; val[1] = vf; val[2] = ve; val[3] = m->sala.controleAnf ? i18n("Só eu") : i18n("Todos"); val[4] = ""; val[5] = "";
    for (i = 0; i < n; i++) {
      GfxRect r = { bx, 107 + i * 64.0f, 576, 60 };
      FS_ITEM(i, r.y + 30) fsLinha(r, i, IC[i], rot[i], val[i], i == 5, vid ? 1 : f10.arteFundoSolido, !itens[i].enabled, a * fsA);
      if (fsAberta() && fsHabilitado(i)) ponteiro_alvo(r.x, r.y, r.w, r.h, fsPont, fsPontOk, i, 0);
    }
  } else if (fsPag == FS_ESPERA) {
    static PlRolo rn, rf;
    const int seg = FS_SEG[fsFoco < 0 ? 1 : fsFoco > 2 ? 2 : fsFoco];
    FS_ITEM(0, 241) {
      GfxRect an = { 1442, 131, 220, 220 };
      float cr, cg, cb, ca; unpackTok(NV_C_SKY, &cr, &cg, &cb, &ca);
      float fr = anim_clamp(fsArco, 0, 1), ang = fr * 6.2831853f;
      gfx_anel(an, 0.5f, 10, 1, 1, 1, 0.11f * fsA);
      if (fr > 0.002f) gfx_arco(an, 10, 0, fr, cr, cg, cb, fsA);
      gfx_cor((GfxRect){ 1552 + sinf(ang) * 105 - 12, 241 - cosf(ang) * 105 - 12, 24, 24 }, 0.5f, 1, 1, 1, fsA);
      snprintf(b, sizeof b, "%d", seg);
      plRolo(&rn, b, TXT_PAPEL_HERO, 1552, 204, 0.5f, NV_C_GLASS_FG, fsA, 180);
      linhaCentro(TXT_PAPEL_CAPTION, i18n("segundos"), 1552, 262, NV_C_GLASS_FG_66, fsA, 160);
    }
    for (i = 0; i < 3; i++) {
      GfxRect r = { bx + 66 + i * 154.0f, 382, 136, 48 };
      snprintf(b, sizeof b, i18n("%d s"), FS_SEG[i]);
      FS_ITEM(1 + i, r.y + 24) {
        GfxTransforma ant = movfoco_ini(r, movfoco_pose_faixa(&fsMov, i, 1.0f, 0, 2));
        plFino(r, NULL, b, fsMov.x[i], &fsMov, i, 0, fsA);
        movfoco_fim(ant); }
      if (fsAberta()) ponteiro_alvo(r.x, r.y, r.w, r.h, fsPont, fsPontOk, i, 0);
    }
    snprintf(b, sizeof b, i18n("A sala espera até %d s por quem está carregando."), seg);
    if (fsA > 0.02f) plRolo(&rf, b, PL_ESTADO, 1552, 456, 0.5f, NV_C_GLASS_FG_66, fsA, 576);
  } else {
    for (i = 0; i < 2; i++) {
      GfxRect r = { bx + i * 292.0f, 107, 284, 76 };
      const float f = anim_clamp(fsMov.x[i], 0, 1);
      const unsigned tinta = f > 0.5f ? NV_C_GLASS_BG : NV_C_GLASS_FG;
      FS_ITEM(i, r.y + 38) {
        GfxTransforma ant = movfoco_ini(r, movfoco_pose_faixa(&fsMov, i, 1.0f, 0, 1));
        gfx_cor(r, 18.0f / r.h, 1, 1, 1, 0.08f * fsA);
        if (f > 0.01f) movfoco_volume_raio(r, 18, 0.975f, 0.98f, 0.985f, plSeg(fsEm), f * fsA);
        linhaCentro(TXT_PAPEL_BODY_L_STRONG, i ? i18n("Só eu") : i18n("Todos"), r.x + r.w * 0.5f, r.y + 14, tinta, fsA, r.w - 20);
        linhaCentro(TXT_PAPEL_CAPTION, i ? i18n("Os outros só assistem") : i18n("Qualquer um pausa e avança"), r.x + r.w * 0.5f, r.y + 46, tinta, fsA * 0.7f, r.w - 20);
        movfoco_fim(ant); }
      if (fsAberta()) ponteiro_alvo(r.x, r.y, r.w, r.h, fsPont, fsPontOk, i, 0);
    }
    { static float luz[5];
      const int n = m->sala.n < 4 ? m->sala.n : 4;
      for (i = 0; i < n; i++) {
        const JsMembro *p = &m->sala.m[i];
        const char *url = "", *nome = "";
        const int pode = p->anf || fsFoco == 0;
        const float cx = 1552 + (i - (n - 1) * 0.5f) * 140.0f;
        GfxRect av = { cx - 40, 208, 80, 80 };
        rostoMembro(p, &url, &nome);
        luz[i] += (pode - luz[i]) * (1 - expf(-9.0f * plDt));
        FS_ITEM(2 + i, 248) {
          plRosto(av, p->id, nome, url, fsA);
          plSombraRosto(av, url, 0.12f + 0.88f * luz[i], fsA);
          if (luz[i] > 0.5f) {
            float cr, cg, cb, ca; unpackTok(NV_C_PRESSURE_OK, &cr, &cg, &cb, &ca);
            gfx_cor((GfxRect){ cx + 16, 266, 26, 26 }, 0.5f, cr, cg, cb, fsA);
            gfx_icone((GfxRect){ cx + 21, 271, 16, 16 }, "aj_check", 0.02f, 0.12f, 0.07f, fsA); }
          linhaCentro(TXT_PAPEL_BODY_L_STRONG, !strcmp(p->id, m->eu) ? i18n("Você") : nome, cx, 300, NV_C_GLASS_FG, fsA, 132);
          linhaCentro(TXT_PAPEL_CAPTION, pode ? i18n("Controla") : i18n("Só assiste"), cx, 330, NV_C_GLASS_FG_66, fsA, 132);
        }
      }
    }
  }
  gfx_recorte_voltar(cl);
  juntosui_desenhar_relogio(1850.0f, 43.0f, 1);      // a hora fica onde a pilula a deixa
}
