// FOLHAS LEGENDAS E AUDIO NA TV (Fluxo 11, 26/12/2026). Incluido por faixas.c. E a porta de
// entrada: a faixa em uso num cartao grande, os ajustes em cartoes e, embaixo, as listas de
// sempre (legendasui.c, corpoLista, corpoExt) e o Estilo. Voltar de uma delas volta para ca.
enum { HB_NADA = 0, HB_LEGENDAS, HB_AUDIO };
enum { HI_LEG = 1, HI_ATRASO, HI_SYNC, HI_SEG, HI_BUSCA, HI_TODAS, HI_ESTILO, HI_IRAUDIO,
       HI_FAIXA, HI_VEL, HI_NOITE, HI_AATRASO, HI_OUTRA, HI_VOL, HI_TFAIXAS, HI_IRLEG, HI_TRAD, HI_N };
#define HB_W 760.0f
#define HB_MAX 9
typedef struct { int id, lin; GfxRect r; } HubCel;
typedef struct { int numero, stream, indice, ordinal; } HubAudioId;
static struct {
  int pag, volta;              // a folha aberta; de qual delas se saiu para uma lista (0 = nenhuma)
  int atalho;                  // linha de origem ao cruzar Áudio e Legendas
  int foco, regua;             // o item em foco; regua aberta (HI_ATRASO, HI_AATRASO, HI_VEL, HI_VOL)
  int antes;                   // o valor de antes da regua, para o Voltar
#ifdef NV_ATRASO_MEM
  uint64_t atrasoChaveAntes;
  int atrasoPerfilAntes;
  int somGrupo, somAntes;    // a saída da régua e o valor dela antes
  int somTocou;              // nesta régua já: 1 = ajustou, 2 = trocou de opção
  int somTemp;               // o pedido sem faixa de quando a régua abriu
#endif
  int opcao, nAudio, chaveAudio;     // em foco (-1 = recolhida), tamanho e abertura da lista
  int externa;
  unsigned fonte;
  uint64_t doadora;
  HubAudioId faixas[NV_FAIXA_MAX];
  FtvViva lista;
  FtvMola f[HI_N]; float reg, rol; Uint32 t;
} hub = { .opcao = -1, .lista = { .fechada = 60, .aberta = 148, .vao = 4 } };

static int hubLinha(int id) { return id == HI_TRAD || id == HI_BUSCA || id == HI_TODAS || id == HI_ESTILO || id == HI_IRAUDIO || id == HI_TFAIXAS || id == HI_IRLEG; }
static int hubGrande(int id) { return id == HI_LEG || id == HI_FAIXA; }

static int hubAberto(void) { return hub.pag; }
static int hubDeOnde(void) { return hub.volta; }
// A lista pertence a esta abertura da fonte e a estas faixas. Em MKV o
// numero nativo pode ser -1 em todas; o TrackNumber e o ordinal as distinguem.
static HubAudioId hubAudioId(const VideoFaixa *v) {
  return (HubAudioId){ video_audio_numero_memoria(v), v->stream_id, v->stream_index, v->ordinalMkv };
}
static uint64_t hubDoadora(void) { return audioext_tocando() ? legsync_hash_url(audioext_url()) : 0; }
static int hubAudioValido(void) {
  if (hub.opcao < 0 || hub.fonte != player_fonte_geracao() || hub.externa != audioext_tocando() ||
      hub.doadora != hubDoadora() || hub.nAudio != video_n_audio()) return 0;
  for (int i = 0; i < hub.nAudio; i++) {
    const VideoFaixa *v = video_audio(i);
    if (!v) return 0;
    HubAudioId agora = hubAudioId(v), antes = hub.faixas[i];
    if (agora.numero != antes.numero || agora.stream != antes.stream || agora.indice != antes.indice || agora.ordinal != antes.ordinal) return 0;
  }
  return 1;
}
static void hubFocarAudio(int i) {
  if (i >= 0 && i < hub.nAudio) hub.opcao = i;
}
static void hubConfirmarAudio(void) {
  int i = hub.opcao, valido = hubAudioValido();
  hub.opcao = -1;
  if (!valido || i == video_audio_atual()) return;
  if (audioext_tocando()) video_escolher_audio(i); else escolherAudioLembrando(i);
}
static int hubMaisAudio(void) {
#if defined(NV_TPK) || defined(NV_WEBOS)
  return extMenu() || tbaVis();
#else
  return nExtras() > 0;
#endif
}

// Ha audio de outra versao para oferecer (a mesma regra da lista, que difere por plataforma).
static int hubTemOutra(void) {
#if defined(NV_TPK) || defined(NV_WEBOS)
  return extAllN > 0 || audioOutraVersao();
#else
  return extEntradaVisivel() || audioOutraVersao();
#endif
}

// --- o lugar de cada item ---------------------------------------------------------
static int hubMontar(HubCel *c, float *alt, float *fio) {
  int n = 0, lin = 0, k = 0, par[5];
  float y = 12.0f;
#define CEL(ID, X, W, H) c[n++] = (HubCel){ ID, lin, { X, y, W, H } }
  if (hub.pag == HB_LEGENDAS) {
    CEL(HI_LEG, 28, 704, 188); lin++; y += 200;
    CEL(HI_ATRASO, 28, 704, 104); lin++; y += 116;
    if (legendasui_sync_texto()[0]) par[k++] = HI_SYNC;
    par[k++] = HI_SEG;
  } else {
    CEL(HI_FAIXA, 28, 704, 188); lin++; y += 200;
    if (velVisivel()) par[k++] = HI_VEL;
    if (noiteVisivel()) par[k++] = HI_NOITE;
    if (atrasoVisivel()) par[k++] = HI_AATRASO;
    if (hubTemOutra()) par[k++] = HI_OUTRA;
    if (volFocavel()) par[k++] = HI_VOL;
  }
  for (int i = 0; i < k; ) {   // dois por fileira; o que sobra ocupa a fileira toda
    // Com os cinco controles, o atraso ocupa a linha do meio. A última
    // fileira mantém Áudio de outra versão e Volume lado a lado.
    if (i + 1 == k || (k == 5 && par[i] == HI_AATRASO)) {
      CEL(par[i], 28, 704, 104); i++;
    } else {
      CEL(par[i], 28, 346, 104); CEL(par[i + 1], 386, 346, 104); i += 2;
    }
    lin++; y += 116;
  }
  *fio = y; y += 12.0f;
  if (hub.pag == HB_LEGENDAS) {
    if (trResumo()) { CEL(HI_TRAD, 28, 704, 64); lin++; y += 64; }
    if (addons_legendas_busca_manual(0)) { CEL(HI_BUSCA, 28, 704, 64); lin++; y += 64; }
    CEL(HI_TODAS, 28, 704, 64); lin++; y += 64;
    CEL(HI_ESTILO, 28, 704, 64); lin++; y += 64;
    CEL(HI_IRAUDIO, 28, 704, 64); lin++; y += 64;
  } else {
    if (hubMaisAudio()) { CEL(HI_TFAIXAS, 28, 704, 64); lin++; y += 64; }
    CEL(HI_IRLEG, 28, 704, 64); lin++; y += 64;
  }
#undef CEL
  *alt = y + 24.0f;
  return n;
}
static int hubHabilitado(int id) { return id != HI_VEL || velFocavel(); }
static int hubAchar(const HubCel *c, int n) {
  for (int i = 0; i < n; i++) if (c[i].id == hub.foco && hubHabilitado(c[i].id)) return i;
  return 0;
}

