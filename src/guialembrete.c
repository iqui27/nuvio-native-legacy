// O aviso do lembrete de programa — ver guialembrete.h.
#include "guialembrete.h"
#include "guia.h"
#include "plrui.h"
#include "ilha.h"
#include "lembrete.h"
#include "perfis.h"
#include "player.h"
#include "plrilha.h"
#include "ajustes.h"
#include "menu.h"
#include "esportes.h"
#include "esportesui.h"
#include "horafmt.h"
#include "f05_mov.h"
#include "nv_tokens.h"
#include "gfx.h"
#include "text.h"
#include "anim.h"
#include "focovivo.h"
#include "plracao.h"
#include "plrcurva.h"
#include "layout.h"
#include "relogiocap.h"
#include "idioma.h"
#define NV_ESCALA_TELA   // o arquivo inteiro mede pela tela virtual (escala.h)
#include "escala.h"
#include "ponteiro.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

// 0 = nada; 1 = cartao com botoes; 2 = aviso curto; 3 = troca automatica (banner cancelavel).
static int      modo, ultimoModo;
static Uint32   desde, ultConferido;
static float    avisoAnim, avisoVel;
static int      curtoAtivo;
static Uint32   curtoDesde;
static float    curtoAnim, curtoVel;
static char     curtoTexto[300];
static F05Ilha  ilha;
static PlrFileira botoes;            // os dois botoes, na ordem da tela
static int      ultimoReduzido;
static int      foco;                 // 0 = Assistir/Assistir agora, 1 = Dispensar/Ficar neste canal
static int      engolirOkUp, engolirBackUp;
static int      adiado;               // 1 enquanto PIN/confirmacao seguram sintonia e entrada
static Uint32   adiadoRestaMs;
static int      aPerfil = -1;
static int      aTemLemb, aEraEsporte;
static Lembrete aLemb;
static char     aCanal[80], aNome[120], aTitulo[120], aBase[600], aTexto[300];
static int      pedAssistir;
static int    (*canalDoJogo)(const Lembrete *, char *, size_t, char *, size_t, char *, size_t);

// Geometria T10-PAAPc (refs/VMxv6.png -> refs/b1omps.png):
// capsula de repouso (relogiocap.h) <-> ilha E-04 (1232,31,640,258).
#define GLEM_PAAPC_X   (1872.0f - REL_W)
#define GLEM_PAAPC_Y   REL_TOPO
#define GLEM_PAAPC_W   REL_W
#define GLEM_PAAPC_H   REL_H
#define GLEM_PAAPC_R   (REL_H * 0.5f)
#define GLEM_E04_X     1232.0f
#define GLEM_E04_Y       31.0f
#define GLEM_E04_W      640.0f
#define GLEM_E04_H      258.0f

void glem_canal_do_jogo(int (*acha)(const Lembrete *, char *, size_t, char *, size_t, char *, size_t)) {
  canalDoJogo = acha;
}

int glem_autosintonia_ativa(void) {
  return ajustes_esportes_autosintonia();
}
void glem_definir_autosintonia(int v) {
  ajustes_definir_esportes_autosintonia(v ? 1 : 0);
}
int glem_autosintonia_contagem(void) { return !adiado && modo == 3; }

void glem_abrir_sessao(void) {
  modo = ultimoModo = foco = engolirOkUp = engolirBackUp = pedAssistir = 0;
  adiado = 0; adiadoRestaMs = 0;
  aPerfil = -1; aTemLemb = aEraEsporte = 0;
  memset(&aLemb, 0, sizeof aLemb);
  memset(&ilha, 0, sizeof ilha);
  desde = ultConferido = 0; avisoAnim = avisoVel = 0.0f;
  curtoAtivo = 0; curtoDesde = 0; curtoAnim = curtoVel = 0.0f; curtoTexto[0] = 0;
  aCanal[0] = aNome[0] = aTitulo[0] = aBase[0] = aTexto[0] = 0;
  lembrete_carregar(perfis_ativo());
}

static int vendoCanal(const char *id) {
  return id[0] && !strcmp(guia_canal_grupo_id(player_id_canal()), guia_canal_grupo_id(id)) &&
         (player_aberto() || player_mini_ativo());
}

// Sobre o video limpo nao ha relogio para a forma sair dele nem voltar a ele:
// ela acende no comeco do caminho e apaga no fim, como os avisos do plrilha. Os tempos
// sao em ms: a mola da ilha dura mais que o movimento que se ve.
static int videoSemHora;   // medido a cada quadro em glem_desenhar
static int semRelogio;     // o que valia quando o movimento comecou
static float formaSemRelogio(void) {
  float ms = (float)ilha.t_ms;
  if (!semRelogio || ilha.reduzido || ilha.dur_ms <= 0.0) return 1.0f;
  return ilha.abrindo ? anim_clamp(ms / 128.0f, 0.0f, 1.0f)
                      : 1.0f - anim_clamp((ms - 108.0f) / 72.0f, 0.0f, 1.0f);
}

