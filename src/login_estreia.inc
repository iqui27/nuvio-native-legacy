// D00.1 e A01.2–6. Nenhuma sessão paralela. Só o serviço de autenticação
// pode passar de aguardando para escaneado, autorizado ou conectado.
enum { LA_CAPA = 1, LA_CELULAR, LA_EMAIL, LA_CODIGO, LA_RENOVAR, LA_CANCELAR, LA_REINICIAR };
static const E21Botao lg21Botoes[] = {
  [LA_CAPA]      = {"Voltar", NULL, 142},
  [LA_CELULAR]   = {"Usar o código QR", "aj_qr-code", 288},
  [LA_EMAIL]     = {"Usar e-mail", "aj_mail", 212},
  [LA_CODIGO]    = {"Usar código", "aj_hash", 216},
  [LA_RENOVAR]   = {"Novo código", "aj_refresh-cw", 235},
  [LA_CANCELAR]  = {"Cancelar e renovar", "aj_refresh-cw", 304},
  [LA_REINICIAR] = {"Gerar novo código", "aj_refresh-cw", 300},
};

void login_estreia_ativar(int sim) {
  int ativa = sim && layout_tv_ativo();
  if (ativa == lg21.ativa) return;
  memset(&lg21, 0, sizeof lg21);
  lg21.ativa = ativa;
}

int login_estreia_painel(void) { return lg21.painel; }

static void lg21Mostrar(int entrada) {
  lg21.painel = 1;
  lg21.codigo = entrada == LOGIN_ESTREIA_CODIGO;
  lg21.acao = lg21.anterior = 0;
  // O cartão do login anterior ficou oculto atrás da capa. Não faça o
  // formulário nascer de uma imagem velha do QR ou do aviso de erro.
  telaMotion = telaAnterior = -1;
  painelW = painelH = 0;
  painelAlvo = (GfxRect){0};
  if (entrada == LOGIN_ESTREIA_EMAIL && lgNuvem()) abrirEmail();
}

int login_estreia_abrir(int entrada) {
  if (!lg21.ativa || lg21.painel || lgConcluida() ||
      entrada < LOGIN_ESTREIA_CELULAR || entrada > LOGIN_ESTREIA_CODIGO) return 0;
  SesEstado e = lgEstado();
  if (e == SES_ESCANEADO || e == SES_TROCANDO) entrada = LOGIN_ESTREIA_CELULAR;
  lg21Mostrar(entrada);
  return 1;
}

// A URL de sessão pode continuar em memória depois de um cancelamento.
// Só há símbolo e números públicos no estado em que o servidor os aceita.
LoginEstreia login_estreia_dados(void) {
  static char prazo[64];
  LoginEstreia d = {.segundos = -1, .codigo = "", .pagina = "", .status = ""};
  if (!lg21.ativa) return d;
  d.estado = lgEstado();
  d.servidor = lgNuvem();
  d.codigoAtivo = d.servidor && LG_T(semCodigo == 0, ajustes_login_codigo() &&
                                    parear_rede_disponivel(d.estado == SES_AGUARDANDO ? lgUrl() : NULL));
  if (!d.servidor) d.status = i18n("O login não está disponível");
  else if (d.estado == SES_LOGADO) d.status = i18n("Pronto.");
  else if (d.estado == SES_TROCANDO) d.status = i18n("Autorizado. Entrando…");
  else if (d.estado == SES_ESCANEADO) d.status = i18n("Aguardando confirmação…");
  else if (d.estado == SES_ERRO) {
    d.status = i18n(lgExpirou() ? "Código expirado" : lgMotivo() == SES_QR_RECUSA ?
                    "Acesso recusado" : "Não consegui falar com o servidor.");
  } else if (modo == LG_EMAIL) d.status = i18n("E-mail");
  else if (d.estado != SES_AGUARDANDO) d.status = i18n("Preparando o código…");
  else {
    qrResolver();
    const char *codigo = d.codigoAtivo ? lgCodigo() : "";
    if (codigo[0]) d.segundos = parear_codigo_d64(codigo) ? LG_T(d64Restante, parear_rede_d64_restante()) :
                                LG_T(segundosCodigo > 0 ? lgT.segundosCodigo : -1, parear_rede_restante());
    if (d.segundos == 0 || vista() == LV_D64_EXPIRADO) {
      d.segundos = 0;
      d.status = i18n("Código expirado");
      return d;
    }
    d.qr = qrOk();
    if (codigo[0] && lgPagina()[0] && renovando != 1) {
      d.codigo = codigo;
      d.pagina = lgPagina();
    }
    if (!d.qr && !d.codigoAtivo) d.status = i18n("não consegui desenhar o código");
    else if (!d.codigoAtivo) d.status = i18n("Aguardando a autorização…");
    else if (renovando == 1) d.status = i18n("Gerando um código novo…");
    else if (renovando == 2 || lgRedeFalhou()) d.status = i18n("Código indisponível");
    else if (!d.codigo[0]) d.status = i18n("Preparando o código…");
    else if (d.segundos > 0) {
      snprintf(prazo, sizeof prazo, i18n("Válido por %d:%02d"), d.segundos / 60, d.segundos % 60);
      d.status = prazo;
    } else d.status = i18n("Aguardando a autorização…");
  }
  return d;
}

