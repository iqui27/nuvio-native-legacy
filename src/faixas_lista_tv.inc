// AS LISTAS DE AUDIO NA TV (Fluxo 11, 28/12/2026). Incluido por faixas.c. Faixas, outra versao e
// sincronia fina seguem com as linhas e acoes de sempre; saem o titulo repetido, os ajustes que ja
// estao na folha Audio e as dicas de tecla. Em "outra versao" a linha em foco cresce.
static struct { FtvViva l; float rol, vrol; Uint32 t; FtvMola ep, fx[AUDIOEXT_FAIXAS_MAX], ab; } auv = { .l = { .fechada = 72.0f, .aberta = 148.0f, .vao = 4.0f } };
static int auvLigada(void) { return hubDeOnde() == HB_AUDIO && !hub.regua; }
static float auvDt(void) { Uint32 t = SDL_GetTicks(); float d = auv.t && t - auv.t < 200 ? (t - auv.t) / 1000.0f : .016f; auv.t = t; return d > .05f ? .05f : d; }
static float auvListaH(void) { float h = nLinhas(0) * 92.0f - 4; if (h < 60) h = 60; return h < 824 ? h : 824; }
#if defined(NV_TPK) || defined(NV_WEBOS)
static float auvTopo(void) { return 0; }
#else
static float auvTopo(void) { return (exPag == EXP_LISTA && exEpVisivel() ? 112.0f : 0) + (exPag == EXP_LISTA && exBalN > 1 ? 72.0f : 0); }
#endif
static float auvExtH(void) { float h; if (exPag == EXP_FAIXAS) { int n = exFxN > 0 ? exFxN : 1; h = (n < 12 ? n : 12) * 64.0f; } else if (!exLinN) h = 150; else h = ftv_viva_altura(&auv.l, exLinN < FTV_LV_MAX ? exLinN : FTV_LV_MAX); { float m = 824 - auvTopo(); return h < m ? h : m; } }
// SINCRONIA FINA: o valor grande com uma regua que corre embaixo, e as outras acoes em linhas.
#define AUV_SINC_ALTO 196.0f
static float auvSincH(void) { int t[SED_MAXL], g[SED_MAXL], n = sincLinhas(t, g); return AUV_SINC_ALTO + (n - 1) * 68.0f; }
static float auvAltura(void) {
  if (sincEd) return 12 + auvSincH() + 24;
  return 12 + (exPagAtiva() ? auvTopo() + auvExtH() : auvListaH()) + 24;
}
static const char *auvTitulo(void) {
  static char b[160]; int o = audioext_offset_ms();
  if (sincEd) { snprintf(b, sizeof b, "%s  \xc2\xb7  %s", i18n("Audio sync"), i18n(o > 0 ? "Audio later" : o < 0 ? "Audio earlier" : "In sync with the file")); return b; }
  if (exPag == EXP_FAIXAS) { snprintf(b, sizeof b, "%s  \xc2\xb7  %s", i18n("Faixas de áudio"), extNomeIdioma(exFxCand.idioma)); return b; }
  if (exPagAtiva()) { int on = 0, tot = 0; if (audioext_addons_resumo(&on, &tot)) { snprintf(b, sizeof b, "%s  \xc2\xb7  Add-ons %d/%d", i18n("Áudio de outra versão"), on, tot); return b; } return i18n("Áudio de outra versão"); }
  return i18n("Faixas de áudio");
}
// Uma faixa do arquivo, um idioma ou uma acao: icone, nome, detalhe e, na ponta, o valor.
static FtvMola auvF[128];
static void auvFaixa(int i, GfxRect r, float dt, float a) {
  char nome[112] = "", sub[224] = "", val[40] = ""; const char *ic = "pl_audio-lines"; int k = 0, ativo = 0, seta = 0, chave = 0, tipo = linhaTba(i) || (tbaVis() && i >= video_n_audio()) ? -1 : tipoLinha(i, &k);
  int on = i == foco[0] && coluna == 0 && !(volFoco || velFoco || noiteFoco || atrasoFoco); FtvMola *m = &auvF[i & 127]; float f, yc = r.y + r.h * .5f, dir = r.x + r.w - 22, tx = r.x + 70;
  if (tipo == -1) {
#ifdef NV_TB_QUEIMA
    video_tpk_tba_rotulo(i - video_n_audio(), nome, sizeof nome, sub, sizeof sub);
#endif
  } else if (tipo == FXA_FAIXA) {
    const VideoFaixa *v = video_audio(i); partirRotulo(v ? v->rotulo : "", nome, sizeof nome, sub, sizeof sub); ativo = i < video_n_audio() && i == video_audio_atual();
  } else if (tipo == FXA_ORIGINAL || (tipo == FXA_ENTRADA && !audioOutraVersao())) {
    chave = 1; ic = "aj_layers"; snprintf(nome, sizeof nome, "%s", i18n("\xc3\x81udio de outra vers\xc3\xa3o"));
    snprintf(sub, sizeof sub, "%s", i18n(audioext_carregando() ? "Carregando\xe2\x80\xa6" : "Usa a faixa de \xc3\xa1udio de outra fonte junto com o v\xc3\xad" "deo atual."));
  } else if (tipo == FXA_ENTRADA) {
    int t = extIndiceTocando(); char d[192] = ""; seta = 1; snprintf(nome, sizeof nome, "%s", i18n("Fonte")); snprintf(sub, sizeof sub, "%s", extNomeIdioma(audioext_idioma()));
    if (t >= 0) extDetalhes(t, audioext_idioma(), d, sizeof d, NULL);
    extJuntar(sub, sizeof sub, d[0] ? d : audioext_nome());
  } else if (tipo == FXA_SINC) {
    int o = audioext_offset_ms(); seta = 1; ic = "aj_move-horizontal"; snprintf(nome, sizeof nome, "%s", i18n("Audio sync")); snprintf(sub, sizeof sub, "%s", i18n(o > 0 ? "Audio later" : o < 0 ? "Audio earlier" : "In sync with the file"));
    audioext_formatar_offset(o, val, sizeof val, i18n("%c%u.%03u s"), i18n("%c%u min %u.%03u s"));
#if defined(NV_TPK) || defined(NV_WEBOS)
  } else if (tipo == FXA_IDIOMA && k >= 0 && k < auGN) {
    const AuGrupo *g = &auG[k]; const VideoFaixa *fa = video_audio(video_audio_atual()); char q[96]; seta = 1; ic = "aj_languages"; snprintf(nome, sizeof nome, "%s", extNomeIdioma(g->cod));
    if (fa && auMesmo(fa->idioma, g->cod)) { char n2[64], s2[96]; partirRotulo(fa->rotulo, n2, sizeof n2, s2, sizeof s2); snprintf(sub, sizeof sub, i18n("Now: %s"), n2[0] ? n2 : fa->rotulo); ativo = 1; }
    else { if (g->nF) { snprintf(q, sizeof q, i18n("%d in this file"), g->nF); extJuntar(sub, sizeof sub, q); } if (g->nV) { snprintf(q, sizeof q, i18n("%d versions"), g->nV); extJuntar(sub, sizeof sub, q); } }
    snprintf(val, sizeof val, "%d", g->nF + g->nV);
  } else { seta = 1; ic = "aj_layers"; snprintf(nome, sizeof nome, "%s", i18n("All languages")); snprintf(sub, sizeof sub, i18n("%d languages, with the other sources' versions"), auGN);
#else
  } else if (tipo == FXA_DOPASUJ) { ic = "aj_zap"; snprintf(nome, sizeof nome, "%s", i18n(audioext_dopasuj_ativo() ? "Matching automatically\xe2\x80\xa6" : "Match automatically")); snprintf(sub, sizeof sub, "%s", i18n("Compares both audios, in the same language when it can (about 2 min)"));
#endif
  }
  if (sub[0] && strlen(sub) <= 5) for (char *c = sub; *c; c++) if (*c >= 'a' && *c <= 'z') *c -= 32;   // so a sigla: "aac"
  ftv_foco(m, on, dt); f = m->x;
  ftv_item_ini(r, f); ftv_linha(r, 24, f, a);
  ftv_icone(ic, r.x + 22, yc, 28, f, ativo ? 1 : .74f, a);
  if (chave) { ftv_chave(dir - 56, yc, chaveAudio, f, a); dir -= 76; }
  if (seta) { ftv_icone("pl_chevron-right", dir - 24, yc, 24, f, .6f, a); dir -= 38; }
  if (ativo) { ftv_icone("pl_check", dir - 26, yc, 26, f, 1, a); dir -= 42; }
  if (val[0]) dir -= ftv_texto(TXT_G22M, val, dir, yc, 220, 1, f, .86f, a) + 20;
  if (chave && txt_largura(TXT_G20M, sub) > dir - tx) {   // a explicacao cabe em duas linhas
    float luz = anim_suave(f);
    ftv_texto(TXT_V2_LN, nome, tx, r.y + 20, dir - tx, 0, f, 1, a);
    // Duas tintas em cache, inclusive com fonte importada.
    for (int j = 0; j < 2; j++) {
      int k = ftv_tinta((float)j);
      float op = j ? plrui_apoio(.74f) * luz : plrui_apoio(.66f) * (1 - luz);
      if (op > .01f) txt_bloco_corta_bruto(TXT_G18M, sub, k, k, k, tx, r.y + 36, dir - tx, 22, op * a, 2);
    }
    ftv_item_fim(); return;
  }
  ftv_texto(TXT_V2_LN, nome, tx, sub[0] ? yc - 15 : yc, dir - tx, 0, f, 1, a);
  if (sub[0]) ftv_texto(TXT_G20M, sub, tx, yc + 17, dir - tx, 0, f, .66f, a);
  ftv_item_fim();
}
static void auvSinc(GfxRect c, float a) {
  static FtvMola m[SED_MAXL]; static float pos; static int posPasso = -1; float X = c.x + c.w - HB_W + 28, y = c.y + 12, dt = auvDt(); int tipo[SED_MAXL], arg[SED_MAXL], n, o = audioext_offset_ms(), km[3], kp[3], passo; char v[48]; GfxRect scan = { 0 };
#if defined(NV_TPK) || defined(NV_WEBOS)
  sincSeguirAuto();
#endif
  n = sincLinhas(tipo, arg); passo = SED_PASSOS[sincPasso]; audioext_kandydatos(km, kp, 3);
#if defined(NV_TPK) || defined(NV_WEBOS)
  if (scanPag) sincFoco = n - 2;
#endif
  if (sincFoco >= n) sincFoco = n - 1;
  { float al = (float)o / passo; if (posPasso != sincPasso || fabsf(al - pos) > 40 || ajustes_animacoes_reduzidas()) pos = al; else pos += (al - pos) * (1 - expf(-14 * dt)); posPasso = sincPasso; }
  for (int i = 0; i < n; i++) {
    int on = i == sincFoco; GfxRect r = { X, y, 704, i ? 64 : AUV_SINC_ALTO - 4 }; float f, yc = r.y + 32, dir = r.x + 682; char nome[96] = "", val[64] = ""; const char *ic = NULL; int marca = 0, seta = 0, lados = 0;
    ftv_foco(&m[i], on, dt); f = m[i].x; y += r.h + 4; ftv_item_ini(r, f);
    if (!i) {   // o valor
      float cx = r.x + 352, yr = r.y + 142; int t0 = (int)floorf(pos) - 12;
      ftv_cartao(r, 28, f, 4, a); sincFmt(o, v, sizeof v); ftv_texto(TXT_PAPEL_DISPLAY, v, cx, r.y + 56, 460, 2, f, 1, a);
      ftv_icone("pl_chevron-left", r.x + 26, r.y + 56, 32, f, .74f, a); ftv_icone("pl_chevron-right", r.x + 646, r.y + 56, 32, f, .74f, a);
      for (int t = t0; t < t0 + 26; t++) { float d = (t - pos) * 27, q = 1 - anim_clamp((fabsf(d) - 190) / 120, 0, 1), h = t % 5 ? 12 : 22, k = ftv_tinta(f) / 255.0f; if (q > 0) gfx_cor((GfxRect){ cx + d - 1.5f, yr - h * .5f, 3, h }, 1.5f / h, k, k, k, a * q * (t == 0 ? 1 : .36f)); }
      { float k = ftv_tinta(f) / 255.0f; gfx_cor((GfxRect){ cx - 2.5f, yr - 22, 5, 44 }, 2.5f / 44, k, k, k, a); }
      ftv_item_fim(); continue;
    }
    switch (tipo[i]) {
      case SED_PASSO: snprintf(nome, sizeof nome, "%s", i18n("Step")); lados = 1; ic = "aj_move-horizontal"; if (passo < 1000) snprintf(val, sizeof val, "%d ms", passo); else if (passo < 60000) snprintf(val, sizeof val, "%d s", passo / 1000); else snprintf(val, sizeof val, "%d min", passo / 60000); break;
      case SED_KAND: sincFmt(km[arg[i]], v, sizeof v); snprintf(nome, sizeof nome, i18n("Candidate %d"), arg[i] + 1); snprintf(val, sizeof val, i18n("%s \xc2\xb7 %d%% sure"), v, kp[arg[i]]); ic = "aj_sparkles"; marca = km[arg[i]] == o; break;
      case SED_DICA: sincFmt(audioext_dica_ms(), val, sizeof val); snprintf(nome, sizeof nome, "%s", i18n("From the lengths")); ic = "aj_wand"; marca = audioext_dica_ms() == o; break;
      case SED_AQUI: snprintf(nome, sizeof nome, "%s", i18n("Match here")); ic = "aj_zap"; break;
#if defined(NV_TPK) || defined(NV_WEBOS)
      case SED_SCAN: { char l[16], cd[24]; int ch = 0; snprintf(nome, sizeof nome, "%s", i18n("Scan again")); ic = "aj_rotate-cw"; seta = !audioext_dopasuj_ativo(); scan = r;
        if (audioext_dopasuj_ativo()) snprintf(val, sizeof val, "%s", i18n("Escaneando\xe2\x80\xa6 OK para parar")); else if (audioext_match_faixa(l, sizeof l, cd, sizeof cd, &ch)) snprintf(val, sizeof val, i18n("Against: %s"), i18n(ling_nome(l))); else snprintf(val, sizeof val, "%s", i18n("Subtitles + audio")); break; }
#endif
      default: { int z = sincZerarAlvo(); snprintf(nome, sizeof nome, "%s", i18n("Reset")); if (z) sincFmt(z, val, sizeof val); ic = "pl_rotate-ccw"; marca = o == z; }
    }
    ftv_linha(r, 24, f, a); if (ic) ftv_icone(ic, r.x + 22, yc, 26, f, .74f, a);
    if (marca) { ftv_icone("pl_check", dir - 24, yc, 24, f, 1, a); dir -= 38; }
    if (seta) { ftv_icone("pl_chevron-right", dir - 24, yc, 24, f, .6f, a); dir -= 38; }
    if (lados) { ftv_icone("pl_chevron-right", dir - 24, yc, 24, f, .6f, a); dir -= 34; }
    if (val[0]) dir -= ftv_texto(TXT_G22M, val, dir, yc, 330, 1, f, .86f, a) + 10;
    if (lados) { ftv_icone("pl_chevron-left", dir - 24, yc, 24, f, .6f, a); dir -= 34; }
    ftv_texto(TXT_V2_LN, nome, r.x + 70, yc, dir - r.x - 80, 0, f, 1, a);
    ftv_item_fim();
  }
#if defined(NV_TPK) || defined(NV_WEBOS)
  if (scanPag && scan.w > 0) overlayScan(c, scan, a);
#else
  (void)scan;
#endif
}
static void auvLista(GfxRect c, float a) {
  float X = c.x + c.w - HB_W + 28, y = c.y + 12, dt = auvDt(), jan = auvListaH(), alvo; int n = nLinhas(0); GfxRecorteAnt rec;
  if (foco[0] >= n) foco[0] = n > 0 ? n - 1 : 0;
  if (!n) { ftv_texto(TXT_AJ_ITEM, i18n("Nenhuma faixa disponível nesta fonte."), X + 352, y + 30, 640, 2, 0, .86f, a); return; }
  alvo = auv.rol; if ((foco[0] - 1) * 92.0f < alvo) alvo = (foco[0] - 1) * 92.0f; if ((foco[0] + 2) * 92.0f - 4 > alvo + jan) alvo = (foco[0] + 2) * 92.0f - 4 - jan;
  if (alvo > n * 92.0f - 4 - jan) alvo = n * 92.0f - 4 - jan;
  if (alvo < 0) alvo = 0;
  anim_mola_exata(&auv.rol, &auv.vrol, alvo, dt, 11.5f, 1.0f);
  rec = gfx_recorte_dentro(c.x, y - 6, c.w, jan + 12);
  for (int p = 0; p < 2; p++) for (int i = 0; i < n; i++) { float ry = y + i * 92.0f - auv.rol; if ((i == foco[0]) != p || ry + 88 < y - 8 || ry > y + jan + 8) continue; if (a > .99f) ponteiro_alvo_faixa(X, ry, 704, 88, y, y + jan, ponteiroFaixa, NULL, i, 0); auvFaixa(i, (GfxRect){ X, ry, 704, 88 }, dt, a); }
  gfx_recorte_voltar(rec);
}
static void auvVersao(int i, GfxRect r, float f, float a) {
  const AudioExtCand *c = exCandDaLinha(i); const Stream *st = c ? extFonteIdx(c->indice) : NULL; char sub[224], b[200], q[48]; int dim = 0, at; float cur, com, fc = f > .5f ? 1.0f : 0.0f, z, dir = r.x + r.w - 22;
  if (!c) {
#if defined(NV_TPK) || defined(NV_WEBOS)
    if (exFaixaDaLinha(i) >= 0) exLinhaFaixa(exFaixaDaLinha(i), r.x, r.y - 8, r.w, i == exFoco, a);
#endif
    return;
  }
#if defined(NV_TPK) || defined(NV_WEBOS)
  at = st && (audioext_tocando() || audioext_carregando()) && audioext_marcada(st->url);
#else
  at = st && (audioext_tocando() || audioext_carregando()) && audioext_marcada_nome(st->url, st->rotulo);
#endif
  extDetalhes(c->indice, c->idioma, sub, sizeof sub, &dim); z = dim ? a * .55f : a;
  ftv_viva_textos(f, &cur, &com); ftv_viva_luz(r, f, a);
  snprintf(b, sizeof b, "%s%s%s", st ? st->provedor : "", st && st->provedor[0] ? "  \xc2\xb7  " : "", extNomeIdioma(c->idioma));
  if (cur > .01f) { float k = z * cur, w = 0; if (at) { ftv_icone("pl_check", dir - 24, r.y + 36, 24, 0, 1, k); w = 40; }
    if (!st || stream_marcas_fileira(st, r.x + 22, r.y + 24, 16.8f, r.w - 60 - w, 1, 0, k) < 1) ftv_texto(TXT_G22M, st ? st->rotulo : sub, r.x + 22, r.y + 24, r.w - 60 - w, 0, 0, 1, k);
    ftv_texto(TXT_G20M, b, r.x + 22, r.y + 53, r.w - 60 - w, 0, 0, .66f, k); }
  if (com > .01f) { float k = z * com, y = r.y + 8 * (1 - com);
    ftv_texto(TXT_G22M, b, r.x + 22, y + 28, r.w - 180, 0, fc, .66f, k);
    if (at) { float w = ftv_texto(TXT_G20M, i18n("Em uso"), dir, y + 28, 130, 1, fc, .86f, k); ftv_icone("pl_check", dir - w - 28, y + 28, 22, fc, 1, k); }
    if (st) stream_qualidade_texto(st, q, sizeof q); else q[0] = 0;
    ftv_texto(TXT_PAPEL_DISPLAY, q[0] ? q : extNomeIdioma(c->idioma), r.x + 22, y + 68, r.w - 44, 0, fc, 1, k);
    { float u = st ? stream_marcas_fileira(st, r.x + 22, y + 114, 19.0f, 330, 0, fc, k) : 0; ftv_texto(TXT_G20M, sub, r.x + 22 + u + (u > 0 ? 22 : 0), y + 114, r.w - 44 - u - 22, 0, fc, .74f, k); } }
}
static void auvExt(GfxRect c, float a) {
  float X = c.x + c.w - HB_W + 28, y = c.y + 12, dt = auvDt(), jan = auvExtH(), h; int pt = aberta && a > .99f; GfxRecorteAnt rec;
  if (aberta) ponteiro_alvo(c.x, c.y, c.w, c.h, NULL, NULL, 0, 0);
  if (exPag == EXP_FAIXAS) {
    int n = exFxN > 0 ? exFxN : 1, ini = exFxFoco > 10 ? exFxFoco - 10 : 0; char prep[160];
    snprintf(prep, sizeof prep, i18n("The debrid service is preparing this version… (try %d of %d)"), exFxTentativa, extTentativasIdx(exFxCand.indice));
    for (int p = 0; p < 2; p++) for (int i = ini; i < n && i < ini + 12; i++) { GfxRect r = { X, y + 64.0f * (i - ini), 704, 64 }; float f; const char *s = exFxN == -2 && exFxTentativa ? prep : i18n(exFxN == -2 ? "Carregando…" : exFxN == AUDIOEXT_SONDA_PLACEHOLDER ? "This version is not ready on the debrid service yet. Try again in a moment." : exFxN == 0 ? "Nenhuma faixa disponível nesta fonte." : "Could not read the audio tracks");
      if ((i == exFxFoco) != p) continue;
      ftv_foco(&auv.fx[i], i == exFxFoco && exFxN > 0, dt); f = auv.fx[i].x;
      if (pt && exFxN > 0) ponteiro_alvo(r.x, r.y, r.w, r.h, exPonteiroFocar, NULL, i, exPag);
      ftv_item_ini(r, f); ftv_linha(r, 24, f, a); ftv_icone(exFxN > 0 || exFxN == -2 ? "pl_audio-lines" : "pl_triangle-alert", r.x + 22, r.y + 32, 28, f, 1, a); ftv_texto(TXT_V2_LN, exFxN > 0 ? exFxRot[i] : s, r.x + 72, r.y + 32, 600, 0, f, 1, a); ftv_item_fim(); }
    return;
  }
#if !defined(NV_TPK) && !defined(NV_WEBOS)
  if (exEpVisivel()) { exLinhaEp(X, y, 704, a); y += 112; }
  if (exBalN > 1) { const char *rot[4]; char b[4][64]; int q = exBalN < 4 ? exBalN : 4, i0 = exLingua - q / 2; if (i0 > exBalN - q) i0 = exBalN - q; if (i0 < 0) i0 = 0;
    for (int i = 0; i < q; i++) { snprintf(b[i], 64, "%s  %d", exNomeBalde(i0 + i), exBal[i0 + i].cont); rot[i] = b[i]; }
    ftv_abas((GfxRect){ X, y, 704, 60 }, rot, q, exLingua - i0, &auv.ab, 0, dt, a); y += 72; }
#endif
  if (!exLinN) { ftv_icone("pl_audio-lines", X + 330, y + 40, 44, 0, .74f, a); txt_bloco(TXT_G22M, "No other version of this title can lend its audio.", 224, 223, 220, X + 72, y + 80, 560, 30, a, 2); return; }
  ftv_viva_passo(&auv.l, exLinN * 131 + (int)exLingCod[0] * 7 + exLingCod[1], exLinN, exFoco, jan);
  rec = gfx_recorte_dentro(c.x, y - 6, c.w, jan + 12);
  for (int p = 0; p < 2; p++) for (int i = 0; i < exLinN && i < FTV_LV_MAX; i++) { float ry = y + ftv_viva_y(&auv.l, i, &h); if ((i == exFoco) != p || ry + h < y - 8 || ry > y + jan + 8) continue; if (pt) ponteiro_alvo_faixa(X, ry, 704, h, y, y + jan, exPonteiroFocar, NULL, i, exPag); auvVersao(i, (GfxRect){ X, ry, 704, h }, auv.l.f[i], ajustes_player_foco == 2 ? a * (.64f + .36f * anim_clamp(auv.l.f[i], 0, 1)) : a); }
  gfx_recorte_voltar(rec);
}
// 1 = desenhou.
static int auvCorpo(GfxRect c, float a) {
  if (!auvLigada()) return 0;
  if (sincEd) { auvSinc(c, a); return 1; }
  if (exPagAtiva()) auvExt(c, a); else auvLista(c, a);
  return 1;
}
#ifdef NV_PLAYER_DEBUG
void faixas_teste_lista(int qual) { if (!aberta || hub.pag != HB_AUDIO) return; hubSair(); hub.foco = HI_TFAIXAS; if (qual == 3) sincAbrir(); }
#endif