// Sem chamadas externas de ajustes/menu/esportes para manter linkagem enxuta
// de testes standalone (tests/jsraiz_progresso.sh).
static void abrir(int m, Uint32 agora, int reduzido, int instantaneo) {
  modo = ultimoModo = m;
  desde = agora;
  adiado = 0;
  adiadoRestaMs = 0;
  foco = (m == 3) ? 1 : 0;
  if (m == 1 || m == 3) {
    semRelogio = videoSemHora;
    f05_ilha_iniciar_abrir(&ilha, reduzido);
    if (instantaneo) ilha.t_ms = ilha.dur_ms;
  } else if (m == 2) {
    ilha.ativa = 0;
    avisoAnim = instantaneo ? 1.0f : avisoAnim;
  }
}

static void fecharCartao(int reduzido) {
  int eraInterativo = (modo == 1 || modo == 3);
  modo = 0;
  if (eraInterativo && ilha.ativa) { semRelogio = videoSemHora; f05_ilha_iniciar_fechar(&ilha, reduzido); }
}

void glem_aviso_curto(const char *texto) {
  if (modo == 1 || modo == 3) {
    // Nunca sobrescreve nem limpa um lembrete interativo / E-04 armado (visivel ou adiado).
    snprintf(curtoTexto, sizeof curtoTexto, "%s", texto ? texto : "");
    curtoAtivo = curtoTexto[0] ? 1 : 0;
    curtoDesde = 0;
    return;
  }
  curtoAtivo = 0;
  curtoDesde = 0;
  curtoAnim = curtoVel = 0.0f;
  curtoTexto[0] = 0;
  snprintf(aTexto, sizeof aTexto, "%s", texto ? texto : "");
  aCanal[0] = 0;
  aTemLemb = aEraEsporte = 0;
  aPerfil = -1;
  abrir(2, SDL_GetTicks(), 0, 0);
}

void glem_teste_cartao(const char *titulo, const char *canal, int curto) {
  snprintf(aTitulo, sizeof aTitulo, "%s", titulo ? titulo : "");
  snprintf(aNome, sizeof aNome, "%s", canal ? canal : "");
  snprintf(aTexto, sizeof aTexto, i18n("%s começa agora no %s"), aTitulo, aNome);
  aCanal[0] = 0;
  aBase[0] = 0;
  aTemLemb = aEraEsporte = 0;
  aPerfil = -1;
  pedAssistir = 0;
  abrir(curto ? 2 : 1, SDL_GetTicks(), 0, 1);
}

void glem_teste_autosintonia(const char *titulo, const char *canal, const char *canalId, Uint32 agora) {
  snprintf(aTitulo, sizeof aTitulo, "%s", titulo ? titulo : "");
  snprintf(aNome, sizeof aNome, "%s", canal ? canal : "");
  snprintf(aCanal, sizeof aCanal, "%s", canalId ? canalId : "sport-auto");
  aBase[0] = 0;
  snprintf(aTexto, sizeof aTexto, "%s \xc2\xb7 %s", aTitulo, aNome);
  aTemLemb = aEraEsporte = 0;
  aPerfil = -1;
  pedAssistir = 0;
  abrir(3, agora, 0, 1);
}

int glem_cartao_aberto(void) { return !adiado && (modo == 1 || modo == 3); }

// Revalida perfil, preferencia (quando exigida), evento e canal antes de
// retomar apos adiamento ou executar sintonia.
// Retorno: 1 valido; 0 invalido/cancelar; -1 fonte perdida (informar e manter canal).
static int glemRevalidar(int checarPref) {
  if (!aCanal[0]) return 0;
  if (aPerfil >= 0 && perfis_ativo() != aPerfil) return 0;
  if (checarPref && modo == 3 && !glem_autosintonia_ativa()) return 0;
  if (vendoCanal(aCanal)) return 0;
  if (aTemLemb && aLemb.fim > 0 && time(NULL) >= aLemb.fim) return 0;
  if (aEraEsporte && aTemLemb && canalDoJogo) {
    char cId[80] = "", cNome[120] = "", cBase[600] = "";
    if (!canalDoJogo(&aLemb, cId, sizeof cId, cNome, sizeof cNome, cBase, sizeof cBase) || !cId[0])
      return -1;
    snprintf(aCanal, sizeof aCanal, "%s", cId);
    if (cNome[0]) snprintf(aNome, sizeof aNome, "%s", cNome);
    snprintf(aBase, sizeof aBase, "%s", cBase);
    if (vendoCanal(aCanal)) return 0;
  }
  return 1;
}

