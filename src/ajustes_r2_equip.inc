// AJUSTES · RODADA 2: EQUIPAMENTOS E CAPACIDADES (Fluxo 08 · EQ A1..L6).
// Subpagina dedicada em Esta TV › Equipamentos e capacidades, com 10 vistas internas
// (Inicio, Saidas, Formatos, Tela, Acessorios, Preferencias, Detectar, Testar audio,
// Resultados e Origem dos dados) e modais em tela cheia para o teste de canais e
// confirmacoes. Sem cores hex soltas: usa apenas tokens NV_C_* e auxiliares do app.
#include "equipamentos.h"
#include "atrasosaida.h"

enum {
  EQ_PAG_INICIO = 0,
  EQ_PAG_SAIDAS,
  EQ_PAG_FORMATOS,
  EQ_PAG_TELA,
  EQ_PAG_ACESSORIOS,
  EQ_PAG_PREFS,
  EQ_PAG_DETECTAR,
  EQ_PAG_TESTE,
  EQ_PAG_RESULTADOS,
  EQ_PAG_ORIGEM
};

enum {
  EQ_MOD_NENHUMA = 0,
  EQ_MOD_TESTE,
  EQ_MOD_RESTAURAR,
  EQ_MOD_REMOVER_CEL
};

static EquipEstado eqEst;
static int eqInit, eqCarregado;
static int eqPag = EQ_PAG_INICIO;
static int eqZona = 0;         // 0 = lista, 1 = botoes do rodape
static int eqListaFoco = 0;
static int eqBotaoFoco = 0;
static int eqModal = EQ_MOD_NENHUMA;
static int eqModalFoco = 0;
static char eqRevCelId[64], eqRevCelNome[96];

#if defined(AJUSTES_TESTE) || defined(NV_TESTE_TECLADOCEL)
static int eqPlayerTocando(void) { return 0; }
static int eqPlayerPausado(void) { return 0; }
static void eqPlayerPausar(int p) { (void)p; }
#else
static int eqPlayerTocando(void) { return player_aberto(); }
static int eqPlayerPausado(void) { return !player_vai_tocar(); }
static void eqPlayerPausar(int p) { player_pausar(p); }
#endif

static float psLarg(void);
static int eqEh(int pag) { return pag > 0 && !strcmp(PS_PAGINAS[pag - 1].peca, "equipamentos"); }
static int eqModalAberta(void) { return eqModal != EQ_MOD_NENHUMA; }

static void eqHoraAgora(char *dst, size_t n) {
  time_t ja = time(NULL);
  struct tm t;
  char hm[16];
  if (!dst || !n) return;
  if (localtime_r(&ja, &t) && strftime(hm, sizeof hm, "%H:%M", &t))
    snprintf(dst, n, "%s %s", i18n("Hoje às"), hm);
  else
    snprintf(dst, n, "%s", i18n("Agora"));
}

static void eqCaminhoArq(char *dst, size_t n) {
  dados_caminho(dst, (unsigned)n, "equipamentos.txt");
}

static void eqSalvar(void) {
  char p[512];
  eqCaminhoArq(p, sizeof p);
  equip_salvar_arquivo(&eqEst, p);
}

static EquipConexao eqInferirConexao(const char *nome) {
  if (!nome || !nome[0]) return EQUIP_CON_INTERNA;
  if (strstr(nome, "eARC") || strstr(nome, "EARC")) return EQUIP_CON_HDMI_EARC;
  if (strstr(nome, "ARC")) return EQUIP_CON_HDMI_ARC;
  if (strstr(nome, "HDMI") || strstr(nome, "hdmi") || strstr(nome, "DisplayPort")) return EQUIP_CON_HDMI;
  if (strstr(nome, "Bluetooth") || strstr(nome, "AirPods") || strstr(nome, "Headphone") || strstr(nome, "Buds")) return EQUIP_CON_BLUETOOTH;
  if (strstr(nome, "USB") || strstr(nome, "DAC")) return EQUIP_CON_USB_DAC;
  if (strstr(nome, "Optical") || strstr(nome, "SPDIF") || strstr(nome, "S/PDIF")) return EQUIP_CON_OPTICA;
  return EQUIP_CON_INTERNA;
}

// A posição na lista muda quando um aparelho entra ou sai; o id não pode.
static inline void eqSaidaId(EquipSaida *out, int grupo, const char *nome) {
  unsigned h = 2166136261u;
  for (; *nome; nome++) h = (h ^ (unsigned char)*nome) * 16777619u;
  snprintf(out->id, sizeof out->id, "s%d-%d-%08x", (int)out->conexao, grupo, h);
}

#ifdef NV_ATRASO_SAIDA
static int eqSomGrupo[EQUIP_SAIDAS_MAX];   // o grupo de atraso de cada linha
static unsigned eqSomGeracao;

static EquipConexao eqConexaoTipo(int tipo) {
  switch (tipo) {
    case 2: case 24: return EQUIP_CON_INTERNA;
    case 3: case 4:  return EQUIP_CON_FIO;
    case 6:          return EQUIP_CON_OPTICA;
    case 7: case 8: case 23: case 26: case 27: case 30: return EQUIP_CON_BLUETOOTH;
    case 9:          return EQUIP_CON_HDMI;
    case 10:         return EQUIP_CON_HDMI_ARC;
    case 11: case 12: case 22: return EQUIP_CON_USB_DAC;
    case 29:         return EQUIP_CON_HDMI_EARC;
    default:         return EQUIP_CON_DESCONHECIDA;
  }
}

// A lista do Android, com a saída em uso na primeira linha.
static void eqSaidasSistema(EquipSonda *s) {
  int rota = som_rota(), tipo = 0, ativo = -1, n;
  char nome[96];
  eqSomGeracao = som_geracao();
  memset(eqSomGrupo, 0, sizeof eqSomGrupo);
  n = som_lista(-1, NULL, NULL, 0);
  for (int i = 0; i < n && ativo < 0; i++) { som_lista(i, &tipo, NULL, 0); if (tipo == rota) ativo = i; }
  for (int k = -1; k < n && s->saidasN < EQUIP_SAIDAS_MAX; k++) {
    int i = k < 0 ? ativo : k;
    if (i < 0 || (k >= 0 && k == ativo)) continue;
    som_lista(i, &tipo, nome, sizeof nome);
    EquipSaida *out = &s->saidas[s->saidasN];
    int g = som_grupo_tipo(tipo);
    out->conexao = eqConexaoTipo(tipo);
    eqSaidaId(out, g, nome);
    out->origem = EQUIP_ORIG_SISTEMA;
    out->ativa = k < 0;
    if (out->conexao == EQUIP_CON_INTERNA) snprintf(out->nome, sizeof out->nome, "%s", i18n("Alto-falantes da TV"));
    else if (nome[0]) snprintf(out->nome, sizeof out->nome, "%s", nome);
    else snprintf(out->nome, sizeof out->nome, "%s", i18n(g == SOM_SOUNDBAR ? "Soundbar" : g == SOM_FONE ? "Fone" : equip_conexao_nome(out->conexao)));
    eqSomGrupo[s->saidasN++] = g;
  }
}

// O grupo da linha em foco nas Saídas; 0 = sem atraso por saída (sem botão).
static int eqSomFoco(void) {
  return eqListaFoco >= 0 && eqListaFoco < eqEst.sonda.saidasN ? eqSomGrupo[eqListaFoco] : SOM_DESCONHECIDA;
}
static void eqSomTexto(int grupo, char *b, size_t n) {
  int ms = som_atraso(grupo);
  snprintf(b, n, ms > 0 ? "+%d ms" : "%d ms", ms);
}
#endif

static void eqColetarSonda(EquipSonda *s) {
  int hdr = -1, dv = -1, hevc = -1, av1 = -1;
  int thd = -1, dts = -1, dtshd = -1, eac3 = -1, ac3 = -1;
  Lugar lug[LUGAR_N];
  int temLug = 0;
  int i;
  memset(s, 0, sizeof *s);
  s->hdr10 = s->dolbyVision = s->hevc = s->vp9 = s->av1 = -1;
  s->capTruehd = s->capDts = s->capDtshd = s->capEac3 = s->capAc3 = -1;

#if defined(NV_ANDROID)
  s->plataforma = EQUIP_PLAT_ANDROID_TV;
  snprintf(s->platRotulo, sizeof s->platRotulo, "Android TV");
#elif defined(NV_WEBOS)
  s->plataforma = EQUIP_PLAT_WEBOS;
  snprintf(s->platRotulo, sizeof s->platRotulo, "LG webOS");
#elif defined(NV_TPK)
  s->plataforma = EQUIP_PLAT_TIZEN;
  snprintf(s->platRotulo, sizeof s->platRotulo, "Samsung Tizen");
#elif defined(NV_IOS)
  s->plataforma = EQUIP_PLAT_IOS;
  snprintf(s->platRotulo, sizeof s->platRotulo, "iOS");
#elif defined(__APPLE__)
  s->plataforma = EQUIP_PLAT_DESKTOP;
  snprintf(s->platRotulo, sizeof s->platRotulo, "macOS");
#elif defined(_WIN32)
  s->plataforma = EQUIP_PLAT_DESKTOP;
  snprintf(s->platRotulo, sizeof s->platRotulo, "Windows");
#else
  s->plataforma = EQUIP_PLAT_DESKTOP;
  snprintf(s->platRotulo, sizeof s->platRotulo, "Linux");
#endif

  s->uiW = 1920; s->uiH = 1080;
  s->telaW = 1920; s->telaH = 1080; s->telaHz = 60;
#if !defined(AJUSTES_TESTE) && !defined(NV_TESTE_TECLADOCEL) && !defined(__EMSCRIPTEN__)
  {
    SDL_DisplayMode dm;
    if (SDL_WasInit(SDL_INIT_VIDEO) && SDL_GetCurrentDisplayMode(0, &dm) == 0 && dm.w > 0 && dm.h > 0) {
      s->telaW = dm.w; s->telaH = dm.h;
      s->telaHz = dm.refresh_rate > 0 ? dm.refresh_rate : 60;
    }
  }
#endif

  stream_capacidades(&hdr, &dv, &hevc, &av1);
  stream_audio_capacidades(&thd, &dts, &dtshd, &eac3, &ac3);
  s->hdr10 = hdr; s->dolbyVision = dv; s->hevc = hevc; s->vp9 = hevc; s->av1 = av1;
  s->capTruehd = thd; s->capDts = dts; s->capDtshd = dtshd; s->capEac3 = eac3; s->capAc3 = ac3;
  s->passthrough = lig(AJ_AUDIO_PASSTHROUGH);
  s->bitTruehd = lig(AJ_BITSTREAM_TRUEHD);
  s->bitDtshd = lig(AJ_BITSTREAM_DTSHD);
  s->bitEac3 = lig(AJ_BITSTREAM_EAC3);
  s->dtsAc3 = ajustes_dts_ac3();
  s->dtsOriginal = ajustes_dts_original();
  s->tocando = eqPlayerTocando();
  s->pausado = eqPlayerPausado();

  // Saidas de audio detectadas.
#ifdef NV_ATRASO_SAIDA
  eqSaidasSistema(s);
#endif
#if !defined(AJUSTES_TESTE) && !defined(NV_TESTE_TECLADOCEL) && !defined(__EMSCRIPTEN__)
  if (!s->saidasN && (SDL_WasInit(SDL_INIT_AUDIO) || SDL_InitSubSystem(SDL_INIT_AUDIO) == 0)) {
    int nDev = SDL_GetNumAudioDevices(0);
    for (i = 0; i < nDev && s->saidasN < EQUIP_SAIDAS_MAX; i++) {
      const char *nm = SDL_GetAudioDeviceName(i, 0);
      if (!nm || !nm[0]) continue;
      EquipSaida *out = &s->saidas[s->saidasN];
      snprintf(out->nome, sizeof out->nome, "%s", nm);
      out->conexao = eqInferirConexao(nm);
      eqSaidaId(out, 0, nm);
      out->origem = EQUIP_ORIG_SISTEMA;
      out->ativa = (s->saidasN == 0) ? 1 : 0;
      s->saidasN++;
    }
  }
#endif
  if (s->saidasN == 0) {
    EquipSaida *out = &s->saidas[0];
    snprintf(out->id, sizeof out->id, "tv-interna");
#if defined(NV_WEBOS) || defined(NV_TPK)
    snprintf(out->nome, sizeof out->nome, "%s", i18n("Saída não informada"));
    out->conexao = EQUIP_CON_DESCONHECIDA;
    out->origem = EQUIP_ORIG_MODELO;
#else
    snprintf(out->nome, sizeof out->nome, "%s", i18n("Alto-falantes da TV"));
    out->conexao = EQUIP_CON_INTERNA;
    out->origem = EQUIP_ORIG_SISTEMA;
#endif
    out->ativa = 1;
    s->saidasN = 1;
  }
#ifdef NV_ATRASO_SAIDA
  // Sem rota do sistema, nenhuma saída está "em uso".
  if (!som_rota())
    for (i = 0; i < s->saidasN; i++) s->saidas[i].ativa = 0;
#endif

  // Acessorios: 1) Controle remoto
  {
    EquipAcessorio *ac = &s->acess[s->acessN++];
    ac->tipo = EQUIP_ACESS_CONTROLE;
    snprintf(ac->id, sizeof ac->id, "controle");
#if defined(NV_WEBOS)
    snprintf(ac->nome, sizeof ac->nome, "Magic Remote");
#else
    snprintf(ac->nome, sizeof ac->nome, "%s", i18n("Controle da TV"));
#endif
    snprintf(ac->estado, sizeof ac->estado, "%s", i18n("Em uso"));
    snprintf(ac->conexao, sizeof ac->conexao, "%s", i18n("Sistema"));
    snprintf(ac->atividade, sizeof ac->atividade, "%s", i18n("Agora"));
    ac->conectado = 1;
  }

  // 2) Celulares pareados do Companion
  clLer(0);
  for (i = 0; i < clN && s->acessN < EQUIP_ACESS_MAX - 2; i++) {
    EquipAcessorio *ac = &s->acess[s->acessN++];
    char v[64];
    ac->tipo = EQUIP_ACESS_CELULAR;
    snprintf(ac->id, sizeof ac->id, "%s", clD[i].celId);
    snprintf(ac->nome, sizeof ac->nome, "%s", clD[i].nome[0] ? clD[i].nome : i18n("Celular"));
    snprintf(ac->estado, sizeof ac->estado, "%s", clVisto(&clD[i], v, sizeof v));
    snprintf(ac->conexao, sizeof ac->conexao, "%s", i18n("Rede local"));
    snprintf(ac->atividade, sizeof ac->atividade, "%s", clD[i].online ? i18n("Agora") : v);
    ac->conectado = clD[i].online ? 1 : 0;
    ac->revogavel = 1;
  }

  // 3) Controle de jogos (SDL gamepads reais)
  {
    int nJoy = 0;
#if !defined(AJUSTES_TESTE) && !defined(NV_TESTE_TECLADOCEL) && !defined(__EMSCRIPTEN__)
    if (SDL_WasInit(SDL_INIT_JOYSTICK) || SDL_InitSubSystem(SDL_INIT_JOYSTICK) == 0)
      nJoy = SDL_NumJoysticks();
#endif
    if (s->acessN < EQUIP_ACESS_MAX) {
      EquipAcessorio *ac = &s->acess[s->acessN++];
      ac->tipo = EQUIP_ACESS_GAMEPAD;
      snprintf(ac->id, sizeof ac->id, "gamepad");
#if !defined(AJUSTES_TESTE) && !defined(NV_TESTE_TECLADOCEL) && !defined(__EMSCRIPTEN__)
      if (nJoy > 0 && SDL_JoystickNameForIndex(0))
        snprintf(ac->nome, sizeof ac->nome, "%s", SDL_JoystickNameForIndex(0));
      else
#endif
        snprintf(ac->nome, sizeof ac->nome, "%s", i18n("Controle de jogos"));
      snprintf(ac->estado, sizeof ac->estado, "%s", nJoy > 0 ? i18n("Conectado") : i18n("Nenhum conectado"));
      snprintf(ac->conexao, sizeof ac->conexao, "%s", nJoy > 0 ? "USB / Bluetooth" : "—");
      snprintf(ac->atividade, sizeof ac->atividade, "%s", nJoy > 0 ? i18n("Agora") : "—");
      ac->conectado = nJoy > 0 ? 1 : 0;
    }
  }

  // 4) Armazenamento USB (real via lugares)
  memset(lug, 0, sizeof lug);
  temLug = lgMedir(lug);
  if (s->acessN < EQUIP_ACESS_MAX) {
    EquipAcessorio *ac = &s->acess[s->acessN++];
    ac->tipo = EQUIP_ACESS_USB;
    snprintf(ac->id, sizeof ac->id, "usb");
    snprintf(ac->nome, sizeof ac->nome, "%s", i18n("Armazenamento USB"));
    if (temLug && lug[LUGAR_USB].existe) {
      char liv[80];
      snprintf(ac->estado, sizeof ac->estado, "%s", lgLivre(&lug[LUGAR_USB], liv, sizeof liv));
      snprintf(ac->conexao, sizeof ac->conexao, "USB");
      snprintf(ac->atividade, sizeof ac->atividade, "%s", i18n("Montado"));
      ac->conectado = 1;
    } else {
      snprintf(ac->estado, sizeof ac->estado, "%s", i18n("Nenhuma unidade montada"));
      snprintf(ac->conexao, sizeof ac->conexao, "USB");
      snprintf(ac->atividade, sizeof ac->atividade, "—");
      ac->conectado = 0;
    }
  }

  // 5) Audio externo (se a saida ativa nao for interna)
  if (s->saidasN > 0 && s->saidas[0].ativa && s->saidas[0].conexao != EQUIP_CON_INTERNA && s->acessN < EQUIP_ACESS_MAX) {
    EquipAcessorio *ac = &s->acess[s->acessN++];
    ac->tipo = EQUIP_ACESS_AUDIO_EXT;
    snprintf(ac->id, sizeof ac->id, "%s", s->saidas[0].id);
    snprintf(ac->nome, sizeof ac->nome, "%s", i18n("Áudio externo"));
    snprintf(ac->estado, sizeof ac->estado, "%s · %s", s->saidas[0].nome, i18n(equip_conexao_nome(s->saidas[0].conexao)));
    snprintf(ac->conexao, sizeof ac->conexao, "%s", i18n(equip_conexao_nome(s->saidas[0].conexao)));
    snprintf(ac->atividade, sizeof ac->atividade, "%s", i18n("Em uso"));
    ac->conectado = 1;
  }
}

