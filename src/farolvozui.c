// Camada de entrada (voz, IME da TV e QR celular) e revisao de frase do Farol
// (ADENDO-2.1.md #31 e #32). Ver farolvozui.h.
// Sem armazenamento por thread, sem printf/log de frase/token/perfil.
#include "farolvozui.h"
#include "farolachaui.h"
#include "farolbusca.h"
#include "farolbuscaparse.h"
#include "faroltexto.h"
#include "ajustes.h"
#include "arteurl.h"
#include "celular.h"
#include "entrada_texto.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "ponteiro.h"
#include "qr.h"
#include "sistexto.h"
#include "text.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#if defined(RESOLVER_TESTE) && !defined(NV_VOZ_TELA_SHOT) && \
    !defined(NV_ACHA_TELA_SHOT) && !defined(NV_FRASE_TV_SHOT) && \
    !defined(NV_LINUX_DESKTOP)
#define FV_SEM_GL 1
#else
#define FV_SEM_GL 0
#include "qrtex.h"
#include "modal21_topo.h"
#endif

/* O C4 instala o receptor, as rotas de tela e o renderer juntos. Nos
 * builds Apple a entrada pelo celular já está desativada em modoCel().
 * O linker Mach-O exige a definição mesmo para os extern fracos. */
#if !defined(__APPLE__)
extern int companionui_busca_ativa(void) __attribute__((weak));
extern int companionui_busca_folha(void) __attribute__((weak));
extern int companionui_busca_evento(const SDL_Event *e) __attribute__((weak));
extern int companionui_busca_atualizar(float dt, Uint32 agora, int *abriu, int *voltar) __attribute__((weak));
extern void companionui_busca_desenhar(Uint32 agora, float alpha) __attribute__((weak));
extern void companionui_busca_reset(void) __attribute__((weak));
#endif

// Ganchos fracos para testes isolados que nao linkam celular.c / qr.c.
#if FV_SEM_GL
__attribute__((weak)) int celular_disponivel(void) { return 0; }
__attribute__((weak)) int celular_abrir_digitar(const char *t) { (void)t; return 0; }
__attribute__((weak)) void celular_fechar(void) {}
__attribute__((weak)) int celular_estado(void) { return CEL_PARADO; }
__attribute__((weak)) int celular_conectado(void) { return 0; }
__attribute__((weak)) const char *celular_url(void) { return ""; }
__attribute__((weak)) int celular_pegar(char *dst, size_t n) { (void)dst; (void)n; return 0; }
__attribute__((weak)) int qr_gerar(Qr *q, const char *texto) { (void)q; (void)texto; return 0; }
__attribute__((weak)) int texto_sistema_voz_pelo_teclado(void) { return 0; }
#endif

#define NV_FV_TROCA_MS 160.0f
#define NV_FV_QR_AJUDA_MS 20000u

// Overrides deterministicos de teste (preservados em farolvozui_reset, igual teclado_teste_modos).
static int forcaVoz = -1;
static int forcaIme = -1;
static int forcaCel = -1;

static struct {
  FarolVozEstado estado;
  FarolVozModo   modo;
  int            voltaFase;
  int            foco;
  uint64_t       buscaGeracao;
  FarolVozEstado anterior;
  int            focoAnterior;
  float          trocaMs;
  char           textoAnterior[FAROL_BUSCA_FRASE_BYTES];
  int            celAberto;
  int            samsungVoz;
  int            qrCronometro;
  int            qrAjuda;
  Uint32         qrInicio;
  GLuint         qrTex;
#if !FV_SEM_GL
  GfxGrupo       trocaGrupo;
#endif
  Qr             qr;
  char           qrUrl[QR_MAX_BYTES + 1];
  char           parcial[FAROL_BUSCA_FRASE_BYTES];
  char           frase[FAROL_BUSCA_FRASE_BYTES];
  char           aviso[200];
} V;

static int modoTecladoPorVoz(void) {
  if (forcaVoz >= 0) return 0;
#if defined(NV_ANDROID)
  return 0;
#elif defined(NV_TPK) || defined(__EMSCRIPTEN__)
  return st_voz_disponivel() ? 1 : 0;
#else
  return (st_voz_disponivel() && texto_sistema_voz_pelo_teclado()) ? 1 : 0;
#endif
}

static int modoVoz(void) {
  if (forcaVoz >= 0) return forcaVoz ? 1 : 0;
  if (modoTecladoPorVoz()) return 0;
  return (st_voz_disponivel() && !texto_sistema_voz_pelo_teclado()) ? 1 : 0;
}

static int modoIme(void) {
  if (forcaIme >= 0) return forcaIme ? 1 : 0;
  return (modoTecladoPorVoz() || st_ime_disponivel()) ? 1 : 0;
}

static int modoCel(void) {
  if (forcaCel >= 0) return forcaCel ? 1 : 0;
#if defined(NV_DESKTOP_UI) || defined(NV_LINUX_DESKTOP) || defined(__APPLE__) || defined(_WIN32)
  return 0;
#else
  return celular_disponivel() ? 1 : 0;
#endif
}

static int companionTemReceptor(void) {
#if defined(__APPLE__)
  return 0;
#else
  return companionui_busca_ativa && companionui_busca_folha &&
         companionui_busca_evento && companionui_busca_atualizar &&
         companionui_busca_desenhar && companionui_busca_reset;
#endif
}

