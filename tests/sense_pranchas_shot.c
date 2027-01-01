// SENSE · sobreposicao com as pranchas do Fluxo 04 (O1-01, O2..O7, D8-09/10 e a
// pilula da ilha I1/I2).
//
// Cada cena e montada com os MESMOS textos, numeros e cartazes da prancha: as
// respostas entram pelo gancho de captura e o estado das cenas interativas
// (Escolha 5, sofa, TV, mix, janela, saude) e trocado no linker por --wrap, sem
// passar pelo motor. Assim a captura pode ser posta sobre o PNG da prancha.
//
//   sense_pranchas_shot <saida> <pasta-dos-recortes> [filtro]
//   NUVIO_SHOT_SOLIDO=1 captura no material Solido; NUVIO_SHOT_CONTORNO=1 liga o
//   Contorno do vidro; NUVIO_SHOT_REDUZIDO=1 liga o movimento reduzido;
//   NUVIO_SHOT_MOTION=1 grava os quadros da troca de cena.
//   NUVIO_SHOT_RECTS=1 imprime os retangulos dos alvos (para recortar os cartazes
//   e retratos das proprias pranchas).
#include "agenda.h"
#include "ajustes.h"
#include "catalogo.h"
#include "dados.h"
#include "idioma.h"
#include "ilha.h"
#include "perfis.h"
#include "redesaude.h"
#include "senseacao.h"
#include "sensesaude.h"
#include "senseui.h"
#include "video.h"
#include "fluxo00_shot_common.h"
#include <sys/stat.h>
#include <time.h>

void senseacao_shot_definir_estado(SenseEstado estado, const SenseResposta *resp);
void senseui_shot_limpar_frase(void);
int  senseui_shot_definir_foco(int tipo, int idx);
void senseui_shot_hora(const char *hhmm);
void senseui_shot_inicial(const char *inicial);
void senseui_shot_definir_frase(const char *txt);
void senseui_shot_set_ouvindo(int on);
int  senseui_shot_n_alvos(void);
int  senseui_shot_targ_rect(int tipo, int idx, float *x, float *y, float *w, float *h);
void perfis_teste_definir(const char *const *nomes, const int *pin, int quantos, int ativo_);

// Mesma ordem do enum de alvos de senseui.c.
enum { T_NENHUM, T_INPUT, T_CENTRAL, T_LIMPAR, T_DESFAZER, T_NAV, T_RETOMAR, T_COMPARAR, T_TITULO, T_E5, T_E5_FIM,
       T_SOFA, T_COMBINAR, T_SOFA_FIM, T_TV_APLICAR, T_TV_DESFAZER, T_MIX_TIPO, T_MIX_CARD, T_MIX_SORTEAR, T_MIX_FIXAR,
       T_MIX_DESFAZER, T_ANT, T_PROX, T_CANCELAR, T_TENTAR, T_VER_SAUDE, T_SEC, T_PERGUNTA, T_PULAR, T_IDLE_ANT,
       T_IDLE_PROX, T_SUG_IDLE, T_SUG, T_DIAL };

// ---------------------------------------------------- estado sintetico ------
static struct {
  int e5, e5n; const char *e5sel;            /* ids marcados, "k" por digito */
  int sofa, sofaN, sofaSel, sofaBloq;        /* mascara de marcados; indice impedido */
  int tv, tvPag, tvAplicado;
  int mix, mixFixado;
  int pag, pagTot, janela, saude, saudeSit, avatares, real;
  int ilha; const char *ilhaTxt;             /* estado da pilula do relogio (I1/I2) */
} E;
static char ARTE[400];

