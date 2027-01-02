// Integracao real: streams.c + farolacao_fonte.c + fontefalha.c.
// Reproduz P1-2 (PROXIMA_FONTE e FONTE_MENOR saindo da fonte 0 para 1 -> nova
// FonteFalhaSessao semeada so com 1 -> failover NUNCA volta para 0), P2-3
// (stream_filtro_bloqueou com filtro temporario) e P2-4 (stream_filtro_atualizar).
#define _POSIX_C_SOURCE 200809L
#define SDL_MAIN_HANDLED
#include "streams.h"
#include "farolacao_fonte.h"
#include "farol.h"
#include "farolanel.h"
#include "faroltexto.h"
#include "fonteantecipa.h"
#include "fontefalha.h"
#include "ilhaacao.h"
#include "player.h"
#include "debrid.h"
#include "addons.h"
#include "fonteregra.h"
#include "selospacote.h"
#include "audioext.h"
#include "streamfit.h"
#include "badges.h"
#include "fontepref.h"
#include "linguas.h"
#include "perfisessao.h"
#include "addonmodo.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- fronteiras do app/rede/ui ---------------------------------------------
static int trocasFarol = 0;
static int ilhas = 0;
static int manualCfg = 0;
static int resolverOk = 1;
static int segundosSonda;
static int sondasSemFaixa;
static int sondasProvada;
static int consultasOrdem;
static Stream renovada;
static unsigned servicosDisp = 1u;
static unsigned simTicks = 1000;

// Simula Voltar enquanto a rede ainda trabalha, sem mudar lista ou perfil.
typedef struct { int ativo, cancelado, sondas, gravacoes; } Voltar;
static Voltar voltar;
static void voltarNaSonda(void) {
  if (!voltar.ativo) return;
  voltar.sondas++;
  voltar.cancelado = 1;
}
static int cancelou(void *ctx) { return ((Voltar *)ctx)->cancelado; }
static void gravouCdn(const char *orig, const char *fim, const char *cab, uint64_t sessao) {
  (void)orig; (void)fim; (void)cab; (void)sessao;
  voltar.gravacoes++;
}

uint64_t perfis_sessao_geracao(void) { return 1; }
int perfis_sessao_atual(uint64_t g) { return g == 1; }
int perfis_sessao_travar(uint64_t g) { return g == 1; }
void perfis_sessao_destravar(void) {}
Uint32 SDL_GetTicks(void) { return simTicks; }
// A pergunta real da travada longa, tirada de app.c pelo .sh.
static FonteFalhaSessao *fonteFalha;
static unsigned fonteFalhaLista;
#include "travada.inc"

void farol_ev(FarolMod mod, int ev, int sev, int32_t a, int32_t b, const char *tok) {
  (void)mod; (void)ev; (void)sev; (void)a; (void)b; (void)tok;
}
void farol_registrar_acao(int acao) { (void)acao; }
void farol_registrar_resultado(int acao, int ok) { (void)acao; (void)ok; trocasFarol += ok ? 1 : 0; }
void ilhaacao_feita(const IlhaAcao *a) { (void)a; ilhas++; }
const char *i18n(const char *s) { return s; }

unsigned player_recarregar_contexto(void) { return 0; }
int player_recarregar_fonte(unsigned c) { (void)c; return 0; }
float gfx_escala_ui(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.0f; }
int partes_disponivel(void) { return 0; }

int debrid_ativo(void) { return 1; }
int debrid_cache_lote(int s, const char (*h)[48], int n, signed char *out, unsigned ms) {
  (void)s; (void)h; (void)ms;
  memset(out, -1, (size_t)n);
  return -1;
}
void debrid_dica_fonte(const char *h, int i, const char *a, const char *f) {
  (void)h; (void)i; (void)a; (void)f;
}
int p2p_ativo(void) { return 0; }
const char *debrid_servico_nome(int s) { return s == 0 ? "Real-Debrid" : s == 1 ? "TorBox" : ""; }
int debrid_servico_por_nome(const char *n) { (void)n; return 0; }
int debrid_servico_disponivel(int s) { return s >= 0 && s < 4 && (servicosDisp & (1u << s)) != 0; }
int debrid_resolver_escolhido(const char *h, int a, char *u, unsigned t, char *sv, unsigned ns, int *p) {
  (void)h; (void)a; (void)u; (void)t; (void)sv; (void)ns; (void)p; return 0;
}
int debrid_resolver_servico_cache(int s, const char *h, int a, char *u, unsigned t, int *fora) {
  voltarNaSonda();
  if (voltar.ativo && fora) *fora = !resolverOk;
  if (!resolverOk) return 0;
  snprintf(u, t, "https://debrid.invalid/%d/%s/%d.mp4", s, h, a);
  return 1;
}
int debrid_resolver_cache(const char *h, int a, char *u, unsigned t, int *fora) {
  return debrid_resolver_servico_cache(0, h, a, u, t, fora);
}
void debrid_contexto_capturar(DebridContexto *c) { memset(c, 0, sizeof *c); }
void debrid_contexto_entrar(const DebridContexto *c) { (void)c; }
void debrid_contexto_sair(void) {}
int p2p_resolver(const char *h, int a, const char *f, char *u, unsigned t) {
  (void)h; (void)a; (void)f; (void)u; (void)t; return 0;
}
int p2p_ultimo_erro(void) { return 0; }
int p2pmotor_e_url(const char *u) { (void)u; return 0; }

AddEstado addons_estado(void) { return ADD_PRONTO; }
int addons_busca_parcial(void) { return 0; }
int addons_n(void) { return 0; }
int addons_consulta_consultar(const AddonsConsulta *consulta, const char *id, const char *tipo,
                              int fios, int (*cancelado)(void *), void *ctx, void *saida) {
  (void)consulta; (void)id; (void)tipo; (void)fios; (void)cancelado; (void)ctx;
  Stream *copia = malloc(sizeof *copia);
  assert(copia);
  *copia = renovada;
  *(Stream **)saida = copia;
  return 1;
}
int addons_parcial_abas(AddonAba *out, int max) { (void)out; (void)max; return 0; }
int rede_url_final_curl(void) { return 0; }
int xtream_url_limitada(const char *url) { (void)url; return 0; }

int rede_url_final_tipo(const char *u, int s, const char *const *c,
                        char *fim, unsigned t, int *st, char *m, unsigned mt, long *cp) {
  (void)c;
  segundosSonda = s;
  voltarNaSonda();
  if (strstr(u, "/sem-faixa.mkv")) sondasSemFaixa++;
  if (strstr(u, "/provada.mkv")) sondasProvada++;
  if (!resolverOk) return 0;
  snprintf(fim, t, "%s", u);
  snprintf(m, mt, "video/mp4");
  *st = 200; *cp = 4096;
  return 1;
}
char *rede_baixar_st(const char *u, int s, const char *const *c, int *st) {
  (void)u; (void)s; (void)c; (void)st; return NULL;
}
int naovideo_mime(const char *m, const char *u, long b) { (void)m; (void)u; (void)b; return 0; }
int naovideo_nome(const char *a, const char *b, int h, long t) { (void)a; (void)b; (void)h; (void)t; return 0; }
long fontesmortas_idade(const Stream *s) { (void)s; return -1; }
void fontesmortas_limpar(const Stream *s) { (void)s; }

int ajustes_fonte_escopo(void) { return 0; }
int ajustes_fonte_regex_modo(void) { return 0; }
int ajustes_fonte_usar_outros(void) { return 0; }
int ajustes_fonte_prioridade(void) { return 0; }
int ajustes_fonte_hdr(void) { return 1; }
int ajustes_fonte_manual(void) { return manualCfg; }
int ajustes_fonte_idioma_audio(void) { return 0; }
int ajustes_fonte_preparar(void) { return 0; }
int ajustes_fonte_precarregar(void) { return 0; }
int ajustes_buffer_preset(void) { return 0; }
int ajustes_cache_seek_mb(void) { return 0; }
int ajustes_fonte_conferir_varias(void) { return 0; }
int ajustes_fonte_tocar_conferindo(void) { return 0; }
int ajustes_fonte_primeira(void) { return 0; }
int ajustes_fonte_ordem_uso(void) { return 0; }
int ajustes_fonte_ordem_addon(void) { return 0; }
int ajustes_dolby_vision(void) { return 0; }
int ajustes_dolby_atmos(void) { return 0; }
int ajustes_dv_mkv(void) { return 0; }
int ajustes_dts_desligado(void) { return 0; }
int ajustes_fonte_ocultar(int r) { (void)r; return 0; }
int ajustes_fonte_texto_addon(void) { return 0; }
int ajustes_audio_externo(void) { return 0; }
int ajustes_tamanho_max_gb(void) { return 0; }
int ajustes_tamanho_min_gb(void) { return 0; }
int ajustes_selos_coloridos(void) { return 0; }
int ajustes_idioma(void) { return 0; }
static const char *qualidadeCfg = "Automatica";
const char *ajustes_qualidade(void) { return qualidadeCfg; }
const char *ajustes_p2p_url(void) { return ""; }

