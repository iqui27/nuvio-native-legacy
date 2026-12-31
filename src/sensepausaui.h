// O SENSE ABERTO DO PAINEL DE PAUSA (Fluxo 08: S-13..S-18, S-27 e S-28).
//
// Parte de senseui.c: incluido uma vez so, depois das pecas de desenho. A
// familia visual e a do Fluxo 04 (palco, campo, veu, pilulas e foco em papel
// claro); o conteudo e o Fluxo 08: a manchete do que aconteceu e as acoes a
// esquerda, "O que o Sense viu" e "Mais" a direita, e tres telas dentro do
// mesmo palco (objetivo, teste de velocidade e relatorio). O fundo e a pausa
// desfocada, capturada uma vez na abertura.
//
// Medidas em coordenadas das pranchas (1920x1080). A barra do Fluxo 04 fica 12
// abaixo da do Fluxo 08, e o conteudo desce junto (PY).
#ifndef NV_SENSEPAUSAUI_H
#define NV_SENSEPAUSAUI_H

#define PY(y) ((y) + 12.0f)
#define PS_L  (SUI_X + 32.0f)
#define PS_R  (SUI_X + 700.0f)
#define PS_RW 748.0f
#define PS_LW 620.0f
#define PS_PE 48.0f        /* do fim do conteudo a borda do palco */
#define PS_FATOS_MS 2000u  /* releitura dos fatos com a cena aberta */
#define PS_ENVIO_MS 250u

static struct {
  SensePausaFatos f;
  Uint32 lidoEm;
  DiagVazaoPausa v;
  float barra;               /* preenchimento do teste, 0..1, por mola */
  int   relEstado;           /* 1 enviando, 2 enviado, 3 falhou */
  char  relCodigo[16], relMotivo[160];
  time_t relDesde;
  Uint32 relLidoEm;
  char  volta[24];           /* a linha que abriu a tela de dentro */
  char  manchete[160], corpo[420], redeTxt[160], fonteTxt[180], playerTxt[64], veredito[220];
  int   redeCor, playerCor;  /* 0 neutro, 1 bom, 2 atencao */
  GLuint fundo;
  Uint32 fundoEm;
} P;

static const char *psResolucao(int altura) {
  return altura >= 2160 ? "4K" : altura >= 1440 ? "1440p" : altura >= 1080 ? "1080p" : altura >= 720 ? "720p" : altura > 0 ? "SD" : "";
}
static void psJuntar(char *dst, size_t cap, const char *s) {
  size_t n = strlen(dst);
  if (!s || !s[0] || n + 1 >= cap) return;
  snprintf(dst + n, cap - n, "%s%s", n ? " · " : "", s);
}

