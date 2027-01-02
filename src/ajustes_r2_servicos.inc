// AJUSTES · RODADA 2: AS PAGINAS DE SERVICO.
// Onde a pessoa conecta ou preenche algo, a coluna das funcoes e a do inspetor viram uma
// pagina so. O foco continua sendo a linha da lista (focoItem): a pagina e outra forma de
// mostrar as mesmas opcoes, e OK segue o caminho de sempre. Editor aberto: voltam as colunas.
#include "ajustes_r2_servicos_dados.inc"
#include "ajustes_cena.h"
#include "ajustes_r2_celular.inc"
#define PS_AL_N 40
typedef struct { const PsItem *it; int op; float x, y, w, h; int passo; } PsAl;
static int psPag;                      // a pagina mostrada (1..), fica ate sair de cena
static float psL, psLV, psRol, psRolV; // 0 = colunas, 1 = pagina; a rolagem
static float psP[4], psPV[4];          // a placa
static int psPlacaOk, psAjuda, psDuv, psLink;   // respostas abertas; o foco num link sem opcao
static int psCompararFoco;
static int psItemDe(int op) { int i; for (i = 0; op >= 0 && i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == op) return i; return -1; }
// Escondida so porque a chave do cabecalho esta desligada: aparece, e OK liga as duas.
static int psEspera(int op) { int i = psItemDe(op); return i >= 0 && ajOpcaoDisponivel(op) && !visivelSemMais(i) && visivelSemMaisDep(i, 1); }
static int psTem(int op);
static int adVazio(void);   // ajustes_r2_lugares.inc: a conta nao tem add-ons
// Os dados da conta de TV: sempre na pagina. OK edita a conta escolhida ou, sem conta
// desse tipo, comeca uma nova.
static int psContaDoTipo(int tipo) { IptvConta c; return iptv_conta_selecionada(&c) && c.tipo == tipo; }
static int psCampoConta(int op) { return op >= 0 && ajIptvCampoTipo(op) && psItemDe(op) >= 0 && !psTem(op); }
// De outro menu (a pagina das contas mostra o "Adicionar" de cada tipo): focar a linha
// dela abriria aquele menu antes do OK (triSincronizar).
static int psMenu(void);
static int psDeFora(int op) { int i = psItemDe(op); return i >= 0 && triDono(i) != psMenu(); }
static int psVirtual(int op) { return psEspera(op) || psCampoConta(op) || psDeFora(op); }
static int psTem(int op) { int i = psItemDe(op); return i >= 0 && ajOpcaoDisponivel(op) && visivelSemMais(i); }
static int psOpDe(const PsItem *it) { return it->op >= 0 && (psTem(it->op) || (it->t == PS_CARTAO && psEspera(it->op)) || (it->t == PS_CAMPO && psCampoConta(it->op))) ? it->op : it->op2 > 0 && psTem(it->op2) ? it->op2 : it->op < -1 ? it->op : -1; }
static int psDoMenu(int menu) {
  int k;
  if (menu < 0 || TELA[menu].tipo != IT_ROT || !TELA[menu].peca || (iptvForm.tipo && strcmp(TELA[menu].peca, iptvForm.tipo == IPTV_XTREAM ? "xtream" : iptvForm.tipo == IPTV_M3U ? "m3u" : "stalker"))) return 0;
  if (!strcmp(TELA[menu].peca, "addons") && !adVazio()) return 0;   // com add-ons, a lista de sempre
  for (k = 0; k < (int)(sizeof PS_PAGINAS / sizeof *PS_PAGINAS); k++) if (!strcmp(PS_PAGINAS[k].peca, TELA[menu].peca)) return k + 1;
  return 0;
}
#include "ajustes_r2_lugares.inc"
#include "ajustes_r2_equip.inc"
static Uint32 psVista;                        // a pagina estava na tela neste instante
static float psHosp, psHospV, psEtA, psEtV;   // a cena de segundo nivel; as etapas na coluna
static int psCenaTipo(void);
static const char *psTrilha(void);
static void psCenaAtualizar(float dt, int red);
static int psMenu(void) { return triSubmenu >= 0 ? triSubmenu : focoItem; }
static int psNaPagina(void) { int m = psMenu(), k; if (r2Nivel() != 3 || m < 0 || !TELA[m].peca || (!strcmp(TELA[m].peca, "addons") && !adVazio())) return 0; for (k = 0; k < (int)(sizeof PS_PAGINAS / sizeof *PS_PAGINAS); k++) if (!strcmp(PS_PAGINAS[k].peca, TELA[m].peca)) return k + 1; return 0; }
static int psQuer(void) { int n = r2Nivel(); if (n && !triUtil && psCenaTipo()) return psNaPagina() ? psNaPagina() : psPag ? psPag : 1; return n && !triUtil && !r2FocoFora() ? psDoMenu(psMenu()) : 0; }
static int psAtiva(void) { return r2Nivel() == 3 && psQuer() > 0; }
// Conectado ou preenchido: pergunta a quem sabe; no resto, le o que a linha escreve.
static const char *psEstado(int op, int *ligado) {
  static const char *const FORA[] = { "Não configurado", "Não conectado", "Nenhuma", "Nenhum", "Desligado", "Desconectado", "Guiado", "conectar", "indisponível nesta versão", "Indisponível nesta plataforma" };
  const char *s = OPCOES[op].tipo == OP_ACAO ? ajEstadoAcao(op) : i18n(textoValor(op));
  int k;
  if (op == AJ_TRAKT || op == AJ_SIMKL) {
    *ligado = pgVincConectado(op);
    if (*ligado) return i18n("Conectado");
    return s && !strcmp(s, i18n("conectar")) ? i18n("Não conectado") : s;
  }
  if (op == AJ_DISCORD) { *ligado = ajEstadoLigado(op); if (*ligado) return i18n("Conectado"); return s && !strcmp(s, i18n("conectar")) ? i18n("Não conectado") : s; }
  if (op == AJ_JF_ENTRAR || op == AJ_EM_ENTRAR || op == AJ_PX_ENTRAR) {
    *ligado = lig(AJ_JF_LIGADO) && (op == AJ_JF_ENTRAR ? jellyfin_conectado() : op == AJ_EM_ENTRAR ? emby_conectado() : plex_conectado());
    if (!*ligado && !lig(AJ_JF_LIGADO)) return i18n("Não conectado");
    return s && s[0] ? s : i18n(*ligado ? "Conectado" : "Não conectado");
  }
  if (op == AJ_POSTER_INST || op == AJ_POSTER_CHAVE || op == AJ_POSTER_MODELO) { *ligado = !inativa(op); return i18n(*ligado ? "Em uso" : "Não configurado"); }
  if (psCampoConta(op) && !psContaDoTipo(ajIptvCampoTipo(op))) { *ligado = 0; return i18n("Não configurado"); }
  *ligado = s && s[0];
  for (k = 0; s && k < (int)(sizeof FORA / sizeof *FORA); k++) if (!strcmp(s, i18n(FORA[k])) || !strcmp(s, FORA[k])) *ligado = 0;
  if (debIdx(op) >= 0) {
    DebridStatusConta c;
    static char b[96];
    *ligado = debrid_origem(DEB_SERV[debIdx(op)]) > 0;
    if (*ligado && debrid_status_cache(debServicoDeOp(op), &c)) {
      if (c.estado == DEBRID_CONTA_RECUSADA || c.expirado) *ligado = 0;
      if (c.estado == DEBRID_CONTA_PREMIUM && c.data[0] && !c.expirado) { snprintf(b, sizeof b, i18n("premium até %s"), c.data); return b; }
    }
  }
  return s ? s : "";
}
static float psTexto(TxtEstilo e, const char *s, float x, float y, float w, float lh, float a, int linhas) {
  return txt_bloco_corta_bruto(AJ_TEXTO(e), s, 243, 242, 239, x, y, w, lh, a, linhas);
}
// O botao que pede confirmacao escreve o pedido nele mesmo.
static const char *psRotBotao(const PsItem *it, int op) { const char *s = op >= 0 && op != AJ_SAIR && sairArmado == op ? ajEstadoAcao(op) : NULL; return s && s[0] ? s : i18n(it->a); }
// Posiciona tudo. Devolve quantos; `alt` = a altura do conteudo.
static int psMontarH(int pag, float W, PsAl *al, float *alt, float cartH) {
  const PsPagina *p = psPg(pag);
  float y = 158.0f, Wi = W - 80.0f, wl = Wi, x;
  int n = 0, i, j, k, dir = 0, menu = psMenu();
  for (i = 0; i < PS_IT_N && p->it[i].t; i++) if (p->it[i].t == PS_DICA || p->it[i].t == PS_EX || p->it[i].t == PS_VIT) dir = 1;
  int perfil = !strcmp(p->peca, "perfil");
  if (perfil) y = 252.0f;
  if (dir) wl = (Wi - 28.0f) * 0.5f;
  if (p->chave >= 0 && psTem(p->chave)) al[n++] = (PsAl){ NULL, p->chave, W - 40.0f - 430.0f, 36.0f, 430.0f, 60.0f, 0 };
  for (i = 0; i < PS_IT_N && p->it[i].t; i = j) {
    int t = p->it[i].t, q[PS_IT_N], nq = 0;
    float g = t == PS_CARTAO ? 18.0f : t == PS_PASSO ? (lgPeca(pag, "tailnet") ? 4.0f : 28.0f) : 12.0f, h = t == PS_CARTAO ? cartH : t == PS_FOTO ? 134.0f : t == PS_CAMPO ? 84.0f : t == PS_LINHA ? 84.0f : t == PS_FUNC ? 64.0f : t == PS_BOTAO ? 58.0f : t == PS_SUB ? 34.0f : t == PS_PASSO ? 92.0f : 34.0f;
    for (j = i; j < PS_IT_N && p->it[j].t == t; j++) if (t == PS_SUB || t == PS_PASSO || t == PS_NOTA || psOpDe(&p->it[j]) != -1) q[nq++] = j;
    if (t == PS_VOTOS) {
      al[n++] = (PsAl){ &p->it[i], -1, 40, y, wl, 340, 0 };
      y += 370;
      continue;
    }
    if (t == PS_DICA || t == PS_EX || t == PS_VIT || !nq) continue;
    if (perfil && (t == PS_PERFIL || t == PS_SYNC || t == PS_BOTAO)) {
      float btn = psTem(AJ_SAIR) ? fminf(0.38f * wl, txt_largura(AJ_TEXTO(TXT_G21B), i18n("Sair da conta")) + 92.0f) : 0;
      const PsItem *it = &p->it[i];
      if (t == PS_PERFIL) al[n++] = (PsAl){ it, it->op, 56, 60, 140, 144, 0 };
      else if (t == PS_SYNC) al[n++] = (PsAl){ it, it->op, 198, 60, wl - btn - 208, 144, 0 };
      else al[n++] = (PsAl){ it, it->op, W - 70 - btn, 103, btn, 58, 0 };
      continue;
    }
    if (t == PS_SUB) {   // titulo de um grupo que esta TV nao tem
      int m, tem = 0;
      for (m = j; m < PS_IT_N && p->it[m].t == p->it[j].t; m++) if (psOpDe(&p->it[m]) != -1 || p->it[m].t == PS_NOTA || p->it[m].t == PS_PASSO) tem = 1;
      if (!tem) continue;
    }
    x = 40.0f;
    for (k = 0; k < nq && n < PS_AL_N; k++) {
      const PsItem *it = &p->it[q[k]];
      PsAl a = { it, psOpDe(it), 40.0f, y, wl, h, k + 1 };
      if (t == PS_CARTAO || (t == PS_PASSO && !lgPeca(pag, "tailnet")) || t == PS_FOTO) { a.w = (wl - g * (float)(nq - 1)) / (float)nq; a.x = 40.0f + (a.w + g) * (float)k; }
      else if ((t == PS_LINHA && nq == 2 && !dir) || (t == PS_FUNC && !dir)) { a.w = (wl - 20.0f) * 0.5f; a.x = 40.0f + (a.w + 20.0f) * (float)(k % 2); a.y = y + (h + (t == PS_FUNC ? 4.0f : g)) * (float)(k / 2); }
      else if (t == PS_BOTAO) { a.w = (float)txt_largura(AJ_TEXTO(TXT_G21B), psRotBotao(it, a.op)) + 92.0f; a.x = x; x += a.w + 12.0f; }
      else a.y = y + (h + g) * (float)k;
      al[n++] = a;
    }
    y = al[n - 1].y + h + (t == PS_SUB ? (lgEh(pag) ? 4.0f : 10.0f) : lgEh(pag) ? 12.0f : 28.0f);
  }
  // O que a pagina nao previu continua ao alcance.
  { int pri = 1, col = 0;
    for (i = menu + 1; menu >= 0 && i < AJ_N_TELA && TELA[i].tipo == IT_OPC && n < PS_AL_N; i++) {
      int op = TELA[i].op, ja = 0;
      if (!visivelSemMais(i) || !ajOpcaoDisponivel(op)) continue;
      for (k = 0; k < n; k++) if (al[k].op == op) ja = 1;
      if (ja) continue;
      if (pri && n < PS_AL_N - 1) { static const PsItem mais = { PS_SUB, -1, -1, "Mais opções" }; al[n++] = (PsAl){ &mais, -1, 40.0f, y, wl, 34.0f, 0 }; y += 44.0f; pri = 0; }
      al[n++] = (PsAl){ NULL, op, dir ? 40.0f : 40.0f + (float)(col % 2) * ((wl - 20.0f) * 0.5f + 20.0f), y + 66.0f * (float)(dir ? col : col / 2), dir ? wl : (wl - 20.0f) * 0.5f, 62.0f, 0 };
      col++;
    }
    if (col) y += 66.0f * (float)(dir ? col : (col + 1) / 2) + 20.0f; }
  *alt = y + 12.0f;
  return n;
}
// Sobrando altura, os cartoes crescem ate 372 e as linhas do fim descem para o pe.
static int psMontar(int pag, float W, PsAl *al, float *alt) {
  GfxRect c[4];
  float sobra, d;
  int n = psMontarH(pag, W, al, alt, 300.0f), i;
  r2Colunas(1, c);
  sobra = c[2].h - 28.0f - *alt;
  if (sobra != 0) n = psMontarH(pag, W, al, alt, 300.0f + triClamp(sobra, -60.0f, 72.0f));
  d = c[2].h - 28.0f - *alt;
  if (d > 0 && n && al[n - 1].it && al[n - 1].it->t == PS_NOTA && lgPeca(pag, "perfil")) {
    al[n - 1].y += d + 14;
    *alt += d;
  }
  if (d > 0 && n > 1 && !lgEh(pag) && al[n - 1].it && al[n - 1].it->t == PS_LINHA && al[n - 1].y > 420.0f) {
    float y = al[n - 1].y;
    for (i = n - 1; i >= 0 && al[i].it && al[i].it->t == PS_LINHA && al[i].y >= y - 1; i--) al[i].y += d;
    *alt += d;
  }
  return n;
}
static int psFocavel(const PsAl *a) { return a->op >= 0 || a->op < -1; }
static int psFoco(const PsAl *al, int n) {
  int i;
  for (i = 0; i < n; i++) if (psLink ? al[i].op == (psLink > 0 ? psLink - 1000 : psLink) : al[i].op >= 0 && al[i].op == focoOp) return i;
  return -1;
}
static float psLarg(void);
static GfxRect psPagR(void) { GfxRect c[4]; r2Colunas(1, c); c[2].w = psLarg(); return c[2]; }
static float psLarg(void) { GfxRect c[4]; r2Colunas(1, c); return c[3].x + c[3].w - c[2].x; }
static void psFocar(const PsAl *a) {
  if (a->op >= 0 && psVirtual(a->op)) psLink = 1000 + a->op;
  else if (a->op >= 0) { int i = psItemDe(a->op); psLink = 0; if (i >= 0) { triSubmenu = psMenu(); focar(i); } }
  else psLink = a->op;
}
// Uma coluna por serviço. Só oferecer conexão para uma conta ainda desligada.
static int psCompararAcoes(int ops[3]) {
  int n = 0;
  if (psTem(AJ_TRAKT) && !pgVincConectado(AJ_TRAKT)) ops[n++] = AJ_TRAKT;
  if (psTem(AJ_SIMKL) && !pgVincConectado(AJ_SIMKL)) ops[n++] = AJ_SIMKL;
  ops[n++] = -1;
  return n;
}
static void psDuvidaFocar(int i, int b) {
  (void)b;
  if (psDuv == i || PS_DUVIDAS[i].de != psAjuda) return;
  r2CascDir = i > psDuv ? 1 : -1;
  psDuv = i;
  r2Casc = r2CascV = 0;
}
static void psAjudaFechar(void) { psAjuda = 0; r2Casc = r2CascV = 0; }
static int psEvento(SDL_Keycode k) {
  PsAl al[PS_AL_N];
  float alt, ms = 1e9f;
  int n, f, i, m = -1, dx = 0, dy = 0;
  if (eqEh(psQuer())) return eqEvento(k);
  if (psAjuda) {
    if (psAjuda == PS_AJ_TRAKT) {
      int ops[3], total = psCompararAcoes(ops);
      if (psCompararFoco >= total) psCompararFoco = total - 1;
      if (uxVoltar(k)) psAjudaFechar();
      else if (k == SDLK_LEFT && psCompararFoco > 0) psCompararFoco--;
      else if (k == SDLK_RIGHT && psCompararFoco + 1 < total) psCompararFoco++;
      else if (uxOk(k)) {
        int op = ops[psCompararFoco];
        psAjudaFechar();
        if (op >= 0) {
          psLink = 0;
          focar(psItemDe(op));
          return 0;   // mesmo OK do cartão, inclusive autorização e QR
        }
      }
      return 1;
    }
    if (uxVoltar(k) || k == SDLK_LEFT) psAjudaFechar();
    else if (k == SDLK_UP || k == SDLK_DOWN) {
      int passo = k == SDLK_DOWN ? 1 : -1;
      int fim = (int)(sizeof PS_DUVIDAS / sizeof *PS_DUVIDAS);
      for (i = psDuv + passo; i >= 0 && i < fim && PS_DUVIDAS[i].de != psAjuda; i += passo) {}
      if (i >= 0 && i < fim) psDuvidaFocar(i, 0);
      else r2Bater(passo);
    }
    return 1;
  }
  if (uxOk(k) && psLink == PS_PADRAO) {
    if (lgPeca(psQuer(), "servidor") && psTem(AJ_NUVIO_BACKEND_URL)) {
      if (nvbackend_definir_url("")) uxNotificar("Ajuste salvo nesta TV.");
      else uxNotificar("Não foi possível salvar. O valor anterior foi mantido.");
    }
    return 1;
  }
  n = psMontar(psQuer(), psLarg(), al, &alt); f = psFoco(al, n);
  if (uxOk(k) && psLink > 0 && psLink != 1000 + AJ_DVR_SMB_ATIVO) {   // (essa muda aqui mesmo, em lgEvento) liga a chave do cabecalho e segue como se a linha ja estivesse la
    int op = psLink - 1000, chave = PS_PAGINAS[psQuer() - 1].chave;
    if (psCampoConta(op)) {
      int tipo = ajIptvCampoTipo(op);
      psLink = 0;
      if (psContaDoTipo(tipo) && ajIptvAlvoAtual()) { ajIptvLimparForm(); iptvForm.tipo = tipo; iptvForm.sessao = iptvAlvoSessao; }
      else op = AJ_IPTV_ADD_XTREAM + tipo - IPTV_XTREAM;
      focar(psItemDe(op)); return 0;
    }
    if (psEspera(op) && (op == AJ_POSTER_INST || op == AJ_POSTER_CHAVE || op == AJ_POSTER_MODELO)) {   // configurar um servico passa a usa-lo
      if (!definirValorDireto(AJ_POSTER_PROV, op == AJ_POSTER_INST ? PP_SPATIAL : op == AJ_POSTER_CHAVE ? PP_RPDB : PP_MODELO)) { uxNotificar("Não foi possível salvar. O valor anterior foi mantido."); return 1; }
      psLink = 0; focar(psItemDe(op)); return 0;
    }
    if (!psEspera(op)) { psLink = 0; focar(psItemDe(op)); return 0; }   // de outro menu: vai ate ele e abre
    if (chave < 0 || !definirValorDireto(chave, 0)) { uxNotificar("Não foi possível salvar. O valor anterior foi mantido."); return 1; }
    psLink = 0; focar(psItemDe(op)); return 0;
  }
  if (lgEvento(k)) return 1;
  if (uxOk(k) && psLink <= CL_LINHA) { clGerir(CL_LINHA - psLink); return 1; }
  if (uxOk(k) && psLink) {
    psCompararFoco = 0;
    if (psLink != PS_AJ_TRAKT) {
      int fim = (int)(sizeof PS_DUVIDAS / sizeof *PS_DUVIDAS);
      for (psDuv = 0; psDuv < fim && PS_DUVIDAS[psDuv].de != psLink; psDuv++) {}
      if (psDuv == fim) return 1;
    }
    psAjuda = psLink;
    r2Casc = r2CascV = 0; r2CascDir = 1; return 1;
  }
  k = pgPnSeta(k);
  if (k == SDLK_LEFT) dx = -1; else if (k == SDLK_RIGHT) dx = 1; else if (k == SDLK_UP) dy = -1; else if (k == SDLK_DOWN) dy = 1; else return 0;
  if (f < 0) return 0;
  for (i = 0; i < n; i++) {
    const PsAl *a = &al[i], *c = &al[f];
    float gap, fora, s;
    if (i == f || !psFocavel(a)) continue;
    gap = dx ? (dx > 0 ? a->x - c->x - c->w : c->x - a->x - a->w) : dy > 0 ? a->y - c->y - c->h : c->y - a->y - a->h;
    if (gap < -6) continue;
    fora = dx ? fmaxf(0, fmaxf(a->y - c->y - c->h, c->y - a->y - a->h)) : fmaxf(0, fmaxf(a->x - c->x - c->w, c->x - a->x - a->w));
    if (dx && fora > 40) continue;
    s = fmaxf(0, gap) + fora * 2 + 0.2f * (dx ? fabsf(a->y + a->h * 0.5f - c->y - c->h * 0.5f) : fabsf(a->x - c->x));
    if (s < ms) { ms = s; m = i; }
  }
  if (m >= 0) { psFocar(&al[m]); return 1; }
  if (dx < 0) { psLink = 0; return 0; }   // sai da pagina, como na lista
  if (dy) r2Bater(dy);
  return 1;
}
static void lkAtualizar(float dt, int red);   // ajustes_r2_pin.inc
static void psAtualizar(float dt, int red, int abrindo) {
  int q = psQuer(), i;
  if (q) psPag = q;
  psCenaAtualizar(dt, red);
  lgAtualizar(dt, red);
  lkAtualizar(dt, red);
  if (!psAtiva()) { psAjuda = 0; psLink = 0; if (!eqModalAberta()) eqPag = EQ_PAG_INICIO; }
  if (red || abrindo) { psL = q ? 1.0f : 0.0f; psLV = 0; }
  else psL = r2Mola(&psLV, psL, q ? 1.0f : 0.0f, dt, NV_MOTION_AJ_PAINEL_W);
  if (psAtiva() && !psAjuda && psNaPagina()) {
    PsAl al[PS_AL_N];
    GfxRect c[4];
    float alt, alvo = 0;
    int n = psMontar(q, psLarg(), al, &alt), f = psFoco(al, n);
    r2Colunas(1, c);
    if (psEntrou) {   // entrou pelo menu: o servico conectado, ou o primeiro item da pagina
      int bom = -1, l;
      psEntrou = 0;
      {
        for (i = 0; i < n; i++) if (al[i].it && psFocavel(&al[i])) {
          if (al[i].it->t == PS_PERFIL || al[i].it->t == PS_SYNC || al[i].op == AJ_SAIR) continue;
          if (bom < 0) bom = i;
          if (al[i].it->t == PS_CARTAO && al[i].op >= 0) { if (al[bom].it->t != PS_CARTAO) bom = i; psEstado(al[i].op, &l); if (l) { bom = i; break; } }
        }
        if (bom >= 0) { psFocar(&al[bom]); f = bom; psPlacaOk = 0; }
      }
    }
    if (f < 0) { for (i = 0; i < n; i++) if (psFocavel(&al[i]) && al[i].it) { psFocar(&al[i]); f = i; break; } psPlacaOk = 0; }
    if (f >= 0) {
      float d[4] = { al[f].x, al[f].y, al[f].w, al[f].h };
      if (alt > c[2].h) alvo = triClamp(al[f].y + al[f].h * 0.5f - c[2].h * 0.5f, 0, alt - c[2].h);
      if (red || !psPlacaOk) { memcpy(psP, d, sizeof d); memset(psPV, 0, sizeof psPV); psRol = alvo; psRolV = 0; psPlacaOk = 1; }
      else for (i = 0; i < 4; i++) psP[i] = anim_mola2(&psPV[i], psP[i], d[i], dt, NV_MOTION_AJ_FOCO_W);
      psRol = red ? alvo : anim_mola2(&psRolV, psRol, alvo, dt, NV_MOTION_AJ_PAINEL_W);
    }
  } else if (!psAtiva()) { psPlacaOk = 0; psRol = 0; }
  psEntrou = 0;
}
static void psPontFoco(int i, int b) {
  PsAl al[PS_AL_N];
  float alt;
  int n = psQuer() ? psMontar(psQuer(), psLarg(), al, &alt) : 0;
  (void)b;
  lgUsb.dentro = 0;
  if (!perguntaSair() && i >= 0 && i < n && psFocavel(&al[i])) { if (r2Nivel() < 3 && r2Menu(focoItem)) triSubEntrar(focoItem); psFocar(&al[i]); }
}
// Voltar com a conta em edicao na pagina: fecha a edicao e fica no mesmo campo.
static int psFecharForm(void) {
  int op = focoOp;
  if (!iptvForm.tipo || iptvForm.nova || uxEditor || !psAtiva()) return 0;
  ajIptvLimparForm(); teclado_esquecer();
  if (psCampoConta(op)) psLink = 1000 + op;
  return 1;
}
static void psMarca(const PsItem *it, float x, float y, float z, float a) {
  if (it->ic && !strncmp(it->ic, "aj_", 3)) {
    gfx_cor((GfxRect){ x, y, z, z }, 0.30f, GFX_TOK_RGB(it->cor), 0.24f * a);
    gfx_icone((GfxRect){ x + z * 0.24f, y + z * 0.24f, z * 0.52f, z * 0.52f }, it->ic, GFX_TOK_RGB(NV_C_GLASS_FG), a);
  } else if (it->ic) {
    char rel[64], p[1100];
    if (!strcmp(it->ic, "simkl")) gfx_cor((GfxRect){ x, y, z, z }, 0.16f, GFX_TOK_RGB(NV_C_GLASS_FG), a);   // o S e vazado
    snprintf(rel, sizeof rel, "ajustes/marcas/%s.png", it->ic);
    gfx_arte_caminho(rel, p, sizeof p); ajLogo(p, x, y, z, z, a);
  } else {
    TxtLinha l;
    char in[3] = { it->a[0], it->a[3], 0 };
    gfx_cor((GfxRect){ x, y, z, z }, 0.30f, GFX_TOK_RGB(it->cor), a);
    in[1] = strchr("ABCDEFGHIJKLMNOPQRSTUVWXYZ", in[1]) ? in[1] : it->a[1];
    l = txt_linha(AJ_TEXTO(TXT_G23B), in, GFX_TOK_BYTES(NV_C_AJ_FOCO_TINTA), 255);
    txt_desenhar_alpha(l, x + (z - l.w) * 0.5f, y + (z - l.h) * 0.5f, a);
  }
}
static void psDesenharItem(const PsAl *al, GfxRect r, float foco, float a);
#include "ajustes_r2_ilustracoes.inc"
static void psDesenharItem(const PsAl *al, GfxRect r, float foco, float a) {
  const PsItem *it = al->it;
  int t = it ? it->t : PS_FUNC, lig = 0, forte = foco > 0.5f;
  float yc = r.y + r.h * 0.5f;
  const char *est = al->op >= 0 ? psEstado(al->op, &lig) : "";
  if (t == PS_PERFIL) psAvatar(r, a);
  else if (t == PS_SYNC) psIdentidade(r, foco, a);
  else if (t == PS_VOTOS) psVotos(r, a);
  else if (t == PS_CARTAO) {
    acCorFunda(r, PN_CARTAO_R / r.h, it->cor, foco, a);
    psMarca(it, r.x + 26.0f, r.y + 26.0f, 52.0f, a);
    { int marca = !it->ic || strncmp(it->ic, "aj_", 3);   // nome de marca nao se traduz
      TxtLinha l = txt_linha_corta_bruta(AJ_TEXTO(TXT_AJ_TIT28), marca ? it->a : i18n(it->a), AJ_TX, r.w - 110.0f); txt_desenhar_alpha(l, r.x + 94.0f, r.y + 52.0f - l.h * 0.5f, a); }
    psTexto(TXT_AJ_SUB, i18n(it->b), r.x + 26.0f, r.y + 98.0f, r.w - 52.0f, 27.0f, 0.78f * a, 3);
    if (strcmp(it->bt, "Adicionar") && strcmp(it->bt, "Abrir")) {
    gfx_cor((GfxRect){ r.x + 26.0f, r.y + r.h - 101.0f, 10.0f, 10.0f }, 0.5f, GFX_TOK_RGB(lig ? NV_C_PRESSURE_OK : NV_C_GLASS_FG), (lig ? 1.0f : 0.3f) * a);
    { TxtLinha l = txt_linha_corta_bruta(AJ_TEXTO(TXT_AJ_18), est[0] ? est : i18n(it->bt), AJ_TX, r.w - 72.0f); txt_desenhar_alpha(l, r.x + 46.0f, r.y + r.h - 96.0f - l.h * 0.5f, (lig ? 0.95f : 0.62f) * a); }
    }
    { GfxRect q = { r.x + 26.0f, r.y + r.h - 72.0f, r.w - 52.0f, 50.0f };
      const char *bt = i18n(lig && !strcmp(it->bt, "Conectar") ? "Gerenciar" : it->bt);
      TxtLinha l;
      if (foco > 0.01f) foco_papel(q, 16, foco * a);
      l = forte ? txt_linha_corta_bruta(AJ_TEXTO(TXT_G21B), bt, GFX_TOK_BYTES(foco_tinta()), 255, q.w - 60.0f) : txt_linha_corta_bruta(AJ_TEXTO(TXT_G21B), bt, AJ_TX, q.w - 60.0f);
      txt_desenhar_alpha(l, q.x + anim_mistura(0, (q.w - l.w - 32.0f) * 0.5f, foco), q.y + (q.h - l.h) * 0.5f, a);
      gfx_icone((GfxRect){ anim_mistura(q.x + q.w - 22.0f, q.x + (q.w - l.w - 32.0f) * 0.5f + l.w + 10.0f, foco), q.y + 14.0f, 22.0f, 22.0f }, "aj_arrow-right", GFX_TOK_RGB(forte ? foco_tinta() : NV_C_GLASS_FG), (forte ? 1.0f : 0.6f) * a); }
  } else if (t == PS_CAMPO || t == PS_LINHA) {
    const char *rot = i18n(it->a), *val = it->b && !lig ? i18n(it->b) : est[0] ? est : it->b ? i18n(it->b) : "";
    TxtLinha u, v;
    if (al->op == LG_USB && lgUsbNaLista()) pn_placa(r, PN_CARTAO_R, 1, 0, a);   // o caminho ate a lista de videos
    else acNeutraFunda(r, PN_CARTAO_R / r.h, (1.0f - foco) * a);
    ajIcone(it->ic, r.x + 24.0f, yc - 14.0f, 28.0f, (0.88f + 0.12f * foco) * a);
    u = ajTxtC(t == PS_CAMPO ? TXT_AJ_18 : TXT_G23B, it->a, r.w - 150.0f); (void)rot;
    v = txt_linha_corta_bruta(AJ_TEXTO(t == PS_CAMPO ? TXT_G23B : TXT_AJ_18), val, AJ_TX, r.w - 150.0f);
    txt_desenhar_alpha(u, r.x + 72.0f, yc - 14.0f - u.h * 0.5f, (t == PS_CAMPO ? 0.62f : 1.0f) * a);
    txt_desenhar_alpha(v, r.x + 72.0f, yc + 15.0f - v.h * 0.5f, (t == PS_CAMPO ? (lig ? 1.0f : 0.5f) : 0.62f) * a);
    ajIcone(t == PS_CAMPO && forte ? "aj_pencil-line" : lgIcone(al->op) ? lgIcone(al->op) : "aj_chevron-right", r.x + r.w - 46.0f, yc - 11.0f, 22.0f, (0.45f + 0.5f * foco) * a);
  } else if (t == PS_BOTAO) {
    const char *rb = psRotBotao(it, al->op);
    TxtLinha l = txt_linha_corta_bruta(AJ_TEXTO(TXT_G21B), rb, GFX_TOK_BYTES(forte ? foco_tinta() : NV_C_GLASS_FG), 255, r.w - 76);
    ajNeutro(r, 18.0f, 0.08f, AJ_CHIP_SOL, a);
    if (foco > 0.01f) foco_papel(r, 18, foco * a);
    gfx_icone((GfxRect){ r.x + 26.0f, yc - 11.0f, 22.0f, 22.0f }, it->ic, GFX_TOK_RGB(forte ? foco_tinta() : NV_C_GLASS_FG), a);
    txt_desenhar_alpha(l, r.x + 60.0f, yc - l.h * 0.5f, a);
  } else if (t == PS_FUNC) {
    if ((it || al->y > 120.0f) && !lgPeca(psPag, "perfil")) acNeutraFunda(r, PN_CARTAO_R / r.h, (1.0f - foco) * a);
    r2Perto = foco;
    r2Linha(psItemDe(al->op), r, forte, 0, a);
    r2Perto = -1;
  } else if (t == PS_SUB) {
    int perfil = lgPeca(psPag, "perfil");
    TxtLinha l = ajTxt(perfil ? TXT_G23B : TXT_AJ_16B, it->a);
    txt_desenhar_alpha(l, r.x, yc - l.h * 0.5f, (perfil ? 1.0f : 0.55f) * a);
  } else if (t == PS_PASSO) {
    char num[8];
    TxtLinha l;
    snprintf(num, sizeof num, "%d", al->passo);
    gfx_cor((GfxRect){ r.x, r.y, 44.0f, 44.0f }, 0.5f, 1, 1, 1, 0.11f * a);
    l = txt_linha_bruta(AJ_TEXTO(TXT_G21B), num, AJ_TX); txt_desenhar_alpha(l, r.x + 22.0f - l.w * 0.5f, r.y + 22.0f - l.h * 0.5f, a);
    { float h = psTexto(TXT_G21B, i18n(it->a), r.x + 60.0f, r.y + 6.0f, r.w - 66.0f, 26.0f, a, 2);
      psTexto(TXT_AJ_18, i18n(it->b), r.x + 60.0f, r.y + 10.0f + h, r.w - 66.0f, 24.0f, 0.62f * a, 2); }
  } else if (t == PS_FOTO) {
    lgFoto(al->op, r, foco, a);
  } else if (t == PS_NOTA) {
    ajIcone(it->ic, r.x, r.y + 4.0f, 22.0f, 0.6f * a);
    psTexto(TXT_AJ_18, i18n(it->a), r.x + 34.0f, r.y + 4.0f, r.w - 40.0f, 24.0f, 0.62f * a, 2);
  }
}
static void psCabecalho(GfxRect b, const char *tit, const char *res, float w, float a) {
  TxtLinha l = txt_linha_corta_bruta(AJ_TEXTO(TXT_VOD_38B), tit, AJ_TX, w - 450.0f);
  txt_desenhar_alpha(l, b.x + 40.0f, b.y + 64.0f - l.h * 0.5f, a);
  psTexto(TXT_AJ_TEXTO, i18n(res), b.x + 40.0f, b.y + 98.0f, w, 28.0f, 0.72f * a, 1);
}
static void psAjudaDesenhar(GfxRect b, float a) {
  if (psAjuda == PS_AJ_TRAKT) { psComparar(b, a); return; }
  const PsDuvida *d = &PS_DUVIDAS[psDuv];
  float y = b.y + 158.0f, x = b.x + 40.0f + 452.0f, w = b.w - 40.0f - 452.0f - 40.0f, dx, dy, la;
  int i, k = 0;
  psCabecalho(b, i18n(psAjuda == PS_AJ_DEBRID ? "Ajuda com debrid" : psAjuda == PS_AJ_IPTV ? "Qual destas parece a sua?" : psAjuda == PS_AJ_CEL ? "Dúvidas sobre o celular" : "Ajuda com servidores pessoais"), psAjuda == PS_AJ_DEBRID ? "Entenda antes de assinar. O Nuvio funciona sem nenhum destes serviços." : psAjuda == PS_AJ_IPTV ? "Compare com a mensagem que o provedor mandou." : "Respostas curtas, na ordem em que as dúvidas aparecem.", b.w - 80.0f, a);
  for (i = 0; i < (int)(sizeof PS_DUVIDAS / sizeof *PS_DUVIDAS); i++) {
    GfxRect r = { b.x + 28.0f, y + 70.0f * (float)k, 420.0f, 64.0f };
    if (PS_DUVIDAS[i].de != psAjuda) continue;
    R2Foco *fo = r2FocoDe(R2F_DUV + i, i == psDuv);
    if (fo) { r2Erguer(r, fo); r2PlacaDesenhar(r, a * r2FocoV(fo)); r2Tinta = r2TintaDe(r2FocoV(fo)); }
    r2Rotulo(i18n(PS_DUVIDAS[i].q), i == psDuv, r.x + 22.0f, r.y + 32.0f, r.w - 40.0f, (i == psDuv ? 1.0f : 0.82f) * r2Apaga(R2A_DUV, 1, fo, R2A_LINHA) * a);
    if (fo) gfx_sem_transformar();
    r2Tinta = 0;
    if (triNavPonteiroLivre()) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, b.y, b.y + b.h, psDuvidaFocar, NULL, i, 0);
    k++;
  }
  r2CascE = r2Casc; r2CascDy = NV_MV_ENTRA_Y;
  acCartaoDes((GfxRect){ x, y, w, b.h - 198.0f }, AC_NEUTRO, a);
  la = r2CascLinha(0, &dx, &dy) * a;
  { float yy = y + 30.0f;
    int diagrama = (psAjuda == PS_AJ_SRV || psAjuda == PS_AJ_DEBRID) &&
                   (!psDuv || PS_DUVIDAS[psDuv - 1].de != psAjuda);
    if (!diagrama) {
      gfx_cor((GfxRect){ x + 36.0f, y + 36.0f + dy, 64.0f, 64.0f }, 0.3f, 1, 1, 1, 0.09f * la);
      ajIcone(d->ic, x + 52.0f, y + 52.0f + dy, 32.0f, la);
      yy = y + 128.0f;
    }
    yy += psTexto(TXT_G30B, i18n(d->q), x + 36.0f, yy + dy, w - 72.0f, 38.0f, la, 2) + 12.0f;
    la = r2CascLinha(2, &dx, &dy) * a;
    yy += psTexto(TXT_AJ_TEXTO, i18n(d->r), x + 36.0f, yy + dy, w - 72.0f, 31.0f, 0.8f * la, 4) + 26.0f;
    if (diagrama) {
      psDiagrama(x+32, yy+dy, w-64, psAjuda == PS_AJ_SRV, la);
      yy += 200;
    }
    for (i = 0; i < 4 && d->l[i]; i++) {
      float h;
      la = r2CascLinha(3 + i, &dx, &dy) * a;
      gfx_cor((GfxRect){ x + 36.0f, yy - 13.0f + dy, w - 72.0f, 1.0f }, 0, 1, 1, 1, 0.08f * la);
      ajIcone("aj_check", x + 36.0f, yy + 3.0f + dy, 22.0f, 0.7f * la);
      h = psTexto(TXT_AJ_TEXTO, i18n(d->l[i]), x + 74.0f, yy + dy, w - 110.0f, 29.0f, la, 3);
      yy += h + 26.0f;
    } }
  r2CascE = 1; r2CascDy = 0;
}
static void psDesenhar(GfxRect b, float viva, float a) {
  PsAl al[PS_AL_N];
  float alt, dy = b.y - psRol;
  int n, f, i, ativa = psAtiva();
  float some = 1.0f - triClamp(psHosp / 0.5f, 0, 1);
  const PsPagina *p;
  GfxRecorteAnt ra;
  float gt = gfx_opacidade_grupo;
  if (psNaPagina()) psVista = SDL_GetTicks();
  else if (psHosp > 0) return;   // a cena veio de uma lista: nao ha pagina por baixo
  if (!psPag || a * some <= 0.004f) return;
  a *= some;
  if (eqEh(psPag)) { eqDesenhar(b, viva, a); return; }
  p = psPg(psPag);
  gfx_opacidade_grupo = gt * a * anim_mistura(0.8f, 1.0f, viva);
  ra = gfx_recorte_dentro(b.x, b.y, b.w, b.h);
  b.w = psLarg();   // o conteudo ja nasce na largura final; a coluna que abre o descobre
  if (psAjuda && ativa) { psAjudaDesenhar(b, 1); gfx_recorte_voltar(ra); gfx_opacidade_grupo = gt; return; }
  n = psMontar(psPag, b.w, al, &alt); f = ativa ? psFoco(al, n) : -1;
  if (lgUsbNaLista()) f = -1;   // o foco esta no cartao dos videos
  if (!strcmp(p->peca, "perfil")) {
    GfxRect faixa = { b.x + 40, dy + 40, b.w - 80, 184 };
    gfx_cor(faixa, 26.0f / faixa.h, 1, 1, 1, 0.045f);
    gfx_luz_canto(faixa, 26.0f / faixa.h, 0, 0, faixa.w * 0.94f, GFX_TOK_RGB(NV_C_AVATAR_VIOLET), 0.28f);
  } else psCabecalho((GfxRect){ b.x, dy, b.w, b.h }, i18n(p->tit), p->res, b.w - 80.0f, 1);
  r2CascE = r2Casc < 1 ? r2Casc : 1; r2CascDy = NV_MV_ENTRA_Y;
  for (i = 0; i < n; i++) {
    float dx, ddy, la = r2CascLinha(i, &dx, &ddy), perto = 0;
    GfxRect r = { b.x + al[i].x, dy + al[i].y + ddy, al[i].w, al[i].h };
    if (r.y > b.y + b.h || r.y + r.h < b.y) continue;
    R2Foco *fo = r2FocoDe(R2F_PAG + i, i == f);
    if (fo) {
      int t = al[i].it ? al[i].it->t : PS_FUNC;
      perto = r2FocoV(fo);
      r2Erguer(r, fo);
      if (t != PS_CARTAO && t != PS_BOTAO && t != PS_FOTO && t != PS_VOTOS) { r2PlacaDesenhar(r, perto); r2Tinta = r2TintaDe(perto); }
    }
    if (psFocavel(&al[i])) la *= r2Apaga(R2A_PAG, f >= 0, fo, al[i].it && al[i].it->t == PS_CARTAO ? R2A_CARTAO : R2A_LINHA);
    psDesenharItem(&al[i], r, perto, la);
    r2Tinta = 0;
    if (fo) gfx_sem_transformar();
    if (psFocavel(&al[i]) && triNavPonteiroLivre() && some >= 1) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, b.y, b.y + b.h, psPontFoco, NULL, i, 0);
  }
  r2CascE = 1; r2CascDy = 0;
  { int k, dic = 0, ex = 0;   // a ajuda ao lado do formulario
    float x = b.x + 40.0f + (b.w - 80.0f + 28.0f) * 0.5f, w = (b.w - 108.0f) * 0.5f, y = dy + 158.0f, y0 = y;
    for (k = 0; k < PS_IT_N && p->it[k].t; k++) { if (p->it[k].t == PS_EX) ex++; if (p->it[k].t == PS_DICA) dic++; }
    if (ex || dic) {
      float altura = b.h - 198.0f;
      TxtLinha l = ajTxt(TXT_G23B, "Onde encontro isso?");
      acCartaoDes((GfxRect){ x, y, w, altura }, AC_NEUTRO, 1);
      ajIcone("aj_life-buoy", x + 30.0f, y + 32.0f, 26.0f, 1);
      if (!ex) l = ajTxt(TXT_G23B, !strcmp(p->peca, "servidor") ? "Quando mudar" : "Bom saber");
      txt_desenhar_alpha(l, x + 70.0f, y + 45.0f - l.h * 0.5f, 1);
      y += 84.0f;
      if (ex) {
        GfxRect q = { x + 30.0f, y, w - 60.0f, 58.0f + 46.0f * (float)ex };
        gfx_cor(q, 20.0f / q.h, 1, 1, 1, 0.045f);
        l = ajTxt(TXT_AJ_18, "Mensagem do provedor"); txt_desenhar_alpha(l, q.x + 24.0f, y + 30.0f - l.h * 0.5f, 0.62f);
        y += 52.0f;
        for (k = 0; k < PS_IT_N && p->it[k].t; k++) if (p->it[k].t == PS_EX) {
          TxtLinha u = ajTxt(TXT_AJ_SUB, p->it[k].a), v = txt_linha_bruta(AJ_TEXTO(TXT_G21B), p->it[k].b, AJ_TX);
          txt_desenhar_alpha(u, q.x + 24.0f, y + 20.0f - u.h * 0.5f, 0.66f);
          gfx_cor((GfxRect){ q.x + 36.0f + u.w, y + 2.0f, v.w + 22.0f, 36.0f }, 0.28f, 1, 1, 1, 0.10f);
          txt_desenhar_alpha(v, q.x + 47.0f + u.w, y + 20.0f - v.h * 0.5f, 1);
          y += 46.0f;
        }
        y += 34.0f;
      }
      for (k = 0; k < PS_IT_N && p->it[k].t; k++) if (p->it[k].t == PS_DICA && y < y0 + altura - 40.0f) {
        ajIcone(p->it[k].ic, x + 30.0f, y + 2.0f, 24.0f, 0.7f);
        y += psTexto(TXT_AJ_SUB, i18n(p->it[k].a), x + 68.0f, y, w - 98.0f, 28.0f, 0.82f, 3) + 20.0f;
      }
    } }
  if (lgVit(psPag)) lgVitrine((GfxRect){ b.x + 40.0f + (b.w - 80.0f + 28.0f) * 0.5f, b.y + 158.0f, (b.w - 108.0f) * 0.5f, b.h - 198.0f });
  gfx_recorte_voltar(ra);
  gfx_opacidade_grupo = gt;
}
// As colunas B e inspetor, com a pagina: o inspetor sai pela direita e B ocupa o lugar.
static void psEspalhar(GfxRect *b, GfxRect *in) {
  float xf = in->x + in->w, vao = triPx(R2_VAO);
  if (psL <= 0) return;
  in->x = anim_mistura(in->x, xf + vao, psL); in->w = xf - in->x; if (in->w < 0) in->w = 0;
  b->w = in->x - vao - b->x;
}