static void eqGarantir(int forcarSonda) {
  EquipSonda s;
  char hora[32];
  if (!eqInit) {
    char p[512];
    equip_iniciar(&eqEst);
    eqInit = 1;
    eqCaminhoArq(p, sizeof p);
    eqCarregado = equip_carregar_arquivo(&eqEst, p);
    (void)eqCarregado;
    forcarSonda = 1;
  }
  if (forcarSonda) {
    eqColetarSonda(&s);
    eqHoraAgora(hora, sizeof hora);
    equip_aplicar_sonda(&eqEst, &s, hora);
  }
}

// equip_saida_ativa cai na primeira quando nenhuma está em uso; na tela não vale.
static const EquipSaida *eqEmUso(void) {
  const EquipSaida *at = equip_saida_ativa(&eqEst);
  return at && at->ativa ? at : NULL;
}

static const char *eqResumo(void) {
  static char b[128];
  const EquipSaida *at;
  eqGarantir(0);
  at = eqEmUso();
  if (!at) return i18n("Saída não informada");
  if (at->conexao == EQUIP_CON_INTERNA || at->conexao == EQUIP_CON_DESCONHECIDA)
    snprintf(b, sizeof b, "%s", at->nome);
  else
    snprintf(b, sizeof b, "%s · %s", at->nome, i18n(equip_conexao_nome(at->conexao)));
  return b;
}

static void eqIrPara(int pag) {
  eqPag = pag;
  eqZona = 0;
  eqListaFoco = 0;
  eqBotaoFoco = 0;
  r2Casc = r2CascV = 0;
}

static int eqListaN(void) {
  switch (eqPag) {
    case EQ_PAG_INICIO:     return 5;
    case EQ_PAG_SAIDAS:     return eqEst.sonda.saidasN > 0 ? eqEst.sonda.saidasN : 1;
    case EQ_PAG_FORMATOS:   return EQUIP_FORMATOS_N;
    case EQ_PAG_TELA:       return 6;
    case EQ_PAG_ACESSORIOS: return eqEst.sonda.acessN > 0 ? eqEst.sonda.acessN : 1;
    case EQ_PAG_PREFS:      return 5;
    case EQ_PAG_DETECTAR:   return 4;
    case EQ_PAG_TESTE:      return EQUIP_TESTE_N;
    case EQ_PAG_RESULTADOS: return 4;
    case EQ_PAG_ORIGEM:     return 6;
    default:                return 0;
  }
}

static int eqBotoesN(void) {
  switch (eqPag) {
    case EQ_PAG_INICIO:     return 4; // Testar audio, Detectar novamente, Resultados, Origem dos dados
#ifdef NV_ATRASO_SAIDA
    case EQ_PAG_SAIDAS:     return eqSomFoco() ? 4 : 3; // + Zerar atraso
#else
    case EQ_PAG_SAIDAS:     return 3; // Testar audio, Detectar novamente, Voltar
#endif
    case EQ_PAG_FORMATOS:   return 3; // Testar audio, Resultados, Voltar
    case EQ_PAG_TELA:       return 1; // Voltar
    case EQ_PAG_ACESSORIOS: {
      int rev = eqListaFoco >= 0 && eqListaFoco < eqEst.sonda.acessN && eqEst.sonda.acess[eqListaFoco].revogavel;
      return rev ? 3 : 2; // [Remover vinculo], Detectar novamente, Voltar
    }
    case EQ_PAG_PREFS:      return 2; // Origem dos dados, Voltar
    case EQ_PAG_DETECTAR:   return 1; // Voltar
    case EQ_PAG_TESTE:      return 3; // Iniciar teste, Resultados, Voltar
    case EQ_PAG_RESULTADOS: return 2; // Refazer teste, Voltar
    case EQ_PAG_ORIGEM:     return 1; // Voltar
    default:                return 1;
  }
}

static void eqModalFechar(void) {
  if (eqModal == EQ_MOD_TESTE) {
    int retom = eqEst.teste.pausouPlayer && !eqEst.teste.estavaPausado;
    equip_teste_fechar(&eqEst);
    if (retom && eqPlayerTocando()) eqPlayerPausar(0);
  }
  eqModal = EQ_MOD_NENHUMA;
  eqModalFoco = 0;
}

static void eqAtualizar(float dt) {
  if (!eqInit) return;
#ifdef NV_ATRASO_SAIDA
  // saída entrou, saiu ou trocou (com o teste aberto, nem a detecção segura)
  if (eqSomGeracao != som_geracao() && (!eqEst.detectando || eqModal == EQ_MOD_TESTE)) {
    // A linha 0 é sempre a saída em uso: o foco segue o aparelho, não o índice.
    EquipSaida era = {0};
    int grupo = eqSomFoco();
    if (eqListaFoco >= 0 && eqListaFoco < eqEst.sonda.saidasN) era = eqEst.sonda.saidas[eqListaFoco];
    eqGarantir(1);
    if (eqPag == EQ_PAG_SAIDAS) {
      int i = 0;
      while (i < eqEst.sonda.saidasN && (eqEst.sonda.saidas[i].conexao != era.conexao || eqSomGrupo[i] != grupo ||
                                         strcmp(eqEst.sonda.saidas[i].nome, era.nome))) i++;
      if (i < eqEst.sonda.saidasN) eqListaFoco = i;
      else eqZona = 0;
      if (eqListaFoco >= eqEst.sonda.saidasN) eqListaFoco = eqEst.sonda.saidasN - 1;
      if (eqListaFoco < 0) eqListaFoco = 0;
      if (eqBotaoFoco >= eqBotoesN()) eqBotaoFoco = eqBotoesN() - 1;
    }
  }
#endif
  if (eqEst.detectando) {
    EquipSonda s;
    char hora[32];
    if (eqEst.etapa >= 3) {
      eqColetarSonda(&s);
      eqHoraAgora(hora, sizeof hora);
      equip_detectar_passo(&eqEst, dt, &s, hora);
    } else {
      equip_detectar_passo(&eqEst, dt, NULL, NULL);
    }
  }
  if (eqModal == EQ_MOD_TESTE && eqEst.teste.estado == EQUIP_TS_TOCANDO) {
    const EquipSaida *at = eqEmUso();   // sem rota, só o conjunto de saídas diz se mudou
    if (equip_teste_passo(&eqEst, dt, at ? at->id : NULL)) {
      eqModalFoco = 0;
    }
  }
}

// --- Acoes da pagina e das modais ----------------------------------------------------------
static void eqAbrirTesteModal(EquipTesteTipo tipo) {
  int toc = eqPlayerTocando(), pau = eqPlayerPausado();
  equip_teste_preparar(&eqEst, tipo, toc, pau);
  if (toc && !pau) eqPlayerPausar(1);
  eqModal = EQ_MOD_TESTE;
  eqModalFoco = 0;
}

static void eqAcionarBotao(int idx) {
  switch (eqPag) {
    case EQ_PAG_INICIO:
      if (idx == 0) eqIrPara(EQ_PAG_TESTE);
      else if (idx == 1) { equip_detectar_iniciar(&eqEst); eqIrPara(EQ_PAG_DETECTAR); }
      else if (idx == 2) eqIrPara(EQ_PAG_RESULTADOS);
      else if (idx == 3) eqIrPara(EQ_PAG_ORIGEM);
      break;
    case EQ_PAG_SAIDAS:
#ifdef NV_ATRASO_SAIDA
      if (eqSomFoco()) {
        if (idx == 1) { som_atraso_definir(eqSomFoco(), 0); break; }
        if (idx > 1) idx--;
      }
#endif
      if (idx == 0) eqIrPara(EQ_PAG_TESTE);
      else if (idx == 1) { equip_detectar_iniciar(&eqEst); eqIrPara(EQ_PAG_DETECTAR); }
      else eqIrPara(EQ_PAG_INICIO);
      break;
    case EQ_PAG_FORMATOS:
      if (idx == 0) eqIrPara(EQ_PAG_TESTE);
      else if (idx == 1) eqIrPara(EQ_PAG_RESULTADOS);
      else eqIrPara(EQ_PAG_INICIO);
      break;
    case EQ_PAG_TELA:
    case EQ_PAG_DETECTAR:
    case EQ_PAG_ORIGEM:
      eqIrPara(EQ_PAG_INICIO);
      break;
    case EQ_PAG_ACESSORIOS: {
      int rev = eqListaFoco >= 0 && eqListaFoco < eqEst.sonda.acessN && eqEst.sonda.acess[eqListaFoco].revogavel;
      if (rev && idx == 0) {
        snprintf(eqRevCelId, sizeof eqRevCelId, "%s", eqEst.sonda.acess[eqListaFoco].id);
        snprintf(eqRevCelNome, sizeof eqRevCelNome, "%s", eqEst.sonda.acess[eqListaFoco].nome);
        eqModal = EQ_MOD_REMOVER_CEL;
        eqModalFoco = 1; // foco seguro em Cancelar
      } else if ((rev && idx == 1) || (!rev && idx == 0)) {
        equip_detectar_iniciar(&eqEst); eqIrPara(EQ_PAG_DETECTAR);
      } else {
        eqIrPara(EQ_PAG_INICIO);
      }
      break;
    }
    case EQ_PAG_PREFS:
      if (idx == 0) eqIrPara(EQ_PAG_ORIGEM);
      else eqIrPara(EQ_PAG_INICIO);
      break;
    case EQ_PAG_TESTE:
      if (idx == 0) eqAbrirTesteModal((EquipTesteTipo)(eqListaFoco >= 0 && eqListaFoco < EQUIP_TESTE_N ? eqListaFoco : 0));
      else if (idx == 1) eqIrPara(EQ_PAG_RESULTADOS);
      else eqIrPara(EQ_PAG_INICIO);
      break;
    case EQ_PAG_RESULTADOS:
      if (idx == 0) eqIrPara(EQ_PAG_TESTE);
      else eqIrPara(EQ_PAG_INICIO);
      break;
  }
}