// Os textos do quadro saem dos fatos so quando eles mudam de leitura.
static void psTextos(void) {
  const SensePausaFatos *f = &P.f;
  const char *res = psResolucao(f->altura);
  int curta = f->redeMbps >= 0 && f->pedeMbps > 0 && f->redeMbps < f->pedeMbps;
  char b[200];
  if (f->travadas >= 2) snprintf(P.manchete, sizeof P.manchete, i18n("O vídeo travou %d vezes em %d minutos"), f->travadas, f->minutos);
  else snprintf(P.manchete, sizeof P.manchete, i18n(f->travadas == 1 ? "O vídeo travou uma vez em %d minutos"
                                                                     : "O vídeo não travou nos últimos %d minutos"), f->minutos);
  P.corpo[0] = 0;
  psJuntar(P.corpo, sizeof P.corpo, f->titulo);
  psJuntar(P.corpo, sizeof P.corpo, res);
  psJuntar(P.corpo, sizeof P.corpo, f->provedor);
  if (f->redeMbps >= 0 && f->pedeMbps > 0 && res[0]) {
    size_t n;
    snprintf(b, sizeof b, i18n(curta && f->redeCaiu ? "A rede caiu para %d Mb/s e o %s desta fonte pede %d Mb/s."
                                                    : "A rede entrega %d Mb/s e o %s desta fonte pede %d Mb/s."),
             f->redeMbps, res, f->pedeMbps);
    n = strlen(P.corpo);
    snprintf(P.corpo + n, sizeof P.corpo - n, "%s%s", n ? ". " : "", b);
  } else if (P.corpo[0]) {
    size_t n = strlen(P.corpo);
    snprintf(P.corpo + n, sizeof P.corpo - n, ".");
  }
  /* O que o Sense viu */
  P.redeCor = 0;
  if (f->redeMbps < 0) copiarTxtUi(P.redeTxt, sizeof P.redeTxt, i18n("Sem medida"));
  else if (f->pedeMbps > 0 && res[0]) {
    snprintf(P.redeTxt, sizeof P.redeTxt, i18n("%d Mb/s · o %s desta fonte pede %d Mb/s"), f->redeMbps, res, f->pedeMbps);
    P.redeCor = curta ? 2 : 1;
  } else snprintf(P.redeTxt, sizeof P.redeTxt, i18n("%d Mb/s"), f->redeMbps);
  P.fonteTxt[0] = 0;
  snprintf(b, sizeof b, "%s%s%s", res, res[0] && f->hdr ? " " : "", f->hdr == 2 ? "Dolby Vision" : f->hdr ? "HDR" : "");
  psJuntar(P.fonteTxt, sizeof P.fonteTxt, b);
  if (f->gb > 0.0) {
    snprintf(b, sizeof b, f->gb >= 9.95 ? "%.0f GB" : "%.1f GB", f->gb);
    for (char *p = b; *p; p++) if (*p == '.' && !idioma_ponto_decimal(ajustes_idioma())) *p = ',';
    psJuntar(P.fonteTxt, sizeof P.fonteTxt, b);
  }
  psJuntar(P.fonteTxt, sizeof P.fonteTxt, f->provedor);
  if (!P.fonteTxt[0]) copiarTxtUi(P.fonteTxt, sizeof P.fonteTxt, i18n("Sem dado"));
  if (f->player == SP_PLAYER_FALHOU) { copiarTxtUi(P.playerTxt, sizeof P.playerTxt, i18n("A decodificação falhou")); P.playerCor = 2; }
  else if (f->player == SP_PLAYER_PERDEU) {
    if (f->quadros == 1) copiarTxtUi(P.playerTxt, sizeof P.playerTxt, i18n("Um quadro descartado"));
    else snprintf(P.playerTxt, sizeof P.playerTxt, i18n("%d quadros descartados"), (int)f->quadros);
    P.playerCor = f->quadros >= 100 ? 2 : 0;
  } else if (f->player == SP_PLAYER_OK) { copiarTxtUi(P.playerTxt, sizeof P.playerTxt, i18n("Decodificação sem erro")); P.playerCor = 1; }
  else { copiarTxtUi(P.playerTxt, sizeof P.playerTxt, i18n("Sem dado")); P.playerCor = 0; }   /* a TV nao conta quadros */
}
static void psVeredito(void) {
  const SensePausaFatos *f = &P.f;
  int o = P.v.otimoKbps;
  const char *res = psResolucao(f->altura);
  if (P.v.estado == DIAG_VP_SEM_MEDIDA) {
    snprintf(P.veredito, sizeof P.veredito, "%s%s%s", P.v.motivo ? P.v.motivo : "", P.v.detalhe ? " " : "", P.v.detalhe ? P.v.detalhe : "");
    return;
  }
  /* os mesmos degraus de vazao_necessario_kbps, contra o p20 com folga */
  if (o >= 4000) snprintf(P.veredito, sizeof P.veredito, i18n("Dá para %s com folga."), o >= 25000 ? "4K" : o >= 8000 ? "1080p" : "720p");
  else copiarTxtUi(P.veredito, sizeof P.veredito, i18n("A rede não sustenta 720p agora."));
  if (f->pedeMbps > 0 && res[0]) {
    size_t n = strlen(P.veredito);
    P.veredito[n++] = ' ';
    snprintf(P.veredito + n, sizeof P.veredito - n, i18n("O %s desta fonte pede %d Mb/s."), res, f->pedeMbps);
  }
}
// Com a cena aberta a releitura so completa o que chega depois (a lista de
// fontes, os quadros): o que travou e a rede daquele momento ficam os da
// abertura, senao a manchete mudaria sozinha quando os 2 minutos passassem.
static void psLerFatos(int abrindo) {
  SensePausaFatos antes = P.f;
  sensepausa_ler(&P.f);
  if (!abrindo) {
    P.f.travadas = antes.travadas; P.f.minutos = antes.minutos;
    if (antes.redeMbps >= 0) { P.f.redeMbps = antes.redeMbps; P.f.redeCaiu = antes.redeCaiu; }
  }
  P.lidoEm = SDL_GetTicks();
  psTextos();
}
static int psObjetivo(void) { return diagnostico_objetivo && diagnostico_objetivo(); }
static const char *psObjetivoNome(int m) { return i18n(m ? "Desempenho" : "Qualidade"); }

static void psEnviar(void) {
  AvisosEnvio i;
  if (P.relEstado == 1) return;   /* ja no ar: so volta a acompanhar */
  P.relEstado = 1;
  P.relCodigo[0] = P.relMotivo[0] = 0;
  P.relDesde = time(NULL);
  P.relLidoEm = 0;
  if (avisos_envio_info && avisos_envio_info(&i) == 1) P.relDesde = i.quando;   /* o do app ja corria */
#ifndef AVISOS_TESTE_ENVIO
  if (avisos_enviar_registro_atual) avisos_enviar_registro_atual();
#endif
}
static void psMotivoEnvio(int motivo, int http) {
  const char *k = "O envio não deu certo.";
  switch (motivo) {
    case AVISOS_ENVIO_OFFLINE: k = "A TV está sem internet. Tente de novo quando a rede voltar."; break;
    case AVISOS_ENVIO_SERVIDOR: snprintf(P.relMotivo, sizeof P.relMotivo, i18n("O servidor recusou o registro (erro %d)."), http); return;
    case AVISOS_ENVIO_PRAZO: k = "O servidor demorou demais. Tente de novo."; break;
    case AVISOS_ENVIO_CONEXAO: k = "A conexão caiu no meio do envio."; break;
    case AVISOS_ENVIO_CONTA: k = "Falta entrar na conta para enviar o registro."; break;
    case AVISOS_ENVIO_INDISPONIVEL: k = "Esta versão não tem servidor de registros."; break;
    default: break;
  }
  copiarTxtUi(P.relMotivo, sizeof P.relMotivo, i18n(k));
}
static void psEnvioPasso(Uint32 agora) {
  AvisosEnvio i;
  if ((P.relEstado != 1 && P.relEstado != 3) || !avisos_envio_info) return;
  /* depois da falha a leitura e espacada: o app reenvia sozinho quando a rede volta */
  if (P.relLidoEm && agora - P.relLidoEm < (P.relEstado == 3 ? 4u : 1u) * PS_ENVIO_MS) return;
  P.relLidoEm = agora ? agora : 1u;
  avisos_envio_info(&i);
  if (i.quando < P.relDesde || i.estado == 0) return;
  if (i.estado == 1) { P.relEstado = 1; return; }
  if (i.estado == 2) {
    P.relEstado = 2;
    if (!i.codigo[0] || !resolverregra_codigo_exibir || !resolverregra_codigo_exibir(i.codigo, P.relCodigo, sizeof P.relCodigo))
      P.relCodigo[0] = 0;
  } else { P.relEstado = 3; psMotivoEnvio(i.motivo, i.http); }
}

