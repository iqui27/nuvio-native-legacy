// COMEÇAR [spec] (Fluxo 00, Lote 3). Ver comecar.h.
//
// GEOMETRIA FIXA: as 21 pranchas do Pencil em px de 1920x1080, como o login
// [spec]. Os textos usam os papeis NV_TXT_* e as cores os tokens NV_*.
//
// O FOCO E GEOMETRICO E SEM VOLTA: cada passo monta uma lista de retangulos
// (montar) e CIMA/BAIXO/ESQUERDA/DIREITA vao para o mais proximo na direcao;
// sem vizinho, o foco fica. O desenho, o foco por teclado e os alvos do
// ponteiro usam a mesma lista.
#include "comecar.h"
#include "comecarregra.h"
#include "ajustes.h"
#include "iptvfontes.h"
#include "jellyfin.h"
#include "plex.h"
#include "srvsetup.h"
#include "anim.h"
#include "teclavoltar.h"
#include "okgesto.h"
#include "dados.h"
#include "gfx.h"
#include "sdlcompat.h"
#include "idioma.h"
#include "importarfluxo.h"
#include "celbotao.h"
#include "celular.h"
#include "layout.h"
#include "fluxo00_ui.h"
#include "login.h"
#include "boot.h"
#include "avatar_store.h"
#include "catalogo.h"
#include "colecoes.h"
#include "descoberta.h"
#include "addons.h"
#include "idiomacod.h"
#include "linguas.h"
#include "nv_tokens.h"
#include "perfilinfantil.h"
#include "perfis.h"
#include "tex_cache.h"
#include "ponteiro.h"
#include "progresso.h"
#include "salvos.h"
#include "simkl.h"
#include "simklauth.h"
#include "teclado.h"
#include "text.h"
#include "trakt.h"
#include "traktauth.h"
#include "tela21.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef AJUSTES_TESTE
// Medidas do desenho para tests/comecar_regras.c (as matrizes nav21 da base):
// limites de pintura, retangulo da mini Home e o passo das linhas do resumo.
static int cmTLimites, cmTFora, cmTLinhas;
static GfxRect cmTForaR, cmTMini;
static float cmTLinhaY[8];
static void cm_teste_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  float k = gfx_escala_tela_txt();
  if (cmTLimites && ca > 0 && (r.w <= 0 || r.h <= 0 || r.x * k < -.01f || r.y * k < -.01f ||
                               (r.x + r.w) * k > NV_LAYOUT_REAL_W + .01f || (r.y + r.h) * k > NV_LAYOUT_REAL_H + .01f)) {
    if (!cmTFora) cmTForaR = (GfxRect){ r.x * k, r.y * k, r.w * k, r.h * k };
    cmTFora++;
  }
  gfx_cor(r, raio, cr, cg, cb, ca);
}
#define gfx_cor cm_teste_cor
#define CM_TESTE_MINI(r) (cmTMini = (r))
#define CM_TESTE_LINHA(y) do { if (cmTLinhas < 8) cmTLinhaY[cmTLinhas++] = (y) * gfx_escala_tela_txt(); } while (0)
// Caixas dos textos do painel do Stremio (largura e altura efetivas, ja com o
// corte): o teste confere que cabem na tela e no painel e nao se sobrepoem.
static int cmTCaixas, cmTCorte;
static GfxRect cmTCaixaR[16];
static const char *cmTCaixaN[16];
#define CM_TESTE_CAIXAS() (cmTCaixas = cmTCorte = 0)
#define CM_TESTE_CAIXA(n, x, y, w, h) do { float k_ = gfx_escala_tela_txt(); if (cmTCaixas < 16) { \
    cmTCaixaN[cmTCaixas] = (n); cmTCaixaR[cmTCaixas++] = (GfxRect){ (x) * k_, (y) * k_, (w) * k_, (h) * k_ }; } } while (0)
#define CM_TESTE_CORTE() (cmTCorte++)
#else
#define CM_TESTE_CAIXAS() ((void)0)
#define CM_TESTE_CAIXA(n, x, y, w, h) ((void)0)
#define CM_TESTE_CORTE() ((void)0)
#define CM_TESTE_MINI(r) ((void)0)
#define CM_TESTE_LINHA(y) ((void)0)
#endif

#define PASSOS            4
#define MAX_ITENS        20
// Pranchas em 1920x1080; a 90% a camada tem 2133x1200: margem no mesmo pixel, o que
// encosta a direita ou embaixo continua encostando.
#define CM_K            gfx_escala_tela_txt()
#define CM_W            (NV_LAYOUT_REAL_W / CM_K)
#define CM_H            (NV_LAYOUT_REAL_H / CM_K)
#define CM_PE(y)        (CM_H - (1080.0f - (y)) / CM_K)   // ancora na borda de baixo
#define CM_X            (120.0f / CM_K) // margem das pranchas
// Camada Shade das pranchas ($bg-neutral sobre os veus e a vinheta). O Pencil
// nao exporta a opacidade: 0,54 e o ajuste linear ref = (1 - a) * veus + a * bg
// em regioes so de fundo da a3a55 (ganho 0,465 nos tres canais).
#define CM_SHADE         0.54f
#define CM_FIM         (CM_W - CM_X) // borda direita do conteudo
#define CM_TXT(P) F00_TXT(P)
#define CM_ROW F00_TXT(ROW)
// Caixa de uma linha: o "auto" do Pencil (corpo x 1,2109375), como no login.
#define CM_LEAD 1.2109375f
#define CM_CAIXA(P) ((float)NV_TXT_##P##_SIZE * CM_LEAD)
#define CM_CAIXA_ROW ((float)NV_TXT_ROW_SIZE * CM_LEAD)
#define CM_STATUS_H 42.0f      // linha de status: icone 26 + rotulo body-l-strong

// Ids de foco. Os de campo valem dentro do passo; os botoes valem em todos.
enum { I_NOME = 0, I_COR0 = 1, I_INFANTIL = 7, I_IDIOMA = 8 };       // passo 1
// passo 2: as tres contas moram um passo adiante, dentro de "Suas contas"
enum { I_STREMIO = 0, I_AIO, I_NUVIO, I_ZERO, I_CONTAS, I_SERVIDORES, I_AOVIVO };
enum { I_TRAKT = 0, I_SIMKL, I_TV, I_CH_CW, I_CH_SALVA, I_CH_HIST }; // passo 3
enum { B_VOLTAR = 100, B_PRINC, B_SEC, B_PULAR };

typedef struct { int id; GfxRect r; } Item;

static int   aberto, passo, foco = B_PRINC, pedido, esperaTeclado, decidido, temDados;
static int   focoAnterior[PASSOS];
static float entrada, pagina, tempoPasso, focoAnim[B_PULAR + 1];
static int passoAnterior = -1, sentido, lendoAnterior, fechouBack;
static float tempoSaida;
static GfxMini fotoPasso;
static int fotoValida;
static int cm_spec(void);
// Passo 2 (O17): `contas` = na subtela; `soContas` = a ultima troca foi so entre
// as duas (a barra do topo nao reenche); `filho` = a camada aberta por cima.
enum { FILHO_NADA = 0, FILHO_SERVIDOR, FILHO_TV };
enum { TROUXE_STREMIO = 1, TROUXE_AIO = 2 };
static int contas, soContas, chaveAnterior, filho, trouxe, temServidor, temTv;
static int semVaga;   // a folha de TV nao abriu (limite de contas): a linha avisa
static Uint32 conexoesEm;
static int chave_pagina(void) { return passo + 1 + (passo == 1 && contas ? PASSOS : 0); }

// Os seis presets usam as camadas locais do Studio. A receita só muda ao
// concluir o assistente depois de uma escolha explícita no mesmo perfil.
static struct {
  GLuint tex[COMECAR_CORES];
  unsigned ctx;
  int tentou, primeiro, perfil, escolheu;
  uint64_t identidade;
} rostos;

static void soltarRostos(void) {
  if (rostos.tentou && rostos.ctx == gfx_ctx_geracao()) {
    for (int i = 0; i < COMECAR_CORES; i++)
      if (rostos.tex[i]) gfx_tex_rgba_destruir(rostos.tex[i]);
  }
  memset(rostos.tex, 0, sizeof rostos.tex);
  rostos.tentou = 0;
}

// Uma miniatura por quadro durante a entrada. Evita decodificar as seis
// composições no primeiro desenho e nunca lê o disco em repouso.
static void prepararRosto(int escolhido) {
  if (!avatar_kit_dir_atual()[0]) return;
  unsigned ctx = gfx_ctx_geracao();
  if (!ctx) return;
  if (rostos.ctx != ctx) { soltarRostos(); rostos.ctx = ctx; }
  if (rostos.tentou >= COMECAR_CORES) return;
  if (!rostos.tentou) rostos.primeiro = escolhido;
  int i = (rostos.primeiro + rostos.tentou++) % COMECAR_CORES;
  SDL_Surface *foto = avatar_kit_compor(NULL, avatar_kit_exemplo(i));
  if (!foto) return;
  SDL_Surface *mini = nv_superficie(0, 224, 224, 32, foto->format->format);
  if (mini) {
    SDL_SetSurfaceBlendMode(foto, SDL_BLENDMODE_NONE);
    if (!SDL_BlitScaled(foto, NULL, mini, NULL) && mini->pitch == mini->w * 4)
      rostos.tex[i] = gfx_tex_rgba_criar(mini->w, mini->h, mini->pixels);
    SDL_FreeSurface(mini);
  }
  SDL_FreeSurface(foto);
}
static char  ultimoCodigo[24], ultimoLink[200];
// O QR e o codigo do Stremio so valem na espera ativa: na saida dela (erro,
// cancelado, pronto) o cache e a textura somem, e nenhum painel desenha um
// codigo morto nem "Esperando o celular".
static void soltar_codigo_stremio(void) {
  if (ultimoCodigo[0] || ultimoLink[0]) celb_qr_soltar();
  ultimoCodigo[0] = ultimoLink[0] = 0;
}
static int codigo_stremio_ativo(void) {
  if (importarfluxo_fonte() != IMPF_STREMIO || importarfluxo_estado() != IMPF_ESPERA) {
    soltar_codigo_stremio();
    return 0;
  }
  if (!importarfluxo_codigo()[0] && ultimoCodigo[0]) celb_qr_soltar();   // tentativa nova, codigo ainda nao veio
  snprintf(ultimoCodigo, sizeof ultimoCodigo, "%s", importarfluxo_codigo());
  snprintf(ultimoLink, sizeof ultimoLink, "%s", importarfluxo_link());
  return ultimoCodigo[0] != 0;
}
static ComecarSalvo dados;   // o que a pessoa esta preenchendo (so vai ao disco no fim)
static ComecarSalvo antes;   // o que ja estava gravado quando a tela abriu

// Cores de identidade do perfil; nunca marcam foco.
static const unsigned CORES[COMECAR_CORES] = {
  NV_C_PROFILE_1, NV_C_PROFILE_2, NV_C_PROFILE_3, NV_C_PROFILE_4, NV_C_PROFILE_5, NV_C_PROFILE_6
};

// ------------------------------------------------------------- estado vivo
// Um item da mini Home (a fileira real de Continuar assistindo).
typedef struct { const char *titulo, *img, *meta; int temporada, episodio, restanteMin; } CmMini;

#ifdef AJUSTES_TESTE
static ComecarTeste cmT;
static int cmTAtivo;
#define CM_T(campo, real) (cmTAtivo ? (cmT.campo) : (real))
void comecar_teste_estado(const ComecarTeste *t) {
  cmTAtivo = t != NULL;
  if (t) cmT = *t;
}
void comecar_teste_nome(const char *nome) { snprintf(dados.nome, sizeof dados.nome, "%s", nome ? nome : ""); }
#else
#define CM_T(campo, real) (real)
#endif

