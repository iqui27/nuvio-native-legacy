// AJUSTES · RODADA 2: OS CELULARES DO COMPANION (Conta e servicos › Celulares).
// A pagina lista os celulares pareados com esta TV, conecta outro e gerencia cada um. Quem
// manda e companion.c, o mesmo de Perfil › Celulares; aqui so ha outra vista dele.
#include "companion.h"
#include "redesaude.h"
#define CL_LINHA (-100)   // -100 - i: o celular i, como foco sem opcao (psLink)
#define CL_MAX   10       // cabem na pagina; os outros ficam em Perfil › Celulares
enum { CL_FORA = 0, CL_CONECTAR, CL_GERIR };
enum { CL_F_PERFIL = 0, CL_F_CASA, CL_F_CANCELAR, CL_F_OUTRO, CL_F_NAO, CL_F_SIM, CL_F_CHAMAR, CL_F_SAIR };
static struct { int cena, foco, casa, armado, pendente; char id[COMP_ID_MAX]; NvPerfilSessao sessao; Uint32 lido, chamou; CompPareamentoInfo par; } CL;
static CompDispositivo clD[COMP_MAX_DISPOSITIVOS];
static int clN;
static int pediuCelulares;
int ajustes_pediu_celulares(void) { int v = pediuCelulares; pediuCelulares = 0; return v; }
static int clAberta(void) { return CL.cena != CL_FORA; }
int ajustes_celular_pareando(void) { return CL.cena == CL_CONECTAR; }   // a pergunta do pareamento e desta pagina
#if defined(AJUSTES_TESTE) || defined(NV_TESTE_TECLADOCEL)
#include "../tests/ajustes_celular_falso.inc"
#else
static int clImpede(void) {   // 1 sem conta, 2 perfil infantil, 3 sem internet
  return perfil_infantil_ativo() ? 2 : !sessao_logada() || !companion_disponivel() ? 1 : rede_saude_offline() ? 3 : 0;
}
static int clLista(CompDispositivo *d, int max) { return companion_dispositivos(d, max); }
static int clCarregando(void) { return companion_carregando_dispositivos(); }
static void clRecarregar(void) { companion_recarregar_dispositivos(); }
static void clParear(int escopo) { companion_iniciar_pareamento(escopo); }
static void clCancelar(void) { companion_cancelar_pareamento(); }
static void clPar(CompPareamentoInfo *p) { CompConfirmacao c; while (companion_pegar_confirmacao(&c)) {} companion_estado_pareamento(p); }
static void clDecidir(const char *id, int sim) { companion_confirmar_pareamento(id, sim); }
static int clChamar(const char *id) { return companion_chamar_celular(id, COMP_MOTIVO_CENTRAL); }
static int clRevogar(const char *id) { return companion_revogar(id); }
#endif
static const char *clMotivo(int m) {
  return m == 2 ? "Mude para um perfil adulto para conectar um celular." : m == 3 ? "Sem internet. O celular volta quando a conexão voltar." : "Entre no Nuvio para parear";
}
static void clLer(int agora) {
  Uint32 t = SDL_GetTicks();
  if (!agora && CL.lido && t - CL.lido < 200) return;
  CL.lido = t ? t : 1;
  clN = clImpede() == 0 || clImpede() == 3 ? clLista(clD, COMP_MAX_DISPOSITIVOS) : 0;
}
static const CompDispositivo *clAtual(void) { int i; for (i = 0; i < clN; i++) if (!strcmp(clD[i].celId, CL.id)) return &clD[i]; return NULL; }
static const char *clVisto(const CompDispositivo *d, char *b, size_t n) {
  int dias = d->vistoEm ? (int)(difftime(time(NULL), (time_t)d->vistoEm) / 86400) : 0;
  if (d->online) return i18n("Online agora");
  if (dias < 2) return i18n("Desconectado");
  snprintf(b, n, i18n("Visto há %d dias"), dias);
  return b;
}
static const char *clEscopo(int casa) { return casa ? "Perfis desta TV" : "Só este perfil"; }
static const char *clResumo(void) {   // o valor da linha
  static char b[64];
  clLer(0);
  if (!clN) return i18n("Nenhum");
  if (clN == 1) return clD[0].nome;
  snprintf(b, sizeof b, i18n("%d celulares"), clN);
  return b;
}