static FarolVozModo modoCelular(void) {
  if (!modoCel()) return FV_MODO_NENHUM;
  return companionTemReceptor() ? FV_MODO_COMPANION : FV_MODO_QR;
}

static FarolVozModo modoPrimario(void) {
  if (modoVoz()) return FV_MODO_VOZ;
  if (modoIme()) return FV_MODO_IME;
  return modoCelular();
}

static int modoDisponivel(FarolVozModo m) {
  if (m == FV_MODO_VOZ) return modoVoz();
  if (m == FV_MODO_IME) return modoIme();
  if (m == FV_MODO_QR)  return modoCel();
  if (m == FV_MODO_COMPANION) return modoCelular() == FV_MODO_COMPANION;
  return 0;
}

static FarolVozModo modoRefazer(void) {
  if (V.modo != FV_MODO_NENHUM && modoDisponivel(V.modo)) return V.modo;
  return modoPrimario();
}

static FarolVozModo modoAlternativo(void) {
  if (modoVoz() || !modoIme()) return FV_MODO_NENHUM;
  FarolVozModo cur = modoRefazer();
  if (cur == FV_MODO_IME) return modoCelular();
  if (cur == FV_MODO_QR || cur == FV_MODO_COMPANION) return FV_MODO_IME;
  return FV_MODO_NENHUM;
}

static const char *rotuloModo(FarolVozModo m) {
  if (m == FV_MODO_IME) return FT_ACAO_TECLADO_TV;
  if (m == FV_MODO_QR || m == FV_MODO_COMPANION) return FT_ACAO_DIGITAR_CELULAR;
  return FT_ACAO_FALAR;
}

static const char *iconeModo(FarolVozModo m) {
  if (m == FV_MODO_IME) return "aj_keyboard";
  if (m == FV_MODO_QR || m == FV_MODO_COMPANION) return "aj_smartphone";
  return "aj_mic";
}

static void copiarUtf8Seguro(char *dst, size_t cap, const char *src) {
  size_t n = 0;
  if (!dst || !cap) return;
  if (!src) { dst[0] = '\0'; return; }
  while (src[n] && n + 1 < cap) n++;
  if (src[n]) {
    while (n > 0 && ((unsigned char)src[n] & 0xC0) == 0x80) n--;
  }
  memcpy(dst, src, n);
  dst[n] = '\0';
}

static int normalizarFrase200(const char *src, char *dst, size_t cap) {
  char tmp[FAROL_BUSCA_FRASE_BYTES];
  size_t n;
  if (dst && cap) dst[0] = '\0';
  if (!dst || cap < 2) return 0;
  if (!farolbusca_normalizar_frase(src, tmp, sizeof tmp)) return 0;
  n = strlen(tmp);
  if (n + 1 > cap) {
    n = cap - 1;
    while (n > 0 && ((unsigned char)tmp[n] & 0xC0) == 0x80) n--;
    while (n > 0 && tmp[n - 1] == ' ') n--;
    tmp[n] = '\0';
    if (n == 0) return 0;
  }
  memcpy(dst, tmp, n + 1);
  return 1;
}

static void zerarFrases(void) {
  memset(V.parcial, 0, sizeof V.parcial);
  memset(V.frase, 0, sizeof V.frase);
  memset(V.aviso, 0, sizeof V.aviso);
}

static void destruirQrTex(void) {
#if !FV_SEM_GL
  if (V.qrTex) {
    glDeleteTextures(1, &V.qrTex);
    V.qrTex = 0;
  }
#else
  V.qrTex = 0;
#endif
  V.qrUrl[0] = '\0';
  memset(&V.qr, 0, sizeof V.qr);
}

static void fecharCelular(void) {
  if (V.celAberto) {
    celular_fechar();
    V.celAberto = 0;
  }
  destruirQrTex();
}

static void limparTransicao(void) {
#if !FV_SEM_GL
  if (V.trocaGrupo.m.tex) gfx_mini_liberar(&V.trocaGrupo.m);
#endif
  V.anterior = FV_INATIVO;
  V.trocaMs = 0.0f;
  memset(V.textoAnterior, 0, sizeof V.textoAnterior);
}

static void iniciarTransicao(const char *texto) {
  limparTransicao();
  if (ajustes_animacoes_reduzidas()) return;
  V.anterior = V.estado;
  V.focoAnterior = V.foco;
  copiarUtf8Seguro(V.textoAnterior, sizeof V.textoAnterior, texto);
}

static int montarBotoesFoco(int ids[4]) {
  int n = 0;
  switch (V.estado) {
    case FV_OUVINDO:
    case FV_BUSCANDO:
      ids[n++] = FV_FOCO_VOLTAR;
      break;
    case FV_DIGITANDO:
      if (V.samsungVoz) ids[n++] = FV_FOCO_FALAR;
      ids[n++] = FV_FOCO_VOLTAR;
      if (modoAlternativo() != FV_MODO_NENHUM) ids[n++] = FV_FOCO_ALT;
      break;
    case FV_QR:
    case FV_QR_LOCAL:
      if (V.qrAjuda) ids[n++] = FV_FOCO_FALAR;
      ids[n++] = FV_FOCO_VOLTAR;
      if (modoAlternativo() != FV_MODO_NENHUM) ids[n++] = FV_FOCO_ALT;
      break;
    case FV_REVISAO:
      ids[n++] = FV_FOCO_CONFIRMAR;
      ids[n++] = FV_FOCO_VOLTAR;
      break;
    case FV_AVISO:
      if (modoRefazer() != FV_MODO_NENHUM) ids[n++] = FV_FOCO_FALAR;
      if (modoAlternativo() != FV_MODO_NENHUM) ids[n++] = FV_FOCO_ALT;
      ids[n++] = FV_FOCO_VOLTAR;
      break;
    case FV_INATIVO:
      break;
  }
  return n;
}