// ------------------------------------------------------------------ rotas ---
static void psFocar(const char *id) {
  for (int i = 0; i < S.nTargs; i++) if (!strcmp(S.targs[i].id, id)) { S.foco = i; animarFocoAlvos(0.0f); return; }
}
// Sair da resposta para o resumo a descarta (nada mais a reabre), menos quando
// ela ainda tem um Desfazer a oferecer na ilha ao fechar.
static void psLargarResposta(void) {
  if (senseacao_escolha5_ativo()) { senseacao_escolha5_guardar(); senseacao_escolha5_descartar(); }
  if (senseacao_sofa_ativo()) senseacao_sofa_descartar();
  if (senseacao_mix_ativo()) senseacao_mix_descartar();
  if (S.resp.temUndo && S.resp.undoDisponivel && !S.resp.undoDesfeito) return;
  senseacao_limpar();
  memset(&S.resp, 0, sizeof S.resp);
  S.ultimaGenPronta = S.ultimaGenFoco = 0;
}
static void psIr(int cena) {
  int de = S.pausa;
  if (de == SP_NADA) psLargarResposta();
  if (de == SP_VELOC && cena != SP_VELOC && diagnostico_vazao_pausa_encerrar) diagnostico_vazao_pausa_encerrar();
  S.pausa = cena;
  S.est = SENSE_EST_LIVRE;
  S.overlay = OVERLAY_NENHUM;
  S.scrollY = S.scrollAlvo = 0.0f;
  if (cena == SP_VELOC) { memset(&P.v, 0, sizeof P.v); P.v.kbps = P.v.esperaMs = -1; P.barra = 0.0f; diagnostico_vazao_pausa_iniciar(); P.v.estado = DIAG_VP_MEDINDO; }
  if (cena == SP_RELAT) psEnviar();
  construirTargets(0.0f);
  psFocar(cena == SP_RESUMO ? (de > SP_RESUMO && P.volta[0] ? P.volta : "sp-voltar")
          : cena == SP_OBJETIVO ? (psObjetivo() ? "sp-desempenho" : "sp-qualidade") : "sp-principal");
  garantirFocoValido();
}
static void psAbrir(void) {
  P.volta[0] = 0;
  P.fundoEm = 0;
  if (P.relEstado != 1) P.relEstado = 0;
  memset(&P.f, 0, sizeof P.f);
  psLerFatos(1);
}
static void psFechar(void) {
  recolhida = 0;
  duracaoA = .24f;
  senseui_fechar();
}
static void psTrocar(int menor) {
  if (!sensepausa_trocar(menor)) copiarTxtUi(S.pedTela, sizeof S.pedTela, "fontes");   /* sem candidata: a lista do player */
  psFechar();
}
static void psAcionar(const SuiTarg *t) {
  const char *id = t->id;
  if (t->tipo == TARG_INPUT) {
    if (S.frase[0]) { S.pausa = SP_NADA; submeterFrase(S.frase); }
    else if (P.f.travadas > 0) {
      /* o pedido vai na forma que o motor local entende em qualquer idioma */
      S.pausa = SP_NADA;
      submeterPedido(i18n("Por que o vídeo travou?"), "por que o video trava");
    } else { S.pausa = SP_NADA; iniciarVozSeDisponivel(); construirTargets(0.0f); }
    return;
  }
  if (!strcmp(id, "sp-voltar")) { psFechar(); return; }
  if (!strcmp(id, "sp-menor")) { psTrocar(1); return; }
  if (!strcmp(id, "sp-outra")) { psTrocar(0); return; }
  if (!strcmp(id, "sp-diagnostico")) { copiarTxtUi(S.pedTela, sizeof S.pedTela, "pausa-diagnostico"); psFechar(); return; }
  if (!strcmp(id, "sp-canais")) { copiarTxtUi(S.pedTela, sizeof S.pedTela, "pausa-canais"); psFechar(); return; }
  if (!strcmp(id, "sp-objetivo") || !strcmp(id, "sp-velocidade") || !strcmp(id, "sp-relatorio")) {
    int c = id[3] == 'o' ? SP_OBJETIVO : id[3] == 'v' ? SP_VELOC : SP_RELAT;
    copiarTxtUi(P.volta, sizeof P.volta, id);
    psIr(c);
    return;
  }
  if (!strcmp(id, "sp-qualidade") || !strcmp(id, "sp-desempenho")) {
    if (diagnostico_definir_objetivo) diagnostico_definir_objetivo(id[3] == 'd');
    return;
  }
  if (!strcmp(id, "sp-repetir")) { psIr(S.pausa); return; }
  psIr(SP_RESUMO);   /* Parar teste, Voltar ao Sense, Pronto */
}