static void hubIr(int pag) {
  hub.rol = -1.0f;
  hub.pag = pag; hub.volta = 0; hub.regua = 0; hub.opcao = -1; hub.foco = pag == HB_AUDIO ? HI_FAIXA : HI_LEG;
  modo = pag == HB_LEGENDAS; coluna = modo; ctl = -1;
}
static void hubAbrir(int col) {
  hub.atalho = 0;
  hub.opcao = -1; hub.regua = 0; memset(hub.f, 0, sizeof hub.f);
  if (etvLigado() && !player_id_canal()[0]) hubIr(col == 1 ? HB_LEGENDAS : HB_AUDIO); else hub.pag = hub.volta = 0;
}
// Sai para uma das listas de sempre; `hub.volta` lembra o caminho.
static void hubSair(void) { hub.volta = hub.pag; hub.pag = 0; hub.opcao = -1; }
static int hubVoltar(void) {
  int p = hub.volta, f = hub.foco;
  if (!p) return 0;
  hubIr(p); hub.foco = f;
  return 1;
}

static int hubFoiOutra(void) { return hub.volta == HB_AUDIO && hub.foco == HI_OUTRA; }
// O atalho inverso e Voltar percorrem a mesma ligação. Só há uma origem,
// mesmo se a pessoa abrir uma lista de faixas antes de voltar.
static void hubCruzar(int id) {
  int origem = hub.atalho;
  faixas_abrir_em(id == HI_IRLEG);
  if (!hub.pag) return;
  if (origem) hub.foco = origem;
  else hub.atalho = id;
}
int faixas_previa_estilo(void) { return faixas_estilo_topo() && hub.regua != HI_ATRASO; }   // no atraso, quem serve e a fala do filme
static int hubReguaFechou(void) { return hub.regua == HI_ATRASO && ctl < 0 && hubVoltar(); }