static void moverFoco(int dir) {
  int ids[4], n, i, cur = -1;
  n = montarBotoesFoco(ids);
  if (n <= 0) return;
  for (i = 0; i < n; i++) {
    if (ids[i] == V.foco) { cur = i; break; }
  }
  if (cur < 0) {
    V.foco = ids[0];
    return;
  }
  cur += dir;
  if (cur < 0) cur = 0;
  if (cur >= n) cur = n - 1;
  V.foco = ids[cur];
}

static int abrirAchadosCoerente(void) {
  if (V.buscaGeracao == 0) return 0;
  return farolachaui_abrir_busca_geracao(V.frase, V.buscaGeracao);
}

static void entrarAviso(const char *msg) {
  FarolVozModo ref = modoRefazer();
  limparTransicao();
  V.estado = FV_AVISO;
  snprintf(V.aviso, sizeof V.aviso, "%s",
           (msg && msg[0]) ? msg : "O ditado não respondeu. Tente de novo ou digite.");
  if (ref != FV_MODO_NENHUM) V.foco = FV_FOCO_FALAR;
  else if (modoAlternativo() != FV_MODO_NENHUM) V.foco = FV_FOCO_ALT;
  else V.foco = FV_FOCO_VOLTAR;
}

static void iniciarEscuta(void) {
  fecharCelular();
  if (V.estado == FV_DIGITANDO) st_fechar(ST_BUSCA);
  zerarFrases();
  V.modo = FV_MODO_VOZ;
  st_voz_teclado_inicial("");
  if (st_voz_iniciar(ST_BUSCA)) {
    V.estado = FV_OUVINDO;
    V.foco = FV_FOCO_VOLTAR;
  } else {
    const char *av = st_aviso();
    entrarAviso(av && av[0] ? av : "O ditado não respondeu. Tente de novo ou digite.");
  }
}

static void iniciarIme(void) {
  int ok;
  fecharCelular();
  if (V.estado == FV_OUVINDO || V.estado == FV_DIGITANDO) st_fechar(ST_BUSCA);
  zerarFrases();
  V.modo = FV_MODO_IME;
  V.samsungVoz = modoTecladoPorVoz();
  if (V.samsungVoz) {
    st_voz_teclado_inicial("");
    ok = st_voz_iniciar(ST_BUSCA);
  } else {
    st_ime_tipo(ST_IME_TEXTO);
    ok = st_ime_abrir(ST_BUSCA, "", FAROL_BUSCA_FRASE_MAX);
  }
  if (ok) {
    V.estado = FV_DIGITANDO;
    V.foco = V.samsungVoz ? FV_FOCO_FALAR : FV_FOCO_VOLTAR;
  } else {
    const char *av = st_aviso();
    entrarAviso(av && av[0] ? av : "O teclado do sistema não abriu.");
  }
}

static int abrirSalaQr(void) {
  if (modoCel() && celular_abrir_digitar(FT_DIGITE_CELULAR)) {
    V.celAberto = 1;
    const char *u = celular_url();
    if (u && u[0] && qr_gerar(&V.qr, u)) {
      copiarUtf8Seguro(V.qrUrl, sizeof V.qrUrl, u);
      return 1;
    }
  }
  fecharCelular();
  V.modo = FV_MODO_QR;
  entrarAviso("Sem rede local. Conecte a TV ao Wi-Fi e aperte OK.");
  return 0;
}

static void iniciarQr(FarolVozModo modo) {
  if (V.estado == FV_OUVINDO || V.estado == FV_DIGITANDO) st_fechar(ST_BUSCA);
  fecharCelular();
  zerarFrases();
  V.modo = modo;
  V.qrCronometro = V.qrAjuda = 0;
  V.estado = modo == FV_MODO_QR && companionTemReceptor() ? FV_QR_LOCAL : FV_QR;
  V.foco = FV_FOCO_VOLTAR;
  /* O C4 tenta o convite antes de a Folha abrir uma sala na rede local. */
  if (modo == FV_MODO_QR) abrirSalaQr();
}

static void iniciarModo(FarolVozModo m) {
  limparTransicao();
  if (m == FV_MODO_VOZ) iniciarEscuta();
  else if (m == FV_MODO_IME) iniciarIme();
  else if (m == FV_MODO_QR || m == FV_MODO_COMPANION) iniciarQr(m);
}

static void entrarRevisao(const char *frase) {
  char norm[FAROL_BUSCA_FRASE_BYTES];
  if (!normalizarFrase200(frase, norm, sizeof norm)) {
    entrarAviso("Não entendi. Tente de novo.");
    return;
  }
  if (V.estado == FV_OUVINDO) iniciarTransicao(V.parcial);
  copiarUtf8Seguro(V.frase, sizeof V.frase, norm);
  memset(V.parcial, 0, sizeof V.parcial);
  V.estado = FV_REVISAO;
  V.foco = FV_FOCO_CONFIRMAR;
}