void glem_passo(float dt, Uint32 agora) {
  int querAdiar = dt < 0.0f;
  int reduzido = ajustes_animacoes_reduzidas();
  ultimoReduzido = reduzido;

  // Adiamento durante confirmacao ou PIN (dt < 0): nao consome lembretes
  // pendentes nem executa sintonia; ao liberar, revalida antes de retomar.
  if (querAdiar) {
    if (!adiado) {
      adiado = 1;
      if (modo == 1 || modo == 3) {
        Uint32 dur = modo == 3 ? GLEM_AUTOTUNE_MS : GLEM_CARTAO_MS;
        Uint32 el = (Uint32)(agora - desde);
        adiadoRestaMs = el < dur ? (dur - el) : 1u;
        ilha.ativa = 0;
      }
    }
    if (modo == 2 && (Uint32)(agora - desde) > GLEM_CURTO_MS) modo = 0;
    // Aqui `dt` e so o aviso de adiamento: o tempo de verdade e o do quadro.
    float dq = anim_dt_quadro > 0.0f ? anim_dt_quadro : 0.016f;
    avisoAnim = plrChegaSai(&avisoVel, avisoAnim, modo == 2, dq);
    if (curtoAtivo) {
      if (!curtoDesde) curtoDesde = agora ? agora : 1u;
      else if ((Uint32)(agora - curtoDesde) > GLEM_CURTO_MS) curtoAtivo = 0;
    }
    curtoAnim = plrChegaSai(&curtoVel, curtoAnim, curtoAtivo, dq);
    return;
  }
  if (adiado) {
    adiado = 0;
    ultConferido = 0;   // reavalia lembretes adiados imediatamente
    if (modo == 1 || modo == 3) {
      int val = glemRevalidar(modo == 3);
      if (val == 1) {
        Uint32 dur = modo == 3 ? GLEM_AUTOTUNE_MS : GLEM_CARTAO_MS;
        Uint32 rest = adiadoRestaMs > dur ? dur : (adiadoRestaMs ? adiadoRestaMs : 1u);
        desde = agora - (dur - rest);
        semRelogio = videoSemHora;
        f05_ilha_iniciar_abrir(&ilha, reduzido);
      } else if (val < 0) {
        pedAssistir = 0;
        modo = 0;
        ilha.ativa = 0;
        glem_aviso_curto(i18n("Indisponível agora"));
      } else {
        pedAssistir = 0;
        modo = 0;
        ilha.ativa = 0;
      }
    }
  }

  if (modo == 3) {
    if (vendoCanal(aCanal)) {
      pedAssistir = 0;
      fecharCartao(reduzido);
    } else if ((Uint32)(agora - desde) >= GLEM_AUTOTUNE_MS) {
      int val = glemRevalidar(1);
      if (val == 1) {
        pedAssistir = 1;
        fecharCartao(reduzido);
      } else if (val < 0) {
        pedAssistir = 0;
        fecharCartao(reduzido);
        glem_aviso_curto(i18n("Indisponível agora"));
      } else {
        pedAssistir = 0;
        fecharCartao(reduzido);
      }
    }
  } else if (modo == 1) {
    if ((aPerfil >= 0 && perfis_ativo() != aPerfil) ||
        (aCanal[0] && vendoCanal(aCanal)) ||
        (aTemLemb && aLemb.fim > 0 && time(NULL) >= aLemb.fim) ||
        (Uint32)(agora - desde) > GLEM_CARTAO_MS) {
      fecharCartao(reduzido);
    }
  } else if (modo == 2 && (Uint32)(agora - desde) > GLEM_CURTO_MS) {
    modo = 0;
  }

  if (ilha.ativa) {
    double dtMs = dt > 0.0f ? (double)dt * 1000.0 : 0.0;
    f05_ilha_avancar(&ilha, dtMs);
  }
  avisoAnim = plrChegaSai(&avisoVel, avisoAnim, modo == 2, dt);
  if (curtoAtivo) {
    if (!curtoDesde) curtoDesde = agora ? agora : 1u;
    else if ((Uint32)(agora - curtoDesde) > GLEM_CURTO_MS) curtoAtivo = 0;
  }
  curtoAnim = plrChegaSai(&curtoVel, curtoAnim, curtoAtivo, dt);

  // Perfil trocado: a lista e a do perfil novo.
  if (lembrete_perfil() != perfis_ativo()) lembrete_carregar(perfis_ativo());
  // Uma vez por segundo, e so.
  if (ultConferido && agora - ultConferido < 1000u) return;
  ultConferido = agora ? agora : 1;
  if (!lembrete_n()) return;
  { time_t t = time(NULL);
    int i;
    lembrete_podar(t);
    if (modo == 1 || modo == 3) return;   // um cartao de cada vez; o proximo espera
    i = lembrete_vencido(t);
    if (i >= 0) {
      const Lembrete *l = lembrete_item(i);
      int eraEsporte, sport, autoTune;
      aLemb = *l;
      aTemLemb = 1;
      aPerfil = perfis_ativo();
      snprintf(aCanal, sizeof aCanal, "%s", l->canal);
      snprintf(aNome, sizeof aNome, "%s", l->nome);
      snprintf(aTitulo, sizeof aTitulo, "%s", l->titulo);
      snprintf(aBase, sizeof aBase, "%s", l->base);
      eraEsporte = !strncmp(aCanal, "sport:", 6) || !strncmp(aBase, "sports|", 7);
      aEraEsporte = eraEsporte;
      sport = eraEsporte;
      // Jogo com canal achado: deixa de ser aviso e segue como programa do guia.
      if (sport && canalDoJogo &&
          canalDoJogo(l, aCanal, sizeof aCanal, aNome, sizeof aNome, aBase, sizeof aBase))
        sport = 0;
      autoTune = eraEsporte && !sport && aCanal[0] && glem_autosintonia_ativa() && !vendoCanal(aCanal);
      if (sport) {
        snprintf(aTexto, sizeof aTexto, "%s \xc2\xb7 %s", aTitulo, i18n(aNome));
        aCanal[0] = aBase[0] = 0;
      } else if (autoTune) {
        snprintf(aTexto, sizeof aTexto, "%s \xc2\xb7 %s", aTitulo, aNome);
      } else {
        snprintf(aTexto, sizeof aTexto, i18n("%s começa agora no %s"), aTitulo, aNome);
      }
      lembrete_marcar_avisado(i);
      abrir(sport || vendoCanal(aCanal) ? 2 : (autoTune ? 3 : 1), agora, reduzido, 0);
      printf("[lembrete] aviso: %s (%s)\n", aTitulo,
             autoTune ? "autosintonia" : (vendoCanal(aCanal) ? "ja no canal" : "cartao"));
      fflush(stdout);
    } }
}

