// Primeira abertura da 2.1. O relógio move a apresentação. Somente uma
// escolha explícita pode gravar o avatar, os ajustes ou a conclusão.
#include "estreia21.h"
#include "estreia21_ajustes.h"
#include "estreia21_biblioteca.h"
#include "estreia21_regra.h"
#include "estreia21_ui.h"
#include "ajustes.h"
#include "avatar_kit.h"
#include "avatar_store.h"
#include "avatar_studio.h"
#include "comecar.h"
#include "companion.h"
#include "companionui.h"
#include "dados.h"
#include "idioma.h"
#include "login.h"
#include "novidades21.h"
#include "okgesto.h"
#include "perfilinfantil.h"
#include "perfis.h"
#include "perfis_ui.h"
#include "perfisedit.h"
#include "perfilsel.h"
#include "sessao.h"
#include "teclado.h"
#include "teclavoltar.h"
#include "tex_cache.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { SEM_FILHO, EDITOR, STUDIO };
enum { PREVIA_PENDENTE, PREVIA_VISIVEL, PREVIA_FALHOU };
enum { PERFIL, AJUSTAR, BIBLIOTECA, CONTROLE };
static struct {
  int habilitada, capa, aberta, atualizacao, tela, filho, convite, pedido;
  int perfil, comPerfil, foco, anterior, linha, botao, manual, passo, repetir;
  int editado, local, inicio, companion, suspenso, previa, temAvatar;
  uint64_t identidade;
  Uint32 agora, entrada, mudanca, elapsed, avisoDesde, ultimaLeitura;
  NvLook3D inicial, proposta;
  char aviso[512];
} m;
static int geracao;
static int filme; // aberto antes da escolha de perfil
static OkGesto okPreso, voltarPreso;
static void acionar(int foco);
static void focarAlvo(int i, int g);
static void ativarAlvo(int i, int g);

static void invalidarAlvos(void) {
  geracao = geracao == INT_MAX ? 1 : geracao + 1;
}
static int bloqueado(void) {
  return m.aberta && (perfil_infantil_ativo() || perfil_ajustes_travados(m.perfil));
}
static int mesmaIdentidade(void) {
  return m.aberta && perfis_ativo() == m.perfil && perfis_identidade_atual(m.identidade) &&
         !perfis_precisa_escolher() && (!m.comPerfil || perfis_item_ativo());
}
static int valida(void) { return m.aberta && sessao_logada() && mesmaIdentidade(); }

static int lista(void) {
  return m.tela == E21_MIGRANDO ? 0 : m.tela == E21_AJUSTES || m.tela == E21_BIBLIOTECA ? 5 : 4;
}

static int acoes(void) {
  switch (m.tela) {
    case E21_NOVA: return 3;
    case E21_BIBLIOTECA: return 1 + m.repetir;
    // A transformação toca sozinha. Só o avanço manual tem botões.
    case E21_MIGRANDO: return !m.manual ? 0 : m.passo > 0 && m.passo < 8 ? 3 : 2;
    case E21_COMPARAR: return 4;
    default: return 2;
  }
}

static int alvoValido(int i) {
  return i >= 0 && (i < lista() || (i >= E21_BOTOES && i < E21_BOTOES + acoes()));
}

static void foco(int i) {
  if (!alvoValido(i) || m.foco == i) return;
  m.anterior = m.foco;
  m.foco = i;
  if (i >= E21_BOTOES) m.botao = i;
  else m.linha = i;
  m.mudanca = m.agora;
  m.aviso[0] = 0;
}

static void ir(int tela, int i) {
  m.tela = tela;
  m.previa = PREVIA_PENDENTE;
  m.repetir = tela == E21_BIBLIOTECA && e21_biblioteca_estado() == E21_ALERTA;
  m.linha = lista() - 1;
  m.botao = E21_BOTOES;
  m.foco = -1;
  foco(i);
  m.anterior = m.foco;
  m.entrada = m.mudanca = m.agora;
  m.aviso[0] = 0;
  invalidarAlvos();
}

static void avisar(const char *s) {
  snprintf(m.aviso, sizeof m.aviso, "%s", s ? s : "");
  m.avisoDesde = m.agora;
}
static void erro(void) { avisar(i18n("Não foi possível salvar. Tente novamente.")); }

static unsigned ocupados(void) {
  unsigned mascara = 0;
  for (int i = 0; i < perfis_n(); i++) {
    const ContaPerfil *p = perfis_item(i);
    if (p && p->indice > 0 && p->indice <= CONTA_PERFIL_MAX) mascara |= 1u << (p->indice - 1);
  }
  return mascara;
}

static int existe(const char *nome) {
  char *s = dados_ler(nome);
  int sim = s && s[0];
  free(s);
  return sim;
}