int login_estreia_qr(GfxRect r, float alfa) {
  if (alfa <= 0 || r.w <= 0 || r.h <= 0 || !login_estreia_dados().qr || !gerarTexQr()) return 0;
  // qrtex inclui quatro módulos de silêncio. Recorte só a margem já
  // desenhada pela capa, sem reamostrar os módulos nem alterar a textura.
  float dx = 4 * r.w / lgQr.q.lado, dy = 4 * r.h / lgQr.q.lado;
  GfxRecorteAnt ant = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
  float aspecto = gfx_tex_aspect_atual;
  gfx_tex_aspect_atual = 0;
  gfx_rect((GfxRect){r.x - dx, r.y - dy, r.w + 2*dx, r.h + 2*dy},
           texQr, GFX_SNAP, 0, 0, 0, 0, 1, 1, 1, alfa);
  gfx_tex_aspect_atual = aspecto;
  gfx_recorte_voltar(ant);
  return 1;
}

static int lg21Proprio(void) {
  return lgNuvem() && (modo != LG_EMAIL || lgLogada()) && vista() != LV_ERRO_REDE;
}

static int lg21Expirou(LoginEstreia d) {
  return d.segundos == 0 || lgExpirou() || vista() == LV_D64_EXPIRADO;
}

// A mesma lista governa a navegação, o ponteiro e o desenho. O foco é a
// ação, não sua posição, porque o código remoto pode chegar a qualquer hora.
static int lg21Acoes(LoginEstreia d, int a[4]) {
  int n = 0;
  if (d.estado == SES_LOGADO || d.estado == SES_TROCANDO) return 0;
  if (d.estado == SES_ESCANEADO && !lg21Expirou(d)) {
    a[0] = LA_CANCELAR;
    return 1;
  }
  if (lg21Expirou(d)) a[n++] = LA_REINICIAR;
  else if (d.estado == SES_AGUARDANDO) {
    if (lg21.codigo || !d.qr) {
      if (d.codigoAtivo && (d.codigo[0] || renovando || lgRedeFalhou())) a[n++] = LA_RENOVAR;
      if (d.qr && !d.codigo[0]) a[n++] = LA_CELULAR;
    } else if (d.codigoAtivo) a[n++] = LA_CODIGO;
  }
  a[n++] = LA_EMAIL;
  a[n++] = LA_CAPA;
  return n;
}

static int lg21Indice(const int *a, int n, int acao) {
  for (int i = 0; i < n; i++) if (a[i] == acao) return i;
  return -1;
}