int glem_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int voltar;
  if (e->type == SDL_KEYUP) {
    k = e->key.keysym.sym;
    voltar = k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
             k == SDLK_DELETE || e->key.keysym.scancode == NV_SCANCODE_BACK;
    if (engolirOkUp && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) { engolirOkUp = 0; return 1; }
    if (engolirBackUp && voltar) { engolirBackUp = 0; return 1; }
    return 0;
  }
  // Aviso informativo (modo 2) ou adiado nao toma o controle.
  if (adiado || (modo != 1 && modo != 3) || e->type != SDL_KEYDOWN) return 0;
  k = e->key.keysym.sym;
  voltar = k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
           k == SDLK_DELETE || e->key.keysym.scancode == NV_SCANCODE_BACK;
  if (k == SDLK_LEFT) {
    // Modo 3 (E-04): esquerda = Ficar neste canal (1), sem wrap e sem reiniciar prazo.
    // Modo 1 (manual): esquerda = Assistir (0), sem wrap.
    int esq = modo == 3 ? 1 : 0;
    if (foco == esq && !e->key.repeat) plrFileiraBorda(&botoes, -1);
    foco = esq;
    if (modo != 3) desde = SDL_GetTicks();
    return 1;
  }
  if (k == SDLK_RIGHT) {
    // Modo 3 (E-04): direita = Assistir agora (0), sem wrap e sem reiniciar prazo.
    // Modo 1 (manual): direita = Dispensar (1), sem wrap.
    int dir = modo == 3 ? 0 : 1;
    if (foco == dir && !e->key.repeat) plrFileiraBorda(&botoes, 1);
    foco = dir;
    if (modo != 3) desde = SDL_GetTicks();
    return 1;
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (e->key.repeat) return 1;
    engolirOkUp = 1;
    if (foco == 0) {
      int val = aCanal[0] ? glemRevalidar(0) : 0;
      if (val == 1) {
        pedAssistir = 1;
        fecharCartao(ultimoReduzido);
      } else if (val < 0) {
        pedAssistir = 0;
        fecharCartao(ultimoReduzido);
        glem_aviso_curto(i18n("Indisponível agora"));
      } else {
        pedAssistir = 0;
        fecharCartao(ultimoReduzido);
      }
    } else {
      pedAssistir = 0;
      fecharCartao(ultimoReduzido);
    }
    return 1;
  }
  if (voltar) {
    if (e->key.repeat) return 1;
    engolirBackUp = 1;
    pedAssistir = 0;
    fecharCartao(ultimoReduzido);
    return 1;
  }
  return 0;
}