void estreia21_iniciar(int habilitar) {
  memset(&m, 0, sizeof m);
  filme = 0;
  m.habilitada = habilitar;
  if (!habilitar) return;
  int anterior = comecar_possuia_dados() || existe(COMECAR_ARQ);
  e21_registro_iniciar(anterior, ocupados(), sessao_logada() ? sessao_usuario() : NULL);
}

int estreia21_habilitada(void) { return m.habilitada; }
int estreia21_aberta(void) { return m.aberta; }
int estreia21_capa(void) { return m.capa && !login_estreia_painel(); }

void estreia21_cancelar(void) {
  int habilitada = m.habilitada;
  if (m.capa) login_estreia_ativar(0);
  if (m.aberta) {
    comecar_cancelar_servico();
    if (m.convite && (companionui_aberta() || companionui_folha_fechando())) companionui_fechar_imediato();
    if (m.filho == EDITOR) perfisedit_fechar();
    if (m.filho == STUDIO) avatar_studio_fechar();
    // O filme de antes do perfil não depende da revisão que espera atrás dele.
    if (novidades21_aberto() && !filme) novidades21_fechar();
    avatar_studio_liberar_previas();
  }
  memset(&m, 0, sizeof m);
  m.habilitada = habilitada;
  invalidarAlvos();
}

void estreia21_liberar(void) {
  estreia21_cancelar();
  novidades21_fechar();
  filme = 0;
  estreia21_ui_liberar();
  m.habilitada = 0;
}

void estreia21_login(Uint32 agora) {
  estreia21_cancelar();
  if (!m.habilitada || !e21_registro_login()) return;
  m.capa = 1;
  m.agora = agora;
  m.inicial = m.proposta = avatar_kit_padrao_3d(1);
  login_estreia_ativar(1);
  ir(E21_NOVA, E21_BOTOES);
}

void estreia21_retorno_login(void) {
  if (estreia21_capa() && !login_concluido() && m.pedido) {
    m.pedido = 0;
    invalidarAlvos();
  }
}

void estreia21_retomar(Uint32 agora) {
  if (!m.suspenso) return;
  m.suspenso = 0;
  m.agora = agora;
  invalidarAlvos();
}

void estreia21_fim_login(void) {
  if (!m.capa) return;
  login_estreia_ativar(0);
  m.capa = 0;
  invalidarAlvos();
}

int estreia21_filme(Uint32 agora) {
  if (!m.habilitada || filme || novidades21_aberto() || !sessao_logada() || !e21_filme_pendente()) return 0;
  // Uma TV só com perfil infantil segue direto, como na revisão.
  if (!perfis_precisa_escolher() && perfil_infantil_ativo()) return 0;
  novidades21_abrir_antes(agora);
  if (!novidades21_aberto()) return 0;
  filme = 1;
  e21_filme_abriu();
  return 1;
}
int estreia21_filme_ativo(void) { return filme && novidades21_aberto(); }
int estreia21_filme_fim(void) {
  if (!filme || novidades21_aberto()) return 0;
  filme = 0;
  if (sessao_logada()) e21_filme_visto();
  return 1;
}

static void revisao(int i) {
  int pendente = m.atualizacao && !m.local && e21_biblioteca_estado() == E21_ALERTA;
  int tela = !m.atualizacao ? E21_CONECTADA : pendente ? E21_PENDENTE : E21_COMPARAR;
  if (pendente && i >= E21_BOTOES) i = E21_BOTOES;
  ir(tela, i);
}

static void animar(int manual) {
  m.manual = manual;
  m.passo = 0;
  m.elapsed = 0;
  ir(E21_MIGRANDO, E21_BOTOES);
}

static void proposta(void) {
  m.temAvatar = avatar_store_existe(m.perfil);
  if (!avatar_store_carregar_3d(m.perfil, &m.inicial)) {
    NvLook antigo;
    m.inicial = avatar_store_carregar_receita(m.perfil, &antigo) ?
        avatar_kit_adaptar_3d(m.perfil, antigo) : avatar_kit_padrao_3d(m.perfil);
  }
  m.proposta = m.inicial;
}