static void cancelarBuscaDaFolha(void) {
  FarolBuscaInfo info;
  farolbusca_estado(&info);
  if (info.geracao == V.buscaGeracao) farolbusca_cancelar();
}

static void cancelarTudo(void) {
  if (V.estado == FV_OUVINDO || V.estado == FV_DIGITANDO) st_fechar(ST_BUSCA);
  else if (V.estado == FV_BUSCANDO) cancelarBuscaDaFolha();
  fecharCelular();
  V.estado = FV_INATIVO;
  V.modo = FV_MODO_NENHUM;
  V.buscaGeracao = 0;
  limparTransicao();
  zerarFrases();
}

static void confirmarBusca(int *pediuVoltar, int *abriuAchados) {
  FarolBuscaInfo info;
  if (!V.frase[0]) {
    cancelarTudo();
    if (pediuVoltar) *pediuVoltar = 1;
    return;
  }
  if (!farolbusca_pedir(V.frase)) {
    entrarAviso("Não entendi. Tente de novo.");
    return;
  }
  farolbusca_estado(&info);
  V.buscaGeracao = info.geracao;
  if (info.estado == FB_PRONTO) {
    if (abrirAchadosCoerente()) {
      V.estado = FV_INATIVO;
      V.modo = FV_MODO_NENHUM;
      limparTransicao();
      zerarFrases();
      if (abriuAchados) *abriuAchados = 1;
      return;
    }
  }
  iniciarTransicao(V.frase);
  V.estado = FV_BUSCANDO;
  V.foco = FV_FOCO_VOLTAR;
}

void farolvozui_teste_modos(int voz, int ime, int cel) {
  forcaVoz = voz < 0 ? -1 : (voz ? 1 : 0);
  forcaIme = ime < 0 ? -1 : (ime ? 1 : 0);
  forcaCel = cel < 0 ? -1 : (cel ? 1 : 0);
}

int farolvozui_disponivel(void) {
  return modoPrimario() != FV_MODO_NENHUM;
}

const char *farolvozui_rotulo_botao(void) {
  return rotuloModo(modoPrimario());
}

const char *farolvozui_icone_botao(void) {
  return iconeModo(modoPrimario());
}

FarolVozModo farolvozui_modo_atual(void) {
  return V.modo;
}

int farolvozui_ativo(void) {
  return V.estado != FV_INATIVO;
}

FarolVozEstado farolvozui_estado(void) {
  return V.estado;
}

int farolvozui_foco(void) {
  return V.foco;
}

int farolvozui_volta_fase(void) {
  return V.voltaFase;
}

const char *farolvozui_frase(void) {
  return V.frase;
}

const char *farolvozui_parcial(void) {
  return V.parcial;
}

const char *farolvozui_aviso(void) {
  return V.aviso;
}

void farolvozui_reset(void) {
  st_fechar(ST_BUSCA);
  if (V.estado == FV_BUSCANDO) cancelarBuscaDaFolha();
  fecharCelular();
  limparTransicao();
  memset(&V, 0, sizeof V);
}

int farolvozui_abrir(int voltaFase) {
  FarolVozModo m = modoPrimario();
  if (m == FV_MODO_NENHUM) return 0;
  farolvozui_reset();
  V.voltaFase = voltaFase;
  iniciarModo(m);
  return V.estado != FV_INATIVO;
}

int farolvozui_abrir_texto(const char *texto, int voltaFase) {
  char norm[FAROL_BUSCA_FRASE_BYTES];
  if (!normalizarFrase200(texto, norm, sizeof norm)) return 0;
  farolvozui_reset();
  V.voltaFase = voltaFase;
  V.modo = modoPrimario();
  snprintf(V.frase, sizeof V.frase, "%s", norm);
  V.estado = FV_REVISAO;
  V.foco = FV_FOCO_CONFIRMAR;
  return 1;
}

void farolvozui_fechar(void) {
  cancelarTudo();
}

void farolvozui_evento(const SDL_Event *e, int *pediuVoltar, int *abriuAchados) {
  SDL_Keycode k;
  int ehVoltar;
  if (pediuVoltar) *pediuVoltar = 0;
  if (abriuAchados) *abriuAchados = 0;
  if (V.estado == FV_INATIVO || !e) return;
  if (st_evento(e)) return;
  if (V.estado == FV_DIGITANDO &&
      (e->type == SDL_TEXTINPUT || e->type == SDL_TEXTEDITING))
    return;
  if (e->type != SDL_KEYDOWN) return;

  k = e->key.keysym.sym;
  if (V.estado == FV_DIGITANDO && k == SDLK_BACKSPACE) return;

  if (k == SDLK_LEFT || k == SDLK_UP) {
    moverFoco(-1);
    return;
  }
  if (k == SDLK_RIGHT || k == SDLK_DOWN) {
    moverFoco(1);
    return;
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER ||
      (k == SDLK_SPACE && V.estado != FV_DIGITANDO)) {
    if (e->key.repeat) return;
    int ids[4], n = montarBotoesFoco(ids), valido = 0;
    for (int i = 0; i < n; i++) if (ids[i] == V.foco) valido = 1;
    if (!valido) return;
    if (V.foco == FV_FOCO_CONFIRMAR) {
      confirmarBusca(pediuVoltar, abriuAchados);
    } else if (V.foco == FV_FOCO_ALT) {
      iniciarModo(modoAlternativo());
    } else if (V.foco == FV_FOCO_FALAR) {
      iniciarModo(modoRefazer());
    } else {
      cancelarTudo();
      if (pediuVoltar) *pediuVoltar = 1;
    }
    return;
  }
  ehVoltar = (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_DELETE ||
              e->key.keysym.scancode == NV_SCANCODE_BACK ||
              (k == SDLK_BACKSPACE && V.estado != FV_DIGITANDO));
  if (ehVoltar) {
    if (e->key.repeat) return;
    cancelarTudo();
    if (pediuVoltar) *pediuVoltar = 1;
  }
}

