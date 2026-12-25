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
static float auvAltura(void) {
  if (sincEd) return alturaSinc() - IL_PAD_Y - IL_TIT_H - 14 - IL_PE_H + 12;
  return 12 + (exPagAtiva() ? auvTopo() + auvExtH() : auvListaH()) + 24;
}
static const char *auvTitulo(void) {
  static char b[160]; int o = audioext_offset_ms();
  if (sincEd) { snprintf(b, sizeof b, "%s  \xc2\xb7  %s", i18n("Audio sync"), i18n(o > 0 ? "Audio later" : o < 0 ? "Audio earlier" : "In sync with the file")); return b; }
  if (exPag == EXP_FAIXAS) { snprintf(b, sizeof b, "%s  \xc2\xb7  %s", i18n("Faixas de áudio"), extNomeIdioma(exFxCand.idioma)); return b; }
  if (exPagAtiva()) { int on = 0, tot = 0; if (audioext_addons_resumo(&on, &tot)) { snprintf(b, sizeof b, "%s  \xc2\xb7  Add-ons %d/%d", i18n("Áudio de outra versão"), on, tot); return b; } return i18n("Áudio de outra versão"); }
  return i18n("Faixas de áudio");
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
  for (int p = 0; p < 2; p++) for (int i = 0; i < n; i++) { float ry = y + i * 92.0f - auv.rol; if ((i == foco[0]) != p || ry + 88 < y - 8 || ry > y + jan + 8) continue; if (a > .99f) ponteiro_alvo_faixa(X, ry, 704, 88, y, y + jan, ponteiroFaixa, NULL, i, 0); linhaLista(0, i, X, ry, 704, a); }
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
  if (sincEd) { corpoSinc((GfxRect){ c.x + c.w - HB_W + 10, c.y - IL_PAD_Y - IL_TIT_H - 14 + 12, HB_W - 20, c.h + IL_PAD_Y + IL_TIT_H + 14 + IL_PE_H }, a); return 1; }
  if (exPagAtiva()) auvExt(c, a); else auvLista(c, a);
  return 1;
}