int estreia21_perfil(Uint32 agora) {
  if (!m.habilitada || !sessao_logada() || perfis_precisa_escolher()) return 0;
  if (valida()) return 1;
  int pedido = m.pedido;
  estreia21_cancelar();
  int idx = perfis_ativo();
  if (perfis_n() && !perfis_item_ativo()) return 0;
  if (perfil_infantil_ativo() || perfil_ajustes_travados(idx)) return 0;
  int modo = e21_registro_perfil(sessao_usuario(), idx, ocupados());
  if (!modo) return 0;
  m.perfil = idx;
  m.identidade = perfis_identidade_geracao();
  m.comPerfil = perfis_item_ativo() != NULL;
  m.aberta = 1;
  m.agora = agora;
  m.atualizacao = modo == E21_ATUALIZACAO;
  ajustes_migrar_escopo();
  e21_ajustes_ler();
  m.ultimaLeitura = agora;
  proposta();
  if (m.atualizacao && !ajustes_animacoes_reduzidas()) animar(0);
  else {
    revisao(E21_BOTOES);
    if (!m.atualizacao && pedido > 0 && pedido <= 4) {
      foco(pedido - 1);
      acionar(m.foco);
    }
  }
  return 1;
}

int estreia21_pediu_inicio(void) {
  int v = m.inicio;
  m.inicio = 0;
  return v;
}
int estreia21_pediu_companion(void) {
  int v = m.companion && valida() && !bloqueado();
  m.companion = 0;
  if (v) m.convite = 1;
  return v;
}
int estreia21_companion_ativo(void) {
  return m.convite && companionui_aberta() && valida() && !bloqueado();
}

static const char *nome(void) {
  const ContaPerfil *p = m.aberta ? perfis_item_ativo() : NULL;
  return p && p->nome[0] ? p->nome : i18n("Meu perfil");
}

static int livre(void) {
  return !novidades21_aberto() && !comecar_aberto() && !companionui_aberta() &&
         !companionui_folha_fechando() && !m.companion && !m.suspenso;
}

static int publicarEscolha(void *contexto, const DadosGravacao *receita) {
  (void)contexto;
  return e21_registro_concluir(sessao_usuario(), m.perfil, receita);
}

static void concluir(int usar) {
  if (!valida() || bloqueado()) return;
  // O último OK de Pular (ou Tentar de novo) não é uma escolha de avatar.
  // Nunca troque uma imagem enquanto a TV ainda exibe o fallback anterior.
  if (usar && m.agora - m.entrada < 240u) return;
  if (usar && m.previa != PREVIA_VISIVEL) {
    // Recarregar também descarta uma falha memorizada pelo cache de texturas.
    // O OK de "Tentar de novo" nunca confirma a imagem que ainda vai aparecer.
    if (m.previa == PREVIA_FALHOU) {
      avatar_studio_liberar_previas();
      m.previa = PREVIA_PENDENTE;
      m.entrada = m.agora;
      invalidarAlvos();
    }
    return;
  }
  if (m.atualizacao && !m.local && e21_biblioteca_estado() == E21_ALERTA) {
    revisao(E21_BOTOES);
    return;
  }
  // A trava da sessão protege a verificação de identidade e as gravações.
  // Se uma renovação está publicando o perfil, não bloquear o fio de desenho.
  if (perfis_sessao_tentar(perfis_sessao_geracao()) != 1) { erro(); return; }
  // sessao_logada() adquire a trava dos tokens, sempre antes da de perfil.
  // A geração já identifica logout e troca sem a inversão dessas travas.
  int ok = mesmaIdentidade() && !bloqueado();
  if (ok) ok = usar ? avatar_store_salvar_3d_com(m.perfil, m.proposta, publicarEscolha, NULL) == 0 :
                      publicarEscolha(NULL, NULL);
  perfis_sessao_destravar();
  if (!ok) { erro(); return; }
  if (!m.atualizacao) e21_filme_visto(); // a instalação nova já ofereceu o filme
  dados_sincronizar_logo();
  estreia21_cancelar();
  m.inicio = 1;
}

static void fecharFilho(void) {
  if (m.filho == EDITOR) {
    perfisedit_fechar();
    proposta();
  }
  if (m.filho == STUDIO) {
    avatar_studio_fechar();
    if (!m.atualizacao) proposta();
  }
  m.filho = SEM_FILHO;
  m.previa = PREVIA_PENDENTE;
  m.mudanca = m.agora;
  invalidarAlvos();
}

static void abrirLinha(int i) {
  if (!valida() || bloqueado()) return;
  if (i == PERFIL) {
    if (!m.atualizacao && perfisedit_abrir_ativo()) m.filho = EDITOR;
    else {
      if (m.atualizacao) avatar_studio_abrir_rascunho(nome(), m.proposta, m.agora);
      else avatar_studio_abrir_3d(m.perfil, nome(), m.proposta, m.agora);
      if (!avatar_studio_aberto()) { avisar(i18n("Não foi possível abrir o Studio. Tente de novo.")); return; }
      m.filho = STUDIO;
    }
    invalidarAlvos();
  } else if (i == AJUSTAR || i == BIBLIOTECA) {
    if (i == AJUSTAR) {
      e21_ajustes_ler();
      m.ultimaLeitura = m.agora;
    }
    ir(i == AJUSTAR ? E21_AJUSTES : E21_BIBLIOTECA, 0);
  } else if (i == CONTROLE) {
    m.companion = 1;
    invalidarAlvos();
  }
}