static void lg21Focar(int acao) {
  if (!lg21.painel || lg21.acao == acao) return;
  lg21.anterior = lg21.acao;
  lg21.acao = acao;
  lg21.focoDesde = SDL_GetTicks();
}

static void lg21Voltar(void) {
  if (modo == LG_EMAIL) eventoEmail(0, 0, 1);
  else if (lgEstado() == SES_ESCANEADO) voltarQr();
  lg21.painel = 0;
}

static int lg21Evento(SDL_Keycode k, int ok, int voltar) {
  if (!lg21.painel || lgEstado() == SES_TROCANDO) return 1;
  if (voltar || (ok && !lgNuvem())) { lg21Voltar(); return 1; }
  if (!lg21Proprio()) return 0;
  int a[4], n = lg21Acoes(login_estreia_dados(), a);
  if (!n) return 1;
  int i = lg21Indice(a, n, lg21.acao);
  if (i < 0) {
    // Não execute um botão que acabou de substituir o que foi pressionado.
    int havia = lg21.acao;
    i = 0;
    lg21Focar(a[i]);
    if (ok && havia) return 1;
  }
  if (ehSeta(k)) {
    int j = i + (k == SDLK_LEFT || k == SDLK_UP ? -1 : 1);
    if (j < 0 || j >= n) bater(k);
    else lg21Focar(a[j]);
  } else if (ok) {
    switch (a[i]) {
      case LA_CANCELAR: case LA_CAPA: lg21Voltar(); break;
      case LA_RENOVAR: renovarCodigo(); break;
      case LA_REINICIAR: voltarQr(); lg21.acao = lg21.anterior = 0; break;
      case LA_CELULAR: lg21Mostrar(LOGIN_ESTREIA_CELULAR); break;
      case LA_EMAIL: lg21Mostrar(LOGIN_ESTREIA_EMAIL); break;
      case LA_CODIGO: lg21Mostrar(LOGIN_ESTREIA_CODIGO); break;
    }
  }
  return 1;
}

// Um toque iniciado antes de a TV detectar a leitura não pode acertar
// "Cancelar e renovar", que ocupa a posição do primeiro botão.
static int lg21AlvoVivo(int acao, int codigo) {
  int a[4];
  if (!lg21.painel || lg21.codigo != codigo || !lg21Proprio()) return 0;
  int n = lg21Acoes(login_estreia_dados(), a);
  return lg21Indice(a, n, acao) >= 0;
}
static void lg21Passar(int acao, int codigo) {
  if (lg21AlvoVivo(acao, codigo)) lg21Focar(acao);
}
static void lg21Tocar(int acao, int codigo) {
  if (!lg21AlvoVivo(acao, codigo)) return;
  lg21Focar(acao);
  lg21Evento(SDLK_RETURN, 1, 0);
}

static void lg21DesenharAcoes(LoginEstreia d, E21Quadro *q) {
  int a[4], n = lg21Acoes(d, a);
  if (!n) return;
  if (lg21Indice(a, n, lg21.acao) < 0) lg21Focar(a[0]);
  q->foco = E21_BOTOES + lg21Indice(a, n, lg21.acao);
  int ant = lg21Indice(a, n, lg21.anterior);
  q->focoAnterior = ant < 0 ? -1 : E21_BOTOES + ant;
  q->tempoFoco = SDL_GetTicks() - lg21.focoDesde;
  q->nBotoes = n;
  float x = 144;
  for (int i = 0; i < n; i++) {
    q->botoes[i] = lg21Botoes[a[i]];
    q->botoes[i].rotulo = i18n(q->botoes[i].rotulo);
    int focado = lg21.acao == a[i];
    GfxRect r = {x, 653, q->botoes[i].largura, NV_E21_H_BOTAO};
    ponteiro_alvo(r.x, r.y, r.w, r.h, lg21Passar, lg21Tocar, a[i], lg21.codigo);
    r.x += deslocX(focado);
    r.y += deslocY(focado);
    estreia21_ui_botao(q, i, r);
    x += r.w + NV_E21_VAO;
  }
}

