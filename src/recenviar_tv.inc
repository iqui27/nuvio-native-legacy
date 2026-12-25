// ENVIAR CENA E AMIGOS NO PLAYER DA TV (Fluxo 11, 27/12/2026). Incluido por recenviar.c. As
// paginas, as teclas e o envio sao os de sempre; aqui so o desenho nasce da Ilha.
#define RTV_H 80.0f
static struct { FtvMola m[RE_MAXL]; float rol, vrol, troca; int pag; Uint32 t; } retv;
static int retvLigada(void) { return player_aberto() && player_osd_novo() && layout_tv_ativo(); }
static float retvTopo(void) {   // o que vem antes da lista
  if (pagina == RE_PAG_AMIGOS) return 208.0f;
  if (pagina == RE_PAG_PERFIS) return 48.0f;
  if (pagina == RE_PAG_ENVIO) return 172.0f;
  return textoVazio() ? 96.0f : 0.0f;
}
static float retvJanela(void) { float h = nLinhas() * RTV_H, max = 860.0f - retvTopo(); return h < max ? h : floorf(max / RTV_H) * RTV_H; }
static float retvAltura(void) { return 12 + retvTopo() + retvJanela() + (aviso[0] ? 44.0f : 0.0f) + (nLinhas() ? 20.0f : 8.0f); }
// O que se sabe do amigo agora: o titulo que esta vendo, ou quando apareceu.
static void retvEstado(const RecContato *c, const char *sub, char *b, size_t n) {
  int i = socialvis_amigo_indice(c->id); const SvAmigo *a = i >= 0 ? socialvis_amigo(i) : NULL; long long d;
  snprintf(b, n, "%s", sub);
  if (!a || a->nTit < 1) return;
  if (a->agora) { snprintf(b, n, i18n("Assistindo %s"), a->tit[0].titulo); return; }
  d = a->tit[0].quando > 0 ? ((long long)time(NULL) - a->tit[0].quando) / 86400 : -1;
  if (d == 0) snprintf(b, n, "%s", i18n("Visto hoje")); else if (d == 1) snprintf(b, n, "%s", i18n("Visto ontem"));
}
static void retvLinha(int i, GfxRect r, float f, float a) {
  int t = linhaTipo(i); const RecContato *c = contatoDaLinha(i); const char *ic = NULL, *nome = "", *sub = "", *dir = NULL; char n1[96], s1[200], s2[128]; float cy = r.y + r.h * .5f; GfxRect av = { r.x + 16, r.y + 14, 48, 48 };
  if (c) { nomesDe(c, n1, sizeof n1, s2, sizeof s2); retvEstado(c, s2, s1, sizeof s1); nome = n1; sub = s1;
    if (t == RL_CONTATO) dir = "aj_send"; else if (confirmandoRemover == i - primeiroAmigo()) { sub = i18n("OK de novo para remover"); dir = "aj_x"; } }
  else if (t == RL_PERFIL) { const AmigoPerfil *p = &perfisConta[i]; nome = p->perfil.nome; sub = i18n(p->estado == AP_AMIGO ? "Já é seu amigo" : p->estado == AP_DISPONIVEL ? "Adicionar" : "Indisponível"); dir = p->estado == AP_DISPONIVEL ? "aj_user-plus" : p->estado == AP_AMIGO ? "pl_check" : NULL; }
  else if (t == RL_FRASE) { nome = i18n(recomenda_modelo(i) ? recomenda_modelo(i) : ""); ic = "aj_send"; }
  else if (t == RL_ADICIONAR) { nome = i18n("Adicionar um amigo"); ic = "aj_user-plus"; dir = "pl_chevron-right"; }
  else if (t == RL_TENTAR || t == RL_REENVIAR) { nome = i18n("Tentar de novo"); ic = "pl_rotate-ccw"; }
  else if (t == RL_TRAKT) { nome = i18n("Procurar no Trakt"); sub = i18n("Quem você segue e já usa o app"); ic = "aj_search"; }
  else if (t == RL_CODIGO) { nome = i18n("Digitar o código de um amigo"); ic = "aj_plus"; }
  else if (t == RL_PERFIS) { nome = i18n("Perfis desta conta"); ic = "pl_users"; dir = "pl_chevron-right"; }
  else if (t == RL_VAZIO) { nome = i18n("Aguarde..."); ic = "pl_users"; }
  ftv_item_ini(r, f); ftv_linha(r, 24, f, a);
  if (c) rosto(av, c, a);
  else if (t == RL_PERFIL) rec_avatar_estilo(av, perfisConta[i].perfil.avatarUrl, nome, nome, a, TXT_ILHA_INICIAL);
  else ftv_icone(ic, r.x + 26, cy, 28, f, 1, a);
  if (sub[0]) { ftv_texto(TXT_V2_LN_B, nome, r.x + 84, r.y + 26, 540, 0, f, 1, a); ftv_texto(TXT_G20M, sub, r.x + 84, r.y + 54, 540, 0, f, .66f, a); }
  else ftv_texto(c ? TXT_V2_LN_B : TXT_V2_LN, nome, r.x + 84, cy, 540, 0, f, 1, a);
  if (dir) ftv_icone(dir, r.x + r.w - 46, cy, 24, f, .74f, a);
  ftv_item_fim();
}
static void retvFora(int a, int b) { (void)a; (void)b; if (aberto && !teclado_aberto()) { aberto = 0; } }
static void corpoRecenviarTv(GfxRect c, float a, void *u) {
  float X = c.x + c.w - 760, y = c.y + 12, dt, jan = retvJanela(), alvo, e; int n = nLinhas(), pt; Uint32 t = SDL_GetTicks(); char b[220];
  (void)u;
  dt = retv.t && t - retv.t < 200 ? (t - retv.t) / 1000.0f : .016f; if (dt > .05f) dt = .05f; retv.t = t;
  if (retv.pag != pagina + 1) { retv.pag = pagina + 1; retv.troca = 0; retv.rol = retv.vrol = 0; memset(retv.m, 0, sizeof retv.m); }
  retv.troca = ajustes_animacoes_reduzidas() ? 1.0f : anim_mola(retv.troca, 1.0f, dt, 13.0f); e = retv.troca;
  if (a * e < .01f) return;
  pt = aberto && !teclado_aberto() && a > .5f && ponteiro_ativo();
  if (pt) { ponteiro_camada(); ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, retvFora, 0, 0); ponteiro_alvo(c.x, c.y - 64, c.w, c.h + 64, NULL, NULL, 0, 0); }
  a *= e; y += 10 * (1 - e);
  if (pagina == RE_PAG_ENVIO) {
    float cx = X + 380;
    if (envEstado == RE_ENV_INDO) {
      for (int j = 0; j < 3; j++) { float k = ajustes_animacoes_reduzidas() ? .7f : .35f + .65f * fmaxf(0, sinf(t / 260.0f - j * .8f)); gfx_cor((GfxRect){ cx - 26 + j * 20, y + 48, 12, 12 }, .5f, 1, 1, 1, a * k); }
      snprintf(b, sizeof b, i18n("Enviando para %s..."), alvoNome); ftv_texto(TXT_V2_LN, b, cx, y + 112, 600, 2, 0, .92f, a);
    } else if (envEstado == RE_ENV_OK) {
      const char *m = cenaTexto[0] ? rec_frase_texto(-1, cenaTexto) : recomenda_modelo(modeloEsc);
      gfx_cor((GfxRect){ cx - 32, y + 14, 64, 64 }, .5f, 1, 1, 1, .94f * a); gfx_icone((GfxRect){ cx - 17, y + 29, 34, 34 }, "pl_check", .05f, .05f, .06f, a);
      snprintf(b, sizeof b, i18n("Enviado para %s"), alvoNome); ftv_texto(TXT_V2_LN_B, b, cx, y + 108, 640, 2, 0, 1, a);
      if (m) ftv_texto(TXT_G20M, cenaTexto[0] ? m : i18n(m), cx, y + 142, 640, 2, 0, .66f, a);
    } else {
      ftv_icone("pl_triangle-alert", cx - 22, y + 44, 44, 0, .86f, a);
      ftv_texto(TXT_V2_LN_B, i18n("Não foi possível enviar agora."), cx, y + 98, 640, 2, 0, 1, a); ftv_texto(TXT_G20M, i18n("Confira a internet e tente de novo."), cx, y + 132, 640, 2, 0, .66f, a);
    }
  } else if (pagina == RE_PAG_AMIGOS) {
    GfxRect r = { X + 28, y, 704, 196 }; const char *cod = recomenda_meu_codigo(); float cx = r.x + 24, w = 72; int ok = strlen(cod) == 6;
    ftv_cartao(r, 24, 0, 0, a); ftv_texto(TXT_G22M, i18n("Seu código"), r.x + 24, r.y + 32, 400, 0, 0, .66f, a);
    for (int i = 0; i < 6; i++) { char ch[2] = { ok ? cod[i] : 0, 0 }; GfxRect q = { cx + i * (w + 10), r.y + 54, w, 76 }; gfx_cor(q, 16.0f / 76, 1, 1, 1, .08f * a); ftv_texto(TXT_ILHA_TITULO, ch, q.x + w * .5f, q.y + 38, w, 2, 0, 1, a); }
    ftv_texto(TXT_G20M, i18n(ok ? "Dite para seu amigo: ele digita no app dele e vocês viram contatos." : "Seu código aparece assim que a TV falar com o serviço."), r.x + 24, r.y + 164, 660, 0, 0, .74f, a);
  } else if (pagina == RE_PAG_PERFIS) ftv_texto(TXT_G22M, i18n("Escolha um perfil para adicionar aos seus amigos."), X + 36, y + 20, 688, 0, 0, .74f, a);
  else if (textoVazio()) txt_bloco(TXT_G22M, textoVazio(), 214, 213, 210, X + 36, y + 8, 688, 31, a, 3);
  y += retvTopo();
  alvo = retv.rol; if (foco * RTV_H - RTV_H < alvo) alvo = foco * RTV_H - RTV_H; if (foco * RTV_H + 2 * RTV_H > alvo + jan) alvo = foco * RTV_H + 2 * RTV_H - jan;
  if (alvo > n * RTV_H - jan) alvo = n * RTV_H - jan;
  if (alvo < 0) alvo = 0;
  anim_mola_exata(&retv.rol, &retv.vrol, alvo, dt, 11.5f, 1.0f);
  if (n) { GfxRecorteAnt rec = gfx_recorte_dentro(c.x, y - 6, c.w, jan + 12);
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < n && i < RE_MAXL; i++) {
      GfxRect r = { X + 28, y + i * RTV_H - retv.rol, 704, RTV_H - 4 };
      if ((i == foco) != pass) continue;
      ftv_foco(&retv.m[i], i == foco, dt);
      if (r.y + r.h < y - 8 || r.y > y + jan + 8) continue;
      if (pt) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, y, y + jan, ponteiroLinha, NULL, i, 0);
      retvLinha(i, r, retv.m[i].x, a);
    }
    gfx_recorte_voltar(rec); }
  if (aviso[0]) ftv_texto(TXT_G20M, aviso, X + 36, y + jan + 26, 688, 0, 0, .95f, a);
}
void recenviar_ilha(void) {
  static char tit[200]; PlrIlhaPedido p; const char *n; char q[128] = "";
  if (!aberto || !retvLigada()) return;
  n = pagina == RE_PAG_AMIGOS ? (voltaParaContatos ? "Adicionar um amigo" : "Seus amigos") : pagina == RE_PAG_PERFIS ? "Perfis desta conta" : pagina == RE_PAG_MODELOS ? "O que dizer?" : cenaTexto[0] ? "Enviar cena" : "Para quem?";
  if (cenaTexto[0] && pagina != RE_PAG_AMIGOS && pagina != RE_PAG_PERFIS) snprintf(q, sizeof q, "  \xc2\xb7  %s", rec_frase_texto(-1, cenaTexto));
  snprintf(tit, sizeof tit, "%s%s", i18n(n), q);
  memset(&p, 0, sizeof p); p.direita = tit; p.cabFontes = 1; p.semFim = 1; p.aberta = 1; p.video = 1; p.w = 760; p.h = retvAltura(); p.corpo = corpoRecenviarTv;
  plrilha_pedir(&p);
}