static int cmTrakt(void) { return CM_T(traktLigado, trakt_ativo()); }
static int cmSimkl(void) { return CM_T(simklLigado, simkl_ativo()); }
static TraEstado cmTraEstado(void) { return CM_T(traEstado, traktauth_estado()); }
static SmkEstado cmSmkEstado(void) { return CM_T(smkEstado, simklauth_estado()); }
static const char *cmTraCodigo(void) { return CM_T(traCodigo, traktauth_codigo()); }
static const char *cmTraUrl(void) { return CM_T(traUrl, traktauth_url()); }
static const char *cmSmkCodigo(void) { return CM_T(smkCodigo, simklauth_codigo()); }
static const char *cmSmkUrl(void) { return CM_T(smkUrl, simklauth_url()); }
// O que entrou (so o tipo: nunca endereco, usuario ou nome de servidor).
static int cmServidores(void) {
  return CM_T(servidores, (plex_conectado() ? 1 : 0) | (jellyfin_conectado() ? 2 : 0) | (emby_conectado() ? 4 : 0));
}
static int tvReais(void) {
  IptvConta cs[IPTV_MAX_CONTAS];
  int n = iptv_contas(cs, IPTV_MAX_CONTAS), i, m = 0;
  for (i = 0; i < n; i++)
    if (cs[i].tipo >= IPTV_XTREAM && cs[i].tipo <= IPTV_STALKER) m |= 1 << (cs[i].tipo - IPTV_XTREAM);
  return m;
}
// Relida a cada meio segundo e na volta de um destino, nao a cada quadro.
static void ler_conexoes(int agoraJa) {
  int s, t;
  if (!agoraJa && conexoesEm && SDL_GetTicks() - conexoesEm < 500) return;
  conexoesEm = SDL_GetTicks() | 1;
  s = cmServidores();
  t = CM_T(tvListas, tvReais());
  if (s != temServidor || t != temTv) fotoValida = 0;
  temServidor = s;
  temTv = t;
}
static int conectou(void) { return trouxe || temServidor || temTv; }
// "Jellyfin conectado" na linha; vazio = nada entrou por ela.
static const char *feito_linha(int id, char *buf, size_t tam) {
  static const char *const SRV[3] = { "Plex", "Jellyfin", "Emby" }, *const TV[3] = { "Xtream", "M3U", "Stalker" },
                           *const CONTA[2] = { "Stremio", "AIOManager" };
  const char *const *nomes = id == I_SERVIDORES ? SRV : id == I_AOVIVO ? TV : CONTA;
  int m = id == I_SERVIDORES ? temServidor : id == I_AOVIVO ? temTv : id == I_CONTAS ? trouxe : 0, i;
  int q = id == I_CONTAS ? 2 : 3;   // CONTA so tem 2: um bit a mais leria fora do array
  char lista[64] = "";
  buf[0] = 0;
  if (id == I_AOVIVO && semVaga) return buf;
  for (i = 0; i < q; i++)
    if (m & (1 << i)) snprintf(lista + strlen(lista), sizeof lista - strlen(lista), "%s%s", lista[0] ? " · " : "", nomes[i]);
  if (lista[0]) snprintf(buf, tam, i18n("%s conectado"), lista);
  return buf;
}
static int cmAddons(void) { return CM_T(addons, addons_n()); }
static int cmColecoes(void) { return CM_T(colecoes, col_n()); }
static int cmSalvos(void) { return CM_T(salvos, salvos_n()); }
static int cmPularAbertura(void) { return CM_T(pularAbertura, ajustes_pular_abertura()); }
static int cmTravado(void) {
  const ContaPerfil *p = perfis_item_ativo();
  return CM_T(infantilTravado, p && perfis_acesso_protegido(p));
}
static int cmInfantil(void) { return CM_T(infantil, perfil_infantil_ativo()); }
static void cmInfantilTrocar(void) {
#ifdef AJUSTES_TESTE
  if (cmTAtivo) { cmT.infantil = !cmT.infantil; return; }
#endif
  perfil_infantil_definir(perfis_ativo(), !perfil_infantil_ativo());
}
// As linhas do passo 2: as quatro tarefas (sem TV ao vivo no perfil infantil) ou as contas.
static int linhas_passo1(int *ids) {
  int n = 0;
  if (contas) { ids[n++] = I_STREMIO; ids[n++] = I_AIO; ids[n++] = I_NUVIO; return n; }
  ids[n++] = I_CONTAS;
  ids[n++] = I_SERVIDORES;
  if (!cmInfantil()) ids[n++] = I_AOVIVO;
  ids[n++] = I_ZERO;
  return n;
}
static int cmVistos(void) {
  static int vistos;
  static Uint32 contado;
#ifdef AJUSTES_TESTE
  if (cmTAtivo) return cmT.vistos;
#endif
  if (!contado || SDL_GetTicks() - contado > 1000) {   // o import segue chegando: reconta a cada segundo
    contado = SDL_GetTicks() | 1;
    vistos = 0;
    for (int k = 0; k < cat_n(); k++) vistos += cat_visto(cat_item(k)) != 0;
  }
  return vistos;
}
static int cmMini(CmMini *m, int max) {
  static CatItem cw[8];   // com folga para os adiados
  int n, i, k = 0;
#ifdef AJUSTES_TESTE
  if (cmTAtivo) {
    for (i = 0; i < cmT.miniN && i < max; i++)
      m[i] = (CmMini){ cmT.mini[i].titulo, cmT.mini[i].img, "", cmT.mini[i].temporada,
                       cmT.mini[i].episodio, cmT.mini[i].restanteMin };
    return i;
  }
#endif
  n = cat_copiar_fileira("continue_watching", cw, 8, NULL);
  if (max > 4) max = 4;
  for (i = 0; i < n && k < max; i++) {
    if (prog_adiado_vence_em(cw[i].imdb, cw[i].tipo, cw[i].retomadoMs, cw[i].progresso)) continue;
    m[k++] = (CmMini){ cw[i].titulo, cw[i].backdrop[0] ? cw[i].backdrop : cw[i].poster, cw[i].meta,
                     cw[i].temporada, cw[i].episodio, cw[i].restanteMin };
  }
  return k;
}

int comecar_aberto(void) { return aberto; }
// Ainda pintando: aberto ou esmaecendo por cima do app (T21_EXIT_MS).
int comecar_visivel(void) { return aberto || entrada >= 0.002f; }
int comecar_passo(void) { return passo; }
int comecar_foco(void) { return foco; }
void comecar_teste_esquecer(void) {
  aberto = 0; entrada = 0.0f; decidido = 0; temDados = 0;
  memset(&dados, 0, sizeof dados);
  memset(&antes, 0, sizeof antes);
}

int comecar_pedido(void) {
  int p = pedido;
  pedido = COMECAR_PEDIU_NADA;
  return p;
}

// ------------------------------------------------------------------ gravacao
// So duas coisas gravam comecar.txt: concluir (o resumo) e Pular tudo. Fechar
// pelo Back do passo 1 ou fechar o app no meio nao deixa rastro.
static void gravar_feito(void) {
  char buf[256];
  dados.estado = COMECAR_ESTADO_FEITO;
  if (comecarregra_serializar(&dados, buf, sizeof buf)) dados_gravar(COMECAR_ARQ, buf);
}

static int existe_dado(const char *arq) {
  char *s = dados_ler(arq);
  int r = s && s[0];
  free(s);
  return r;
}

// Chamada uma vez no arranque, ANTES do login e do sync: eles criam estes
// arquivos, e ai nao daria mais para distinguir uma instalacao que vem da 2.0.x
// de uma limpa.
void comecar_marcar_dados(void) {
  temDados = existe_dado("sessao.txt") || existe_dado("perfis.txt") || existe_dado("progresso.txt");
}

static void carregar(void) {
  char *s = dados_ler(COMECAR_ARQ);
  comecarregra_ler(s, &dados);
  free(s);
}

// ------------------------------------------------------------------- estado
// Foco inicial de cada passo (parecer UX): nome vazio no campo, senao
// Continuar; passo 2 na primeira opcao; passo 3 em Continuar; passo 4 em Ir
// para a Home.
static int foco_padrao(void) {
  if (passo == 0) return dados.nome[0] ? B_PRINC : I_NOME;
  if (passo == 1) return contas ? I_STREMIO : I_CONTAS;
  return B_PRINC;
}

static void ir_passo(int p) {
  int voltando = p < passo;
  soContas = semVaga = 0;
  if (p != passo && cm_spec()) {
    passoAnterior = passo;
    chaveAnterior = chave_pagina();
    sentido = voltando ? -1 : 1;
  }
  focoAnterior[passo] = foco;
  if (p != passo) { importarfluxo_cancelar(); soltar_codigo_stremio(); }   // Pular este passo: o QR sai junto
  passo = p < 0 ? 0 : p >= PASSOS ? PASSOS - 1 : p;
  foco = voltando ? focoAnterior[passo] : foco_padrao();
  pagina = tempoPasso = 0;
  memset(focoAnim, 0, sizeof focoAnim);
}

// "Suas contas" e um passo adiante (ou atras) dentro do mesmo passo 2, com o
// movimento da troca de passo.
static void contas_ir(int v) {
  if (cm_spec()) { passoAnterior = passo; chaveAnterior = chave_pagina(); sentido = v ? 1 : -1; }
  contas = v;
  soContas = 1;
  foco = v ? I_STREMIO : I_CONTAS;
  pagina = tempoPasso = 0;
  memset(focoAnim, 0, sizeof focoAnim);
}

static void abrir(void) {
  aberto = 1;
  contas = soContas = chaveAnterior = filho = trouxe = temServidor = temTv = semVaga = 0;
  conexoesEm = 0;
  rostos.perfil = perfis_ativo();
  rostos.identidade = perfis_identidade_geracao();
  rostos.escolheu = 0;
  ultimoCodigo[0] = ultimoLink[0] = 0;
  entrada = pagina = tempoPasso = tempoSaida = 0.0f;
  passoAnterior = -1;
  sentido = fechouBack = fotoValida = 0;
  memset(focoAnim, 0, sizeof focoAnim);
  pedido = COMECAR_PEDIU_NADA;
  esperaTeclado = 0;
  antes = dados;
  passo = 0;
  ler_conexoes(1);
  for (int i = 0; i < PASSOS; i++) focoAnterior[i] = B_PRINC;
  foco = foco_padrao();
}

void comecar_abrir(void) {
  carregar();
  dados.estado = COMECAR_ESTADO_NENHUM;
  abrir();
}

void comecar_decidir(int loginNovo) {
  int o;
  if (decidido) return;   // uma vez por execucao, com a home de pe (app.c)
  decidido = 1;
  carregar();
  o = comecarregra_decidir(&dados, loginNovo, temDados);
  if (o == COMECAR_COMPLETO) abrir();
}

static void concluir(int oQue) {
  aberto = 0;
  importarfluxo_cancelar();
  pedido = oQue;
  if (rostos.escolheu && rostos.tex[dados.cor] && perfis_ativo() == rostos.perfil &&
      perfis_identidade_atual(rostos.identidade) &&
      avatar_store_salvar(rostos.perfil, avatar_kit_exemplo(dados.cor)) != 0)
    printf("[comecar] não foi possível salvar o avatar local\n");
  gravar_feito();
}

// Pular tudo: marca como feito e nada mais. O que foi digitado nesta passada
// se perde; o que ja estava gravado (reabrir por Ajustes) fica como estava.
static void pular(void) {
  aberto = 0;
  importarfluxo_cancelar();   // fecha tambem o QR da AIO
  pedido = COMECAR_PEDIU_NADA;
  dados = antes;
  gravar_feito();
}

// Back no passo 1: volta para a tela de onde veio, sem gravar nada.
static void fechar(void) {
  aberto = 0;
  pedido = COMECAR_PEDIU_NADA;
  fechouBack = 1;
  tempoSaida = 0;
  importarfluxo_cancelar();
}

static int importando(void) {
  ImpfEstado e = importarfluxo_estado();
  return importarfluxo_fonte() != IMPF_NENHUM && (e == IMPF_ESPERA || e == IMPF_TRABALHA);
}

// Back (tecla ou botao): passo 1 fecha; passo 2 com importacao em curso
// cancela e fica; nos demais, volta um passo.
static void voltar(void) {
  if (passo == 0) fechar();
  else if (passo == 1 && importando()) importarfluxo_cancelar();
  else if (passo == 1 && contas) contas_ir(0);
  else ir_passo(passo - 1);
}

// ------------------------------------------------------------------- rotulos
static const char *rotulo_botao(int id) {
  if (id == B_PULAR) return i18n("Pular tudo");
  if (id == B_VOLTAR) return i18n("Voltar");
  switch (passo) {
    case 1: return i18n(importarfluxo_estado() == IMPF_OK || conectou() ? "Continuar" : "Pular este passo");
    case 3: return id == B_PRINC ? i18n("Ir para a Home") : i18n("Fazer o tour · 1 min");
    default: return i18n("Continuar");
  }
}

static const char *botao_icone(int id) {
  if (passo != PASSOS - 1) return NULL;
  return id == B_PRINC ? "aj_house" : id == B_SEC ? "aj_sparkles" : NULL;
}