int fontepref_escolher(const char *id) { (void)id; return -1; }
int fontepref_escolher_manual(const char *id) { (void)id; return -1; }
int fontepref_preserva_4k(const char *id, const Stream *grupo, const Stream *outra) {
  (void)id; (void)grupo; (void)outra; return 0;
}
int fontepref_escolher_lista_next(const char *id, const Stream *s, int n,
                                  int (*pode)(int, int, void *), void *ctx) {
  (void)id; (void)s; (void)n; (void)pode; (void)ctx; return -1;
}
unsigned fontepref_revisao(void) { return 0; }

unsigned fonteregra_versao(void) { return 1; }
int fonteregra_grupo(const FonteRegraCfg *c, const char *n, int p, const char *t) {
  (void)c; (void)n; (void)p; (void)t; return 0;
}
int fonteregra_no_escopo(const FonteRegraCfg *c, int p) { (void)c; (void)p; return 1; }
int fonteregra_ordem_rank(const char *p) { (void)p; consultasOrdem++; return 0; }

uint64_t badges_bit(const char *s) { (void)s; return 0; }
uint64_t badges_detectar(const char *s) { (void)s; return 0; }
int badges_fonte_hdr_marca(uint64_t b) { (void)b; return -1; }
uint64_t streamfit_agora_ms(void) { return 0; }
void streamfit_foto(StreamfitFoto *s, uint64_t ms) { (void)ms; memset(s, 0, sizeof *s); }
StreamfitClasse streamfit_classificar(const StreamfitFoto *f, const char *u,
                                      uint64_t b, double d, StreamfitResultado *s) {
  (void)f; (void)u; (void)b; (void)d; memset(s, 0, sizeof *s); return 0;
}
int selospacote_ativo(void) { return -1; }
unsigned selospacote_versao(void) { return 1; }
int selospacote_casar(const char *const *p, int n, unsigned short *o, int m) {
  (void)p; (void)n; (void)o; (void)m; return 0;
}
void selospacote_colorido(int c) { (void)c; }
int selospacote_embutidos_ok(void) { return 0; }
const SeloFiltro *selospacote_filtro(unsigned short id) { (void)id; return NULL; }
void audioext_alvo(const char *a) { (void)a; }
int audioext_serie_procura(const char *a, AudioExtIdent *id) { (void)a; (void)id; return 0; }
void audioext_serie_achou(const char *u, const char *c, const char *n) { (void)u; (void)c; (void)n; }
AddonModo addonmodo_get(uint64_t id) { (void)id; return AM_AUTO; }
int addonmodo_permite(uint64_t id, int d, int db, int p2p) {
  (void)id; (void)d; (void)db; (void)p2p; return 1;
}

// ---- helpers ---------------------------------------------------------------
static Stream mkDireta(const char *rot, const char *url, int alt, long mb, int dv) {
  Stream s = {0};
  snprintf(s.provedor, sizeof s.provedor, "Addon A");
  fontefalha_addon_chave("https://addon-a.invalid/manifest.json", s.addonChave, sizeof s.addonChave);
  snprintf(s.rotulo, sizeof s.rotulo, "%s", rot);
  snprintf(s.descricao, sizeof s.descricao, "%s", rot);
  snprintf(s.url, sizeof s.url, "%s", url);
  s.altura = alt;
  s.tamanhoMB = mb;
  s.tamanhoBytes = (uint64_t)mb * 1000000ULL;
  s.dolbyVision = dv;
  return s;
}

static Stream mkHash(const char *rot, const char *hash, int alt, long mb) {
  Stream s = {0};
  snprintf(s.provedor, sizeof s.provedor, "Addon A");
  fontefalha_addon_chave("https://addon-a.invalid/manifest.json", s.addonChave, sizeof s.addonChave);
  snprintf(s.rotulo, sizeof s.rotulo, "%s", rot);
  snprintf(s.descricao, sizeof s.descricao, "%s", rot);
  snprintf(s.infoHash, sizeof s.infoHash, "%s", hash);
  s.altura = alt;
  s.tamanhoMB = mb;
  s.tamanhoBytes = (uint64_t)mb * 1000000ULL;
  return s;
}

static FonteFalhaConfig cfgPadrao(int provedores) {
  FonteFalhaConfig c = {0};
  c.provedores = provedores;
  c.addons = 1;
  for (int p = 0; p < 4; p++) { c.ordem[p] = p; c.limites[p] = 4; }
  c.nAddons = 1;
  fontefalha_addon_chave("https://addon-a.invalid/manifest.json", c.addon[0].chave, sizeof c.addon[0].chave);
  c.addon[0].limite = 10;
  return c;
}

static void reproduzir_p1_2_acao(int acao) {
  farolacao_fonte_encerrar();
  manualCfg = 1;
  resolverOk = 1;
  FonteFalhaConfig cfg = cfgPadrao(0);
  Stream l[3] = {
    mkDireta("2160p BluRay Remux", "https://cdn.invalid/f0.mkv", 2160, 4000, 0),
    mkDireta("1080p WEB-DL",       "https://cdn.invalid/f1.mkv", 1080, 1500, 0),
    mkDireta("1080p BluRay",       "https://cdn.invalid/f2.mkv", 1080, 2500, 0),
  };
  stream_definir_lista(l, 3);
  unsigned ger = stream_lista_geracao();
  stream_definir_atual(0);

  // Reproducao inicial na fonte 0.
  FonteFalhaSessao *s0 = fontefalha_sessao_nova(&cfg, 0, -1);
  assert(s0);
  assert(stream_falha_semear_manual(s0, 0, ger, l[0].url) == 1);

  // Farol troca da fonte 0 para 1.
  assert(farolacao_fonte_executar(acao, 0) == 1);
  int escolhida = -1;
  assert(stream_farol_troca_escolheu(&escolhida) == 1 && escolhida == 1);

  // tocarFonteEscolhida(1, 2) limpa a sessao antiga, atualiza atual=1 e semeia
  // a nova FonteFalhaSessao SOMENTE com a fonte 1.
  fontefalha_sessao_liberar(s0);
  stream_definir_atual(1);
  FonteFalhaSessao *s1 = fontefalha_sessao_nova(&cfg, 0, -1);
  assert(s1);
  assert(stream_falha_semear_manual(s1, 1, ger, l[1].url) == 1);

  // Fonte 1 falha: o failover NUNCA pode devolver a fonte 0 abandonada.
  assert(stream_falha_tem_proxima(s1, ger) == 1);
  int idx = -1, serv = -1;
  char url[NV_MEDIA_URL_MAX] = "";
  int res = stream_falha_verificar(s1, ger, 1, NULL, NULL, &idx, &serv, url, sizeof url);
  assert(res == FONTEFALHA_PROXIMA);
  assert(idx != 0);
  assert(idx == 2);

  // Esgotada a 2, deve encerrar sem voltar para 0.
  assert(stream_falha_tem_proxima(s1, ger) == 0);
  res = stream_falha_verificar(s1, ger, 1, NULL, NULL, &idx, &serv, url, sizeof url);
  assert(res == FONTEFALHA_FIM);
  fontefalha_sessao_liberar(s1);

  // Tambem com apenas 2 fontes (0 e 1): sem 2, nao ha proxima nem volta para 0.
  farolacao_fonte_encerrar();
  stream_definir_lista(l, 2);
  ger = stream_lista_geracao();
  stream_definir_atual(0);
  assert(farolacao_fonte_executar(acao, 0) == 1);
  assert(stream_farol_troca_escolheu(&escolhida) == 1 && escolhida == 1);
  stream_definir_atual(1);
  FonteFalhaSessao *s2 = fontefalha_sessao_nova(&cfg, 0, -1);
  assert(s2);
  assert(stream_falha_semear_manual(s2, 1, ger, l[1].url) == 1);
  assert(stream_falha_tem_proxima(s2, ger) == 0);
  res = stream_falha_verificar(s2, ger, 1, NULL, NULL, &idx, &serv, url, sizeof url);
  assert(res == FONTEFALHA_FIM);
  fontefalha_sessao_liberar(s2);
}