// --- A PAGINA: os itens saem da lista de verdade ------------------------------------------
static const PsPagina *clPagina(void) {
  static PsPagina p;
  static char det[CL_MAX][160];
  int i, n = 0, m = clImpede();
  char v[64];
  clLer(0);
  memset(&p, 0, sizeof p);
  p.peca = "celulares"; p.tit = "Seu celular junto da TV"; p.chave = -1;
  p.res = m ? clMotivo(m) : "Digite, busque e controle a TV pelo celular. Não precisa instalar nada.";
#define CL_IT(...) p.it[n++] = (PsItem){ __VA_ARGS__ }
  if (clN) {
    CL_IT(PS_SUB, -1, -1, "Conectados a esta TV");
    for (i = 0; i < clN && i < CL_MAX; i++) {
      snprintf(det[i], sizeof det[i], "%s · %s", clVisto(&clD[i], v, sizeof v), i18n(clEscopo(clD[i].escopoCasa)));
      CL_IT(PS_LINHA, (short)(CL_LINHA - i), -1, clD[i].nome[0] ? clD[i].nome : "Celular", det[i], "aj_smartphone");
    }
  } else {
    CL_IT(PS_PASSO, -1, -1, "Aponte a câmera", "A TV mostra um código e a página do Nuvio abre no celular.");
    CL_IT(PS_PASSO, -1, -1, "Permita aqui", "Você confirma com o controle quem pode entrar.");
    CL_IT(PS_PASSO, -1, -1, "Pronto", "Da próxima vez, é só abrir a página no celular.");
  }
  CL_IT(PS_BOTAO, AJ_CEL_CONECTAR, -1, clN ? "Conectar outro celular" : "Conectar celular", NULL, "aj_plus");
  if (clN < 3) {   // com muitos celulares, quem chegou ate aqui ja sabe
  CL_IT(PS_SUB, -1, -1, "O que dá para fazer");
  CL_IT(PS_NOTA, -1, -1, "Escrever buscas, senhas e chaves com o teclado do celular.", NULL, "aj_keyboard");
  CL_IT(PS_NOTA, -1, -1, "Pausar, avançar e trocar legenda e áudio do que está tocando.", NULL, "aj_tv-minimal-play");
  CL_IT(PS_NOTA, -1, -1, "Votar em grupo no que assistir.", NULL, "aj_vote");
  CL_IT(PS_NOTA, -1, -1, "Escrever resenhas e importar do Letterboxd.", NULL, "aj_pencil-line");
  }
  CL_IT(PS_LINHA, PS_AJ_CEL, -1, "Dúvidas sobre o celular", "Quem pode usar, segurança e o que fazer se não conectar", "aj_life-buoy");
#undef CL_IT
  return &p;
}
static const PsPagina *psViva(const char *peca);   // ajustes_r2_lugares.inc
static const PsPagina *psPg(int pag) {
  const PsPagina *p = &PS_PAGINAS[pag - 1], *v = !strcmp(p->peca, "celulares") ? clPagina() : psViva(p->peca);
  return v ? v : p;
}