// --- regua de valores soltos (velocidade e volume) ---------------------------------
enum { HB_AUDIO_ZERO = VIDEO_AUDIO_ATRASO_MAX_MS / VIDEO_AUDIO_ATRASO_PASSO_MS };
static int hubRegN(void) {
  if (hub.regua == HI_AATRASO) return 2 * HB_AUDIO_ZERO + 1;
  return hub.regua == HI_VEL ? VEL_N : 21;
}
static int hubRegI(void) {
#ifdef NV_ATRASO_MEM
  if (hub.regua == HI_AATRASO) return HB_AUDIO_ZERO + hubAtrasoValor() / VIDEO_AUDIO_ATRASO_PASSO_MS;
#endif
  if (hub.regua == HI_AATRASO) return HB_AUDIO_ZERO + atrasoMs() / VIDEO_AUDIO_ATRASO_PASSO_MS;
  if (hub.regua == HI_VEL) { int v = video_velocidade_atual(); for (int i = 0; i < VEL_N; i++) if (VEL_LISTA[i] == v) return i; return 1; }
  return cacheboost_volume() / 10;
}
static void hubAtrasoTxt(int ms, char *b, size_t n) {
  snprintf(b, n, ms > 0 ? "+%d ms" : "%d ms", ms);
}
#ifdef NV_ATRASO_MEM
static int hubSomNaSaida(void) { return hub.regua == HI_AATRASO && somEscopo && somGrupo; }
// O número da régua é o do escopo escolhido; sem saída conhecida, o de sempre.
static int hubAtrasoValor(void) {
  return somEscopo && somGrupo ? som_atraso(somGrupo) : atrasoTitMs;
}
// Guarda o ponto de partida dos dois escopos, para o Voltar e a troca de saída.
static void hubSomAntes(void) {
  atrasoSincronizar(atrasoTitulo);
  hub.atrasoChaveAntes = atrasoChave;
  hub.atrasoPerfilAntes = perfis_ativo();
  hub.somGrupo = somGrupo;
  hub.somAntes = som_atraso(somGrupo);
  hub.antes = atrasoTitMs;
  hub.somTemp = atrasoTemporario;
}
// A faixa só foi reconhecida com a régua já aberta: o ponto de partida do título
// passa a ser o guardado dela, e o pedido feito sem faixa volta ao de antes.
static void hubSomReconhecer(void) {
  atrasoSincronizar(atrasoTitulo);
  if (hub.regua != HI_AATRASO || hub.atrasoChaveAntes || !atrasoChave ||
      perfis_ativo() != hub.atrasoPerfilAntes) return;
  hub.atrasoChaveAntes = atrasoChave;
  hub.antes = atrasoTitMs;
  atrasoTemporario = hub.somTemp;
  if (!hub.somTocou) somEscopo = atrasoTitMs == 0;   // a regra de abertura
}
static void hubSomDesfazer(void) {
  som_atraso_definir(hub.somGrupo, hub.somAntes);
  atrasoAplicar();
  hubSomReconhecer();
  if (perfis_ativo() != hub.atrasoPerfilAntes) return;
  if (atrasoChave == hub.atrasoChaveAntes && atrasoTitMs != hub.antes) aplicarAtrasoAudio(hub.antes);
  atrasoRepor(hub.atrasoChaveAntes, hub.antes);
  // A faixa caiu com a régua aberta: o pedido sem faixa volta ao de antes.
  if (hub.atrasoChaveAntes) {
    atrasoTemporario = hub.somTemp;
    if (!atrasoChave) atrasoTituloAplicar(atrasoTemporario);
  }
}
// Fechar a régua sem OK, por qualquer caminho, desfaz.
static void hubReguaLargar(void) {
  if (hub.regua != HI_AATRASO) return;
  hubSomDesfazer();
  hub.regua = 0;
}
// Uma vez por quadro: a saída trocou (ou o valor dela mudou fora daqui) e o
// atraso novo entra sem parar o vídeo. O não confirmado na anterior é desfeito.
static void hubSomQuadro(void) {
  int g = somCanal ? SOM_DESCONHECIDA : som_grupo_atual();
  int regua = aberta && hub.regua == HI_AATRASO && g != hub.somGrupo;
  if (hub.regua == HI_AATRASO) hubSomReconhecer();
  if (regua) hubSomDesfazer();
  if (g != somGrupo || som_atraso(g) != somMs) atrasoAplicar();
  if (regua) {
    if (!hub.somGrupo) somEscopo = atrasoTitMs == 0;
    hub.somTocou &= 2;   // o ajuste acabou de ser desfeito
    hubSomAntes();
  }
}
static void hubSomClique(int escopo, int b) {
  (void)b;
  if (aberta && hub.pag && hub.regua == HI_AATRASO) { somEscopo = escopo; hub.somTocou |= 2; }
}
#endif
static void hubRegTxt(int i, char *b, size_t n) {
  if (hub.regua == HI_AATRASO) { hubAtrasoTxt((i - HB_AUDIO_ZERO) * VIDEO_AUDIO_ATRASO_PASSO_MS, b, n); return; }
  if (hub.regua == HI_VEL) { vel_rotulo(b, n, VEL_LISTA[i]); plrui_decimal(b); } else snprintf(b, n, "%d%%", i * 10);
}
static void hubRegVoltar(void) {
  if (hub.regua == HI_AATRASO) {
#ifdef NV_ATRASO_MEM
    hubSomDesfazer();
#else
    if (atrasoVisivel() && atrasoMs() != hub.antes) aplicarAtrasoAudio(hub.antes);
#endif
    return;
  }
  int g = 0;
  while (hubRegI() != hub.antes && g++ < 30) { if (hub.regua == HI_VEL) passoVelocidade(hub.antes > hubRegI() ? 1 : -1); else passoVolume(hub.antes > hubRegI() ? 1 : -1); }
}
static void hubRegPasso(int d) {
  if (hub.regua == HI_AATRASO) {
    passoAtrasoAudio(d);
#ifdef NV_ATRASO_MEM
    hub.somTocou |= 1;   // depois do passo, que ainda pode reconhecer a faixa
#endif
  }
  else if (hub.regua == HI_VEL) passoVelocidade(d);
  else if (hub.regua == HI_VOL) passoVolume(d);
}
static void hubRegClique(int d, int id) {
  if (!aberta || !hub.pag || hub.regua != id) return;
  if (d) hubRegPasso(d);
  else hub.regua = 0;
}
static void hubRegua(GfxRect c, float a, float dt) {
  float cx = c.x + c.w - HB_W * .5f, y = c.y + 150.0f, px = hub.regua == HI_VEL ? 104.0f : 34.0f, ar, ag, ab; char b[32];
  int n = hubRegN(), at = hubRegI(), pad = hub.regua == HI_VEL ? 1 : 10;
  if (hub.regua == HI_AATRASO) pad = HB_AUDIO_ZERO;
  for (int i = 0; hub.regua == HI_VEL && i < VEL_N; i++) if (VEL_LISTA[i] == VEL_NORMAL) pad = i;
  hub.reg = ajustes_animacoes_reduzidas() ? (float)at : anim_mola(hub.reg, (float)at, dt, NV_MOLA_FOCO);
  ajustes_acento_marca(&ar, &ag, &ab);
#ifdef NV_ATRASO_MEM
  if (hub.regua == HI_AATRASO) hubAtrasoTxt(hubAtrasoValor(), b, sizeof b);
#else
  if (hub.regua == HI_AATRASO) hubAtrasoTxt(atrasoMs(), b, sizeof b);
#endif
  else hubRegTxt(at, b, sizeof b);
  ftv_texto(TXT_ILHA_TITULO, b, cx, c.y + 46, hub.regua == HI_AATRASO ? 260 : 420, 2, 0, 1, a);
  { char p[24], t[96]; hubRegTxt(pad, p, sizeof p); snprintf(t, sizeof t, "%s  %s", i18n("Padrão"), p);
#ifdef NV_ATRASO_MEM
    if (hub.regua == HI_AATRASO && somGrupo) {
      static const char *const NOME[SOM_N] = { "", "TV", "Fone", "Soundbar" };
      snprintf(t, sizeof t, "%s \xc2\xb7 %s %s", i18n(NOME[somGrupo]), i18n("Padrão"), p);
    }
#endif
    ftv_texto(TXT_G22M, t, cx, c.y + 90, 420, 2, 0, .66f, a); }
  ftv_icone("pl_chevron-left", cx - 176, c.y + 46, 32, 0, at > 0 ? .92f : .22f, a);
  ftv_icone("pl_chevron-right", cx + 144, c.y + 46, 32, 0, at < n - 1 ? .92f : .22f, a);
  if (a > .99f && ponteiro_ativo()) {
    for (int d = -1; d <= 1; d++)
      ponteiro_alvo(cx + 160 * d - 60, c.y + 8, 120, 76, NULL, hubRegClique, d, hub.regua);
  }
  // So os tracos no alcance do degradê. A regua de audio tem 201 posicoes.
  int inicio = (int)fmaxf(0.0f, hub.reg - 340.0f / px);
  for (int i = inicio; i < n && (float)i <= hub.reg + 340.0f / px; i++) {
    float d = ((float)i - hub.reg) * px, q = 1.0f - anim_clamp((fabsf(d) - 210.0f) / 130.0f, 0, 1); int maior = hub.regua == HI_VEL || i % 5 == 0;
    if (q < .01f) continue;
    gfx_cor((GfxRect){ cx + d - 1.5f, y - (maior ? 18 : 9), maior ? 3 : 2, maior ? 36 : 18 }, .04f, 1, 1, 1, a * q * (maior ? .84f : .38f));
    if (i == pad) gfx_cor((GfxRect){ cx + d - 3, y + 24, 6, 6 }, .5f, 1, 1, 1, a * q * .74f);
    if (maior) { hubRegTxt(i, b, sizeof b); ftv_texto(TXT_G20M, b, cx + d, y + 46, hub.regua == HI_AATRASO ? 120 : 90, 2, 0, .66f, a * q); }
  }
  gfx_cor((GfxRect){ cx - 2.5f, y - 28, 5, 56 }, .045f, ar, ag, ab, a);
  float ajuda = c.y + 250;
#ifdef NV_ATRASO_MEM
  // As duas pílulas: a preenchida diz onde o ajuste grava.
  if (hub.regua == HI_AATRASO && somGrupo) {
    static const char *const TODA[SOM_N] = { "", "Toda a TV", "Todo o fone", "Toda a soundbar" };
    for (int e = 1; e >= 0; e--) {
      GfxRect p = { e ? cx - 222.0f : cx, c.y + 226, 222, 44 };
      int sel = somEscopo == e;
      if (sel) gfx_cor(p, .5f, 1, 1, 1, .17f * a);
      ftv_texto(sel ? TXT_G20B : TXT_G20M, i18n(e ? TODA[somGrupo] : "Só este vídeo"), p.x + p.w * .5f, p.y + 22, p.w - 24, 2, 0, sel ? 1.0f : .66f, a);
      if (a > .99f && ponteiro_ativo()) ponteiro_alvo(p.x, p.y, p.w, p.h, NULL, hubSomClique, e, 0);
    }
    ajuda = c.y + 310;
  }
#endif
  etvAjuda(cx, ajuda, a);
}