static void eqGirarPref(int row, int delta) {
  EquipSonda s = eqEst.sonda;
  if (row == 0) eqEst.prefs.modoAudio = (EquipModoAudio)((eqEst.prefs.modoAudio + EQUIP_MODO_N + delta) % EQUIP_MODO_N);
  else if (row == 1) eqEst.prefs.aoFalhar = (EquipAoFalhar)((eqEst.prefs.aoFalhar + EQUIP_FALHA_N + delta) % EQUIP_FALHA_N);
  else if (row == 2) eqEst.prefs.avisosConexao = (EquipAvisosConexao)((eqEst.prefs.avisosConexao + EQUIP_AVISO_N + delta) % EQUIP_AVISO_N);
  else if (row == 3) eqEst.prefs.aoPerderFones = (EquipAoPerderFones)((eqEst.prefs.aoPerderFones + EQUIP_FONES_N + delta) % EQUIP_FONES_N);
  else return;
  equip_aplicar_sonda(&eqEst, &s, NULL);
  eqSalvar();
}

static int eqEvento(SDL_Keycode k) {
  int ln = eqListaN(), bn = eqBotoesN();
  eqGarantir(0);
  if (uxVoltar(k)) {
    if (eqPag != EQ_PAG_INICIO) { eqIrPara(EQ_PAG_INICIO); return 1; }
    return 0; // deixa voltar para a coluna Esta TV
  }
  if (eqZona == 0) {
#ifdef NV_ATRASO_SAIDA
    // OK ou direita na linha: vai aos botões sem perder a saída escolhida.
    if (eqPag == EQ_PAG_SAIDAS && (k == SDLK_RIGHT || uxOk(k))) { eqZona = 1; eqBotaoFoco = eqSomFoco() ? 1 : 0; return 1; }
#endif
    if (k == SDLK_UP) {
      if (eqListaFoco > 0) eqListaFoco--;
      else r2Bater(-1);
      return 1;
    }
    if (k == SDLK_DOWN) {
      if (eqListaFoco + 1 < ln) eqListaFoco++;
      else { eqZona = 1; eqBotaoFoco = 0; }
      return 1;
    }
    if (k == SDLK_LEFT) {
      if (eqPag == EQ_PAG_PREFS && eqListaFoco < 4) { eqGirarPref(eqListaFoco, -1); return 1; }
      if (eqPag != EQ_PAG_INICIO) { eqIrPara(EQ_PAG_INICIO); return 1; }
      return 0; // esquerda na raiz volta para coluna Esta TV
    }
    if (k == SDLK_RIGHT) {
      if (eqPag == EQ_PAG_PREFS && eqListaFoco < 4) { eqGirarPref(eqListaFoco, 1); return 1; }
      return 1;
    }
    if (uxOk(k)) {
      if (eqPag == EQ_PAG_INICIO) {
        if (eqListaFoco == 0) eqIrPara(EQ_PAG_SAIDAS);
        else if (eqListaFoco == 1) eqIrPara(EQ_PAG_FORMATOS);
        else if (eqListaFoco == 2) eqIrPara(EQ_PAG_TELA);
        else if (eqListaFoco == 3) eqIrPara(EQ_PAG_ACESSORIOS);
        else if (eqListaFoco == 4) eqIrPara(EQ_PAG_PREFS);
      } else if (eqPag == EQ_PAG_PREFS) {
        if (eqListaFoco < 4) eqGirarPref(eqListaFoco, 1);
        else { eqModal = EQ_MOD_RESTAURAR; eqModalFoco = 1; }
      } else if (eqPag == EQ_PAG_TESTE) {
        eqAbrirTesteModal((EquipTesteTipo)(eqListaFoco >= 0 && eqListaFoco < EQUIP_TESTE_N ? eqListaFoco : 0));
      } else if (eqPag == EQ_PAG_ACESSORIOS && eqListaFoco >= 0 && eqListaFoco < eqEst.sonda.acessN && eqEst.sonda.acess[eqListaFoco].revogavel) {
        snprintf(eqRevCelId, sizeof eqRevCelId, "%s", eqEst.sonda.acess[eqListaFoco].id);
        snprintf(eqRevCelNome, sizeof eqRevCelNome, "%s", eqEst.sonda.acess[eqListaFoco].nome);
        eqModal = EQ_MOD_REMOVER_CEL;
        eqModalFoco = 1;
      }
      return 1;
    }
  } else {
#ifdef NV_ATRASO_SAIDA
    if (k == SDLK_UP && eqPag == EQ_PAG_SAIDAS) { eqZona = 0; return 1; }
#endif
    if (k == SDLK_UP) { eqZona = 0; eqListaFoco = ln > 0 ? ln - 1 : 0; return 1; }
    if (k == SDLK_DOWN) { r2Bater(1); return 1; }
    if (k == SDLK_LEFT) {
      if (eqBotaoFoco > 0) eqBotaoFoco--;
      else if (eqPag != EQ_PAG_INICIO) eqIrPara(EQ_PAG_INICIO);
      else return 0;
      return 1;
    }
    if (k == SDLK_RIGHT) {
      if (eqBotaoFoco + 1 < bn) eqBotaoFoco++;
      return 1;
    }
    if (uxOk(k)) { eqAcionarBotao(eqBotaoFoco); return 1; }
  }
  return 1;
}

static void eqModalEvento(SDL_Keycode k) {
  if (eqModal == EQ_MOD_RESTAURAR) {
    if (uxVoltar(k)) { eqModalFechar(); return; }
    if (k == SDLK_LEFT && eqModalFoco > 0) eqModalFoco--;
    else if (k == SDLK_RIGHT && eqModalFoco < 1) eqModalFoco++;
    else if (uxOk(k)) {
      if (eqModalFoco == 0) {
        EquipSonda s = eqEst.sonda;
        equip_restaurar_padroes(&eqEst);
        equip_aplicar_sonda(&eqEst, &s, NULL);
        eqSalvar();
        uxNotificar(i18n("Padrões de áudio restaurados."));
      }
      eqModalFechar();
    }
    return;
  }
  if (eqModal == EQ_MOD_REMOVER_CEL) {
    if (uxVoltar(k)) { eqModalFechar(); return; }
    if (k == SDLK_LEFT && eqModalFoco > 0) eqModalFoco--;
    else if (k == SDLK_RIGHT && eqModalFoco < 1) eqModalFoco++;
    else if (uxOk(k)) {
      if (eqModalFoco == 0 && eqRevCelId[0]) {
        if (clRevogar(eqRevCelId)) {
          clLer(1);
          eqGarantir(1);
          uxNotificar(i18n("Celular desconectado."));
        }
      }
      eqModalFechar();
    }
    return;
  }
  if (eqModal == EQ_MOD_TESTE) {
    EquipTesteEstado st = eqEst.teste.estado;
    if (uxVoltar(k)) {
      if (st == EQUIP_TS_TOCANDO) { equip_teste_cancelar(&eqEst); eqModalFoco = 0; }
      else eqModalFechar();
      return;
    }
    if (st == EQUIP_TS_PREPARAR) {
      if (k == SDLK_LEFT && eqModalFoco > 0) eqModalFoco--;
      else if (k == SDLK_RIGHT && eqModalFoco < 1) eqModalFoco++;
      else if (uxOk(k)) {
        if (eqModalFoco == 0) { equip_teste_comecar(&eqEst); eqModalFoco = 0; }
        else eqModalFechar();
      }
    } else if (st == EQUIP_TS_TOCANDO) {
      if (k == SDLK_LEFT && eqModalFoco > 0) eqModalFoco--;
      else if (k == SDLK_RIGHT && eqModalFoco < 3) eqModalFoco++;
      else if (uxOk(k)) {
        char hora[32];
        eqAtualizar(0);   // a saída pode ter mudado depois do último quadro
        if (eqEst.teste.estado != EQUIP_TS_TOCANDO) return;
        eqHoraAgora(hora, sizeof hora);
        if (eqModalFoco == 0) {
          equip_teste_responder(&eqEst, 1, hora);
          if (eqEst.teste.estado == EQUIP_TS_RESULTADO) { eqSalvar(); eqModalFoco = 0; }
        } else if (eqModalFoco == 1) {
          equip_teste_responder(&eqEst, 0, hora);
          if (eqEst.teste.estado == EQUIP_TS_RESULTADO) { eqSalvar(); eqModalFoco = 0; }
        } else if (eqModalFoco == 2) {
          equip_teste_repetir(&eqEst);
        } else {
          equip_teste_cancelar(&eqEst);
          eqModalFoco = 0;
        }
      }
    } else {
      // EQUIP_TS_RESULTADO ou EQUIP_TS_INTERROMPIDO: 2 botoes (Refazer / Concluir)
      if (k == SDLK_LEFT && eqModalFoco > 0) eqModalFoco--;
      else if (k == SDLK_RIGHT && eqModalFoco < 1) eqModalFoco++;
      else if (uxOk(k)) {
        if (eqModalFoco == 0) {
          EquipTesteTipo tp = eqEst.teste.tipo;
          eqModalFechar();
          eqAbrirTesteModal(tp);
        } else {
          eqModalFechar();
        }
      }
    }
  }
}

// --- Ponteiro (mouse / Magic Remote / toque) -----------------------------------------------
static void eqPontListaFoco(int idx, int b) { (void)b; eqZona = 0; eqListaFoco = idx; }
static void eqPontListaOk(int idx, int b) {
  (void)b;
  eqZona = 0; eqListaFoco = idx;
  eqEvento(SDLK_RETURN);
}
static void eqPontBotaoFoco(int idx, int b) { (void)b; eqZona = 1; eqBotaoFoco = idx; }
static void eqPontBotaoOk(int idx, int b) {
  (void)b;
  eqZona = 1; eqBotaoFoco = idx;
  eqAcionarBotao(idx);
}
static void eqPontModalFoco(int idx, int b) { (void)b; eqModalFoco = idx; }
static void eqPontModalOk(int idx, int b) {
  (void)b;
  eqModalFoco = idx;
  eqModalEvento(SDLK_RETURN);
}

static float eqColEsqW(GfxRect b) { return fminf(536.0f, fmaxf(340.0f, (b.w - 108.0f) * 0.44f)); }
static float eqBtnY(GfxRect b) { return b.y + b.h - 102.0f; }
static GfxRect eqCardRect(GfxRect b) {
  float lw = eqColEsqW(b);
  float cx = b.x + 40.0f + lw + 28.0f;
  float cw = fmaxf(360.0f, b.x + b.w - 40.0f - cx);
  float ch = fmaxf(440.0f, eqBtnY(b) - (b.y + 159.0f) - 24.0f);
  return (GfxRect){ cx, b.y + 159.0f, cw, ch };
}

// --- Auxiliares de desenho (100% tokens NV_C_*) --------------------------------------------
static void eqTxt(TxtEstilo e, const char *s, float x, float cy, float w, unsigned cor, float a, int centro) {
  TxtLinha t = txt_linha_corta_bruta(AJ_TEXTO(e), s ? s : "", GFX_TOK_BYTES(cor), 255, w);
  txt_desenhar_alpha(t, x + (centro ? (w - t.w) * 0.5f : 0.0f), cy - t.h * 0.5f, a);
}

static void eqCabecalho(GfxRect b, const char *tit, const char *sub, float a) {
  eqTxt(TXT_VOD_38B, tit, b.x + 40.0f, b.y + 56.0f, b.w - 80.0f, NV_C_GLASS_FG, a, 0);
  eqTxt(TXT_AJ_TEXTO, sub, b.x + 40.0f, b.y + 104.0f, b.w - 80.0f, NV_C_GLASS_FG, 0.72f * a, 0);
}