static int op_chip(int id) {
  return ajustes_rapido_op(id == I_CH_CW ? "cwFonteLocal" : "salvosDestino");
}
// A Central esconde o atalho da opcao inativa ("Continuar assistindo vem de"
// sem CW ligado): o chip some junto em vez de renderizar sem valor e inerte.
static int chip_ativo(int id) {
  return id == I_CH_HIST || op_chip(id) >= 0;
}

static const char *const SUB[PASSOS] = {
  "Cada perfil tem o próprio Continuar, as próprias listas e os próprios Ajustes. Dá para criar outros depois.",
  "Escolha uma. Dá para juntar as outras depois.",
  "O Nuvio avisa o tracker quando você termina um episódio e lê de lá o que falta ver. Pode ligar mais de um.",
  "Arrumamos isto enquanto você lia:",
};

// O painel do passo 2 diz onde se faz: aqui ou pelo celular.
static int nesta_tv(int opcao) {
  return opcao == I_NUVIO || opcao == I_ZERO || opcao == I_SERVIDORES || opcao == I_AOVIVO;
}

// ------------------------------------------------------------------- layout
static float txt_w(TxtEstilo est, const char *s) { return (float)txt_largura(est, s); }

// Pilulas do rodape: 32 px de cada lado do rotulo $txt-label; o icone (24) e o
// vao entram quando ha.
static float pilula_w(int id) {
  const char *ic = botao_icone(id);
  return 64.0f + txt_w(CM_TXT(LABEL), rotulo_botao(id)) + (ic ? 24.0f + (float)NV_SP_BUTTONS : 0.0f);
}

static const char *rotulo_chip_valor(int id) { return i18n(ajustes_rapido_valor(op_chip(id))); }
static const char *rotulo_chip(int id) {
  if (id == I_CH_HIST) return i18n("Importar o histórico já visto");
  return i18n(id == I_CH_CW ? "Continuar assistindo vem de" : "O + salva em");
}
static const char *chip_consequencia(void) {
  return i18n(cmTrakt() || cmSimkl() ? "· OK importa de novo agora" : "· OK liga o Trakt e depois importa");
}
// Chip h56: 20 px de cada lado; rotulo body-l + 8 + valor (ou icone 22 + 8 +
// rotulo + 8 + consequencia, no historico).
static float chip_w(int id) {
  float w = 40.0f + txt_w(CM_TXT(BODY_L), rotulo_chip(id)) + 8.0f;
  if (id == I_CH_HIST) return w + 30.0f + txt_w(CM_TXT(BODY_L), chip_consequencia());
  return w + txt_w(CM_TXT(BODY_L), rotulo_chip_valor(id));
}

static void poe(Item *it, int *n, int id, float x, float y, float w, float h) {
  if (*n >= MAX_ITENS) return;
  it[*n].id = id;
  it[*n].r = (GfxRect){ x, y, w, h };
  (*n)++;
}

static void rodape(Item *it, int *n) {
  if (passo == PASSOS - 1) {
    poe(it, n, B_PRINC, CM_X, CM_PE(944.0f), 300.0f, 64.0f);
    poe(it, n, B_SEC, CM_X + 300.0f + 16.0f, CM_PE(948.0f), pilula_w(B_SEC), 56.0f);
    return;
  }
  { float wv = pilula_w(B_VOLTAR), wp = pilula_w(B_PULAR);
    poe(it, n, B_VOLTAR, CM_X, CM_PE(948.0f), wv, 56.0f);
    poe(it, n, B_PRINC, CM_X + wv + (float)NV_SP_ITEMS, CM_PE(944.0f), fmaxf(300.0f, pilula_w(B_PRINC)), 64.0f);
    poe(it, n, B_PULAR, CM_FIM - wp, CM_PE(948.0f), wp, 56.0f); }
}

// A prancha so vale na geometria de TV 1920x1080 com texto ate 100%; fora dela
// (retrato, desktop estreito, texto maior) fica o layout adaptativo da base.
static int cm_spec(void) {
  return NV_LAYOUT_REAL_W == 1920.0f && NV_LAYOUT_REAL_H == 1080.0f && gfx_escala_txt() < 1.01f;
}

// A subtela das contas tem o proprio subtitulo (nas duas geometrias).
static const char *subtitulo(const char *const *sub) {
  return passo == 1 && contas ? "Add-ons, catálogos e o que estava assistindo." : sub[passo];
}

// As linhas do passo 2 por id, nas duas geometrias.
static const struct { const char *nome, *desc, *letra, *icone; } OP1[] = {
  { "Conta Stremio", "Add-ons na mesma ordem, biblioteca e Continuar assistindo", "S", NULL },
  { "AIOManager", "Sua configuração de AIOStreams e AIOMetadata, já pronta", NULL, "aj_layers" },
  { "Conta Nuvio", "Perfis, Ajustes e salvos de outra TV", "N", NULL },
  { "Começar do zero", "Use o que já está nesta TV e junte o resto depois", NULL, "aj_sparkles" },
  { "Suas contas", "Stremio, Nuvio ou AIOManager", NULL, "aj_user" },
  { "Seus servidores", "Jellyfin, Plex ou Emby", NULL, "aj_server" },
  { "TV ao vivo", "Xtream, M3U ou Stalker", NULL, "aj_tv-minimal-play" },
};

// A descricao da linha no passo 2: o aviso de sem vaga no lugar da frase.
static const char *desc_linha(int id) {
  return i18n(id == I_AOVIVO && semVaga ? "Não foi possível agora. Tente novamente." : OP1[id].desc);
}

#include "comecar_legado.inc"

static int montar(Item *it) {
  int n = 0, i;
  TXT_INI();
  if (!cm_spec()) {
    n = lg_montar(it);
    TXT_FIM();
    return n;
  }
  if (passo == 0) {
    poe(it, &n, I_NOME, CM_X, 392.0f, 820.0f, 84.0f);
    for (i = 0; i < COMECAR_CORES; i++) poe(it, &n, I_COR0 + i, CM_X + (float)i * 96.0f, 508.0f, 80.0f, 80.0f);
    poe(it, &n, I_INFANTIL, CM_X, 620.0f, 820.0f, 104.0f);
    poe(it, &n, I_IDIOMA, CM_X, 748.0f, 820.0f, 104.0f);
  } else if (passo == 1) {
    int ids[4], k = linhas_passo1(ids);
    for (i = 0; i < k; i++) poe(it, &n, ids[i], CM_X, 392.0f + (float)i * 120.0f, 860.0f, 104.0f);
  } else if (passo == 2) {
    float x = CM_X;
    float cw = (CM_FIM - CM_X - 2.0f * 24.0f) / 3.0f;
    for (i = 0; i < 3; i++) poe(it, &n, i, CM_X + (float)i * (cw + 24.0f), 400.0f, cw, 300.0f);
    float y = 786.0f;
    for (i = I_CH_CW; i <= I_CH_HIST; i++) {   // traducao longa (ru, el): quebra, nao corta
      if (!chip_ativo(i)) continue;
      float w = fminf(chip_w(i), CM_FIM - CM_X);
      if (x > CM_X && x + w > CM_FIM) { x = CM_X; y += 56.0f + (float)NV_SP_BUTTONS; }
      poe(it, &n, i, x, y, w, 56.0f);
      x += w + (float)NV_SP_BUTTONS;
    }
  }
  rodape(it, &n);
  TXT_FIM();
  return n;
}

// ----------------------------------------------------------- foco geometrico
static void mover(int dx, int dy) {
  Item it[MAX_ITENS];
  int n = montar(it), i, cur = -1, melhor = -1;
  semVaga = 0;
  float cx, cy, bs = 1e9f;
  for (i = 0; i < n; i++) if (it[i].id == foco) cur = i;
  if (cur < 0) { foco = foco_padrao(); return; }
  cx = it[cur].r.x + it[cur].r.w * 0.5f;
  cy = it[cur].r.y + it[cur].r.h * 0.5f;
  for (i = 0; i < n; i++) {
    float ax, ay, along, cross, s;
    if (i == cur) continue;
    ax = it[i].r.x + it[i].r.w * 0.5f - cx;
    ay = it[i].r.y + it[i].r.h * 0.5f - cy;
    along = ax * (float)dx + ay * (float)dy;
    // Vao no eixo de lado entre os dois retangulos (0 quando se sobrepoem):
    // uma linha larga e vizinha de quem esta embaixo de qualquer ponto dela.
    cross = dx ? fmaxf(0.0f, fmaxf(it[i].r.y - (it[cur].r.y + it[cur].r.h), it[cur].r.y - (it[i].r.y + it[i].r.h)))
               : fmaxf(0.0f, fmaxf(it[i].r.x - (it[cur].r.x + it[cur].r.w), it[cur].r.x - (it[i].r.x + it[i].r.w)));
    if (along < 1.0f || cross > 2.0f * along) continue;   // fora do cone da seta: nao e vizinho
    s = along + 3.0f * cross + 0.1f * (dx ? fabsf(ay) : fabsf(ax));
    if (s < bs) { bs = s; melhor = i; }
  }
  if (melhor >= 0) foco = it[melhor].id;   // sem vizinho: fica (sem volta)
}

#ifdef AJUSTES_TESTE
int comecar_teste_itens(int *ids, int max) {
  Item it[MAX_ITENS];
  int n = montar(it), i;
  for (i = 0; i < n && i < max; i++) ids[i] = it[i].id;
  return i;
}
// Os controles do passo em px reais da tela (o legado monta na camada do texto).
int comecar_teste_retangulos(GfxRect *r, int max) {
  Item it[MAX_ITENS];
  int n = montar(it), i;
  float k = gfx_escala_txt();
  for (i = 0; i < n && i < max; i++)
    r[i] = (GfxRect){ it[i].r.x * k, it[i].r.y * k, it[i].r.w * k, it[i].r.h * k };
  return i;
}
int comecar_teste_spec(void) { return cm_spec(); }
// Desligar nao apaga a contagem: o teste le comecar_teste_fora depois.
void comecar_teste_limites(int liga) { cmTLimites = liga; if (liga) cmTFora = 0; }
int comecar_teste_caixas(GfxRect *r, const char **n, int max, int *cortes) {
  int i;
  for (i = 0; i < cmTCaixas && i < max; i++) { r[i] = cmTCaixaR[i]; n[i] = cmTCaixaN[i]; }
  if (cortes) *cortes = cmTCorte;
  return i;
}
int comecar_teste_fora(GfxRect *r) { if (r) *r = cmTForaR; return cmTFora; }
void comecar_teste_medir(void) { cmTLinhas = 0; cmTMini = (GfxRect){ 0, 0, 0, 0 }; cmTCaixas = cmTCorte = 0; }
int comecar_teste_medidas(GfxRect *mini, float *linhas, int max) {
  int i;
  if (mini) *mini = cmTMini;
  for (i = 0; i < cmTLinhas && i < max; i++) linhas[i] = cmTLinhaY[i];
  return cmTLinhas;
}
void comecar_teste_ir(int p, int f) {
  passo = p < 0 ? 0 : p >= PASSOS ? PASSOS - 1 : p;
  if (passo != 1 || f < 0) contas = 0;   // foco no rodape: fica na vista que estava
  else if (f < B_VOLTAR) contas = f <= I_NUVIO;
  foco = f < 0 ? foco_padrao() : f;
}
int comecar_teste_contas(void) { return contas; }
const char *comecar_teste_rotulo(void) { return rotulo_botao(B_PRINC); }
const char *comecar_teste_feito(int id) {   // a descricao trocada da linha; "" = a frase normal
  static char buf[96];
  feito_linha(id, buf, sizeof buf);
  return buf;
}
const char *comecar_teste_desc(int id) { return desc_linha(id); }
#endif