int glem_pediu_assistir(char *id, size_t tam, char *nome, size_t tamNome,
                        char *base, size_t tamBase) {
  if (!pedAssistir || !aCanal[0]) { pedAssistir = 0; return 0; }
  pedAssistir = 0;
  snprintf(id, tam, "%s", aCanal);
  snprintf(nome, tamNome, "%s", aNome);
  snprintf(base, tamBase, "%s", aBase);
  return 1;
}

// PONTEIRO (#99): foco pela mesma variavel das setas (no modo 3 nunca reinicia
// o prazo monotonico); o OK do clique segue por glem_evento.
static void ponteiroFoco(int i, int b) {
  (void)b;
  if (adiado || (modo != 1 && modo != 3) || (i != 0 && i != 1) || foco == i) return;
  foco = i;
  if (modo == 1) desde = SDL_GetTicks();
}
int glem_teste_foco(void) { return foco; }

// Procura o evento esportivo correspondente em cache para exibir escudos 52x52
// e nome da competicao no cartao E-04.
static int glemModalidadeIdx(const char *mod) {
  int i, n = esportes_modalidades_n();
  if (!mod || !mod[0]) return 0;
  for (i = 0; i < n; i++) {
    const EspModalidade *m = esportes_modalidade(i);
    if (m && m->id && !strcmp(m->id, mod)) return i;
  }
  return 0;
}

static int glemEventoCasa(const EspEvento *ev, const char *sportId) {
  if (!ev) return 0;
  if (sportId && sportId[0] && ev->id[0] && !strcmp(ev->id, sportId)) return 1;
  if (aTitulo[0] && ev->nome[0] && !strcmp(ev->nome, aTitulo)) return 1;
  return 0;
}

static const EspEvento *glemAcharEvento(int *sportOut) {
  const char *sportId = NULL;
  int i, n;
  if (aTemLemb && !strncmp(aLemb.canal, "sport:", 6)) sportId = aLemb.canal + 6;
  n = esportes_jogos_seguidos_n();
  for (i = 0; i < n; i++) {
    const EspEvento *ev = esportes_jogo_seguido(i);
    if (glemEventoCasa(ev, sportId)) {
      if (sportOut) *sportOut = glemModalidadeIdx(ev->modalidade);
      return ev;
    }
  }
  n = esportes_favoritos_n();
  for (i = 0; i < n; i++) {
    const EspEvento *ev = esportes_favoritos_evento(i);
    if (glemEventoCasa(ev, sportId)) {
      if (sportOut) *sportOut = glemModalidadeIdx(ev->modalidade);
      return ev;
    }
  }
  n = esportes_eventos_n();
  for (i = 0; i < n; i++) {
    const EspEvento *ev = esportes_evento(i);
    if (glemEventoCasa(ev, sportId)) {
      if (sportOut) *sportOut = glemModalidadeIdx(ev->modalidade);
      return ev;
    }
  }
  return NULL;
}