static void eqDesLinha(GfxRect b, int idx, GfxRect r, const char *ic, const char *tit, const char *sub, const char *dirIco, int foco, float a) {
  unsigned tinta = foco ? foco_tinta() : NV_C_GLASS_FG;
  float yc = r.y + r.h * 0.5f;
  if (foco) foco_papel(r, 18.0f, a);
  else acNeutraFunda(r, 18.0f / r.h, a);
  if (ic && ic[0])
    gfx_icone((GfxRect){ r.x + 21.0f, yc - 15.0f, 30.0f, 30.0f }, ic, GFX_TOK_RGB(tinta), (foco ? 1.0f : 0.78f) * a);
  eqTxt(TXT_G23B, tit, r.x + 72.0f, yc - 15.0f, r.w - 122.0f, tinta, a, 0);
  eqTxt(TXT_AJ_18, sub, r.x + 72.0f, yc + 16.0f, r.w - 122.0f, tinta, (foco ? 0.82f : 0.66f) * a, 0);
  if (dirIco && dirIco[0])
    gfx_icone((GfxRect){ r.x + r.w - 44.0f, yc - 12.0f, 24.0f, 24.0f }, dirIco, GFX_TOK_RGB(tinta), (foco ? 0.95f : 0.55f) * a);
  if (triNavPonteiroLivre() && !eqModalAberta())
    ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, b.y, b.y + b.h, eqPontListaFoco, eqPontListaOk, idx, 0);
}

static float eqDesBotaoEx(float x, float y, const char *ic, const char *rot, int foco, float a, float y0, float y1, PonteiroFn pf, PonteiroFn pa, int idx) {
  unsigned tinta = foco ? foco_tinta() : NV_C_GLASS_FG;
  TxtLinha l = txt_linha_bruta(AJ_TEXTO(TXT_G21B), rot, GFX_TOK_BYTES(tinta), 255);
  float w = l.w + (ic ? 82.0f : 56.0f);
  GfxRect r = { x, y, w, 58.0f };
  ajNeutro(r, 18.0f, 0.08f, AJ_CHIP_SOL, a);
  if (foco) foco_papel(r, 18.0f, a);
  if (ic) gfx_icone((GfxRect){ x + 22.0f, y + 18.0f, 22.0f, 22.0f }, ic, GFX_TOK_RGB(tinta), a);
  txt_desenhar_alpha(l, x + (ic ? 54.0f : 28.0f), y + (58.0f - l.h) * 0.5f, a);
  if (pf && pa && triNavPonteiroLivre())
    ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, y0, y1, pf, pa, idx, 0);
  return w;
}

static float eqDesBotao(float x, float y, const char *ic, const char *rot, int foco, float a) {
  return eqDesBotaoEx(x, y, ic, rot, foco, a, 0.0f, 1080.0f, NULL, NULL, 0);
}

static void eqKvLinha(float x, float y, float w, const char *chave, const char *valorTxt, unsigned corVal, float a) {
  float kw = fminf(230.0f, w * 0.42f);
  gfx_cor((GfxRect){ x, y, w, 1.0f }, 0.0f, GFX_TOK_RGB(NV_C_GLASS_FG), 0.10f * a);
  eqTxt(TXT_AJ_18, chave, x, y + 26.0f, kw, NV_C_GLASS_FG, 0.66f * a, 0);
  eqTxt(TXT_G21B, valorTxt, x + kw + 10.0f, y + 26.0f, w - kw - 10.0f, corVal, a, 0);
}

static void eqNoDiagrama(float cx, float y, float slotW, const char *ic, const char *tit, const char *sub, unsigned subCor, float a) {
  GfxRect box = { cx - 44.0f, y, 88.0f, 88.0f };
  gfx_cor(box, 22.0f / 88.0f, GFX_TOK_RGB(NV_C_GLASS_FG), 0.08f * a);
  gfx_icone((GfxRect){ cx - 20.0f, y + 24.0f, 40.0f, 40.0f }, ic, GFX_TOK_RGB(NV_C_GLASS_FG), a);
  eqTxt(TXT_G21B, tit, cx - slotW * 0.5f, y + 114.0f, slotW, NV_C_GLASS_FG, a, 1);
  eqTxt(TXT_AJ_18, sub, cx - slotW * 0.5f, y + 146.0f, slotW, subCor, 0.92f * a, 1);
}

static void eqSetaDiagrama(float x1, float x2, float cy, unsigned cor, float a) {
  if (x2 - x1 < 28.0f) return;
  gfx_cor((GfxRect){ x1, cy - 1.5f, x2 - x1 - 14.0f, 3.0f }, 0.5f, GFX_TOK_RGB(cor), 0.85f * a);
  gfx_icone((GfxRect){ x2 - 22.0f, cy - 11.0f, 22.0f, 22.0f }, "aj_chevron-right", GFX_TOK_RGB(cor), 0.95f * a);
}

static void eqDesBotoesBarra(GfxRect b, float a) {
  float x = b.x + 40.0f, y = eqBtnY(b);
  int i, n = eqBotoesN();
  for (i = 0; i < n; i++) {
    const char *ic = NULL, *rot = "";
    int fo = eqZona == 1 && eqBotaoFoco == i;
    switch (eqPag) {
      case EQ_PAG_INICIO:
        if (i == 0) { ic = "aj_audio-lines"; rot = i18n("Testar áudio"); }
        else if (i == 1) { ic = "aj_refresh-cw"; rot = i18n("Detectar novamente"); }
        else if (i == 2) { ic = "aj_list-checks"; rot = i18n("Resultados"); }
        else { ic = "aj_info"; rot = i18n("Origem dos dados"); }
        break;
      case EQ_PAG_SAIDAS: {
        int j = i;
#ifdef NV_ATRASO_SAIDA
        if (eqSomFoco()) {
          if (i == 1) { ic = "aj_rotate-ccw"; rot = i18n("Zerar atraso"); break; }
          if (i > 1) j = i - 1;
        }
#endif
        if (j == 0) { ic = "aj_audio-lines"; rot = i18n("Testar áudio"); }
        else if (j == 1) { ic = "aj_refresh-cw"; rot = i18n("Detectar novamente"); }
        else { ic = "aj_arrow-left"; rot = i18n("Voltar"); }
        break;
      }
      case EQ_PAG_FORMATOS:
        if (i == 0) { ic = "aj_audio-lines"; rot = i18n("Testar áudio"); }
        else if (i == 1) { ic = "aj_list-checks"; rot = i18n("Resultados"); }
        else { ic = "aj_arrow-left"; rot = i18n("Voltar"); }
        break;
      case EQ_PAG_ACESSORIOS: {
        int rev = eqListaFoco >= 0 && eqListaFoco < eqEst.sonda.acessN && eqEst.sonda.acess[eqListaFoco].revogavel;
        if (rev && i == 0) { ic = "aj_unplug"; rot = i18n("Remover vínculo"); }
        else if ((rev && i == 1) || (!rev && i == 0)) { ic = "aj_refresh-cw"; rot = i18n("Detectar novamente"); }
        else { ic = "aj_arrow-left"; rot = i18n("Voltar"); }
        break;
      }
      case EQ_PAG_PREFS:
        if (i == 0) { ic = "aj_info"; rot = i18n("Origem dos dados"); }
        else { ic = "aj_arrow-left"; rot = i18n("Voltar"); }
        break;
      case EQ_PAG_TESTE:
        if (i == 0) { ic = "aj_play"; rot = i18n("Iniciar teste"); }
        else if (i == 1) { ic = "aj_list-checks"; rot = i18n("Resultados"); }
        else { ic = "aj_arrow-left"; rot = i18n("Voltar"); }
        break;
      case EQ_PAG_RESULTADOS:
        if (i == 0) { ic = "aj_refresh-cw"; rot = i18n("Refazer teste"); }
        else { ic = "aj_arrow-left"; rot = i18n("Voltar"); }
        break;
      default:
        ic = "aj_arrow-left"; rot = i18n("Voltar");
        break;
    }
    x += eqDesBotaoEx(x, y, ic, rot, fo, a, b.y, b.y + b.h, eqModalAberta() ? NULL : eqPontBotaoFoco, eqModalAberta() ? NULL : eqPontBotaoOk, i) + 14.0f;
  }
}

// --- Desenho de cada uma das 10 subpaginas -------------------------------------------------
static void eqDesInicio(GfxRect b, float a) {
  const EquipSaida *at = eqEmUso();
  char subCab[160], subSaida[128], subFmt[96], subTela[96], subAcess[96], subPref[96];
  int nFmt = equip_formatos_informados(&eqEst);
  int nCel = 0, i;
  float lw = eqColEsqW(b);
  GfxRect card = eqCardRect(b);
  float cx0 = card.x + card.w * 0.175f, cx1 = card.x + card.w * 0.50f, cx2 = card.x + card.w * 0.825f;
  float slotW = fminf(188.0f, card.w * 0.30f);
  unsigned corRota = (at && at->origem == EQUIP_ORIG_SISTEMA) ? NV_C_PRESSURE_OK : NV_C_PRESSURE_WARN;

  snprintf(subCab, sizeof subCab, i18n("%s · %d × %d a %d Hz"), eqEst.sonda.platRotulo, eqEst.sonda.telaW, eqEst.sonda.telaH, eqEst.sonda.telaHz);
  eqCabecalho(b, i18n("Equipamentos e capacidades"), subCab, a);

  snprintf(subSaida, sizeof subSaida, "%s", eqResumo());
  if (nFmt > 0) snprintf(subFmt, sizeof subFmt, i18n("%d formatos informados pela saída"), nFmt);
  else snprintf(subFmt, sizeof subFmt, "%s", i18n("Consultar formatos"));
  snprintf(subTela, sizeof subTela, "%s%s%s",
           eqEst.sonda.telaW >= 3800 ? "4K" : "1080p",
           eqEst.sonda.hdr10 > 0 ? " · HDR10" : "",
           eqEst.sonda.dolbyVision > 0 ? " · Dolby Vision" : "");
  for (i = 0; i < eqEst.sonda.acessN; i++) if (eqEst.sonda.acess[i].tipo == EQUIP_ACESS_CELULAR) nCel++;
  if (nCel > 0) snprintf(subAcess, sizeof subAcess, "%s", i18n("Controle remoto e celular"));
  else snprintf(subAcess, sizeof subAcess, "%s", i18n("Controle da TV"));
  snprintf(subPref, sizeof subPref, "%s · %s", i18n(equip_modo_audio_nome(eqEst.prefs.modoAudio)), i18n(equip_avisos_nome(eqEst.prefs.avisosConexao)));

  {
    const char *ics[5] = { "aj_audio-lines", "aj_list-checks", "aj_monitor", "aj_gamepad-2", "aj_sliders-horizontal" };
    const char *tits[5] = { i18n("Saída de áudio"), i18n("Formatos de áudio"), i18n("Tela e imagem"), i18n("Acessórios"), i18n("Preferências") };
    const char *subs[5] = { subSaida, subFmt, subTela, subAcess, subPref };
    for (i = 0; i < 5; i++) {
      GfxRect r = { b.x + 40.0f, b.y + 159.0f + 96.0f * (float)i, lw, 88.0f };
      eqDesLinha(b, i, r, ics[i], tits[i], subs[i], "aj_chevron-right", eqZona == 0 && eqListaFoco == i, a);
    }
  }

  // Cartao direito: Caminho do audio (EQ A1 / B1 / C1 / D1)
  acCartaoDes(card, AC_NEUTRO, a);
  eqNoDiagrama(cx0, card.y + 49.0f, slotW, "aj_file-audio", i18n("Faixa"),
               eqEst.sonda.tocando && eqEst.sonda.faixaCodec[0] ? eqEst.sonda.faixaCodec : "PCM 2.0",
               NV_C_GLASS_FG, a);
  eqSetaDiagrama(cx0 + 56.0f, cx1 - 52.0f, card.y + 93.0f, corRota, a);
  eqNoDiagrama(cx1, card.y + 49.0f, slotW, "aj_tv", "TV",
               i18n(equip_conexao_nome(at ? at->conexao : EQUIP_CON_DESCONHECIDA)), corRota, a);
  eqSetaDiagrama(cx1 + 56.0f, cx2 - 52.0f, card.y + 93.0f, corRota, a);
  eqNoDiagrama(cx2, card.y + 49.0f, slotW,
               at && at->conexao == EQUIP_CON_BLUETOOTH ? "aj_headphones" : "aj_speaker",
               i18n("Saída"), at ? at->nome : i18n("Saída não informada"), corRota, a);

  eqKvLinha(card.x + 32.0f, card.y + 249.0f, card.w - 64.0f, i18n("Modo de áudio"),
            i18n(equip_modo_audio_nome(eqEst.prefs.modoAudio)), NV_C_GLASS_FG, a);
  eqKvLinha(card.x + 32.0f, card.y + 305.0f, card.w - 64.0f, i18n("Conexão"),
            i18n(equip_conexao_nome(at ? at->conexao : EQUIP_CON_DESCONHECIDA)), NV_C_GLASS_FG, a);
  eqKvLinha(card.x + 32.0f, card.y + 361.0f, card.w - 64.0f, i18n("Saída ativa"),
            at ? i18n(equip_origem_nome(at->origem)) : i18n("Saída não informada"), corRota, a);

  psTexto(TXT_AJ_18,
          at && at->origem == EQUIP_ORIG_MODELO
            ? i18n("O modelo ajuda a estimar os formatos da TV. Para saber qual aparelho está tocando, confira a saída de som nas opções da TV.")
            : i18n("O Nuvio mostra o que o sistema informou. Use Testar áudio para confirmar o som em cada caixa."),
          card.x + 32.0f, card.y + 436.0f, card.w - 64.0f, 26.0f, 0.72f * a, 3);
}