// --- CONECTAR E GERENCIAR -----------------------------------------------------------------
static int clFalhou(void) { return CL.par.estado == COMP_PAR_EXPIRADO || CL.par.estado == COMP_PAR_ERRO || CL.par.estado == COMP_PAR_RECUSADO || CL.par.estado == COMP_PAR_BLOQUEADO; }
static void clFechar(void) {
  if (CL.cena == CL_CONECTAR && CL.par.estado != COMP_PAR_CONFIRMADO) clCancelar();
  CL.par.estado = COMP_PAR_NENHUM;
  CL.cena = CL_FORA; CL.armado = CL.pendente = 0; clLer(1);
}
static void clConectar(void) {
  int m = clImpede();
  if (m) { uxNotificar(clMotivo(m)); return; }
  if (!r2Ativo()) { pediuCelulares = 1; return; }   // lista, celular e desktop: a tela de Perfil › Celulares
  memset(&CL.par, 0, sizeof CL.par);
  CL.cena = CL_CONECTAR; CL.foco = CL_F_CANCELAR; CL.casa = CL.armado = CL.pendente = 0; CL.sessao = nv_perfil_sessao_ler();
  clParear(0);
}
static void clGerir(int i) {
  clLer(1);
  if (i < 0 || i >= clN) return;
  snprintf(CL.id, sizeof CL.id, "%s", clD[i].celId);
  CL.cena = CL_GERIR; CL.foco = CL_F_CHAMAR; CL.armado = 0; CL.chamou = 0; CL.sessao = nv_perfil_sessao_ler();
}
static void clPasso(void) {
  static Uint32 pediu;
  Uint32 t = SDL_GetTicks();
  if (!CL.cena) return;
  if (!r2Ativo() || !nv_perfil_sessao_atual(CL.sessao) || clImpede() == 1 || clImpede() == 2) { clFechar(); return; }
  if (t - pediu > 12000) { pediu = t; clRecarregar(); }
  if (CL.cena == CL_GERIR) { clLer(0); if (!clAtual() && !clCarregando()) clFechar(); return; }
  { int falhava = clFalhou(); clPar(&CL.par); if (clFalhou() && !falhava && !CL.pendente) CL.foco = CL_F_OUTRO; }
  if (CL.par.estado == COMP_PAR_CONFIRMADO) { clRecarregar(); clFechar(); return; }   // o aviso "Celular conectado" e do companion
  if (CL.par.estado == COMP_PAR_CONFIRMANDO) return;
  if ((CL.par.estado == COMP_PAR_PENDENTE) != CL.pendente) { CL.pendente = !CL.pendente; CL.foco = CL.pendente ? CL_F_NAO : clFalhou() ? CL_F_OUTRO : CL_F_CANCELAR; }
  if (!CL.pendente && CL.foco == CL_F_OUTRO && !clFalhou()) CL.foco = CL_F_CANCELAR;
}
static void clExecutar(int a) {
  if (CL.par.estado == COMP_PAR_CONFIRMANDO) return;
  switch (a) {
    case CL_F_PERFIL: case CL_F_CASA: if (CL.casa != (a == CL_F_CASA)) { CL.casa = a == CL_F_CASA; clParear(CL.casa); } break;
    case CL_F_CANCELAR: clFechar(); break;
    case CL_F_OUTRO: clParear(CL.casa); CL.foco = CL_F_CANCELAR; break;
    case CL_F_NAO: case CL_F_SIM:
      if (CL.par.celId[0] && CL.par.estado == COMP_PAR_PENDENTE) {
        clDecidir(CL.par.celId, a == CL_F_SIM);
        if (a == CL_F_SIM) CL.par.estado = COMP_PAR_CONFIRMANDO;
      }
      break;
    case CL_F_CHAMAR: if (clChamar(CL.id)) CL.chamou = SDL_GetTicks() | 1u; else uxNotificar("Não foi possível agora. Tente novamente."); break;
    case CL_F_SAIR:
      if (!CL.armado) { CL.armado = 1; break; }
      CL.armado = 0;
      if (!clRevogar(CL.id)) uxNotificar("Não foi possível agora. Tente novamente.");
      else { clLer(1); if (!clAtual()) clFechar(); }   // clPasso fecha após a confirmação da API
      break;
  }
}
static void clEvento(SDL_Keycode k) {
  int f = CL.foco, dx = k == SDLK_RIGHT ? 1 : k == SDLK_LEFT ? -1 : 0, dy = k == SDLK_DOWN ? 1 : k == SDLK_UP ? -1 : 0;
  if (uxVoltar(k)) {
    if (CL.par.estado == COMP_PAR_CONFIRMANDO) clFechar();
    else if (CL.armado) CL.armado = 0;
    else if (CL.pendente) clExecutar(CL_F_NAO);   // Voltar nunca permite
    else clFechar();
    return;
  }
  if (CL.par.estado == COMP_PAR_CONFIRMANDO) return;
  if (uxOk(k) || k == SDLK_SPACE) { clExecutar(f); return; }
  if (!dx && !dy) return;
  if (CL.cena == CL_GERIR) {
    if (dx < 0) { clFechar(); return; }
    if (dy) { CL.armado = 0; CL.foco = dy > 0 ? CL_F_SAIR : CL_F_CHAMAR; }
  } else if (CL.pendente) { if (dx) CL.foco = dx > 0 ? CL_F_SIM : CL_F_NAO; }
  else if (f == CL_F_PERFIL || f == CL_F_CASA) { if (dy) CL.foco = dy > 0 ? CL_F_CASA : CL_F_PERFIL; else if (dx < 0) CL.foco = clFalhou() ? CL_F_OUTRO : CL_F_CANCELAR; }
  else if (dx > 0) CL.foco = f == CL_F_OUTRO ? CL_F_CANCELAR : CL.casa ? CL_F_CASA : CL_F_PERFIL;
  else if (dx < 0) { if (f == CL_F_CANCELAR && clFalhou()) CL.foco = CL_F_OUTRO; else clFechar(); }
}
static void clPont(int i, int b) { (void)b; CL.foco = i; }
static void clAgir(int i, int b) { (void)b; CL.foco = i; clExecutar(i); }
static void clIconeDes(GfxRect r, int p, float a) {
  (void)p;
  gfx_cor(r, 0.28f, 1, 1, 1, 0.09f * a);
  gfx_icone((GfxRect){ r.x + r.w * 0.24f, r.y + r.h * 0.24f, r.w * 0.52f, r.h * 0.52f }, "aj_smartphone", GFX_TOK_RGB(NV_C_GLASS_FG), a);
}
static const char *clTitulo(void) { const CompDispositivo *d = clAtual(); return CL.cena == CL_GERIR ? d && d->nome[0] ? d->nome : i18n("Celular") : i18n("Conectar celular"); }
static void clCenaConectar(TfCena *c) {
  float cw = (c->w - 108) * 0.5f, x2 = AC_PAD + cw + 28, h = 580, y = AC_Y + h - 86, q = 280, tx = 70 + q + 28, tw = cw - q - 88, x = 70;
  int ok = CL.par.estado == COMP_PAR_PRONTO, falha = clFalhou(), i;
  const char *pg = strstr(CL.par.pagina, "://");
  char s[300], u[120];
  if (CL.pendente) {
    snprintf(s, sizeof s, i18n("%s quer se conectar"), CL.par.celNome[0] ? CL.par.celNome : i18n("Um celular"));
    acCabeca(c, -1, s, i18n("Confira se é o seu. Só quem está com o controle pode permitir."));
    acCartao(c, (GfxRect){ AC_PAD, AC_Y, c->w - 80, 430 }, AC_NEUTRO, 0);
    acFimFundo(c);
    tfLivre(c, clIconeDes, (GfxRect){ 76, AC_Y + 36, 96, 96 }, 0);
    tfTexto(c, TXT_G30B, CL.par.celNome[0] ? CL.par.celNome : i18n("Celular"), 200, AC_Y + 62, c->w - 280, AC_FG, TF_ESQ);
    snprintf(s, sizeof s, "%s: %s", i18n("Usar com"), i18n(clEscopo(CL.par.celEscopoCasa || CL.casa)));
    tfTexto(c, TXT_AJ_TEXTO, s, 200, AC_Y + 104, c->w - 280, AC_88, TF_ESQ);
    tfBloco(c, TXT_AJ_TEXTO, i18n("Este celular poderá buscar, controlar a TV, votar em grupo, escrever resenhas e importar do Letterboxd. Também poderá digitar, editar canais e fontes e ver o registro da TV."), 76, AC_Y + 172, c->w - 152, 31, AC_88, 4);
    if (CL.par.estado == COMP_PAR_CONFIRMANDO) {
      tfTexto(c, TXT_AJ_TEXTO, i18n("Conectando…"), 76, AC_Y + 366, c->w - 152, AC_FG, TF_ESQ);
      return;
    }
    x = 76;
    x += acBotao(c, x, AC_Y + 338, 0, NULL, i18n("Agora não"), CL.foco == CL_F_NAO, 1, clPont, clAgir, CL_F_NAO) + 12;
    acBotao(c, x, AC_Y + 338, 0, "aj_check", i18n("Permitir"), CL.foco == CL_F_SIM, 1, clPont, clAgir, CL_F_SIM);
    return;
  }
  acCabeca(c, -1, i18n(falha ? "Este código não vale mais" : "Conectar celular"), i18n(falha ? "Peça outro e aponte a câmera de novo." : "A TV percebe sozinha quando o celular chegar."));
  acCartao(c, (GfxRect){ AC_PAD, AC_Y, cw, h }, AC_NEUTRO, 0);
  acCartao(c, (GfxRect){ x2, AC_Y, cw, h }, AC_NEUTRO, 0);
  acFimFundo(c);
  tfTexto(c, TXT_G26B, i18n("Aponte a câmera do celular"), 70, AC_Y + 47, cw - 60, AC_FG, TF_ESQ);
  if (ok && CL.par.url[0]) tfQr(c, CL.par.url, 70, AC_Y + 86, q, 1);
  else { tfLivre(c, acFundoDes, (GfxRect){ 70, AC_Y + 86, q, q }, 80); tfIcone(c, "aj_qr-code", 70 + q * 0.5f, AC_Y + 86 + q * 0.5f, 72, AC_38); }
  snprintf(u, sizeof u, "%s", pg ? pg + 3 : CL.par.pagina);
  if (ok && u[0]) {
    tfTexto(c, TXT_AJ_18, i18n("Código"), tx, AC_Y + 186, tw, AC_66, TF_ESQ);
    tfTexto(c, TXT_VOD_38B, CL.par.codigo, tx, AC_Y + 230, tw, AC_FG, TF_ESQ);
    tfTexto(c, TXT_AJ_18, i18n("Sem câmera? Abra o endereço e digite o código:"), 70, AC_Y + 86 + q + 30, cw - 60, AC_66, TF_ESQ);
    tfTexto(c, tfLargura(TXT_G21B, u) > cw - 60 ? TXT_AJ_18 : TXT_G21B, u, 70, AC_Y + 86 + q + 58, cw - 60, AC_FG, TF_ESQ);
  }
  if (ok && CL.par.restanteS > 0) snprintf(s, sizeof s, i18n("Esperando o celular · vale por %d:%02d"), CL.par.restanteS / 60, CL.par.restanteS % 60);
  else snprintf(s, sizeof s, "%s", i18n(CL.par.estado == COMP_PAR_RECUSADO ? "Você não permitiu este celular." : CL.par.estado == COMP_PAR_EXPIRADO ? "O código venceu." : falha ? "Não foi possível agora. Tente novamente." : "Preparando o código…"));
  acEstado(c, 70, AC_Y + 86 + q + (ok ? 96 : 32), falha ? NV_C_PRESSURE_CRIT : NV_C_PRESSURE_WARN, s, cw - 60);
  if (falha) x += acBotao(c, x, y, 0, "aj_refresh-cw", i18n("Pedir outro código"), CL.foco == CL_F_OUTRO, 1, clPont, clAgir, CL_F_OUTRO) + 12;
  acBotao(c, x, y, 0, NULL, i18n("Cancelar"), CL.foco == CL_F_CANCELAR, 1, clPont, clAgir, CL_F_CANCELAR);
  tfTexto(c, TXT_G26B, i18n("Com quem ele funciona"), x2 + 30, AC_Y + 47, cw - 60, AC_FG, TF_ESQ);
  for (i = 0; i < 2; i++)
    acLinha(c, (GfxRect){ x2 + 20, AC_Y + 86 + AC_LP * (float)i, cw - 40, AC_LN }, CL.casa == i ? "aj_circle-check" : i ? "aj_users" : "aj_user-round", i18n(clEscopo(i)),
            i18n(i ? "Vale também quando outra pessoa entra." : "Só mexe no seu perfil."), CL.foco == (i ? CL_F_CASA : CL_F_PERFIL), clPont, clAgir, i ? CL_F_CASA : CL_F_PERFIL);
  acDica(c, x2 + 30, AC_Y + 296, cw - 60, "aj_globe", AC_66, i18n("A página do Nuvio abre no navegador. Não precisa instalar nada."));
  acNota(c, x2 + 30, AC_Y + h - 30, cw - 60, "aj_shield-check", i18n("Ninguém entra só com o código: a TV pergunta antes, e você decide com o controle."));
}
static void clCenaGerir(TfCena *c) {
  const CompDispositivo *d = clAtual();
  float wl = 560.0f * (c->w - 80) / 1236.0f, x2 = AC_PAD + wl + 28, w2 = c->w - AC_PAD - x2, h = 470, y;
  char v[64];
  int chamou = CL.chamou && SDL_GetTicks() - CL.chamou < 8000;
  if (!d) return;
  acCabeca(c, -1, clTitulo(), i18n("Celular conectado a esta TV."));
  acCartao(c, (GfxRect){ x2, AC_Y, w2, h }, AC_NEUTRO, 0);
  acFimFundo(c);
  acLinha(c, (GfxRect){ AC_PAD, AC_Y, wl, AC_LN }, chamou ? "aj_check" : "aj_bell-ring", i18n(chamou ? "Aviso enviado" : "Chamar este celular"),
          i18n(d->pushAtivo || d->online ? "Manda um aviso e abre o controle nele" : "Com as notificações desligadas, ele só vê com a página aberta"), CL.foco == CL_F_CHAMAR, clPont, clAgir, CL_F_CHAMAR);
  acLinha(c, (GfxRect){ AC_PAD, AC_Y + AC_LP, wl, AC_LN }, "aj_unplug", i18n(CL.armado ? "Desconectar mesmo?" : "Desconectar"),
          i18n(CL.armado ? "OK de novo desconecta. Qualquer seta cancela." : "Ele perde o acesso a esta TV na hora"), CL.foco == CL_F_SAIR, clPont, clAgir, CL_F_SAIR);
  tfLivre(c, clIconeDes, (GfxRect){ x2 + 30, AC_Y + 30, 84, 84 }, 0);
  acEstado(c, x2 + 138, AC_Y + 72, d->online ? NV_C_PRESSURE_OK : NV_C_GLASS_FG_38, clVisto(d, v, sizeof v), w2 - 168);
  y = AC_Y + 146;
  y = acDado(c, x2 + 30, y, w2 - 60, i18n("Usar com"), i18n(clEscopo(d->escopoCasa)));
  y = acDado(c, x2 + 30, y, w2 - 60, i18n("Notificações"), i18n(d->pushAtivo ? "Ligado" : "Desligado"));
  acDica(c, x2 + 30, y + 18, w2 - 60, "aj_users", AC_66, i18n("Para mudar com quem ele funciona, desconecte e conecte de novo."));
  acNota(c, x2 + 30, AC_Y + h - 30, w2 - 60, "aj_shield-check", i18n("Não reconhece este celular? Desconecte. Para voltar, ele precisa da sua permissão."));
}