static void abrir_teclado(void) {
  teclado_abrir_fluxo00(TECLADO_TIPO_TEXTO, "Seu nome", "Só o nome pede ação; o resto já vem preenchido.",
                       COMECAR_NOME_MAX, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -", dados.nome);
  esperaTeclado = 1;
}

static void importar(int fonte) {
  if (fonte == IMPF_AIOM && importarfluxo_fonte() == IMPF_AIOM && importarfluxo_estado() == IMPF_ESPERA &&
      celb_sem_qr(CELB_IMPORTAR)) {
    celb_regerar(CELB_IMPORTAR);   // QR vencido ou bloqueado: o OK gera outro no mesmo bloco
    return;
  }
  if (importarfluxo_fonte() == fonte && importando()) return;   // ja esperando ou trabalhando
  importarfluxo_comecar(fonte);
}

static void ok(void) {
  if (foco == B_VOLTAR) { voltar(); return; }
  if (foco == B_PULAR) { pular(); return; }
  if (foco == B_PRINC || foco == B_SEC) {
    if (passo == 0) { if (!dados.nome[0]) abrir_teclado(); else ir_passo(1); }
    else if (passo < PASSOS - 1) ir_passo(passo + 1);
    else concluir(foco == B_SEC ? COMECAR_PEDIU_TOUR : COMECAR_PEDIU_NADA);
    return;
  }
  if (passo == 0) {
    if (foco == I_NOME) abrir_teclado();
    else if (foco >= I_COR0 && foco < I_COR0 + COMECAR_CORES) {
      dados.cor = foco - I_COR0;
      rostos.escolheu = cm_spec() && layout_tv_ativo();
    }
    else if (foco == I_INFANTIL && !cmTravado()) cmInfantilTrocar();
    else if (foco == I_IDIOMA) ajustes_idioma_passo(1);
  } else if (passo == 1) {
    if (foco == I_NUVIO || foco == I_ZERO) ir_passo(2);
    else if (foco == I_CONTAS) contas_ir(1);
    else if (foco == I_SERVIDORES) { filho = FILHO_SERVIDOR; srvsetup_abrir(-2); srvsetup_so_conectar(); }
    else if (foco == I_AOVIVO) { if (ajustes_contatv_abrir()) filho = FILHO_TV; else semVaga = 1; }
    else if (foco == I_STREMIO) importar(IMPF_STREMIO);
    else if (foco == I_AIO) importar(IMPF_AIOM);
  } else if (passo == 2) {
    if (foco == I_TRAKT && !cmTrakt()) traktauth_comecar();
    else if (foco == I_SIMKL && !cmSimkl()) simklauth_comecar();
    else if (foco == I_TV) ir_passo(3);
    else if (foco == I_CH_HIST) { if (cmTrakt() || cmSimkl()) desc_refazer_continuar(); else traktauth_comecar(); }
    else if (foco >= I_CH_CW) ajustes_rapido_passo(op_chip(foco), 1);
  }
}

// OK E BACK SEGURADOS SAO UM GESTO SO (okgesto.h), por tecla fisica e sem
// relogio: o que vier da mesma tecla ate o KEYUP real (ou a perda real de
// foco) e engolido, inclusive a rajada da TV com repeat 0. app_evento chama
// isto antes do teclado da TV e do cartao do celular, entao o Back que fecha o
// teclado ou o QR ja arma o gesto. O gesto que fecha o Comecar segue preso ate
// o KEYUP, que tambem e engolido: nada vaza para a Home.
// Backspace e Delete com o teclado aberto sao do texto (apagar segurado), mas
// ja armam a posse da tecla: se o teclado fechar com ela retida, o resto da
// rajada e engolido ate o KEYUP em vez de fechar o Comecar.
static int voltar_id(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  if (!nv_tecla_voltar(e)) return 0;
  if (e->key.keysym.scancode != SDL_SCANCODE_UNKNOWN) return (int)e->key.keysym.scancode;
  return 2000 + (k == SDLK_ESCAPE ? 0 : k == SDLK_AC_BACK ? 1 : k == SDLK_BACKSPACE ? 2 : 3);
}

static int apaga_texto(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  return e->type == SDL_KEYDOWN && (k == SDLK_BACKSPACE || k == SDLK_DELETE) && (teclado_aberto() || esperaTeclado);
}

int comecar_gesto(const SDL_Event *e) {
  static OkGesto okG, voltarG;
  int dono = aberto ? 0 : -1, camada = aberto ? 0 : 1, id;
  if (okgesto_filtrar(&okG, e, dono, camada)) return 1;
  id = voltar_id(e);
  if (id && apaga_texto(e)) { okgesto_filtrar_id(&voltarG, e, id, dono, camada); return 0; }
  return okgesto_filtrar_id(&voltarG, e, id, dono, camada);
}

// A camada que o Comecar abriu (servidores ou a folha da conta de TV): aberta,
// as teclas sao dela e ela e pintada por cima; fechada, volta o mesmo passo.
static int filho_aberto(void) {
  return filho == FILHO_SERVIDOR ? srvsetup_aberto() : filho == FILHO_TV ? ajustes_contatv_aberta() : 0;
}
static void desenhar_filho(Uint32 agora) {
  if (!aberto || !filho_aberto()) return;
  if (filho == FILHO_TV) { ajustes_contatv_desenhar(agora); return; }
  ponteiro_camada();
  srvsetup_desenhar(agora);
}

void comecar_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!aberto) return;
  if (filho_aberto()) {
    if (filho == FILHO_TV) ajustes_contatv_evento(e);
    else srvsetup_evento(e);
    return;
  }
  k = e->key.keysym.sym;
  // O teclado da TV e modal: com ele aberto, toda tecla e dele (digitar,
  // Voltar cancela, Pronto confirma). Quem le o resultado e comecar_atualizar.
  if (teclado_aberto() || esperaTeclado) { teclado_evento(e); return; }
  if (e->type != SDL_KEYDOWN) return;
  // Uma descida, um passo: o resto do gesto nem chega aqui (comecar_gesto).
  if (nv_tecla_voltar(e)) { if (!e->key.repeat) voltar(); return; }
  if (k == SDLK_LEFT)  { mover(-1, 0); return; }
  if (k == SDLK_RIGHT) { mover(1, 0); return; }
  if (k == SDLK_UP)    { mover(0, -1); return; }
  if (k == SDLK_DOWN)  { mover(0, 1); return; }
  if (okgesto_tecla_ok(k) && !e->key.repeat) ok();
}