static void avancar(int d) {
  if (m.passo + d > 8) { revisao(E21_BOTOES); return; }
  if (m.passo + d < 0) return;
  m.passo += d;
  foco(d > 0 || !m.passo ? E21_BOTOES : E21_BOTOES + 1);
  invalidarAlvos();
}

static void acionar(int i) {
  if (!alvoValido(i) || !livre() || m.filho) return;
  int b = i - E21_BOTOES;
  if (m.capa) {
    if (!estreia21_capa()) return;
    m.pedido = b < 0 ? i + 1 : 0;
    int destino = b == 1 ? LOGIN_ESTREIA_EMAIL : b == 2 ? LOGIN_ESTREIA_CODIGO : LOGIN_ESTREIA_CELULAR;
    if (login_estreia_abrir(destino)) invalidarAlvos();
    return;
  }
  if (!valida() || bloqueado()) return;
  m.aviso[0] = 0;
  switch (m.tela) {
    case E21_MIGRANDO:
      if (b == 0) avancar(1);
      else if (b == 1 && m.passo) avancar(-1);
      else revisao(E21_BOTOES);
      break;
    case E21_AJUSTES:
      if (b != 1 && !e21_ajustes_prontos()) break;
      if (b < 0) e21_ajustes_passo(i, 1);
      else if (b == 0 && !e21_ajustes_salvar()) {
        if (e21_ajustes_aguardando_conta()) avisar(i18n("Sincronizando…"));
        else erro();
      } else {
        if (b == 1) e21_ajustes_cancelar();
        revisao(AJUSTAR);
      }
      break;
    case E21_BIBLIOTECA:
      if (b == 0) revisao(BIBLIOTECA);
      else if (b == 1 || (i == 0 && e21_biblioteca_estado() == E21_ALERTA)) {
        e21_biblioteca_tentar();
        avisar(i18n(e21_biblioteca_estado() == E21_AGUARDA ? "Sincronizando…" : "Sincronização pendente"));
      } else if (e21_biblioteca_abrir(i)) invalidarAlvos();
      else {
        E21Quadro q = {0};
        e21_biblioteca_linhas(&q);
        avisar(q.linhas[i].estado == E21_OK ? i18n("Já conectado") : q.linhas[i].valor);
      }
      break;
    case E21_PENDENTE:
      if (b < 0) abrirLinha(i);
      else if (!b) {
        e21_biblioteca_tentar();
        avisar(i18n(e21_biblioteca_estado() == E21_AGUARDA ? "Sincronizando…" : "Sincronização pendente"));
      } else { m.local = 1; revisao(E21_BOTOES); }
      break;
    case E21_CONECTADA:
      if (b < 0) abrirLinha(i);
      else if (!b) concluir(0);
      else { novidades21_abrir_nova(m.agora); invalidarAlvos(); }
      break;
    case E21_COMPARAR:
      if (b < 0) abrirLinha(i);
      else if (b < 2) concluir(b == 0);
      else if (b == 2) { novidades21_abrir(m.agora); invalidarAlvos(); }
      else animar(ajustes_animacoes_reduzidas());
      break;
  }
}

static int emCena(void) {
  return (estreia21_capa() || (valida() && !bloqueado())) && livre();
}

static void focarAlvo(int i, int g) {
  if (g == geracao && !m.filho && emCena()) foco(i);
}
static void ativarAlvo(int i, int g) {
  if (g != geracao || m.filho || !emCena() || !alvoValido(i)) return;
  foco(i);
  acionar(i);
}