// --- teclas -------------------------------------------------------------------------
static void hubAbrirOpcoes(int passo) {
  if (hub.pag == HB_LEGENDAS) {
    if (passo && !legendasui_idiomas_tv(NULL)) return;
    hubSair(); legendasui_abrir_idiomas(passo);
  } else {
    int n = video_n_audio(), i = video_audio_atual();
    if (n <= 0 || n > NV_FAIXA_MAX || (passo && n < 2)) return;
    if (i < 0 || i >= n) i = 0;
    hub.fonte = player_fonte_geracao(); hub.externa = audioext_tocando(); hub.doadora = hubDoadora();
    for (int j = 0; j < n; j++) {
      const VideoFaixa *v = video_audio(j);
      if (!v) return;
      hub.faixas[j] = hubAudioId(v);
    }
    hub.nAudio = n;
    hub.chaveAudio = hub.chaveAudio == INT_MAX ? 1 : hub.chaveAudio + 1;
    hub.lista.t = 0; hub.lista.rol = 0;
    hubFocarAudio((i + passo + n) % n);
  }
}
static void hubAgir(int id) {
  switch (id) {
    case HI_LEG: case HI_FAIXA: hubAbrirOpcoes(0); break;
    case HI_ATRASO:   // a mesma regua do Estilo, com a legenda no video
      hub.volta = HB_LEGENDAS; hub.pag = 0; hub.regua = HI_ATRASO; coluna = FX_COL_ESTILO; estAbrir(7); ctlAnim = 1.0f; break;
    case HI_SYNC: legendasui_sync_agir(); break;
    case HI_SEG: hubSair(); legendasui_abrir_segunda(); break;
    case HI_TRAD:
      // Sem faixa-base ainda (#1538): a folha de traducao so teria a pagina
      // "escolha em ingles" — ir direto a lista onde as bases se escolhem.
      if (legendasui_base_traducao_oferecida() && ialegtrad_disponibilidade() == IALEGTRAD_SEM_FAIXA) {
        hubSair();
        legendasui_abrir_todas_base();
      } else trAbrir();
      break;
    case HI_BUSCA: hubSair(); legendasui_abrir_busca(); break;
    case HI_TODAS: hubSair(); legendasui_abrir_todas(); break;
    case HI_ESTILO: hubSair(); trBasePendenteCancelar(); coluna = FX_COL_ESTILO; ctl = ctlVis = -1; ctlAnim = 0.0f; break;
    case HI_IRAUDIO: case HI_IRLEG: hubCruzar(id); break;
    case HI_AATRASO:
      if (!atrasoVisivel()) break;
#ifdef NV_ATRASO_MEM
      hubSomAntes();
      somEscopo = atrasoTitMs == 0;   // título com atraso próprio abre nele
      hub.somTocou = 0;
      hub.regua = id; hub.reg = (float)hubRegI(); break;
#else
      hub.regua = id; hub.antes = atrasoMs(); hub.reg = (float)hubRegI(); break;
#endif
    case HI_VEL: if (!velFocavel()) break;   // fall through
    case HI_VOL: hub.regua = id; hub.antes = hubRegI(); hub.reg = (float)hub.antes; break;
    case HI_NOITE: { int max = modonoite_capacidade() == MN_CAP_PROCESSA ? 2 : 1; if (ajustes_modo_noite() >= max) passoNoite(-2); else passoNoite(1); break; }
    case HI_OUTRA: hubSair();
#if defined(NV_TPK) || defined(NV_WEBOS)
      exAbrir(-1);
#else
      exAbrir();
#endif
      break;
    case HI_TFAIXAS: hubSair(); volFoco = velFoco = noiteFoco = atrasoFoco = legAtalhoFoco = 0; break;
    default: break;
  }
}
static void hubTecla(const SDL_Event *e) {
  HubCel c[HB_MAX]; float h, y; int n, i, alvo = -1;
  SDL_Keycode k = e->key.keysym.sym;
  int voltar = k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE, ok = k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE;
  if (e->type != SDL_KEYDOWN) return;
  if (e->key.repeat && (ok || voltar)) return;
  if (hub.opcao >= 0) {
    if (voltar || !hubAudioValido()) hub.opcao = -1;
    else if (ok) hubConfirmarAudio();
    else if (k == SDLK_UP || k == SDLK_DOWN) hubFocarAudio(hub.opcao + (k == SDLK_DOWN ? 1 : -1));
    else if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      n = video_n_audio();
      if (n > 0) hubFocarAudio((hub.opcao + (k == SDLK_RIGHT ? 1 : -1) + n) % n);
    }
    return;
  }
  if (hub.regua) {
    if (voltar || (!ok && hub.regua == HI_AATRASO && !atrasoVisivel())) { hubRegVoltar(); hub.regua = 0; }
    else if (ok) hub.regua = 0;
    else if (k == SDLK_LEFT || k == SDLK_RIGHT) hubRegPasso(k == SDLK_RIGHT ? 1 : -1);
#ifdef NV_ATRASO_MEM
    else if ((k == SDLK_UP || k == SDLK_DOWN) && hub.regua == HI_AATRASO && somGrupo) { somEscopo = !somEscopo; hub.somTocou |= 2; }
#endif
    return;
  }
  if (voltar) {
    if (hub.atalho) hubCruzar(hub.atalho == HI_IRLEG ? HI_IRAUDIO : HI_IRLEG);
    else aberta = 0;
    return;
  }
  n = hubMontar(c, &h, &y); i = hubAchar(c, n); hub.foco = c[i].id;
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    if (hubGrande(c[i].id)) hubAbrirOpcoes(d);
#ifdef NV_TPK
    else if (c[i].id == HI_AATRASO && c[i].r.w > 600.0f) { hubAgir(HI_AATRASO); hubRegPasso(d); }