// As duas colunas, como na Saude; nos extremos o foco atravessa em vez de
// parar: Baixo nas acoes entra em "Mais", Cima no alto volta ao campo.
static void psMover(int dx, int dy) {
  const SuiTarg *c;
  float meio = PS_R, cx, cy, melhor = 1e9f;
  int col, best = -1;
  if (S.nTargs < 2) return;
  garantirFocoValido();
  c = &S.targs[S.foco];
  if (c->tipo == TARG_INPUT) { if (dy > 0) { psFocar("sp-menor"); if (S.targs[S.foco].tipo == TARG_INPUT) psFocar("sp-outra"); } return; }
  cx = c->r.x + c->r.w * 0.5f; cy = c->r.y + c->r.h * 0.5f; col = cx >= meio;
  for (int volta = 0; volta < 2 && best < 0; volta++)
    for (int i = 0; i < S.nTargs; i++) {
      const SuiTarg *t = &S.targs[i];
      float tx = t->r.x + t->r.w * 0.5f, ty = t->r.y + t->r.h * 0.5f, d;
      if (i == S.foco || t->tipo == TARG_INPUT) continue;
      if (dy) {
        if (!volta && (tx >= meio) != col) continue;
        if (dy > 0 ? ty <= cy + 1.0f : ty >= cy - 1.0f) continue;
        d = fabsf(ty - cy) * 4.0f + fabsf(tx - cx);
      } else {
        if (dx > 0 ? tx <= cx + 1.0f : tx >= cx - 1.0f) continue;
        d = fabsf(ty - cy) * 3.0f + fabsf(tx - cx);
      }
      if (d < melhor) { melhor = d; best = i; }
    }
  if (best >= 0) S.foco = best;
  else if (dy < 0) for (int i = 0; i < S.nTargs; i++) if (S.targs[i].tipo == TARG_INPUT) { S.foco = i; return; }
}
// 1 = a tecla era da cena.
static int psEvento(const SDL_Event *e) {
  SDL_Keycode k;
  if (e->type == SDL_TEXTINPUT) return S.pausa != SP_RESUMO;
  if (e->type != SDL_KEYDOWN) return 0;
  k = e->key.keysym.sym;
  if (k == SDLK_BACKSPACE && S.pausa == SP_RESUMO && S.frase[0]) return 0;
  if (nv_tecla_voltar(e)) {
    if (e->key.repeat) return 1;
    if (S.pausa == SP_RESUMO) psFechar(); else psIr(SP_RESUMO);
    return 1;
  }
  if (k == SDLK_UP || k == SDLK_DOWN) { psMover(0, k == SDLK_DOWN ? 1 : -1); return 1; }
  if (k == SDLK_LEFT || k == SDLK_RIGHT) { psMover(k == SDLK_RIGHT ? 1 : -1, 0); return 1; }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SELECT || (k == SDLK_SPACE && S.pausa != SP_RESUMO)) {
    if (!e->key.repeat && S.foco >= 0 && S.foco < S.nTargs) { SuiTarg t = S.targs[S.foco]; psAcionar(&t); }
    return 1;
  }
  return S.pausa != SP_RESUMO && !(k == SDLK_s || k == SDLK_F7 || k == SDLK_PAGEUP || e->key.keysym.scancode == (SDL_Scancode)NV_SCANCODE_CH_UP);
}
static void psPasso(float dt, Uint32 agora) {
  S.est = SENSE_EST_LIVRE;
  if (sensepausa_tocando() && S.pausa == SP_VELOC && P.v.estado == DIAG_VP_MEDINDO) { psIr(SP_RESUMO); return; }
  if (S.pausa == SP_VELOC) {
    int antes = P.v.estado, kbps = P.v.kbps;
    float alvo;
    diagnostico_vazao_pausa_ler(&P.v);
    /* entre uma fonte e a outra fica o ultimo numero: o corpo de 88 nao pisca */
    if (antes == DIAG_VP_MEDINDO && P.v.estado == DIAG_VP_MEDINDO && P.v.kbps < 0) P.v.kbps = kbps;
    alvo = P.v.estado == DIAG_VP_MEDINDO && P.v.janela > 0 && P.v.fonte[0] ? (float)P.v.segundo / (float)P.v.janela : 0.0f;
    P.barra = anim_politica_reduzida ? alvo : anim_mola(P.barra, alvo, dt, 8.0f);
    if (P.v.estado != antes) {
      if (P.v.estado != DIAG_VP_MEDINDO) psVeredito();
      construirTargets(0.0f);
      psFocar("sp-principal");
    }
  } else if (S.pausa == SP_RELAT) {
    int antes = P.relEstado;
    psEnvioPasso(agora);
    if (P.relEstado != antes) { construirTargets(0.0f); psFocar("sp-principal"); }
  } else if (agora - P.lidoEm > PS_FATOS_MS) psLerFatos(0);
}
// O que decide a tela de dentro alem de S.pausa: a cena que sai e desenhada com o dela.
static void psEstados(int *veloc, int *relatorio) { *veloc = (int)P.v.estado; *relatorio = P.relEstado; }
static void psPorEstados(int veloc, int relatorio) { P.v.estado = veloc; P.relEstado = relatorio; }
static uint32_t psCenaId(void) {
  return (5u << 28) + (uint32_t)S.pausa * 64u + (uint32_t)(S.pausa == SP_VELOC ? P.v.estado : S.pausa == SP_RELAT ? P.relEstado : 0);
}

// ---------------------------------------------------------------- medidas ---
static float psPilulaW(const char *rot, int forte, int icone) {
  return (float)txt_largura(forte ? TXT_PAPEL_BODY_L_STRONG : TXT_PAPEL_BODY_L, rot) + (icone ? 84.0f : 48.0f);
}
// Uma fileira de pilulas a partir da coluna da esquerda; a que nao cabe desce.
static void psPilula(const char *id, const char *rot, int forte, int icone, float *x, float *y, float limite) {
  float w = psPilulaW(rot, forte, icone);
  if (*x > PS_L + 1.0f && *x + w > limite) { *x = PS_L; *y += 64.0f; }
  addTargetId(TARG_PERGUNTA, 1 + (int)*y, forte, (GfxRect){ *x, *y, w, 56.0f }, rot, id);
  *x += w + 8.0f;
}
static const char *psRotuloMenor(void) {
  return P.f.alturaMenor == 1080 ? i18n("Trocar para 1080p") : i18n("Fonte menor");
}
static int psLinhasManchete(void) { return blocoTit(TXT_SENSE_56, P.manchete, 0.0f, 0.0f, PS_LW, 60.0f, 0.0f, 3); }
static int psLinhasCorpo(const char *s) { return linhasDe(TXT_PAPEL_BODY, s, PS_LW, 29.0f, 4); }