// A01.3. O código e o endereço são dados da resposta, nunca textos de
// exemplo ou chaves de tradução. O D64 também cabe sem cortar caracteres.
static void lg21Codigo(LoginEstreia d) {
  const float x = 1194, w = 486;
  linha(TXT_VOD_19B, 30, "Código de entrada", NV_E21_APOIO, x, 345, w, 0, 1);
  TxtLinha numero = txt_linha_bruta(TXT_VOD_112S, d.codigo, 255, 255, 255, 255);
  float k = fminf(1, w / fmaxf(1, numero.w));
  txt_desenhar_rect(numero, (GfxRect){x - 5, 464 - numero.h*k/2, numero.w*k, numero.h*k},
                    GFX_TOK_RGBA(NV_E21_BRANCO));
  corRet((GfxRect){x, 565, w, 1}, 0, NV_E21_DIVISAO, 1);
  gfx_icone((GfxRect){x, 609, 24, 24}, "aj_timer", GFX_TOK_RGBA(NV_E21_SUAVE));
  linha(TXT_VOD_21M, 32, d.status, NV_E21_SUAVE, x + 38, 605, w + 60, 0, 1);
  txt_bloco_corta_bruto(TXT_VOD_28S, d.pagina, GFX_TOK_BYTES(NV_E21_BRANCO),
                        x, 667, 596, 38, 1, 3);
}

static void lg21Simbolo(const E21Quadro *q, const char *icone, unsigned cor, int confirmado) {
  gfx_anel((GfxRect){1202, 299, 366, 366}, .5f, 2, GFX_TOK_RGBA(cor) * .32f);
  corRet((GfxRect){1241, 338, 288, 288}, 144, cor, .08f);
  if (icone) gfx_icone((GfxRect){1316, 413, 138, 138}, icone, GFX_TOK_RGBA(cor));
  else gfx_arco((GfxRect){1327, 424, 116, 116}, 11, q->reduzido ? .25f : (q->agora % 1100) / 1100.f,
                .8f, GFX_TOK_RGBA(cor));
  if (confirmado) {
    corRet((GfxRect){1417, 512, 79, 79}, 39.5f, cor, 1);
    gfx_icone((GfxRect){1436, 531, 41, 41}, "aj_check", GFX_TOK_RGBA(NV_E21_TINTA));
  }
}

static void lg21Celular(LoginEstreia d) {
  GfxRect placa = {1150, 226, 451, 451};
  corRet(placa, 28, NV_E21_BRANCO, 1);
  if (!login_estreia_qr((GfxRect){1194, 270, 363, 363}, 1))
    gfx_icone((GfxRect){1327, 403, 96, 96}, "aj_circle-alert", GFX_TOK_RGBA(NV_E21_TINTA));
  if (d.codigo[0])
    d64TextoTracking(TXT_VOD_42S, 60, d.codigo, NV_E21_BRANCO, 1065, 705, 621, 1, 1, 4);
  linha(TXT_VOD_21M, 32, d.status, NV_E21_APOIO, 1030, 781, 691, 1, 1);
}