#endif
    else if (i + d >= 0 && i + d < n && c[i + d].lin == c[i].lin && hubHabilitado(c[i + d].id)) hub.foco = c[i + d].id;
  } else if (k == SDLK_UP || k == SDLK_DOWN) {
    int passo = k == SDLK_DOWN ? 1 : -1;
    float melhor = 1e9f, cx = c[i].r.w > 600.0f ? 0.0f : c[i].r.x + c[i].r.w * .5f;
    for (int lin = c[i].lin + passo; alvo < 0 && lin >= 0 && lin <= c[n - 1].lin; lin += passo) {
      for (int j = 0; j < n; j++) if (c[j].lin == lin && hubHabilitado(c[j].id)) {
        float d = c[j].r.w > 600.0f ? 0.0f : fabsf(c[j].r.x + c[j].r.w * .5f - cx);
        if (d < melhor) { melhor = d; alvo = j; }
      }
    }
    if (alvo >= 0) hub.foco = c[alvo].id;
  } else if (ok) hubAgir(c[i].id);
}
static int hubRaiz(void) { return aberta && !trPagina && hub.pag && !hub.regua && hub.opcao < 0; }
static void hubFocarPt(int id, int b) { (void)b; if (hubRaiz() && hubHabilitado(id)) hub.foco = id; }
static void hubAtivarPt(int id, int b) { (void)b; if (hubRaiz() && hubHabilitado(id)) { hub.foco = id; hubAgir(id); } }
static void hubAudioPt(int i, int chave) {
  if (aberta && hub.pag == HB_AUDIO && chave == hub.chaveAudio && hubAudioValido()) hubFocarAudio(i);
}
static void hubAudioOkPt(int i, int chave) {
  if (!aberta || hub.pag != HB_AUDIO || chave != hub.chaveAudio || !hubAudioValido()) return;
  hubFocarAudio(i);
  if (i == hub.opcao) hubConfirmarAudio();
}