static void psConstruir(void) {
  float x = PS_L, y = 0.0f, fim = 0.0f;
  int meia = 0;
  char foco[64] = "";
  int noCampo = S.foco >= 0 && S.foco < S.nTargs && S.targs[S.foco].tipo == TARG_INPUT;
  if (S.foco >= 0 && S.foco < S.nTargs) copiarTxtUi(foco, sizeof foco, S.targs[S.foco].id);
  S.nTargs = 0;
  S.inputW = larguraPilhaFrase();
  if (S.pausa == SP_RESUMO) {
    static const char *const ID[5] = { "sp-objetivo", "sp-diagnostico", "sp-velocidade", "sp-canais", "sp-relatorio" };
    static const char *const ROT[5] = { "Objetivo", "Diagnóstico e otimização", "Teste de velocidade", "Testar canais da TV ao vivo", "Enviar relatório" };
    float ry = PY(449.0f);
    addTarget(TARG_INPUT, 0, 0, (GfxRect){ SUI_X + 32.0f, SUI_BAR_PILL_Y, S.inputW, SUI_BAR_H }, NULL);
    y = PY(170.0f) + (float)(psLinhasManchete() - 1) * 60.0f + 64.0f + (float)(psLinhasCorpo(P.corpo) - 1) * 29.0f + 34.0f;
    if (P.f.alturaMenor) psPilula("sp-menor", psRotuloMenor(), 1, 0, &x, &y, PS_R - 8.0f);
    psPilula("sp-outra", i18n("Outra fonte"), 0, 1, &x, &y, PS_R - 8.0f);
    psPilula("sp-voltar", i18n("Voltar à pausa"), 1, 0, &x, &y, PS_R - 8.0f);
    fim = y + 56.0f + PS_PE;
    for (int i = 0; i < 5; i++) {
      float h = i == 1 ? 80.0f : 64.0f;
      if (i == 3 && !P.f.contaTv) continue;
      addTargetId(TARG_PERGUNTA, 1 + (int)ry, i, (GfxRect){ PS_R, ry, PS_RW, h }, i18n(ROT[i]), ID[i]);
      ry += h;
    }
    ry += P.f.contaTv ? 20.0f : 81.0f;   /* sem conta: a nota do D-14 fica sob as linhas */
    if (ry > fim) fim = ry;
  } else if (S.pausa == SP_OBJETIVO) {
    addTargetId(TARG_PERGUNTA, 2, 0, (GfxRect){ PS_R, PY(198.0f), PS_RW, 95.0f }, i18n("Qualidade"), "sp-qualidade");
    addTargetId(TARG_PERGUNTA, 3, 1, (GfxRect){ PS_R, PY(299.0f), PS_RW, 95.0f }, i18n("Desempenho"), "sp-desempenho");
    fim = PY(394.0f) + PS_PE;
  } else if (S.pausa == SP_VELOC && P.v.estado == DIAG_VP_MEDINDO) {
    y = PY(330.0f);
    psPilula("sp-principal", i18n("Parar teste"), 1, 0, &x, &y, PS_R + PS_RW);
    fim = y + 56.0f + 47.0f;
  } else if (S.pausa == SP_VELOC) {
    y = PY(314.0f) + (float)(psLinhasCorpo(P.veredito) - 1) * 29.0f;
    psPilula("sp-principal", i18n("Voltar ao Sense"), 1, 0, &x, &y, PS_R + PS_RW);
    if (P.v.estado == DIAG_VP_PRONTO && P.f.alturaMenor) psPilula("sp-menor", psRotuloMenor(), 1, 0, &x, &y, PS_R + PS_RW);
    psPilula("sp-repetir", i18n("Testar de novo"), 0, 0, &x, &y, PS_R + PS_RW);
    fim = y + 56.0f + PS_PE;
  } else {
    const char *corpo = P.relEstado == 2 ? i18n("Código para o suporte. O relatório some sozinho em 30 dias.")
                      : P.relEstado == 3 ? P.relMotivo : "";
    meia = P.relEstado == 2 && P.relCodigo[0];
    if (P.relEstado == 2 && !P.relCodigo[0]) corpo = "";
    y = PY(meia ? 325.0f : corpo[0] ? 242.0f : 200.0f) + (float)(corpo[0] ? psLinhasCorpo(corpo) - 1 : 0) * 29.0f;
    if (P.relEstado == 3) { psPilula("sp-repetir", i18n("Tentar de novo"), 0, 0, &x, &y, PS_R - 8.0f);
                            psPilula("sp-principal", i18n("Voltar ao Sense"), 1, 0, &x, &y, PS_R - 8.0f); }
    else psPilula("sp-principal", i18n(P.relEstado == 2 ? "Pronto" : "Voltar ao Sense"), 1, 0, &x, &y, PS_R - 8.0f);
    fim = y + 56.0f + PS_PE;
    if (fim < PY(258.0f) + 19.0f + PS_PE) fim = PY(258.0f) + 19.0f + PS_PE;
  }
  S.conteudoFim = fim - PS_PE;
  S.stageH = fim - SUI_Y;
  if (S.stageH > SUI_H_MAX) S.stageH = SUI_H_MAX;
  /* a lista pode ganhar uma acao no meio: o foco segue o alvo, nao o indice */
  for (int i = 0; i < S.nTargs; i++)
    if (noCampo ? S.targs[i].tipo == TARG_INPUT : foco[0] && !strcmp(S.targs[i].id, foco)) { S.foco = i; break; }
  garantirFocoValido();
}