static void lg21Desenhar(Uint32 agora) {
  LoginEstreia d = login_estreia_dados();
  E21Quadro q = {.agora = agora, .reduzido = ajustes_animacoes_reduzidas(), .solido = !ajustes_vidro()};
  const char *selo = "ACESSO PELO CELULAR", *titulo, *apoio;
  unsigned cor = NV_E21_GELO_A;
  int exp = lg21Expirou(d), leitura = !exp && d.estado == SES_ESCANEADO;
  float escalaAnt = gfx_escala();
  gfx_escala_sair(1);
  estreia21_ui_fundo(&q);
  login_logo_desenhar_em((GfxRect){64, 51, 64, 64}, 1);
  if (d.estado == SES_LOGADO) {
    cor = NV_E21_OK;
    selo = "CONTA CONECTADA";
    titulo = "Tudo certo.";
    apoio = "Agora vamos preparar o Nuvio para você.";
    lg21Simbolo(&q, "aj_circle-check", cor, 0);
  } else if (d.estado == SES_TROCANDO) {
    selo = "CELULAR CONFIRMADO";
    titulo = "Entrando na TV…";
    apoio = "Estamos preparando a sessão. Seus perfis e suas preferências vêm com a conta.";
    lg21Simbolo(&q, NULL, cor, 0);
  } else if (exp) {
    cor = NV_E21_ALERTA;
    titulo = "Este código expirou";
    apoio = "O código não vale mais.";
    lg21Simbolo(&q, "aj_timer-off", cor, 0);
  } else if (leitura) {
    cor = NV_E21_OK;
    selo = "CELULAR ENCONTRADO";
    titulo = "Confira o pedido no celular.";
    apoio = "Autorize a entrada nesta TV. Se outra pessoa leu o código, cancele e gere um novo.";
    lg21Simbolo(&q, "aj_smartphone", cor, 1);
  } else if (d.estado == SES_AGUARDANDO && !lg21.codigo && d.qr) {
    titulo = "Entrar com o celular";
    apoio = "Aponte a câmera para o código e confirme no celular.";
    lg21Celular(d);
  } else if (d.codigo[0]) {
    titulo = "Entre com um código.";
    apoio = "No celular, abra o endereço ao lado e digite o código da TV.";
    lg21Codigo(d);
  } else if (d.estado == SES_AGUARDANDO && (!d.codigoAtivo || lgRedeFalhou() || renovando == 2)) {
    cor = NV_E21_ALERTA;
    titulo = "Código indisponível";
    apoio = d.qr ? "Use o QR ou entre com e-mail e senha." : "Use o e-mail e a senha da sua conta Nuvio.";
    lg21Simbolo(&q, "aj_circle-alert", cor, 0);
  } else {
    titulo = renovando == 1 ? "Gerando um código novo…" : "Preparando o código…";
    apoio = "Aguarde um instante. A TV vai mostrar o código para você usar no celular.";
    lg21Simbolo(&q, "aj_qr-code", cor, 0);
  }
  d64TextoTracking(TXT_VOD_19B, 30, i18n(selo), cor, 144, 238, 900, 0, 1, 2);
  if (leitura) {
    // Preserve as duas linhas de A01.2. Traduções mais compridas podem
    // ocupar a mesma largura livre dos títulos de uma linha.
    const char *texto = i18n(titulo);
    float altura = txt_bloco_bruto(TXT_VOD_68B, texto, 0, 0, 0, 0, 0, 625, 78, 0, 0);
    txt_bloco_corta_bruto(TXT_VOD_68B, texto, GFX_TOK_BYTES(NV_E21_BRANCO),
                          140, 304, altura > 156 ? 886 : 625, 78, 1, 2);
  } else estreia21_ui_titulo(i18n(titulo), 140, 346, 72, 886, 1);
  txt_bloco_corta_bruto(TXT_VOD_28R, i18n(apoio), GFX_TOK_BYTES(NV_E21_APOIO),
                        144, leitura ? 517 : 440, leitura ? 635 : 677, 40, 1, leitura ? 3 : 4);
  if (d.estado == SES_TROCANDO || d.estado == SES_LOGADO) {
    // Indeterminado até a sessão estar gravada. Sem porcentagem fictícia.
    float w = d.estado == SES_LOGADO ? 680 : 212;
    float x = 145 + (680 - w) * (q.reduzido ? .5f : .5f - .5f * cosf(agora % 1900 * .003307f));
    corRet((GfxRect){145, 655, 680, 6}, 3, NV_E21_DIVISAO, 1);
    corRet((GfxRect){x, 655, w, 6}, 3, cor, 1);
  } else lg21DesenharAcoes(d, &q);
  gfx_escala_sair(escalaAnt);
}