int estreia21_gesto(const SDL_Event *e) {
  if (!e) return 0;
  if (okgesto_perdeu_foco(e)) {
    if (m.capa || m.aberta) m.suspenso = 1;
    invalidarAlvos();
  }
  if ((e->type == SDL_WINDOWEVENT && (e->window.event == SDL_WINDOWEVENT_FOCUS_GAINED ||
       e->window.event == SDL_WINDOWEVENT_RESTORED || e->window.event == SDL_WINDOWEVENT_SHOWN)) ||
       e->type == SDL_APP_DIDENTERFOREGROUND || e->type == SDL_KEYDOWN) m.suspenso = 0;
  // O filme também pode abrir pelos Ajustes. Sua tecla de saída continua
  // pertencendo a ele mesmo se outra cena receber o próximo KEYDOWN.
  int dono = novidades21_aberto() ? 0 : (m.capa || m.aberta) && emCena() ? geracao : -1;
  int id = okgesto_id(e);
  int tecla = e->type == SDL_KEYDOWN || e->type == SDL_KEYUP;
  if (tecla && e->key.keysym.sym == SDLK_SELECT) id = 1003;
  int ok = okgesto_filtrar_id(&okPreso, e, id, dono, dono);
  int voltar = 0;
  if (tecla && nv_tecla_voltar(e)) {
    SDL_Keycode k = e->key.keysym.sym;
    voltar = (int)e->key.keysym.scancode;
    if (!voltar) voltar = 2000 + (k == SDLK_ESCAPE ? 0 : k == SDLK_AC_BACK ? 1 : k == SDLK_BACKSPACE ? 2 : 3);
  }
  int preso = okgesto_filtrar_id(&voltarPreso, e, voltar, dono, dono);
  if (dono >= 0 && voltar && e->type == SDL_KEYDOWN && teclado_aberto() &&
      (e->key.keysym.sym == SDLK_BACKSPACE || e->key.keysym.sym == SDLK_DELETE)) return 0;
  return ok || preso;
}

static int voltar(void) {
  switch (m.tela) {
    case E21_NOVA:
      if (m.foco == E21_BOTOES) return 0;
      foco(E21_BOTOES);
      break;
    case E21_MIGRANDO: revisao(E21_BOTOES); break;
    case E21_AJUSTES: e21_ajustes_cancelar(); revisao(AJUSTAR); break;
    case E21_BIBLIOTECA: revisao(BIBLIOTECA); break;
    case E21_COMPARAR:
      // A tecla Voltar nunca aceita uma foto nova.
      if (m.foco == E21_BOTOES + 1) concluir(0);
      else foco(E21_BOTOES + 1);
      break;
    case E21_PENDENTE:
      if (m.foco == E21_BOTOES + 1) { m.local = 1; revisao(E21_BOTOES + 1); }
      else foco(E21_BOTOES + 1);
      break;
    case E21_CONECTADA:
      if (m.foco == E21_BOTOES) concluir(0);
      else foco(E21_BOTOES);
      break;
  }
  return 1;
}

int estreia21_evento(const SDL_Event *e) {
  if (!e || (!m.aberta && !estreia21_capa())) return 0;
  if (!emCena()) return 1;
  if (m.filho == EDITOR) {
    perfisedit_evento(e);
    if (!perfisedit_aberto()) fecharFilho();
    return 1;
  }
  if (m.filho == STUDIO) {
    int r = avatar_studio_evento(e);
    if (r > 0 && m.atualizacao && avatar_studio_resultado_3d(&m.proposta)) {
      m.editado = 1;
    }
    if (r || !avatar_studio_aberto()) fecharFilho();
    return 1;
  }
  if (e->type != SDL_KEYDOWN) return 1;
  SDL_Keycode k = e->key.keysym.sym;
  int ok = okgesto_tecla_ok(k) || k == SDLK_SELECT;
  if (e->key.repeat && k != SDLK_UP && k != SDLK_DOWN && k != SDLK_LEFT && k != SDLK_RIGHT) return 1;
  if (nv_tecla_voltar(e)) return voltar();
  if (m.tela == E21_COMPARAR && k == SDLK_v) { animar(ajustes_animacoes_reduzidas()); return 1; }
  if (ok) acionar(m.foco);
  else if (k == SDLK_UP && lista()) {
    if (m.foco >= E21_BOTOES) foco(m.linha);
    else if (m.foco > 0) foco(m.foco - 1);
  } else if (k == SDLK_DOWN && lista()) {
    if (m.foco < E21_BOTOES) foco(m.foco + 1 < lista() ? m.foco + 1 : m.botao);
  } else if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    if (m.foco >= E21_BOTOES) {
      if (m.foco + d >= E21_BOTOES && m.foco + d < E21_BOTOES + acoes()) foco(m.foco + d);
    } else if (m.tela == E21_AJUSTES) {
      if (e21_ajustes_prontos()) { m.aviso[0] = 0; e21_ajustes_passo(m.foco, d); }
    }
    else if (d > 0 && !e->key.repeat) acionar(m.foco);
    else if (d < 0) foco(m.botao);
  }
  return 1;
}