static void eqDesSaidas(GfxRect b, float a) {
  char sub[128];
  int i, n = eqEst.sonda.saidasN;
  float lw = eqColEsqW(b);
  GfxRect card = eqCardRect(b);
  const EquipSaida *sel = (eqListaFoco >= 0 && eqListaFoco < n) ? &eqEst.sonda.saidas[eqListaFoco] : equip_saida_ativa(&eqEst);
  const EquipSaida *at = equip_saida_ativa(&eqEst);

  snprintf(sub, sizeof sub, i18n("%s · %d saídas disponíveis"), eqEst.sonda.platRotulo, n);
  eqCabecalho(b, i18n("Saídas de áudio"), sub, a);

  for (i = 0; i < n && i < 6; i++) {
    const EquipSaida *s = &eqEst.sonda.saidas[i];
    char st[128];
    GfxRect r = { b.x + 40.0f, b.y + 159.0f + 96.0f * (float)i, lw, 88.0f };
    snprintf(st, sizeof st, "%s · %s", i18n(equip_conexao_nome(s->conexao)), i18n(s->ativa ? "Em uso" : "Disponível"));
    int fone = s->conexao == EQUIP_CON_BLUETOOTH;
#ifdef NV_ATRASO_SAIDA
    if (eqSomGrupo[i]) {
      char ms[24];
      size_t k = strlen(st);
      fone = eqSomGrupo[i] == SOM_FONE;
      eqSomTexto(eqSomGrupo[i], ms, sizeof ms);
      snprintf(st + k, sizeof st - k, " · %s", ms);
    }
#endif
    eqDesLinha(b, i, r, fone ? "aj_headphones" : "aj_speaker",
               s->nome, st, s->ativa ? "aj_check" : "aj_chevron-right", eqZona == 0 && eqListaFoco == i, a);
  }

  acCartaoDes(card, AC_NEUTRO, a);
  if (sel) {
    eqTxt(TXT_G30B, sel->nome, card.x + 32.0f, card.y + 56.0f, card.w - 64.0f, NV_C_GLASS_FG, a, 0);
    psTexto(TXT_AJ_TEXTO,
            sel->ativa
              ? i18n("Esta é a saída ativa no momento. Você pode conferir os canais em Testar áudio.")
              : i18n("Para ouvir nesta saída, escolha o destino nas opções de som da TV e volte aqui para conferir."),
            card.x + 32.0f, card.y + 104.0f, card.w - 64.0f, 28.0f, 0.78f * a, 3);
    eqKvLinha(card.x + 32.0f, card.y + 240.0f, card.w - 64.0f, i18n("Conexão"), i18n(equip_conexao_nome(sel->conexao)), NV_C_GLASS_FG, a);
    eqKvLinha(card.x + 32.0f, card.y + 296.0f, card.w - 64.0f, i18n("Estado"), i18n(sel->ativa ? "Em uso" : "Disponível"), sel->ativa ? NV_C_PRESSURE_OK : NV_C_GLASS_FG, a);
#ifdef NV_ATRASO_SAIDA
    // Sem rota do sistema a primeira linha não é "em uso": não afirmar.
    eqKvLinha(card.x + 32.0f, card.y + 352.0f, card.w - 64.0f, i18n("Em uso agora"), at && at->ativa ? at->nome : i18n("Saída não informada"), NV_C_GLASS_FG, a);
    if (eqSomFoco()) {
      char ms[24];
      eqSomTexto(eqSomFoco(), ms, sizeof ms);
      eqKvLinha(card.x + 32.0f, card.y + 408.0f, card.w - 64.0f, i18n("Atraso do áudio"), ms, NV_C_GLASS_FG, a);
    }
#else
    eqKvLinha(card.x + 32.0f, card.y + 352.0f, card.w - 64.0f, i18n("Em uso agora"), at ? at->nome : i18n("Sem dados"), NV_C_GLASS_FG, a);
#endif
  }
}

static void eqDesFormatos(GfxRect b, float a) {
  const EquipSaida *at = eqEmUso();
  char sub[160];
  float tx = b.x + 40.0f, tw = b.w - 80.0f, y = b.y + 159.0f;
  float colX[5] = { 0.0f, tw * 0.25f, tw * 0.45f, tw * 0.64f, tw * 0.83f };
  float colW[5] = { tw * 0.23f, tw * 0.19f, tw * 0.18f, tw * 0.18f, tw * 0.16f };
  int i;

  snprintf(sub, sizeof sub, "%s · %s", at ? at->nome : i18n("Saída não informada"), i18n(equip_conexao_nome(at ? at->conexao : EQUIP_CON_DESCONHECIDA)));
  eqCabecalho(b, i18n("Formatos de áudio"), sub, a);

  eqTxt(TXT_AJ_16B, i18n("Formato"),     tx + colX[0] + 16.0f, y + 20.0f, colW[0], NV_C_GLASS_FG, 0.62f * a, 0);
  eqTxt(TXT_AJ_16B, "Nuvio",             tx + colX[1],         y + 20.0f, colW[1], NV_C_GLASS_FG, 0.62f * a, 0);
  eqTxt(TXT_AJ_16B, i18n("Saída da TV"), tx + colX[2],         y + 20.0f, colW[2], NV_C_GLASS_FG, 0.62f * a, 0);
  eqTxt(TXT_AJ_16B, i18n("Receptor"),    tx + colX[3],         y + 20.0f, colW[3], NV_C_GLASS_FG, 0.62f * a, 0);
  eqTxt(TXT_AJ_16B, i18n("Envio atual"), tx + colX[4],         y + 20.0f, colW[4], NV_C_GLASS_FG, 0.62f * a, 0);
  y += 46.0f;

  for (i = 0; i < EQUIP_FORMATOS_N; i++) {
    const EquipFormato *f = &eqEst.formatos[i];
    int fo = eqZona == 0 && eqListaFoco == i;
    unsigned tinta = fo ? foco_tinta() : NV_C_GLASS_FG;
    GfxRect r = { tx, y + 66.0f * (float)i, tw, 58.0f };
    const char *envio = f->envioDiretoAtual ? i18n("Envio direto") : f->envioPcmAtual ? "PCM" : "—";
    if (fo) foco_papel(r, 14.0f, a);
    else acNeutraFunda(r, 14.0f / r.h, a);
    eqTxt(TXT_G21B,  equip_formato_nome(f->id),            r.x + colX[0] + 16.0f, r.y + 29.0f, colW[0], tinta, a, 0);
    eqTxt(TXT_AJ_18, i18n(equip_app_modo_nome(f->nuvio)),  r.x + colX[1],         r.y + 29.0f, colW[1], tinta, 0.9f * a, 0);
    eqTxt(TXT_AJ_18, i18n(equip_suporte_nome(f->saidaTv)), r.x + colX[2],         r.y + 29.0f, colW[2], fo ? tinta : (f->saidaTv == EQUIP_SUP_SIM ? NV_C_PRESSURE_OK : NV_C_GLASS_FG), 0.9f * a, 0);
    eqTxt(TXT_AJ_18, i18n(equip_suporte_nome(f->receptor)),r.x + colX[3],         r.y + 29.0f, colW[3], fo ? tinta : (f->receptor == EQUIP_SUP_CONFIRMADO ? NV_C_PRESSURE_OK : NV_C_GLASS_FG), 0.85f * a, 0);
    eqTxt(TXT_AJ_18, envio,                                r.x + colX[4],         r.y + 29.0f, colW[4], fo ? tinta : (f->envioDiretoAtual ? NV_C_PRESSURE_OK : NV_C_GLASS_FG), 0.85f * a, 0);
    if (triNavPonteiroLivre() && !eqModalAberta())
      ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, b.y, b.y + b.h, eqPontListaFoco, eqPontListaOk, i, 0);
  }
  psTexto(TXT_AJ_18, i18n("A TV informou os formatos da saída. O envio direto confirma o que saiu do player; confira o formato recebido no visor do equipamento."),
          tx, y + 66.0f * (float)EQUIP_FORMATOS_N + 14.0f, tw, 24.0f, 0.68f * a, 2);
}

static void eqDesTela(GfxRect b, float a) {
  char sub[160], resTela[64];
  float tx = b.x + 40.0f, tw = b.w - 80.0f, y = b.y + 159.0f;
  float colX[4] = { 0.0f, tw * 0.29f, tw * 0.56f, tw * 0.79f };
  float colW[4] = { tw * 0.27f, tw * 0.25f, tw * 0.21f, tw * 0.19f };
  const char *recs[6] = { i18n("Tela"), "HDR10", "Dolby Vision", "HEVC", "VP9", "AV1" };
  int caps[6];
  const char *origs[6] = { i18n("Sistema"), i18n("Sistema"), i18n("Sistema"), i18n("Decodificador"), i18n("Decodificador"), i18n("Decodificador") };
  int i;

  snprintf(sub, sizeof sub, i18n("%s · %d × %d a %d Hz · Interface em %dp"),
           eqEst.sonda.platRotulo, eqEst.sonda.telaW, eqEst.sonda.telaH, eqEst.sonda.telaHz, eqEst.sonda.uiH);
  eqCabecalho(b, i18n("Tela e imagem"), sub, a);

  snprintf(resTela, sizeof resTela, i18n("%s a %d Hz"), eqEst.sonda.telaW >= 3800 ? "4K" : "1080p", eqEst.sonda.telaHz);
  caps[0] = 1; caps[1] = eqEst.sonda.hdr10; caps[2] = eqEst.sonda.dolbyVision;
  caps[3] = eqEst.sonda.hevc; caps[4] = eqEst.sonda.vp9; caps[5] = eqEst.sonda.av1;

  eqTxt(TXT_AJ_16B, i18n("Recurso"),    tx + colX[0] + 16.0f, y + 20.0f, colW[0], NV_C_GLASS_FG, 0.62f * a, 0);
  eqTxt(TXT_AJ_16B, i18n("Capacidade"), tx + colX[1],         y + 20.0f, colW[1], NV_C_GLASS_FG, 0.62f * a, 0);
  eqTxt(TXT_AJ_16B, i18n("Origem"),     tx + colX[2],         y + 20.0f, colW[2], NV_C_GLASS_FG, 0.62f * a, 0);
  eqTxt(TXT_AJ_16B, i18n("Em uso"),     tx + colX[3],         y + 20.0f, colW[3], NV_C_GLASS_FG, 0.62f * a, 0);
  y += 46.0f;

  for (i = 0; i < 6; i++) {
    int fo = eqZona == 0 && eqListaFoco == i;
    unsigned tinta = fo ? foco_tinta() : NV_C_GLASS_FG;
    GfxRect r = { tx, y + 72.0f * (float)i, tw, 64.0f };
    const char *capTxt = i == 0 ? resTela : caps[i] > 0 ? i18n("Disponível") : caps[i] == 0 ? i18n("Indisponível") : i18n("Sem dados");
    const char *usoTxt = i == 0 ? resTela : "—";
    if (fo) foco_papel(r, 14.0f, a);
    else acNeutraFunda(r, 14.0f / r.h, a);
    eqTxt(TXT_G21B,  recs[i],  r.x + colX[0] + 16.0f, r.y + 32.0f, colW[0], tinta, a, 0);
    eqTxt(TXT_AJ_18, capTxt,   r.x + colX[1],         r.y + 32.0f, colW[1], fo ? tinta : (caps[i] > 0 ? NV_C_PRESSURE_OK : NV_C_GLASS_FG), 0.9f * a, 0);
    eqTxt(TXT_AJ_18, origs[i], r.x + colX[2],         r.y + 32.0f, colW[2], tinta, 0.8f * a, 0);
    eqTxt(TXT_AJ_18, usoTxt,   r.x + colX[3],         r.y + 32.0f, colW[3], tinta, 0.85f * a, 0);
    if (triNavPonteiroLivre() && !eqModalAberta())
      ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, b.y, b.y + b.h, eqPontListaFoco, eqPontListaOk, i, 0);
  }
  psTexto(TXT_AJ_18, i18n("A resolução dos menus pode ser diferente da resolução do vídeo."),
          tx, y + 72.0f * 6.0f + 16.0f, tw, 24.0f, 0.68f * a, 2);
}

static void eqDesAcessorios(GfxRect b, float a) {
  int i, nCon = 0, nSal = 0, n = eqEst.sonda.acessN;
  char sub[128];
  float lw = eqColEsqW(b);
  GfxRect card = eqCardRect(b);
  const EquipAcessorio *sel = (eqListaFoco >= 0 && eqListaFoco < n) ? &eqEst.sonda.acess[eqListaFoco] : NULL;

  for (i = 0; i < n; i++) { if (eqEst.sonda.acess[i].conectado) nCon++; else nSal++; }
  snprintf(sub, sizeof sub, i18n("Nesta TV · %d conectados · %d salvos"), nCon, nSal);
  eqCabecalho(b, i18n("Acessórios"), sub, a);

  for (i = 0; i < n && i < 6; i++) {
    const EquipAcessorio *ac = &eqEst.sonda.acess[i];
    const char *ic = ac->tipo == EQUIP_ACESS_CELULAR ? "aj_smartphone" :
                     ac->tipo == EQUIP_ACESS_GAMEPAD ? "aj_gamepad-2" :
                     ac->tipo == EQUIP_ACESS_USB ? "aj_usb" :
                     ac->tipo == EQUIP_ACESS_AUDIO_EXT ? "aj_speaker" : "aj_tv";
    GfxRect r = { b.x + 40.0f, b.y + 159.0f + 96.0f * (float)i, lw, 88.0f };
    eqDesLinha(b, i, r, ic, ac->nome, ac->estado, ac->revogavel ? "aj_unplug" : "aj_chevron-right", eqZona == 0 && eqListaFoco == i, a);
  }

  acCartaoDes(card, AC_NEUTRO, a);
  if (sel) {
    eqTxt(TXT_G30B, sel->nome, card.x + 32.0f, card.y + 56.0f, card.w - 64.0f, NV_C_GLASS_FG, a, 0);
    psTexto(TXT_AJ_TEXTO,
            sel->tipo == EQUIP_ACESS_CELULAR
              ? i18n("Pode navegar pelos menus e controlar a reprodução. Para revogar o acesso, remova o vínculo com esta TV.")
              : sel->tipo == EQUIP_ACESS_USB
                ? i18n("Unidades USB montadas podem guardar gravações e cópias dos ajustes em Armazenamento.")
                : sel->tipo == EQUIP_ACESS_GAMEPAD
                  ? i18n("Controles de jogos conectados funcionam na navegação dos menus desta TV.")
                  : i18n("Dispositivo identificado nesta TV."),
            card.x + 32.0f, card.y + 104.0f, card.w - 64.0f, 28.0f, 0.78f * a, 3);
    eqKvLinha(card.x + 32.0f, card.y + 240.0f, card.w - 64.0f, i18n("Estado"), sel->estado, sel->conectado ? NV_C_PRESSURE_OK : NV_C_GLASS_FG, a);
    eqKvLinha(card.x + 32.0f, card.y + 296.0f, card.w - 64.0f, i18n("Conexão"), sel->conexao, NV_C_GLASS_FG, a);
    eqKvLinha(card.x + 32.0f, card.y + 352.0f, card.w - 64.0f, i18n("Última atividade"), sel->atividade, NV_C_GLASS_FG, a);
  }
}