void comecar_atualizar(float dt, Uint32 agora) {
  int red = ajustes_animacoes_reduzidas();
  if (comecar_visivel() && cm_spec()) boot_atualizar(dt, red);
  dt = anim_clamp(dt, 0, 0.05f);
  if (aberto) importarfluxo_passo();
  if (aberto && importarfluxo_estado() == IMPF_OK) {
    if (importarfluxo_fonte() == IMPF_STREMIO) trouxe |= TROUXE_STREMIO;
    else if (importarfluxo_fonte() == IMPF_AIOM) trouxe |= TROUXE_AIO;
  }
  if (filho == FILHO_TV) ajustes_contatv_atualizar(dt, agora);
  if (filho && !filho_aberto()) {   // voltou: le o que entrou e refaz a foto do passo
    filho = FILHO_NADA;
    fotoValida = 0;
    ler_conexoes(1);
  }
  if (aberto && passo == 1) ler_conexoes(0);
  if (aberto && passo == 0 && cm_spec() && layout_tv_ativo()) prepararRosto(dados.cor);
  if (esperaTeclado) {
    int r;
    if (teclado_aberto()) teclado_atualizar(dt, agora);
    r = teclado_resultado();
    if (r == TECLADO_PRONTO) {
      comecarregra_nome_limpo(teclado_texto(), dados.nome, sizeof dados.nome);
      esperaTeclado = 0;
      if (dados.nome[0] && foco == I_NOME) foco = B_PRINC;
    } else if (r == TECLADO_CANCELOU) esperaTeclado = 0;
  }
  if (!aberto && entrada < 0.002f) {
    entrada = 0;
    if (fechouBack) { dados = antes; fechouBack = 0; }
    if (fotoPasso.tex) gfx_mini_liberar(&fotoPasso);
    soltarRostos();
    fotoValida = 0;
    return;
  }
  if (!aberto && cm_spec()) {
    tempoSaida = fminf(1, tempoSaida + dt * 1000.0f /
                           (red ? NV_MOTION_FADE_REDUCED_MS : NV_MOTION_EXIT_MS));
    entrada = 1 - tempoSaida;
  } else if (aberto && cm_spec() && red) {
    entrada = fminf(1, entrada + dt * 1000.0f / NV_MOTION_FADE_REDUCED_MS);
  } else entrada = t21_entrada(entrada, dt, aberto);
  if (passoAnterior >= 0 && tempoPasso * 1000 >= (red ? NV_MOTION_FADE_REDUCED_MS : NV_MOTION_EXIT_MS))
    passoAnterior = -1;
  pagina = red ? 1 : anim_rampa(pagina, 1, dt, 180);
  tempoPasso += dt;
  for (int i = 0; i <= B_PULAR; i++) {
    float alvo = aberto && foco == i && !esperaTeclado && !filho ? 1 : 0;   // o teclado da TV (ou o destino aberto) detem o foco
    focoAnim[i] = red ? alvo : anim_mola(focoAnim[i], alvo, dt,
                         alvo > focoAnim[i] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
  }
}

// ------------------------------------------------------------------- desenho
static void corRet(GfxRect r, float raio, unsigned cor, float a) {
  if (r.h <= 0.0f) return;
  gfx_cor(r, raio / r.h, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}
static void vidro(GfxRect r, float raio, float a) { login_vidro_desenhar(r, raio, a, CM_SHADE); }
static void aro(GfxRect r, float raio, unsigned cor, float a) {
  if (r.h <= 0.0f) return;
  gfx_anel(r, raio / r.h, (float)NV_BORDER_FLOW00_HAIRLINE, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}
static void anelFoco(GfxRect r, float raio, float k, float a) {
  float ar, ag, ab;
  if (k <= 0.01f || r.h <= 0.0f) return;
  ajustes_acento(&ar, &ag, &ab);
  gfx_anel(r, raio / r.h, (float)NV_FOCUS_RING_W, ar, ag, ab, k * a);
}
// Sobre uma amostra de cor o acento pode ser da mesma familia (rosa sob rosa,
// 1,15:1): um fio $bg-neutral separa a amostra do anel, e o anel contrasta
// com ele, nao com a cor.
static void anelFocoSeparado(GfxRect r, float raio, float k, float a) {
  float w = (float)NV_FOCUS_RING_W;
  GfxRect f = { r.x - w, r.y - w, r.w + 2.0f * w, r.h + 2.0f * w };
  GfxRect o = { f.x - w, f.y - w, f.w + 2.0f * w, f.h + 2.0f * w };
  if (k <= 0.01f) return;
  gfx_anel(f, (raio + w) / f.h, w, GFX_TOK_RGB(NV_C_BG_NEUTRAL), k * a);
  anelFoco(o, raio + 2.0f * w, k, a);
}
static void icone(const char *nome, float x, float y, float lado, unsigned cor, float a) {
  gfx_icone((GfxRect){ x, y, lado, lado }, nome, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}

// ALINHA: 0 esquerda, 1 centro (em larg), 2 direita (termina em x + larg).
enum { AL_ESQ = 0, AL_CENTRO, AL_DIR };
static void pinta(TxtLinha l, float caixa, unsigned cor, float x, float y, float larg, int al, float a) {
  float px = al == AL_CENTRO ? x + (larg - l.w) * 0.5f : al == AL_DIR ? x + larg - l.w : x;
  txt_desenhar_alpha(l, px, y + (caixa - l.h) * 0.5f, a * GFX_TOK_A(cor));
}
// Texto da interface (ja traduzido) numa caixa de uma linha.
static void linha(TxtEstilo est, float caixa, const char *s, unsigned cor, float x, float y, float larg, int al, float a) {
  pinta(txt_linha_corta(est, s, GFX_TOK_BYTES(cor), 255, larg), caixa, cor, x, y, larg, al, a);
}
// Conteudo da pessoa ou do servidor (nome, codigo, link, titulo): sem traducao.
static void linha_bruta(TxtEstilo est, float caixa, const char *s, unsigned cor, float x, float y, float larg, int al, float a) {
  pinta(txt_linha_corta_bruta(est, s, GFX_TOK_BYTES(cor), 255, larg), caixa, cor, x, y, larg, al, a);
}
static float paragrafo(TxtEstilo est, float lead, const char *s, unsigned cor, float x, float y, float larg, float a, int max) {
  return txt_bloco_corta(est, s, GFX_TOK_BYTES(cor), x, y, larg, lead, a * GFX_TOK_A(cor), max);
}
static void kicker(const char *s, float x, float y, float a) {
  char up[200];
  TxtLinha l;
  idioma_maiusc_em(ajustes_idioma(), up, sizeof up, i18n(s));
  l = txt_linha(CM_TXT(LABEL_S), up, GFX_TOK_BYTES(NV_C_GLASS_FG_55), 255);
  txt_tracking(CM_TXT(LABEL_S), up, GFX_TOK_BYTES(NV_C_GLASS_FG_55), x, y + (CM_CAIXA(LABEL_S) - l.h) * 0.5f,
               a * GFX_TOK_A(NV_C_GLASS_FG_55), (float)NV_TRACKING_FLOW00_KICKER);
}
static void com_tracking(TxtEstilo est, float caixa, const char *s, unsigned cor, float x, float y, float tracking, float a) {
  TxtLinha l = txt_linha_bruta(est, s, GFX_TOK_BYTES(cor), 255);
  txt_tracking(est, s, GFX_TOK_BYTES(cor), x, y + (caixa - l.h) * 0.5f, a * GFX_TOK_A(cor), tracking);
}

static void pt_foco(int id, int nada) { (void)nada; foco = id; }
static void alvo(GfxRect r, int id) {
  if (aberto && !lendoAnterior && !gfx_transformado() && !gfx_mini_ativo()) ponteiro_alvo(r.x, r.y, r.w, r.h, pt_foco, NULL, id, 0);
}

// Superficie focavel: $glass-key em repouso; no foco, $glass-seg-on com o anel
// do acento. A tinta nunca inverte. O fio $glass-divider fica so nos cartoes de
// acompanhamento e no chip de importar, como nas pranchas.
static void superficie(GfxRect r, float raio, int fio, float k, float a) {
  corRet(r, raio, NV_C_GLASS_KEY, (1.0f - k) * a);
  if (fio) aro(r, raio, NV_C_GLASS_DIVIDER, (1.0f - k) * a);
  if (k > 0.01f) {
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    if (fluxo00_padrao(ar, ag, ab)) fluxo00_campo(r, raio, k * a);
    else {
      corRet(r, raio, NV_C_GLASS_SEG_ON, k * a);
      anelFoco(r, raio, k, a);
    }
  }
}

// Disco $glass-chip com letra (section; title no disco de 64) ou icone (26; 32).
static void disco(float x, float y, float lado, const char *letra, const char *ic, float a) {
  GfxRect b = { x, y, lado, lado };
  float li = lado > 60.0f ? 32.0f : 26.0f;
  corRet(b, lado * 0.5f, NV_C_GLASS_CHIP, a);
  if (ic) icone(ic, x + (lado - li) * 0.5f, y + (lado - li) * 0.5f, li, NV_C_GLASS_FG, a);
  else if (letra) linha_bruta(lado > 60.0f ? CM_TXT(TITLE) : CM_TXT(SECTION), lado, letra, NV_C_GLASS_FG, x, y, lado, AL_CENTRO, a);
}

static void chevron(float x, float y, float a) { icone("aj_chevron-right", x, y, 28.0f, NV_C_GLASS_FG_45, a); }

// Interruptor 64x36: desligado = trilho $glass-seg-on e botao $glass-fg-66;
// ligado = trilho $glass-fg e botao $glass-bg.
static void interruptor(float x, float y, int ligado, float a) {
  corRet((GfxRect){ x, y, 64.0f, 36.0f }, 18.0f, ligado ? NV_C_GLASS_FG : NV_C_GLASS_SEG_ON, a);
  corRet((GfxRect){ x + (ligado ? 32.0f : 4.0f), y + 4.0f, 28.0f, 28.0f }, 14.0f,
         ligado ? NV_C_GLASS_BG : NV_C_GLASS_FG_66, a);
}

// Giro do status: arco que roda; com movimento reduzido, parado.
static void giro(float x, float y, float lado, unsigned cor, float a) {
  float ini = ajustes_animacoes_reduzidas() ? 0.0f : fmodf((float)SDL_GetTicks() / 900.0f, 1.0f);
  gfx_arco((GfxRect){ x + 2.0f, y + 2.0f, lado - 4.0f, lado - 4.0f }, 2.5f, ini, 0.75f, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}

enum { ST_ESPERA = 0, ST_TRABALHA, ST_OK, ST_ERRO };
// Linha de status (h 42): icone 26 e rotulo body-l-strong 38 px a direita.
static void status(float x, float y, float larg, int tipo, const char *s, float a) {
  unsigned cor = tipo == ST_ERRO ? NV_C_PRESSURE_CRIT : tipo == ST_OK ? NV_C_GLASS_FG
               : tipo == ST_TRABALHA ? NV_C_GLASS_FG_88 : NV_C_GLASS_FG_66;
  float iy = y + (CM_STATUS_H - 26.0f) * 0.5f;
  if (tipo == ST_OK) icone("aj_circle-check", x, iy, 26.0f, cor, a);
  else if (tipo == ST_ERRO) icone("aj_circle-alert", x, iy, 26.0f, cor, a);
  else giro(x, iy, 26.0f, cor, a);
  linha(CM_TXT(BODY_L_STRONG), CM_STATUS_H, s, cor, x + 38.0f, y, larg - 38.0f, AL_ESQ, a);
}

// Pilula de acao: vidro $glass-chip em repouso; no foco, o acento cheio com a
// tinta adaptativa e o brilho do acento por tras (o cta() do login).
static void pilula(GfxRect r, const char *rot, const char *ic, float k, unsigned repouso, float a) {
  float ar, ag, ab, iw = ic ? 24.0f + (float)NV_SP_BUTTONS : 0.0f, x;
  unsigned tinta = ajustes_tinta_sobre_acento();
  int cr, cg, cb;
  TxtLinha l;
  ajustes_acento(&ar, &ag, &ab);
  int papel = fluxo00_padrao(ar, ag, ab);
  if (papel) {
    tinta = NV_C_P8_MANAGE_INK >> 8;
    if (k > 0.01f) fluxo00_luz(r, k * a);
  } else if (k > 0.01f) {
    GfxRect luz = { r.x - r.h * 0.9f, r.y - r.h * 0.9f, r.w + r.h * 1.8f, r.h * 2.8f };
    gfx_rect(luz, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, ar, ag, ab, GFX_TOK_A(NV_C_ACCENT_GLOW) * k * a);
  }
  corRet(r, r.h * 0.5f, NV_C_GLASS_CHIP, (1.0f - k) * a);
  if (k > 0.01f) {
    if (papel) fluxo00_papel(r, r.h * 0.5f, k * a);
    else gfx_cor(r, 0.5f, ar, ag, ab, k * a);
  }
  // A cor do texto troca em DEGRAU em 0,5: ela faz parte da chave do cache.
  if (k >= 0.5f) { cr = (int)((tinta >> 16) & 255u); cg = (int)((tinta >> 8) & 255u); cb = (int)(tinta & 255u); }
  else { cr = (int)((repouso >> 24) & 255u); cg = (int)((repouso >> 16) & 255u); cb = (int)((repouso >> 8) & 255u); }
  // A pilula em foco escreve em 700, como na prancha; o peso troca com a tinta.
  l = txt_linha_corta(k >= 0.5f ? fluxo00_txt(NV_TXT_LABEL_SIZE, 700) : CM_TXT(LABEL), rot, cr, cg, cb, 255, r.w - 32.0f - iw);
  x = r.x + (r.w - iw - l.w) * 0.5f;
  if (ic) {
    gfx_icone((GfxRect){ x, r.y + (r.h - 24.0f) * 0.5f, 24.0f, 24.0f }, ic, cr / 255.0f, cg / 255.0f, cb / 255.0f, a);
    x += iw;
  }
  txt_desenhar_alpha(l, x, r.y + (r.h - l.h) * 0.5f, a * (k >= 0.5f ? 1.0f : GFX_TOK_A(repouso)));
}

// A inicial do nome (um caractere UTF-8), em maiuscula quando e ASCII.
static void inicial(const char *nome, char *dst, size_t tam) {
  const unsigned char *p = (const unsigned char *)nome;
  size_t n = 1;
  if (!*p) { snprintf(dst, tam, "?"); return; }
  if (*p >= 0xF0) n = 4; else if (*p >= 0xE0) n = 3; else if (*p >= 0xC0) n = 2;
  if (n >= tam) n = tam - 1;
  memcpy(dst, p, n);
  dst[n] = 0;
  if (n == 1) dst[0] = (char)toupper(dst[0]);
}

static float luminancia(unsigned c) {
  float v[3] = { GFX_TOK_R(c), GFX_TOK_G(c), GFX_TOK_B(c) }, l = 0.0f;
  static const float k[3] = { 0.2126f, 0.7152f, 0.0722f };
  for (int i = 0; i < 3; i++)
    l += k[i] * (v[i] <= 0.03928f ? v[i] / 12.92f : powf((v[i] + 0.055f) / 1.055f, 2.4f));
  return l;
}
// A tinta da inicial: $glass-bg ou $glass-fg, a de maior contraste com a cor.
static unsigned tinta_inicial(unsigned cor) {
  float lc = luminancia(cor), lb = luminancia(NV_C_GLASS_BG), lf = luminancia(NV_C_GLASS_FG);
  return (lc + 0.05f) / (lb + 0.05f) >= (lf + 0.05f) / (lc + 0.05f) ? NV_C_GLASS_BG : NV_C_GLASS_FG;
}

static const char *nome_exibido(void) { return dados.nome[0] ? dados.nome : i18n("Perfil principal"); }

static void avatar(GfxRect r, float raio, int cor, TxtEstilo est, float a) {
  char ini[8];
  if (rostos.tex[cor] && rostos.ctx == gfx_ctx_geracao()) {
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect(r, rostos.tex[cor], GFX_ARTE, 0, 0, 0, 0, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a);
    return;
  }
  corRet(r, raio, CORES[cor], a);
  inicial(nome_exibido(), ini, sizeof ini);
  linha_bruta(est, r.h, ini, tinta_inicial(CORES[cor]), r.x, r.y, r.w, AL_CENTRO, a);
}

// Progresso: 4 segmentos 311x5 em x = 520 + i*323, y 70, rotulo caption 17 abaixo.
static void cabecalho(float a) {
  static const char *const ROT[PASSOS] = { "1 · Perfil", "2 · Trazer suas coisas", "3 · Acompanhar", "4 · Pronto" };
  int i;
  for (i = 0; i < PASSOS; i++) {
    float sw = (CM_FIM - 520.0f - 3.0f * 12.0f) / 4.0f;
    float x = 520.0f + (float)i * (sw + 12.0f);
    GfxRect s = { x, 70.0f, sw, 5.0f };
    if (i < passo) corRet(s, 2.5f, NV_C_GLASS_FG_55, a);
    else {
      corRet(s, 2.5f, NV_C_GLASS_SEG_ON, a);
      if (i == passo) {
        float p = ajustes_animacoes_reduzidas() || soContas ? 1.0f : anim_saida(anim_atraso(tempoPasso, 0, 0, T21_ENTER_MS));
        s.w = 150.0f * p;
        if (s.w > 0.5f) corRet(s, 2.5f, NV_C_GLASS_FG, a);
      }
    }
    linha(CM_TXT(CAPTION), CM_CAIXA(CAPTION), i18n(ROT[i]), i <= passo ? NV_C_GLASS_FG_66 : NV_C_GLASS_FG_55,
          x, 87.0f, sw, AL_ESQ, a);
  }
}

// Titulo hero 52/700 em (120,184) com tracking -1; subtitulo body-l em 263.
static void titulo(const char *t, int bruto, float a) {
  if (bruto) com_tracking(CM_TXT(HERO), CM_CAIXA(HERO), t, NV_C_GLASS_FG, CM_X, 184.0f, (float)NV_TRACKING_FLOW00_HERO, a);
  else com_tracking(CM_TXT(HERO), CM_CAIXA(HERO), i18n(t), NV_C_GLASS_FG, CM_X, 184.0f, (float)NV_TRACKING_FLOW00_HERO, a);
  paragrafo(CM_TXT(BODY_L), 30.0f, i18n(subtitulo(SUB)), NV_C_GLASS_FG_62, CM_X, 263.0f,
            passo == 2 ? CM_FIM - CM_X : 820.0f, a, 2);
}

// Linha de opcao (passos 1 e 2): disco 56 em (28,24), titulo row em x+108,
// subtitulo body $glass-fg-55.
static unsigned apoio(float k, unsigned repouso) { return k > 0.5f ? NV_C_GLASS_FG_88 : repouso; }

static void linha_opcao(GfxRect r, float k, const char *letra, const char *ic, const char *t, const char *d, int feito, float a) {
  superficie(r, (float)NV_R_CONTAINER, 0, k, a);
  disco(r.x + 28.0f, r.y + 24.0f, 56.0f, letra, ic, a);
  linha(CM_ROW, CM_CAIXA_ROW, t, NV_C_GLASS_FG, r.x + 108.0f, r.y + 22.5f, r.w - 200.0f, AL_ESQ, a);
  linha(CM_TXT(BODY), CM_CAIXA(BODY), d, feito ? NV_C_PRESSURE_OK : apoio(k, NV_C_GLASS_FG_55), r.x + 108.0f, r.y + 56.5f, r.w - 200.0f, AL_ESQ, a);
}

static float entradaItem(int i, GfxRect *r) {
  if (lendoAnterior || ajustes_animacoes_reduzidas()) return 1;
  float t = fmaxf(0, tempoPasso - fminf(i + 1, 7) * NV_MOTION_STAGGER_MS / 1000.0f);
  float w = NV_MOTION_GLIDE_W * t;
  float p = 1 - (1 + w) * expf(-w);
  r->y += (1 - p) * NV_MOTION_ENTER_DY * 0.5f;
  return p;
}

static void desenha_passo0(float a) {
  Item it[MAX_ITENS];
  int n = montar(it), i;
  char lng[160];
  titulo("Quem vai assistir?", 0, a);
  for (i = 0; i < n; i++) {
    GfxRect r = it[i].r;
    int id = it[i].id;
    float k = esperaTeclado ? 0.0f : focoAnim[id];   // o anel e do teclado aberto
    if (id >= B_VOLTAR) continue;
    float op = a * entradaItem(i, &r);
    if (id == I_NOME) {
      superficie(r, (float)NV_R_CONTAINER, 0, k, op);
      if (dados.nome[0]) {
        float ar, ag, ab, tw = fminf(txt_w(CM_TXT(TITLE), dados.nome), 560.0f);
        linha_bruta(CM_TXT(TITLE), CM_CAIXA(TITLE), dados.nome, NV_C_GLASS_FG, r.x + 28.0f, r.y + 25.0f, 560.0f, AL_ESQ, op);
        ajustes_acento(&ar, &ag, &ab);   // cursor no acento enquanto o campo tem foco
        if (k > 0.01f) gfx_cor((GfxRect){ r.x + 28.0f + tw + 6.0f, r.y + 23.0f, 3.0f, 38.0f }, 0, ar, ag, ab, k * op);
      } else linha(CM_TXT(TITLE), CM_CAIXA(TITLE), i18n("Seu nome"), apoio(k, NV_C_GLASS_FG_62), r.x + 28.0f, r.y + 25.0f, 560.0f, AL_ESQ, op);
      linha(CM_TXT(CAPTION), CM_CAIXA(CAPTION), i18n("ou digite pelo celular"), apoio(k, NV_C_GLASS_FG_55),
            r.x + 452.0f, r.y + 32.5f, 340.0f, AL_DIR, op);
    } else if (id >= I_COR0 && id < I_COR0 + COMECAR_CORES) {
      int c = id - I_COR0;
      float g = r.w * ((float)NV_FOCUS_SCALE - 1.0f) * 0.5f * k;
      GfxRect d = { r.x - g, r.y - g, r.w + 2.0f * g, r.h + 2.0f * g };
      avatar(d, (float)NV_R_TILE, c, CM_TXT(TITLE), op);
      anelFocoSeparado(d, (float)NV_R_TILE, k, op);
      if (c == dados.cor) {   // cor escolhida: selo, nunca anel (o anel e do foco)
        GfxRect s = { d.x + 58.0f + 2.0f * g, d.y - 6.0f, 28.0f, 28.0f };
        corRet(s, 14.0f, NV_C_GLASS_BG, op);
        icone("aj_circle-check", s.x + 2.0f, s.y + 2.0f, 24.0f, NV_C_GLASS_FG, op);
      }
    } else if (id == I_INFANTIL) {
      int trav = cmTravado();
      superficie(r, (float)NV_R_CONTAINER, 0, k, op);
      disco(r.x + 28.0f, r.y + 24.0f, 56.0f, NULL, "aj_lock", op);
      if (trav) {   // PIN: o sub quebra em ate duas linhas de 596
        linha(CM_ROW, CM_CAIXA_ROW, i18n("Perfil infantil"), NV_C_GLASS_FG, r.x + 108.0f, r.y + 10.0f, 596.0f, AL_ESQ, op);
        paragrafo(CM_TXT(BODY), 25.0f, i18n("Este perfil tem PIN: mude em Ajustes › Interface e conta"),
                  apoio(k, NV_C_GLASS_FG_55), r.x + 108.0f, r.y + 44.5f, 596.0f, op, 2);
      } else {
        linha(CM_ROW, CM_CAIXA_ROW, i18n("Perfil infantil"), NV_C_GLASS_FG, r.x + 108.0f, r.y + 22.5f, 596.0f, AL_ESQ, op);
        linha(CM_TXT(BODY), CM_CAIXA(BODY), i18n("Só classificação livre e 10 anos; sem TV ao vivo"),
              apoio(k, NV_C_GLASS_FG_55), r.x + 108.0f, r.y + 56.5f, 596.0f, AL_ESQ, op);
      }
      interruptor(r.x + 728.0f, r.y + 34.0f, cmInfantil(), trav ? op * GFX_TOK_A(NV_C_GLASS_FG_45) : op);
    } else if (id == I_IDIOMA) {
      const char *leg = ling_legenda();
      if (leg && *leg) snprintf(lng, sizeof lng, i18n("%s · legendas em %s"), i18n(ajustes_idioma_nome()), i18n(ling_nome(leg)));
      else snprintf(lng, sizeof lng, "%s", i18n(ajustes_idioma_nome()));
      linha_opcao(r, k, NULL, "aj_languages", i18n("Idioma e legendas"), lng, 0, op);
      chevron(r.x + 764.0f, r.y + 38.0f, op);
    }
    alvo(r, id);
  }
  // A previa: o perfil como vai ficar.
  { GfxRect p = { CM_FIM - 640.0f, 250.0f, 520.0f, 379.0f };
    vidro(p, (float)NV_R_ISLAND, a);
    avatar((GfxRect){ p.x + 160.0f, p.y + 44.0f, 200.0f, 200.0f }, (float)NV_R_PANEL_LG, dados.cor, fluxo00_txt(NV_TXT_FLOW00_INITIAL_SIZE, NV_TXT_HERO_WEIGHT), a);
    if (dados.nome[0]) linha_bruta(CM_TXT(TITLE), CM_CAIXA(TITLE), dados.nome, NV_C_GLASS_FG, p.x + 32.0f, p.y + 260.0f, p.w - 64.0f, AL_CENTRO, a);
    else linha(CM_TXT(TITLE), CM_CAIXA(TITLE), nome_exibido(), NV_C_GLASS_FG, p.x + 32.0f, p.y + 260.0f, p.w - 64.0f, AL_CENTRO, a);
    linha(CM_TXT(BODY), CM_CAIXA(BODY), i18n("Perfil principal · desta TV"), NV_C_GLASS_FG_55,
          p.x + 32.0f, p.y + 310.0f, p.w - 64.0f, AL_CENTRO, a);
    paragrafo(CM_TXT(CAPTION), 22.0f, i18n("Já usa o Nuvio em outra TV? No próximo passo, “Conta Nuvio” traz os perfis de lá."),
              NV_C_GLASS_FG_62, p.x, 653.0f, 520.0f, a, 3); }
}

// "K7QX2M" -> "K7Q X2M"; outros tamanhos ficam como estao.
static void codigo_espacado(const char *c, char *dst, size_t tam) {
  if (strlen(c) == 6) snprintf(dst, tam, "%.3s %.3s", c, c + 3);
  else snprintf(dst, tam, "%s", c);
}

static void texto_importado(char *b, size_t n, int fonte) {
  int ad = importarfluxo_addons(), sv = importarfluxo_titulos();
  const char *k;
  if (fonte == IMPF_AIOM) k = ad == 1 ? "Entrou %d add-on." : "Entraram %d add-ons.";   // AIOManager: so add-ons
  else k = ad == 1 ? (sv == 1 ? "Entrou %d add-on e %d salvo." : "Entrou %d add-on e %d salvos.")
                   : (sv == 1 ? "Entraram %d add-ons e %d salvo." : "Entraram %d add-ons e %d salvos.");
  snprintf(b, n, i18n(k), ad, sv);
}

// Stremio esperando o celular: QR 260, coluna de texto, codigo, status, nota.
static void painel_stremio(GfxRect p, float a) {
  float x = p.x + 44.0f, tx = p.x + 340.0f, ty = p.y + 115.5f;
  char cod[32];
  CM_TESTE_CAIXAS();
  CM_TESTE_CAIXA("painel", p.x, p.y, p.w, p.h);
  kicker("Conta Stremio · pelo celular", x, p.y + 44.0f, a);
  celb_qr_desenhar_placa(ultimoLink, x, p.y + 98.0f, 260.0f, (float)NV_R_COMPACT, a);
  paragrafo(CM_TXT(BODY_L), 30.0f, i18n("Aponte a câmera do celular e entre na sua conta lá."), NV_C_GLASS_FG_88,
            tx, ty, 316.0f, a, 3);
  linha(CM_TXT(CAPTION), CM_CAIXA(CAPTION), i18n("ou digite no endereço"), NV_C_GLASS_FG_66, tx, ty + 102.0f, 316.0f, AL_ESQ, a);
  linha_bruta(CM_TXT(BODY_L_STRONG), CM_CAIXA(BODY_L_STRONG), ultimoLink, NV_C_GLASS_FG, tx, ty + 133.0f, 316.0f, AL_ESQ, a);
  codigo_espacado(ultimoCodigo, cod, sizeof cod);
  com_tracking(CM_TXT(STAT), CM_CAIXA(STAT), cod, NV_C_GLASS_FG, tx, ty + 172.0f, (float)NV_TRACKING_FLOW00_CODE_COMPACT, a);
  status(x, p.y + 374.0f, 612.0f, ST_ESPERA, i18n("Esperando o celular · código vale 10 min"), a);
  corRet((GfxRect){ x, p.y + 425.0f, 612.0f, (float)NV_BORDER_FLOW00_HAIRLINE }, 0, NV_C_GLASS_DIVIDER, a);
  paragrafo(CM_TXT(BODY), 28.0f, i18n("Sua senha fica no celular; a TV recebe só a chave da conta. Os add-ons chegam na ordem em que estão no Stremio."),
            NV_C_GLASS_FG_66, x, p.y + 442.0f, 612.0f, a, 2);
}

static void desenha_passo1(float a) {
  Item it[MAX_ITENS];
  int n = montar(it), i, fonte = importarfluxo_fonte(), opcao, ativo, codigoVivo;
  ImpfEstado e = importarfluxo_estado();
  GfxRect p = { CM_FIM - 700.0f, 220.0f, 700.0f, 586.0f };
  float x = p.x + 44.0f;
  titulo(contas ? "Suas contas" : "Por onde quer começar?", 0, a);
  for (i = 0; i < n; i++) {
    int id = it[i].id;
    char feito[96];
    if (id >= B_VOLTAR) continue;
    GfxRect r = it[i].r;
    float op = a * entradaItem(i, &r);
    feito_linha(id, feito, sizeof feito);
    linha_opcao(r, focoAnim[id], OP1[id].letra, OP1[id].icone, i18n(OP1[id].nome),
                feito[0] ? feito : desc_linha(id), feito[0] != 0, op);
    if (feito[0]) icone("aj_check", r.x + 804.0f, r.y + 38.0f, 28.0f, NV_C_PRESSURE_OK, op);
    else chevron(r.x + 804.0f, r.y + 38.0f, op);
    alvo(r, id);
  }
  // O painel explica a opcao em foco; com o foco no rodape, a importacao em
  // curso; sem nenhuma, o painel neutro.
  ativo = contas && fonte != IMPF_NENHUM && e != IMPF_PARADO;
  opcao = foco < B_VOLTAR ? foco : !ativo ? -1 : fonte == IMPF_STREMIO ? I_STREMIO : I_AIO;
  if (!((opcao == I_STREMIO && fonte == IMPF_STREMIO) || (opcao == I_AIO && fonte == IMPF_AIOM))) e = IMPF_PARADO;
  vidro(p, (float)NV_R_ISLAND, a);
  codigoVivo = codigo_stremio_ativo();
  if (opcao < 0) {
    linha(CM_TXT(TITLE), CM_CAIXA(TITLE), i18n("Escolha uma opção à esquerda"), NV_C_GLASS_FG, x, p.y + 44.0f, 612.0f, AL_ESQ, a);
    paragrafo(CM_TXT(BODY_L), 32.0f, i18n("O painel explica cada opção quando você passa por ela. Pular este passo segue sem importar."),
              NV_C_GLASS_FG_66, x, p.y + 94.0f, 612.0f, a, 4);
  } else if (opcao == I_STREMIO && e == IMPF_ESPERA && codigoVivo) {
    painel_stremio(p, a);
  } else {
    const char *t, *d;
    char msg[200];
    float hd;
    if (opcao == I_STREMIO) {
      t = "Conta Stremio";
      d = "Entre com a sua conta Stremio pelo celular. Os add-ons e a biblioteca vêm para cá.";
    } else if (opcao == I_AIO) {
      t = "AIOManager";
      d = e == IMPF_PARADO ? "Cole no celular o link de exportação do AIOManager. Só os add-ons entram."
                           : "Cole no celular o link de exportação do AIOManager.";
    } else if (opcao == I_NUVIO) {
      t = "Conta Nuvio";
      d = "Você já entrou na sua conta Nuvio. Perfis, Ajustes e salvos de outras TVs chegam por ela.";
    } else if (opcao == I_CONTAS) {
      t = "Suas contas";
      d = "Add-ons, catálogos e o que estava assistindo.";
    } else if (opcao == I_SERVIDORES) {
      t = "Seus servidores";
      d = "Conecte o servidor da sua casa para ver os filmes e as séries dele aqui.";
    } else if (opcao == I_AOVIVO) {
      t = "TV ao vivo";
      d = "Traga a sua lista de canais para ver a TV ao vivo aqui.";
    } else {
      t = "Começar do zero";
      d = "Você segue com o que já está nesta TV e junta o resto quando quiser.";
    }
    kicker(nesta_tv(opcao) ? "Nesta TV" : "Pelo celular", x, p.y + 44.0f, a);
    linha(CM_TXT(TITLE), CM_CAIXA(TITLE), i18n(t), NV_C_GLASS_FG, x, p.y + 82.0f, 612.0f, AL_ESQ, a);
    hd = paragrafo(CM_TXT(BODY_L), 32.0f, i18n(d), NV_C_GLASS_FG_88, x, p.y + 132.0f, 612.0f, a, 4);
    if (opcao == I_AIO && e == IMPF_ESPERA) {
      if (celb_embutido(CELB_IMPORTAR))
        celb_desenhar_em_aviso(CELB_IMPORTAR, (GfxRect){ x, p.y + 180.0f, 612.0f, 300.0f }, a,
                               foco != I_AIO ? celb_aviso_curto(CELB_IMPORTAR) : NULL);
      if (celular_estado() == CEL_ESPERANDO && celular_url()[0])
        status(x, p.y + 496.0f, 612.0f, ST_ESPERA, i18n("Esperando o celular"), a);
    } else if (e == IMPF_ESPERA) {   // Stremio antes do codigo: o celular ainda nao entra
      status(x, p.y + 132.0f + hd + 16.0f, 612.0f, ST_TRABALHA, i18n("Pedindo o código…"), a);
    } else if (e == IMPF_TRABALHA) {
      status(x, p.y + 132.0f + hd + 16.0f, 612.0f, ST_TRABALHA, i18n("Importando…"), a);
    } else if (e == IMPF_OK) {
      texto_importado(msg, sizeof msg, fonte);
      status(x, p.y + 132.0f + hd + 16.0f, 612.0f, ST_OK, msg, a);
    } else if (e == IMPF_ERRO) {
      status(x, p.y + 132.0f + hd + 16.0f, 612.0f, ST_ERRO,   // OK so tenta de novo com o foco na opcao
             i18n(foco == opcao ? "Não deu certo. OK para tentar de novo." : "Não deu certo com esta."), a);
    }
  }
}

// Chip h56: $glass-key e fio em repouso; no foco, $glass-seg-on e o anel.
static void chip(GfxRect r, int id, float k, float a) {
  float x = r.x + 20.0f, fim = r.x + r.w - 20.0f;
  superficie(r, id == I_CH_HIST ? (float)NV_R_CARD : r.h * 0.5f, id == I_CH_HIST, k, a);
  if (id == I_CH_HIST) {
    const char *rot = rotulo_chip(id);
    icone("aj_download", x, r.y + 18.0f, 20.0f, NV_C_GLASS_FG, a);
    x += 30.0f;
    linha(CM_TXT(BODY_L), r.h, rot, NV_C_GLASS_FG, x, r.y, fim - x, AL_ESQ, a);
    x += txt_w(CM_TXT(BODY_L), rot) + 8.0f;
    if (x < fim) linha(CM_TXT(BODY_L), r.h, chip_consequencia(), NV_C_GLASS_FG_66, x, r.y, fim - x, AL_ESQ, a);
    return;
  }
  linha(CM_TXT(BODY_L), r.h, rotulo_chip(id), NV_C_GLASS_FG, x, r.y, fim - x, AL_ESQ, a);
  x += txt_w(CM_TXT(BODY_L), rotulo_chip(id)) + 8.0f;
  if (x < fim) linha(CM_TXT(BODY_L), r.h, rotulo_chip_valor(id), NV_C_GLASS_FG_55, x, r.y, fim - x, AL_ESQ, a);
}

static void desenha_passo2(float a) {
  static const struct { const char *nome, *desc, *letra, *icone; } TK[3] = {
    { "Trakt", "Histórico, watchlist e Próximos episódios.", "T", NULL },
    { "Simkl", "Bom para anime. Entra pelo código no celular.", "S", NULL },
    { "Só nesta TV", "Sem conta externa. O progresso fica guardado neste perfil.", NULL, "aj_tv-minimal-play" },
  };
  Item it[MAX_ITENS];
  int n = montar(it), i;
  titulo("Onde marcar o que você assiste", 0, a);
  for (i = 0; i < n; i++) {
    GfxRect r = it[i].r;
    int id = it[i].id, ligado = 0, aguarda = 0, pedindo = 0, erro = 0;
    float k = focoAnim[id];
    const char *cod = "", *url = "";
    if (id >= B_VOLTAR) continue;
    float op = a * entradaItem(i, &r);
    if (id >= I_CH_CW) { chip(r, id, k, op); alvo(r, id); continue; }
    if (id == I_TRAKT) {
      TraEstado e = cmTraEstado();
      ligado = cmTrakt();
      pedindo = !ligado && e == TRA_PEDINDO;
      aguarda = !ligado && e == TRA_AGUARDANDO;
      erro = !ligado && (e == TRA_ERRO || e == TRA_INVALIDO);
      if (aguarda) { cod = cmTraCodigo(); url = cmTraUrl(); }
    } else if (id == I_SIMKL) {
      SmkEstado e = cmSmkEstado();
      ligado = cmSimkl();
      pedindo = !ligado && e == SMK_PEDINDO;
      aguarda = !ligado && e == SMK_AGUARDANDO;
      erro = !ligado && e == SMK_ERRO;
      if (aguarda) { cod = cmSmkCodigo(); url = cmSmkUrl(); }
    }
    superficie(r, (float)NV_R_PANEL, 1, k, op);
    disco(r.x + 30.0f, r.y + 30.0f, 64.0f, TK[id].letra, TK[id].icone, op);
    linha(CM_TXT(TITLE), CM_CAIXA(TITLE), i18n(TK[id].nome), NV_C_GLASS_FG, r.x + 30.0f, r.y + 110.0f, r.w - 60.0f, AL_ESQ, op);
    if (aguarda) {
      char ce[32];
      celb_qr_desenhar_placa(url, r.x + r.w - 160.0f, r.y + 30.0f, 120.0f, (float)NV_R_COMPACT, op);
      linha(CM_TXT(BODY), CM_CAIXA(BODY), i18n("Entre pelo celular com o código:"), apoio(k, NV_C_GLASS_FG_55),
            r.x + 30.0f, r.y + 160.0f, r.w - 60.0f, AL_ESQ, op);
      codigo_espacado(cod, ce, sizeof ce);
      com_tracking(CM_TXT(TITLE), CM_CAIXA(TITLE), ce, NV_C_GLASS_FG, r.x + 30.0f, r.y + 204.0f,
                   (float)NV_TRACKING_FLOW00_CODE_COMPACT, op);
      linha(CM_TXT(LABEL), CM_CAIXA(LABEL), i18n("Esperando"), NV_C_GLASS_FG_88, r.x + 30.0f, r.y + 243.0f, r.w - 60.0f, AL_ESQ, op);
    } else {
      paragrafo(CM_TXT(BODY), 28.0f, i18n(TK[id].desc), apoio(k, NV_C_GLASS_FG_55), r.x + 30.0f, r.y + 160.0f, r.w - 60.0f, op, 2);
      if (id == I_TV)
        linha(CM_TXT(LABEL), CM_CAIXA(LABEL), i18n("Sempre ligado"), NV_C_GLASS_FG_62, r.x + 30.0f, r.y + 243.0f, r.w - 60.0f, AL_ESQ, op);
      else if (ligado) {
        icone("aj_circle-check", r.x + 30.0f, r.y + 243.0f + 1.0f, 24.0f, NV_C_GLASS_FG, op);
        linha(CM_TXT(LABEL), CM_CAIXA(LABEL), i18n("Ligado"), NV_C_GLASS_FG, r.x + 62.0f, r.y + 243.0f, r.w - 92.0f, AL_ESQ, op);
      } else if (erro)
        linha(CM_TXT(LABEL), CM_CAIXA(LABEL), i18n(foco == id ? "Não deu certo. OK para tentar de novo." : "Não deu certo com esta."), NV_C_PRESSURE_CRIT,
              r.x + 30.0f, r.y + 243.0f, r.w - 60.0f, AL_ESQ, op);
      else if (pedindo)
        linha(CM_TXT(LABEL), CM_CAIXA(LABEL), i18n("Pedindo o código…"), NV_C_GLASS_FG, r.x + 30.0f, r.y + 243.0f, r.w - 60.0f, AL_ESQ, op);
      else if (foco == id)
        linha(CM_TXT(LABEL), CM_CAIXA(LABEL), i18n("Aperte OK para ligar"), NV_C_GLASS_FG, r.x + 30.0f, r.y + 243.0f, r.w - 60.0f, AL_ESQ, op);
      else
        linha(CM_TXT(LABEL), CM_CAIXA(LABEL), i18n("Desligado"), NV_C_GLASS_FG_66, r.x + 30.0f, r.y + 243.0f, r.w - 60.0f, AL_ESQ, op);
    }
    alvo(r, id);
  }
  kicker("Escolhemos por você · mude se quiser", CM_X, 748.0f, a);
}

// Resultado (nunca focavel): marcador 36 (aplicado: $glass-seg-on com check;
// vazio ou zero: $glass-seg com traco), titulo row e detalhe body.
static void resultado(int i, const char *t, const char *d, int aplicado, unsigned corDetalhe, float a) {
  float y = 392.0f + (float)i * 96.0f;
  CM_TESTE_LINHA(y);
  GfxRect m = { CM_X, y + 30.0f, 36.0f, 36.0f };
  corRet(m, 18.0f, aplicado ? NV_C_GLASS_SEG_ON : NV_C_GLASS_SEG, a);
  icone(aplicado ? "aj_check" : "aj_minus", m.x + 8.0f, m.y + 8.0f, 20.0f, aplicado ? NV_C_GLASS_FG : NV_C_GLASS_FG_55, a);
  if (d && *d) {
    linha(CM_ROW, CM_CAIXA_ROW, t, NV_C_GLASS_FG, CM_X + 52.0f, y + 18.5f, 768.0f, AL_ESQ, a);
    linha(CM_TXT(BODY), CM_CAIXA(BODY), d, corDetalhe, CM_X + 52.0f, y + 52.5f, 768.0f, AL_ESQ, a);
  } else linha(CM_ROW, CM_CAIXA_ROW, t, NV_C_GLASS_FG, CM_X + 52.0f, y + 33.0f, 768.0f, AL_ESQ, a);
  if (i < 4) corRet((GfxRect){ CM_X, y + 96.0f - (float)NV_BORDER_FLOW00_HAIRLINE, 820.0f, (float)NV_BORDER_FLOW00_HAIRLINE },
                    0, NV_C_GLASS_DIVIDER, a);
}

// A mini Home: a fileira real de Continuar assistindo (sem titulos inventados).
static void mini_home(float a) {
  CmMini cw[4];
  GfxRect r = { CM_FIM - 760.0f, 210.0f, 760.0f, 428.0f };
  int n = cmMini(cw, 4), i;
  CM_TESTE_MINI(r);
  char m[160];
  if (n <= 0) {
    vidro(r, (float)NV_R_ISLAND, a);
    linha(CM_TXT(SECTION), CM_CAIXA(SECTION), i18n("O que você começar a ver aparece aqui."), NV_C_GLASS_FG_66,
          r.x + 44.0f, r.y + 199.5f, r.w - 88.0f, AL_ESQ, a);
    return;
  }
  { GLuint t = cw[0].img && cw[0].img[0] ? tex_obter_larg(cw[0].img, r.w) : 0;
    vidro(r, (float)NV_R_ISLAND, a);
    if (t) gfx_rect(r, t, GFX_CARD, 0, 0, 0, (float)NV_R_ISLAND / r.h, 0, 0, 0, a);
    gfx_veu_base(r, (float)NV_R_ISLAND / r.h, .78f, .9f * a);
    aro(r, (float)NV_R_ISLAND, NV_C_GLASS_DIVIDER, a); }
  linha_bruta(CM_TXT(TITLE), CM_CAIXA(TITLE), cw[0].titulo, NV_C_GLASS_FG, r.x + 44.0f, r.y + 197.0f, r.w - 88.0f, AL_ESQ, a);
  if (cw[0].temporada > 0 && cw[0].restanteMin > 0)
    snprintf(m, sizeof m, i18n("Continuar T%d:E%d · faltam %d min"), cw[0].temporada, cw[0].episodio, cw[0].restanteMin);
  else if (cw[0].restanteMin > 0)
    snprintf(m, sizeof m, i18n(cw[0].restanteMin == 1 ? "falta %d min" : "faltam %d min"), cw[0].restanteMin);
  else snprintf(m, sizeof m, "%s", cw[0].meta ? cw[0].meta : "");
  linha_bruta(CM_TXT(BODY), CM_CAIXA(BODY), m, NV_C_GLASS_FG_88, r.x + 44.0f, r.y + 247.0f, r.w - 88.0f, AL_ESQ, a);
  for (i = 0; i < 4; i++) {
    GfxRect q = { r.x + 44.0f + (float)i * 162.0f, r.y + 300.0f, 150.0f, 84.0f };
    GLuint qt = i < n && cw[i].img && cw[i].img[0] ? tex_obter_larg(cw[i].img, q.w) : 0;
    if (qt) gfx_rect(q, qt, GFX_CARD, 0, 0, 0, (float)NV_R_COMPACT / q.h, 0, 0, 0, a);
    else { corRet(q, (float)NV_R_COMPACT, NV_C_GLASS_SOLID, a); aro(q, (float)NV_R_COMPACT, NV_C_GLASS_DIVIDER, a); }
  }
  linha(CM_TXT(CAPTION), CM_CAIXA(CAPTION), i18n("Sua Home, já com o que você estava vendo."), NV_C_GLASS_FG_62,
        r.x, r.y + 444.0f, r.w, AL_ESQ, a);
}

static void desenha_passo3(float a) {
  char t[200], d[200];
  int tr = cmTrakt(), sk = cmSimkl(), na = cmAddons(), nc = cmColecoes(), ns = cmSalvos(), nv = cmVistos();
  if (dados.nome[0]) { snprintf(t, sizeof t, i18n("Pronto, %s."), dados.nome); titulo(t, 1, a); }
  else titulo("Tudo pronto.", 0, a);
  snprintf(t, sizeof t, i18n(na == 1 ? "%d add-on ativo" : "%d add-ons ativos"), na);
  resultado(0, t, i18n(na ? "Na ordem em que chegaram. Mude em Ajustes › Fontes e addons."
                          : "Nenhum ainda. Junte em Ajustes › Fontes e addons."), na > 0, NV_C_GLASS_FG_55, a);
  snprintf(t, sizeof t, i18n(nv == 1 ? "Biblioteca: %d para ver, %d assistido" : "Biblioteca: %d para ver, %d assistidos"), ns, nv);
  resultado(1, t, i18n(tr && sk ? "Trakt e Simkl juntos, sem repetir título."
                       : tr || sk ? "Dá para mudar em Ajustes › Contas."
                       : "Você liga o Trakt ou o Simkl depois, em Ajustes › Contas."), ns + nv > 0, NV_C_GLASS_FG_55, a);
  if (nc > 0) {
    snprintf(t, sizeof t, i18n(nc == 1 ? "%d coleção virou fileira na Home" : "%d coleções viraram fileiras na Home"), nc);
    resultado(2, t, i18n("Fixe, mova ou esconda segurando OK."), 1, NV_C_GLASS_FG_62, a);   // a dica so com colecoes
  } else resultado(2, i18n("Nenhuma coleção na Home ainda"), NULL, 0, NV_C_GLASS_FG_55, a);
  // So o que a TV de fato faz: 4K e Dolby Vision aqui seriam a preferencia,
  // nao a capacidade da tela (nao ha sonda dela fora da reproducao).
  snprintf(d, sizeof d, "%s", i18n(ajustes_dts_ac3() ? "DTS vira 5.1 compatível." : "Áudio no formato que a TV aceita."));
  resultado(3, i18n("Fonte automática ajustada a esta TV"), d, 1, NV_C_GLASS_FG_55, a);
  resultado(4, i18n("Pular abertura e créditos"),
            i18n(cmPularAbertura() ? "Ligado. As marcas chegam junto com cada título."
                                   : "Desligado. Ligue em Ajustes › Reprodução."), cmPularAbertura(), NV_C_GLASS_FG_55, a);
  mini_home(a);
}

static void desenha_rodape(float a) {
  static const char *const DICA[PASSOS] = {
    "Leva uns 2 minutos · tudo pode mudar depois em Ajustes",
    "Back volta um passo, nada é perdido",
    "Simkl pode ser ligado depois em Ajustes › Contas",
    "O tour mostra o menu, a ilha do relógio e o botão de Fontes",
  };
  Item it[MAX_ITENS];
  int n = montar(it), i;
  float fim = CM_X, skipX = CM_FIM;
  const char *dica = DICA[passo];
  for (i = 0; i < n; i++) {
    int id = it[i].id;
    if (id < B_VOLTAR) continue;
    pilula(it[i].r, rotulo_botao(id), botao_icone(id), focoAnim[id], NV_C_GLASS_FG_88,
           id == B_PULAR ? a * (0.72f + 0.28f * focoAnim[id]) : a);
    alvo(it[i].r, id);
    if (id == B_PULAR) skipX = it[i].r.x;
    else fim = fmaxf(fim, it[i].r.x + it[i].r.w);
  }
  if (passo == PASSOS - 1) {   // selo "Voltar" + "Rever o passo anterior"
    TxtLinha b = txt_linha(CM_TXT(MIN), i18n("Voltar"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    GfxRect s = { fim + 16.0f, CM_PE(965.5f), (float)b.w + 2.0f * (float)NV_SP_IN_BADGE, 22.0f };
    corRet(s, (float)NV_R_BADGE, NV_C_GLASS_CHIP, a);
    pinta(b, s.h, NV_C_GLASS_FG, s.x, s.y, s.w, AL_CENTRO, a);
    linha(CM_TXT(CAPTION), CM_CAIXA(CAPTION), i18n("Rever o passo anterior"), NV_C_GLASS_FG_66,
          s.x + s.w + 8.0f, CM_PE(966.5f), 360.0f, AL_ESQ, a);
    fim = s.x + s.w + 8.0f + txt_w(CM_TXT(CAPTION), i18n("Rever o passo anterior"));
  }
  { float dir = passo == PASSOS - 1 ? CM_FIM : skipX - 16.0f, larg = dir - fim - 24.0f;
    if (larg > 120.0f) linha(CM_TXT(CAPTION), CM_CAIXA(CAPTION), i18n(dica), NV_C_GLASS_FG_66, dir - larg, CM_PE(966.5f), larg, AL_DIR, a); }
}

static void desenha_passo(float a) {
  if (passo == 0) desenha_passo0(a);
  else if (passo == 1) desenha_passo1(a);
  else if (passo == 2) desenha_passo2(a);
  else desenha_passo3(a);
  desenha_rodape(a);
}

void comecar_desenhar(Uint32 agora) {
  float a = cm_spec() && ajustes_animacoes_reduzidas() ? entrada : anim_suave(entrada), p;
  int acentoAnterior;
  if (entrada < 0.002f) return;
  if (!cm_spec()) {
    TXT_INI();
    gfx_cor((GfxRect){ 0, 0, LG_W, LG_H }, 0.0f, 0.051f, 0.051f, 0.051f, entrada);
    if (aberto) {
      ponteiro_camada();
      ponteiro_alvo(0, 0, LG_W, LG_H, NULL, NULL, 0, 0);
    }
    lg_cabecalho(a);
    p = anim_saida(pagina);
    gfx_transformar(0, 0, 1, (1 - p) * T21_GAP_CARD, 0);
    if (passo == PASSOS - 1) lg_desenha_passo3(a * p);
    else if (passo == 0) lg_desenha_passo0(a * p);
    else if (passo == 1) lg_desenha_passo1(a * p);
    else lg_desenha_passo2(a * p);
    gfx_sem_transformar();
    lg_desenha_rodape(a);
    TXT_FIM();
    if (esperaTeclado && teclado_aberto()) teclado_desenhar(agora);
    desenhar_filho(agora);
    return;
  }
  acentoAnterior = ajustes_acento_entrada(AJ_ACENTO_ENTRADA_CONTRASTE);
  TXT_INI();
  static const int tons[PASSOS] = {BOOT_VEU_VIOLETA, BOOT_VEU_AZUL, BOOT_VEU_TURQUESA, BOOT_VEU_AZUL};
  float tom = tons[passo];
  if (passoAnterior >= 0 && !ajustes_animacoes_reduzidas()) {
    float t = fminf(1.0f, tempoPasso * 1000.0f / NV_MOTION_EXIT_MS);
    tom = anim_mistura(tons[passoAnterior], tom, anim_saida(t));
  }
  login_fundo_tom(a, tom);
  if (!layout_tv_ativo())
    gfx_cor((GfxRect){ 0, 0, CM_W, CM_H }, 0.0f, GFX_TOK_RGB(NV_C_BG_NEUTRAL), CM_SHADE * a);
  if (aberto) {   // a tela inteira e a camada: nada de tras recebe toque
    ponteiro_camada();
    ponteiro_alvo(0, 0, CM_W, CM_H, NULL, NULL, 0, 0);
  }
  login_logo_desenhar(a);
  cabecalho(a);
  int red = ajustes_animacoes_reduzidas();
  float w = NV_MOTION_GLIDE_W * tempoPasso;
  p = red ? fminf(1, tempoPasso * 1000.0f / NV_MOTION_FADE_REDUCED_MS) : 1 - (1 + w) * expf(-w);
  if (passoAnterior >= 0 && fotoValida == chaveAnterior) {
    float t = fminf(1, tempoPasso * 1000.0f / (red ? NV_MOTION_FADE_REDUCED_MS : NV_MOTION_EXIT_MS));
    float sai = red ? t : anim_saida(t);
    float x = red ? 0 : -sentido * NV_MOTION_ENTER_DY * sai;
    gfx_mini_desenhar(&fotoPasso, (GfxRect){x, 0, CM_W, CM_H}, 0, a * (1 - sai));
  }
  float dx = red ? 0 : aberto ? sentido * NV_MOTION_ENTER_DY * (1 - p) :
             fechouBack ? NV_MOTION_ENTER_DY * anim_saida(tempoSaida) : 0;
  if (fabsf(dx) > 0.05f) gfx_transformar(0, 0, 1, dx, 0);
  desenha_passo(a * p);
  if (fabsf(dx) > 0.05f) gfx_sem_transformar();
  if (aberto && passoAnterior < 0 && fotoValida != chave_pagina() &&
      gfx_mini_alvo(&fotoPasso, NV_LAYOUT_REAL_W / 2, NV_LAYOUT_REAL_H / 2)) {
    gfx_mini_comecar(&fotoPasso, 0, 0, 0.5f);
    lendoAnterior = 1;
    { TXT_INI(); desenha_passo(1); TXT_FIM(); }   // a miniatura desliga o fator
    lendoAnterior = 0;
    gfx_mini_terminar();
    fotoValida = chave_pagina();
  }
  // O teclado da TV cuida da propria escala e vai por cima de tudo.
  if (esperaTeclado && teclado_aberto()) teclado_desenhar(agora);
  ajustes_acento_entrada(acentoAnterior);
  TXT_FIM();
  desenhar_filho(agora);
}

#ifdef AJUSTES_TESTE
void comecar_teste_motion(float *ent, float *tempo, float *sai, int *ant, int *dir, int *back) {
  if (ent) *ent = entrada;
  if (tempo) *tempo = tempoPasso;
  if (sai) *sai = tempoSaida;
  if (ant) *ant = passoAnterior;
  if (dir) *dir = sentido;
  if (back) *back = fechouBack;
}
#endif