void estreia21_atualizar(float dt, Uint32 agora) {
  if (!m.aberta && !m.capa) return;
  Uint32 passo = agora - m.agora;
  m.agora = agora;
  if (m.aberta && (!valida() || bloqueado())) { estreia21_cancelar(); return; }
  if (m.convite && !companionui_aberta() && !companionui_folha_fechando()) m.convite = 0;
  if (m.pedido) estreia21_retorno_login();
  if (!emCena()) return;
  if (m.filho == EDITOR) {
    perfisedit_atualizar(dt, agora);
    if (!perfisedit_aberto()) fecharFilho();
    return;
  }
  if (m.filho == STUDIO) {
    avatar_studio_atualizar(dt, agora);
    if (!avatar_studio_aberto()) fecharFilho();
    return;
  }
  if (m.aberta && !e21_ajustes_prontos() && agora - m.ultimaLeitura >= 200u) {
    m.ultimaLeitura = agora;
    ajustes_migrar_escopo();
    e21_ajustes_ler();
  }
  if (m.aviso[0] && agora - m.avisoDesde > 4800u) m.aviso[0] = 0;
  if (m.tela == E21_BIBLIOTECA && m.repetir != (e21_biblioteca_estado() == E21_ALERTA)) {
    m.repetir = !m.repetir;
    if (!m.repetir && m.foco == E21_BOTOES + 1) foco(E21_BOTOES);
    if (!m.repetir) m.botao = E21_BOTOES;
    invalidarAlvos();
  }
  if (m.tela == E21_MIGRANDO && !m.manual) {
    if (ajustes_animacoes_reduzidas()) { revisao(E21_BOTOES); return; }
    // Uma suspensão ou a montagem inicial de uma textura não deve comer
    // o filme inteiro.
    m.elapsed += passo < 250u ? passo : 250u;
    while (m.passo < 8 && m.elapsed >= e21_instante(m.passo)) m.passo++;
    if (m.elapsed >= E21_DURACAO) revisao(E21_BOTOES);
  } else if (m.tela == E21_COMPARAR || m.tela == E21_PENDENTE) {
    int estado = e21_biblioteca_estado();
    if (estado == E21_OK) m.local = 0;
    if ((m.tela == E21_PENDENTE && estado == E21_OK) ||
        (m.tela == E21_COMPARAR && !m.local && estado == E21_ALERTA))
      revisao(m.foco < E21_BOTOES ? m.foco : E21_BOTOES);
  }
}

// A passagem de luz desenha faixas recortadas. Consultar a foto uma vez
// no quadro evita buscas repetidas no cache e mantém a mesma imagem nas faixas.
static struct { GLuint tex; int buscou, opaca; float aspecto; } foto;
static void anterior(GfxRect r, float a) {
  if (!foto.buscou) {
    foto.buscou = 1;
    foto.tex = avatar_store_textura(m.perfil);
    const ContaPerfil *p = perfis_item_ativo();
    if (!foto.tex && p && p->avatarUrl[0]) {
      foto.tex = tex_obter_larg_qualquer(p->avatarUrl, AVATAR_KIT_LADO);
      foto.opaca = tex_opaca(p->avatarUrl);
      foto.aspecto = tex_aspecto(p->avatarUrl);
    }
  }
  if (foto.tex) perfis_ui_foto(r, foto.tex, foto.aspecto, foto.opaca, a);
  else perfilsel_inicial_ativa(r.x, r.y, r.w, a);
}

static int previaPerfil(void) {
  if (m.tela != E21_CONECTADA || m.temAvatar) return 0;
  const ContaPerfil *p = perfis_item_ativo();
  return !p || !p->avatarUrl[0];
}

static void imagem(int tipo, GfxRect r, float a, int expressao) {
  if (tipo == E21_QR) { if (estreia21_capa()) login_estreia_qr(r, a); return; }
  if (tipo == E21_ANTERIOR) { anterior(r, a); return; }
  if (tipo != E21_NOVO) return;
  if (m.tela == E21_CONECTADA && !previaPerfil()) { anterior(r, a); return; }
  NvLook3D escolha = m.tela == E21_MIGRANDO ? m.inicial : m.proposta;
  if ((unsigned)expressao >= 3) expressao = AVATAR_3D_REPOUSO;
  if (m.tela != E21_MIGRANDO) {
    expressao = AVATAR_3D_REPOUSO;
    if (!ajustes_animacoes_reduzidas() && m.foco == PERFIL && escolha.gesture) {
      Uint32 t = (m.agora - m.mudanca);
      if (t >= 180 && t < 960) expressao = t < 440 && escolha.gesture > 1 ?
          AVATAR_3D_PISCADA : AVATAR_3D_SORRISO;
    }
  }
  GLuint tex = avatar_studio_previa_3d(escolha, expressao);
  if (!tex && expressao != AVATAR_3D_REPOUSO)
    tex = avatar_studio_previa_3d(escolha, AVATAR_3D_REPOUSO);
  if (tex) perfis_ui_foto(r, tex, 1, 0, a);
  else if (m.aberta) anterior(r, a);
  else perfis_ui_icone(r, "aj_smile", NV_C_TEXT_PRIMARY, a);
}