static void eqDesPrefs(GfxRect b, float a) {
  int i;
  char v0[64], v1[64], v2[64], v3[64];
  float lw = eqColEsqW(b);
  GfxRect card = eqCardRect(b);
  const char *ics[5] = { "aj_audio-lines", "aj_shield-check", "aj_bell", "aj_headphones", "aj_rotate-ccw" };
  const char *tits[5] = { i18n("Modo de áudio"), i18n("Se o áudio falhar"), i18n("Avisos de conexão"), i18n("Ao perder os fones"), i18n("Restaurar padrões") };

  eqCabecalho(b, i18n("Preferências desta TV"), i18n("Estas escolhas valem apenas para este aparelho."), a);

  snprintf(v0, sizeof v0, "‹  %s  ›", i18n(equip_modo_audio_nome(eqEst.prefs.modoAudio)));
  snprintf(v1, sizeof v1, "‹  %s  ›", i18n(equip_ao_falhar_nome(eqEst.prefs.aoFalhar)));
  snprintf(v2, sizeof v2, "‹  %s  ›", i18n(equip_avisos_nome(eqEst.prefs.avisosConexao)));
  snprintf(v3, sizeof v3, "‹  %s  ›", i18n(equip_fones_nome(eqEst.prefs.aoPerderFones)));
  {
    const char *subs[5] = { v0, v1, v2, v3, i18n("Esquecer ajustes de áudio") };
    for (i = 0; i < 5; i++) {
      GfxRect r = { b.x + 40.0f, b.y + 159.0f + 96.0f * (float)i, lw, 88.0f };
      eqDesLinha(b, i, r, ics[i], tits[i], subs[i], i == 4 ? "aj_chevron-right" : NULL, eqZona == 0 && eqListaFoco == i, a);
    }
  }

  acCartaoDes(card, AC_NEUTRO, a);
  if (eqListaFoco == 0) {
    eqTxt(TXT_G30B, i18n("Modo de áudio"), card.x + 32.0f, card.y + 56.0f, card.w - 64.0f, NV_C_GLASS_FG, a, 0);
    psTexto(TXT_AJ_TEXTO, i18n("Use as setas para escolher e OK para aplicar. A TV continua controlando a saída física do som."),
            card.x + 32.0f, card.y + 104.0f, card.w - 64.0f, 28.0f, 0.78f * a, 3);
    eqKvLinha(card.x + 32.0f, card.y + 240.0f, card.w - 64.0f, i18n("Automático"), i18n("Usa a saída ativa"), eqEst.prefs.modoAudio == EQUIP_MODO_AUTO ? NV_C_PRESSURE_OK : NV_C_GLASS_FG, a);
    eqKvLinha(card.x + 32.0f, card.y + 296.0f, card.w - 64.0f, i18n("Compatível"), i18n("PCM estéreo"), eqEst.prefs.modoAudio == EQUIP_MODO_COMPAT ? NV_C_PRESSURE_OK : NV_C_GLASS_FG, a);
    eqKvLinha(card.x + 32.0f, card.y + 352.0f, card.w - 64.0f, i18n("Áudio direto"), i18n("Se houver suporte"), eqEst.prefs.modoAudio == EQUIP_MODO_DIRETO ? NV_C_PRESSURE_OK : NV_C_GLASS_FG, a);
  } else if (eqListaFoco == 1) {
    eqTxt(TXT_G30B, i18n("Se o áudio falhar"), card.x + 32.0f, card.y + 56.0f, card.w - 64.0f, NV_C_GLASS_FG, a, 0);
    psTexto(TXT_AJ_TEXTO, i18n("Define o que o Nuvio faz se a saída recusar um formato durante o filme."),
            card.x + 32.0f, card.y + 104.0f, card.w - 64.0f, 28.0f, 0.78f * a, 3);
    eqKvLinha(card.x + 32.0f, card.y + 240.0f, card.w - 64.0f, i18n("Padrão"), i18n("Tentar PCM estéreo"), NV_C_PRESSURE_OK, a);
    eqKvLinha(card.x + 32.0f, card.y + 296.0f, card.w - 64.0f, i18n("Alternativa"), i18n("Manter silêncio e avisar"), NV_C_GLASS_FG, a);
  } else if (eqListaFoco == 2) {
    eqTxt(TXT_G30B, i18n("Avisos de conexão"), card.x + 32.0f, card.y + 56.0f, card.w - 64.0f, NV_C_GLASS_FG, a, 0);
    psTexto(TXT_AJ_TEXTO, i18n("Escolhe quando a ilha avisa sobre troca de saída de som ou desconexão durante o filme."),
            card.x + 32.0f, card.y + 104.0f, card.w - 64.0f, 28.0f, 0.78f * a, 3);
    eqKvLinha(card.x + 32.0f, card.y + 240.0f, card.w - 64.0f, i18n("Mostrar na ilha"), i18n("Novas saídas e falhas"), eqEst.prefs.avisosConexao == EQUIP_AVISO_ILHA ? NV_C_PRESSURE_OK : NV_C_GLASS_FG, a);
    eqKvLinha(card.x + 32.0f, card.y + 296.0f, card.w - 64.0f, i18n("Só problemas"), i18n("Falha de áudio e fones"), eqEst.prefs.avisosConexao == EQUIP_AVISO_PROBLEMAS ? NV_C_PRESSURE_OK : NV_C_GLASS_FG, a);
    eqKvLinha(card.x + 32.0f, card.y + 352.0f, card.w - 64.0f, i18n("Desligados"), i18n("Sem avisos no filme"), eqEst.prefs.avisosConexao == EQUIP_AVISO_DESLIGADO ? NV_C_PRESSURE_OK : NV_C_GLASS_FG, a);
  } else if (eqListaFoco == 3) {
    eqTxt(TXT_G30B, i18n("Ao perder os fones"), card.x + 32.0f, card.y + 56.0f, card.w - 64.0f, NV_C_GLASS_FG, a, 0);
    psTexto(TXT_AJ_TEXTO, i18n("Evita que o som passe de repente para os alto-falantes da TV quando os fones desligam."),
            card.x + 32.0f, card.y + 104.0f, card.w - 64.0f, 28.0f, 0.78f * a, 3);
    eqKvLinha(card.x + 32.0f, card.y + 240.0f, card.w - 64.0f, i18n("Escolha atual"), i18n(equip_fones_nome(eqEst.prefs.aoPerderFones)), NV_C_PRESSURE_OK, a);
  } else {
    eqTxt(TXT_G30B, i18n("Restaurar padrões"), card.x + 32.0f, card.y + 56.0f, card.w - 64.0f, NV_C_GLASS_FG, a, 0);
    psTexto(TXT_AJ_TEXTO, i18n("O modo volta para Automático, os avisos voltam à ilha e a perda dos fones pausa o vídeo. Os testes e os vínculos com celulares serão mantidos."),
            card.x + 32.0f, card.y + 104.0f, card.w - 64.0f, 28.0f, 0.78f * a, 4);
  }
}

static void eqDesDetectar(GfxRect b, float a) {
  int i, conc = eqEst.detectando ? eqEst.etapa : 4;
  char prog[64];
  float lw = eqColEsqW(b);
  GfxRect card = eqCardRect(b);
  const char *tits[4] = { i18n("Tela e imagem"), i18n("Saída de áudio"), i18n("Formatos da saída"), i18n("Acessórios") };
  const char *ics[4]  = { "aj_monitor", "aj_audio-lines", "aj_list-checks", "aj_gamepad-2" };

  eqCabecalho(b, eqEst.detectando ? i18n("Detectando equipamentos") : i18n("Equipamentos atualizados"),
              eqEst.detectando ? i18n("A verificação continua enquanto você usa o Nuvio.") : i18n("Nova leitura concluída nesta TV."), a);

  for (i = 0; i < 4; i++) {
    const char *st = i < conc ? i18n("Concluído") : (i == conc && eqEst.detectando) ? i18n("Consultando a TV…") : i18n("Aguardando");
    GfxRect r = { b.x + 40.0f, b.y + 159.0f + 96.0f * (float)i, lw, 88.0f };
    eqDesLinha(b, i, r, ics[i], tits[i], st, i < conc ? "aj_check" : "aj_refresh-cw", eqZona == 0 && eqListaFoco == i, a);
  }

  acCartaoDes(card, AC_NEUTRO, a);
  eqTxt(TXT_G30B, eqEst.detectando ? i18n("Consultando a saída") : i18n("Leitura pronta"), card.x + 32.0f, card.y + 56.0f, card.w - 64.0f, NV_C_GLASS_FG, a, 0);
  psTexto(TXT_AJ_TEXTO, i18n("O Nuvio atualiza a lista quando a TV responde. O áudio do filme continua como está."),
          card.x + 32.0f, card.y + 104.0f, card.w - 64.0f, 28.0f, 0.78f * a, 3);
  snprintf(prog, sizeof prog, i18n("%d de 4 etapas"), conc);
  eqKvLinha(card.x + 32.0f, card.y + 240.0f, card.w - 64.0f, i18n("Concluído"), prog, conc >= 4 ? NV_C_PRESSURE_OK : NV_C_PRESSURE_WARN, a);
  eqKvLinha(card.x + 32.0f, card.y + 296.0f, card.w - 64.0f, i18n("Última leitura"), eqEst.ultimaLeitura[0] ? eqEst.ultimaLeitura : i18n("Agora"), NV_C_GLASS_FG, a);
  eqKvLinha(card.x + 32.0f, card.y + 352.0f, card.w - 64.0f, i18n("Dados anteriores"), i18n(eqEst.temAnterior ? "Disponíveis" : "Sem leitura"), NV_C_GLASS_FG, a);
}

static void eqDesTeste(GfxRect b, float a) {
  const EquipSaida *at = eqEmUso();
  EquipTesteTipo tp = (EquipTesteTipo)(eqListaFoco >= 0 && eqListaFoco < EQUIP_TESTE_N ? eqListaFoco : 0);
  float lw = eqColEsqW(b);
  GfxRect card = eqCardRect(b);
  const char *ics[4]  = { "aj_headphones", "aj_speaker", "aj_audio-lines", "aj_file-audio" };
  const char *subs[4] = { i18n("Esquerda e direita"), i18n("Seis sinais em sequência"), i18n("Oito sinais em sequência"), "Dolby Digital Plus · 5.1" };
  int i;

  eqCabecalho(b, i18n("Testar áudio"), eqResumo(), a);

  for (i = 0; i < EQUIP_TESTE_N; i++) {
    GfxRect r = { b.x + 40.0f, b.y + 159.0f + 96.0f * (float)i, lw, 88.0f };
    eqDesLinha(b, i, r, ics[i], i18n(equip_teste_tipo_nome((EquipTesteTipo)i)), subs[i], "aj_chevron-right", eqZona == 0 && eqListaFoco == i, a);
  }

  acCartaoDes(card, AC_NEUTRO, a);
  gfx_icone((GfxRect){ card.x + 32.0f, card.y + 30.0f, 44.0f, 44.0f }, ics[tp], GFX_TOK_RGB(NV_C_GLASS_FG), a);
  eqTxt(TXT_G30B, i18n(equip_teste_tipo_nome(tp)), card.x + 32.0f, card.y + 114.0f, card.w - 64.0f, NV_C_GLASS_FG, a, 0);
  psTexto(TXT_AJ_TEXTO, i18n("Ouça um sinal curto por vez. Confirme se o som veio do lado indicado. Use Voltar para encerrar a qualquer momento."),
          card.x + 32.0f, card.y + 158.0f, card.w - 64.0f, 28.0f, 0.78f * a, 3);
  eqKvLinha(card.x + 32.0f, card.y + 307.0f, card.w - 64.0f, i18n("Sinal"), equip_teste_sinal_nome(tp), NV_C_GLASS_FG, a);
  eqKvLinha(card.x + 32.0f, card.y + 368.0f, card.w - 64.0f, i18n("Saída"), i18n(equip_conexao_nome(at ? at->conexao : EQUIP_CON_DESCONHECIDA)), NV_C_GLASS_FG, a);
  eqKvLinha(card.x + 32.0f, card.y + 429.0f, card.w - 64.0f, i18n("Reprodução"), i18n("Pausa durante o teste"), NV_C_GLASS_FG, a);
}