void farolvozui_atualizar(float dt, Uint32 agora, int *abriuAchados, int *pediuVoltar) {
  if (abriuAchados) *abriuAchados = 0;
  if (pediuVoltar) *pediuVoltar = 0;
  if (V.estado == FV_INATIVO) return;

  if (V.anterior != FV_INATIVO) {
    V.trocaMs += fmaxf(dt, 0.0f) * 1000.0f;
    if (V.trocaMs >= NV_FV_TROCA_MS || ajustes_animacoes_reduzidas()) limparTransicao();
  }
  if (V.estado == FV_OUVINDO || V.estado == FV_DIGITANDO) {
    char buf[NV_ARTE_URL_MAX + 1];
    int valorRec = 0;
    int r = st_ler_valor(ST_BUSCA, buf, sizeof buf, &valorRec);
    if (r == ST_TEXTO && valorRec) {
      copiarUtf8Seguro(V.parcial, sizeof V.parcial, buf);
    } else if (r == ST_FIM) {
      st_fechar(ST_BUSCA);
      entrarRevisao(buf);
    } else if (V.estado == FV_OUVINDO && r == ST_PEDE_TECLADO) {
      st_ime_tipo(ST_IME_TEXTO);
      if (st_ime_disponivel() && st_ime_abrir(ST_BUSCA, V.parcial, FAROL_BUSCA_FRASE_MAX)) {
        V.estado = FV_DIGITANDO;
        V.modo = FV_MODO_IME;
        V.samsungVoz = 0;
        V.foco = FV_FOCO_VOLTAR;
      } else {
        st_fechar(ST_BUSCA);
        entrarAviso(st_aviso());
      }
    } else if (r == ST_CANCELOU) {
      const char *av = st_aviso();
      st_fechar(ST_BUSCA);
      if (av && av[0]) entrarAviso(av);
      else {
        cancelarTudo();
        if (pediuVoltar) *pediuVoltar = 1;
      }
    }
    return;
  }

  if (V.estado == FV_QR || V.estado == FV_QR_LOCAL) {
#if !defined(__APPLE__)
    if (V.modo == FV_MODO_COMPANION && companionui_busca_ativa()) return;
#endif
    if (!V.celAberto && !abrirSalaQr()) return;
    char buf[CEL_CORPO_MAX + 1];
    if (celular_pegar(buf, sizeof buf)) {
      fecharCelular();
      entrarRevisao(buf);
      memset(buf, 0, sizeof buf);
      return;
    }
    if (!V.qrCronometro) {
      V.qrCronometro = 1;
      V.qrInicio = agora;
    }
    int est = celular_estado();
    if (est == CEL_EXPIROU || est == CEL_FALHOU || est == CEL_PARADO) {
      fecharCelular();
      V.modo = FV_MODO_QR;
      entrarAviso(est == CEL_EXPIROU ? "O endereço expirou. Aperte OK para gerar outro."
                  : est == CEL_FALHOU ? "Endereço bloqueado por tentativas erradas. Aperte OK para gerar outro."
                  : "Sem rede local. Conecte a TV ao Wi-Fi e aperte OK.");
    } else if (!V.qrAjuda && !celular_conectado() && agora - V.qrInicio >= NV_FV_QR_AJUDA_MS) {
      /* A folha de C4 só intercepta FV_QR. A ajuda E04 fica com o C5. */
      if (V.modo == FV_MODO_COMPANION) V.estado = FV_QR_LOCAL;
      V.modo = FV_MODO_QR;
      V.qrAjuda = 1;
      if (V.foco == FV_FOCO_VOLTAR) V.foco = FV_FOCO_FALAR;
    }
    return;
  }

  if (V.estado == FV_BUSCANDO) {
    FarolBuscaInfo info;
    FarolBuscaEstado st = farolbusca_estado(&info);
    if (st == FB_PRONTO && info.geracao == V.buscaGeracao) {
      if (abrirAchadosCoerente()) {
        V.estado = FV_INATIVO;
        V.modo = FV_MODO_NENHUM;
        limparTransicao();
        zerarFrases();
        if (abriuAchados) *abriuAchados = 1;
      }
    } else if ((st == FB_CANCELADO && info.geracao == V.buscaGeracao) ||
               info.geracao > V.buscaGeracao) {
      V.estado = FV_INATIVO;
      V.modo = FV_MODO_NENHUM;
      limparTransicao();
      zerarFrases();
      if (pediuVoltar) *pediuVoltar = 1;
    }
  }
}