// --- desenhos -----------------------------------------------------------------------
// A sala: uma caixa por canal que a faixa tem.
static void hubSala(GfxRect p, int canais, float a) {
  static const struct { float x, y; int min; } S[] = { { 38, 32, 2 }, { 246, 32, 2 }, { 142, 30, 3 }, { 24, 88, 5 }, { 260, 88, 5 }, { 78, 136, 6 }, { 206, 136, 7 } };
  gfx_cor(p, 16.0f / p.h, GFX_TOK_RGB(NV_C_GLASS_SOLID), a);
  gfx_cor((GfxRect){ p.x + 92, p.y + 12, 100, 5 }, .5f, 1, 1, 1, .80f * a);
  gfx_cor((GfxRect){ p.x + 102, p.y + 82, 80, 34 }, .35f, 1, 1, 1, .34f * a);
  for (int i = 0; i < 7; i++) {
    int on = canais <= 0 ? i < 2 : canais >= S[i].min || (canais == 1 && i == 2); float d = on ? 18.0f : 10.0f;
    if (canais == 1 && i != 2) on = 0;
    if (on) gfx_cor((GfxRect){ p.x + S[i].x - 19, p.y + S[i].y - 19, 38, 38 }, .5f, 1, 1, 1, .12f * a);
    gfx_cor((GfxRect){ p.x + S[i].x - d * .5f, p.y + S[i].y - d * .5f, d, d }, .5f, 1, 1, 1, (on ? 1.0f : .20f) * a);
  }
}
static void hubIlustra(int id, float xr, float cy, float f, float a) {
  float t = ftv_tinta(f) / 255.0f;
  if (id == HI_ATRASO) { etvIlustra(7, xr, cy, f, a); return; }
  if (id == HI_SYNC) for (int i = 0; i < 3; i++) {
    for (int k = 0; k < 4; k++) { static const float H[] = { 12, 24, 18, 10 }; etvBarra(xr - 100 + 36 * i + 7 * k, cy - 14 - H[k] * .5f, 3, H[k], t, a); }
    etvBarra(xr - 101 + 36 * i, cy + 12, 25, 10, t, a);
  } else if (id == HI_SEG) {
    int on = legenda2_estado() == LEG2_ATIVA; GfxRect q = { xr - 100, cy - 28, 100, 56 };
    gfx_cor(q, 12.0f / q.h, GFX_TOK_RGB(NV_C_FLOW00_PHOTO_FIXTURE_LIGHT), a);
    etvBarra(q.x + 25, q.y + 12, 50, 5, 1, a * (on ? 1.0f : .28f)); etvBarra(q.x + 20, q.y + 41, 60, 5, 1, a);
  } else if (id == HI_VEL) {
    int at = 0; for (int i = 0; i < VEL_N; i++) if (VEL_LISTA[i] == video_velocidade_atual()) at = i;
    for (int i = 0; i < VEL_N; i++) { float h = 14.0f + 6.0f * i; etvBarra(xr - 88 + 16 * i, cy + 22 - h, 8, h, t, a * (i <= at ? 1.0f : .26f)); }
  } else if (id == HI_VOL) {
    int v = cacheboost_volume() / 20;
    for (int i = 0; i < 10; i++) { float h = 10.0f + 3.6f * i; etvBarra(xr - 104 + 11 * i, cy + 22 - h, 6, h, t, a * (i < v ? 1.0f : .26f)); }
  } else if (id == HI_NOITE) {   // picos altos parados; com o modo ligado, todos na mesma altura
    static const float H[] = { 12, 40, 18, 52, 14, 34, 20, 46, 12 }; float n = (float)ajustes_modo_noite(); n = n > 1.0f ? .85f : n > 0.0f ? .6f : 0.0f;
    for (int i = 0; i < 9; i++) { float h = H[i] + (22.0f - H[i]) * n; etvBarra(xr - 98 + 12 * i, cy - h * .5f, 5, h, t, a); }
  } else if (id == HI_OUTRA) {
    GfxRect q = { xr - 62, cy - 26, 62, 38 }; int on = audioOutraVersao();
    gfx_cor(q, 9.0f / q.h, GFX_TOK_RGB(NV_C_FLOW00_PHOTO_FIXTURE_LIGHT), a);
    for (int i = 0; i < 5; i++) { static const float H[] = { 10, 22, 30, 18, 10 }; etvBarra(xr - 108 + 8 * i, cy + 8 - H[i] * .5f, 4, H[i], t, a * (on ? 1.0f : .45f)); }
    etvBarra(xr - 48, cy + 18, 34, 5, t, a * (on ? 1.0f : .26f));
  } else if (id == HI_AATRASO) {
    float d = anim_clamp((float)atrasoMs() / 500.0f, -1, 1) * 22.0f;
    for (int i = 0; i < 3; i++) gfx_cor((GfxRect){ xr - 96 + 30 * i, cy - 26, 26, 22 }, .2f, GFX_TOK_RGB(NV_C_FLOW00_PHOTO_FIXTURE_LIGHT), a);
    for (int i = 0; i < 9; i++) { static const float H[] = { 8, 18, 12, 22, 14, 20, 10, 16, 8 }; etvBarra(xr - 92 + d + 9 * i, cy + 16 - H[i] * .5f, 4, H[i], t, a); }
  }
}
static void hubTextos(int id, char *rot, char *val, char *sub, size_t n) {
  sub[0] = 0; rot[0] = val[0] = 0;
  switch (id) {
    case HI_ATRASO: snprintf(rot, n, "%s", i18n("Atraso")); valorEstilo(7, val, n); break;
    case HI_SYNC: snprintf(rot, n, "%s", i18n("Sincronia automática")); snprintf(val, n, "%s", legendasui_sync_texto()); break;
    case HI_SEG: snprintf(rot, n, "%s", i18n("Segunda legenda")); snprintf(val, n, "%s", legendasui_segunda_texto()); break;
    case HI_VEL: snprintf(rot, n, "%s", i18n("Velocidade")); vel_rotulo(val, n, video_velocidade_atual()); plrui_decimal(val); snprintf(sub, n, "%s", i18n("Só neste vídeo")); break;
    case HI_NOITE: { int proc = modonoite_capacidade() == MN_CAP_PROCESSA, v = ajustes_modo_noite();
      snprintf(rot, n, "%s", i18n("Modo noite")); snprintf(val, n, "%s", i18n(!v ? "Desligado" : proc ? (v > 1 ? "Forte" : "Leve") : "Ligado")); break; }
    case HI_VOL: snprintf(rot, n, "%s", i18n("Volume")); snprintf(val, n, "%d%%", cacheboost_volume()); snprintf(sub, n, "%s", i18n("Só neste vídeo")); break;
    case HI_OUTRA: snprintf(rot, n, "%s", i18n("Áudio de outra versão")); snprintf(val, n, "%s", i18n(audioOutraVersao() ? "Ligado" : "Desligado")); break;
    case HI_AATRASO: snprintf(rot, n, "%s", i18n("Atraso")); hubAtrasoTxt(atrasoMs(), val, n); break;
    default: break;
  }
}
static int hubFaixaTexto(int pag, int k, char *nome, size_t nn, char *meta, size_t nm, int *marca, int *canais) {
  nome[0] = meta[0] = 0; *marca = -1; *canais = 0;
  if (pag == HB_LEGENDAS) {
    const LegUiCand *c;
    int n = legendasui_idiomas_tv(&c);
    if (!c) snprintf(nome, nn, "%s", i18n(legExternaId[0] ? "Ligada" : "Desligada"));
    else {
      const char *tp = c->embutida ? legendasui_tipo_rotulo(c) : c->origem;
      snprintf(nome, nn, "%s", c->idioma[0] && strcasecmp(c->idioma, "und") ? i18n(ling_nome(c->idioma)) : c->rotulo[0] ? c->rotulo : i18n("Legenda"));
      snprintf(meta, nm, "%s%s%s", i18n(c->embutida ? "Embutida" : "Principal"), tp && tp[0] ? " \xc2\xb7 " : "", tp ? tp : "");
    }
    return n;
  }
  { int n = video_n_audio(); const VideoFaixa *f = k >= 0 && k < n ? video_audio(k) : NULL; const char *cod, *ch;
    if (!f) { snprintf(nome, nn, "%s", i18n(n ? "Carregando…" : "Sem faixas")); return n; }
    cod = audioinfo_codec(f->codec); ch = audioinfo_canais(f->canais); *canais = f->canais;
    snprintf(nome, nn, "%s", f->idioma[0] && strcasecmp(f->idioma, "und") ? i18n(ling_nome(f->idioma)) : f->rotulo[0] ? f->rotulo : i18n("Áudio"));
    *marca = (k == video_audio_atual() && video_tem_atmos()) || strstr(f->rotulo, "Atmos") ? FMT_ATMOS : marca_som(cod);
    snprintf(meta, nm, "%s%s%s", *marca >= 0 ? "" : cod[0] ? cod : f->codec, *marca < 0 && ch[0] ? " " : "", ch);
    return n;
  }
}
static void hubCartaoGrande(int id, GfxRect r, float f, float a) {
  char nome[160], meta[160], quant[96]; int marca, canais; float x = r.x + 322;
  GfxRect p = { r.x + 14, r.y + 14, 284, 160 };
  int n = hubFaixaTexto(hub.pag, video_audio_atual(), nome, sizeof nome, meta, sizeof meta, &marca, &canais);
  ftv_cartao(r, 24, f, 5, a);
  if (id == HI_FAIXA) {
    if (n) hubSala(p, canais, a);
    else ftv_icone("pl_audio-lines", p.x + 114, p.y + 80, 56, f, .58f, a);
  }
  else {
    const CatItem *ct = cat_item(player_indice()); GLuint t = ct && ct->backdrop[0] ? tex_obter_larg_qualquer(ct->backdrop, 480) : 0;
    gfx_cor(p, 16.0f / p.h, GFX_TOK_RGB(NV_C_SOLID_INFO), a);
    if (t) { gfx_tex_aspect_atual = tex_aspecto(ct->backdrop); gfx_rect(p, t, GFX_ARTE_M6, 0, 0, 0, 16.0f / p.h, 1, 1, 1, a); gfx_tex_aspect_atual = 0; }
    if (legExternaId[0] || legendaAtiva() >= 0) { unsigned c = video_leg_cor_rgb(player_leg_estilo()->cor); TxtLinha s, l;
      const char *fala = i18n("Assim a legenda vai aparecer");
      s = txt_linha_corta(TXT_G16B, fala, 0, 0, 0, 255, 278); l = txt_linha_corta(TXT_G16B, fala, (int)(c >> 16) & 255, (int)(c >> 8) & 255, (int)c & 255, 255, 278);
      for (int k = 0; k < 4; k++) txt_desenhar_alpha(s, p.x + 142 - (float)s.w * .5f + (k & 1 ? 1.5f : -1.5f), p.y + 124 + (k & 2 ? 1.5f : -1.5f), a * .8f);
      txt_desenhar_alpha(l, p.x + 142 - (float)l.w * .5f, p.y + 124, a); }
  }
  ftv_texto(TXT_G22M, i18n(id == HI_LEG ? "Legendas" : "Áudio"), x, r.y + 35, 280, 0, f, .66f, a);
  ftv_texto(TXT_ILHA_TITULO, nome, x, r.y + 76, 354, 0, f, 1, a);
  if (marca >= 0) { float w = marca_linha_tinta((FormatoMarca)marca, x, r.y + 116, 19, ftv_tinta(f) / 255.0f, a * .86f); ftv_texto(TXT_G22M, meta, x + w + 10, r.y + 116, 100, 0, f, .70f, a); }
  else ftv_texto(TXT_G22M, meta, x, r.y + 116, 360, 0, f, .66f, a);
  if (id == HI_LEG && n) snprintf(quant, sizeof quant, "%d  %s", n, i18n(n == 1 ? "Idioma" : "Idiomas"));
  else if (id == HI_LEG) snprintf(quant, sizeof quant, "%s", i18n("Nenhuma legenda encontrada"));
  else if (n) snprintf(quant, sizeof quant, i18n(n == 1 ? "%d faixa" : "%d faixas"), n);
  else snprintf(quant, sizeof quant, "%s", i18n("Nenhuma faixa disponível nesta fonte."));
  ftv_texto(TXT_G20M, quant, x, r.y + 154, n ? 300 : 364, 0, f, .74f, a);
  if (n || id == HI_LEG) ftv_icone("pl_chevron-down", r.x + r.w - 52, r.y + 154, 28, f, .86f, a);
}
static float hubAudioJanela(void) { return fminf(ftv_viva_altura(&hub.lista, video_n_audio()), 812); }
static void hubAudioLista(GfxRect c, float a) {
  int n = video_n_audio(), atual = video_audio_atual(), pt = aberta && a > .99f && ponteiro_ativo();
  float x = c.x + c.w - HB_W + 28, y = c.y + 12, janela = hubAudioJanela(), total = ftv_viva_altura(&hub.lista, n);
  GfxRecorteAnt rec = gfx_recorte_dentro(c.x, y - 6, c.w, janela + 12);
  ftv_viva_passo(&hub.lista, HB_AUDIO, n, hub.opcao, janela);
  if (aberta) ponteiro_alvo(c.x, c.y, c.w, c.h, NULL, NULL, 0, 0);
  for (int i = 0; i < n && i < FTV_LV_MAX; i++) {
    float h, ry = y + ftv_viva_y(&hub.lista, i, &h), f = hub.lista.f[i], curta, completa, dir = x + 682;
    GfxRect r = { x, ry, 704, h };
    char nome[160], meta[160], pos[80]; int marca, canais;
    const VideoFaixa *v;
    if (ry + h < y - 6 || ry > y + janela + 6) continue;
    v = video_audio(i);
    if (!v) continue;
    if (pt) ponteiro_alvo_faixa(x, ry, r.w, h, y, y + janela, hubAudioPt, hubAudioOkPt, i, hub.chaveAudio);
    hubFaixaTexto(HB_AUDIO, i, nome, sizeof nome, meta, sizeof meta, &marca, &canais);
    desambiguarAudioNome(i, nome, sizeof nome);
    ftv_viva_textos(f, &curta, &completa);
    ftv_item_ini(r, f); ftv_viva_luz(r, f, a);
    if (i == atual) { ftv_icone("pl_check", dir - 24, ry + 30, 24, f, 1, a); dir -= 36; }
    if (curta > .01f) {
      char resumo[200];
      snprintf(resumo, sizeof resumo, "%s%s%s", marca == FMT_ATMOS ? "Atmos" : marca >= 0 ? audioinfo_codec(v->codec) : "", marca >= 0 && meta[0] ? " " : "", meta);
      float w = ftv_texto(TXT_G22M, resumo, dir, ry + 30, 240, 1, f, .66f, a * curta);
      ftv_texto(TXT_V2_LN, nome, x + 22, ry + 30, dir - x - 38 - w, 0, f, 1, a * curta);
    }
    if (completa > .01f) {
      float k = a * completa, linha = ry + 8 * (1 - completa), tx = x + 22;
      if (i == atual) dir -= ftv_texto(TXT_G20M, i18n("Em uso"), dir, ry + 30, 120, 1, f, .86f, k) + 14;
      ftv_texto(TXT_G28B, nome, tx, ry + 30, dir - tx, 0, f, 1, k);
      if (marca >= 0) tx += marca_linha_tinta((FormatoMarca)marca, tx, linha + 70, 19, ftv_tinta(f) / 255.0f, .86f * k) + 10;
      ftv_texto(TXT_G22M, meta, tx, linha + 70, x + 682 - tx, 0, f, .74f, k);
      k *= anim_clamp((h - 128) / 20, 0, 1);
      snprintf(pos, sizeof pos, i18n("Faixa %d de %d"), i + 1, n);
      dir = x + 682 - ftv_texto(TXT_G20M, pos, x + 682, linha + 112, 240, 1, f, .66f, k);
      if (strcmp(nome, v->rotulo)) ftv_texto(TXT_G20M, v->rotulo, x + 22, linha + 112, dir - x - 38, 0, f, .66f, k);
    }
    ftv_item_fim();
  }
  gfx_recorte_voltar(rec);
  if (total > janela) {
    float th = fmaxf(40, janela * janela / total);
    gfx_cor((GfxRect){ x + 714, y, 4, janela }, 2 / janela, 1, 1, 1, .08f * a);
    gfx_cor((GfxRect){ x + 714, y + (janela - th) * anim_clamp(hub.lista.rol / (total - janela), 0, 1), 4, th }, 2 / th, 1, 1, 1, .38f * a);
  }
}
// O cabecalho permanece fixo. Em escala ampliada a lista acompanha o
// foco e expoe a proxima linha sem registrar cliques fora da folha.
static float hubJanela(float altura) {
  return fminf(altura, NV_TELA_H - 2.0f * MODAL21_FOLHA_TOPO - 64.0f);
}
static float hubRolar(GfxRect foco, float h, float jan, float dt) {
  float max = h - jan;
  if (max <= 0) return hub.rol = 0;
  float margem = fminf(96.0f, fmaxf(0, (jan - foco.h) * .5f));
  float alvo = anim_clamp(hub.rol, foco.y + foco.h + margem - jan, foco.y - margem);
  alvo = anim_clamp(alvo, 0, max);
  if (hub.rol < 0 || ajustes_animacoes_reduzidas()) return hub.rol = alvo;
  hub.rol = anim_clamp(anim_mola(hub.rol, alvo, dt, 18.0f), 0, max);
  return hub.rol;
}
static void hubCorpo(GfxRect c, float a) {
  HubCel cel[HB_MAX]; float h, yF, X = c.x + c.w - HB_W, dt; int n, sel;
  Uint32 t = SDL_GetTicks();
  dt = hub.t && t - hub.t < 200 ? (float)(t - hub.t) / 1000.0f : .016f; hub.t = t; if (dt > .05f) dt = .05f;
  if (hub.regua) { hubRegua(c, a, dt); return; }
  if (hub.opcao >= 0 && hubAudioValido()) { hubAudioLista(c, a); return; }
  n = hubMontar(cel, &h, &yF);
  sel = hubAchar(cel, n); hub.foco = cel[sel].id;
  float jan = hubJanela(h), rol = hubRolar(cel[sel].r, h, jan, dt);
  GfxRecorteAnt rec = gfx_recorte_dentro(c.x, c.y, c.w, jan);
  gfx_cor((GfxRect){ X + 36, c.y + yF - rol, 688, 1 }, 0, 1, 1, 1, .08f * a);
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < n; i++) {
    int id = cel[i].id; float f, cy, ac = a; GfxRect r = { X + cel[i].r.x, c.y + cel[i].r.y - rol, cel[i].r.w, cel[i].r.h };
    char rot[160], val[160], sub[160];
    if ((i == sel) != pass) continue;
    ftv_foco(&hub.f[id], i == sel, dt); f = hub.f[id].x; cy = r.y + r.h * .5f;
    if (id == HI_VEL && !velFocavel()) ac *= .45f;
    float y0 = fmaxf(r.y, c.y), y1 = fminf(r.y + r.h, c.y + jan);
    if (y1 <= y0) continue;
    if (a > .99f && ponteiro_ativo() && hubHabilitado(id)) ponteiro_alvo(r.x, y0, r.w, y1 - y0, hubFocarPt, hubAtivarPt, id, 0);
    ftv_item_ini(r, f);
    if (hubGrande(id)) hubCartaoGrande(id, r, f, ac);
    else if (!hubLinha(id)) {
      // Nos dois cartoes lado a lado, a ilustracao de 100px cortava
      // "Segunda legenda" e o estado da sincronizacao, mesmo a 100%.
      int compacto = r.w < 400 && (id == HI_SYNC || id == HI_SEG);
      float larg = r.w - (compacto ? 86.0f : 160.0f);
      hubTextos(id, rot, val, sub, sizeof rot);
      ftv_cartao(r, 24, f, 5, ac);
      ftv_texto(compacto ? TXT_G20M : TXT_G22M, rot, r.x + 22, r.y + (sub[0] ? 25 : 34), larg, 0, f, .66f, ac);
      ftv_texto(TXT_V2_LN_B, val, r.x + 22, r.y + (sub[0] ? 53 : 66), larg, 0, f, 1, ac);
      if (sub[0]) ftv_texto(TXT_G18M, sub, r.x + 22, r.y + 82, larg, 0, f, .66f, ac);
      if (compacto) ftv_icone(id == HI_SYNC ? "aj_refresh-cw" : "pl_layers-2", r.x + r.w - 52, cy, 28, f, .85f, ac);
      else hubIlustra(id, r.x + r.w - 24, cy, f, ac);
    } else {
      const char *ic = id == HI_TRAD ? "aj_sparkles" : id == HI_BUSCA ? "aj_search" : id == HI_TODAS || id == HI_TFAIXAS ? "aj_list" : id == HI_ESTILO ? "aj_type" : id == HI_IRAUDIO ? "pl_audio-lines" : "aj_captions";
      const char *nm = id == HI_TRAD ? "Traduzir para português" : id == HI_BUSCA ? "Buscar" : id == HI_TODAS ? "Todas as legendas" : id == HI_ESTILO ? "Estilo das legendas" : id == HI_IRAUDIO ? "Áudio" : id == HI_IRLEG ? "Legendas" : "Faixas de áudio";
      int m, ch;
      val[0] = 0;
      if (id == HI_TRAD) { const char *s = trResumo(); if (s) snprintf(val, sizeof val, "%s", s); }
      else if (id == HI_BUSCA) { if (addons_legendas_busca_manual(0) == 2) snprintf(val, sizeof val, "%s", i18n("Procurando…")); }
      else if (id == HI_TODAS) snprintf(val, sizeof val, "%d", legendasui_total_todas());
      else if (id == HI_TFAIXAS) snprintf(val, sizeof val, "%d", video_n_audio());
      else if (id == HI_ESTILO) { char fo[80]; valorEstilo(EST_FONTE, fo, sizeof fo); snprintf(val, sizeof val, "%d%% \xc2\xb7 %s", player_leg_estilo()->tamanho, i18n(fo)); }
      else hubFaixaTexto(id == HI_IRAUDIO ? HB_AUDIO : HB_LEGENDAS, video_audio_atual(), val, sizeof val, sub, sizeof sub, &m, &ch);
      ftv_linha(r, 24, f, ac);
      ftv_icone(ic, r.x + 22, cy, 28, f, 1, ac);
      ftv_texto(TXT_V2_LN, i18n(nm), r.x + 72, cy, 360, 0, f, 1, ac);
      if (id != HI_BUSCA) ftv_icone("pl_chevron-right", r.x + r.w - 46, cy, 24, f, .66f, ac);
      ftv_texto(TXT_G20M, val, r.x + r.w - (id == HI_BUSCA ? 22 : 60), cy, id == HI_TRAD ? 200 : 300, 1, f, .66f, ac);
    }
    ftv_item_fim();
  }
  if (h > jan) {
    float pista = jan - 24.0f, marca = fmaxf(40, pista * jan / h);
    float y = c.y + 12.0f;
    gfx_cor((GfxRect){ X + 742, y, 4, pista }, 2 / pista, 1, 1, 1, .08f * a);
    gfx_cor((GfxRect){ X + 742, y + (pista - marca) * rol / (h - jan), 4, marca }, 2 / marca, 1, 1, 1, .38f * a);
  }
  gfx_recorte_voltar(rec);
}
static float hubAltura(void) {
  HubCel c[HB_MAX]; float h, y;
#ifdef NV_ATRASO_MEM
  if (hub.regua == HI_AATRASO && !atrasoVisivel()) hubReguaLargar();
#else
  if (hub.regua == HI_AATRASO && !atrasoVisivel()) hub.regua = 0;
#endif
#ifdef NV_ATRASO_MEM
  if (hub.regua == HI_AATRASO && somGrupo) return 346.0f;   // + as pílulas
#endif
  if (hub.regua) return 284.0f;
  if (hub.opcao >= 0) {
    if (hubAudioValido()) return hubAudioJanela() + 36;
    hub.opcao = -1;
  }
  hubMontar(c, &h, &y); return hubJanela(h);
}
static const char *hubTitulo(void) {
  if (hub.regua == HI_AATRASO) return i18n("Atraso do áudio");
  return i18n(hub.regua == HI_VEL ? "Velocidade" : hub.regua == HI_VOL ? "Volume" : hub.pag == HB_AUDIO ? "Áudio" : "Legendas");
}