static void reproduzir_p1_2_torrent_escolhida_e_failover(void) {
  farolacao_fonte_encerrar();
  manualCfg = 1;
  resolverOk = 1;
  FonteFalhaConfig cfg = cfgPadrao(1);
  Stream l[3] = {
    mkHash("2160p BluRay Remux", "hash000000000000000000000000000000000000", 2160, 4000),
    mkHash("1080p WEB-DL",       "hash111111111111111111111111111111111111", 1080, 1500),
    mkHash("1080p BluRay",       "hash222222222222222222222222222222222222", 1080, 2500),
  };
  stream_definir_lista(l, 3);
  unsigned ger = stream_lista_geracao();
  stream_definir_atual(0);

  assert(farolacao_fonte_executar(FAROL_A_PROXIMA_FONTE, 0) == 1);
  int escolhida = -1;
  assert(stream_farol_troca_escolheu(&escolhida) == 1 && escolhida == 1);
  stream_definir_atual(1);

  // Primeira abertura da escolhida (tentativas == 0): continua podendo abrir 1.
  FonteFalhaSessao *primeira = fontefalha_sessao_nova(&cfg, 1, -1);
  assert(primeira);
  int idx = -1, serv = -1;
  char url[NV_MEDIA_URL_MAX] = "";
  assert(stream_falha_verificar(primeira, ger, 1, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
  assert(idx == 1);
  assert(stream_falha_aplicar(1, ger, serv, url));
  fontefalha_sessao_liberar(primeira);

  // Apos semear 1 e ela falhar, failover vai para 2, NUNCA 0.
  FonteFalhaSessao *semeada = fontefalha_sessao_nova(&cfg, 1, -1);
  assert(semeada);
  assert(stream_falha_semear_manual(semeada, 1, ger, url) == 1);
  assert(stream_falha_verificar(semeada, ger, 1, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
  assert(idx == 2);
  assert(stream_falha_verificar(semeada, ger, 1, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_FIM);
  fontefalha_sessao_liberar(semeada);
}

static void verificar_p2_3_e_p2_4(void) {
  farolacao_fonte_encerrar();
  FonteFiltroConfig vazio = {0};
  vazio.cache = FONTEFILTRO_CACHE_TODAS;
  assert(fontefalha_filtro_definir(&vazio));
  assert(!fontefalha_filtro_ativo());

  // P2-3: filtro temporario sozinho tambem aciona stream_filtro_bloqueou().
  Stream soDv[2] = {
    mkDireta("2160p Dolby Vision", "https://cdn.invalid/dv0.mkv", 2160, 4000, 1),
    mkDireta("1080p Dolby Vision", "https://cdn.invalid/dv1.mkv", 1080, 2000, 1),
  };
  stream_definir_lista(soDv, 2);
  assert(stream_filtro_bloqueou() == 0);
  FonteFiltroConfig semDv = {0};
  semDv.cache = FONTEFILTRO_CACHE_TODAS;
  semDv.excluir[FONTEFILTRO_VISUAL] = (UINT64_C(1) << 0) | (UINT64_C(1) << 1) | (UINT64_C(1) << 5);
  assert(farolacao_fonte_filtro_temporario_definir(&semDv));
  assert(stream_filtro_bloqueou() == 1);
  farolacao_fonte_encerrar();
  assert(stream_filtro_bloqueou() == 0);

  // P2-4: esconder DV nesta TV e Desfazer chamam stream_filtro_atualizar().
  Stream mista[2] = {
    mkDireta("2160p Dolby Vision", "https://cdn.invalid/dv.mkv", 2160, 4000, 1),
    mkDireta("1080p SDR",          "https://cdn.invalid/sdr.mkv", 1080, 2000, 0),
  };
  stream_definir_alvo("tt0015");
  stream_definir_lista(mista, 2);
  stream_definir_atual(0);
  assert(stream_item(0)->filtro.naoVod == 0);
  assert(fontefalha_addon_definir_ao_vivo(mista[0].addonChave, 1));
  assert(stream_item(0)->filtro.naoVod == 0);
  assert(farolacao_fonte_executar(FAROL_A_FONTE_SEM_DV, 1) == 1);
  assert(stream_item(0)->filtro.naoVod == 1);
  assert(fontefalha_addon_definir_ao_vivo(mista[0].addonChave, 0));
  assert(stream_item(0)->filtro.naoVod == 1);
  assert(farolacao_fonte_desfazer_dv() == 1);
  assert(stream_item(0)->filtro.naoVod == 0);
}

static void verificar_auto_multi_debrid_mesmo_torrent(void) {
  farolacao_fonte_encerrar();
  manualCfg = 0;
  resolverOk = 1;
  servicosDisp = (1u << 0) | (1u << 1);
  FonteFalhaConfig cfg = cfgPadrao(1);
  Stream l[1] = {
    mkHash("2160p BluRay Remux", "hash000000000000000000000000000000000000", 2160, 4000),
  };
  l[0].fileIdx = 3;
  stream_definir_lista(l, 1);
  unsigned ger = stream_lista_geracao();

  FonteFalhaSessao *s = fontefalha_sessao_nova(&cfg, servicosDisp, -1);
  assert(s);
  int idx = -1, serv = -1;
  char url[NV_MEDIA_URL_MAX] = "";
  assert(stream_falha_verificar(s, ger, -1, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
  assert(idx == 0 && serv == 0);
  assert(stream_falha_aplicar(idx, ger, serv, url));
  stream_definir_atual(idx);
  fontefalha_marcar_aberta(s);

  assert(stream_falha_tem_proxima(s, ger) == 1);
  assert(stream_falha_proxima_sem_perda(s, ger) == 1); // outro serviço, mesmo arquivo
  idx = -1; serv = -1; url[0] = 0;
  assert(stream_falha_verificar(s, ger, -1, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
  assert(idx == 0 && serv == 1);

  fontefalha_sessao_liberar(s);
  servicosDisp = 1u;
}

// O arquivo é outra obra: o segundo debrid e a linha igual de outro add-on
// trariam o mesmo. Com e sem failover a próxima é outro arquivo, mesmo menor.
static void verificar_arquivo_de_outra_obra(void) {
  manualCfg = 0; resolverOk = 1; servicosDisp = 3u;
  FonteFalhaConfig cfg = cfgPadrao(1);
  Stream l[3] = { mkHash("2160p", "hash000000000000000000000000000000000000", 2160, 4000),
                  mkHash("2160p", "HASH000000000000000000000000000000000000", 2160, 4000),
                  mkHash("1080p", "hash111111111111111111111111111111111111", 1080, 2000) };
  l[0].fileIdx = l[1].fileIdx = l[2].fileIdx = 0;
  strcpy(l[1].addonChave, "outro-addon");
  stream_definir_lista(l, 3);
  unsigned ger = stream_lista_geracao();
  int idx = -1, serv = -1;
  char url[NV_MEDIA_URL_MAX] = "", id[256];
  FonteFalhaSessao *s = fontefalha_sessao_nova(&cfg, servicosDisp, -1);
  assert(s && stream_falha_verificar(s, ger, 0, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
  assert(idx == 0 && serv == 0 && stream_falha_aplicar(idx, ger, serv, url));
  stream_definir_atual(idx); fontefalha_marcar_aberta(s);
  stream_falha_identidade(stream_item(0), id, sizeof id);
  fontefalha_arquivo_recusado(s, id, FONTEFALHA_RECUSADO);
  assert(stream_falha_tem_proxima(s, ger));
  assert(stream_falha_verificar(s, ger, -1, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
  assert(idx == 2);
  fontefalha_sessao_liberar(s);
  assert(stream_automatico_recusar_arquivo(0, 1) == 2 && stream_proxima_vod(0) == 2);
  assert(stream_automatico_recusar_arquivo(0, 0) == 2 && stream_proxima_vod(0) == 1);
  // Um debrid so: a verificacao real devolve o adiado depois da outra fonte.
  servicosDisp = 1u; idx = serv = -1;
  s = fontefalha_sessao_nova(&cfg, servicosDisp, -1);
  assert(s && stream_falha_verificar(s, ger, 0, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
  assert(idx == 0 && serv == 0); fontefalha_marcar_aberta(s);
  fontefalha_arquivo_recusado(s, id, FONTEFALHA_ULTIMO_RECURSO);
  assert(stream_falha_verificar(s, ger, -1, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
  assert(idx == 2 && serv == 0);
  assert(!stream_falha_tem_proxima(s, ger) && stream_falha_tem_saida(s, ger));
  // A travada longa e falha real: a pergunta de app.c tambem ve o adiado.
  fonteFalha = s; fonteFalhaLista = ger;
  assert(travadaTemProxima());
  assert(stream_falha_verificar(s, ger, -1, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
  assert((idx == 0 || idx == 1) && serv == 0);
  assert(stream_falha_verificar(s, ger, -1, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_FIM);
  assert(!travadaTemProxima());   // nada resta: o filme fica como esta
  fonteFalha = NULL;
  fontefalha_sessao_liberar(s);
  // Troca antecipada com a origem ainda abrindo: o adiado nao toma o lugar
  // dela, e continua disponivel quando ela falhar de vez.
  l[2] = mkHash("2160p", "hash222222222222222222222222222222222222", 2160, 4000); l[2].fileIdx = 0;
  for (int i = 0; i < 3; i++) {
    strcpy(l[i].rotulo, "2160p DV"); strcpy(l[i].descricao, "2160p DV"); l[i].dolbyVision = 1;
  }
  stream_definir_lista(l, 3); ger = stream_lista_geracao(); idx = serv = -1;
  s = fontefalha_sessao_nova(&cfg, servicosDisp, -1);
  assert(s && stream_falha_verificar(s, ger, 0, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
  assert(idx == 0); fontefalha_marcar_aberta(s);
  fontefalha_arquivo_recusado(s, id, FONTEFALHA_ULTIMO_RECURSO);
  assert(stream_falha_verificar(s, ger, -1, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA && idx == 2);
  stream_definir_atual(2);
  assert(stream_troca_sem_perda(ger, 2, 0));
  assert(stream_falha_verificar_pedido(s, ger, -1, NULL, NULL, &idx, &serv, url, sizeof url, 2) == FONTEFALHA_FIM);
  assert(stream_falha_verificar(s, ger, -1, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA && idx < 2);
  fontefalha_sessao_liberar(s);
}
static void verificar_usenet_e_orcamento_da_sonda(void) {
  farolacao_fonte_encerrar();
  manualCfg = 0;
  resolverOk = 1;
  FonteFalhaConfig cfg = cfgPadrao(0);
  Stream l[] = {
    mkDireta("NZB pendente", "", 2160, 4000, 0),
    mkDireta("Usenet 1080p", "https://bridge.invalid/stream.mkv", 1080, 2500, 0),
    mkDireta("HTTP 1080p", "https://cdn.invalid/movie.mp4", 1080, 1500, 0)
  };
  strcpy(l[0].nzbUrl, "https://index.invalid/release.nzb");
  l[0].foraCache = l[0].usenet = l[1].usenet = 1;
  l[0].usenetPonte = STREAM_USENET_GENERICA;
  l[1].usenetPonte = STREAM_USENET_NZBDAV;
  stream_definir_lista(l, 3);
  assert(stream_n() == 2);
  assert(!strcmp(stream_item(0)->url, l[1].url));
  unsigned ger = stream_lista_geracao();
  static const int prazos[] = {25, 10};
  for (int i = 0; i < 2; i++) {
    FonteFalhaSessao *sessao = fontefalha_sessao_nova(&cfg, 0, -1);
    assert(sessao);
    int idx = -1, serv = -1;
    char url[NV_MEDIA_URL_MAX] = "";
    assert(stream_falha_verificar(sessao, ger, i, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
    assert(idx == i && !strcmp(url, l[i + 1].url));
    assert(segundosSonda == prazos[i]);
    fontefalha_sessao_liberar(sessao);
  }
}

// A prévia e o worker seguem a mesma ordem. A fonte sem perda vem primeiro.
// Sem ela, depois de um erro real, a qualidade seguinte do mesmo corte, e
// nunca na troca preventiva.
static void verificar_continuidade(void) {
  manualCfg = 0;
  resolverOk = 1;
  FonteFalhaConfig cfg = cfgPadrao(0);
  Stream l[] = {
    mkDireta("Directors.Cut 2160p DV", "https://cdn.invalid/atual.mkv", 2160, 4000, 1),
    mkDireta("Theatrical 2160p DV",    "https://cdn.invalid/corte.mkv", 2160, 3000, 1),
    mkDireta("Director Cut 1080p DV",  "https://cdn.invalid/1080.mkv", 1080, 2000, 1),
    mkDireta("Director Cut 2160p HDR", "https://cdn.invalid/hdr.mkv", 2160, 3500, 0),
    mkDireta("2160p DV",               "https://cdn.invalid/vazio.mkv", 2160, 3700, 1),
    mkDireta("Director's Cut 2160p DV","https://cdn.invalid/outra.mkv", 2160, 3700, 1)
  };
  for (int tem = 0; tem <= 1; tem++) {
    farolacao_fonte_encerrar();
    stream_definir_lista(l, 5 + tem);
    stream_definir_atual(0);
    unsigned ger = stream_lista_geracao();
    FonteFalhaSessao *s = fontefalha_sessao_nova(&cfg, 0, -1);
    assert(s && stream_falha_semear_manual(s, 0, ger, l[0].url));
    int idx = -1, serv = -1, conferidas = -1;
    char url[NV_MEDIA_URL_MAX];
    int esperada = tem ? 5 : 3;
    segundosSonda = 0;
    assert(stream_falha_tem_proxima(s, ger));
    assert(stream_falha_proxima_sem_perda(s, ger) == tem);
    assert(!stream_falha_proxima_sem_perda(s, ger + 1));
    assert(stream_proxima_sem_perda(0) == tem);
    assert(stream_proxima_vod(0) == esperada && !segundosSonda);
    assert(stream_verificar_proxima_vod(0, 1, &conferidas) == esperada && conferidas == 1);
    assert(stream_falha_verificar(s, ger, 0, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
    assert(idx == esperada && segundosSonda);
    // O worker registra a fonte como tentada. Conferir também o Sense
    // partindo da mesma lista em uma sessão independente.
    farolacao_fonte_encerrar();
    assert(farolacao_fonte_executar_auto(FAROL_A_FONTE_OUTRO_FORMATO));
    assert(stream_farol_troca_escolheu(&idx) && idx == esperada);
    // A pessoa continua vendo todas, na ordem da lista.
    farolacao_fonte_encerrar();
    assert(farolacao_fonte_executar(FAROL_A_PROXIMA_FONTE, 0));
    assert(stream_farol_troca_escolheu(&idx) && idx == 1);
    fontefalha_sessao_liberar(s);
  }
}

static void verificar_botao_manual(void) {
  farolacao_fonte_encerrar();
  Stream l[] = {
    mkDireta("2160p DV DTS", "https://cdn.invalid/4k.mkv", 2160, 4000, 1),
    mkDireta("1080p SDR AAC", "https://cdn.invalid/hd.mkv", 1080, 1200, 0),
  };
  stream_definir_lista(l, 2);
  stream_definir_atual(0);
  unsigned ger = stream_lista_geracao();
  int idx = -1;
  segundosSonda = 0;
  assert(stream_proxima_vod(0) == 1 && !stream_proxima_sem_perda(0));
  assert(stream_farol_tem_proxima() && stream_farol_tem_proxima());
  assert(!stream_farol_troca_escolheu(&idx) && !segundosSonda);
  assert(farolacao_fonte_executar(FAROL_A_PROXIMA_FONTE, 0));
  assert(stream_farol_troca_escolheu(&idx) && idx == 1);
  assert(farolacao_fonte_tentada(ger, 1) && !stream_farol_tem_proxima());
  stream_definir_lista(l, 2);
  stream_definir_atual(0);
  assert(stream_farol_tem_proxima());
  assert(stream_automatico_excluir(1) && !stream_farol_tem_proxima());
  stream_definir_lista(l, 1);
  stream_definir_atual(0);
  assert(!stream_farol_tem_proxima());
  farolacao_fonte_encerrar();
}

static void verificar_dados_incompletos(void) {
  farolacao_fonte_encerrar();
  Stream l[] = {
    mkDireta("2160p HDR10+", "https://cdn.invalid/inicial.mkv", 2160, 4000, 0),
    mkDireta("Filme HDR", "https://cdn.invalid/sem-altura.mkv", 0, 3500, 0),
    mkDireta("720p HDR10", "https://cdn.invalid/720.mkv", 720, 1500, 0),
    mkDireta("2160p SDR", "https://cdn.invalid/sdr.mkv", 2160, 3000, 0),
    mkDireta("IMAX Remastered 2160p DV", "https://cdn.invalid/imax.mkv", 2160, 4500, 1)
  };
  stream_definir_lista(l, 2);
  stream_definir_atual(0);
  assert(!stream_proxima_sem_perda(0) && stream_proxima_vod(0) == 1);
  unsigned ger = stream_lista_geracao();
  FonteFalhaConfig cfg = cfgPadrao(0);
  FonteFalhaSessao *s = fontefalha_sessao_nova(&cfg, 0, -1);
  assert(s && fontefalha_limitar_parcial(s, 0, FONTEFALHA_DIRETA));
  assert(stream_falha_semear_manual(s, 0, ger, l[0].url));
  consultasOrdem = 0;
  for (int quadro = 0; quadro < 60; quadro++) assert(!stream_falha_tem_proxima(s, ger));
  assert(!consultasOrdem && !stream_falha_proxima_sem_perda(s, ger));
  fontefalha_lista_completa(s);
  assert(stream_falha_tem_proxima(s, ger) && !stream_falha_proxima_sem_perda(s, ger));
  assert(consultasOrdem > 0);
  fontefalha_sessao_liberar(s);
  stream_lista_acrescentar(l + 2, 3, 1);
  assert(stream_automatico_excluir(0));
  stream_definir_atual_automatico(1);
  assert(stream_proxima_vod(1) == 4 && stream_proxima_sem_perda(1));
  // Com escolha explícita os metadados anteriores não valem mais.
  stream_definir_atual(1);
  assert(stream_proxima_vod(1) == 2);
  stream_definir_lista(l, 1);
  stream_definir_atual(0);
  stream_lista_acrescentar(l + 2, 2, 1);
  assert(stream_proxima_vod(0) == 2);  // 2160p SDR antes da 720p HDR
  stream_lista_acrescentar(l + 4, 1, 2);
  assert(stream_proxima_vod(0) == 3);
  stream_definir_lista(l + 1, 2);
  assert(stream_atual() == -1 && stream_proxima_vod(-1) == 0);
}

// Sem informação de faixa dinâmica na origem ou na reserva, dois vídeos
// de mesma altura ainda podem ser Dolby Vision e SDR. Para outro arquivo,
// HDR conhecido exige confirmação na troca preventiva.
static void verificar_faixa_desconhecida(void) {
  static const struct {
    const char *a, *b;
    int recuperar, antecipar;
  } casos[] = {
    {"2160p", "2160p", 1, 0},
    {"2160p", "2160p SDR", 1, 0},
    {"2160p SDR", "2160p", 1, 0},
    {"2160p HDR", "2160p", 1, 0},
    {"2160p SDR", "2160p SDR", 1, 1},
    {"2160p HDR", "2160p HDR", 1, 1}
  };
  ling_local_audio("*");
  FonteFalhaConfig cfg = cfgPadrao(0);
  for (size_t k = 0; k < sizeof casos / sizeof casos[0]; k++) {
    farolacao_fonte_encerrar();
    Stream l[] = {
      mkDireta(casos[k].a, "https://cdn.invalid/a.mkv", 2160, 4000, 0),
      mkDireta(casos[k].b, "https://cdn.invalid/b.mkv", 2160, 4200, 0)
    };
    stream_definir_lista(l, 2);
    stream_definir_atual(0);
    unsigned ger = stream_lista_geracao();
    FonteFalhaSessao *s = fontefalha_sessao_nova(&cfg, 0, -1);
    assert(s && stream_falha_semear_manual(s, 0, ger, l[0].url));
    assert(stream_proxima_vod(0) == (casos[k].recuperar ? 1 : -1));
    assert(stream_falha_tem_proxima(s, ger) == casos[k].recuperar);
    // Rede lenta com o filme andando: não trocar HDR conhecido por incerto.
    assert(stream_proxima_mesma(0) == (k != 3) && stream_falha_proxima_mesma(s, ger) == (k != 3));
    assert(stream_proxima_sem_perda(0) == casos[k].antecipar);
    assert(stream_falha_proxima_sem_perda(s, ger) == casos[k].antecipar);
    fontefalha_sessao_liberar(s);
  }
  ling_local_audio("");
}

// Uma cópia sem faixa declarada só toca quando não sobra a de HDR ou DV
// confirmado, e não some da folha. Exercita os dois workers e a ação do Farol.
static void verificar_reserva_hdr_dv(void) {
  FonteFalhaConfig cfg = cfgPadrao(0);
  ling_local_audio("*");
  for (int dv = 0; dv <= 1; dv++) {
    const char *rot = dv ? "2160p DV" : "2160p HDR";
    Stream l[] = {
      mkDireta(rot, "https://cdn.invalid/origem.mkv", 2160, 4000, dv),
      mkDireta("2160p", "https://cdn.invalid/sem-faixa.mkv", 2160, 4000, 0),
      mkDireta(rot, "https://cdn.invalid/reserva.mkv", 2160, 4000, dv)
    };
    for (int tem = 0; tem <= 1; tem++) {
      farolacao_fonte_encerrar();
      stream_definir_lista(l, 2 + tem);
      stream_definir_atual(0);
      unsigned ger = stream_lista_geracao();
      FonteFalhaSessao *s = fontefalha_sessao_nova(&cfg, 0, -1);
      assert(s && stream_falha_semear_manual(s, 0, ger, l[0].url));
      int idx = -1, serv = -1, conferidas = -1, esperada = tem ? 2 : 1;
      char url[NV_MEDIA_URL_MAX];
      segundosSonda = 0;
      assert(stream_proxima_vod(0) == esperada && stream_falha_tem_proxima(s, ger));
      assert(stream_proxima_sem_perda(0) == tem && stream_falha_proxima_sem_perda(s, ger) == tem);
      assert(!segundosSonda && fontefalha_tentativas(s) == 1);
      assert(stream_verificar_proxima_vod(0, 1, &conferidas) == esperada && conferidas == 1);
      assert(stream_falha_verificar(s, ger, -1, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
      assert(idx == esperada && fontefalha_tentativas(s) == 2 && segundosSonda);
      fontefalha_sessao_liberar(s);
      if (tem) assert(!sondasSemFaixa);
      sondasSemFaixa = 0;
      assert(!stream_automatico_excluida(1) && stream_automatico_disponivel(1));
      farolacao_fonte_encerrar();
      assert(farolacao_fonte_executar_auto(FAROL_A_PROXIMA_FONTE));
      assert(stream_farol_troca_escolheu(&idx) && idx == (tem ? 2 : 1));
    }
  }
  // Mesmo arquivo por outro serviço, ainda que o segundo omita o selo.
  Stream pacote[] = {mkHash("2160p DV", "ABCD", 2160, 4000), mkHash("2160p", "abcd", 2160, 4000)};
  pacote[0].dolbyVision = 1;
  pacote[0].fileIdx = pacote[1].fileIdx = 3;
  stream_definir_lista(pacote, 2);
  stream_definir_atual(0);
  assert(stream_proxima_vod(0) == 1 && stream_proxima_sem_perda(0));
  ling_local_audio("");
}

static void verificar_voltar_na_sonda(void) {
  ling_local_audio("*");
  stream_cdn_lembrar = gravouCdn;
  for (int hash = 0; hash <= 1; hash++) {
    Stream l[] = {
      mkDireta("2160p HDR", "https://cdn.invalid/origem.mkv", 2160, 4000, 0),
      hash ? mkHash("2160p HDR", "ABCD", 2160, 4000)
           : mkDireta("2160p HDR", "https://cdn.invalid/primeira.mkv", 2160, 4000, 0),
      mkDireta("2160p HDR", "https://cdn.invalid/segunda.mkv", 2160, 4000, 0)
    };
    for (int curta = 0; curta <= 1; curta++) for (int ok = 0; ok <= 1; ok++) {
      l[1].conferencia = ok ? FA_NADA : FA_OK;
      stream_definir_lista(l, 3);
      stream_definir_atual(0);
      unsigned ger = stream_lista_geracao();
      uint64_t sessao = nv_perfil_sessao_ler();
      int conferidas = -1;
      assert(stream_proxima_vod(0) == 1 && stream_troca_sem_perda(ger, 0, 1));
      assert(stream_troca_sem_perda(ger, 0, 2));
      resolverOk = ok;
      voltar = (Voltar){ .ativo = 1, .cancelado = 1 };
      assert(stream_verificar_proxima_vod_pedido(0, 2, &conferidas, sessao, ger,
                                                curta, cancelou, &voltar) == -1);
      assert(conferidas == 0 && voltar.sondas == 0);
      voltar.cancelado = 0;
      assert(stream_verificar_proxima_vod_pedido(0, 2, &conferidas, sessao, ger,
                                                curta, cancelou, &voltar) == -1);
      assert(conferidas == 1 && voltar.sondas == 1 && voltar.cancelado && !voltar.gravacoes);
      assert(stream_lista_geracao() == ger && nv_perfil_sessao_atual(sessao));
      assert(stream_item(1)->conferencia == l[1].conferencia && stream_item(2)->conferencia == FA_NADA);
      assert(!strcmp(stream_item(1)->url, l[1].url) && !stream_item(1)->appResolvido);
      assert(!stream_item(1)->foraCache && !stream_item(1)->foraDebrid);
      assert(!stream_automatico_excluida(1) && !stream_automatico_excluida(2) && stream_proxima_vod(0) == 1);
      // A rota com política também deve retirar o aviso transitório.
      if (!hash) {
        FonteFalhaConfig cfg = cfgPadrao(0);
        FonteFalhaSessao *s = fontefalha_sessao_nova(&cfg, 0, -1);
        assert(s && stream_falha_semear_manual(s, 0, ger, l[0].url));
        int idx = -1, serv = -1;
        char url[NV_MEDIA_URL_MAX];
        voltar = (Voltar){ .ativo = 1 };
        assert(stream_falha_verificar_pedido(s, ger, -1, cancelou, &voltar,
                    &idx, &serv, url, sizeof url, curta ? 0 : -1) == FONTEFALHA_FIM);
        assert(idx == -1 && !url[0] && voltar.sondas == 1 && voltar.cancelado);
        assert(stream_item(1)->conferencia == l[1].conferencia && stream_item(2)->conferencia == FA_NADA);
        fontefalha_sessao_liberar(s);
      }
      voltar = (Voltar){0};
    }
  }
  resolverOk = 1;
  stream_cdn_lembrar = NULL;
  ling_local_audio("");
}

// Com a politica de provedores, a fonte que acabou de tocar continua na mesma
// posicao da fila e so dispensa a sonda. A segunda ainda e verificada.
static void verificar_prova_recente(void) {
  FonteFalhaConfig cfg = cfgPadrao(0);
  Stream l[] = {
    mkDireta("2160p", "https://cdn.invalid/provada.mkv", 2160, 4000, 0),
    mkDireta("1080p", "https://cdn.invalid/provada.mkv?b", 1080, 2000, 0)
  };
  for (int tocou = 0; tocou <= 1; tocou++) {
    char url[NV_MEDIA_URL_MAX];
    int idx = -1, serv = -1;
    farolacao_fonte_encerrar();
    stream_definir_lista(l, 2);
    unsigned ger = stream_lista_geracao();
    if (tocou) stream_vod_tocou(0);
    FonteFalhaSessao *s = fontefalha_sessao_nova(&cfg, 0, -1);
    sondasProvada = 0; resolverOk = 1;
    assert(s && stream_falha_verificar(s, ger, -1, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
    assert(idx == 0 && !strcmp(url, l[0].url) && sondasProvada == !tocou);
    assert(stream_falha_verificar(s, ger, -1, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
    assert(idx == 1 && sondasProvada == 1 + !tocou);
    fontefalha_sessao_liberar(s);
  }
}

static void verificar_audio_continuo(void) {
  static const struct {
    const char *pref, *origem, *reserva;
    int renovar, antecipar;
  } casos[] = {
    {"pt", "pt-BR", "en", 0, 0},
    {"pt", "English,por", "en-US, pt_BR", 1, 1},
    {"pt", "pt", "", 1, 0},
    {"pt", "pt", "und,mul", 1, 0},
    {"pt", "", "en", 1, 0},
    {"pt", "", "", 1, 0},
    {"en", "pt,eng", "Português", 0, 0},
    {"en", "en", "pt,English", 1, 1},
    {"*", "pt", "en", 1, 1}
  };
  FonteFalhaConfig cfg = cfgPadrao(0);
  Stream l[] = {
    mkDireta("2160p HDR", "https://cdn.invalid/a.mkv", 2160, 4000, 0),
    mkDireta("2160p HDR", "https://cdn.invalid/b.mkv", 2160, 4200, 0),
    mkDireta("2160p HDR", "https://cdn.invalid/c.mkv", 2160, 4400, 0)
  }, nova;
  strcpy(l[0].arquivo, "movie.mkv");
  l[0].arquivoReal = 1;
  for (size_t k = 0; k < sizeof casos / sizeof casos[0]; k++) {
    farolacao_fonte_encerrar();
    ling_local_audio(casos[k].pref);
    strcpy(l[0].audioIdiomas, casos[k].origem);
    strcpy(l[1].audioIdiomas, casos[k].reserva);
    // Nem a legenda, nem um rótulo que sugere dublagem provam o áudio.
    strcpy(l[1].legendaIdiomas, "pt,en");
    strcpy(l[1].audioRotulos, "pt,en");
    strcpy(l[1].audioTexto, "pt,en");
    stream_definir_lista(l, 2);
    stream_definir_atual(0);
    unsigned ger = stream_lista_geracao();
    FonteFalhaSessao *s = fontefalha_sessao_nova(&cfg, 0, -1);
    assert(s && stream_falha_semear_manual(s, 0, ger, l[0].url));
    // Após erro real, outro idioma ainda é melhor que nada tocando.
    assert(stream_falha_tem_proxima(s, ger) && stream_proxima_vod(0) == 1);
    assert(stream_falha_proxima_sem_perda(s, ger) == casos[k].antecipar);
    assert(stream_proxima_sem_perda(0) == casos[k].antecipar);
    int idx = -1, serv = -1;
    char url[NV_MEDIA_URL_MAX];
    segundosSonda = 0;
    assert(stream_falha_verificar(s, ger, 0, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
    assert(idx == 1 && segundosSonda);
    fontefalha_sessao_liberar(s);
    renovada = l[0];
    strcpy(renovada.audioIdiomas, l[1].audioIdiomas);
    strcpy(renovada.legendaIdiomas, "pt,en");
    strcpy(renovada.url, "https://cdn.invalid/token-novo");
    assert(stream_vod_renovar(NULL, "tt1", "movie", 0, ger, NULL, NULL, &nova) == casos[k].renovar);
  }
  // O perfil pede pt, mas há uma escolha explícita por en neste título.
  ling_local_audio("pt");
  strcpy(l[0].audioIdiomas, "pt,en");
  strcpy(l[1].audioIdiomas, "pt");
  stream_definir_lista(l, 2);
  stream_definir_atual(0);
  assert(stream_proxima_sem_perda(0));
  stream_continuidade_audio("es", 0);
  assert(stream_proxima_sem_perda(0));
  unsigned ger = stream_lista_geracao();
  renovada = l[0];
  strcpy(renovada.audioIdiomas, "pt");
  strcpy(renovada.url, "https://cdn.invalid/resposta-atrasada");
  assert(stream_vod_renovar(NULL, "tt1", "movie", 0, ger, NULL, NULL, &nova));
  stream_continuidade_audio("eng", 0);
  assert(stream_proxima_vod(0) == 1 && !stream_proxima_sem_perda(0));
  assert(!stream_vod_renovada_aplicar(0, ger, &nova, 1));
  assert(!strcmp(stream_item(0)->url, l[0].url));
  // Uma escolha real também vale sem metadados. Uma tentativa intermediária
  // sem idioma não apaga o áudio confirmado pela pessoa.
  l[0].audioIdiomas[0] = l[1].audioIdiomas[0] = 0;
  strcpy(l[2].audioIdiomas, "pt");
  stream_definir_lista(l, 3);
  stream_definir_atual(0);
  stream_continuidade_audio("en", 1);
  assert(!stream_proxima_sem_perda(0) && stream_proxima_vod(0) == 1);
  assert(stream_automatico_excluir(0));
  stream_definir_atual_automatico(1);
  assert(stream_proxima_vod(1) == 2 && !stream_proxima_sem_perda(1));
  stream_definir_atual(1);
  assert(stream_proxima_sem_perda(1));
  // Outro serviço para o mesmo arquivo pode omitir os selos. Uma
  // contradição explícita de idioma não é mera omissão.
  l[0] = mkHash("2160p HDR", "abcd", 2160, 4000);
  l[0].fileIdx = 2;
  strcpy(l[0].audioIdiomas, "pt");
  renovada = l[0];
  strcpy(renovada.audioIdiomas, "en");
  stream_definir_lista(l, 1);
  stream_definir_atual(0);
  ger = stream_lista_geracao();
  assert(!stream_vod_renovar(NULL, "tt1", "movie", 0, ger, NULL, NULL, &nova));
  renovada.audioIdiomas[0] = 0;
  assert(stream_vod_renovar(NULL, "tt1", "movie", 0, ger, NULL, NULL, &nova));
  // O add-on só declara inglês, a pessoa escolheu português nas faixas do
  // player. O link novo do MESMO arquivo repete a declaração e continua
  // servindo, por hash ou por nome completo e tamanho exato.
  ling_local_audio("en");
  for (int hash = 0; hash <= 1; hash++) {
    l[0] = hash ? mkHash("2160p HDR", "abcd", 2160, 4000)
                : mkDireta("2160p HDR", "https://cdn.invalid/velho", 2160, 4000, 0);
    l[0].fileIdx = hash ? 2 : -1;
    strcpy(l[0].arquivo, "movie.mkv");
    l[0].arquivoReal = 1;
    l[0].tamanhoBytes = 4194304000ULL;
    strcpy(l[0].audioIdiomas, "en");
    renovada = l[0];
    strcpy(renovada.url, "https://cdn.invalid/novo");
    stream_definir_lista(l, 1);
    stream_definir_atual(0);
    ger = stream_lista_geracao();
    stream_continuidade_audio("pt", 1);
    assert(stream_vod_renovar(NULL, "tt1", "movie", 0, ger, NULL, NULL, &nova));
    assert(stream_vod_renovada_aplicar(0, ger, &nova, 1));
    assert(!strcmp(stream_item(0)->url, nova.url));
  }
  // Só o mesmo nome, sem tamanho, não prova que a outra dublagem é a mesma.
  l[0].tamanhoBytes = renovada.tamanhoBytes = 0;
  l[0].infoHash[0] = renovada.infoHash[0] = 0;
  l[0].fileIdx = renovada.fileIdx = -1;
  strcpy(l[0].url, "https://cdn.invalid/velho");
  stream_definir_lista(l, 1);
  stream_definir_atual(0);
  ger = stream_lista_geracao();
  stream_continuidade_audio("pt", 1);
  assert(!stream_vod_renovar(NULL, "tt1", "movie", 0, ger, NULL, NULL, &nova));
  ling_local_audio("");
}

static void verificar_arquivo_no_pacote(void) {
  Stream l[] = {
    mkHash("Extended 2160p", "ABCD", 2160, 3000),
    mkHash("Theatrical 1080p", "abcd", 1080, 3000)
  };
  l[0].fileIdx = 3;
  for (int idx = -1; idx <= 4; idx++) {
    l[1].fileIdx = idx;
    stream_definir_lista(l, 2);
    stream_definir_atual(0);
    assert(stream_proxima_vod(0) == (idx == 3 || idx < 0 ? 1 : -1));
  }
  l[0].fileIdx = l[1].fileIdx = -1;
  stream_definir_lista(l, 2);
  stream_definir_atual(0);
  assert(stream_proxima_vod(0) == 1 && !stream_proxima_sem_perda(0));
}

// O 4K falhou e uma 1080p toca devagar: outra 1080p igual não perde nada dela,
// uma 720p perde. A original não é mais a medida.
static void verificar_rede_lenta_depois_de_descer(void) {
  FonteFalhaConfig cfg = cfgPadrao(0);
  ling_local_audio("*");
  for (int igual = 0; igual <= 1; igual++) {
    Stream l[] = {
      mkDireta("2160p HDR", "https://cdn.invalid/4k.mkv", 2160, 9000, 0),
      mkDireta("1080p SDR", "https://cdn.invalid/a.mkv", 1080, 3000, 0),
      mkDireta(igual ? "1080p SDR" : "720p SDR", "https://cdn.invalid/b.mkv", igual ? 1080 : 720, 3000, 0)
    };
    stream_definir_lista(l, 3);
    stream_definir_atual(0);
    unsigned ger = stream_lista_geracao();
    FonteFalhaSessao *s = fontefalha_sessao_nova(&cfg, 0, -1);
    assert(s && stream_falha_semear_manual(s, 0, ger, l[0].url));
    assert(stream_automatico_excluir(0));
    stream_definir_atual_automatico(1);
    assert(stream_falha_tem_proxima(s, ger) && stream_proxima_vod(1) == 2);
    assert(stream_proxima_mesma(1) == igual);
    assert(stream_falha_proxima_mesma(s, ger) == igual);
    fontefalha_sessao_liberar(s);
  }
  ling_local_audio("");
}

// Depois do erro: a maior dentro da qualidade máxima, não a maior de todas.
static void verificar_descida_no_teto(void) {
  Stream l[] = {
    mkDireta("1080p HDR", "https://cdn.invalid/origem.mkv", 1080, 4000, 0),
    mkDireta("720p SDR", "https://cdn.invalid/720.mkv", 720, 1500, 0),
    mkDireta("2160p SDR", "https://cdn.invalid/2160.mkv", 2160, 9000, 0),
    mkDireta("1080p SDR", "https://cdn.invalid/1080.mkv", 1080, 3000, 0)
  };
  FonteFalhaConfig cfg = cfgPadrao(0);
  ling_local_audio("*");
  for (int teto = 0; teto <= 1; teto++) {
    int esperada = teto ? 3 : 2, idx = -1, serv = -1;
    char url[NV_MEDIA_URL_MAX];
    qualidadeCfg = teto ? "1080p" : "Automatica";
    stream_definir_lista(l, 4);
    stream_definir_atual(0);
    unsigned ger = stream_lista_geracao();
    assert(stream_proxima_vod(0) == esperada && !stream_proxima_mesma(0));
    FonteFalhaSessao *s = fontefalha_sessao_nova(&cfg, 0, -1);
    assert(s && stream_falha_semear_manual(s, 0, ger, l[0].url));
    assert(!stream_falha_proxima_mesma(s, ger));
    assert(stream_falha_verificar(s, ger, -1, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
    assert(idx == esperada);
    fontefalha_sessao_liberar(s);
    // O conserto do Sense segue a mesma ordem, não a da folha.
    farolacao_fonte_encerrar();
    assert(farolacao_fonte_executar_auto(FAROL_A_PROXIMA_FONTE));
    assert(stream_farol_troca_escolheu(&idx) && idx == esperada);
    farolacao_fonte_encerrar();
  }
  qualidadeCfg = "Automatica";
  ling_local_audio("");
}

// Dentro da qualidade máxima, a 2160p HDR não é "sem perda" para uma 1080p HDR:
// a 1080p SDR vem antes. Sem ela a 2160p ainda serve, por último.
static void verificar_teto_antes_da_faixa(void) {
  FonteFalhaConfig cfg = cfgPadrao(0);
  ling_local_audio("*");
  for (int teto = 0; teto <= 1; teto++) for (int so = 0; so <= 1; so++) {
    Stream l[] = {
      mkDireta("1080p HDR", "https://cdn.invalid/origem.mkv", 1080, 4000, 0),
      mkDireta("2160p HDR", "https://cdn.invalid/2160.mkv", 2160, 9000, 0),
      mkDireta("1080p SDR", "https://cdn.invalid/1080.mkv", 1080, 3000, 0)
    };
    int idx = -1, serv = -1, esperada = teto && !so ? 2 : 1;
    char url[NV_MEDIA_URL_MAX];
    qualidadeCfg = teto ? "1080p" : "Automatica";
    stream_definir_lista(l, so ? 2 : 3);
    stream_definir_atual(0);
    unsigned ger = stream_lista_geracao();
    assert(stream_proxima_vod(0) == esperada);
    // Com o filme andando, passar do limite não conta como manter.
    assert(stream_proxima_mesma(0) == !teto);
    assert(!teto || !stream_troca_sem_perda(ger, 0, 1));
    FonteFalhaSessao *s = fontefalha_sessao_nova(&cfg, 0, -1);
    assert(s && stream_falha_semear_manual(s, 0, ger, l[0].url));
    assert(stream_falha_proxima_mesma(s, ger) == !teto);
    assert(stream_falha_verificar(s, ger, -1, NULL, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
    assert(idx == esperada);
    fontefalha_sessao_liberar(s);
    // Quem já toca acima do limite não perde nada com outra igual.
    stream_definir_atual(1);
    assert(stream_proxima_vod(1) >= 0);
  }
  qualidadeCfg = "Automatica";
  ling_local_audio("");
}

static void verificar_renovacao(void) {
  Stream velha = mkDireta("Extended HDR", "https://cdn.invalid/antiga", 2160, 3000, 0), nova;
  strcpy(velha.arquivo, "movie.mkv");
  velha.arquivoReal = 1;
  strcpy(velha.videoHash, "0123456789abcdef");
  stream_definir_lista(&velha, 1);
  unsigned ger = stream_lista_geracao();
  renovada = velha;
  strcpy(renovada.url, "https://cdn.invalid/nova");
  assert(stream_vod_renovar(NULL, "tt1", "movie", 0, ger, NULL, NULL, &nova));
  assert(!strcmp(nova.url, renovada.url));
  strcpy(renovada.rotulo, "Versão Estendida");
  renovada.descricao[0] = 0;
  assert(stream_vod_renovar(NULL, "tt1", "movie", 0, ger, NULL, NULL, &nova));
  renovada.rotulo[0] = 0;
  assert(stream_vod_renovar(NULL, "tt1", "movie", 0, ger, NULL, NULL, &nova));
  strcpy(renovada.videoHash, "0123456789abcdee");
  assert(!stream_vod_renovar(NULL, "tt1", "movie", 0, ger, NULL, NULL, &nova));
  renovada = velha;
  renovada.altura = 1080;
  assert(!stream_vod_renovar(NULL, "tt1", "movie", 0, ger, NULL, NULL, &nova));
  renovada.altura = 2160;
  strcpy(renovada.rotulo, "Theatrical HDR");
  renovada.descricao[0] = 0;
  assert(!stream_vod_renovar(NULL, "tt1", "movie", 0, ger, NULL, NULL, &nova));
  // O automático desceu do 4K para esta 1080p em outro idioma. O link novo
  // da mesma fonte vale, sem exigir a altura nem a dublagem da original.
  Stream l[] = {
    mkDireta("2160p HDR", "https://cdn.invalid/4k", 2160, 9000, 0),
    mkDireta("1080p SDR", "https://cdn.invalid/1080", 1080, 3000, 0)
  };
  ling_local_audio("pt");
  strcpy(l[0].audioIdiomas, "pt");
  strcpy(l[1].audioIdiomas, "en");
  strcpy(l[1].arquivo, "menor.mkv");
  stream_definir_lista(l, 2);
  stream_definir_atual(0);
  assert(stream_automatico_excluir(0));
  assert(!stream_proxima_mesma(0) && stream_proxima_vod(0) == 1);
  stream_definir_atual_automatico(1);
  ger = stream_lista_geracao();
  renovada = l[1];
  strcpy(renovada.url, "https://cdn.invalid/1080-novo");
  assert(stream_vod_renovar(NULL, "tt1", "movie", 1, ger, NULL, NULL, &nova));
  assert(stream_vod_renovada_aplicar(1, ger, &nova, 1));
  assert(!strcmp(stream_item(1)->url, renovada.url));
  ling_local_audio("");
  // Um serviço que não repete os selos do mesmo arquivo não impede renovar.
  velha = mkHash("Extended 2160p DV", "ABCD", 2160, 3000);
  velha.fileIdx = 7;
  renovada = mkHash("Video", "abcd", 0, 3000);
  renovada.fileIdx = 7;
  stream_definir_lista(&velha, 1);
  ger = stream_lista_geracao();
  assert(stream_vod_renovar(NULL, "tt2", "movie", 0, ger, NULL, NULL, &nova));
  assert(nova.url[0] && nova.fileIdx == 7);
}

// Rede lenta com o filme andando: resolução desconhecida ou corte declarado
// só de um lado não valem a troca. Depois do erro a fonte ainda serve.
static void verificar_rede_lenta_incerta(void) {
  static const struct { const char *a, *b; int alt, mantem; } casos[] = {
    {"2160p", "Video", 0, 0},
    {"2160p Theatrical", "2160p", 2160, 0},
    {"2160p", "2160p Theatrical", 2160, 0},
    {"2160p Theatrical", "2160p Theatrical", 2160, 1}
  };
  ling_local_audio("*");
  FonteFalhaConfig cfg = cfgPadrao(0);
  for (size_t k = 0; k < sizeof casos / sizeof casos[0]; k++) {
    farolacao_fonte_encerrar();
    Stream l[] = {
      mkDireta(casos[k].a, "https://cdn.invalid/a.mkv", 2160, 4000, 0),
      mkDireta(casos[k].b, "https://cdn.invalid/b.mkv", casos[k].alt, 4200, 0)
    };
    stream_definir_lista(l, 2);
    stream_definir_atual(0);
    unsigned ger = stream_lista_geracao();
    FonteFalhaSessao *s = fontefalha_sessao_nova(&cfg, 0, -1);
    assert(s && stream_falha_semear_manual(s, 0, ger, l[0].url));
    assert(stream_proxima_mesma(0) == casos[k].mantem);
    assert(stream_falha_proxima_mesma(s, ger) == casos[k].mantem);
    assert(stream_proxima_vod(0) == 1);
    fontefalha_sessao_liberar(s);
  }
  ling_local_audio("");
}

// Rede fraca: a maior que cabe, da mesma versão e com o 5.1 declarado. Sem
// nenhuma, a ordem da rede lenta.
static int leveFila(int sessao, int teto, int surround, int *tem) {
  FonteFalhaConfig cfg = cfgPadrao(0);
  unsigned ger = stream_lista_geracao();
  int idx = -1, serv = -1;
  char url[NV_MEDIA_URL_MAX];
  FonteFalhaSessao *s = sessao ? fontefalha_sessao_nova(&cfg, 0, -1) : NULL;
  if (sessao) assert(s && stream_falha_semear_manual(s, 0, ger, stream_item(0)->url));
  *tem = stream_tem_leve(s, ger, 0, teto, surround);
  assert(!stream_tem_leve(s, ger + 1, 0, teto, surround));   // lista trocada
  assert(stream_tem_leve(s, ger, 0, teto, surround) == *tem);
  if (!sessao) {
    idx = stream_verificar_proxima_vod_pedido(0, 4, NULL, nv_perfil_sessao_ler(), ger, 3, NULL, NULL);
    assert(stream_troca_leve(ger, 0, idx) == *tem && !stream_troca_leve(ger + 1, 0, idx) && !stream_troca_leve(ger, 0, 0));
    // Com o filme tocando (4): so a leve serve, nunca a de mesma qualidade.
    assert(stream_verificar_proxima_vod_pedido(0, 4, NULL, nv_perfil_sessao_ler(), ger, 4, NULL, NULL) == (*tem ? idx : -1));
    return idx;
  }
  if (stream_falha_verificar_pedido(s, ger, -1, NULL, NULL, &idx, &serv, url, sizeof url, -3) != FONTEFALHA_PROXIMA) idx = -1;
  fontefalha_sessao_liberar(s);
  // Com o filme tocando: so as leves. Sem nenhuma, nenhuma rota e gasta.
  s = fontefalha_sessao_nova(&cfg, 0, -1);
  assert(s && stream_falha_semear_manual(s, 0, ger, stream_item(0)->url));
  { int so = -1, antes = fontefalha_tentativas(s);
    int r = stream_falha_verificar_pedido(s, ger, -1, NULL, NULL, &so, &serv, url, sizeof url, FONTE_LEVE_SO);
    assert((r == FONTEFALHA_PROXIMA) == *tem && (!*tem || so == idx));
    assert(fontefalha_tentativas(s) == antes + *tem); }
  fontefalha_sessao_liberar(s);
  return idx;
}
static void verificar_fonte_leve(void) {
  ling_local_audio("*");
  for (int sessao = 0; sessao <= 1; sessao++) {
    Stream l[] = {
      mkDireta("2160p DDP5.1 40 Mbps", "https://cdn.invalid/4k.mkv", 2160, 18000, 0),
      mkDireta("2160p DDP5.1 B 38 Mbps", "https://cdn.invalid/4kb.mkv", 2160, 17000, 0),
      mkDireta("1080p AAC2.0 9 Mbps", "https://cdn.invalid/st.mkv", 1080, 4000, 0),
      mkDireta("720p DDP5.1 3 Mbps", "https://cdn.invalid/720.mkv", 720, 1500, 0),
      mkDireta("1080p DDP5.1 8 Mbps", "https://cdn.invalid/1080.mkv", 1080, 3500, 0),
      mkDireta("1080p DDP5.1 C", "https://cdn.invalid/sem.mkv", 1080, 0, 0)
    };
    int tem, k[6];
    stream_definir_lista(l, 6);
    stream_definir_atual(0);
    for (int i = 0; i < 6; i++) k[i] = stream_kbps(stream_item(i));
    assert(k[0] > k[1] && k[1] > k[2] && k[2] > k[4] && k[4] > k[3] && k[3] > 0 && !k[5]);
    assert(leveFila(sessao, k[2], 1, &tem) == 4 && tem);      // a estéreo é maior, mas perde o 5.1
    stream_definir_lista(l, 6); stream_definir_atual(0);
    assert(leveFila(sessao, k[2], 0, &tem) == 2 && tem);
    stream_definir_lista(l, 6); stream_definir_atual(0);
    assert(leveFila(sessao, k[3], 1, &tem) == 3 && tem);
    stream_definir_lista(l, 6); stream_definir_atual(0);
    assert(leveFila(sessao, k[3] - 1, 1, &tem) == 1 && !tem);   // nenhuma cabe: a de mesma qualidade
  }
  ling_local_audio("");
}

int main(int argc, char **argv) {
  assert(argc == 2);
  fontefalha_dir(argv[1]);
  reproduzir_p1_2_acao(FAROL_A_PROXIMA_FONTE);
  reproduzir_p1_2_acao(FAROL_A_FONTE_MENOR);
  reproduzir_p1_2_torrent_escolhida_e_failover();
  verificar_p2_3_e_p2_4();
  verificar_auto_multi_debrid_mesmo_torrent();
  verificar_usenet_e_orcamento_da_sonda();
  verificar_continuidade();
  verificar_botao_manual();
  verificar_dados_incompletos();
  verificar_faixa_desconhecida();
  verificar_reserva_hdr_dv();
  verificar_voltar_na_sonda();
  verificar_prova_recente();
  verificar_audio_continuo();
  verificar_arquivo_no_pacote();
  verificar_descida_no_teto();
  verificar_teto_antes_da_faixa();
  verificar_arquivo_de_outra_obra();
  verificar_rede_lenta_depois_de_descer();
  verificar_rede_lenta_incerta();
  verificar_fonte_leve();
  verificar_renovacao();
  stream_definir_lista(NULL, 0);
  puts("farol_acao_fonte_streams: PASS (Farol, multi-debrid, Usenet, continuidade e escolha manual)");
  return 0;
}