// ---------------------------------------------------------------- desenho ---
#define PS_CINZA 0.70f   /* rotulo e apoio: $glass-fg esmaecido */
static void psRotulo(const char *s, float x, float yc, float larg, float a) {
  txtC(TXT_PAPEL_CAPTION, s, GFX_TOK_BYTES(NV_C_GLASS_FG), x, yc, larg, PS_CINZA * a);
}
static void psPar(const char *rot, const char *val, float x, float yc, float larg, float a) {
  psRotulo(rot, x, yc, 140.0f, a);
  txtC(TXT_PAPEL_BODY_L, val, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), x + 148.0f, yc, larg - 148.0f, a);
}
// Papel claro com a tinta escura do Fluxo 04; com "Foco na cor de destaque" a
// placa e a do app e o texto segue claro. Devolve quanto a tinta escurece.
static float psPlacaFoco(GfxRect r, float raio, float f, float a) {
  float rn = normR(raio, r.h);
  if (f <= 0.01f) return 0.0f;
  gfx_sombra_caixa(r, raio, 0.0f, 10.0f, 24.0f, corPx(0, 0, 0, 0.34f * f * a));
  if (ajustes_foco_acento && gfx_foco_placa && ajustes_foco_acento() && gfx_foco_placa(r, rn, f, a)) return 0.0f;
  gfx_cor(r, rn, GFX_TOK_RGB(NV_C_HOME21_C_F8FAFF), f * a);
  if (ajustes_vidro_contorno()) gfx_anel_fora(r, rn, 3.0f, 2.0f, 1, 1, 1, 0.92f * f * a);
  return f;
}
static float psFoco(int i) { float f = S.animTarg[i]; return f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f; }
static void psDesenharPilulas(float a) {
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    GfxRect r = t->r;
    float f = psFoco(i), k;
    int c, ico = !strcmp(t->id, "sp-outra");
    if (t->tipo != TARG_PERGUNTA || r.x >= PS_R - 1.0f || r.h > 60.0f) continue;
    k = psPlacaFoco(r, 28.0f, f, a);
    if (f < 0.99f) corTok(r, 0.5f, ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_CHIP, (1.0f - f) * a);
    c = tintaMix(255, 16, k);
    if (ico) gfx_icone((GfxRect){ (float)(int)(r.x + 22.0f), (float)(int)(r.y + 17.0f), 22.0f, 22.0f }, "aj_shuffle",
                       c / 255.0f, tintaMix(255, 24, k) / 255.0f, tintaMix(255, 39, k) / 255.0f, a);
    txtC(t->idx ? TXT_PAPEL_BODY_L_STRONG : TXT_PAPEL_BODY_L, t->frase, c, tintaMix(255, 24, k), tintaMix(255, 39, k),
         r.x + (ico ? 56.0f : 24.0f), r.y + 28.0f, r.w - (ico ? 80.0f : 40.0f), a);
    registrarAlvoRecorte(i, r);
  }
}
// Uma linha da direita: icone, titulo, apoio e valor. `cor`: 0 neutro, 1 bom,
// 2 atencao (so no apoio).
static void psLinha(GfxRect r, const char *ico, const char *tit, const char *sub, int cor, const char *val, int seta, float k, float a) {
  float yc = r.y + r.h * 0.5f, dir = r.x + r.w;
  int tr = tintaMix(255, 16, k), tg = tintaMix(255, 24, k), tb = tintaMix(255, 39, k);
  gfx_icone((GfxRect){ (float)(int)(r.x + 20.0f), (float)(int)(yc - 13.0f), 26.0f, 26.0f }, ico, tr / 255.0f, tg / 255.0f, tb / 255.0f, 0.92f * a);
  if (val) {
    float w = (float)txt_largura(TXT_PAPEL_BODY_L, val);
    txtC(TXT_PAPEL_BODY_L, val, tr, tg, tb, dir - 59.0f - w, yc, w + 4.0f, PS_CINZA * a);
  }
  if (seta) gfx_icone((GfxRect){ (float)(int)(dir - 43.0f), (float)(int)(yc - 11.0f), 22.0f, 22.0f }, "aj_chevron-right", tr / 255.0f, tg / 255.0f, tb / 255.0f, 0.75f * a);
  txtC(TXT_PAPEL_BODY_L, tit, tr, tg, tb, r.x + 62.0f, sub ? yc - 13.0f : yc, PS_RW - 62.0f - (val ? 260.0f : 60.0f), a);
  if (sub) {
    unsigned tok = cor == 1 ? NV_C_PRESSURE_OK : NV_C_PRESSURE_WARN;
    if (cor) txtC(TXT_PAPEL_CAPTION, sub, GFX_TOK_BYTES(tok), r.x + 62.0f, yc + 13.0f, PS_RW - 72.0f, a);
    else txtC(TXT_PAPEL_CAPTION, sub, tr, tg, tb, r.x + 62.0f, yc + 13.0f, PS_RW - 122.0f, PS_CINZA * a);
  }
}