#if !FV_SEM_GL
#include "farolvozestilo.h"

static void pt_foco_voz(int id, int nada) {
  (void)nada;
  V.foco = id;
}

static void linha(TxtEstilo est, const char *s, float x, float y, float w,
                  unsigned cor, float a) {
  TxtLinha l = txt_linha_corta_bruta(est, s, GFX_TOK_BYTES(cor), 255, w);
  txt_desenhar_alpha(l, x, y, a * GFX_TOK_A(cor));
}

static float fraseBloco(const char *texto, float x, float y, float w, unsigned cor, float a) {
  return fmaxf(NV_FV_FRASE_ENTRELINHA,
               txt_bloco_corta_bruto(TXT_PAPEL_TITLE, texto, GFX_TOK_BYTES(cor),
                                    x, y, w, NV_FV_FRASE_ENTRELINHA,
                                    a * GFX_TOK_A(cor), NV_FV_FRASE_MAX_LINHAS));
}

static void estadoPonto(const char *texto, TxtEstilo estilo, float x, float y, float w,
                        float lado, float gap, unsigned textoCor, unsigned pontoCor,
                        float pulso, float a) {
  TxtLinha l = txt_linha_corta_bruta(estilo, texto, GFX_TOK_BYTES(textoCor), 255, w - lado - gap);
  gfx_cor((GfxRect){x, y + (l.h - lado) * 0.5f, lado, lado}, 0.5f,
          GFX_TOK_RGB(pontoCor), GFX_TOK_A(pontoCor) * pulso * a);
  txt_desenhar_alpha(l, x + lado + gap, y, GFX_TOK_A(textoCor) * a);
}

static const char *rotuloAcao(FarolVozEstado estado, int id) {
  switch (id) {
    case FV_FOCO_CONFIRMAR: return "Buscar";
    case FV_FOCO_ALT: return rotuloModo(modoAlternativo());
    case FV_FOCO_FALAR:
      if (estado == FV_DIGITANDO) return "Digitar na TV";
      return FT_ACAO_TENTAR;
    default: return estado == FV_REVISAO ? "Descartar" : "Cancelar";
  }
}

static void desenharBotao(GfxRect r, const char *rotulo, int foco, float a) {
  unsigned cor = NV_C_GLASS_FG;
  if (foco) {
    float vermelho, verde, azul;
    ajustes_acento(&vermelho, &verde, &azul);
    gfx_cor(r, 0.5f, vermelho, verde, azul, a);
    cor = (ajustes_tinta_sobre_acento() << 8) | 255u;
  }
  TxtLinha l = txt_linha_corta_bruta(foco ? TXT_PAPEL_T22B : TXT_PAPEL_BODY_L, rotulo,
                                   GFX_TOK_BYTES(cor), 255, r.w - MODAL21_BOTAO_PAD_X);
  txt_desenhar_alpha(l, r.x + (r.w - l.w) * 0.5f, r.y + (r.h - l.h) * 0.5f,
                    GFX_TOK_A(cor) * a);
}

static void desenharAcoes(FarolVozEstado estado, int foco, float x, float y,
                          float w, float a, int interativa) {
  int ids[4], n;
  if (estado == V.estado) n = montarBotoesFoco(ids);
  else if (estado == FV_REVISAO) {
    ids[0] = FV_FOCO_CONFIRMAR;
    ids[1] = FV_FOCO_VOLTAR;
    n = 2;
  } else {
    ids[0] = FV_FOCO_VOLTAR;
    n = 1;
  }
  float larg[4];
  const char *rot[4];
  float soma = MODAL21_BOTAO_GAP * (n - 1);
  for (int i = 0; i < n; i++) {
    rot[i] = i18n(rotuloAcao(estado, ids[i]));
    larg[i] = modal21_botao_largura(rot[i], NULL);
    if (ids[i] == FV_FOCO_VOLTAR && (estado == FV_OUVINDO ||
        ((estado == FV_QR || estado == FV_QR_LOCAL) && !V.qrAjuda)))
      larg[i] = fmaxf(larg[i], NV_FV_FOLHA_LARGURA_CANCELAR);
    if (estado == FV_BUSCANDO) larg[i] = fmaxf(larg[i], NV_FV_FOLHA_LARGURA_CANCELAR_BUSCA);
    soma += larg[i];
  }
  if (n == 2 && (estado == FV_REVISAO || estado == FV_DIGITANDO ||
                  ((estado == FV_QR || estado == FV_QR_LOCAL) && V.qrAjuda) || estado == FV_AVISO)) {
    modal21_botoes_dividir(w, n, larg, larg);
  } else if (soma > w) {
    modal21_botoes_dividir(w, n, larg, larg);
  }
  for (int i = 0; i < n; i++) {
    GfxRect r = {x, y, larg[i], MODAL21_BOTAO_H};
    desenharBotao(r, rot[i], foco == ids[i], a);
    if (interativa) ponteiro_alvo(r.x, r.y, r.w, r.h, pt_foco_voz, NULL, ids[i], 0);
    x += r.w + MODAL21_BOTAO_GAP;
  }
}