/* Texto de um papel (Inter de texto) com o topo da caixa da prancha em y. */
static float glemTx(TxtEstilo e, const char *t, unsigned cor, float x, float y, float maxw, float a) {
  int corpo = 0;
  TxtLinha l;
  if (!t || !*t || maxw < 8.0f) return 0.0f;
  txt_estilo_medidas(e, &corpo, NULL);
  l = txt_linha_corta_bruta(e, t, 255, 255, 255, 255, maxw);
  txt_desenhar_tom(l, x, y + (roundf((float)corpo * 1.21f) - (float)l.h) * 0.5f - (corpo <= 16 ? 0.0f : 1.0f),
                   GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
  return (float)l.w;
}
static float glemLarg(TxtEstilo e, const char *t) {
  return t && *t ? (float)txt_linha_bruta(e, t, 255, 255, 255, 255).w : 0.0f;
}
/* Acento clareado para texto pequeno (contagem 62%, canal 74% de branco). */
static unsigned glemAcentoClaro(float ar, float ag, float ab, float k) {
  unsigned r = (unsigned)((ar + (1.0f - ar) * k) * 255.0f + 0.5f), g = (unsigned)((ag + (1.0f - ag) * k) * 255.0f + 0.5f),
           b = (unsigned)((ab + (1.0f - ab) * k) * 255.0f + 0.5f);
  return (r << 24) | (g << 16) | (b << 8) | 255u;
}
/* Numero do canal no guia, guardado enquanto o aviso for do mesmo canal. */
static int glemNumero(void) {
  static char de[80];
  static int num;
  if (strcmp(de, aCanal)) {
    const char *id = NULL;
    int i;
    snprintf(de, sizeof de, "%s", aCanal);
    num = 0;
    for (i = 0; aCanal[0] && guia_canal_campos(i, &id, NULL, NULL, NULL, NULL); i++)
      if (id && !strcmp(id, aCanal)) { num = guia_canal_numero(i); break; }
  }
  return num;
}

static void glemDesenharBotao(GfxRect b, const char *rotulo, const char *icone,
                              int emFoco, int pos, float a) {
  static const char dono;
  // Botao solto: cresce, chega do lado da seta e afunda no OK. O alvo do ponteiro fica no repouso.
  const MovFoco *m = plrFileira(&botoes, emFoco ? pos : !pos);
  GfxTransforma pose = movfoco_ini(b, movfoco_pose_faixa(m, pos, MOVF_BOTAO, 0, 1));
  // O foco acende no botao; a tinta vira no meio do caminho.
  float f = foco_vivo(&dono, (int)b.x, emFoco), v = anim_clamp((f - 0.42f) * 8.0f, 0.0f, 1.0f);
  float t = (float)((unsigned)plrui_tinta() & 255u);
  unsigned cor = 255u;
  for (int i = 8; i < 32; i += 8)
    cor |= (unsigned)(anim_mistura((float)(NV_C_GLASS_FG >> i & 255u), t, v) + 0.5f) << i;
  TxtEstilo e = f > 0.5f ? TXT_VOD_22B : TXT_VOD_22S;
  float ic = icone ? 28.0f : 0.0f, maxw = b.w - 40.0f - ic;
  float w = SDL_min(glemLarg(e, rotulo), maxw), x = b.x + (b.w - w - ic) * 0.5f;
  if (f < 1.0f) gfx_cor(b, 0.5f, GFX_TOK_RGB(ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP),
               GFX_TOK_A(ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP) * a);
  plrui_pilula_foco(b, f * a);
  if (icone) movfoco_icone((GfxRect){ x, b.y + 19.0f, 18.0f, 18.0f }, icone, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a,
                           m->k[pos], m->k[pos] != 0.0f ? movfoco_giro(icone) : 0.0f);
  glemTx(e, rotulo, cor, x + ic, b.y + 15.0f, maxw + 1.0f, a);
  movfoco_fim(pose);
}

static void glem_desenharCorpo_(Uint32 agora);
// Camada ampliada (escala.h): o corpo desenha na tela virtual.
void glem_desenhar(Uint32 agora) {
  ESCALA_INI();
  glem_desenharCorpo_(agora);
  ESCALA_FIM();
}

static void glemDesenharAvisoPill(const char *texto, float a, float yBase,
                                  float ar, float ag, float ab) {
  TxtLinha t = txt_linha_corta(TXT_BODY, texto, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 900.0f);
  float w = (float)t.w + 96.0f, h = 60.0f;
  GfxRect r = { NV_TELA_W - NV_MARGEM_X - w, yBase - 16.0f * (1.0f - a), w, h };
  int semAroAnt = gfx_vidro_sem_aro;
  gfx_vidro_sem_aro = 1;
  gfx_vidro_ou_solido(r, 0.5f, GFX_VIDRO_DENS, a, GFX_TOK_RGB(NV_C_GLASS_SOLID), 0.96f);
  gfx_vidro_sem_aro = semAroAnt;
  gfx_icone((GfxRect){ r.x + 24.0f, r.y + (h - 24.0f) * 0.5f, 24.0f, 24.0f },
            "aj_bell-ring", ar, ag, ab, a);
  txt_desenhar_alpha(t, r.x + 64.0f, r.y + (h - (float)t.h) * 0.5f, a);
}

static void glem_desenharCorpo_(Uint32 agora) {
  float ar, ag, ab;
  Uint32 cur = agora ? agora : SDL_GetTicks();
  int ilhaDesenhada = 0;
  videoSemHora = player_visivel() && !plrilha_relogio_no_ar();
  ajustes_acento(&ar, &ag, &ab);

  // AVISO CURTO (modo 2, informativo — nunca toma o controle).
  if (modo == 2 || (!ilha.ativa && ultimoModo == 2 && avisoAnim > 0.01f)) {
    float a = avisoAnim;
    if (modo == 2 && !player_aberto()) {
      ilha_avisar("lembrete-curto", ILHA_ACENTO, "aj_bell-ring", aTexto, GLEM_CURTO_MS, 0);
      modo = 0; avisoAnim = avisoVel = 0.0f; ultimoModo = 0;
      return;
    }
    if (a >= 0.01f) glemDesenharAvisoPill(aTexto, a, 44.0f, ar, ag, ab);
    return;
  }

  // ILHA E-04 / T10-PAAPc (modos 1 e 3): sem aro, relogio + avatar unicos.
  if (!adiado && ilha.ativa) {
    float frac = (float)f05_ilha_caixa_frac(&ilha);
    float forma = formaSemRelogio();
    float shapeA = (float)f05_ilha_forma_alfa(&ilha) * forma;
    float contA = (float)f05_ilha_conteudo_alfa_atual(&ilha) * forma;
    int ativo = modo ? modo : ultimoModo;
    int autoModo = ativo == 3;
    float rad = (float)f05_mix(GLEM_PAAPC_R, (double)NV_R_PANEL_LG, frac);
    GfxRect r = {
      (float)f05_mix(GLEM_PAAPC_X, GLEM_E04_X, frac),
      (float)f05_mix(GLEM_PAAPC_Y, GLEM_E04_Y, frac),
      (float)f05_mix(GLEM_PAAPC_W, GLEM_E04_W, frac),
      (float)f05_mix(GLEM_PAAPC_H, GLEM_E04_H, frac)
    };
    int semAroAnt;
    GfxRecorteAnt clipAnt;
    char hora[16];
    float hrX;
    if (shapeA >= 0.01f) {
      ilhaDesenhada = 1;

    semAroAnt = gfx_vidro_sem_aro;
    gfx_vidro_sem_aro = 1;
    plrui_material(r, rad, 1, shapeA);
    gfx_vidro_sem_aro = semAroAnt;
    if (ajustes_vidro()) {
      static const float pos[2] = { 0.0f, 1.0f };
      const unsigned cor[2] = { (NV_C_HOME21_C_212636 & ~255u) | (unsigned)(245.0f * shapeA),
                                (NV_C_EO_CARD & ~255u) | (unsigned)(247.0f * shapeA) };
      gfx_degrade(r, rad, 0, 2, pos, cor);
    }

    clipAnt = gfx_recorte_dentro(r.x, r.y, r.w, r.h);

    // Ancora fixa no topo direito: a hora, o divisor e o avatar ficam nos mesmos
    // pixels da capsula de repouso (E-08) durante toda a abertura.
    hora_tela_t(hora, sizeof hora, time(NULL));
    hrX = rel_desenhar(NV_TELA_W - REL_MARGEM_D - REL_PAD, REL_YC, hora, shapeA);

    if (contA > 0.01f) {
      Uint32 dur = autoModo ? GLEM_AUTOTUNE_MS : GLEM_CARTAO_MS;
      Uint32 elapsed = (Uint32)(cur - desde);
      float resta = autoModo
          ? (float)f05_t10_barra((double)elapsed)
          : (elapsed >= dur ? 0.0f : 1.0f - (float)elapsed / (float)dur);
      float xIn = r.x + 28.0f, wIn = r.w - 56.0f, yBlk = r.y + 76.0f;
      char hdr[180];
      int sportIdx = 0, num = glemNumero();
      const EspEvento *ev = glemAcharEvento(&sportIdx);
      unsigned acTxt = glemAcentoClaro(ar, ag, ab, 0.62f), acCanal = glemAcentoClaro(ar, ag, ab, 0.74f);

      // Cabecalho: selo do sino e destino da troca.
      gfx_cor((GfxRect){ r.x + 20.0f, r.y + 16.0f, 34.0f, 34.0f }, 0.5f, ar, ag, ab, 0.18f * contA);
      gfx_icone((GfxRect){ r.x + 28.0f, r.y + 24.0f, 18.0f, 18.0f }, "aj_bell-ring", ar, ag, ab, contA);
      if (autoModo && aNome[0]) snprintf(hdr, sizeof hdr, i18n("Mudar para %s"), aNome);
      else snprintf(hdr, sizeof hdr, "%s", i18n(autoModo ? "Troca automática" : "Começa agora"));
      glemTx(TXT_VOD_22S, hdr, NV_C_GLASS_FG_88, r.x + 66.0f, r.y + 20.0f, hrX - 16.0f - (r.x + 66.0f), contA);

      // Jogo: escudos de 52 em blocos de 64, titulo, competicao, canal e contagem.
      { float txtX = xIn, txtMaxW = wIn, metaX;
        const char *titTxt = aTitulo[0] ? aTitulo : aTexto;
        char canal[160];
        if (ev && ev->nParticipantes >= 2) {
          int p;
          for (p = 0; p < 2; p++) {
            GfxRect tile = { xIn + (float)p * 72.0f, yBlk, 64.0f, 64.0f };
            gfx_cor(tile, 26.0f / tile.h, GFX_TOK_RGB(NV_C_GLASS_INFO), GFX_TOK_A(NV_C_GLASS_INFO) * contA);
            esportesui_logo(ev->participantes[p].logo, sportIdx, (GfxRect){ tile.x + 6.0f, tile.y + 6.0f, 52.0f, 52.0f });
          }
          txtX = xIn + 152.0f;
          txtMaxW = wIn - 152.0f;
        }
        if (autoModo) {
          char cnt[64];
          float cw;
          snprintf(cnt, sizeof cnt, i18n("Troca em %d s"), f05_t10_segundos((int)elapsed));
          cw = glemLarg(TXT_VOD_19S, cnt);
          glemTx(TXT_VOD_19S, cnt, acTxt, xIn + wIn - cw, yBlk + 21.0f, cw + 8.0f, contA);
          txtMaxW -= cw + 16.0f;
        }
        { TxtEstilo te = glemLarg(TXT_VOD_29B, titTxt) > txtMaxW ? TXT_VOD_26B : TXT_VOD_29B;
          glemTx(te, titTxt, NV_C_GLASS_FG, txtX, yBlk + (te == TXT_VOD_29B ? 2.0f : 4.0f), txtMaxW, contA); }
        if (num > 0) snprintf(canal, sizeof canal, i18n("Canal %d"), num);
        else snprintf(canal, sizeof canal, "%s", aNome);
        metaX = txtX;
        if (ev && ev->liga[0]) {
          metaX += glemTx(TXT_VOD_20M, ev->liga, NV_C_TEXT_SECONDARY, metaX, yBlk + 38.0f, txtMaxW * 0.62f, contA) + 8.0f;
          if (canal[0]) metaX += glemTx(TXT_VOD_16M, "\xc2\xb7", NV_C_GLASS_FG_45, metaX, yBlk + 41.0f, 20.0f, contA) + 8.0f;
        }
        glemTx(TXT_VOD_20S, canal, acCanal, metaX, yBlk + 38.0f, txtX + txtMaxW - metaX, contA);
      }

      // Fio de 4 px que esvazia (6 s linear no E-04 via f05_t10_barra).
      gfx_cor((GfxRect){ xIn, r.y + 156.0f, wIn, 4.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_ROW_FOCUS),
              GFX_TOK_A(NV_C_GLASS_ROW_FOCUS) * contA);
      if (resta > 0.004f)
        gfx_cor((GfxRect){ xIn, r.y + 156.0f, wIn * resta, 4.0f }, 0.5f, GFX_TOK_RGB(acTxt), contA);

      // Modo 3 (E-04): esquerda = Ficar neste canal (1), direita = Assistir agora (0).
      // Modo 1 (manual): esquerda = Assistir (0), direita = Dispensar (1).
      { float gap = 12.0f, bw = (wIn - gap) * 0.5f, by = r.y + 176.0f;
        GfxRect bEsq = { xIn, by, bw, 56.0f };
        GfxRect bDir = { xIn + bw + gap, by, bw, 56.0f };
        int idEsq = autoModo ? 1 : 0;
        int idDir = autoModo ? 0 : 1;
        const char *rotEsq = autoModo ? i18n("Ficar neste canal") : i18n("Assistir");
        const char *rotDir = autoModo ? i18n("Assistir agora") : i18n("Dispensar");
        const char *icEsq = autoModo ? NULL : "aj_play";
        const char *icDir = autoModo ? "aj_play" : NULL;
        // Zero hitboxes durante fechamento ou adiamento.
        if ((modo == 1 || modo == 3) && !adiado && contA > 0.99f) {
          ponteiro_alvo(bEsq.x, bEsq.y, bEsq.w, bEsq.h, ponteiroFoco, NULL, idEsq, 0);
          ponteiro_alvo(bDir.x, bDir.y, bDir.w, bDir.h, ponteiroFoco, NULL, idDir, 0);
        }
        glemDesenharBotao(bEsq, rotEsq, icEsq, foco == idEsq, 0, contA);
        glemDesenharBotao(bDir, rotDir, icDir, foco == idDir, 1, contA); }
    }

      gfx_recorte_voltar(clipAnt);
    }
  }

  // Slot separado de aviso curto (preserva E-04/lembrete interativo intacto).
  if (curtoAtivo || curtoAnim > 0.01f) {
    if (curtoAtivo && !player_aberto() && !ilhaDesenhada) {
      ilha_avisar("lembrete-curto", ILHA_ACENTO, "aj_bell-ring", curtoTexto, GLEM_CURTO_MS, 0);
      curtoAtivo = 0; curtoAnim = curtoVel = 0.0f;
    } else if (curtoAnim > 0.01f && curtoTexto[0]) {
      float yBase = ilhaDesenhada ? (GLEM_E04_Y + GLEM_E04_H + 16.0f) : 44.0f;
      glemDesenharAvisoPill(curtoTexto, curtoAnim, yBase, ar, ag, ab);
    }
  }
}