static void psDesenharResumo(float a) {
  static const char *const ICO[5] = { "aj_target", "aj_activity", "aj_gauge", "aj_monitor-play", "aj_send" };
  float y = PY(170.0f);
  char etapas[80];
  int n = blocoTit(TXT_SENSE_56, P.manchete, PS_L, y, PS_LW, 60.0f, a, 3);
  blocoC(TXT_PAPEL_BODY, P.corpo, TINTA_CORPO, PS_L, y + (float)(n - 1) * 60.0f + 64.0f, PS_LW, 29.0f, a, 4);
  psDesenharPilulas(a);
  psRotulo(i18n("O que o Sense viu"), PS_R, PY(149.0f), PS_RW, a);
  psLinha((GfxRect){ PS_R, PY(163.0f), PS_RW, 80.0f }, "aj_wifi", i18n("Rede"), P.redeTxt, P.redeCor, NULL, 0, 0.0f, a);
  psLinha((GfxRect){ PS_R, PY(243.0f), PS_RW, 80.0f }, "aj_hard-drive", i18n("Fonte"), P.fonteTxt, 0, NULL, 0, 0.0f, a);
  psLinha((GfxRect){ PS_R, PY(323.0f), PS_RW, 80.0f }, "aj_cpu", i18n("Player"), P.playerTxt, P.playerCor, NULL, 0, 0.0f, a);
  psRotulo(i18n("Mais"), PS_R, PY(436.0f), PS_RW, a);
  snprintf(etapas, sizeof etapas, i18n("%d etapas · até %d minutos"), 5, 8);
  y = 0.0f;
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    float f = psFoco(i), k;
    if (t->tipo != TARG_PERGUNTA || t->r.x < PS_R - 1.0f) continue;
    k = psPlacaFoco(t->r, 16.0f, f, a);
    psLinha(t->r, ICO[t->idx], t->frase, t->idx == 1 ? etapas : NULL, 0, t->idx == 0 ? psObjetivoNome(psObjetivo()) : NULL, 1, k, a);
    registrarAlvoRecorte(i, t->r);
    if (t->r.y + t->r.h > y) y = t->r.y + t->r.h;
  }
  if (!P.f.contaTv) psRotulo(i18n("«Diagnóstico da Live TV» aparece aqui quando há uma conta de TV ao vivo."), PS_R, y + 23.0f, PS_RW, a);
}
static void psDesenharObjetivo(float a) {
  static const char *const SUB[2] = { "Nitidez na resolução exibida e preferências atuais preservadas",
                                      "Fontes mais leves, menos antecipação e menor pressão de memória" };
  int atual = psObjetivo();
  tituloC(TXT_SENSE_40, i18n("Objetivo"), PS_L, PY(192.0f), PS_LW, a);
  txtC(TXT_PAPEL_BODY, i18n("O que o diagnóstico tenta melhorar nesta TV."), TINTA_CORPO, PS_L, PY(248.0f), PS_LW, a);
  psPar(i18n("Agora"), psObjetivoNome(atual), PS_L, PY(300.0f), PS_LW, a);
  psPar(i18n("Vale para"), i18n("Esta TV"), PS_L, PY(339.0f), PS_LW, a);
  psRotulo(i18n("Prioridade nesta TV"), PS_R, PY(177.0f), PS_RW, a);
  for (int i = 0; i < S.nTargs; i++) {
    const SuiTarg *t = &S.targs[i];
    float k = psPlacaFoco(t->r, 16.0f, psFoco(i), a);
    int m = t->idx, tr = tintaMix(255, 16, k), tg = tintaMix(255, 24, k), tb = tintaMix(255, 39, k);
    txtC(m == atual ? TXT_PAPEL_BODY_L_STRONG : TXT_PAPEL_BODY_L, t->frase, tr, tg, tb, t->r.x + 20.0f, t->r.y + 31.0f, 600.0f, a);
    txtC(TXT_PAPEL_BODY, i18n(SUB[m]), tr, tg, tb, t->r.x + 20.0f, t->r.y + 64.0f, 670.0f, 0.88f * a);
    if (m == atual) gfx_icone((GfxRect){ t->r.x + 703.0f, floorf(t->r.y + 34.5f), 26.0f, 26.0f }, "aj_check", tr / 255.0f, tg / 255.0f, tb / 255.0f, a);
    registrarAlvoRecorte(i, t->r);
  }
}
static void psDesenharVelocidade(float a) {
  char b[128];
  if (P.v.estado == DIAG_VP_MEDINDO) {
    GfxRect tr = { PS_L, PY(265.0f), PS_LW, 6.0f };
    if (P.v.kbps >= 0) {
      snprintf(b, sizeof b, i18n("%d Mb/s"), (P.v.kbps + 500) / 1000);
      txtC(TXT_VOD_88B, b, TINTA_FALA, PS_L, PY(192.0f), PS_LW, a);
    } else tituloC(TXT_SENSE_56, i18n("Medindo…"), PS_L, PY(192.0f), PS_LW, a);
    gfx_cor(tr, 0.5f, 1, 1, 1, 0.16f * a);
    if (P.barra > 0.004f) gfx_cor((GfxRect){ tr.x, tr.y, tr.w * (P.barra > 1.0f ? 1.0f : P.barra), 6.0f }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_F6F8FF), a);
    if (P.v.fonte[0]) snprintf(b, sizeof b, i18n("Baixando da fonte %s · %d de %d s"), P.v.fonte, P.v.segundo, P.v.janela);
    else copiarTxtUi(b, sizeof b, i18n("Perguntando as fontes a cada add-on"));
    txtC(TXT_PAPEL_CAPTION, b, TINTA_CORPO, PS_L, PY(301.0f), PS_LW, a);
    psRotulo(i18n("Medindo agora"), PS_R, PY(149.0f), PS_RW, a);
    if (P.v.esperaMs >= 0) snprintf(b, sizeof b, i18n("%d ms"), P.v.esperaMs);
    else copiarTxtUi(b, sizeof b, i18n("Medindo…"));
    psPar(i18n("Latência"), b, PS_R, PY(180.0f), PS_RW, a);
    psPar(i18n("Fonte"), P.v.fonte[0] ? P.v.fonte : i18n("Medindo…"), PS_R, PY(219.0f), PS_RW, a);
  } else {
    int ok = P.v.estado == DIAG_VP_PRONTO;
    if (ok) {
      snprintf(b, sizeof b, i18n("%d Mb/s"), (P.v.kbps + 500) / 1000);
      txtC(TXT_VOD_88B, b, TINTA_FALA, PS_L, PY(192.0f), PS_LW, a);
      psRotulo(i18n("Tamanho de arquivo que toca sem parar nesta TV"), PS_R, PY(149.0f), PS_RW, a);
      snprintf(b, sizeof b, i18n("%d Mb/s"), (P.v.p20Kbps + 500) / 1000);
      psPar(i18n("Pior trecho"), b, PS_R, PY(180.0f), PS_RW, a);
      psPar(i18n("Ótimo"), P.v.otimo, PS_R, PY(219.0f), PS_RW, a);
      psPar(i18n("Máximo"), P.v.maximo, PS_R, PY(258.0f), PS_RW, a);
      psPar(i18n("Fontes medidas"), P.v.medidas, PS_R, PY(297.0f), PS_RW, a);
    } else tituloC(TXT_SENSE_56, i18n("Sem medida"), PS_L, PY(204.0f), PS_LW, a);
    blocoC(TXT_PAPEL_BODY, P.veredito, TINTA_CORPO, PS_L, PY(280.0f), PS_LW, 29.0f, a, 4);
  }
  psDesenharPilulas(a);
}
static void psDesenharRelatorio(float a) {
  int ok = P.relEstado == 2, falhou = P.relEstado == 3, comCod = ok && P.relCodigo[0];
  unsigned tok = falhou ? NV_C_PRESSURE_WARN : NV_C_PRESSURE_OK;
  float tx = PS_L;
  if (ok || falhou) {
    gfx_icone((GfxRect){ PS_L + 1.0f, PY(143.0f), 26.0f, 26.0f }, falhou ? "aj_triangle-alert" : "aj_check", GFX_TOK_RGB(tok), a);
    tx += 40.0f;
  }
  txtC(TXT_SENSE_28, i18n(ok ? (comCod ? "Relatório enviado" : "Registro recebido") : falhou ? "Não deu para enviar" : "Enviando o registro"),
       TINTA_FALA, tx, PY(156.0f), PS_LW - 40.0f, a);
  if (comCod) {
    tituloC(TXT_SENSE_56, P.relCodigo, PS_L, PY(225.0f), PS_LW, a);
    blocoC(TXT_PAPEL_BODY, i18n("Código para o suporte. O relatório some sozinho em 30 dias."), TINTA_CORPO, PS_L, PY(291.0f), PS_LW, 29.0f, a, 4);
  } else if (falhou) blocoC(TXT_PAPEL_BODY, P.relMotivo, TINTA_CORPO, PS_L, PY(208.0f), PS_LW, 29.0f, a, 4);
  psRotulo(i18n(ok ? "O que foi junto" : "Vai junto"), PS_R, PY(149.0f), PS_RW, a);
  psPar(i18n("Sessão"), P.f.titulo[0] ? P.f.titulo : i18n("Esta sessão"), PS_R, PY(180.0f), PS_RW, a);
  psPar(i18n("Registro"), i18n("Os últimos 200 KB do registro desta sessão"), PS_R, PY(219.0f), PS_RW, a);
  psPar(i18n("Senhas e chaves"), i18n("Nunca vai"), PS_R, PY(258.0f), PS_RW, a);
  psDesenharPilulas(a);
}
static void psDesenhar(float a) {
  if (S.pausa == SP_RESUMO) psDesenharResumo(a);
  else if (S.pausa == SP_OBJETIVO) psDesenharObjetivo(a);
  else if (S.pausa == SP_VELOC) psDesenharVelocidade(a);
  else psDesenharRelatorio(a);
}
// O texto do campo na barra: a pergunta pronta, ou o nome da tela de dentro.
static const char *psCampo(void) {
  switch (S.pausa) {
    case SP_OBJETIVO: return i18n("Sense · Objetivo");
    case SP_VELOC: return i18n("Teste de velocidade");
    case SP_RELAT: return i18n("Enviar relatório");
    case SP_RESUMO: return P.f.travadas > 0 ? i18n("Por que o vídeo travou?") : NULL;
    default: return NULL;
  }
}
// A pausa desfocada por tras do veu: UMA captura por abertura, antes do veu
// (o comentario do painel anda embaixo e refaria o blur a cada quadro).
static void psFundo(GfxRect tela, float a) {
  Uint32 ag = SDL_GetTicks();
  if (!gfx_modal_blur_obter) return;
  if (!P.fundoEm || ag - P.fundoEm > 500u) P.fundo = gfx_modal_blur_obter();
  P.fundoEm = ag ? ag : 1u;
  if (P.fundo) gfx_mini_desenhar(&(GfxMini){ .tex = P.fundo, .w = gfx_modal_blur_w, .h = gfx_modal_blur_h }, tela, 0.0f, a);
}
#endif