static E21Linha celular(int curto, int pareado) {
  int carregando = m.aberta && companion_carregando_dispositivos() && !pareado;
  const char *valor = bloqueado() ? i18n("Em pausa no perfil infantil") :
      pareado ? i18n("Pareado") : carregando ? i18n("Carregando…") :
      i18n(curto ? "Parear depois" : "Usar o celular como controle da TV");
  int e = pareado ? E21_OK : carregando ? E21_AGUARDA : curto ? E21_NEUTRO : E21_NORMAL;
  return (E21Linha){"Nuvio Companion", valor, "aj_smartphone", e};
}
static void botao(E21Quadro *q, const char *texto, const char *icone, int largura) {
  if (q->nBotoes < 4) q->botoes[q->nBotoes++] = (E21Botao){i18n(texto), icone, largura};
}

static void migracao(E21Quadro *q, char *apoio, size_t tam) {
  q->titulo = i18n("Tudo do seu jeito.");
  if (m.manual) snprintf(apoio, tam, i18n("%s, confira seu avatar e seus ajustes."), q->nome);
  else if (m.elapsed >= 3060u)
    snprintf(apoio, tam, "%s", i18n("Agora, vamos conferir seus ajustes e sua biblioteca."));
  else if (m.editado) snprintf(apoio, tam, "%s", i18n("Reveja a transformação original. Sua edição continua disponível."));
  else snprintf(apoio, tam, i18n("%s, seu avatar está ganhando um novo visual."), q->nome);
  q->apoio = apoio;
  q->linhas[0] = (E21Linha){i18n("Avatar"), i18n("Prévia do Studio"), "aj_smile", E21_OK};
  e21_ajustes_previa(q, 1);
  q->linhas[6] = e21_biblioteca_resumo(1, m.local, 1);
  q->linhas[7] = celular(1, q->pareado);
  q->nLinhas = 8;
  q->etapa = m.passo;
  q->progresso = m.manual ? m.passo / 8.f : (float)m.elapsed / E21_DURACAO;
  q->manual = m.manual;
  if (m.manual) {
    botao(q, m.passo == 8 ? "Concluir" : "Avançar", m.passo == 8 ? "aj_check" : "aj_arrow-right", 202);
    if (m.passo) botao(q, "Voltar", "aj_arrow-left", 166);
    if (m.passo < 8) botao(q, "Fechar", NULL, 155);
  }
}