int __wrap_senseacao_escolha5_ativo(void) { return E.e5; }
int __wrap_senseacao_escolha5_contagem(void) { return E.e5n; }
int __wrap_senseacao_escolha5_selecionado(const char *tipo, const char *imdb) {
  (void)tipo;
  return E.e5sel && imdb[0] && strchr(E.e5sel, imdb[strlen(imdb) - 1]) != NULL;
}
int __wrap_senseacao_sofa_ativo(void) { return E.sofa; }
int __wrap_senseacao_sofa_slot_n(void) { return E.sofaN; }
int __wrap_senseacao_sofa_contagem(void) { int n = 0; for (int i = 1; i <= 8; i++) n += (E.sofaSel >> i) & 1; return n; }
static const char *const NOMES[8] = { "Você", "Ana", "Bruno", "Carla", "Diego", "Elisa", "Fábio", "Gabi" };
int __wrap_senseacao_sofa_slot(int pos, int *ix, char *nome, size_t cap, int *est, int *sel) {
  if (pos < 0 || pos >= E.sofaN) return 0;
  if (ix) *ix = pos + 1;
  if (nome) snprintf(nome, cap, "%s", NOMES[pos]);
  if (est) *est = E.sofaBloq == pos + 1 ? 5 : 1;
  if (sel) *sel = (E.sofaSel >> (pos + 1)) & 1;
  return 1;
}
int __wrap_senseacao_tv_ativo(void) { return E.tv; }
int __wrap_senseacao_tv_aplicado(void) { return E.tvAplicado; }
int __wrap_senseacao_tv_proposta_n(void) { return 2; }
int __wrap_senseacao_tv_proposta_linha(int pos, char *dst, size_t cap) {
  snprintf(dst, cap, "%s", pos ? "Prioridade · Equilíbrio → Início rápido (2 de 3 extensões lentas)" : "Fontes HDR · Preferir → Evitar (sem HDR e DV)");
  return 1;
}
int __wrap_senseacao_tv_linha_n(void) { return E.tvPag ? 3 : 4; }
int __wrap_senseacao_tv_linha(int pos, char *nome, size_t nc, char *res, size_t rc, char *val, size_t vc, char *just, size_t jc, int *est) {
  static const struct { const char *n, *v, *j; int e; } L[7] = {
    { "Vídeo", "HEVC e AV1 disponíveis", "Detectado pelo decodificador", 1 },
    { "HDR/DV", "Sem HDR10 ou Dolby Vision", "Ausente no decodificador", 2 },
    { "Áudio", "AC-3 e E-AC-3, sem TrueHD", "Detectado na saída de áudio", 1 },
    { "DTS/Atmos", "Sem DTS ou Atmos", "Ausente na saída de áudio", 2 },
    { "Memória/GPU", "Leitura indisponível nesta TV", "Fora dos ajustes", 2 },
    { "Rede", "TV conectada à internet", "Velocidade não medida", 0 },
    { "Extensões", "2 de 3 lentas · mediana de 2.400 ms", "3 extensões medidas agora", 1 },
  };
  int k = pos + (E.tvPag ? 4 : 0);
  if (k > 6) return 0;
  snprintf(nome, nc, "%s", L[k].n); snprintf(res, rc, "%s", ""); snprintf(val, vc, "%s", L[k].v); snprintf(just, jc, "%s", L[k].j);
  *est = L[k].e;
  return 1;
}
int __real_senseui_ilha_estado(char *txt, size_t tam);
int __wrap_senseui_ilha_estado(char *txt, size_t tam) {
  if (!E.ilha) return __real_senseui_ilha_estado(txt, tam);
  if (txt && tam) snprintf(txt, tam, "%s", E.ilhaTxt ? E.ilhaTxt : "");
  return E.ilha;
}
static int horaPrancha;   /* o relogio da ilha marca 21:33, como nas pranchas */
struct tm *__real_localtime_r(const time_t *t, struct tm *lt);
struct tm *__wrap_localtime_r(const time_t *t, struct tm *lt) {
  struct tm *r = __real_localtime_r(t, lt);
  if (r && horaPrancha) { r->tm_hour = 21; r->tm_min = 33; }
  return r;
}
int __wrap_senseacao_mix_ativo(void) { return E.mix; }
int __wrap_senseacao_mix_tipo(void) { return 0; }
int __wrap_senseacao_mix_fixado(void) { return E.mixFixado; }
int __wrap_senseacao_pagina_atual(void) { return E.pag; }
int __wrap_senseacao_pagina_total(void) { return E.pagTot; }
int __real_senseacao_janela_segundos(void);
int __wrap_senseacao_janela_segundos(void) { return E.real ? __real_senseacao_janela_segundos() : E.janela * 60; }
/* o player das cenas pelo caminho real (R-*): so o que o motor le dele */
static struct { int aberto, tocando, falhou; unsigned buf; VideoStats vs; int mbps; unsigned lat; } PL;
int __wrap_player_aberto(void) { return PL.aberto; }
int __wrap_video_tocando(void) { return PL.tocando; }
int __wrap_video_falhou(void) { return PL.falhou; }
unsigned __wrap_video_bufferando_ms(void) { return PL.buf; }
void __wrap_video_estatisticas(VideoStats *v) { if (PL.aberto) *v = PL.vs; else video_stats_vazio(v); }
int __wrap_rede_hosts_ler(RedeHost *h, int max) { if (!PL.lat || max < 1) return 0; memset(h, 0, sizeof *h); h->tipicoMs = PL.lat; return 1; }
void __wrap_stream_farol_fatos(int *a, int *b, int *c, int *d, int *e, int *f, int *g, int *h, int *i, int *j, int *k, int *v) {
  *a = *b = *c = *d = *e = *f = *g = *h = *i = *j = *k = 0; *v = PL.mbps;
}
unsigned __wrap_sensesaude_prazo_ref_ms(void) { return 1000u; }
GLuint __wrap_avatar_store_textura(int indice) {
  char p[500];
  if (!E.avatares || indice < 1 || indice > 8) return 0;
  snprintf(p, sizeof p, "%s/av-%d.png", ARTE, indice);
  return tex_obter(p);
}
int __wrap_senseacao_saude_linhas(SenseSaudeLinha *o, int max) {
  static const struct { const char *n; int e; unsigned ms; } L[8] = {
    { "Torrentio", SENSE_SAUDE_FORA, 0 }, { "Comet", SENSE_SAUDE_LENTO, 840 }, { "MediaFusion", SENSE_SAUDE_OK, 210 }, { "Orion", SENSE_SAUDE_OK, 320 },
    { "Jackettio", SENSE_SAUDE_OK, 260 }, { "TorBox", SENSE_SAUDE_OK, 180 }, { "Peerflix", SENSE_SAUDE_OK, 400 }, { "Cinemeta", SENSE_SAUDE_OK, 120 } };
  time_t t = time(NULL); struct tm tm; int falta;
  if (max < 8) return 0;
  localtime_r(&t, &tm);
  falta = (21 * 60 + 34) * 60 - (tm.tm_hour * 3600 + tm.tm_min * 60 + tm.tm_sec) + 20;
  if (falta < 0) falta += 86400;
  memset(o, 0, 8 * sizeof *o);
  for (int i = 0; i < 8; i++) {
    snprintf(o[i].nome, sizeof o[i].nome, "%s", L[i].n);
    snprintf(o[i].chave, sizeof o[i].chave, "k%d", i);
    o[i].origem = SENSE_SAUDE_ADDON; o[i].estado = L[i].e; o[i].medianaMs = L[i].ms; o[i].respostas = L[i].ms ? 3 : 0;
    if (E.saudeSit == 3) { o[i].estado = SENSE_SAUDE_OK; o[i].respostas = 3; o[i].medianaMs = i == 0 ? 340 : i == 1 ? 290 : L[i].ms; continue; }   /* D8-10 */
    if (i == 0) { o[i].quarentena = 1; o[i].restamS = (unsigned)falta; }
    if (E.saudeSit) o[i].estado = E.saudeSit == 1 ? SENSE_SAUDE_OFFLINE : SENSE_SAUDE_SEM_MEDIDA;   /* D8-19, D8-20 */
    if (E.saudeSit == 2) { o[i].respostas = 0; o[i].medianaMs = 0; o[i].quarentena = 0; }
  }
  return 8;
}

// ---------------------------------------------------------- montagem --------
static Fluxo00Shot Q;
static Uint32 REL = 1000;
static uint64_t GEN = 500;
static const char *SAIDA, *FILTRO;
static SenseResposta R;
static SenseBloco *B;

static void nova(int en) {
  memset(&R, 0, sizeof R); memset(&E, 0, sizeof E);
  R.nBlocos = 1; B = &R.blocos[0]; E.pagTot = 1;
  { char aj[200];
    snprintf(aj, sizeof aj, "performanceAutoVersaoLocal 1\nidioma %d\nvidroLocal %d\nanimacoes %d\nvidroContornoLocal %d\n", en ? 1 : 0,
             getenv("NUVIO_SHOT_SOLIDO") ? 1 : 0, getenv("NUVIO_SHOT_REDUZIDO") ? 1 : 0, getenv("NUVIO_SHOT_CONTORNO") ? 0 : 1);
    dados_gravar("ajustes.txt", aj); }
  ajustes_dir(getenv("NUVIO_DADOS"));
}
static void tit(SenseBloco *b, const char *arte, int k, const char *nome, const char *sub) {
  SenseTitulo *t = &b->titulos[b->nTitulos++];
  snprintf(t->titulo, sizeof t->titulo, "%s", nome);
  snprintf(t->motivo, sizeof t->motivo, "%s", sub ? sub : "");
  snprintf(t->tipo, sizeof t->tipo, "movie");
  snprintf(t->imdb, sizeof t->imdb, "tt%d", k);
  snprintf(t->poster, sizeof t->poster, "%s/%s-%d.png", ARTE, arte, k);
  t->catIndice = -1;
}
static void fato(const char *k, const char *v) {
  snprintf(B->fatos[B->nFatos][0], 96, "%s", k); snprintf(B->fatos[B->nFatos][1], 96, "%s", v); B->nFatos++;
}
static void sug(const char *s) { snprintf(R.sugestoes[R.nSugestoes++], 80, "%s", s); }
#define FALA(s) snprintf(R.fala, sizeof R.fala, "%s", s)
#define CAB(s) snprintf(B->cabecalho, sizeof B->cabecalho, "%s", s)
#define CORPO(s) snprintf(B->corpo, sizeof B->corpo, "%s", s)
#define RESUMO(s) snprintf(B->acaoResumo, sizeof B->acaoResumo, "%s", s)

