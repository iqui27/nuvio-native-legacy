// "CONECTE SEU SERVICO PELO CELULAR" NA FOLHA DA TV (pranchas I-23 e I-73 a I-76
// do Fluxo 08): os quatro servicos, o QR do pedido, a conta que chegou e o pedido
// vencido. A chave, o servidor do QR e o que vem depois sao os de addonguia.c; o
// celular, o desktop e a TV em pe seguem no cartao central.
#include "folhatv.h"
#include "ajustes_folha_foco.h"
enum { AGF_VOLTAR = 4, AGF_NOVO, AGF_CONCLUIR };
static Folha agF;
static int agAvulso, agRecebido, agSujo = 1, agQuadro, agResumo;   // avulso: aberto direto dos Ajustes, sem guia por tras
static char agUrl[256];

static int agFolha(void) { return tela == AG_CONECTAR && ajustes_tv(); }
static int agPedido(void) { return celb_embutido(CELB_ADDON); }
static int agVencido(void) { return agPedido() && celb_sem_qr(CELB_ADDON); }
static int agNuvem(void) { return !celb_disponivel() && nuvem_base_login()[0]; }   // sem servidor local: a pagina da conta
static void agPedir(int i) {
  serv = i; semCel = agRecebido = 0; agSujo = 1;
  if (celb_disponivel()) { if (celb_abrir_embutido(CELB_ADDON, "Conectar pelo celular")) foco = AGF_VOLTAR; else semCel = 1; }
  else if (agNuvem()) { syncDebridPedido = sync_manual_addons(); foco = AGF_VOLTAR; }
  else semCel = 1;
}
static void agLargar(void) { celb_fechar_dono(CELB_ADDON); syncDebridPedido = 0; agRecebido = 0; foco = serv; agSujo = 1; }
static void agSair(void) {
  if (agAvulso || repetirAposDebrid) sair();
  else { tela = anterior; foco = previousFocus; celb_fechar_dono(CELB_ADDON); }
}
static void agConcluir(void) { if (agAvulso) sair(); else debrid_conectado(); }
static int agAberto2(void) { return agPedido() || agRecebido || syncDebridPedido; }
static void agOk(void) {
  agSujo = 1;
  if (foco < 4) agPedir(foco);
  else if (foco == AGF_VOLTAR) agLargar();
  else if (foco == AGF_NOVO) agPedir(serv);
  else agConcluir();
}
static void agPont(int i, int b) { (void)b; if (foco != i) { foco = i; agSujo = 1; } }
static void agEvento(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  int tem = agAberto2(), venceu = agVencido();
  agSujo = 1;
  if (nv_tecla_voltar(e)) { if (tem && !agRecebido) agLargar(); else if (agRecebido) agConcluir(); else agSair(); return; }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { if (!e->key.repeat) agOk(); return; }
  if (foco < 4) {
    if (k == SDLK_LEFT && foco % 2) foco--;
    else if (k == SDLK_RIGHT && foco % 2 == 0) foco++;
    else if (k == SDLK_UP && foco > 1) foco -= 2;
    else if (k == SDLK_DOWN) { if (foco < 2) foco += 2; else if (tem) foco = agRecebido ? AGF_CONCLUIR : venceu ? AGF_NOVO : AGF_VOLTAR; }
  } else if (k == SDLK_UP) foco = serv < 2 ? 2 : serv;
  else if (k == SDLK_RIGHT && foco == AGF_NOVO) foco = AGF_VOLTAR;
  else if (k == SDLK_LEFT && foco == AGF_VOLTAR && venceu) foco = AGF_NOVO;
}
static void agServico(TfCena *c, int i, float x, float y, float w) {
  static const char *const SIG[] = { "RD", "TB", "PM", "AD" };   // sem o logo no pacote, a sigla (como o AD da prancha)
  int f = foco == i, forte = f || (agAberto2() && serv == i);
  GfxRect r = { x, y, w, 56 };
  if (f) tfFoco(c, TFF_ACENTO, r, 28);
  tfTexto(c, TXT_VOD_16M, SIG[i], x + 36, y + 28, 0, NV_C_GLASS_FG, TF_CEN);
  tfTexto(c, forte ? TXT_VOD_22B : TXT_VOD_22M, SERVICOS[i], x + 59, y + 28, 0, NV_C_GLASS_FG, TF_ESQ);
  if (!f && forte) tfRet(c, (GfxRect){ x + 54, y + 44, 20, 2 }, 1, NV_C_GLASS_FG);
  tfAlvo(c, r, agPont, NULL, i, 0);
}
static void agMontar(void) {
  TfCena *c = tfMontar(&agF, 1, agAberto2(), TF_LISTA, i18n("Conecte seu serviço pelo celular"), 0);
  char s[420], t[200];
  float y, w0 = 0, bx = 32;
  int i, venceu = agVencido(), resta = celular_restante_s(), nuvem = agNuvem();
  unsigned ponto = NV_C_STATUS_YELLOW;
  snprintf(s, sizeof s, "%s %s", i18n("Use sua conta do serviço para preparar o vídeo fora da TV."), i18n("Quando o arquivo já está pronto, ele costuma abrir mais rápido."));
  i = tfBloco(c, TXT_VOD_21R, s, 32, 84.5f, c->w - 64, 25.5f, NV_C_GLASS_FG_88, 3);
  y = 141 + 25.5f * (float)(i - 2);
  for (i = 0; i < 4; i += 2) w0 = fmaxf(w0, tfLargura(TXT_VOD_22B, SERVICOS[i]) + 88);
  for (i = 0; i < 4; i++) agServico(c, i, i % 2 ? 32 + w0 + 5 : 32, y + (i / 2) * 68, tfLargura(TXT_VOD_22B, SERVICOS[i]) + 88);
  y += 145;
  if (!agAberto2()) {
    if (semCel) { tfTexto(c, TXT_VOD_16M, i18n("Sem rede local. Conecte a TV ao Wi-Fi e aperte OK."), 32, y + 6, c->w - 64, NV_C_GLASS_FG_66, TF_ESQ); y += 34; }
    tfPronta(&agF, y + 12);
    return;
  }
  tfRet(c, (GfxRect){ 32, y, c->w - 64, 1 }, 0, NV_C_GLASS_DIVIDER);
  y += 21;
  if (agPedido() && !venceu && celular_url()[0]) snprintf(agUrl, sizeof agUrl, "%s", celular_url());
  if (nuvem) { const char *b = nuvem_base_login(), *p = strstr(b, "://"); size_t n = p ? (size_t)(p + 3 + strcspn(p + 3, "/?#") - b) : 0; if (n < sizeof agUrl) { memcpy(agUrl, b, n); agUrl[n] = 0; } }
  tfQr(c, agUrl, 32, y, 176, agRecebido ? 0.4f : venceu ? 0.28f : 1);
  tfTexto(c, TXT_VOD_16M, i18n(nuvem ? "Sincronizar addons" : "Página do Nuvio no celular"), 230, y + 58, c->w - 262, NV_C_GLASS_FG_66, TF_ESQ);
  if (agRecebido) { snprintf(s, sizeof s, i18n("Conta do %s recebida"), SERVICOS[serv]); snprintf(t, sizeof t, i18n("As fontes com %s entram na busca"), SERVICOS[serv]); ponto = NV_C_GLASS_FG; }
  else if (venceu) { const char *av = resta <= 0 ? NULL : celb_aviso_curto(CELB_ADDON);
    snprintf(s, sizeof s, "%s", i18n("O pedido expirou")); snprintf(t, sizeof t, "%s", i18n(av ? av : "O pedido venceu depois de 5 min")); ponto = NV_C_GLASS_FG_38; }
  else { snprintf(s, sizeof s, i18n("Aguardando a conta do %s"), SERVICOS[serv]);
    if (nuvem) t[0] = 0; else if (resta > 60) snprintf(t, sizeof t, i18n("Vale por mais %d min"), (resta + 59) / 60); else snprintf(t, sizeof t, i18n("Vale por mais %d s"), resta > 0 ? resta : 0); }
  tfPonto(c, 235, y + 88, ponto);
  tfTexto(c, TXT_VOD_22M, s, 248, y + 88, c->w - 280, NV_C_GLASS_FG, TF_ESQ);
  tfTexto(c, TXT_VOD_16M, t, 230, y + 120, c->w - 262, NV_C_GLASS_FG_66, TF_ESQ);
  y += 196;
  if (agRecebido) tfBotao(c, bx, y, 0, 56, i18n("Concluir"), "aj_check", TFF_ACENTO, foco == AGF_CONCLUIR, 1, agPont, NULL, AGF_CONCLUIR, 0);
  else {
    if (venceu) bx += tfBotao(c, bx, y, 0, 56, i18n("Novo pedido"), "aj_refresh-cw", TFF_ACENTO, foco == AGF_NOVO, 1, agPont, NULL, AGF_NOVO, 0) + 8;
    tfBotao(c, bx, y, 0, 56, i18n("Voltar à escolha"), "aj_arrow-left", TFF_ACENTO, foco == AGF_VOLTAR, 1, agPont, NULL, AGF_VOLTAR, 0);
  }
  tfPronta(&agF, y + 88);
}
static void agDesenhar(void) {
  int r = foco + serv * 16 + agAberto2() * 64 + agVencido() * 128 + agRecebido * 256 + semCel * 512 + celular_restante_s() / (celular_restante_s() > 60 ? 60 : 1) * 1024;
  agF.escala = ajustes_tamanho_ajustes();
  if (saindo) { tfFechar(&agF); tfDesenhar(&agF); return; }
  if (!agAberto2() && foco > 3) foco = serv;   // o Voltar do QR hospedado e do celbotao
  if (agVencido() && foco == AGF_VOLTAR && !(agResumo & 128)) foco = AGF_NOVO;   // venceu: o foco vai para refazer
  if (!agVencido() && foco == AGF_NOVO) foco = AGF_VOLTAR;
  if (agSujo || r != agResumo || !agF.montou || ++agQuadro % (ponteiro_ativo() ? 6 : 30) == 0) { agSujo = 0; agResumo = r; agMontar(); affMontada(&agF); }
  tfDesenhar(&agF);
}
// A chave chegou e valeu: quem esperava a fonte segue na hora; o resto confirma na folha.
static void agChegou(void) {
  if (repetirAposDebrid) { debrid_conectado(); return; }
  agRecebido = 1; foco = AGF_CONCLUIR; agSujo = 1;
}
#ifdef AJUSTES_TESTE
void addonguia_folha_chegou(void) { celb_fechar_dono(CELB_ADDON); agChegou(); }   // a conta recebida, sem celular na bancada
#endif