static void desenharQr(float x, float y, float a) {
  GfxRect r = {x, y, NV_FV_QR_LADO, NV_FV_QR_LADO};
  if (!V.qrTex && !qr_textura_q(&V.qrTex, &V.qr)) return;
  gfx_cor(r, (float)NV_R_BADGE / r.h, GFX_TOK_RGB(NV_C_QR_PAPER), a);
  gfx_tex_aspect_atual = 0.0f;
  // O símbolo já traz quatro módulos de margem. O pequeno recuo evita os cantos.
  float d = NV_FV_QR_RECUO;
  GfxRect interior = {r.x + d, r.y + d, r.w - 2 * d, r.h - 2 * d};
  gfx_rect(interior, V.qrTex, GFX_SNAP, 0, 0, 0, 0, 0, 0, 0, a);
}

static float corpo(FarolVozEstado estado, const char *texto, float x, float y, float w,
                   float pulso, float a) {
  // Coordenadas locais da Folha. As linhas adicionais deslocam somente o corpo.
  const unsigned fg = NV_C_GLASS_FG, claro = NV_C_GLASS_FG_88, fraco = NV_C_GLASS_FG_66;
  float altura = 0.0f;
  switch (estado) {
    case FV_OUVINDO:
      if (a > 0.0f) estadoPonto(i18n("Ouvindo"), TXT_PAPEL_BODY_L, x, y + NV_FV_SUBTITULO_Y - 1, w,
                                  NV_FV_PONTO_OUVINDO, NV_SP_ITEMS, fg, fg, pulso, a);
      altura = fraseBloco(texto, x, y + NV_FV_OUVINDO_FRASE_Y, w, claro, a);
      return y + NV_FV_OUVINDO_ACOES_Y + altura - NV_FV_FRASE_ENTRELINHA;
    case FV_DIGITANDO: {
      int samsung = V.samsungVoz;
      const char *hint = i18n(samsung ? "Aguardando o microfone do controle" : FT_ACAO_TECLADO_TV);
      if (a > 0.0f) {
        gfx_icone((GfxRect){x + NV_FV_DIGITANDO_ICONE_X, y + NV_FV_DIGITANDO_ICONE_Y,
                            NV_TXT_OSK_GLYPH_SIZE, NV_TXT_OSK_GLYPH_SIZE}, samsung ? "aj_mic" : "aj_keyboard",
                  GFX_TOK_RGB(fg), a);
        linha(TXT_PAPEL_BODY, hint, x + NV_FV_DIGITANDO_ROTULO_X, y + NV_FV_DIGITANDO_ROTULO_Y,
              w - NV_FV_DIGITANDO_ROTULO_X, fraco, a);
      }
      if (texto[0]) altura = NV_SP_ITEMS + fraseBloco(texto, x, y + NV_FV_DIGITANDO_FRASE_Y, w, claro, a);
      return y + NV_FV_DIGITANDO_ACOES_Y + altura;
    }
    case FV_QR:
    case FV_QR_LOCAL: {
      float acoes = y + (V.qrAjuda ? NV_FV_QR_AJUDA_ACOES_Y : NV_FV_QR_ACOES_Y);
      if (a <= 0.0f) return acoes;
      linha(TXT_PAPEL_BODY, i18n(V.qrAjuda ? "Seu celular ainda não conectou." :
                               "Seu celular digita a frase para esta TV."),
            x, y + NV_FV_SUBTITULO_Y, w, fraco, a);
      desenharQr(x, y + NV_FV_QR_Y, a);
      if (V.qrAjuda) {
        linha(TXT_PAPEL_BODY_L, V.qrUrl, x, y + NV_FV_QR_ENDERECO_Y, w, fg, a);
      } else {
        estadoPonto(i18n("Aguardando seu celular"), TXT_PAPEL_BODY,
                    x + NV_FV_QR_PENDENTE_X, y + NV_FV_QR_PENDENTE_Y, w - NV_FV_QR_PENDENTE_X,
                    NV_FV_PONTO, NV_SP_BUTTONS, fraco, fg, pulso, a);
      }
      return acoes;
    }
    case FV_REVISAO:
      if (a > 0.0f) linha(TXT_PAPEL_CAPTION, i18n("Você disse"), x, y + NV_FV_SUBTITULO_Y, w, fraco, a);
      altura = fraseBloco(texto, x, y + NV_FV_REVISAO_FRASE_Y, w, fg, a);
      return y + NV_FV_REVISAO_BUSCA_ACOES_Y + altura - NV_FV_FRASE_ENTRELINHA;
    case FV_BUSCANDO:
      altura = fraseBloco(texto, x, y + NV_FV_SUBTITULO_Y, w, claro, a) - NV_FV_FRASE_ENTRELINHA;
      if (a > 0.0f) estadoPonto(i18n("Buscando"), TXT_PAPEL_CAPTION, x, y + NV_FV_BUSCANDO_ESTADO_Y + altura,
                                  w, NV_FV_PONTO, NV_SP_BUTTONS, fraco, fg, pulso, a);
      return y + NV_FV_REVISAO_BUSCA_ACOES_Y + altura;
    case FV_AVISO:
      altura = txt_bloco_corta_bruto(TXT_PAPEL_BODY_L, i18n(V.aviso), GFX_TOK_BYTES(claro),
                                    x, y + NV_FV_SUBTITULO_Y, w, NV_TXT_TITLE_SIZE,
                                    a * GFX_TOK_A(claro), NV_FV_FRASE_MAX_LINHAS);
      return y + NV_FV_AVISO_ACOES_Y + altura;
    case FV_INATIVO:
      return y;
  }
  return y;
}