static void quadro(E21Quadro *q) {
  static char item[384], apoio[640];
  *q = (E21Quadro){
    .tela = m.tela, .atualizacao = m.atualizacao, .foco = m.foco, .focoAnterior = m.anterior,
    .reduzido = m.tela != E21_AJUSTES && ajustes_animacoes_reduzidas(), .agora = m.agora,
    .tempoTela = m.agora - m.entrada, .tempoFoco = m.agora - m.mudanca,
    .nome = nome(), .erro = m.aviso, .editado = m.editado, .conectado = m.aberta,
    .previaPerfil = previaPerfil(), .semPrevia = m.previa == PREVIA_FALHOU,
    .pareado = m.aberta && companion_tem_vinculo(), .infantil = m.aberta && perfil_infantil_ativo(),
    .imagem = imagem, .focar = focarAlvo, .ativar = ativarAlvo, .geracao = geracao,
    .selo = m.atualizacao ? i18n("Atualização   ·   2.1") : m.aberta ? i18n("Conta conectada") : ""
  };
  if (m.tela == E21_MIGRANDO) { migracao(q, apoio, sizeof apoio); return; }
  e21_ajustes_previa(q, m.tela == E21_AJUSTES ? 0 : -1);
  if (m.tela == E21_AJUSTES) {
    q->titulo = i18n(m.atualizacao ? "Seus ajustes" : "Ajustes desta TV");
    q->apoio = i18n(e21_ajustes_prontos() ? "Use as setas para ajustar. Confirme em Salvar ajustes." : "Carregando…");
    botao(q, "Salvar ajustes", "aj_check", 248);
    botao(q, "Cancelar", NULL, 166);
    return;
  }
  if (m.tela == E21_BIBLIOTECA) {
    e21_biblioteca_linhas(q);
    q->titulo = i18n(m.atualizacao ? "Biblioteca e histórico" : "Catálogo e histórico");
    q->apoio = e21_biblioteca_estado() == E21_ALERTA ?
        i18n("A sincronização está pendente. Tente de novo ou continue nesta TV.") :
        i18n(m.atualizacao ? "Confira suas conexões. Suas listas continuam no perfil." :
            "Conecte só os serviços que quiser usar. Você pode voltar depois.");
    botao(q, "Concluir", "aj_check", 189);
    if (m.repetir) botao(q, "Tentar de novo", "aj_refresh-cw", 258);
    return;
  }
  snprintf(item, sizeof item, "%s   ·   %s", q->nome, m.atualizacao ?
      i18n(m.editado ? "Editar sua escolha" : "Personalizar o novo avatar") : i18n("Personalizar"));
  q->linhas[0] = (E21Linha){i18n(m.atualizacao ? "Perfis e avatares" :
                             m.aberta && !perfis_item_ativo() ? "Avatar" : "Nome e avatar"),
                             item, "aj_smile", m.atualizacao ? E21_OK : E21_NORMAL};
  q->linhas[1] = (E21Linha){i18n(m.atualizacao ? "Ajustes da TV" : "Áudio, legendas e aparência"),
                             e21_ajustes_resumo(), "aj_sliders-horizontal",
                             !m.atualizacao ? E21_NORMAL : e21_ajustes_confirmados() ? E21_OK : E21_ALERTA};
  q->linhas[2] = e21_biblioteca_resumo(m.atualizacao, m.local, 0);
  q->linhas[3] = celular(0, q->pareado);
  q->nLinhas = 4;
  if (m.tela == E21_NOVA) {
    LoginEstreia dados = login_estreia_dados();
    q->codigo = dados.codigo;
    q->statusQR = dados.status;
    q->qr = dados.qr;
    q->titulo = i18n("Boas-vindas ao Nuvio.");
    q->apoio = i18n("Entre pelo celular, com e-mail ou com um código.");
    q->nota = i18n("Você pode configurar tudo isso depois em Ajustes.");
    botao(q, "Entrar com o celular", "aj_smartphone", 311);
    botao(q, "Usar e-mail", "aj_mail", 212);
    botao(q, "Usar código", "aj_hash", 216);
  } else if (m.tela == E21_CONECTADA) {
    q->titulo = i18n("Sua conta está na TV.");
    q->apoio = i18n("Revise o que quiser ou vá direto ao Início.");
    q->nota = i18n("Você pode mudar essas opções depois em Ajustes.");
    botao(q, "Ir ao Início", "aj_house", 212);
    botao(q, "Conhecer a 2.1", "aj_sparkles", 254);
  } else if (m.tela == E21_PENDENTE) {
    q->titulo = i18n("Falta sincronizar.");
    q->apoio = i18n("A sincronização está pendente. Tente de novo ou continue nesta TV.");
    q->nota = i18n("Você poderá sincronizar mais tarde.");
    botao(q, "Tentar de novo", "aj_refresh-cw", 258);
    botao(q, "Usar a cópia local", NULL, 252);
  } else {
    q->titulo = i18n("Seu Nuvio foi atualizado.");
    snprintf(apoio, sizeof apoio, i18n("%s, escolha o avatar que quer usar neste perfil."), q->nome);
    q->apoio = apoio;
    q->nota = i18n(m.local ? "Usando a cópia local. A sincronização continua pendente." :
                            "A escolha do avatar vale só para este perfil.");
    if (q->semPrevia) {
      if (!m.aviso[0]) q->erro = i18n("Não foi possível abrir o Studio. Tente de novo.");
      botao(q, "Tentar de novo", "aj_refresh-cw", 276);
    } else botao(q, "Usar novo avatar", "aj_check", 276);
    botao(q, "Manter o anterior", NULL, 242);
    botao(q, "Novidades da 2.1", "aj_sparkles", 269);
    botao(q, q->reduzido ? "Rever etapas" : "Rever migração", "aj_rotate-ccw", 254);
  }
}

#ifdef AJUSTES_TESTE
void estreia21_quadro_teste(E21Quadro *q) { quadro(q); }
#endif

void estreia21_desenhar(Uint32 agora) {
  if (!estreia21_capa() && !valida()) return;
  if (m.filho == STUDIO) { avatar_studio_desenhar(agora); return; }
  if (m.filho == EDITOR && perfisedit_em_studio()) { perfisedit_desenhar(agora); return; }
  E21Quadro q;
  memset(&foto, 0, sizeof foto);
  // Verificar o quadro neutro antes de definir o botão e o rótulo da proposta.
  // A mesma textura é reutilizada no desenho, inclusive no modo reduzido.
  if (m.tela == E21_COMPARAR || m.tela == E21_PENDENTE) {
    m.previa = avatar_studio_previa_3d(m.proposta, AVATAR_3D_REPOUSO) ?
        PREVIA_VISIVEL : PREVIA_FALHOU;
  }
  quadro(&q);
  estreia21_ui_desenhar(&q);
  if (m.filho == EDITOR) perfisedit_desenhar(agora);
}