static void eqDesResultados(GfxRect b, float a) {
  const EquipResultadoSaida *r = equip_resultado_atual(&eqEst);
  char sub[160], s0[64], s1[64], s2[64], s3[64];
  float lw = eqColEsqW(b);
  GfxRect card = eqCardRect(b);
  int i;

  snprintf(sub, sizeof sub, "%s · %s", eqResumo(), (r && r->dataTexto[0]) ? r->dataTexto : i18n("Ainda não testado"));
  eqCabecalho(b, i18n("Resultados desta saída"), sub, a);

  if (r && r->estereoTotal > 0) snprintf(s0, sizeof s0, i18n("%d de %d sinais ouvidos"), r->estereoOuvidos, r->estereoTotal);
  else snprintf(s0, sizeof s0, "%s", i18n("Ainda não testado"));
  if (r && r->c51Total > 0) snprintf(s1, sizeof s1, i18n("%d de %d sinais ouvidos"), r->c51Ouvidos, r->c51Total);
  else snprintf(s1, sizeof s1, "%s", i18n("Ainda não testado"));
  if (r && r->formatoOuvido >= 0) snprintf(s2, sizeof s2, "%s", i18n(r->formatoOuvido ? "Trecho ouvido" : "Sem som"));
  else snprintf(s2, sizeof s2, "%s", i18n("Ainda não testado"));
  if (r && r->c71Total > 0) snprintf(s3, sizeof s3, i18n("%d de %d sinais ouvidos"), r->c71Ouvidos, r->c71Total);
  else snprintf(s3, sizeof s3, "%s", i18n("Ainda não testado"));

  {
    const char *tits[4] = { i18n("Estéreo"), i18n("Canais 5.1"), "Dolby Digital Plus", i18n("Canais 7.1") };
    const char *subs[4] = { s0, s1, s2, s3 };
    const char *ics[4]  = { "aj_headphones", "aj_speaker", "aj_file-audio", "aj_audio-lines" };
    for (i = 0; i < 4; i++) {
      GfxRect row = { b.x + 40.0f, b.y + 159.0f + 96.0f * (float)i, lw, 88.0f };
      eqDesLinha(b, i, row, ics[i], tits[i], subs[i], NULL, eqZona == 0 && eqListaFoco == i, a);
    }
  }

  acCartaoDes(card, AC_NEUTRO, a);
  eqTxt(TXT_G30B, r ? i18n("Resultado salvo") : i18n("Sem resultado salvo"), card.x + 32.0f, card.y + 56.0f, card.w - 64.0f, NV_C_GLASS_FG, a, 0);
  psTexto(TXT_AJ_TEXTO,
          r ? i18n("O Nuvio guardou sua resposta para esta saída. Se a saída ou o formato mudar, faça o teste de novo.")
            : i18n("Faça um teste de áudio para confirmar os canais ouvidos nesta saída."),
          card.x + 32.0f, card.y + 104.0f, card.w - 64.0f, 28.0f, 0.78f * a, 3);
  eqKvLinha(card.x + 32.0f, card.y + 240.0f, card.w - 64.0f, i18n("Saída"), eqResumo(), NV_C_GLASS_FG, a);
  eqKvLinha(card.x + 32.0f, card.y + 296.0f, card.w - 64.0f, i18n("Sua resposta"), r ? i18n("Salva nesta TV") : "—", r ? NV_C_PRESSURE_OK : NV_C_GLASS_FG, a);
  eqKvLinha(card.x + 32.0f, card.y + 352.0f, card.w - 64.0f, i18n("Recepção final"), i18n("Sem dados"), NV_C_GLASS_FG, a);
}

static void eqDesOrigem(GfxRect b, float a) {
  float tx = b.x + 40.0f, tw = b.w - 80.0f, y = b.y + 159.0f;
  float colX[3] = { 0.0f, tw * 0.29f, tw * 0.59f };
  float colW[3] = { tw * 0.27f, tw * 0.28f, tw * 0.39f };
  const char *lin[6][3] = {
    { "Faixa do filme",     "TrueHD 7.1",     "Metadados do arquivo" },
    { "Envio pelo app",     "TrueHD direto",  "Medição durante a reprodução" },
    { "Saída da TV",        "HDMI eARC",      "Declarada pelo sistema" },
    { "Compatibilidade",    "DTS provável",   "Estimativa pelo modelo" },
    { "Teste de canais",    "6 sinais ouvidos","Confirmado por você" },
    { "Formato no receptor","Sem dados",      "Não foi possível verificar" }
  };
  int i;

  eqCabecalho(b, i18n("Como sabemos o que está em uso"), i18n("Ajustes desta TV · Origem dos dados"), a);

  eqTxt(TXT_AJ_16B, i18n("Informação"),          tx + colX[0] + 16.0f, y + 20.0f, colW[0], NV_C_GLASS_FG, 0.62f * a, 0);
  eqTxt(TXT_AJ_16B, i18n("Exemplo"),             tx + colX[1],         y + 20.0f, colW[1], NV_C_GLASS_FG, 0.62f * a, 0);
  eqTxt(TXT_AJ_16B, i18n("Como foi verificada"), tx + colX[2],         y + 20.0f, colW[2], NV_C_GLASS_FG, 0.62f * a, 0);
  y += 46.0f;

  for (i = 0; i < 6; i++) {
    int fo = eqZona == 0 && eqListaFoco == i;
    unsigned tinta = fo ? foco_tinta() : NV_C_GLASS_FG;
    GfxRect r = { tx, y + 72.0f * (float)i, tw, 64.0f };
    if (fo) foco_papel(r, 14.0f, a);
    else acNeutraFunda(r, 14.0f / r.h, a);
    eqTxt(TXT_G21B,  i18n(lin[i][0]), r.x + colX[0] + 16.0f, r.y + 32.0f, colW[0], tinta, a, 0);
    eqTxt(TXT_AJ_18, i == 0 || i == 2 ? lin[i][1] : i18n(lin[i][1]), r.x + colX[1], r.y + 32.0f, colW[1], tinta, 0.85f * a, 0);
    eqTxt(TXT_AJ_18, i18n(lin[i][2]), r.x + colX[2], r.y + 32.0f, colW[2], tinta, 0.85f * a, 0);
    if (triNavPonteiroLivre() && !eqModalAberta())
      ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, b.y, b.y + b.h, eqPontListaFoco, eqPontListaOk, i, 0);
  }
  psTexto(TXT_AJ_18, i18n("Ouvir o teste confirma que houve som. Para saber se o receptor reproduziu Atmos, consulte o visor ou o aplicativo do fabricante."),
          tx, y + 72.0f * 6.0f + 16.0f, tw, 24.0f, 0.68f * a, 2);
}

static void eqDesenhar(GfxRect b, float viva, float a) {
  GfxRecorteAnt ra;
  float gt = gfx_opacidade_grupo;
  eqGarantir(0);
  if (a <= 0.004f) return;
  gfx_opacidade_grupo = gt * a * anim_mistura(0.8f, 1.0f, viva);
  ra = gfx_recorte_dentro(b.x, b.y, b.w, b.h);
  b.w = psLarg();
  switch (eqPag) {
    case EQ_PAG_SAIDAS:     eqDesSaidas(b, 1.0f); break;
    case EQ_PAG_FORMATOS:   eqDesFormatos(b, 1.0f); break;
    case EQ_PAG_TELA:       eqDesTela(b, 1.0f); break;
    case EQ_PAG_ACESSORIOS: eqDesAcessorios(b, 1.0f); break;
    case EQ_PAG_PREFS:      eqDesPrefs(b, 1.0f); break;
    case EQ_PAG_DETECTAR:   eqDesDetectar(b, 1.0f); break;
    case EQ_PAG_TESTE:      eqDesTeste(b, 1.0f); break;
    case EQ_PAG_RESULTADOS: eqDesResultados(b, 1.0f); break;
    case EQ_PAG_ORIGEM:     eqDesOrigem(b, 1.0f); break;
    default:                eqDesInicio(b, 1.0f); break;
  }
  eqDesBotoesBarra(b, 1.0f);
  gfx_recorte_voltar(ra);
  gfx_opacidade_grupo = gt;
}

// --- Modais em tela cheia (EQ F2, F3, F4, F6, G1..G6, H6, J5, L4, L5) ----------------------
static void eqDesCaixaCanal(float x, float y, const char *sigla, int estado, float a) {
  // estado: 0 pendente, 1 ativo, 2 ouvido, 3 nao ouvido
  GfxRect r = { x, y, 78.0f, 78.0f };
  unsigned corFundo = estado == 1 ? NV_C_PRESSURE_OK : estado == 2 ? NV_C_PRESSURE_OK : estado == 3 ? NV_C_PRESSURE_WARN : NV_C_GLASS_FG;
  float alphaFundo = estado == 1 ? 0.92f : estado == 2 ? 0.28f : estado == 3 ? 0.28f : 0.08f;
  unsigned corTxt = estado == 1 ? NV_C_AJ_FOCO_TINTA : NV_C_GLASS_FG;
  gfx_cor(r, 18.0f / 78.0f, GFX_TOK_RGB(corFundo), alphaFundo * a);
  eqTxt(TXT_G21B, sigla, r.x, r.y + 39.0f, r.w, corTxt, a, 1);
}