static void quadro(void) {
  fluxo00_shot_quadro(Q, REL);
  gfx_cor((GfxRect){ 0, 0, 1920, 1080 }, 0, 0.05f, 0.05f, 0.05f, 1);
  gfx_luz_canto((GfxRect){ 0, 0, 1920, 1080 }, 0, 700, 300, 900, 0.34f, 0.24f, 0.16f, 0.5f);
}
static void passo(int n) { while (n--) { REL += 20; senseui_atualizar(0.02f, REL); } }
static void salvar(const char *nome) {
  char p[900];
  for (int i = 0; i < 60; i++) {
    int pend = 0;
    quadro(); senseui_desenhar(REL);
    tex_novo_quadro(); tex_bombear(8); SDL_Delay(6);
    tex_estatisticas(NULL, &pend, NULL, NULL, NULL);
    if (!pend && i > 5) break;
  }
  quadro(); senseui_desenhar(REL);
  snprintf(p, sizeof p, "%s/%s.png", SAIDA, nome);
  fluxo00_shot_png(Q, p);
  printf("[shot] %s\n", nome);
}
static int quer(const char *nome) { return !FILTRO || strstr(nome, FILTRO) != NULL; }
static void foto(const char *nome, const char *frase, const char *hora, int foco, int idx) {
  if (!quer(nome)) return;
  R.geracao = ++GEN;
  senseui_shot_limpar_frase();
  senseui_shot_hora(hora);
  senseui_shot_inicial("M");
  senseacao_shot_definir_estado(SENSE_EST_PRONTO, &R);
  if (!senseui_aberto()) senseui_abrir(0);
  senseui_shot_definir_frase(frase);
  passo(60);
  if (foco) senseui_shot_definir_foco(foco, idx);
  passo(80);
  if (getenv("NUVIO_SHOT_RECTS"))
    for (int k = 0; k < 24; k++) {
      static const int T[4] = { T_TITULO, T_E5, T_MIX_CARD, T_SOFA };
      float x, y, w, h;
      for (int t = 0; t < 4; t++)
        if (senseui_shot_targ_rect(T[t], k, &x, &y, &w, &h)) printf("RECT %s %d %d %.1f %.1f %.1f %.1f\n", nome, t, k, x, y, w, h);
    }
  salvar(nome);
}
// ---- PELO CAMINHO REAL (R-*): a frase entra em senseacao_pedir, como a voz, o
//      teclado e os chips, e o motor monta a cena com o catalogo, a hora e o
//      player. Nada de resposta pronta.
static time_t HORA;
static long long horaReal(void) { return (long long)HORA; }
static void obraCat(CatItem *c, const char *id, const char *tipo, const char *nome, const char *arte, int k, const char *meta, const char *gen, int nota) {
  memset(c, 0, sizeof *c);
  snprintf(c->imdb, sizeof c->imdb, "%s", id); snprintf(c->tipo, sizeof c->tipo, "%s", tipo);
  snprintf(c->titulo, sizeof c->titulo, "%s", nome); snprintf(c->meta, sizeof c->meta, "%s", meta);
  snprintf(c->genero, sizeof c->genero, "%s", gen); c->nota = nota;
  snprintf(c->poster, sizeof c->poster, "%s/%s-%d.png", ARTE, arte, k);
}
static void catalogoReal(void) {
  static CatItem c[10];
  static CatFileira f[1];
  struct tm lt;
  obraCat(&c[0], "tt9100001", "series", "Ruptura", "WKvNe", 0, "2022", "Drama", 87);
  c[0].progresso = 55; c[0].temporada = 2; c[0].episodio = 4; c[0].restanteMin = 22;
  { time_t o = HORA - 86400; localtime_r(&o, &lt); lt.tm_hour = 23; lt.tm_min = 10; c[0].retomadoMs = (long long)mktime(&lt) * 1000; }
  snprintf(c[0].sinopse, sizeof c[0].sinopse, "Funcionários de uma empresa esquecem a vida pessoal no trabalho e o trabalho em casa. Quando um colega some, Mark começa a juntar as duas metades.");
  obraCat(&c[1], "tt9100002", "movie", "Duna: Parte Dois", "tNHPB", 0, "2024 · 166 min", "Ficção científica", 82);
  snprintf(c[1].provNome, sizeof c[1].provNome, "Max");
  obraCat(&c[2], "tt9100003", "movie", "Oppenheimer", "z0ztCB", 0, "2023 · 180 min", "Drama", 81);
  obraCat(&c[3], "tt9100004", "movie", "A Chegada", "UWCYc", 0, "2016 · 116 min", "Ficção científica", 76);
  snprintf(c[3].provNome, sizeof c[3].provNome, "Prime Video"); snprintf(c[3].direcao, sizeof c[3].direcao, "Denis Villeneuve");
  obraCat(&c[4], "tt9100005", "movie", "Vidas Passadas", "UWCYc", 1, "2023 · 106 min", "Romance", 78);
  snprintf(c[4].provNome, sizeof c[4].provNome, "Netflix"); snprintf(c[4].direcao, sizeof c[4].direcao, "Celine Song");
  obraCat(&c[5], "tt9100006", "movie", "Fale Comigo", "HIAFt", 0, "2023 · 95 min", "Terror", 71);
  obraCat(&c[6], "tt9100007", "movie", "Cães de Aluguel", "HIAFt", 1, "1992 · 99 min", "Crime", 81);
  memset(&f[0], 0, sizeof f[0]); f[0].ini = 0; f[0].n = 7;
  snprintf(f[0].titulo, sizeof f[0].titulo, "Catálogo");
  cat_definir_tudo(c, 7, f, 1);
}
static void fotoReal(const char *nome, const char *frase, const char *hora, int teclasDir) {
  if (!quer(nome)) return;
  nova(0); E.real = 1; E.pagTot = 0;
  senseacao_shot_definir_estado(SENSE_EST_LIVRE, NULL);
  senseui_shot_limpar_frase(); senseui_shot_hora(hora); senseui_shot_inicial("M");
  senseui_abrir_frase(frase);
  passo(60);
  while (teclasDir-- > 0) { SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RIGHT; senseui_evento(&e); passo(5); }
  passo(80);
  salvar(nome);
}
static void tocar(int seg, unsigned buf, int pct) { PL.buf = buf; PL.vs.bufferPct = pct; passo(seg * 50); }
static void cenasReais(void) {
  struct tm lt;
  time_t t = time(NULL);
  localtime_r(&t, &lt); lt.tm_hour = 21; lt.tm_min = 40; lt.tm_sec = 0; HORA = mktime(&lt);
  senseacao_teste_relogio(horaReal);
  catalogoReal();
  agenda_registrar("tt9100003", "Oppenheimer", "", "", 0, 0, "", "2099-12-12", "");
  memset(&PL, 0, sizeof PL); video_stats_vazio(&PL.vs);
  fotoReal("R-O2-01", "me fala sobre Ruptura", "20:14", 0);
  fotoReal("R-O2-04", "comparar A Chegada e Vidas Passadas", "20:14", 0);
  fotoReal("R-O2-05", "comparar A Chegada, Vidas Passadas e Oppenheimer", "20:14", 1);
  fotoReal("R-O3-01", "continuar Ruptura", "20:14", 0);
  fotoReal("R-O3-02", "abrir Duna Parte Dois", "20:14", 0);
  fotoReal("R-O3-03", "abrir Oppenheimer", "20:14", 0);
  fotoReal("R-O6-05", "O que dá tempo de ver até 23h30?", "21:40", 0);
  fotoReal("R-O6-06", "O que dá tempo de ver até 22h?", "21:40", 0);
  fotoReal("R-O7-06", "Por que o vídeo está travando?", "20:14", 0);
  /* a fonte respondeu em 0,4 s e o video falhou antes do 1o quadro */
  PL.aberto = 1; PL.mbps = 38; PL.lat = 42; PL.vs.primeiroByteMs = 420;
  passo(150); PL.falhou = 1; passo(60);
  fotoReal("R-O7-04", "Por que o vídeo não abre?", "20:14", 0);
  /* Samsung: so a porcentagem; tres pausas em 30 s */
  memset(&PL, 0, sizeof PL); video_stats_vazio(&PL.vs); passo(10); PL.aberto = PL.tocando = 1;
  tocar(4, 0, 96); tocar(3, 0, 70); tocar(1, 300, 2); tocar(3, 0, 65); tocar(4, 0, 95); tocar(1, 300, 2);
  tocar(3, 0, 66); tocar(4, 0, 94); tocar(1, 300, 2); tocar(3, 0, 32); tocar(3, 0, 36);
  if (quer("R-O7-05")) {   /* a pergunta chega com o historico ja medido */
    nova(0); E.real = 1; E.pagTot = 0;
    senseui_shot_limpar_frase(); senseui_shot_hora("20:14"); senseui_shot_inicial("M");
    senseui_abrir_frase("Por que o vídeo está travando?"); passo(140); salvar("R-O7-05");
  }
  memset(&PL, 0, sizeof PL); video_stats_vazio(&PL.vs); passo(60);
  senseacao_teste_relogio(NULL); senseui_fechar(); passo(80);
}