static void superficieFolha(GfxRect r, int vidro, GLuint blur, float a) {
  float raio = (float)NV_R_ISLAND / r.h;
  unsigned tom = vidro ? NV_C_GLASS_ISLAND : NV_C_PANEL;
  if (blur) {
    // A janela usa a mesma região do FBO da tela também dentro de GfxGrupo.
    float janelaAnt[4];
    memcpy(janelaAnt, gfx_janela_atual, sizeof janelaAnt);
    gfx_janela_atual[0] = r.x / NV_TELA_W;
    gfx_janela_atual[1] = 1.0f - r.y / NV_TELA_H;
    gfx_janela_atual[2] = r.w / NV_TELA_W;
    gfx_janela_atual[3] = -r.h / NV_TELA_H;
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect(r, blur, GFX_JANELA, 0, 0, 0, raio, 1, 1, 1, a);
    memcpy(gfx_janela_atual, janelaAnt, sizeof janelaAnt);
  }
  gfx_cor(r, raio, GFX_TOK_RGB(tom), GFX_TOK_A(tom) * a);
  float luz = GFX_TOK_A(NV_C_GLASS_KEY) * (vidro ? 1.0f : NV_FV_LUZ_SOLIDA_MULT);
  gfx_luz_canto(r, raio, 0, 0, r.w * 0.8f, GFX_TOK_RGB(NV_C_GLASS_KEY), luz * a);
}

static GLuint fundoFolha(GfxRect r, int vidro, float a) {
  unsigned veu = vidro ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO;
  gfx_cor((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0, GFX_TOK_RGB(veu), GFX_TOK_A(veu) * a);
  GLuint blur = vidro ? gfx_modal_blur_obter() : 0;
  if (vidro) gfx_vidro_cobrir();
  superficieFolha(r, vidro, blur, a);
  return blur;
}
#endif

void farolvozui_desenhar(float ox, float oy, float alpha, Uint32 agora) {
#if FV_SEM_GL
  (void)ox; (void)oy; (void)alpha; (void)agora;
#else
  if (V.estado == FV_INATIVO || alpha <= 0.0f) return;
  float w = fminf(MODAL21_FOLHA_W, NV_TELA_W - 2 * NV_SP_TV_SAFE);
  if (w <= 2 * NV_SP_FLOW00_INSET) return;
  GfxRect r = {ox + NV_TELA_W - w - NV_SP_TV_SAFE, oy + MODAL21_FOLHA_TOPO, w, 0};
  float x = r.x + NV_SP_FLOW00_INSET, cw = r.w - NV_SP_FLOW00_INSET - NV_FV_FOLHA_PAD_DIR;
  float p = 1.0f;
  if (V.anterior != FV_INATIVO) p = modal21_crossfade(V.trocaMs, NV_FV_TROCA_MS, 0);
  float pulso = modal21_pulso(agora, ajustes_animacoes_reduzidas());
  const char *texto = (V.estado == FV_REVISAO || V.estado == FV_BUSCANDO) ? V.frase : V.parcial;
  float by = corpo(V.estado, texto, x, r.y, cw, pulso, 0);
  float byAnterior = p < 1.0f ? corpo(V.anterior, V.textoAnterior, x, r.y, cw, pulso, 0) : by;
  float fundoY = p == 0.0f ? byAnterior : p == 1.0f ? by : fmaxf(byAnterior, by);
  r.h = fundoY - r.y + MODAL21_BOTAO_H + NV_SP_FLOW00_INSET;
  int vidro = ajustes_vidro();
  GLuint blur = fundoFolha(r, vidro, alpha);
  GfxRecorteAnt rec = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
  if (p < 1.0f) {
    corpo(V.anterior, V.textoAnterior, x, r.y, cw, pulso, alpha);
    desenharAcoes(V.anterior, V.focoAnterior, x, byAnterior, cw, alpha, 0);
  }
  if (p > 0.0f) {
    float a = alpha * p;
    GfxRect entrada = {r.x, r.y, r.w, by - r.y + MODAL21_BOTAO_H + NV_SP_FLOW00_INSET};
    float camada = a;
    if (p < 1.0f) {
      if (gfx_grupo_comecar(&V.trocaGrupo, entrada, a)) camada = 1.0f;
      superficieFolha(entrada, vidro, blur, camada);
    }
    corpo(V.estado, texto, x, r.y, cw, pulso, camada);
    desenharAcoes(V.estado, V.foco, x, by, cw, camada, p >= 1.0f);
    if (p < 1.0f) gfx_grupo_terminar(&V.trocaGrupo, a);
  }
  // O cabeçalho persiste uma vez durante T5a/b.
  r.w += NV_SP_FLOW00_INSET - NV_FV_FOLHA_PAD_DIR;
  modal21_cabecalho_relogio(r, NV_SP_FLOW00_INSET, r.y + NV_FV_FOLHA_PAD_TOPO + 2,
                            i18n("Digite ou fale"), alpha);
  gfx_recorte_voltar(rec);
#endif
}