static void eqModalDesenhar(void) {
  GfxRect tela = { 0.0f, 0.0f, NV_VTELA_W, NV_VTELA_H };
  const float cx = (NV_VTELA_W - NV_LAYOUT_REAL_W) * 0.5f, cy = (NV_VTELA_H - NV_LAYOUT_REAL_H) * 0.5f;
  gfx_cor(tela, 0.0f, GFX_TOK_RGB(NV_C_AJ_FUNDO_VEU), 0.78f);

  if (eqModal == EQ_MOD_RESTAURAR || eqModal == EQ_MOD_REMOVER_CEL) {
    GfxRect m = { 540.0f + cx, 340.0f + cy, 840.0f, 380.0f };
    float x = m.x + 44.0f;
    gfx_cor(m, 28.0f / m.h, GFX_TOK_RGB(NV_C_AJ_EMBLEMA_2), 0.98f);
    if (eqModal == EQ_MOD_RESTAURAR) {
      eqTxt(TXT_G30B, i18n("Restaurar os padrões de áudio?"), m.x + 44.0f, m.y + 66.0f, m.w - 88.0f, NV_C_GLASS_FG, 1.0f, 0);
      psTexto(TXT_AJ_TEXTO, i18n("O modo volta para Automático, os avisos voltam à ilha e a perda dos fones pausa o vídeo. Os testes e os vínculos com celulares serão mantidos."),
              m.x + 44.0f, m.y + 114.0f, m.w - 88.0f, 30.0f, 0.82f, 4);
      x += eqDesBotaoEx(x, m.y + m.h - 94.0f, "aj_rotate-ccw", i18n("Restaurar"), eqModalFoco == 0, 1.0f, m.y, m.y + m.h, eqPontModalFoco, eqPontModalOk, 0) + 14.0f;
      eqDesBotaoEx(x, m.y + m.h - 94.0f, NULL, i18n("Cancelar"), eqModalFoco == 1, 1.0f, m.y, m.y + m.h, eqPontModalFoco, eqPontModalOk, 1);
    } else {
      char tit[160];
      snprintf(tit, sizeof tit, i18n("Remover vínculo com %s?"), eqRevCelNome[0] ? eqRevCelNome : i18n("Celular"));
      eqTxt(TXT_G30B, tit, m.x + 44.0f, m.y + 66.0f, m.w - 88.0f, NV_C_GLASS_FG, 1.0f, 0);
      psTexto(TXT_AJ_TEXTO, i18n("Este celular deixará de controlar a TV até ser pareado novamente."),
              m.x + 44.0f, m.y + 114.0f, m.w - 88.0f, 30.0f, 0.82f, 3);
      x += eqDesBotaoEx(x, m.y + m.h - 94.0f, "aj_unplug", i18n("Remover vínculo"), eqModalFoco == 0, 1.0f, m.y, m.y + m.h, eqPontModalFoco, eqPontModalOk, 0) + 14.0f;
      eqDesBotaoEx(x, m.y + m.h - 94.0f, NULL, i18n("Cancelar"), eqModalFoco == 1, 1.0f, m.y, m.y + m.h, eqPontModalFoco, eqPontModalOk, 1);
    }
    return;
  }

  if (eqModal == EQ_MOD_TESTE) {
    GfxRect m = { 386.0f + cx, 178.0f + cy, 1148.0f, 724.0f };
    EquipTeste *t = &eqEst.teste;
    char cab[160], passo[64];
    float x = m.x + 44.0f;

    gfx_cor(m, 28.0f / m.h, GFX_TOK_RGB(NV_C_AJ_EMBLEMA_2), 0.98f);
    gfx_icone((GfxRect){ m.x + 44.0f, m.y + 30.0f, 30.0f, 30.0f }, "aj_audio-lines", GFX_TOK_RGB(NV_C_GLASS_FG), 1.0f);
    snprintf(cab, sizeof cab, "%s · %s", eqEmUso() && t->saidaIniNome[0] ? t->saidaIniNome : eqResumo(), equip_teste_sinal_nome(t->tipo));
    eqTxt(TXT_G23B, cab, m.x + 94.0f, m.y + 45.0f, 680.0f, NV_C_GLASS_FG, 1.0f, 0);
    if (t->estado == EQUIP_TS_TOCANDO)
      snprintf(passo, sizeof passo, i18n("Canal %d de %d"), t->canalIdx + 1, t->canaisTotal);
    else if (t->estado == EQUIP_TS_PREPARAR)
      snprintf(passo, sizeof passo, "%s", i18n("Preparar teste"));
    else if (t->estado == EQUIP_TS_RESULTADO)
      snprintf(passo, sizeof passo, "%s", i18n("Resultado"));
    else
      snprintf(passo, sizeof passo, "%s", i18n("Teste interrompido"));
    {
      TxtLinha pl = txt_linha_corta_bruta(AJ_TEXTO(TXT_AJ_18), passo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 304.0f);
      txt_desenhar_alpha(pl, m.x + m.w - 44.0f - pl.w, m.y + 45.0f - pl.h * 0.5f, 0.75f);
    }
    gfx_cor((GfxRect){ m.x, m.y + 87.0f, m.w, 1.0f }, 0.0f, GFX_TOK_RGB(NV_C_GLASS_FG), 0.12f);

    if (t->estado == EQUIP_TS_PREPARAR) {
      eqTxt(TXT_VOD_38B, i18n("Comece em volume baixo"), m.x + 44.0f, m.y + 184.0f, m.w - 88.0f, NV_C_GLASS_FG, 1.0f, 0);
      psTexto(TXT_AJ_TEXTO, i18n("O Nuvio vai enviar um sinal curto por vez para cada canal. O vídeo permanece pausado durante o teste e o modo anterior volta ao sair."),
              m.x + 44.0f, m.y + 240.0f, m.w - 88.0f, 32.0f, 0.82f, 4);
      x += eqDesBotaoEx(x, m.y + 614.0f, "aj_play", i18n("Começar"), eqModalFoco == 0, 1.0f, m.y, m.y + m.h, eqPontModalFoco, eqPontModalOk, 0) + 14.0f;
      eqDesBotaoEx(x, m.y + 614.0f, NULL, i18n("Cancelar"), eqModalFoco == 1, 1.0f, m.y, m.y + m.h, eqPontModalFoco, eqPontModalOk, 1);
    } else if (t->estado == EQUIP_TS_TOCANDO) {
      GfxRect sala = { m.x + 44.0f, m.y + 128.0f, 522.0f, 436.0f };
      char cnt[64];
      float frac = triClamp(t->tempoRestante / 12.0f, 0.0f, 1.0f);
      // Mapa visual da sala (EQ F3 / F4 / L4)
      gfx_cor(sala, 22.0f / sala.h, GFX_TOK_RGB(NV_C_AJ_FUNDO_BASE), 0.55f);
      gfx_cor((GfxRect){ sala.x + 150.0f, sala.y + 25.0f, 222.0f, 8.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), 0.45f);
      eqTxt(TXT_AJ_16B, "TV", sala.x + 164.0f, sala.y + 52.0f, 194.0f, NV_C_GLASS_FG, 0.65f, 1);
      gfx_icone((GfxRect){ sala.x + 231.0f, sala.y + 212.0f, 60.0f, 60.0f }, "aj_sofa", GFX_TOK_RGB(NV_C_GLASS_FG), 0.72f);

      if (t->tipo == EQUIP_TESTE_ESTEREO) {
        int e0 = t->canalIdx == 0 ? 1 : t->ouvidos[0] == 1 ? 2 : t->ouvidos[0] == 0 ? 3 : 0;
        int e1 = t->canalIdx == 1 ? 1 : t->ouvidos[1] == 1 ? 2 : t->ouvidos[1] == 0 ? 3 : 0;
        eqDesCaixaCanal(sala.x + 56.0f,  sala.y + 178.0f, "E", e0, 1.0f);
        eqDesCaixaCanal(sala.x + 388.0f, sala.y + 178.0f, "D", e1, 1.0f);
      } else if (t->tipo == EQUIP_TESTE_FORMATO) {
        eqDesCaixaCanal(sala.x + 222.0f, sala.y + 100.0f, "DD+", 1, 1.0f);
      } else {
        static const float CX[8] = { 56, 388, 222, 365, 56, 388, 146, 298 };
        static const float CY[8] = { 83,  83,  83, 205, 319, 319, 344, 344 };
        int i;
        for (i = 0; i < t->canaisTotal && i < 8; i++) {
          int st = t->canalIdx == i ? 1 : t->ouvidos[i] == 1 ? 2 : t->ouvidos[i] == 0 ? 3 : 0;
          eqDesCaixaCanal(sala.x + CX[i], sala.y + CY[i], equip_canal_sigla(t->tipo, i), st, 1.0f);
        }
      }

      // Informacao do canal ativo a direita
      eqTxt(TXT_VOD_38B, i18n(equip_canal_nome(t->tipo, t->canalIdx)), m.x + 615.0f, m.y + 184.0f, 483.0f, NV_C_GLASS_FG, 1.0f, 0);
      eqTxt(TXT_G23B, i18n("Você ouviu o sinal nesta caixa?"), m.x + 615.0f, m.y + 252.0f, 485.0f, NV_C_GLASS_FG, 0.95f, 0);
      psTexto(TXT_AJ_TEXTO, i18n("Se o som veio de outro lado, escolha “Não ouvi” para conferir a posição."),
              m.x + 615.0f, m.y + 306.0f, 480.0f, 30.0f, 0.72f, 3);
      snprintf(cnt, sizeof cnt, i18n("O teste termina em %d s"), (int)ceilf(t->tempoRestante));
      eqTxt(TXT_AJ_18, cnt, m.x + 615.0f, m.y + 478.0f, 456.0f, NV_C_PRESSURE_WARN, 1.0f, 0);
      gfx_cor((GfxRect){ m.x + 615.0f, m.y + 516.0f, 442.0f, 6.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), 0.14f);
      gfx_cor((GfxRect){ m.x + 615.0f, m.y + 516.0f, 442.0f * frac, 6.0f }, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_WARN), 0.95f);

      x += eqDesBotaoEx(x, m.y + 614.0f, "aj_check", i18n("Ouvi"), eqModalFoco == 0, 1.0f, m.y, m.y + m.h, eqPontModalFoco, eqPontModalOk, 0) + 14.0f;
      x += eqDesBotaoEx(x, m.y + 614.0f, "aj_volume-x", i18n("Não ouvi"), eqModalFoco == 1, 1.0f, m.y, m.y + m.h, eqPontModalFoco, eqPontModalOk, 1) + 14.0f;
      x += eqDesBotaoEx(x, m.y + 614.0f, "aj_refresh-cw", i18n("Repetir sinal"), eqModalFoco == 2, 1.0f, m.y, m.y + m.h, eqPontModalFoco, eqPontModalOk, 2) + 14.0f;
      eqDesBotaoEx(x, m.y + 614.0f, NULL, i18n("Cancelar"), eqModalFoco == 3, 1.0f, m.y, m.y + m.h, eqPontModalFoco, eqPontModalOk, 3);
    } else if (t->estado == EQUIP_TS_RESULTADO) {
      char resTit[128];
      if (t->tipo == EQUIP_TESTE_FORMATO)
        snprintf(resTit, sizeof resTit, "%s", i18n(t->totalOuvidos > 0 ? "Você confirmou que ouviu o trecho" : "Nenhum som confirmado no trecho"));
      else
        snprintf(resTit, sizeof resTit, i18n("%d de %d sinais ouvidos"), t->totalOuvidos, t->canaisTotal);
      eqTxt(TXT_VOD_38B, resTit, m.x + 44.0f, m.y + 184.0f, m.w - 88.0f, t->totalOuvidos == t->canaisTotal ? NV_C_PRESSURE_OK : NV_C_PRESSURE_WARN, 1.0f, 0);
      psTexto(TXT_AJ_TEXTO, i18n("O resultado foi salvo para esta saída. O modo anterior foi restaurado."),
              m.x + 44.0f, m.y + 240.0f, m.w - 88.0f, 32.0f, 0.82f, 3);
      x += eqDesBotaoEx(x, m.y + 614.0f, "aj_refresh-cw", i18n("Refazer teste"), eqModalFoco == 0, 1.0f, m.y, m.y + m.h, eqPontModalFoco, eqPontModalOk, 0) + 14.0f;
      eqDesBotaoEx(x, m.y + 614.0f, "aj_check", i18n("Concluir"), eqModalFoco == 1, 1.0f, m.y, m.y + m.h, eqPontModalFoco, eqPontModalOk, 1);
    } else {
      const char *tit = t->motivo == EQUIP_INT_TEMPO_ESGOTADO ? i18n("Tempo esgotado") :
                        t->motivo == EQUIP_INT_SAIDA_MUDOU ? i18n("Saída trocada no teste") :
                        i18n("Teste cancelado");
      eqTxt(TXT_VOD_38B, tit, m.x + 44.0f, m.y + 184.0f, m.w - 88.0f, NV_C_PRESSURE_WARN, 1.0f, 0);
      psTexto(TXT_AJ_TEXTO, i18n("O sinal foi interrompido e o modo anterior foi restaurado."),
              m.x + 44.0f, m.y + 240.0f, m.w - 88.0f, 32.0f, 0.82f, 3);
      x += eqDesBotaoEx(x, m.y + 614.0f, "aj_refresh-cw", i18n("Tentar novamente"), eqModalFoco == 0, 1.0f, m.y, m.y + m.h, eqPontModalFoco, eqPontModalOk, 0) + 14.0f;
      eqDesBotaoEx(x, m.y + 614.0f, NULL, i18n("Fechar"), eqModalFoco == 1, 1.0f, m.y, m.y + m.h, eqPontModalFoco, eqPontModalOk, 1);
    }
  }
}

// --- Getters publicos das preferencias locais desta TV -------------------------------------
int ajustes_equip_modo_audio(void) { eqGarantir(0); return (int)eqEst.prefs.modoAudio; }
int ajustes_equip_ao_falhar(void) { eqGarantir(0); return (int)eqEst.prefs.aoFalhar; }
int ajustes_equip_deve_avisar(int ehProblema) { eqGarantir(0); return equip_deve_avisar(&eqEst.prefs, ehProblema); }
int ajustes_equip_pausar_ao_perder_fones(void) { eqGarantir(0); return eqEst.prefs.aoPerderFones == EQUIP_FONES_PAUSAR ? 1 : 0; }

#ifdef AJUSTES_TESTE
void ajustes_teste_equip_captura(int cenario, const EquipSonda *sonda, const char *horaTexto) {
  int op = psItemDe(AJ_EQUIPAMENTOS);
  int m = op >= 0 ? triDono(op) : -1;
  setenv("NUVIO_EQUIP_SEM_AUDIO", "1", 1);
  equip_iniciar(&eqEst);
  eqInit = 1;
  if (sonda) equip_aplicar_sonda(&eqEst, sonda, horaTexto);
  equip_teste_preparar(&eqEst, EQUIP_TESTE_ESTEREO, 0, 0);
  equip_teste_comecar(&eqEst);
  equip_teste_responder(&eqEst, 1, horaTexto);
  equip_teste_responder(&eqEst, 1, horaTexto);
  equip_teste_preparar(&eqEst, EQUIP_TESTE_51, 0, 0);
  equip_teste_comecar(&eqEst);
  for (int i = 0; i < 6; i++) equip_teste_responder(&eqEst, 1, horaTexto);
  equip_teste_fechar(&eqEst);
  eqModalFechar();
  montarTela();
  if (m >= 0) {
    focarSecao(secDoItem[m]);
    triIlha = TRI_LISTA; triUtil = 0; triPai = paiDoItem[m]; triSubmenu = m;
    focar(op);
    psL = 1.0f; psLV = 0.0f; psPag = psDoMenu(m);
    r2Casc = 1.0f; r2CascV = 0.0f;
  }
  switch (cenario) {
    case 0: eqIrPara(EQ_PAG_INICIO); break;
    case 1: eqIrPara(EQ_PAG_FORMATOS); eqListaFoco = 4; break;
    case 2: eqIrPara(EQ_PAG_TELA); eqListaFoco = 2; break;
    case 3: eqIrPara(EQ_PAG_ACESSORIOS); eqListaFoco = 1; break;
    case 4: eqIrPara(EQ_PAG_PREFS); eqListaFoco = 0; break;
    case 5: eqIrPara(EQ_PAG_DETECTAR); equip_detectar_iniciar(&eqEst); eqEst.etapa = 2; break;
    case 6: eqIrPara(EQ_PAG_SAIDAS); eqListaFoco = 0; break;
    case 7: eqIrPara(EQ_PAG_TESTE); eqListaFoco = 1; break;
    case 8:
      eqIrPara(EQ_PAG_TESTE); eqListaFoco = 1;
      equip_teste_preparar(&eqEst, EQUIP_TESTE_51, 1, 0);
      equip_teste_comecar(&eqEst);
      eqEst.teste.ouvidos[0] = 1; eqEst.teste.ouvidos[1] = 1;
      eqEst.teste.canalIdx = 2; eqEst.teste.tempoRestante = 10.6f;
      eqModal = EQ_MOD_TESTE; eqModalFoco = 0;
      break;
    case 9: eqIrPara(EQ_PAG_RESULTADOS); eqListaFoco = 1; break;
    case 10: eqIrPara(EQ_PAG_ORIGEM); eqListaFoco = 0; break;
    case 11:
      eqIrPara(EQ_PAG_PREFS); eqListaFoco = 4;
      eqModal = EQ_MOD_RESTAURAR; eqModalFoco = 1;
      break;
    default: eqIrPara(EQ_PAG_INICIO); break;
  }
  r2Casc = 1.0f; r2CascV = 0.0f;
}
#endif