// A pilula do relogio com o Sense (I1/I2), sobre o mesmo fundo neutro.
static void quadroIlha(int fundo) {
  quadro();
  if (fundo) gfx_cor((GfxRect){ 0, 0, 1920, 1080 }, 0, 0.27f, 0.25f, 0.15f, 1);
  ilha_relogio_visivel(1);
  ilha_posicionar(fundo == 2 ? 2 : 1);
  ilha_desenhar(REL);
}
static void ilhaRodar(int n, int fundo) { while (n--) { REL += 20; SDL_Delay(16); quadroIlha(fundo); } }
static void ilhaFoto(const char *nome, int fundo) {
  char p[900];
  snprintf(p, sizeof p, "%s/%s.png", SAIDA, nome);
  fluxo00_shot_png(Q, p);
  printf("[shot] %s\n", nome);
}
static void perfilUm(const char *nome) {
  const char *const um[1] = { nome };
  perfis_teste_definir(um, NULL, 1, 1);
  snprintf(((ContaPerfil *)perfis_item(0))->corHex, 8, "#7C5CFF");
}

int main(int argc, char **argv) {
  assert(argc >= 3);
  SAIDA = argv[1]; FILTRO = argc > 3 ? argv[3] : NULL;
  snprintf(ARTE, sizeof ARTE, "%s", argv[2]);
  mkdir(SAIDA, 0775);
  setenv("NV_SENSE_POSTER_LOCAL", "1", 1);
  dados_iniciar("deploy/app/art");
  Q = fluxo00_shot_iniciar("Sense x pranchas");
  gfx_icones_dir("deploy/app/art");
  perfis_teste_definir(NOMES, NULL, 8, 1);

  if (!FILTRO || strstr(FILTRO, "R-")) cenasReais();
  // ---- O2
  nova(1); B->tipo = SENSE_B_TEXTO; FALA("Yes, if you like slow-burn mystery"); CAB("Yes, if you like slow-burn mystery");
  CORPO("In Severance, office workers forget their personal lives at work. You liked the deliberate pace of Arrival and Past Lives. Expect a similar rhythm across nine 50-minute episodes.");
  tit(B, "ECIpi", 0, "Severance", NULL); sug("Where did I stop?"); sug("Something similar but shorter");
  foto("O2-01", "is Severance worth watching?", "20:14", T_SUG, 0);

  for (int v = 0; v < 2; v++) {
    nova(1); B->tipo = SENSE_B_TITULOS; FALA("The 5 movies your friends loved most"); CAB("The 5 movies your friends loved most");
    tit(B, "WGjOU", 0, "Oppenheimer", "180 min · drama"); tit(B, "WGjOU", 1, "Interstellar", "169 min · sci-fi"); tit(B, "WGjOU", 2, "The Batman", "176 min · action");
    tit(B, "WGjOU", 3, "Barbarian", "102 min · horror"); tit(B, "WGjOU", 4, "Nope", "130 min · horror");
    sug("Only ones I haven't seen"); sug("Compare the top three");
    if (v) foto("O2-03", "movies my friends loved", "20:14", T_SUG, 0); else foto("O2-02", "movies my friends loved", "20:14", T_TITULO, 0);
  }
  for (int n = 2; n <= 3; n++) {
    static const char *ROT[4] = { "Rating", "Where", "Pace", "Why" };
    static const char *VAL[3][4] = { { "8.1 on TMDB", "Prime Video", "Slow, cerebral", "You loved Interstellar" },
      { "7.8 on TMDB", "Netflix", "Calm, intimate", "Ana gave it 5 stars" }, { "7.8 on TMDB", "Prime Video", "Frantic", "Most awarded of the three" } };
    static const char *NM[3] = { "Arrival", "Past Lives", "Everything Everywhere All at Once" }, *AN[3] = { "2016", "2023", "2022" }, *MN[3] = { "116 min", "106 min", "139 min" };
    nova(1); B->tipo = SENSE_B_COMPARAR;
    FALA(n == 2 ? "Arrival is more cerebral. Past Lives is 10 minutes shorter." : "Past Lives is the shortest at 1 h 46 min.");
    for (int i = 0; i < n; i++) { tit(B, n == 2 ? "UWCYc" : "nS9qV", i, NM[i], MN[i]); snprintf(B->titulos[i].ano, 12, "%s", AN[i]); }
    for (int l = 0; l < 4; l++) for (int c = 0; c < n; c++) fato(ROT[l], VAL[c][l]);
    sug("Open in Compare"); if (n == 2) sug("Which fits before 23:00?");
    if (n == 2) foto("O2-04", "compare Arrival and Past Lives", "20:14", T_TITULO, 0);
    else foto("O2-05", "compare Arrival, Past Lives and Everything Everywhere", "20:14", T_TITULO, 1);
  }

  // ---- O3
  nova(1); B->tipo = SENSE_B_ACAO; B->acaoTipo = SENSE_AC_RETOMAR_ADDON; FALA("Severance"); CAB("Severance");
  RESUMO("S2 E4   ·   22 min left   ·   Last watched yesterday at 23:10");
  fato("progresso", "55"); fato("pill:retomar", "Resume S2 E4"); fato("pill:inicio", "From the start of the episode"); tit(B, "WKvNe", 0, "Severance", NULL);
  foto("O3-01", "continue Severance", "20:14", T_SEC, 1);
  nova(1); B->tipo = SENSE_B_ACAO; B->acaoTipo = SENSE_AC_ABRIR_TELA; FALA("Dune: Part Two"); CAB("Dune: Part Two");
  CORPO("2024   ·   2 h 46 min   ·   Max"); RESUMO("Available in 4K with Portuguese audio. You haven’t seen it yet.");
  fato("hero", ""); fato("pill:nav", "Open"); fato("pill:sec", "Save"); tit(B, "tNHPB", 0, "Dune: Part Two", NULL);
  foto("O3-02", "open Dune Part Two", "20:14", T_NAV, -1);
  nova(1); B->tipo = SENSE_B_ACAO; B->acaoTipo = SENSE_AC_RETOMAR_ADDON; B->acaoBloqueada = 1; FALA("Oppenheimer"); CAB("Oppenheimer");
  RESUMO("No source is available yet. Max lists December 12, but we’ll alert you only when an add-on finds a source.");
  fato("pill:sec", "Open"); fato("pill:sec", "Alert me when there's a source"); fato("pill:sec", "See similar"); tit(B, "z0ztCB", 0, "Oppenheimer", NULL);
  foto("O3-03", "open Oppenheimer", "20:14", T_SEC, 1);
  for (int v = 0; v < 3; v++) {
    static const char *A[6] = { "Blade Runner 2049", "Inglourious Basterds", "Once Upon a Time in Hollywood", "The Batman", "Spider-Man", "Everything Everywhere" };
    static const char *C[6] = { "Pulp Fiction", "Kill Bill: Vol. 1", "Django Unchained", "Reservoir Dogs", "Barbarian", "Smile" };
    nova(1); B->tipo = SENSE_B_ESCOLHA5; FALA("Pick 5 movies you like"); CAB("Pick 5 movies you like");
    for (int i = 0; i < 6; i++) tit(B, v ? "fE6E9" : "QktOE", i, v ? C[i] : A[i], NULL);
    E.e5 = 1; E.e5n = v == 0 ? 2 : v == 1 ? 4 : 5; E.e5sel = v == 0 ? "14" : v == 1 ? "02" : "023"; E.pagTot = 3; E.pag = v ? 2 : 1;
    foto(v == 0 ? "O3-04" : v == 1 ? "O3-05" : "O3-06", "Pick 5", "20:14", v ? T_E5_FIM : T_E5, v ? -1 : 0);
  }

  // ---- O4
  for (int v = 0; v < 3; v++) {
    nova(0); B->tipo = SENSE_B_SOFA; FALA("Selecione ao menos 2 perfis elegíveis."); CAB("Quem está no sofá?");
    E.sofa = 1; E.avatares = 1; E.sofaN = v ? 8 : 5; E.sofaSel = v == 0 ? 6 : 2; E.sofaBloq = v == 2 ? 8 : 0;
    if (v == 0) foto("O4-01", "Quem está no sofá?", "20:14", T_COMBINAR, -1);
    else if (v == 1) foto("O4-02", "Quem está no sofá?", "20:14", T_SOFA, 2);
    else foto("O4-03", "Quem está no sofá?", "20:14", T_SOFA, 8);
  }
  for (int v = 0; v < 2; v++) {
    nova(0); E.avatares = 1; B->tipo = SENSE_B_ACAO; B->acaoTipo = SENSE_AC_SOFA; B->acaoExecutada = v; B->acaoDesfeita = v;
    FALA(v ? "Você, Ana e Bruno estão juntos de novo" : "4 sugestões para vocês"); RESUMO("Você, Ana e Bruno · juntos desde 20:40");
    fato("part:V", "Você"); fato("part:A", "Ana"); fato("part:B", "Bruno"); fato("pill:trocar", "Trocar perfis"); fato("pill:encerrar", "Encerrar sessão");
    R.nBlocos = 2; R.blocos[1].tipo = SENSE_B_TITULOS;
    tit(&R.blocos[1], "W9f8qA", 0, "Everything Everywhere", "Os três avaliaram bem"); tit(&R.blocos[1], "W9f8qA", 1, "Spider-Man: No Way Home", "Ana e Bruno querem ver");
    tit(&R.blocos[1], "W9f8qA", 2, "The Bear", "Série · 30 min por episódio"); tit(&R.blocos[1], "W9f8qA", 3, "Kill Bill: Vol. 1", "Você e Bruno adoraram");
    foto(v ? "O4-06" : "O4-04", v ? "Encerrar sessão" : "O que vamos assistir?", "21:12", T_TITULO, 16);
  }
  nova(0); E.avatares = 1; B->tipo = SENSE_B_ACAO; B->acaoTipo = SENSE_AC_SOFA; B->acaoExecutada = 1; FALA("Sessão encerrada");
  RESUMO("As sugestões voltaram a ser só suas. Ana e Bruno não receberam nada."); CORPO("Você pode desfazer até o próximo pedido.");
  R.temUndo = R.undoDisponivel = 1; fato("pill:desfazer", "Desfazer"); fato("pill:fechar", "Fechar");
  foto("O4-05", "Encerrar sessão", "21:12", T_DESFAZER, -1);

  // ---- O5
  for (int v = 0; v < 6; v++) {
    static const char *N[6] = { "O5-01", "O5-02", "O5-03", "O5-04", "O5-05", "O5-06" };
    /* as mensagens curtas que senseacao_tv_* grava; a frase da prancha sai da UI */
    static const char *C[6] = { "", "", "Concluído", "Ajuste mudou depois; não desfiz.", "Falha ao gravar.", "Desfeito" };
    nova(0); B->tipo = SENSE_B_TV; FALA("Avaliação da TV"); CAB("Avaliação da TV"); CORPO(C[v]);
    E.tv = 1; E.pagTot = 2; E.pag = E.tvPag = v == 1; E.tvAplicado = v >= 2 && v <= 4;
    foto(N[v], "Avalie minha TV", "20:14", v == 0 || v == 5 ? T_TV_APLICAR : v == 1 ? T_ANT : T_TV_DESFAZER, -1);
  }

  // ---- O6
  for (int v = 0; v < 4; v++) {
    static const char *T1[6][2] = { { "Superbad", "2007 · 113 min" }, { "Barbie", "2023 · 114 min" }, { "The Grand Budapest Hotel", "2014 · 100 min" }, { "Game Night", "2018 · 100 min" }, { "Booksmart", "2019 · 102 min" }, { "Knives Out", "2019 · 130 min" } };
    static const char *T2[6][2] = { { "Jojo Rabbit", "2019 · 108 min" }, { "Free Guy", "2021 · 115 min" }, { "Hot Fuzz", "2007 · 121 min" }, { "Shaun of the Dead", "2004 · 99 min" }, { "Zombieland", "2009 · 88 min" }, { "Ferris Bueller's Day Off", "1986 · 103 min" } };
    static const char *N[4] = { "O6-01", "O6-02", "O6-03", "O6-04" };
    nova(0); B->tipo = SENSE_B_MIX; FALA(v == 1 ? "Mix de comédia · novo sorteio" : "Mix de comédia · 8 títulos"); CAB(R.fala);
    E.mix = 1; E.pagTot = 2; E.pag = v == 3; E.mixFixado = v == 2;
    if (v == 2) CORPO("Fixado na Home.");
    if (v == 3) { tit(B, "xL4PF", 0, "Palm Springs", "2020 · 90 min"); tit(B, "xL4PF", 1, "Bridesmaids", "2011 · 125 min"); }
    else for (int i = 0; i < 6; i++) tit(B, v == 1 ? "Z01Irc" : "Ltnmh", i, v == 1 ? T2[i][0] : T1[i][0], v == 1 ? T2[i][1] : T1[i][1]);
    foto(N[v], v == 2 ? "Fixe este mix" : "Crie um mix para hoje", "20:14", v == 0 || v == 3 ? T_MIX_CARD : v == 1 ? T_MIX_SORTEAR : T_MIX_DESFAZER, v == 0 || v == 3 ? 0 : -1);
  }
  nova(0); B->tipo = SENSE_B_TITULOS; E.janela = 110; FALA("3 filmes que terminam até 23h30"); CAB(R.fala);
  CORPO("Se começar às 21h40, você tem 110 minutos. As barras mostram quanto falta de cada filme.");
  tit(B, "HIAFt", 0, "Talk to Me", "95 min · termina às 23h15"); tit(B, "HIAFt", 1, "Reservoir Dogs", "99 min · termina às 23h19");
  tit(B, "HIAFt", 2, "Past Lives", "106 min · termina às 23h26"); tit(B, "HIAFt", 3, "Ruptura · T2 E5", "Sem duração");
  sug("Só filmes"); sug("Até meia-noite");
  foto("O6-05", "O que dá tempo de ver até 23h30?", "21:40", T_TITULO, 0);
  nova(0); B->tipo = SENSE_B_TEXTO; E.janela = 20; FALA("Nenhum título termina até 22h"); CAB(R.fala);
  CORPO("Você tem 20 minutos. O título mais curto que ainda não viu dura 42 minutos.");
  sug("Até 22h30"); sug("Episódio curto"); sug("Ruptura amanhã");
  foto("O6-06", "O que dá tempo de ver até 22h?", "21:40", T_SUG, 0);

  // ---- O7
  nova(0); B->tipo = SENSE_B_PERGUNTA; CAB("Quanto tempo você tem?"); FALA("Quanto tempo você tem?"); snprintf(B->acaoValor, 64, "2,3"); snprintf(B->acaoAlvo, 64, "escolha guiada|tempo");
  fato("1 h", ""); fato("2 h", "");
  foto("O7-01", "Me ajuda a escolher?", "20:14", T_DIAL, -1);
  nova(0); B->tipo = SENSE_B_PERGUNTA; CAB("Quem vai assistir com você?"); FALA("Quem vai assistir com você?"); snprintf(B->acaoValor, 64, "3,3"); snprintf(B->acaoAlvo, 64, "escolha guiada|companhia");
  CORPO("Você pulou o limite de tempo. Volte para defini-lo ou escolha sua companhia.");
  fato("Só eu", "Seu gosto"); fato("A dois", "Duas pessoas"); fato("Com crianças", "Para a família"); fato("Tanto faz", "Qualquer grupo");
  foto("O7-02", "Me ajuda a escolher?", "20:14", T_PERGUNTA, 0);
  nova(0); B->tipo = SENSE_B_TITULOS; snprintf(R.intencao, 32, "escolha_guiada"); FALA("Sugestões do seu catálogo"); CAB(R.fala);
  CORPO("Nenhum título combinou com o clima leve. Veja outras opções do catálogo.");
  tit(B, "SfyXN", 0, "The Bear", "Série · comédia"); tit(B, "SfyXN", 1, "Past Lives", "106 min · drama"); tit(B, "SfyXN", 2, "Everything Everywhere All at Once", "139 min · aventura"); tit(B, "SfyXN", 3, "Spider-Man: Homecoming", "133 min · ação");
  sug("Refazer perguntas");
  foto("O7-03", "Me ajuda a escolher?", "20:14", T_TITULO, 0);
  for (int v = 0; v < 3; v++) {
    nova(0); B->tipo = SENSE_B_DIAG;
    if (v == 0) {
      FALA("O vídeo não iniciou"); fato("Sem leitura", "A fonte respondeu, mas o vídeo não começou. Ainda não há dados de buffer.");
      fato("Conexão da TV", "38 Mb/s de velocidade\n42 ms de latência"); fato("Resposta da fonte", "Respondeu em 0,4 s."); fato("Reprodução", "Parou antes do primeiro quadro.");
    } else if (v == 1) {
      FALA("O vídeo parou 3 vezes em 30 segundos"); fato("EV_BUFFER 36", "");
      fato("Conexão da TV", "TV conectada. Velocidade e latência indisponíveis."); fato("Resposta da fonte", "A fonte respondeu. A TV informa apenas o nível do buffer."); fato("Reprodução", "Buffer baixo. Tente outra fonte para evitar pausas.");
      fato("chart:999-962-269-962-2699662-226622", ""); fato("pauses:7,15,23", "");
    } else {
      FALA("Diagnóstico da reprodução"); fato("Nenhum vídeo em reprodução", "Inicie um vídeo para ver o buffer e o histórico. Esta tela é só para consulta.");
      fato("Conexão da TV", "TV conectada. Velocidade e latência ainda não medidas."); fato("Resposta da fonte", "Nenhuma fonte solicitada."); fato("Reprodução", "Sem sessão ativa.");
    }
    CAB(R.fala);
    if (v < 2) { fato("pill:sec", "Ver outras fontes"); fato("pill:tentar", "Tentar de novo"); }
    foto(v == 0 ? "O7-04" : v == 1 ? "O7-05" : "O7-06", v == 0 ? "Por que o vídeo não abre?" : v == 1 ? "Por que o vídeo está travando?" : "Como está a reprodução nesta TV?", "20:14", T_SEC, v == 2 ? 100 : v == 0 ? 4 : 6);
  }
  if (quer("O7-07")) {
    nova(0);
    senseacao_shot_definir_estado(SENSE_EST_LIVRE, NULL); senseui_shot_limpar_frase(); senseui_shot_hora("20:14"); senseui_shot_inicial("M");
    if (!senseui_aberto()) senseui_abrir(0);
    passo(120); senseui_shot_definir_foco(T_INPUT, -1); passo(80); salvar("O7-07");
  }
  nova(0); B->tipo = SENSE_B_PERGUNTA; CAB("Algo novo ou já conhecido?"); FALA(B->cabecalho); snprintf(B->acaoValor, 64, "1,3"); snprintf(B->acaoAlvo, 64, "escolha guiada|novidade");
  CORPO("Os títulos que você já começou também entram em “Já conheço”.");
  fato("Algo novo", "255 títulos"); fato("Já conheço", "119 títulos"); fato("Tanto faz", "Pode misturar os dois");
  foto("O7-08", "Me ajuda a escolher?", "20:14", T_PERGUNTA, 0);

  // ---- O1-01: a escuta vive na pilula do relogio, sem palco
  if (quer("O1-01")) {
    nova(0); senseacao_shot_definir_estado(SENSE_EST_LIVRE, NULL); senseui_shot_limpar_frase(); senseui_shot_hora("20:14"); senseui_shot_inicial("M");
    senseui_fechar(); passo(80); perfilUm("Marina");
    senseui_abrir_dock(); senseui_shot_set_ouvindo(1); passo(100); senseui_shot_set_ouvindo(1); passo(2); salvar("O1-01");
    { extern void senseui_shot_parcial(const char *t);
      senseui_shot_parcial("um filme curto"); passo(10); salvar("O1-01-parcial"); senseui_shot_parcial("um filme curto para ver com a família hoje"); passo(10); salvar("O1-01-longa"); }
    senseui_shot_set_ouvindo(0); senseui_fechar(); passo(80); perfis_teste_definir(NOMES, NULL, 8, 1);
  }
  // ---- I1/I2: a pilula do relogio com o Sense
  horaPrancha = 1;
  { static const struct { const char *id; int est; const char *txt; int fundo; } IL[] = {
      { "I1-01", 1, "Curto, sem terror", 1 }, { "I1-02", 2, "3 títulos curtos", 1 }, { "I1-04", 0, NULL, 2 },
      { "I1-07", 5, "Mix sorteado", 1 }, { "I2-01", 3, NULL, 1 } };
    for (unsigned k = 0; k < sizeof IL / sizeof *IL; k++) {
      if (!quer(IL[k].id)) continue;
      nova(0); perfilUm("Alex"); E.ilha = IL[k].est; E.ilhaTxt = IL[k].txt;
      ilhaRodar(90, IL[k].fundo); ilhaFoto(IL[k].id, IL[k].fundo);
    }
    if (quer("I-MOTION")) {   /* repouso -> pensando -> pronto -> feito -> erro -> repouso */
      static const int SEQ[6] = { 0, 1, 2, 5, 3, 0 };
      static const char *const TX[6] = { NULL, "Curto, sem terror", "3 títulos curtos", "Mix sorteado", NULL, NULL };
      nova(0); perfilUm("Alex"); ilhaRodar(60, 1);
      for (int e = 1; e < 6; e++) {
        E.ilha = SEQ[e]; E.ilhaTxt = TX[e];
        for (int q = 0; q < 6; q++) { char n[40]; ilhaRodar(4, 1); snprintf(n, sizeof n, "I-MOTION-%d-%d", e, q); ilhaFoto(n, 1); }
        ilhaRodar(50, 1);
      }
    }
    E.ilha = 0; horaPrancha = 0; perfis_teste_definir(NOMES, NULL, 8, 1);
  }
  // ---- Pensando, no palco
  if (quer("PENSANDO")) {
    nova(0); FALA("Procurando nos seus filmes"); R.geracao = ++GEN; senseacao_shot_definir_estado(SENSE_EST_PENSANDO, &R);
    senseui_shot_definir_frase("O que os meus amigos amaram?"); if (!senseui_aberto()) senseui_abrir(0); passo(120); salvar("PENSANDO");
  }

  // ---- os tres estados que tomam o palco. Sem prancha propria no overlay (O1-05
  //      e O1-06 sao da Dock): a conferencia e de coesao com as cenas O4..O6.
  if (quer("ESTADO")) {
    nova(0); FALA("O Sense não conseguiu responder agora"); B->tipo = SENSE_B_TEXTO; CORPO("O servidor do Nuvio não respondeu a tempo.");
    R.geracao = ++GEN; senseacao_shot_definir_estado(SENSE_EST_ERRO, &R); senseui_shot_definir_frase("algo curto para hoje");
    if (!senseui_aberto()) senseui_abrir(0);
    passo(120); salvar("ESTADO-ERRO");
    for (int v = 2; v < 3; v++) {   /* lista desfeita (a criacao nao pergunta mais) */
      static const char *const NM[6] = { "Oppenheimer", "Interestelar", "Batman", "Noites Brutais", "Não! Não Olhe!", "The Bear" };
      static const char *const AN[6] = { "2023", "2014", "2022", "2022", "2022", "2022" };
      nova(0); B->tipo = SENSE_B_ACAO; B->acaoTipo = SENSE_AC_CRIAR_LISTA; snprintf(B->acaoAlvo, sizeof B->acaoAlvo, "Noite de cinema");
      FALA("Criar lista"); CAB(R.fala); B->acaoDesfeita = v == 2;
      for (int i = 0; i < (v == 1 ? 1 : 6); i++) { tit(B, i < 5 ? "WGjOU" : "SfyXN", i < 5 ? i : 0, NM[i], NULL); snprintf(B->titulos[i].ano, sizeof B->titulos[i].ano, "%s", AN[i]); }
      R.geracao = ++GEN; senseacao_shot_definir_estado(SENSE_EST_PRONTO, &R); senseui_shot_definir_frase("crie uma lista com esses");
      passo(120); salvar(v == 0 ? "ESTADO-LISTA" : v == 1 ? "ESTADO-LISTA-UM" : "ESTADO-DESFEITA");
    }
  }

  // ---- D8
  for (int v = 0; v < 2; v++) {
    nova(0); snprintf(R.intencao, 32, "saude"); B->tipo = SENSE_B_TEXTO; E.avatares = 1; E.saudeSit = v ? 3 : 0;
    foto(v ? "D8-10" : "D8-09", "Como está minha TV?", "21:14", 0, -1);
    E.saudeSit = 0;
  }

  for (int v = 1; v <= 2; v++) {
    nova(0); snprintf(R.intencao, 32, "saude"); B->tipo = SENSE_B_TEXTO; E.avatares = 1; E.saudeSit = v;
    foto(v == 1 ? "D8-19" : "D8-20", "Como está minha TV?", "21:14", 0, -1);
    E.saudeSit = 0;
  }

  // ---- movimento: o palco muda de tamanho e de conteudo entre as cenas
  if (getenv("NUVIO_SHOT_MOTION")) {
    static const char *const PASSOS[] = { "escuta", "texto", "comparar", "escolha5", "sofa", "sofa8", "tv", "tvdepois", "mix", "guiada", "diag", "saude", "saude2", "fechar" };
    FILTRO = NULL;
    senseui_fechar(); passo(80); nova(0); senseacao_shot_definir_estado(SENSE_EST_LIVRE, NULL); senseui_shot_limpar_frase(); senseui_shot_hora("20:14");
    for (unsigned k = 0; k < sizeof PASSOS / sizeof *PASSOS; k++) {
      const char *q = PASSOS[k];
      if (strcmp(q, "fechar")) nova(0);
      senseui_shot_set_ouvindo(0);
      if (!strcmp(q, "escuta")) { senseui_abrir_dock(); senseui_shot_set_ouvindo(1); }
      else if (!strcmp(q, "fechar")) senseui_fechar();
      else {
        if (!strcmp(q, "texto")) { B->tipo = SENSE_B_TEXTO; FALA("Vale, se você gosta de mistério sem pressa"); CAB(R.fala); CORPO("Em Ruptura, funcionários esquecem a vida pessoal no trabalho."); tit(B, "ECIpi", 0, "Ruptura", NULL); sug("Onde eu parei?"); }
        else if (!strcmp(q, "comparar")) { B->tipo = SENSE_B_COMPARAR; FALA("A Chegada é mais cerebral."); tit(B, "UWCYc", 0, "A Chegada", "116 min"); tit(B, "UWCYc", 1, "Vidas Passadas", "106 min"); fato("Nota", "8,1"); fato("Nota", "7,8"); sug("Abrir no Comparar"); }
        else if (!strcmp(q, "escolha5")) { B->tipo = SENSE_B_ESCOLHA5; CAB("Escolha 5 para começar"); for (int i = 0; i < 6; i++) tit(B, "QktOE", i, "Título", NULL); E.e5 = 1; E.e5n = 2; E.e5sel = "14"; E.pagTot = 3; }
        else if (!strncmp(q, "sofa", 4)) { B->tipo = SENSE_B_SOFA; CAB("Quem está no sofá?"); E.sofa = 1; E.avatares = 1; E.sofaN = q[4] ? 8 : 5; E.sofaSel = 2; }
        else if (!strncmp(q, "tv", 2)) { B->tipo = SENSE_B_TV; CAB("Avaliação da TV"); E.tv = 1; E.pagTot = 2; E.tvAplicado = q[2] != 0; CORPO(q[2] ? "Concluído" : ""); }
        else if (!strcmp(q, "mix")) { B->tipo = SENSE_B_MIX; CAB("Mix de comédia · 8 títulos"); E.mix = 1; for (int i = 0; i < 6; i++) tit(B, "Ltnmh", i, "Título", "2019 · 100 min"); }
        else if (!strcmp(q, "guiada")) { B->tipo = SENSE_B_PERGUNTA; CAB("Quanto tempo você tem?"); snprintf(B->acaoValor, 64, "2,3"); snprintf(B->acaoAlvo, 64, "escolha guiada|tempo"); fato("1 h", ""); fato("2 h", ""); }
        else if (!strcmp(q, "diag")) { B->tipo = SENSE_B_DIAG; FALA("O vídeo parou 3 vezes em 30 segundos"); CAB(R.fala); fato("EV_BUFFER 36", ""); fato("Conexão da TV", "TV conectada."); fato("Resposta da fonte", "Respondeu."); fato("Reprodução", "Buffer baixo."); fato("chart:999-962-269-962-2699662-226622", ""); fato("pauses:7,15,23", ""); }
        else { snprintf(R.intencao, 32, "saude"); B->tipo = SENSE_B_TEXTO; E.avatares = 1; E.pagTot = 2; E.pag = q[5] != 0; }
        R.geracao = ++GEN; senseacao_shot_definir_estado(SENSE_EST_PRONTO, &R); senseui_shot_definir_frase("pedido");
      }
      for (int i = 0; i < 6; i++) {
        char n[48];
        passo(i ? 3 : 1);
        for (int w = 0; w < 20; w++) { int pend = 0; quadro(); senseui_desenhar(REL); tex_bombear(8); SDL_Delay(3); tex_estatisticas(NULL, &pend, NULL, NULL, NULL); if (!pend && w > 2) break; }
        snprintf(n, sizeof n, "motion-%02u-%s-%d", k, q, i);
        quadro(); senseui_desenhar(REL); { char p[900]; snprintf(p, sizeof p, "%s/%s.png", SAIDA, n); fluxo00_shot_png(Q, p); }
      }
      passo(90);
    }
    /* a resposta nasce da pilula (480 ms) e volta a ela (240) */
    senseui_fechar(); passo(60);
    nova(0); B->tipo = SENSE_B_COMPARAR; FALA("A Chegada é mais cerebral."); tit(B, "UWCYc", 0, "A Chegada", "116 min"); tit(B, "UWCYc", 1, "Vidas Passadas", "106 min"); fato("Nota", "8,1"); fato("Nota", "7,8"); sug("Abrir no Comparar");
    R.geracao = ++GEN; senseacao_shot_definir_estado(SENSE_EST_PRONTO, &R); senseui_abrir(0); senseui_shot_set_ouvindo(0); senseacao_shot_definir_estado(SENSE_EST_PRONTO, &R); senseui_shot_definir_frase("pedido");
    for (int i = 0; i < 16; i++) {
      char p[900];
      if (i == 12) senseui_fechar();
      passo(i < 12 ? 4 : 3);
      for (int w = 0; w < 6; w++) { quadro(); senseui_desenhar(REL); tex_bombear(8); SDL_Delay(3); }
      quadro(); senseui_desenhar(REL); snprintf(p, sizeof p, "%s/motion-30-abre-%02d.png", SAIDA, i); fluxo00_shot_png(Q, p);
    }
    /* o trilho do sofa desliza ate o oitavo perfil */
    nova(0); B->tipo = SENSE_B_SOFA; CAB("Quem está no sofá?"); E.sofa = 1; E.avatares = 1; E.sofaN = 8; E.sofaSel = 2;
    foto("motion-20-trilho-antes", "Quem está no sofá?", "20:14", T_SOFA, 2);
    passo(1);   /* a captura parou o relogio: a cena volta a rodar antes do foco andar */
    senseui_shot_definir_foco(T_SOFA, 8);
    for (int i = 0; i < 6; i++) { char n[48], p[900]; passo(i ? 3 : 1); snprintf(n, sizeof n, "motion-20-trilho-%d", i); quadro(); senseui_desenhar(REL); snprintf(p, sizeof p, "%s/%s.png", SAIDA, n); fluxo00_shot_png(Q, p); }
  }
  fluxo00_shot_encerrar(Q);
  return 0;
}
