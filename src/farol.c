// FAROL NA HOME — a adocao da cena (issue 45). Ver farol.h para o contrato.
//
// FLUXO DE UMA VOLTA (farol_home_fileiras, chamada por montar() a cada
// publicacao, inclusive nas servidas do snapshot):
//   1. portoes: "Recomendar nesta TV" desligado ou modo seguro -> nada.
//   2. a cena adotada ainda vale? vale 24 h (vale_s da cena) ou ate evento
//      forte — a mudanca do modelo farolgosto medida por um hash da copia.
//      Precisando recompor e a Home na tela: a cena antiga FICA (os cartazes
//      nao trocam com a pessoa olhando, PLANO-GOSTO 4.2). Com a Home fora,
//      no arranque, ou com o perfil trocado: recompoe.
//   3. compor() = modelo + candidatos + sementes -> farolcena_home (44) ->
//      farolpeca_ler (39) -> adocao: pecas gosto1/gosto2 viram FarolHomeFil
//      com textos ja renderizados. COMPOSITOR FALHOU -> a cena invalida e a
//      antiga NAO e reaproveitada (decisao do dono no contrato).
//   4. entrega: cada fileira vira uma CatFileira contigua no lote — itens
//      resolvidos por IMDb contra o catalogo publicado (os fora do catalogo
//      entram como CatItem minimo, com o imdb que busca_pediu_abrir entende).
//      fil_oculta manda: fileira oculta na hora da entrega nao entra.
//
// ESTABILIDADE DOS ITENS. A cena guarda REFERENCIAS (imdb/tipo/titulo), nunca
// indice de cat_item — cat_revisao() guardado so para diagnostico/teste.
//
// QUANTO CUSTA. Estatico, uma copia por fio (o da descoberta): fichas 23 KB +
// candidatos 12 KB + refs 18 KB + cena validada 26 KB + json 8 KB + a cena
// adotada 11 KB ~ 98 KB, dentro do orcamento da secao 4.4 com a cena
// transitoria ja descontada (valida, consome e guarda so o recorte).
#include "farol.h"
#include "farolcena.h"      // ANTES de qualquer farolrec.h direto (cabecalho)
#include "farolsinal.h"
#include "farolcompor.h"
#include "faroltexto.h"
#include "sensepolitica.h"
#include "dts_tv.h"
#include "farolacao_audio.h"
#include "farolsonda.h"
#include "redesaude.h"
#include "addons.h"
#include "debrid.h"
#include "memlog.h"
#include "webosver.h"
#include "dts/dts_hls_tpk.h"
#include "dts/dts_playback.h"
#include "seguro.h"
#include "perfilinfantil.h"
#include "fileiras.h"
#include "idcanal.h"
#include "diario.h"
#include "salvos.h"
#include "perfis.h"
#include "perfisessao.h"
#include "sessao.h"
#include "idioma.h"
#include "mapa.h"
#include <limits.h>
#include <pthread.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern __attribute__((weak)) int desc_montando(void);
extern __attribute__((weak)) void desc_recompor_farol(void);
extern __attribute__((weak)) void desc_recompor_farol_agendar(void);
#include <time.h>

// Harnesses antigos de farol.c nem sempre ligam idcanal.c; no app as copias
// fortes vencem estes pass-throughs. Sem a tabela, um ID longo lido do disco
// simplesmente nao vira apelido utilizavel.
__attribute__((weak)) int idcanal_curto(const char *id, char *dst, size_t n) {
  (void)id; (void)dst; (void)n; return 0;
}
__attribute__((weak)) const char *idcanal_longo(const char *id, char *dst, size_t n) {
  if (!dst || !n) return dst;
  snprintf(dst, n, "%s", id ? id : "");
  return dst;
}

// Prototipos locais (equivalente ao home_fileiras_na_tela): esses headers puxam
// SDL2/GL e o Farol permanece puro nos fixtures sem video/UI.
extern __attribute__((weak)) int perfil_ajustes_travados(int idx);
extern __attribute__((weak)) int cat_n_fileiras(void);
extern __attribute__((weak)) const CatFileira *cat_fileira(int r);
extern __attribute__((weak)) int cat_tirar_item_da_fileira(int indice);
extern __attribute__((weak)) void cat_definir_tudo(const CatItem *lista, int qtd,
                                                   const CatFileira *fils, int nFils);
extern __attribute__((weak)) uint16_t farolsinal_dia_atual(void);
extern __attribute__((weak)) int farolsinal_pessoa_nome(int32_t id, char *dst, size_t cap);
extern __attribute__((weak)) int farolsinal_tema_nome(int32_t id, char *dst, size_t cap);
extern __attribute__((weak)) int32_t farolgosto_peso(const FarolGosto *g, int dim,
                                                     int32_t id, uint16_t dia);
extern __attribute__((weak)) const char *mapa_tema_nome(const char *kw);
extern __attribute__((weak)) void ilhaacao_abrir_sessao(void);
#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
extern void sensepolitica_atual(SensePoliticaSnap *snap) __attribute__((weak_import));
extern int  sensepolitica_permite(const SensePolitica *p, const CatItem *ci) __attribute__((weak_import));
extern int  sensepolitica_tem_restricao_dura(const SensePolitica *p) __attribute__((weak_import));
extern int  sensepolitica_bonus_ficha(const SensePolitica *p, const CatItem *ci, const void *f) __attribute__((weak_import));
extern int  sensepolitica_ordenar_sofa(const SensePolitica *p, const CatItem *const *it, int *idx, int n) __attribute__((weak_import));
extern int  sensesofa_ativo(void) __attribute__((weak_import));
extern int  sensesofa_explicacao(char *dst, size_t cap) __attribute__((weak_import));
extern void senseregras_esquecer(void) __attribute__((weak_import));
extern void sensebyok_esquecer_tudo(void) __attribute__((weak_import));
#elif defined(__GNUC__) || defined(__clang__)
#pragma weak sensepolitica_atual
#pragma weak sensepolitica_permite
#pragma weak sensepolitica_tem_restricao_dura
#pragma weak sensepolitica_bonus_ficha
#pragma weak sensepolitica_ordenar_sofa
#pragma weak sensesofa_ativo
#pragma weak sensesofa_explicacao
#pragma weak senseregras_esquecer
#pragma weak sensebyok_esquecer_tudo
extern void sensepolitica_atual(SensePoliticaSnap *snap);
extern int  sensepolitica_permite(const SensePolitica *p, const CatItem *ci);
extern int  sensepolitica_tem_restricao_dura(const SensePolitica *p);
extern int  sensepolitica_bonus_ficha(const SensePolitica *p, const CatItem *ci, const void *f);
extern int  sensepolitica_ordenar_sofa(const SensePolitica *p, const CatItem *const *it, int *idx, int n);
extern int  sensesofa_ativo(void);
extern int  sensesofa_explicacao(char *dst, size_t cap);
extern void senseregras_esquecer(void);
extern void sensebyok_esquecer_tudo(void);
#endif
extern __attribute__((weak)) char *dados_ler(const char *nome);
extern __attribute__((weak)) int dados_gravar(const char *nome, const char *conteudo);
extern __attribute__((weak)) const char *sessao_usuario(void);
extern __attribute__((weak)) void cat_descartar_fileiras_sense(void);
extern __attribute__((weak)) int cat_publicar_fileira_extra(const CatFileira *meta, const CatItem *novos, int nNovos);
extern __attribute__((weak)) int cat_remover_fileira_chave(const char *chave);
extern __attribute__((weak)) void cat_fixar_episodio_fileira(const char *chaveFil, const char *imdb, int temporada, int episodio, const char *epVid);
extern __attribute__((weak)) void cat_desfixar_episodio_fileira(const char *chaveFil);
int home_fileiras_na_tela(void);
const char *app_tela_nome(void);
int recomenda_pessoa_canonica(const char *id, char *dst, size_t tam);
void stream_farol_fatos(int *fonteDv, int *fonteHdr, int *fonteGBx10,
                        int *fonteMbps, int *fonteDebrid, int *temOutraFonte,
                        int *temFonteMenor, int *temFonteSemDv,
                        int *temFonteSemDts, int *tvHdr, int *tvDv,
                        int *vazaoMbps);
int video_registro_negado(void);
int video_audio_nao_suportado(void);
int video_n_audio(void);
// video.h puxa SDL2 (o Farol permanece puro nas fixtures); as assinaturas
// reais usam const VideoFaixa *, aqui declarada opaca — mesma ABI, sem SDL.
typedef struct VideoFaixa VideoFaixa;
const VideoFaixa *video_audio(int i);
int video_audio_atual(void);
int video_faixa_dts(const VideoFaixa *f);
int video_dts_estado(void);
int video_tem_dolby_vision(void);
const char *video_hdr(void);
#ifdef NV_TPK
int video_tpk_tizen_maior(void);
#endif
int player_ultimo_erro_farol(FarolErro *out, int *foiDebrid);
const char *player_id_canal(void);
uint64_t player_ultimo_erro_tentativa(void);
uint64_t player_ultimo_erro_seq(void);
int player_externo_disponivel_tentativa(uint64_t tentativa);
const char *atualizacao_nova(void);

#define FAROL_VIDEO_DTS_NENHUM 0
#define FAROL_VIDEO_DTS_FALHOU 4

// Ganchos fracos para testes isolados que compilam sem farolcompor.c.
__attribute__((weak)) unsigned farolcompor_home_geracao(void) { return 0; }
__attribute__((weak)) int farolcompor_cena_adotada(FarolCena *cenaOut,
                                                   FarolComporCand *candOut,
                                                   int *nCandOut, int maxCand,
                                                   uint32_t *hModeloOut) {
  (void)cenaOut; (void)candOut; (void)maxCand;
  if (nCandOut) *nCandOut = 0;
  if (hModeloOut) *hModeloOut = 0;
  return 0;
}
__attribute__((weak)) int farolcompor_pedir_home(const FarolGosto *g,
                                                 const FarolComporCand *cand, int nCand,
                                                 const FarolComporAncora *ancoras, int nAncoras,
                                                 const char *(*nomePessoaFn)(int32_t, void *),
                                                 void *u, uint32_t hModelo) {
  (void)g; (void)cand; (void)nCand; (void)ancoras; (void)nAncoras;
  (void)nomePessoaFn; (void)u; (void)hModelo;
  return 0;
}
__attribute__((weak)) void farolcompor_trocar_perfil(void) {}
__attribute__((weak)) void usofil_zerar(void) {}
__attribute__((weak)) void farolcompor_zerar_gosto(void) {}
__attribute__((weak)) void farolconsent_esquecer(void) {}
__attribute__((weak)) void farolsinal_uso_obter(FarolUsoContadores *dst) {
  if (dst) memset(dst, 0, sizeof *dst);
}
__attribute__((weak)) void farolsinal_uso_vista(int comExploracao, int fileiraPrincipal) {
  (void)comExploracao;
  (void)fileiraPrincipal;
}
__attribute__((weak)) int faroldica_adotar_cena(const FarolCena *cena, int nCand,
                                                const char *const *candImdb,
                                                const char *const *candTipo,
                                                const char *const *candTitulo) {
  (void)cena; (void)nCand; (void)candImdb; (void)candTipo; (void)candTitulo;
  return 0;
}
__attribute__((weak)) void farolsinal_uso_cena(int doServidor) {
  (void)doServidor;
}
__attribute__((weak)) void farolsinal_uso_aberta(const CatItem *ci, int foraCurva) {
  (void)ci; (void)foraCurva;
}

#define FAROL_CAND_MAX 240          // 60 x 4 blocos; 512 era para um catalogo
#define FAROL_SEM_MAX  16
#define FAROL_PESSOA_T 640          // hash/id -> nome, para os argumentos p<id>
static const struct { const char *m, *icone, *rotulo; } MOTIVOS[] = {
  { "", "aj_sparkles", NULL },
  { "FT_MOT_TERMINOU", "aj_check", NULL }, { "FT_MOT_TERMINOU_TEMA", "aj_check", NULL }, { "FT_MOT_SEMELHANTE", "aj_check", NULL },
  { "FT_MOT_GENERO", "aj_heart", NULL }, { "FT_MOT_TEMA", "aj_tag", NULL },
  { "FT_MOT_PESSOA", "aj_user-round", NULL }, { "FT_MOT_DIRETOR", "aj_user-round", NULL }, { "FT_MOT_ESTREIA", "aj_user-round", NULL },
  { "FT_MOT_SALVO", "aj_bookmark", FT_FIL_SALVOS },
  { "FT_MOT_AMIGO", "aj_users-round", FT_FIL_AMIGOS }, { "FT_MOT_AMIGO_ANON", "aj_users-round", FT_FIL_AMIGOS },
  { "FT_MOT_AMIGOS", "aj_users-round", FT_FIL_AMIGOS }, { "FT_MOT_RECOMENDADO", "aj_users-round", FT_FIL_AMIGOS },
  { "FT_MOT_RECOM_ANON", "aj_users-round", FT_FIL_AMIGOS },
  { "FT_MOT_CABE_HOJE", "aj_clock", FT_FIL_HORA }, { "FT_MOT_REVER", "aj_repeat", FT_FIL_REVER },
  { "FT_MOT_FORA_CURVA", "aj_shuffle", FT_FIL_FORA_CURVA },
};
#define MOTIVOS_N (int)(sizeof MOTIVOS / sizeof *MOTIVOS)
static int motivoTipo(const char *m) { for (int i = 1; i < MOTIVOS_N; i++) if (!strcmp(MOTIVOS[i].m, m)) return i; return 0; }
// Titulos que a pessoa mandou trocar, nesta sessao (travaTroca; lidos no fio da descoberta).
#define TROCADOS_MAX 72
static char trocados[TROCADOS_MAX][64];
static int  nTrocados;
static pthread_mutex_t travaTroca = PTHREAD_MUTEX_INITIALIZER;
static int  perfilTrocados;
// Sob travaTroca. O que um perfil mandou trocar nao some para o proximo.
static void trocadosDoPerfil_(void) {
  if (perfilTrocados != perfis_ativo()) { perfilTrocados = perfis_ativo(); nTrocados = 0; }
}
static int trocado(const char *imdb) {
  int r = 0;
  pthread_mutex_lock(&travaTroca);
  trocadosDoPerfil_();
  for (int i = 0; i < nTrocados && !r; i++) r = !strcmp(trocados[i], imdb);
  pthread_mutex_unlock(&travaTroca);
  return r;
}
#define DIA_EPOCA       1767225600LL    // 1/1/2026 UTC — o mesmo de farolsinal

// ----------------------------------------------------------------- cena ----
typedef struct {
  char imdb[64], tipo[8], titulo[160];
  char motivo[200];                 // linha ja renderizada; "" = sem motivo
  uint8_t motTipo;                  // MOT_*: agrupa os motivos no verso do card
  uint8_t foraCurva;                // 1 = vaga de exploracao ("fora da curva")
} FarolHomeItem;
typedef struct {
  char chave[32];                   // "farol_gosto1" | "farol_gosto2"
  char titulo[96], sub[96];
  int  nItens, marcada, vistaMarcada; // marcada = mostrado; vistaMarcada = vista UI
  FarolHomeItem it[FAROL_ITENS_MAX];
} FarolHomeFil;
static struct {
  int       valida;
  long long feita, valeS;           // quando composta e quanto vale (s)
  int       perfil;                 // perfis_ativo() da adocao
  unsigned  revCat;                 // cat_revisao() da adocao (diagnostico)
  uint32_t  hModelo;                // hash do FarolGosto — o "evento forte"
  unsigned  comporGen;              // geracao de farolcompor adotada
  int       nFil;
  FarolHomeFil fil[2];
} adotada;
static pthread_mutex_t travaCena = PTHREAD_MUTEX_INITIALIZER;
// perfis_ativo() da ultima cena que saiu por falha/limpeza, sob travaCena:
// e o que impede readotar outra cena no MESMO perfil com a Home a vista.
// -1 = nenhuma cena saiu ainda (o arranque e a troca de perfil adotam na
// hora, mesmo com a Home desenhada).
static int      perfilSaiu = -1;
// Sobe a cada adocao e a cada invalidacao; a Home cacheia o motivo por ela
// (lida por __atomic, sem trava no fio do desenho).
static unsigned geracaoCena;
// A EPOCA do gosto: sobe so no "Zerar o gosto". Cada CatFileira farol_ sai
// da entrega carimbada com ela; a publicacao e a remontagem da descoberta
// descartam o carimbo velho, entao um lote em voo ou a filsMontadas de
// antes do reset nao republicam fileiras mortas (FAROL45C).
static unsigned seloGosto;

// ---------------------------------------------------------------- trabalho -
// Uma montagem por vez (o fio da descoberta); estatico porque CatItem tem
// ~16 KB e a pilha do fio no Tizen e curta.
static FarolFicha    fichasC[FAROL_CAND_MAX];
static FarolRecCand  cand[FAROL_CAND_MAX];
static uint16_t      salvoD[FAROL_CAND_MAX];      // paralelo a cand (a cena)
static struct { char imdb[64]; char tipo[8]; char titulo[160]; int32_t catIdx; }
                     refC[FAROL_CAND_MAX];        // paralelo a cand (nos)
static int           nCandAtivo;
static FarolFicha    fichasS[FAROL_SEM_MAX];
static FarolRecSemente sem[FAROL_SEM_MAX];
static const char   *semRef[FAROL_SEM_MAX];       // paralelo a sem
static char          semIds[FAROL_SEM_MAX][64];   // "tt..." guardado
static struct { int32_t id; char nome[64]; } pessoaT[FAROL_PESSOA_T];
static int           nPessoaT;
static FarolCena     cenaP;
static FarolCena     llmCena;
static FarolComporCand compCand[FAROL_COMPOR_CAND_MAX];
static FarolComporAncora compAnc[FAROL_COMPOR_ANCORA_MAX];
static FarolComporCand llmCand[FAROL_COMPOR_CAND_MAX];
static char          cenaJson[FAROL_CENA_MAX + 1];
static char          cwImdb[48][64]; static int nCwImdb;
static char          motOut[200], titOut[96];

// ---------------------------------------------------------------- relogio --
static long long (*relS)(void);
static int (*visFn)(void);
static long long agoraS(void) { return relS ? relS() : (long long)time(NULL); }
void farol_teste_relogio(long long (*s)(void)) { relS = s; }
void farol_teste_home_visivel(int (*v)(void)) { visFn = v; }
// A cena nova so e adotada com a Home (e o detalhe por cima dela) fora da
// tela — abrir um titulo nao pode trocar os cartazes debaixo dos olhos.
// "Na tela" e a Home DESENHADA, nao a camada de cima: o menu lateral e o
// painel de Salvos abrem sobre a Home E sobre outras telas, entao
// app_tela_nome() so nao decide. O desenho marca a cada quadro e a copia
// parada do painel marca pelo mesmo contador (home_fileiras_na_tela /
// home_fileiras_vistas) — se o motivo do Farol continua pintando, a cena
// nao pode trocar.
static int homeVisivel(void) {
  const char *t;
  if (visFn) return visFn();
  t = app_tela_nome();
  if (t && !strcmp(t, "home")) return 1;
  return home_fileiras_na_tela();
}
static int diaDe(long long quando) {
  long long d = (quando - DIA_EPOCA) / 86400;
  if (d < 0) d = 0;
  if (d > 65535) d = 65535;
  return (int)d;
}
// A MESMA tabela de farolsinal.c: fds (dom/sab) * 4 + [manha,tarde,noite,mad].
static int faixaDeHora(int wd, int h) {
  int p = h < 6 ? 3 : h < 12 ? 0 : h < 18 ? 1 : 2;
  return ((wd == 0 || wd == 6) ? 4 : 0) + p;
}
static int faixaAgoraFim(long long quando, int *fimSem) {
  time_t t = (time_t)quando; struct tm tmv;
  localtime_r(&t, &tmv);
  if (fimSem) *fimSem = (tmv.tm_wday == 0 || tmv.tm_wday == 6);
  return faixaDeHora(tmv.tm_wday, tmv.tm_hour);
}
// "Evento forte" barato: o modelo mudou (terminou, recusou, salvou...). O
// hash e da COPIA que farolsinal_modelo devolve — a estrutura nao tem
// ponteiros, o mesmo estado da o mesmo hash — MAS so do que e entrada de
// recomendacao. O anel de exibidos (mostProx + mostrado[]) fica fora: ele
// so aprende "ja apareceu na fileira", e se entrasse no hash a propria
// exposicao faria a cena que acabou de subir parar de valer (revisao
// FAROL45 r1).
static uint32_t hashModelo(const FarolGosto *g) {
  static const struct { size_t de, ate; } T[] = {
    { 0, offsetof(FarolGosto, mostProx) },
    { offsetof(FarolGosto, genero), offsetof(FarolGosto, mostrado) },
    { offsetof(FarolGosto, horaResto), sizeof(FarolGosto) },
  };
  const unsigned char *p = (const unsigned char *)g;
  uint32_t h = 2166136261u;
  size_t t, i;
  for (t = 0; t < sizeof T / sizeof *T; t++)
    for (i = T[t].de; i < T[t].ate; i++) h = (h ^ p[i]) * 16777619u;
  return h;
}

// ------------------------------------------------- renderizacao de texto ---
static const char *modeloLiteral(const char *m) {
  static const struct { const char *nome, *lit; } MODS[] = {
#define FAROL_MOD_X(n) { "FT_" #n, FT_##n },
    FAROL_FRASES(FAROL_MOD_X)
#undef FAROL_MOD_X
  };
  size_t i;
  if (!m || !m[0]) return NULL;
  for (i = 0; i < sizeof MODS / sizeof *MODS; i++)
    if (!strcmp(m, MODS[i].nome)) return MODS[i].lit;
  return NULL;
}

// id de genero -> nome. Positivo e o id do TMDB; negativo e o mapa_hash_nome
// do NOME do genero como o catalogo o escreveu (PT ou EN, por isso as duas
// listas). Sem traducao o argumento nao vira linha — a regra da ALMA.
static const char *generoNome(long id) {
  // Os nomes de exibicao sao so os que a tabela de idiomas ja conhece —
  // o combinado da TV vira o genero canonico do mapa (10759 -> Acao,
  // 10768 -> Guerra; 10770 "Filme para TV" fica sem nome e sem linha).
  static const struct { int id; const char *pt; } G[] = {
    { 28, "Ação" }, { 12, "Aventura" }, { 16, "Animação" }, { 35, "Comédia" },
    { 80, "Crime" }, { 99, "Documentário" }, { 18, "Drama" }, { 10751, "Família" },
    { 14, "Fantasia" }, { 36, "História" }, { 27, "Terror" }, { 10402, "Música" },
    { 9648, "Mistério" }, { 10749, "Romance" }, { 878, "Ficção científica" },
    { 53, "Suspense" }, { 10752, "Guerra" }, { 37, "Faroeste" },
    { 10759, "Ação" }, { 10762, "Infantil" }, { 10763, "Notícias" },
    { 10764, "Reality" }, { 10765, "Ficção científica" }, { 10766, "Novela" },
    { 10767, "Talk show" }, { 10768, "Guerra" },
  };
  // id negativo = hash do NOME guardado na ficha, que pode vir em PT ou em
  // EN conforme a fonte: a chave e o nome como veio, a exibicao e sempre a
  // forma canonica que a tabela de idiomas traduz.
  static const struct { const char *chave; const char *pt; } N[] = {
    { "Ação", "Ação" }, { "Aventura", "Aventura" }, { "Animação", "Animação" },
    { "Comédia", "Comédia" }, { "Crime", "Crime" },
    { "Documentário", "Documentário" }, { "Drama", "Drama" },
    { "Família", "Família" }, { "Fantasia", "Fantasia" },
    { "História", "História" }, { "Terror", "Terror" }, { "Música", "Música" },
    { "Mistério", "Mistério" }, { "Romance", "Romance" },
    { "Ficção científica", "Ficção científica" }, { "Suspense", "Suspense" },
    { "Guerra", "Guerra" }, { "Faroeste", "Faroeste" },
    { "Infantil", "Infantil" }, { "Notícias", "Notícias" },
    { "Reality", "Reality" }, { "Novela", "Novela" },
    { "Talk show", "Talk show" },
    { "Action", "Ação" }, { "Action & Adventure", "Ação" },
    { "Adventure", "Aventura" }, { "Animation", "Animação" },
    { "Comedy", "Comédia" }, { "Crime", "Crime" },
    { "Documentary", "Documentário" }, { "Drama", "Drama" },
    { "Family", "Família" }, { "Fantasy", "Fantasia" },
    { "History", "História" }, { "Horror", "Terror" }, { "Music", "Música" },
    { "Mystery", "Mistério" }, { "Romance", "Romance" },
    { "Sci-Fi & Fantasy", "Ficção científica" },
    { "Science Fiction", "Ficção científica" }, { "Thriller", "Suspense" },
    { "War", "Guerra" }, { "War & Politics", "Guerra" },
    { "Western", "Faroeste" }, { "Kids", "Infantil" }, { "News", "Notícias" },
    { "Reality", "Reality" }, { "Soap", "Novela" }, { "Talk", "Talk show" },
  };
  size_t i;
  if (id > 0) {
    for (i = 0; i < sizeof G / sizeof *G; i++)
      if (G[i].id == id) return i18n(G[i].pt);
    return NULL;
  }
  for (i = 0; i < sizeof N / sizeof *N; i++)
    if ((long)mapa_hash_nome(N[i].chave) == id) return i18n(N[i].pt);
  return NULL;
}

// id de pessoa -> nome. A tabela e alimentada na varredura do catalogo com
// os dois espacos de id da ficha (tmdb > 0 e mapa_hash_nome < 0).
static void pessoaGrava(const char *nome, long tmdb) {
  if (!nome[0] || nPessoaT >= FAROL_PESSOA_T) return;
  long ids[2] = { tmdb > 0 ? tmdb : 0, mapa_hash_nome(nome) };
  for (int k = 0; k < 2; k++) {
    long id = ids[k];
    int i;
    if (!id) continue;
    for (i = 0; i < nPessoaT; i++) if (pessoaT[i].id == id) break;
    if (i == nPessoaT) {
      if (nPessoaT >= FAROL_PESSOA_T - 1) return;
      pessoaT[nPessoaT].id = (int32_t)id;
      snprintf(pessoaT[nPessoaT].nome, sizeof pessoaT[nPessoaT].nome, "%s", nome);
      nPessoaT++;
    }
  }
}
static const char *pessoaNome(long id) {
  int i;
  for (i = 0; i < nPessoaT; i++) if (pessoaT[i].id == id) return pessoaT[i].nome;
  return NULL;
}

// Resolve um argumento do modelo a NOME. NULL = nao resolve: a linha cai
// inteira, nunca sai id cru na tela (ALMA + CONTRATO de argumentos da 44).
static const char *argNomeExt(const char *a, const FarolComporCand *sc, int nSc,
                              char *dst, size_t cap) {
  if (!a || !a[0]) return NULL;
  if (a[0] == 'c' && a[1] >= '0' && a[1] <= '9') {
    int idx = atoi(a + 1);
    CatItem ci;
    if (sc) {
      if (idx < 0 || idx >= nSc) return NULL;
      if (sc[idx].imdb[0] && cat_copiar_por_id(sc[idx].imdb, NULL, &ci) &&
          ci.titulo[0] && !strcmp(ci.imdb, sc[idx].imdb)) {
        snprintf(dst, cap, "%s", ci.titulo); return dst;
      }
      if (sc[idx].titulo[0]) { snprintf(dst, cap, "%s", sc[idx].titulo); return dst; }
      return NULL;
    }
    if (idx < 0 || idx >= nCandAtivo) return NULL;
    if (refC[idx].catIdx >= 0 && cat_copiar_item(refC[idx].catIdx, &ci) &&
        ci.titulo[0]) { snprintf(dst, cap, "%s", ci.titulo); return dst; }
    return NULL;
  }
  if (a[0] == 't' && a[1] == 't') {
    // cat_indice_por_imdb catupa cat_revisao() internamente; a copia sai do
    // catalogo da troca, nao de uma versao a meio.
    int i = cat_indice_por_imdb(a);
    CatItem ci; char t[160];
    if (i >= 0 && cat_copiar_item(i, &ci) && ci.titulo[0] &&
        !strcmp(ci.imdb, a)) {
      snprintf(dst, cap, "%s", ci.titulo); return dst;
    }
    if (diario_nome(a, t, sizeof t, NULL, NULL, 0) && t[0]) {
      snprintf(dst, cap, "%s", t); return dst;
    }
    if (sc) {
      int k;
      for (k = 0; k < nSc; k++) {
        if (!strcmp(sc[k].imdb, a) && sc[k].titulo[0]) {
          snprintf(dst, cap, "%s", sc[k].titulo); return dst;
        }
      }
    }
    return NULL;
  }
  if (a[0] == 'g' || a[0] == 'p') {
    const char *n = a[0] == 'g' ? generoNome(atol(a + 1))
                                : pessoaNome(atol(a + 1));
    if (!n) return NULL;
    snprintf(dst, cap, "%s", n); return dst;
  }
  if (a[0] == 'k') return NULL;      // sem tabela id->nome de tema local
  if (a[0] == 'u')
    return recomenda_pessoa_canonica(a + 1, dst, cap) ? dst : NULL;
  snprintf(dst, cap, "%s", a);       // numero, duracao "95", hora "23:40"
  return dst;
}

// FarolTexto -> string pronta (i18n aplicada sobre o literal do modelo,
// como o resto do app). 0 = sem linha honesta: sem modelo, aridade torta
// ou argumento que nao virou nome.
static int renderTextoExt(const FarolCena *c, const FarolTexto *t,
                          const FarolComporCand *sc, int nSc,
                          char *dst, size_t cap) {
  char ordem[FAROL_ARGS + 1], buf[FAROL_ARGS][160];
  const char *sv[FAROL_ARGS];
  int dv[FAROL_ARGS], nO = 0, i, cod = 0;
  const char *fmt, *p;
  dst[0] = 0;
  if (!t || !farolpeca_texto_tem(t)) return 0;
  if (t->usaX) {
    const char *x = farolpeca_x(c, t);
    snprintf(dst, cap, "%s", x ? x : "");
    return dst[0] != 0;
  }
  fmt = modeloLiteral(t->m);
  if (!fmt) return 0;
  fmt = i18n(fmt);
  for (p = fmt; *p && nO < FAROL_ARGS; p++)
    if (p[0] == '%' && (p[1] == 's' || p[1] == 'd')) { ordem[nO] = p[1]; nO++; p++; }
  ordem[nO] = 0;
  if (nO != t->nArgs) return 0;
  for (i = 0; i < nO; i++) {
    if (ordem[i] == 'd') { dv[i] = atoi(t->a[i]); sv[i] = NULL; }
    else {
      const char *s = argNomeExt(t->a[i], sc, nSc, buf[i], sizeof buf[i]);
      if (!s) return 0;
      sv[i] = s; dv[i] = 0;
    }
    cod = cod * 4 + (ordem[i] == 'd' ? 2 : 1);
  }
  switch (cod) {
  case 0:                     snprintf(dst, cap, "%s", fmt); break;
  case 1:                     snprintf(dst, cap, fmt, sv[0]); break;
  case 2:                     snprintf(dst, cap, fmt, dv[0]); break;
  case 5:                     snprintf(dst, cap, fmt, sv[0], sv[1]); break;
  case 6:                     snprintf(dst, cap, fmt, sv[0], dv[1]); break;
  case 9:                     snprintf(dst, cap, fmt, dv[0], sv[1]); break;
  case 10:                    snprintf(dst, cap, fmt, dv[0], dv[1]); break;
  case 21:                    snprintf(dst, cap, fmt, sv[0], sv[1], sv[2]); break;
  case 25:                    snprintf(dst, cap, fmt, sv[0], dv[1], sv[2]); break;
  case 26:                    snprintf(dst, cap, fmt, sv[0], dv[1], dv[2]); break;
  case 37:                    snprintf(dst, cap, fmt, dv[0], sv[1], sv[2]); break;
  case 38:                    snprintf(dst, cap, fmt, dv[0], sv[1], sv[2]); break;
  case 41:                    snprintf(dst, cap, fmt, dv[0], dv[1], sv[2]); break;
  case 42:                    snprintf(dst, cap, fmt, dv[0], dv[1], dv[2]); break;
  case 85:                    snprintf(dst, cap, fmt, sv[0], sv[1], sv[2], sv[3]); break;
  default:                    return 0;
  }
  return dst[0] != 0;
}

__attribute__((unused))
static int renderTexto(const FarolCena *c, const FarolTexto *t,
                       char *dst, size_t cap) {
  return renderTextoExt(c, t, NULL, 0, dst, cap);
}

// --------------------------------------------------------------- sementes --
// Ate 16 titulos vistos mais recentes: a regra de diversidade ("mesma
// semente") e o motivo FMO_TERMINOU leem daqui. `ref` e o "tt..." que nomeia
// a semente nos argumentos; id que nao e IMDb fica sem ref e o motivo
// TERMINOU dela nao sai (sem motivo verdadeiro, sem frase).
static int coletarSementes(int perfil) {
  int n = diario_n(perfil), ns = 0, i;
  for (i = n - 1; i >= 0 && ns < FAROL_SEM_MAX; i--) {
    DiarioEntrada e; DiarioTitulo t; int j, idx;
    const CatItem *ci;
    if (!diario_entrada(perfil, i, &e) || !e.id[0]) continue;
    for (j = 0; j < ns; j++) if (!strcmp(semIds[j], e.id)) break;
    if (j < ns) continue;
    snprintf(semIds[ns], sizeof semIds[ns], "%s", e.id);
    memset(&fichasS[ns], 0, sizeof fichasS[ns]);
    memset(&sem[ns], 0, sizeof sem[ns]);
    sem[ns].ficha = NULL;
    idx = cat_indice_por_imdb(e.id);
    if (idx >= 0 && (ci = cat_item(idx)) != NULL &&
        farolficha_ler_item(ci, &fichasS[ns]))
      sem[ns].ficha = &fichasS[ns];
    // "terminou" so e dito quando a entrada NAO e parcial — numa serie o
    // agregado nao sabe dizer "fechou", entao o motivo fica para o filme.
    sem[ns].terminou = e.tipo == DIARIO_FILME && !(e.flags & DIARIO_F_PARCIAL);
    if (!diario_titulo(perfil, e.id, &t)) { /* sem agregado, vale a entrada */ }
    semRef[ns] = !strncmp(e.id, "tt", 2) ? semIds[ns] : NULL;
    ns++;
  }
  return ns;
}

// -------------------------------------------------------------- candidatos -
static int candAcha(const char *imdb) {
  int i;
  for (i = 0; i < nCandAtivo; i++) if (!strcmp(refC[i].imdb, imdb)) return i;
  return -1;
}
static int mesmaObraImdb(const char *a, const char *b);
static int emColecao(const char *imdb) {
  int i;
  for (i = 0; i < nCwImdb; i++) if (mesmaObraImdb(cwImdb[i], imdb)) return 1;
  return 0;
}
static void candDeItem(const CatItem *ci, int catIdx, int fontes, int flags) {
  FarolRecCand *c;
  int i = nCandAtivo;
  if (i >= FAROL_CAND_MAX) return;
  memset(&cand[i], 0, sizeof cand[i]);
  memset(&fichasC[i], 0, sizeof fichasC[i]);
  if (farolficha_ler_item(ci, &fichasC[i])) {
    // A ficha ja guardada (do detalhe do TMDB, com tema real) vale mais que
    // a reconstrucao do catalogo — sem tema a fileira "porque voce viu X"
    // nunca sai. So leitura do cache; nao enche a LRU com ficha do catalogo.
    FarolFicha det;
    if (farolsinal_ficha_do_item(ci, &det) && det.nTema > fichasC[i].nTema)
      fichasC[i] = det;
    cand[i].ficha = &fichasC[i];
    cand[i].chave = farolficha_chave(&fichasC[i]);
  }
  cand[i].h = mapa_hash_titulo(ci->titulo);
  cand[i].semente = FRC_SEM_SEMENTE;
  cand[i].fontes = (uint8_t)fontes;
  cand[i].flags = (uint8_t)flags;
  snprintf(refC[i].imdb, sizeof refC[i].imdb, "%s", ci->imdb);
  snprintf(refC[i].tipo, sizeof refC[i].tipo, "%s", ci->tipo);
  snprintf(refC[i].titulo, sizeof refC[i].titulo, "%s", ci->titulo);
  refC[i].catIdx = catIdx;
  salvoD[i] = 0;
  nCandAtivo = i + 1;
  (void)c;
}
// A fileira "Continuar assistindo" publicada na volta anterior: o que ja
// esta nela sai dos candidatos (FRC_FL_CONTINUAR — regra so da Home). Os
// imdb sao capturados DENTRO da trava do catalogo (cat_fileira_imdb) — ler
// cat_fileira()/cat_item() por fora corria com cat_trocar_continuar()
// reescrevendo a fileira no meio da coleta (revisao FAROL45 r1).
static void coletarContinuar(void) {
  nCwImdb = cat_fileira_imdb("continue_watching", cwImdb, 48, 64);
}
// Varredura do catalogo publicado + salvos nao vistos. Vistos, duplicatas,
// itens do Continuar e o que o perfil infantil nao pode tocar saem aqui
// (VISTO/CONTINUAR nem viram candidato; FORA_CLASS fica de flag para o motor
// unir por chave como manda a tabela 3.1).
static int coletarCandidatos(int infantil, const SensePolitica *pol) {
  int i, n = cat_n(), ns;
  nCandAtivo = 0; nPessoaT = 0;
  coletarContinuar();
  for (i = 0; i < n && nCandAtivo < FAROL_CAND_MAX; i++) {
    const CatItem *ci = cat_item(i);
    int e;
    if (!ci || !ci->imdb[0]) continue;
    for (e = 0; e < CAT_ELENCO_MAX && ci->elenco[e].nome[0]; e++)
      pessoaGrava(ci->elenco[e].nome, ci->elenco[e].tmdb);
    if (strcmp(ci->tipo, "movie") && strcmp(ci->tipo, "series")) continue;
    if (cat_visto(ci) || emColecao(ci->imdb) || candAcha(ci->imdb) >= 0 || trocado(ci->imdb)) continue;
    if (pol && sensepolitica_permite && !sensepolitica_permite(pol, ci)) continue;
    candDeItem(ci, i, FRC_F_CATALOGO,
               infantil && !perfil_infantil_classif_ok(ci->classificacao)
                 ? FRC_FL_FORA_CLASS : 0);
  }
  // SALVOS: flag + dia nos que ja sao candidato; os fora do catalogo entram
  // so com id IMDb (contrato FORA_CAT + TEM_IMDB) e ficha do proprio SalvoItem.
  ns = salvos_n();
  for (i = 0; i < ns && nCandAtivo < FAROL_CAND_MAX; i++) {
    const SalvoItem *s = salvos_item(i);
    int j; DiarioTitulo t;
    if (!s || !s->id[0] || emColecao(s->id) || trocado(s->id)) continue;
    j = candAcha(s->id);
    if (j >= 0) {
      cand[j].fontes |= FRC_F_SALVO;
      salvoD[j] = (uint16_t)diaDe(s->quandoS);
      continue;
    }
    if (strncmp(s->id, "tt", 2)) continue;           // sem TEM_IMDB nao entra
    if (diario_titulo(perfis_ativo(), s->id, &t) && t.vezes > 0) continue;
    {
      CatItem tmp;
      memset(&tmp, 0, sizeof tmp);
      snprintf(tmp.imdb, sizeof tmp.imdb, "%s", s->id);
      snprintf(tmp.tipo, sizeof tmp.tipo, "%s", s->tipo);
      snprintf(tmp.titulo, sizeof tmp.titulo, "%s", s->titulo);
      if (pol && sensepolitica_permite && !sensepolitica_permite(pol, &tmp)) continue;
      candDeItem(&tmp, -1, FRC_F_SALVO, FRC_FL_FORA_CAT | FRC_FL_TEM_IMDB);
      salvoD[nCandAtivo - 1] = (uint16_t)diaDe(s->quandoS);
    }
  }
  return nCandAtivo;
}

static const char *comporPessoaLookup(int32_t id, void *u) {
  (void)u;
  return pessoaNome((long)id);
}

// Titulo de ancora SO com proveniencia publica (o catalogo). O nome que so o
// Diario conhece e privado: nunca vira `gosto.ancoras` (PLANO-GOSTO 5.3).
static void comporTituloPublico(const char *imdb, char *dst, size_t cap) {
  CatItem ci;
  dst[0] = '\0';
  if (!imdb || !imdb[0]) return;
  if (cat_copiar_por_id(imdb, NULL, &ci) && ci.titulo[0] &&
      !strcmp(ci.imdb, imdb)) {
    snprintf(dst, cap, "%s", ci.titulo);
  }
}

static int comporMontarResumo(const FarolCenaCtx *ctx, int *nCandOut, int *nAncOut) {
  FarolRecCtx rctx;
  FarolRecItem rec[FAROL_COMPOR_CAND_MAX];
  int nr, i, nc = 0, na = 0;

  *nCandOut = 0;
  *nAncOut = 0;
  if (!ctx || !ctx->g || ctx->nCand <= 0) return 0;

  memset(&rctx, 0, sizeof rctx);
  rctx.g = ctx->g;
  rctx.sementes = ctx->sementes;
  rctx.nSementes = ctx->nSementes;
  rctx.dia = ctx->dia;
  rctx.faixaHora = ctx->faixaHora;
  rctx.naHome = 1;
  rctx.semente = ctx->semente;

  nr = farolrec_escolher(&rctx, ctx->cand, ctx->nCand, rec, FAROL_COMPOR_CAND_MAX);
  if (nr <= 0) return 0;

  memset(compCand, 0, sizeof compCand);
  memset(compAnc, 0, sizeof compAnc);

  for (i = 0; i < nr && nc < FAROL_COMPOR_CAND_MAX; i++) {
    int idx = rec[i].cand;
    FarolComporCand *cc;
    const FarolFicha *f;
    int m, k;
    if (idx < 0 || idx >= ctx->nCand) continue;
    if (strncmp(refC[idx].imdb, "tt", 2) != 0) continue;

    cc = &compCand[nc];
    snprintf(cc->imdb, sizeof cc->imdb, "%s", refC[idx].imdb);
    cc->tipo = !strcmp(refC[idx].tipo, "series") ? 1 : 0;
    snprintf(cc->titulo, sizeof cc->titulo, "%s", refC[idx].titulo);
    cc->nota10 = -1;
    cc->pontos = rec[i].pontos;

    f = ctx->cand[idx].ficha;
    if (f) {
      cc->tmdb = f->tmdb;
      cc->ano = (int16_t)f->ano;
      cc->minutos = (int16_t)f->minutos;
      if (f->nota > 0 && f->nota <= 100) cc->nota10 = (int16_t)f->nota;
      for (k = 0; k < f->nGenero && k < FAROL_FICHA_GEN && cc->nGeneros < 8; k++) {
        if (f->genero[k] > 0) cc->generos[cc->nGeneros++] = f->genero[k];
      }
    }

    for (m = 0; m < rec[i].nMotivo && m < FAROL_REC_MOTIVOS && cc->nMotivos < FAROL_COMPOR_MOT_MAX; m++) {
      const FarolRecMotivo *rm = &rec[i].motivo[m];
      if (rm->tipo == FMO_AMIGO || rm->tipo == FMO_RECOMENDADO) {
        // Sempre anonimizado no fio HTTP.
        cc->motivos[cc->nMotivos].tipo = rm->tipo;
        cc->motivos[cc->nMotivos].a = 0;
        cc->motivos[cc->nMotivos].b = 0;
        cc->nMotivos++;
      } else if (rm->tipo == FMO_TERMINOU) {
        int sIdx = rm->a;
        const char *tt = (sIdx >= 0 && sIdx < ctx->nSementes) ? ctx->sementeRef[sIdx] : NULL;
        int ai = -1, a;
        if (!tt || strncmp(tt, "tt", 2) != 0) continue;
        // Entrada parcial (ou serie) nao sustenta "terminou".
        if (!ctx->sementes[sIdx].terminou) continue;
        for (a = 0; a < na; a++) {
          if (!strcmp(compAnc[a].id, tt)) { ai = a; break; }
        }
        if (ai < 0 && na < FAROL_COMPOR_ANCORA_MAX) {
          char tit[100];
          comporTituloPublico(tt, tit, sizeof tit);
          if (tit[0]) {
            snprintf(compAnc[na].id, sizeof compAnc[na].id, "%s", tt);
            snprintf(compAnc[na].titulo, sizeof compAnc[na].titulo, "%s", tit);
            ai = na++;
          }
        }
        if (ai >= 0) {
          cc->motivos[cc->nMotivos].tipo = FMO_TERMINOU;
          cc->motivos[cc->nMotivos].a = ai;
          cc->motivos[cc->nMotivos].b = 0;
          cc->nMotivos++;
        }
      } else if (rm->tipo == FMO_GENERO || rm->tipo == FMO_PESSOA ||
                 rm->tipo == FMO_TEMA || rm->tipo == FMO_FORA_CURVA) {
        if (rm->a <= 0) continue;
        cc->motivos[cc->nMotivos].tipo = rm->tipo;
        cc->motivos[cc->nMotivos].a = rm->a;
        cc->motivos[cc->nMotivos].b = 0;
        cc->nMotivos++;
      } else if (rm->tipo == FMO_SALVO || rm->tipo == FMO_CABE_HOJE || rm->tipo == FMO_REVER) {
        cc->motivos[cc->nMotivos].tipo = rm->tipo;
        cc->motivos[cc->nMotivos].a = (rm->tipo == FMO_CABE_HOJE) ? cc->minutos : 0;
        cc->motivos[cc->nMotivos].b = 0;
        cc->nMotivos++;
      }
    }
    nc++;
  }

  // Sem completar vagas de ancora com sementes: so vai a ancora que um
  // motivo FMO_TERMINOU acima cita (e o corpo ainda descarta a que nenhum
  // candidato efetivamente enviado referencia).

  *nCandOut = nc;
  *nAncOut = na;
  return nc > 0;
}

static int popularFilDeCena(const FarolCena *cp, const FarolComporCand *sc, int nSc,
                            int nCandRef, const SensePolitica *pol,
                            FarolHomeFil filOut[2]) {
  int p, f = 0, i;
  for (p = 0; p < cp->nPecas && f < 2; p++) {
    const FarolPeca *pc = &cp->pecas[p];
    FarolHomeFil *nf;
    int origToNew[FAROL_ITENS_MAX];
    if (pc->tipo != FP_FILEIRA) continue;
    if (strcmp(pc->u.fileira.id, "gosto1") && strcmp(pc->u.fileira.id, "gosto2"))
      continue;
    if (pc->u.fileira.nItens < 6) continue;             // o minimo da P1
    nf = &filOut[f];
    memset(nf, 0, sizeof *nf);
    for (i = 0; i < FAROL_ITENS_MAX; i++) origToNew[i] = -1;
    snprintf(nf->chave, sizeof nf->chave, "farol_%s", pc->u.fileira.id);
    if (!renderTextoExt(cp, &pc->u.fileira.titulo, sc, nSc,
                        nf->titulo, sizeof nf->titulo))
      snprintf(nf->titulo, sizeof nf->titulo, "%s", i18n(FT_FIL_RECOMENDADOS));
    renderTextoExt(cp, &pc->u.fileira.sub, sc, nSc, nf->sub, sizeof nf->sub);
    for (i = 0; i < pc->u.fileira.nItens && i < FAROL_ITENS_MAX &&
                nf->nItens < FAROL_ITENS_MAX; i++) {
      const FarolRef *ref = &pc->u.fileira.itens[i];
      FarolHomeItem *hi;
      const char *imdb = NULL, *tipo = "movie";
      char titulo[160] = "";
      // Um so CatItem no escopo do item: `tipo` pode apontar para ci.tipo e e
      // lido depois dos ramos (antes, ci morria no fim do bloco do ramo).
      CatItem ci;
      int temCi = 0;
      if (sc && ref->c >= 0 && ref->c < nSc) {
        imdb = sc[ref->c].imdb;
        tipo = sc[ref->c].tipo ? "series" : "movie";
        if (imdb[0] && cat_copiar_por_id(imdb, NULL, &ci) &&
            !strcmp(ci.imdb, imdb) && ci.titulo[0]) {
          temCi = 1;
          snprintf(titulo, sizeof titulo, "%s", ci.titulo);
          if (ci.tipo[0]) tipo = ci.tipo;
        } else if (sc[ref->c].titulo[0]) {
          snprintf(titulo, sizeof titulo, "%s", sc[ref->c].titulo);
        }
      } else if (!sc && ref->c >= 0 && ref->c < nCandRef) { // "c<n>" regras
        imdb = refC[ref->c].imdb; tipo = refC[ref->c].tipo;
        if (refC[ref->c].catIdx >= 0 &&
            cat_copiar_item(refC[ref->c].catIdx, &ci) &&
            !strcmp(ci.imdb, imdb)) {
          temCi = 1;
          snprintf(titulo, sizeof titulo, "%s", ci.titulo);
        } else if (refC[ref->c].titulo[0])
          snprintf(titulo, sizeof titulo, "%s", refC[ref->c].titulo);
      } else if (ref->s[0]) {                               // "tt<digitos>"
        imdb = ref->s;
        if (cat_copiar_por_id(ref->s, NULL, &ci) &&
            !strcmp(ci.imdb, ref->s)) {
          temCi = 1;
          snprintf(titulo, sizeof titulo, "%s", ci.titulo);
          if (ci.tipo[0]) tipo = ci.tipo;
        } else {
          diario_nome(ref->s, titulo, sizeof titulo, NULL, NULL, 0);
        }
      }
      if (!imdb || !imdb[0]) break;                     // itens sao contiguos
      if (pol) {
        if (temCi) {
          if (sensepolitica_permite && !sensepolitica_permite(pol, &ci)) continue;
        } else if (sensepolitica_tem_restricao_dura &&
                   sensepolitica_tem_restricao_dura(pol)) {
          continue;
        }
      }
      hi = &nf->it[nf->nItens];
      snprintf(hi->imdb, sizeof hi->imdb, "%s", imdb);
      snprintf(hi->tipo, sizeof hi->tipo, "%s", tipo);
      snprintf(hi->titulo, sizeof hi->titulo, "%s", titulo);
      origToNew[i] = nf->nItens++;
    }
    if (nf->nItens < 6) continue;
    for (i = 0; i < pc->u.fileira.nMotivo; i++) {
      const FarolMotivo *mo = &pc->u.fileira.motivo[i];
      int dst = (mo->item >= 0 && mo->item < FAROL_ITENS_MAX) ? origToNew[mo->item] : -1;
      if (dst < 0 || dst >= nf->nItens) continue;
      if (!strcmp(mo->t.m, "FT_MOT_FORA_CURVA")) nf->it[dst].foraCurva = 1;
      nf->it[dst].motTipo = (uint8_t)motivoTipo(mo->t.m);
      renderTextoExt(cp, &mo->t, sc, nSc,
                     nf->it[dst].motivo, sizeof nf->it[dst].motivo);
    }
    f++;
  }
  return f;
}

// ----------------------------------------------------------------- compor --
// Compoe, valida e ADOTA. Devolve 1 quando uma cena nova foi adotada.
// Falhou em qualquer degrau -> 0 e quem chama decide sobre a antiga (o
// contrato: nunca reaproveitar).
static int comporSofaHome(const SensePolitica *pol, int nCand, FarolHomeFil filOut[2]) {
  const CatItem *ptrs[128];
  int idxs[128], candMap[128], bonus[128];
  int cap = nCand < 128 ? nCand : 128;
  int nSel = 0, i, j;
  CatItem *tmpCat;
  FarolHomeFil *nf;
  char exp[128];

  if (cap < 6) return 0;
  tmpCat = malloc((size_t)cap * sizeof *tmpCat);
  if (!tmpCat) return 0;
  for (i = 0; i < nCand && nSel < cap; i++) {
    if (refC[i].catIdx < 0 || !cat_copiar_item(refC[i].catIdx, &tmpCat[nSel]))
      continue;
    if (strcmp(tmpCat[nSel].imdb, refC[i].imdb) != 0) continue;
    ptrs[nSel] = &tmpCat[nSel];
    idxs[nSel] = nSel;
    candMap[nSel] = i;
    bonus[nSel] = sensepolitica_bonus_ficha
                    ? sensepolitica_bonus_ficha(pol, &tmpCat[nSel], cand[i].ficha)
                    : 0;
    nSel++;
  }
  if (nSel < 6) {
    free(tmpCat);
    return 0;
  }

  if (!pol->infantil && pol->nPerfis >= 2 && sensepolitica_ordenar_sofa) {
    sensepolitica_ordenar_sofa(pol, ptrs, idxs, nSel);
  } else {
    for (i = 1; i < nSel; i++) {
      int k = idxs[i];
      int bk = bonus[k];
      j = i - 1;
      while (j >= 0 && bonus[idxs[j]] < bk) {
        idxs[j + 1] = idxs[j];
        j--;
      }
      idxs[j + 1] = k;
    }
  }
  free(tmpCat);

  nf = &filOut[0];
  memset(nf, 0, sizeof *nf);
  snprintf(nf->chave, sizeof nf->chave, "farol_gosto1");
  snprintf(nf->titulo, sizeof nf->titulo, "%s",
           i18n((pol->familia && pol->nPerfis < 2)
                  ? FT_SENSE_FAMILIA_NOITE
                  : FT_FIL_RECOMENDADOS));
  exp[0] = 0;
  if (sensesofa_explicacao && sensesofa_explicacao(exp, sizeof exp))
    snprintf(nf->sub, sizeof nf->sub, "%s", exp);
  for (i = 0; i < nSel && nf->nItens < FAROL_ITENS_MAX; i++) {
    int slot = idxs[i];
    int cIdx = candMap[slot];
    FarolHomeItem *hi = &nf->it[nf->nItens++];
    snprintf(hi->imdb, sizeof hi->imdb, "%s", refC[cIdx].imdb);
    snprintf(hi->tipo, sizeof hi->tipo, "%s", refC[cIdx].tipo);
    snprintf(hi->titulo, sizeof hi->titulo, "%s", refC[cIdx].titulo);
    if (exp[0]) snprintf(hi->motivo, sizeof hi->motivo, "%s", exp);
  }
  return nf->nItens >= 6 ? 1 : 0;
}

static int compor(long long agora, int perfil) {
  static struct {
    int valida, nFil; FarolHomeFil fil[2];
    long long feita, valeS; int perfil; unsigned revCat; uint32_t hModelo;
    unsigned comporGen;
  } nova;
  FarolGosto g;
  FarolUsoContadores uso;
  FarolCenaCtx ctx;
  SensePoliticaSnap pSnap;
  int nSem, nCand, n, rc, f = 0, fimSem, sofaAtivo = 0, nivel;
  int nCompCand = 0, nCompAnc = 0, nLlmCand = 0;
  uint32_t hm, llmHm = 0;

  memset(&pSnap, 0, sizeof pSnap);
  if (sensepolitica_atual) sensepolitica_atual(&pSnap);
  sofaAtivo = (sensesofa_ativo && sensesofa_ativo());
  if (!farolsinal_modelo(&g)) memset(&g, 0, sizeof g);
  nivel = farolrec_nivel(&g);
  if (nivel < 1 && !(sofaAtivo && (pSnap.pol.familia || (pSnap.pol.nPerfis >= 2 && !pSnap.pol.infantil))))
    return 0;                 // frio 0 sem sessao ativa do sofa: nunca sai
  memset(&nova, 0, sizeof nova);
  hm = hashModelo(&g);
  if (sofaAtivo) {
    hm ^= 2654435769u ^ (unsigned)pSnap.pol.familia * 17u ^ (unsigned)pSnap.pol.nPerfis * 31u;
  }
  {
    const SenseRegraLivre *rl = &pSnap.pol.regras.livre;
    hm ^= (uint32_t)pSnap.pol.regras.flags * 2654435761u;
    hm ^= ((uint32_t)rl->ativa << 24) ^ ((uint32_t)rl->genero << 16) ^
          ((uint32_t)rl->polaridade << 12) ^ ((uint32_t)rl->tipo << 8) ^
          ((uint32_t)rl->maxMinutos << 3) ^ ((uint32_t)rl->maxTemporadas << 1) ^
          (uint32_t)rl->audio;
  }
  nSem = coletarSementes(perfil);
  nCand = coletarCandidatos(perfil_infantil_ativo() || pSnap.pol.infantil, &pSnap.pol);
  farolsinal_uso_obter(&uso);
  memset(&ctx, 0, sizeof ctx);
  ctx.g = &g;
  ctx.cand = cand; ctx.nCand = nCand;
  ctx.sementes = sem; ctx.nSementes = nSem;
  ctx.sementeRef = semRef;
  ctx.salvoDia = salvoD;
  ctx.dia = (uint16_t)diaDe(agora);
  ctx.faixaHora = (uint8_t)faixaAgoraFim(agora, &fimSem);
  ctx.fimSemana = (uint8_t)fimSem;
  ctx.perfil = perfil;
  ctx.feita = agora;
  ctx.valeS = 86400;                    // a cena da Home vale 24 h (4.2)
  ctx.semente = (uint32_t)ctx.dia * 2654435761u ^ (uint32_t)(perfil + 1);
  ctx.expVistas = uso.expVistas;
  ctx.expAbertas = uso.expAbertas;
  ctx.expTocadas = uso.expTocadas;
  ctx.normVistas = uso.vistas;
  ctx.normAbertas = uso.normAbertas;
  ctx.normTocadas = uso.normTocadas;
  ctx.expSeq = uso.expSeq;

  if (nivel == 1) {
    int temSemente = 0, temGenPos = 0, gi, ci2;
    for (ci2 = 0; ci2 < nCand; ci2++)
      if (cand[ci2].fontes & FRC_F_SEMENTE) { temSemente = 1; break; }
    for (gi = 0; gi < FG_GENERO_N; gi++)
      if (g.genero[gi].id &&
          farolgosto_peso(&g, FG_DIM_GENERO, g.genero[gi].id, ctx.dia) > 0) {
        temGenPos = 1;
        break;
      }
    if (!temSemente && temGenPos) {
      for (ci2 = 0; ci2 < nCand; ci2++) {
        const FarolFicha *f2 = cand[ci2].ficha;
        int k, temNeg = 0, okGen = 0;
        if (!(cand[ci2].fontes & FRC_F_CATALOGO) || !f2) continue;
        for (k = 0; k < FAROL_FICHA_GEN && f2->genero[k]; k++) {
          int32_t w = farolgosto_peso(&g, FG_DIM_GENERO, f2->genero[k], ctx.dia);
          if (w < 0) temNeg = 1;
          else okGen = 1;
        }
        if (okGen && !temNeg) cand[ci2].fontes |= FRC_F_SEMENTE;
      }
    }
  }

  // Com sessao de sofa ou familia ativa, fica estritamente local (sem LLM).
  if (!sofaAtivo) {
    if (comporMontarResumo(&ctx, &nCompCand, &nCompAnc)) {
      farolcompor_pedir_home(&g, compCand, nCompCand, compAnc, nCompAnc,
                             comporPessoaLookup, NULL, hm);
    }

    // Preferir a cena LLM ja adotada no fio principal quando valida para o gosto
    // atual; qualquer falha/recusa cai calado para a cena deterministica (44).
    if (farolcompor_cena_adotada(&llmCena, llmCand, &nLlmCand,
                                 FAROL_COMPOR_CAND_MAX, &llmHm) &&
        (llmHm == 0 || llmHm == hm)) {
      f = popularFilDeCena(&llmCena, llmCand, nLlmCand, nLlmCand, &pSnap.pol, nova.fil);
      if (f > 0) nova.comporGen = farolcompor_home_geracao();
      {
        const char *cImdb[FAROL_COMPOR_CAND_MAX], *cTipo[FAROL_COMPOR_CAND_MAX], *cTit[FAROL_COMPOR_CAND_MAX];
        for (int ci = 0; ci < nLlmCand && ci < FAROL_COMPOR_CAND_MAX; ci++) {
          cImdb[ci] = llmCand[ci].imdb;
          cTipo[ci] = llmCand[ci].tipo ? "series" : "movie";
          cTit[ci]  = llmCand[ci].titulo;
        }
        faroldica_adotar_cena(&llmCena, nLlmCand, cImdb, cTipo, cTit);
      }
    }
  } else if ((pSnap.pol.nPerfis >= 2 && !pSnap.pol.infantil) || pSnap.pol.familia) {
    f = comporSofaHome(&pSnap.pol, nCand, nova.fil);
  }

  if (f <= 0 && nivel >= 1) {
    n = farolcena_home(cenaJson, sizeof cenaJson, &ctx, NULL, 0);
    if (n <= 0) return 0;
    rc = farolpeca_ler(&cenaP, cenaJson, nCand);
    if (rc <= 0) return 0;
    f = popularFilDeCena(&cenaP, NULL, 0, nCand, &pSnap.pol, nova.fil);
  }

  nova.nFil = f;
  if (!f) return 0;
  nova.valida = 1;
  nova.feita = agora;
  nova.valeS = ctx.valeS > 0 ? ctx.valeS : 86400;
  nova.perfil = perfil;
  nova.revCat = cat_revisao();
  nova.hModelo = hm;
  pthread_mutex_lock(&travaCena);
  adotada.valida = nova.valida; adotada.feita = nova.feita;
  adotada.valeS = nova.valeS; adotada.perfil = nova.perfil;
  adotada.revCat = nova.revCat; adotada.hModelo = nova.hModelo;
  adotada.comporGen = nova.comporGen;
  adotada.nFil = nova.nFil;
  memcpy(adotada.fil, nova.fil, sizeof adotada.fil);
  perfilSaiu = -1;                        // a cena do perfil esta valida
  __atomic_add_fetch(&geracaoCena, 1, __ATOMIC_RELEASE);
  pthread_mutex_unlock(&travaCena);
  farolsinal_uso_cena(nova.comporGen != 0);
  return 1;
}

static void invalidar(void) {
  pthread_mutex_lock(&travaCena);
  if (adotada.valida) perfilSaiu = adotada.perfil;
  memset(&adotada, 0, sizeof adotada);
  __atomic_add_fetch(&geracaoCena, 1, __ATOMIC_RELEASE);
  pthread_mutex_unlock(&travaCena);
}

// ------------------------------------------------------------------ saida --
int farol_fileira(const char *chave) {
  return chave && (!strcmp(chave, "farol_gosto1") ||
                   !strcmp(chave, "farol_gosto2"));
}

// Duas voltas podem chamar isto de fios ao mesmo tempo (montar cheio e o
// parcial da refacao): sem a trava as duas liam "sem cena", compunham e
// entregavam ao mesmo tempo — cena adotada duas vezes, mostrados marcados
// em dobro e geracao queimada (revisao FAROL45 r1). A trava e so da cola:
// compor pode demorar, mas travaCena (a do motivo/desenho) fica tomada so
// nas copias curtas — o desenho nao espera a cena inteira sair.
static pthread_mutex_t travaCompor = PTHREAD_MUTEX_INITIALIZER;
static void emitirUsrFileiras_(CatItem *lote, int *n, int cap,
                               CatFileira *fils, int *nFils, int capFils);
static void home_fileiras_(CatItem *lote, int *n, int cap,
                           CatFileira *fils, int *nFils, int capFils) {
  static struct {
    int valida, nFil; FarolHomeFil fil[2];
    long long feita, valeS; int perfil, perfilSaiu; uint32_t hModelo;
    unsigned comporGen;
  } snap;
  long long agora;
  int precisa, perfil, f, marcou[2] = { 0, 0 };
  if (!lote || !n || !fils || !nFils) return;
  // O selo vai lido ANTES de copiar a cena: uma leitura depois do bump do
  // zerar so acontece com a chamada ja posterior ao invalidar() — cena
  // velha nunca sai com carimbo novo (FAROL45C).
  const unsigned selo = __atomic_load_n(&seloGosto, __ATOMIC_ACQUIRE);
  // "Nao aparece": recomendacao desligada nesta TV ou modo seguro.
  if (!farolsinal_recomendar() || seguro_perfil_ativo()) { invalidar(); return; }
  agora = agoraS();
  perfil = perfis_ativo();
  pthread_mutex_lock(&travaCena);
  snap.valida = adotada.valida; snap.nFil = adotada.nFil;
  snap.feita = adotada.feita; snap.valeS = adotada.valeS;
  snap.perfil = adotada.perfil; snap.hModelo = adotada.hModelo;
  snap.comporGen = adotada.comporGen;
  snap.perfilSaiu = perfilSaiu;
  memcpy(snap.fil, adotada.fil, sizeof snap.fil);
  pthread_mutex_unlock(&travaCena);
  // Precisa de cena nova? Arranque e troca de perfil recompem sempre; 24 h
  // ou evento forte (modelo mudou) recompem so com a Home fora da tela —
  // cartaz nao troca com a pessoa olhando.
  precisa = !snap.valida || snap.perfil != perfil;
  if (!precisa) {
    FarolGosto g;
    unsigned cGen = farolcompor_home_geracao();
    // Geracao do compositor mudou: cena LLM nova a adotar, ou a projecao
    // LLM anterior (comporGen != 0) perdeu a validade — consentimento
    // revogado, esquecer, troca de perfil — e a deterministica volta.
    if (!farolsinal_modelo(&g) || hashModelo(&g) != snap.hModelo ||
        agora - snap.feita >= snap.valeS ||
        (cGen != snap.comporGen &&
         (snap.comporGen != 0 ||
          farolcompor_cena_adotada(NULL, NULL, NULL, 0, NULL)))) {
      if (!homeVisivel()) precisa = 1;
    }
  } else if (snap.valida && snap.perfil != perfil && homeVisivel()) {
    // A cena adotada e do perfil ANTERIOR: nao emite (vazamento de gosto
    // entre perfis) e nao recompoe com a Home na tela — a proxima volta
    // fora da Home resolve. Na pratica a troca de perfil passa pela tela
    // de escolha, entao a volta seguinte ja compoe.
    memset(&snap, 0, sizeof snap);
    return;
  }
  // Readocao proibida com a Home a vista: a fileira ja saiu de cena (o
  // compositor falhou, ou zerar/opt-out limpou) e trazer uma cena nova de
  // volta troca os cartazes debaixo dos olhos. Vale para o MESMO perfil que
  // perdeu a cena — a primeira cena do perfil novo e a do arranque saem
  // na hora, mesmo com a Home desenhada (revisao FAROL45 r1).
  if (precisa && !snap.valida && snap.perfilSaiu == perfil &&
      snap.perfilSaiu >= 0 && homeVisivel())
    return;
  if (precisa && !compor(agora, perfil)) {
    invalidar();
    memset(&snap, 0, sizeof snap);       // falhou: a antiga nao volta
    return;
  }
  if (precisa) {
    pthread_mutex_lock(&travaCena);
    snap.valida = adotada.valida; snap.nFil = adotada.nFil;
    snap.feita = adotada.feita; snap.valeS = adotada.valeS;
    snap.perfil = adotada.perfil; snap.hModelo = adotada.hModelo;
    snap.comporGen = adotada.comporGen;
    memcpy(snap.fil, adotada.fil, sizeof snap.fil);
    pthread_mutex_unlock(&travaCena);
  }
  if (!snap.valida) return;
  for (f = 0; f < snap.nFil && f < 2; f++) {
    FarolHomeFil *sf = &snap.fil[f];
    CatFileira *cf;
    int i;
    if (sf->nItens < 6) continue;
    // Fileira oculta em Ajustes > Fileiras nao entra (oculta fica oculta).
    if (fil_oculta(sf->chave)) continue;
    if (*nFils >= capFils || *n >= cap) break;
    cf = &fils[*nFils];
    memset(cf, 0, sizeof *cf);
    snprintf(cf->chave, sizeof cf->chave, "%s", sf->chave);
    snprintf(cf->titulo, sizeof cf->titulo, "%s", sf->titulo);
    cf->tipo[0] = 0;                    // mista: nenhum sufixo de tipo
    cf->farolSelo = selo;               // a epoca desta emissao (FAROL45C)
    cf->ini = *n; cf->n = 0;
    for (i = 0; i < sf->nItens && *n < cap; i++) {
      CatItem *dst = &lote[*n];
      int idx = cat_indice_por_imdb(sf->it[i].imdb);
      // O indice sai do catalogo da troca (cat_revisao dentro do indice) e
      // a copia vem conferida pelo imdb — um item nunca entrega meta de
      // outro (revisao FAROL45 r1).
      if (idx >= 0 && cat_copiar_item(idx, dst) &&
          !strcmp(dst->imdb, sf->it[i].imdb)) {
        (*n)++; cf->n++;
      } else {
        // Fora do catalogo: o minimo que abre (busca_pediu_abrir vai pelo
        // imdb) e que nao quebra a fileira. Sem arte e sem meta: o cartaz
        // fica com o titulo, como qualquer item sem capa.
        memset(dst, 0, sizeof *dst);
        snprintf(dst->imdb, sizeof dst->imdb, "%s", sf->it[i].imdb);
        snprintf(dst->tipo, sizeof dst->tipo, "%s", sf->it[i].tipo);
        snprintf(dst->titulo, sizeof dst->titulo, "%s", sf->it[i].titulo);
        (*n)++; cf->n++;
      }
    }
    if (cf->n < 6) { *n = cf->ini; memset(cf, 0, sizeof *cf); continue; }
    (*nFils)++;
    if (!sf->marcada) marcou[f] = 1;
  }
  // Exposicao: uma marcacao por cena adotada e fileira ENTREGUE (o anel de
  // mostrados mede recusa passiva — so conta o que subiu na tela).
  for (f = 0; f < snap.nFil && f < 2; f++) {
    if (!marcou[f]) continue;
    for (int i = 0; i < snap.fil[f].nItens; i++) {
      int idx = cat_indice_por_imdb(snap.fil[f].it[i].imdb);
      CatItem ci;
      if (idx >= 0 && cat_copiar_item(idx, &ci) &&
          !strcmp(ci.imdb, snap.fil[f].it[i].imdb))
        farolsinal_mostrado(&ci);
      else {
        memset(&ci, 0, sizeof ci);
        snprintf(ci.imdb, sizeof ci.imdb, "%s", snap.fil[f].it[i].imdb);
        snprintf(ci.tipo, sizeof ci.tipo, "%s", snap.fil[f].it[i].tipo);
        snprintf(ci.titulo, sizeof ci.titulo, "%s", snap.fil[f].it[i].titulo);
        farolsinal_mostrado(&ci);
      }
    }
    pthread_mutex_lock(&travaCena);
    for (int g2 = 0; g2 < adotada.nFil; g2++)
      if (!strcmp(adotada.fil[g2].chave, snap.fil[f].chave))
        adotada.fil[g2].marcada = 1;
    pthread_mutex_unlock(&travaCena);
  }
}

void farol_home_fileiras(CatItem *lote, int *n, int cap,
                         CatFileira *fils, int *nFils, int capFils) {
  pthread_mutex_lock(&travaCompor);
  home_fileiras_(lote, n, cap, fils, nFils, capFils);
  emitirUsrFileiras_(lote, n, cap, fils, nFils, capFils);
  pthread_mutex_unlock(&travaCompor);
}

const char *farol_motivo(const char *chaveFil, int coluna,
                         const char *imdb) {
  int f;
  const char *r = NULL;
  if (!chaveFil || coluna < 0 || !imdb || !imdb[0]) return NULL;
  pthread_mutex_lock(&travaCena);
  for (f = 0; f < adotada.nFil && f < 2; f++) {
    if (strcmp(adotada.fil[f].chave, chaveFil)) continue;
    // O imdb que a Home entregou na posicao e o imdb da cena adotada? A
    // fileira na tela pode ser de uma cena anterior; conferir antes de
    // atribuir o motivo ao cartaz (revisao FAROL45 r1).
    if (coluna < adotada.fil[f].nItens &&
        !strcmp(adotada.fil[f].it[coluna].imdb, imdb) &&
        adotada.fil[f].it[coluna].motivo[0]) {
      snprintf(motOut, sizeof motOut, "%s", adotada.fil[f].it[coluna].motivo);
      r = motOut;
    }
    break;
  }
  pthread_mutex_unlock(&travaCena);
  return r;
}

int farol_motivos(const char *chaveFil, FarolMotivoConta *out, int max) {
  FarolMotivoConta v[FAROL_ITENS_MAX]; int n = 0, f, i, j;
  if (!chaveFil || !out || max < 1) return 0;
  pthread_mutex_lock(&travaCena);
  for (f = 0; f < adotada.nFil && f < 2; f++) {
    if (strcmp(adotada.fil[f].chave, chaveFil)) continue;
    for (i = 0; i < adotada.fil[f].nItens; i++) {
      const FarolHomeItem *it = &adotada.fil[f].it[i];
      const char *rot = it->motTipo < MOTIVOS_N && MOTIVOS[it->motTipo].rotulo ? i18n(MOTIVOS[it->motTipo].rotulo) : it->motivo;
      if (!rot[0]) continue;
      for (j = 0; j < n && strcmp(v[j].rotulo, rot); j++) {}
      if (j == n) { memset(&v[n], 0, sizeof v[n]); snprintf(v[n].rotulo, sizeof v[n].rotulo, "%s", rot); v[n].icone = MOTIVOS[it->motTipo < MOTIVOS_N ? it->motTipo : 0].icone; n++; }
      v[j].n++;
    }
  }
  pthread_mutex_unlock(&travaCena);
  // Os maiores primeiro; empate fica na ordem da fileira.
  for (i = 1; i < n; i++) for (j = i; j > 0 && v[j].n > v[j - 1].n; j--) { const FarolMotivoConta t = v[j]; v[j] = v[j - 1]; v[j - 1] = t; }
  if (n > max) n = max;
  for (i = 0; i < n; i++) {
    const size_t L = strlen(v[i].rotulo);
    if (L && v[i].rotulo[L - 1] == '.') v[i].rotulo[L - 1] = 0;   // a frase do motivo vira rotulo
    out[i] = v[i];
  }
  return n;
}

// A geracao da cena adotada: cache de motivo por quadro na Home.
unsigned farol_cena_geracao(void) {
  return __atomic_load_n(&geracaoCena, __ATOMIC_ACQUIRE);
}

void farol_registrar_vista(const char *chaveFil) {
  int f, marcar = 0, temFc = 0;
  if (!chaveFil || !farol_ativo()) return;
  pthread_mutex_lock(&travaCena);
  for (f = 0; f < adotada.nFil && f < 2; f++) {
    if (!strcmp(adotada.fil[f].chave, chaveFil)) {
      if (!adotada.fil[f].vistaMarcada) {
        int i;
        adotada.fil[f].vistaMarcada = 1;
        for (i = 0; i < adotada.fil[f].nItens; i++)
          if (adotada.fil[f].it[i].foraCurva) { temFc = 1; break; }
        marcar = 1;
      }
      break;
    }
  }
  pthread_mutex_unlock(&travaCena);
  if (marcar) farolsinal_uso_vista(temFc, !strcmp(chaveFil, "farol_gosto1"));
}

void farol_registrar_aberta(const char *chaveFil, int coluna, const CatItem *ci) {
  int f, fc = 0;
  if (!chaveFil || coluna < 0 || !ci || !ci->imdb[0]) return;
  pthread_mutex_lock(&travaCena);
  for (f = 0; f < adotada.nFil && f < 2; f++) {
    if (!strcmp(adotada.fil[f].chave, chaveFil)) {
      if (coluna < adotada.fil[f].nItens &&
          !strcmp(adotada.fil[f].it[coluna].imdb, ci->imdb))
        fc = adotada.fil[f].it[coluna].foraCurva ? 1 : 0;
      break;
    }
  }
  pthread_mutex_unlock(&travaCena);
  farolsinal_uso_aberta(ci, fc);
}

const char *farol_fileira_titulo(const char *chaveFil) {
  int f;
  const char *r = NULL;
  if (!chaveFil) return NULL;
  pthread_mutex_lock(&travaCena);
  for (f = 0; f < adotada.nFil && f < 2; f++)
    if (!strcmp(adotada.fil[f].chave, chaveFil)) {
      snprintf(titOut, sizeof titOut, "%s", adotada.fil[f].titulo);
      r = titOut;
      break;
    }
  pthread_mutex_unlock(&travaCena);
  return r;
}

// ---------------------------------------------------------------- remocao --
static int farolTravado(void) {
  return perfil_ajustes_travados && perfil_ajustes_travados(perfis_ativo());
}

typedef struct {
  int valida;
  long long feita, valeS;
  int perfil, perfilSaiu;
  unsigned revCat;
  uint32_t hModelo;
  int nFil;
  FarolHomeFil fil[2];
} FarolUndoCena;

typedef struct {
  char imdb[64];
  int temCena;
  FarolUndoCena cena;
  int nFils;
  int filPos[2];
  CatFileira fils[2];
  CatItem *itens;
  int nItens;
} FarolUndoRecusa;

static FarolUndoRecusa undoRec;
static pthread_mutex_t travaUndo = PTHREAD_MUTEX_INITIALIZER;

static void limparUndoRecusaLocked(void) {
  free(undoRec.itens);
  memset(&undoRec, 0, sizeof undoRec);
}

static void limparUndoRecusa(void) {
  int tinha;
  pthread_mutex_lock(&travaUndo);
  tinha = undoRec.imdb[0] != 0;
  limparUndoRecusaLocked();
  pthread_mutex_unlock(&travaUndo);
  if (tinha && ilhaacao_abrir_sessao) ilhaacao_abrir_sessao();
}

static int mesmaObraImdb(const char *a, const char *b) {
  const char *pa, *pb;
  size_t la, lb;
  if (!a || !a[0] || !b || !b[0]) return 0;
  pa = strchr(a, ':');
  pb = strchr(b, ':');
  la = pa ? (size_t)(pa - a) : strlen(a);
  lb = pb ? (size_t)(pb - b) : strlen(b);
  return la == lb && !strncmp(a, b, la);
}

void farol_esquecer(void) {
  pthread_mutex_lock(&travaTroca); nTrocados = 0; pthread_mutex_unlock(&travaTroca);
  limparUndoRecusa();
  invalidar();
  farol_fileiras_usuario_esquecer();
  farol_sessao_reiniciar();
  farolcompor_trocar_perfil();
  farolconsent_esquecer();
  if (senseregras_esquecer) senseregras_esquecer();
  if (sensebyok_esquecer_tudo) sensebyok_esquecer_tudo();
}

// 1 quando a fileira do Farol pode estar publicada: "Recomendar nesta TV"
// ligado e modo seguro fora. A descoberta confere de novo no ponto de
// publicacao e na remontagem sem rede — um opt-out no meio da montagem nao
// republica as fileiras farol_ (revisao FAROL45 r1).
int farol_ativo(void) {
  return farolsinal_recomendar() && !seguro_perfil_ativo();
}

// O CONTRATO: cat_remover primeiro, identidade/estado depois — e a trava da
// cena so e tomada DEPOIS de soltar a do catalogo (ordem de travas unica).
void farol_remover_fileiras(const char *dirArte) {
  cat_remover_fileiras_prefixo(dirArte, CAT_PREFIXO_FAROL);
  invalidar();
}

// "Zerar/apagar o gosto". A REMOCAO das fileiras acontece com a identidade
// atual, antes de qualquer reset de modelo — a regravacao do cache cai no
// perfil novo se a ordem inverter (contrato, item 5). Depois a cena sai de
// cena (a remocao ja invalidou) e o modelo zera pela API do farolsinal:
// sem isso a fileira voltava na proxima volta com o gosto antigo (revisao
// FAROL45 r1).
unsigned farol_selo(void) {
  return __atomic_load_n(&seloGosto, __ATOMIC_ACQUIRE);
}

void farol_gosto_zerar(const char *dirArte) {
  if (farolTravado()) return;
  limparUndoRecusa();
  farol_remover_fileiras(dirArte);
  // O bump vem depois da remocao (que ja invalidou a cena): uma emissao
  // inteira dentro do reset carimba o selo velho e e podada na publicacao;
  // a que comeca depois dele ja ve a cena invalidada e recompoe do modelo
  // zerado (FAROL45C).
  __atomic_add_fetch(&seloGosto, 1, __ATOMIC_ACQ_REL);
  farolsinal_zerar_gosto();
  usofil_zerar();
  farolcompor_zerar_gosto();
}

static void gostoAtualizadoComum_(void) {
  limparUndoRecusa();
  pthread_mutex_lock(&travaCena);
  memset(&adotada, 0, sizeof adotada);
  perfilSaiu = -1;
  __atomic_add_fetch(&geracaoCena, 1, __ATOMIC_RELEASE);
  pthread_mutex_unlock(&travaCena);
  __atomic_add_fetch(&seloGosto, 1, __ATOMIC_ACQ_REL);
  farolcompor_trocar_perfil();
}

void farol_gosto_atualizado(void) {
  gostoAtualizadoComum_();
  if (desc_recompor_farol) desc_recompor_farol();
}

void farol_gosto_atualizado_fundo(void) {
  gostoAtualizadoComum_();
  if (desc_recompor_farol_agendar) desc_recompor_farol_agendar();
}

// "Recomendar nesta TV": ao DESLIGAR, as fileiras saem primeiro e a
// preferencia e registrada depois; ligar nao toca no catalogo.
void farol_recomendar_definir(int ligado, const char *dirArte) {
  if (farolTravado()) return;
  if (!ligado) {
    limparUndoRecusa();
    farol_remover_fileiras(dirArte);
    farolcompor_trocar_perfil();
  }
  farolsinal_definir_recomendar(ligado);
}

int farol_recusar_titulo(const char *imdb) {
  int f, r, tirouCena = 0, tirouCat = 0;
  int totCatItens = 0;
  CatItem *snapItens = NULL;
  CatFileira snapFils[2];
  int nSnapFils = 0, posSnap = 0;
  FarolUndoRecusa novo;
  if (!imdb || !imdb[0] || farolTravado()) return 0;

  memset(&novo, 0, sizeof novo);
  snprintf(novo.imdb, sizeof novo.imdb, "%s", imdb);

  pthread_mutex_lock(&travaCompor);

  pthread_mutex_lock(&travaCena);
  if (adotada.valida) {
    novo.temCena = 1;
    novo.cena.valida = adotada.valida;
    novo.cena.feita = adotada.feita;
    novo.cena.valeS = adotada.valeS;
    novo.cena.perfil = adotada.perfil;
    novo.cena.perfilSaiu = perfilSaiu;
    novo.cena.revCat = adotada.revCat;
    novo.cena.hModelo = adotada.hModelo;
    novo.cena.nFil = adotada.nFil;
    memcpy(novo.cena.fil, adotada.fil, sizeof adotada.fil);

    for (f = adotada.nFil - 1; f >= 0; f--) {
      FarolHomeFil *hf = &adotada.fil[f];
      int i;
      for (i = hf->nItens - 1; i >= 0; i--) {
        if (!mesmaObraImdb(hf->it[i].imdb, imdb)) continue;
        if (i + 1 < hf->nItens)
          memmove(&hf->it[i], &hf->it[i + 1],
                  sizeof hf->it[0] * (size_t)(hf->nItens - i - 1));
        hf->nItens--;
        tirouCena = 1;
      }
      if (hf->nItens < 6) {
        if (f + 1 < adotada.nFil)
          memmove(&adotada.fil[f], &adotada.fil[f + 1],
                  sizeof adotada.fil[0] * (size_t)(adotada.nFil - f - 1));
        adotada.nFil--;
      }
    }
    if (adotada.nFil == 0) adotada.valida = 0;
    if (tirouCena) __atomic_add_fetch(&geracaoCena, 1, __ATOMIC_RELEASE);
  }
  pthread_mutex_unlock(&travaCena);

  if (cat_n_fileiras && cat_fileira && cat_tirar_item_da_fileira) {
    int snapFilPos[2] = { -1, -1 };
    for (r = 0; r < cat_n_fileiras(); r++) {
      const CatFileira *cf = cat_fileira(r);
      if (!cf || strncmp(cf->chave, CAT_PREFIXO_FAROL, sizeof CAT_PREFIXO_FAROL - 1))
        continue;
      if (nSnapFils < 2) {
        snapFilPos[nSnapFils] = r;
        snapFils[nSnapFils++] = *cf;
        totCatItens += cf->n;
      }
    }
    if (nSnapFils > 0 && totCatItens > 0) {
      snapItens = malloc(sizeof(CatItem) * (size_t)totCatItens);
      if (snapItens) {
        for (f = 0; f < nSnapFils; f++) {
          int k, copiados = 0;
          for (k = 0; k < snapFils[f].n; k++) {
            if (cat_copiar_item(snapFils[f].ini + k, &snapItens[posSnap + copiados]))
              copiados++;
          }
          snapFils[f].ini = posSnap;
          snapFils[f].n = copiados;
          posSnap += copiados;
        }
        novo.nFils = nSnapFils;
        memcpy(novo.filPos, snapFilPos, sizeof snapFilPos);
        memcpy(novo.fils, snapFils, sizeof snapFils);
        novo.itens = snapItens;
        novo.nItens = posSnap;
      }
    }

    for (r = cat_n_fileiras() - 1; r >= 0; r--) {
      const CatFileira *cf = cat_fileira(r);
      int k;
      if (!cf || strncmp(cf->chave, CAT_PREFIXO_FAROL, sizeof CAT_PREFIXO_FAROL - 1))
        continue;
      for (k = cf->ini + cf->n - 1; k >= cf->ini; k--) {
        CatItem ci;
        if (cat_copiar_item(k, &ci) && mesmaObraImdb(ci.imdb, imdb)) {
          if (cat_tirar_item_da_fileira(k)) tirouCat = 1;
        }
      }
    }
  }
  if (!tirouCena && !tirouCat) {
    free(novo.itens);
    limparUndoRecusa();
  } else {
    pthread_mutex_lock(&travaUndo);
    limparUndoRecusaLocked();
    undoRec = novo;
    pthread_mutex_unlock(&travaUndo);
  }
  pthread_mutex_unlock(&travaCompor);
  return tirouCena || tirouCat;
}

int farol_restaurar_titulo(const char *imdb) {
  int restaurou = 0;
  FarolUndoRecusa local;
  if (!imdb || !imdb[0] || farolTravado()) return 0;

  pthread_mutex_lock(&travaCompor);
  pthread_mutex_lock(&travaUndo);
  if (!mesmaObraImdb(undoRec.imdb, imdb)) {
    pthread_mutex_unlock(&travaUndo);
    pthread_mutex_unlock(&travaCompor);
    return 0;
  }
  local = undoRec;
  memset(&undoRec, 0, sizeof undoRec);
  pthread_mutex_unlock(&travaUndo);

  if (local.temCena) {
    pthread_mutex_lock(&travaCena);
    adotada.valida = local.cena.valida;
    adotada.feita = local.cena.feita;
    adotada.valeS = local.cena.valeS;
    adotada.perfil = local.cena.perfil;
    adotada.revCat = local.cena.revCat;
    adotada.hModelo = local.cena.hModelo;
    adotada.nFil = local.cena.nFil;
    memcpy(adotada.fil, local.cena.fil, sizeof adotada.fil);
    perfilSaiu = local.cena.perfilSaiu;
    __atomic_add_fetch(&geracaoCena, 1, __ATOMIC_RELEASE);
    pthread_mutex_unlock(&travaCena);
    restaurou = 1;
  }

  if (local.nFils > 0 && local.itens && local.nItens > 0 &&
      cat_n_fileiras && cat_fileira && cat_definir_tudo) {
    int ncAt = cat_n();
    int nfAt = cat_n_fileiras(), capFils = nfAt + local.nFils;
    int capItens = ncAt + local.nItens;
    CatItem *lote = capItens > 0 ? malloc(sizeof(CatItem) * (size_t)capItens) : NULL;
    CatFileira *nfils = capFils > 0 ? malloc(sizeof(CatFileira) * (size_t)capFils) : NULL;
    unsigned char *usado = calloc((size_t)(ncAt > 0 ? ncAt : 1), 1);
    if (lote && nfils && usado) {
      int r, f, outI = 0, outF = 0;
      unsigned selo = farol_selo();
      for (r = 0; r < nfAt; r++) {
        const CatFileira *cf = cat_fileira(r);
        CatFileira dst;
        int k;
        if (!cf) continue;
        if (!strncmp(cf->chave, CAT_PREFIXO_FAROL, sizeof CAT_PREFIXO_FAROL - 1)) {
          for (k = 0; k < cf->n; k++) {
            int srcIdx = cf->ini + k;
            if (srcIdx >= 0 && srcIdx < ncAt) usado[srcIdx] = 1;
          }
          continue;
        }
        dst = *cf;
        dst.ini = outI;
        dst.n = 0;
        for (k = 0; k < cf->n && outI < capItens; k++) {
          int srcIdx = cf->ini + k;
          if (cat_copiar_item(srcIdx, &lote[outI])) {
            outI++;
            dst.n++;
            if (srcIdx >= 0 && srcIdx < ncAt) usado[srcIdx] = 1;
          }
        }
        if (dst.n > 0 && outF < capFils) nfils[outF++] = dst;
      }
      for (f = 0; f < local.nFils && outF < capFils; f++) {
        CatFileira dst = local.fils[f];
        int baseIni = local.fils[f].ini, k, para = outF;
        dst.ini = outI;
        dst.n = 0;
        dst.farolSelo = selo;
        for (k = 0; k < local.fils[f].n && outI < capItens; k++) {
          lote[outI++] = local.itens[baseIni + k];
          dst.n++;
        }
        if (dst.n <= 0) continue;
        if (local.filPos[f] >= 0) {
          para = local.filPos[f] > outF ? outF : local.filPos[f];
        } else if (!strcmp(dst.chave, "farol_gosto1")) {
          para = 0;
          for (r = 0; r < outF; r++)
            if (!strcmp(nfils[r].chave, "continue_watching")) { para = r + 1; break; }
        } else if (!strcmp(dst.chave, "farol_gosto2")) {
          para = outF < 5 ? outF : 5;
        }
        if (para < outF)
          memmove(&nfils[para + 1], &nfils[para],
                  sizeof nfils[0] * (size_t)(outF - para));
        nfils[para] = dst;
        outF++;
      }
      for (r = 0; r < ncAt && outI < capItens; r++) {
        if (!usado[r] && cat_copiar_item(r, &lote[outI])) outI++;
      }
      if (outI > 0 && outF > 0) {
        cat_definir_tudo(lote, outI, nfils, outF);
        restaurou = 1;
      }
    }
    free(usado);
    free(lote);
    free(nfils);
  }

  free(local.itens);
  pthread_mutex_unlock(&travaCompor);
  return restaurou;
}

static int nomePessoaDeCatalogo(int32_t id, char *dst, size_t cap) {
  int i, j, nc;
  const char *p = pessoaNome(id);
  if (p && p[0]) { snprintf(dst, cap, "%s", p); return 1; }
  if (farolsinal_pessoa_nome && farolsinal_pessoa_nome(id, dst, cap) && dst[0]) return 1;
  nc = cat_n();
  for (i = 0; i < nc; i++) {
    CatItem ci;
    if (!cat_copiar_item(i, &ci)) continue;
    if (ci.direcao[0] && mapa_hash_nome(ci.direcao) == id) {
      snprintf(dst, cap, "%.*s", (int)(cap > 1 ? cap - 1 : 0), ci.direcao);
      return 1;
    }
    for (j = 0; j < CAT_ELENCO_MAX && ci.elenco[j].nome[0]; j++) {
      if ((ci.elenco[j].tmdb > 0 && (int32_t)ci.elenco[j].tmdb == id) ||
          mapa_hash_nome(ci.elenco[j].nome) == id) {
        snprintf(dst, cap, "%.*s", (int)(cap > 1 ? cap - 1 : 0), ci.elenco[j].nome);
        return 1;
      }
    }
  }
  return 0;
}

typedef struct { int32_t peso; uint16_t n; char nome[64]; } FarolTopCand;

const char *farol_genero_nome(long id) { return generoNome(id); }

int farol_gosto_top(int dim, char (*nomes)[64], int max) {
  FarolGosto g;
  const FarolAfin *v = NULL;
  int cap = 0, i, j, nCand = 0;
  uint16_t dia;
  FarolTopCand candTop[FG_TEMA_N];
  if (!nomes || max <= 0) return 0;
  if (!farolsinal_modelo(&g) || !farolgosto_peso) return 0;
  dia = farolsinal_dia_atual ? farolsinal_dia_atual() : 0;
  if (dim == FG_DIM_GENERO)      { v = g.genero; cap = FG_GENERO_N; }
  else if (dim == FG_DIM_PESSOA) { v = g.pessoa; cap = FG_PESSOA_N; }
  else if (dim == FG_DIM_TEMA)   { v = g.tema;   cap = FG_TEMA_N; }
  else return 0;

  for (i = 0; i < cap; i++) {
    int32_t w;
    char nome[64] = "";
    int dup = -1;
    if (!v[i].id) continue;
    w = farolgosto_peso(&g, dim, v[i].id, dia);
    if (w <= 0) continue;
    if (dim == FG_DIM_GENERO) {
      const char *gn = generoNome(v[i].id);
      if (!gn || !gn[0]) continue;
      snprintf(nome, sizeof nome, "%s", gn);
    } else if (dim == FG_DIM_PESSOA) {
      if (!nomePessoaDeCatalogo(v[i].id, nome, sizeof nome) || !nome[0]) continue;
    } else {
      if (!farolsinal_tema_nome || !farolsinal_tema_nome(v[i].id, nome, sizeof nome) || !nome[0])
        continue;
      if (mapa_tema_nome) {
        const char *pt = mapa_tema_nome(nome);
        if (pt && pt[0]) snprintf(nome, sizeof nome, "%s", i18n(pt));
      }
    }
    for (j = 0; j < nCand; j++)
      if (!strcmp(candTop[j].nome, nome)) { dup = j; break; }
    if (dup >= 0) {
      if (w > candTop[dup].peso) {
        candTop[dup].peso = w;
        candTop[dup].n = v[i].n;
      }
      continue;
    }
    if (nCand < (int)(sizeof candTop / sizeof candTop[0])) {
      candTop[nCand].peso = w;
      candTop[nCand].n = v[i].n;
      snprintf(candTop[nCand].nome, sizeof candTop[nCand].nome, "%s", nome);
      nCand++;
    }
  }
  for (i = 0; i < nCand - 1; i++) {
    for (j = i + 1; j < nCand; j++) {
      if (candTop[j].peso > candTop[i].peso ||
          (candTop[j].peso == candTop[i].peso && candTop[j].n > candTop[i].n)) {
        FarolTopCand tmp = candTop[i];
        candTop[i] = candTop[j];
        candTop[j] = tmp;
      }
    }
  }
  if (nCand > max) nCand = max;
  for (i = 0; i < nCand; i++)
    snprintf(nomes[i], 64, "%s", candTop[i].nome);
  return nCand;
}

// --------------------------------------------------- diagnostico / fachada --
static pthread_mutex_t travaDiag = PTHREAD_MUTEX_INITIALIZER;
static int temVeredito;
static FarolVeredito vereditoSessao, vereditoSaida;
static FarolFatos fatosSessao;
static uint64_t sessaoDesdeSeq;
#ifdef RESOLVER_TESTE
static int usaFatosFixos;
static FarolFatos fatosFixos;
#endif

static FarolPlat platAtual(void) {
#if defined(NV_ANDROID)
  return FP_ANDROID;
#elif defined(NV_TPK)
  return FP_TIZEN_TPK;
#elif defined(__EMSCRIPTEN__)
  return FP_TIZEN_WGT;
#elif defined(NV_DESKTOP_MPV)
  return FP_OUTRA;
#else
  return FP_WEBOS;
#endif
}

static int osMaiorAtual(FarolPlat plat) {
  int m = 0;
  if (plat == FP_TIZEN_TPK) {
#ifdef NV_TPK
    m = video_tpk_tizen_maior();
#endif
    return m > 0 ? m : -1;
  }
  if (plat == FP_WEBOS) {
    m = nv_webos_major();
    return m > 0 ? m : -1;
  }
  return -1;
}

static int evNaJanela(uint32_t agoraMs, uint32_t tMs, uint32_t janelaMs) {
  int32_t d = (int32_t)(agoraMs - tMs);
  return d >= 0 && (uint32_t)d <= janelaMs;
}

static const char *acaoTokenSeguro(int acao) {
  const char *tok = farolregra_acao_token(acao);
  if (tok && tok[0]) return tok;
  if (acao == FAROL_A_ENVIAR_REGISTRO) return "enviar_registro";
  return "x";
}

void farol_fatos_ler(FarolFatos *out) {
  FarolEvento ev[FAROL_ANEL_N];
  ResolverFalha falha;
  FarolSonda sonda;
  char motBuf[RES_FRASE_MAX], recBuf[64];
  const char *vNova, *hdr;
  int i, n, nAud, at, temFalha, fonteAtualDeb = -1;
  uint64_t seqErro;
  int iPronto = -1, iErro = -1, iBusca = -1, iBuscaAnt = -1;
  int falhas = 0, temAbrir = 0, erroNativoPend = 0, reconPend = 0;
  int paradas = 0, recAudioAnel = 0, lentos = 0, prontoAposErro = 0;
  uint64_t seqFim = 0, seqIni = 0, desdeSeq = 0, diagTentativa = 0;
  uint32_t agoraMs;
  long agora;
  const uint32_t ttlMs = (uint32_t)RES_REJEITA_S * 1000u;

  if (!out) return;

#ifdef RESOLVER_TESTE
  {
    int fixo = 0;
    pthread_mutex_lock(&travaDiag);
    if (usaFatosFixos) {
      *out = fatosFixos;
      fixo = 1;
    }
    desdeSeq = sessaoDesdeSeq;
    pthread_mutex_unlock(&travaDiag);
    if (fixo) return;
  }
#else
  pthread_mutex_lock(&travaDiag);
  desdeSeq = sessaoDesdeSeq;
  pthread_mutex_unlock(&travaDiag);
#endif

  farolregra_fatos_iniciar(out);
  agoraMs = farolanel_agora_ms();
  agora = (long)time(NULL);

  out->plat = platAtual();
  out->osMaior = osMaiorAtual(out->plat);
  out->offline = rede_saude_offline() ? 1 : 0;
  out->addonsQtd = addons_n();
  if (out->addonsQtd < 0) out->addonsQtd = 0;
  motBuf[0] = 0;
  if (out->addonsQtd > 0 && !addons_ocupado() &&
      addons_motivo_vazio(motBuf, sizeof motBuf) && motBuf[0])
    out->addonsMotivo = 1;
  out->debridSemPlano = debrid_sem_plano() ? 1 : 0;
  recBuf[0] = 0;
  out->debridRecusa = debrid_recusa(recBuf, sizeof recBuf) ? 1 : 0;
  out->tvNegou = video_registro_negado() ? 1 : 0;

  temFalha = resolverregra_falha_recente(&falha, agora);
  out->haFalha = (temFalha && agora >= falha.agora &&
                  agora - falha.agora <= RES_REJEITA_S) ? 1 : 0;
  out->erroIdadeS = -1;
  out->fonteDebrid = -1;
  // Erro de reproducao e falha do Resolver anteriores a fronteira da sessao
  // (seq do anel em que o erro foi gravado <= sessaoDesdeSeq) sao da tentativa
  // anterior: o reset nao pode reaproveita-los. seqErro 0 = sem erro gravado,
  // e a falha recente solitaria continua contando como no pai.
  seqErro = player_ultimo_erro_seq();
  if (seqErro && seqErro <= desdeSeq) {
    out->haFalha = 0;
  } else if (out->haFalha &&
             player_ultimo_erro_farol(&out->erro, &out->fonteDebrid)) {
    out->erroIdadeS = (int)(agora - falha.agora);
    diagTentativa = player_ultimo_erro_tentativa();
  }

  n = farolanel_ler_seq(ev, FAROL_ANEL_N, 0, &seqFim);
  seqIni = seqFim - (uint64_t)n;
  for (i = 0; i < n; i++) {
    uint64_t seq = seqIni + (uint64_t)i;
    if (seq < desdeSeq) continue;
    if (ev[i].ev == FE_PARADO && evNaJanela(agoraMs, ev[i].t_ms, 5u * 60u * 1000u))
      paradas++;
    if (!evNaJanela(agoraMs, ev[i].t_ms, ttlMs)) continue;
    if (ev[i].ev == FE_PRONTO) iPronto = i;
    else if (ev[i].ev == FE_ERRO_FONTE || ev[i].ev == FE_RECUSA_SINC) iErro = i;
    else if (ev[i].ev == FE_ADDON_BUSCA) { iBuscaAnt = iBusca; iBusca = i; }
    else if (ev[i].ev == FE_AUDIO_RECUSADO) recAudioAnel++;
  }

  for (i = (iPronto >= 0 ? iPronto + 1 : 0); i < n; i++) {
    uint64_t seq = seqIni + (uint64_t)i;
    uint16_t tipo = ev[i].ev;
    if (seq < desdeSeq || !evNaJanela(agoraMs, ev[i].t_ms, ttlMs)) continue;
    if (tipo == FE_ABRIR) {
      if (erroNativoPend && !reconPend) falhas++;
      temAbrir = 1;
      erroNativoPend = 0;
      reconPend = 0;
    } else if (tipo == FE_ERRO_FONTE) {
      falhas++;
      erroNativoPend = 0;
      reconPend = 0;
    } else if (tipo == FE_RECUSA_SINC) {
      int seguidoErroFonte = 0;
      for (int j = i + 1; j < n; j++) {
        uint64_t jSeq = seqIni + (uint64_t)j;
        if (jSeq < desdeSeq || !evNaJanela(agoraMs, ev[j].t_ms, ttlMs)) continue;
        if (ev[j].ev == FE_ABRIR || ev[j].ev == FE_PRONTO) break;
        if (ev[j].ev == FE_ERRO_FONTE) { seguidoErroFonte = 1; break; }
      }
      if (!seguidoErroFonte) {
        falhas++;
        erroNativoPend = 0;
        reconPend = 0;
      }
    } else if (tipo == FE_ERRO_NATIVO || tipo == FE_PIPELINE_MORREU) {
      if (temAbrir) erroNativoPend = 1;
    } else if (tipo == FE_RECONEXAO) {
      if (erroNativoPend) reconPend = 1;
    }
  }
  if (erroNativoPend && !reconPend) falhas++;

  out->falhasSeguidas = falhas;
  out->paradas5min = paradas;
  out->audioRecusado = recAudioAnel + (video_audio_nao_suportado() ? 1 : 0);

  out->faixaDts = -1;
  out->outraFaixa = -1;
  nAud = video_n_audio();
  at = video_audio_atual();
  if (nAud > 0) {
    // #16: a mesma decisao pura que o executor TROCAR_FAIXA usa (farolacao_audio.h).
    signed char ehDts[FAROLACAO_FAIXAS_MAX];
    const VideoFaixa *cur = (at >= 0 && at < nAud) ? video_audio(at) : NULL;
    int nCons = nAud < FAROLACAO_FAIXAS_MAX ? nAud : FAROLACAO_FAIXAS_MAX;
    if (cur) out->faixaDts = video_faixa_dts(cur) > 0 ? 1 : 0;
    else if (video_dts_estado() != FAROL_VIDEO_DTS_NENHUM) out->faixaDts = 1;
    for (i = 0; i < nCons; i++) {
      const VideoFaixa *fi = video_audio(i);
      ehDts[i] = (fi && video_faixa_dts(fi) > 0) ? 1 : 0;
    }
    // Canal ao vivo: faixas_audio_trocar_compativel nao troca — o fato fica
    // coerente com o executor (o veredito TROCAR_FAIXA nunca aparece).
    if (player_id_canal()[0]) out->outraFaixa = 0;
    else out->outraFaixa = farolacao_audio_faixa_compativel(nCons, at,
        out->faixaDts, ehDts) >= 0 ? 1 : 0;
  } else if (video_dts_estado() != FAROL_VIDEO_DTS_NENHUM) {
    out->faixaDts = 1;
  }

  // #16: so LG webOS e .tpk Tizen 6+ convertem; WASM, .tpk 4.0-5.5 e Android
  // nunca (farolacao_audio_conversao_possivel: -1 sem conversao, 0 nao serve agora).
  {
    int motor = 0;
    if (out->plat == FP_WEBOS) motor = dts_playback_enabled();
    else if (out->plat == FP_TIZEN_TPK) motor = dts_tpk_disponivel();
    out->conversaoPossivel = farolacao_audio_conversao_possivel(
        out->plat, out->osMaior, motor,
        video_dts_estado() == FAROL_VIDEO_DTS_FALHOU, out->audioRecusado > 0);
  }

  // A fonte atual entra em variavel separada: a origem do erro do player
  // (out->fonteDebrid, 0/1) tem precedencia, e a fonte atual so completa
  // quando o erro nao marca debrid — a mesma precedencia do Resolver do pai
  // (resolver.c: stream_item(stream_atual()) so quando fonteDebrid < 0).
  stream_farol_fatos(&out->fonteDv, &out->fonteHdr, &out->fonteGBx10,
                     &out->fonteMbps, &fonteAtualDeb, &out->temOutraFonte,
                     &out->temFonteMenor, &out->temFonteSemDv,
                     &out->temFonteSemDts, &out->tvHdr, &out->tvDv,
                     &out->vazaoMbps);
  if (out->fonteDebrid < 0) out->fonteDebrid = fonteAtualDeb;
  if (out->fonteDv < 0 && video_tem_dolby_vision() > 0) out->fonteDv = 1;
  if (out->fonteHdr < 0) {
    hdr = video_hdr();
    if (hdr && hdr[0] && strcmp(hdr, "none") && strcmp(hdr, "desconhecido") &&
        strcmp(hdr, "unknown"))
      out->fonteHdr = 1;
  }

  out->memLivreMB = (int)memlog_livre_mb();
  out->sondaRange = -1;
  if (farolsonda_estado(&sonda) && !sonda.cancelada && sonda.http > 0)
    out->sondaRange = sonda.http;
  vNova = atualizacao_nova();
  out->versaoNova = (vNova && vNova[0]) ? 1 : 0;

  out->addonsLentos = -1;
  out->addonsMudos = -1;
  if (iBusca >= 0) {
    out->addonsMudos = ev[iBusca].b >= 0 ? ev[iBusca].b : 0;
    for (i = (iBuscaAnt >= 0 ? iBuscaAnt + 1 : 0); i < iBusca; i++) {
      uint64_t seq = seqIni + (uint64_t)i;
      if (seq < desdeSeq || !evNaJanela(agoraMs, ev[i].t_ms, ttlMs)) continue;
      if (ev[i].ev == FE_ADDON_LENTO && !ev[i].b) lentos++;
    }
    out->addonsLentos = lentos;
  }

  prontoAposErro = (iPronto >= 0 && (iErro < 0 || iPronto > iErro));
#ifdef NV_ANDROID
  out->externoDisponivel = (!prontoAposErro && diagTentativa &&
                            player_externo_disponivel_tentativa(diagTentativa)) ? 1 : 0;
#else
  (void)prontoAposErro;
  (void)diagTentativa;
  out->externoDisponivel = 0;
#endif
}

int farol_julgar(int sintoma) {
  FarolFatos fatos;
  FarolVeredito v;
  int cod;
  farol_fatos_ler(&fatos);
  fatos.sintoma = sintoma;
  farolregra_julgar(sintoma, &fatos, &v);
  cod = v.regra ? (int)v.regra->codigo : FAROL_C_NADA_ACHADO;
  pthread_mutex_lock(&travaDiag);
  fatosSessao = fatos;
  vereditoSessao = v;
  temVeredito = 1;
  pthread_mutex_unlock(&travaDiag);
  farol_ev(FM_FAROL, FE_FAROL_VEREDITO, 0, cod, sintoma,
           farolregra_codigo_nome(cod));
  return cod;
}

const FarolVeredito *farol_veredito(void) {
  const FarolVeredito *r = NULL;
  pthread_mutex_lock(&travaDiag);
  if (temVeredito) {
    vereditoSaida = vereditoSessao;
    r = &vereditoSaida;
  }
  pthread_mutex_unlock(&travaDiag);
  return r;
}

int farol_veredito_copiar(FarolVeredito *veredito, FarolFatos *fatos) {
  int ok;
  pthread_mutex_lock(&travaDiag);
  ok = temVeredito;
  if (ok) {
    if (veredito) *veredito = vereditoSessao;
    if (fatos) *fatos = fatosSessao;
  }
  pthread_mutex_unlock(&travaDiag);
  return ok;
}

void farol_registrar_acao(int acao) {
  farol_ev(FM_FAROL, FE_FAROL_ACAO, 0, acao, 0, acaoTokenSeguro(acao));
}

void farol_registrar_resultado(int acao, int ok) {
  farol_ev(FM_FAROL, FE_FAROL_RESULTADO, ok ? 0 : 1, acao, ok ? 1 : 0,
           acaoTokenSeguro(acao));
}

void farol_registrar_envio(int http) {
  int ok = http >= 200 && http < 300;
  farol_ev(FM_FAROL, FE_FAROL_ENVIO, ok ? 0 : 2, http, 0, ok ? "ok" : "erro");
}

void farol_registrar_consertou(int acao) {
  farol_ev(FM_FAROL, FE_FAROL_CONSERTOU, 0, acao, 1, acaoTokenSeguro(acao));
}

int farol_eventos(FarolEvento *dst, int max) {
  if (!dst || max <= 0) return 0;
  return farolanel_ler_ultimos(dst, max > FAROL_ANEL_N ? FAROL_ANEL_N : max, 0);
}

void farol_sessao_reiniciar(void) {
  uint64_t seq = farolanel_seq();
  pthread_mutex_lock(&travaDiag);
  temVeredito = 0;
  memset(&vereditoSessao, 0, sizeof vereditoSessao);
  memset(&vereditoSaida, 0, sizeof vereditoSaida);
  memset(&fatosSessao, 0, sizeof fatosSessao);
  sessaoDesdeSeq = seq;
  pthread_mutex_unlock(&travaDiag);
}

#ifdef RESOLVER_TESTE
void farol_teste_fatos(const FarolFatos *f) {
  pthread_mutex_lock(&travaDiag);
  if (f) {
    fatosFixos = *f;
    usaFatosFixos = 1;
  } else {
    usaFatosFixos = 0;
    memset(&fatosFixos, 0, sizeof fatosFixos);
  }
  pthread_mutex_unlock(&travaDiag);
}
#endif

// --- Fileiras criadas pelo usuario via Nuvio Sense (Onda 2) ----------------
typedef struct {
  int          ativa;
  char         chave[32];
  char         titulo[96];
  char         mixTag[64];
  int          diaAuto;
  int          nItens;
  FarolUsrItem it[FAROL_USR_FIL_ITENS];
} FarolUsrFil;

static pthread_mutex_t travaUsr = PTHREAD_MUTEX_INITIALIZER;
static FarolUsrFil     usrFil[FAROL_USR_FIL_MAX];
static int             usrPerfil = -1;
static char            usrDono[160];
static unsigned        usrSeq = 0;

static void usrSanearCampo_(char *dst, size_t cap, const char *src) {
  size_t w = 0;
  if (!dst || !cap) return;
  if (!src) { dst[0] = 0; return; }
  for (size_t i = 0; src[i] && w + 1 < cap; i++) {
    unsigned char c = (unsigned char)src[i];
    if (c == '\t' || c == '\n' || c == '\r') dst[w++] = ' ';
    else dst[w++] = (char)c;
  }
  dst[w] = 0;
}

// Hexadecimal mantém o identificador do dono injetivo e seguro no nome do
// arquivo. Sem dono autenticado a TV tem um espaço local próprio.
static void usrDonoAtual_(char *dst) {
  static const char hex[] = "0123456789abcdef";
  const unsigned char *p = (const unsigned char *)(sessao_usuario ? sessao_usuario() : "");
  size_t i = 0;
  for (; p && *p && i + 2 < sizeof usrDono; p++) {
    dst[i++] = hex[*p >> 4];
    dst[i++] = hex[*p & 15];
  }
  dst[i] = 0;
}

static void usrNomeArq_(char *dst, size_t cap) {
  snprintf(dst, cap, "sense_rows_v2-%s-p%d.txt", usrDono[0] ? usrDono : "local", usrPerfil);
}

static void usrLimparLocked_(void) {
  memset(usrFil, 0, sizeof usrFil);
  usrPerfil = -1;
  usrDono[0] = 0;
  usrSeq = 0;
  if (cat_descartar_fileiras_sense) cat_descartar_fileiras_sense();
}

void farol_fileiras_usuario_esquecer(void) {
  pthread_mutex_lock(&travaUsr);
  usrLimparLocked_();
  pthread_mutex_unlock(&travaUsr);
}

// escape percentual minimo do TSV: "%" precisa sair para a leitura ser
// inversa exata; TAB/CR/LF precisam sair para nao virar campo/registro. So e
// usado quando o id tem um desses separadores e a coluna extra "e" o marca.
static int epVidHex(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}
static int epVidSeparaTsv(const char *s) {
  return s && strpbrk(s, "\t\r\n") != NULL;
}
static size_t epVidEscapeTam(const char *s) {
  size_t n = 0;
  for (; s && *s; s++) n += (*s == '%' || *s == '\t' || *s == '\r' || *s == '\n') ? 3 : 1;
  return n;
}
static int epVidEscapar(const char *s, char *dst, size_t cap) {
  static const char hex[] = "0123456789ABCDEF";
  size_t u = 0;
  if (!dst || !cap) return 0;
  for (; s && *s; s++) {
    unsigned char c = (unsigned char)*s;
    if (c == '%' || c == '\t' || c == '\r' || c == '\n') {
      if (u + 3 >= cap) { dst[0] = 0; return 0; }
      dst[u++] = '%'; dst[u++] = hex[c >> 4]; dst[u++] = hex[c & 15];
    } else {
      if (u + 1 >= cap) { dst[0] = 0; return 0; }
      dst[u++] = (char)c;
    }
  }
  dst[u] = 0;
  return 1;
}
static int epVidDesescapar(const char *s, char *dst, size_t cap) {
  size_t u = 0;
  if (!dst || !cap) return 0;
  for (; s && *s; s++) {
    unsigned char c;
    if (*s == '%') {
      int hi = epVidHex(s[1]), lo = epVidHex(s[2]);
      if (hi < 0 || lo < 0) { dst[0] = 0; return 0; }
      c = (unsigned char)((hi << 4) | lo);
      s += 2;
    } else c = (unsigned char)*s;
    if (u + 1 >= cap) { dst[0] = 0; return 0; }
    dst[u++] = (char)c;
  }
  dst[u] = 0;
  return 1;
}

static void usrCarregarSePrecisoLocked_(int perfil) {
  char dono[sizeof usrDono], nome[200], *txt, *p;
  int cur = -1;
  usrDonoAtual_(dono);
  if (usrPerfil == perfil && !strcmp(usrDono, dono)) return;
  usrLimparLocked_();
  usrPerfil = perfil;
  snprintf(usrDono, sizeof usrDono, "%s", dono);
  if (!dados_ler) return;
  // Arquivos sem proprietário do formato anterior nunca são carregados.
  usrNomeArq_(nome, sizeof nome);
  txt = dados_ler(nome);
  if (!txt) return;
  p = txt;
  while (*p) {
    char *nl = strchr(p, '\n');
    if (nl) *nl = 0;
    if (!strncmp(p, "SEQ\t", 4)) {
      unsigned long seq = strtoul(p + 4, NULL, 10);
      if (seq <= UINT_MAX && seq > usrSeq) usrSeq = (unsigned)seq;
    } else if (!strncmp(p, "ROW\t", 4)) {
      char *c1 = p + 4;
      char *c2 = strchr(c1, '\t');
      if (c2) {
        char *c3;
        *c2++ = 0;
        c3 = strchr(c2, '\t');
        if (c3) *c3++ = 0;
        if (!strncmp(c1, CAT_PREFIXO_SENSE_USR, sizeof CAT_PREFIXO_SENSE_USR - 1)) {
          cur = -1;
          for (int k = 0; k < FAROL_USR_FIL_MAX; k++) {
            if (!usrFil[k].ativa) {
              cur = k;
              usrFil[k].ativa = 1;
              snprintf(usrFil[k].chave, sizeof usrFil[k].chave, "%s", c1);
              snprintf(usrFil[k].titulo, sizeof usrFil[k].titulo, "%s", c2);
              if (c3 && c3[0]) snprintf(usrFil[k].mixTag, sizeof usrFil[k].mixTag, "%s", c3);
              unsigned v = (unsigned)strtoul(c1 + sizeof CAT_PREFIXO_SENSE_USR - 1, NULL, 10);
              if (v >= usrSeq) usrSeq = v + 1;
              break;
            }
          }
        }
      }
    } else if (!strncmp(p, "AUTO\t", 5) && cur >= 0) {
      usrFil[cur].diaAuto = atoi(p + 5);
    } else if (!strncmp(p, "ITEM\t", 5) && cur >= 0 && usrFil[cur].nItens < FAROL_USR_FIL_ITENS) {
      FarolUsrItem *dst = &usrFil[cur].it[usrFil[cur].nItens];
      char *cols[12] = {0};
      char *s = p + 5;
      int nc = 0;
      while (nc < 12) {
        cols[nc++] = s;
        char *tb = strchr(s, '\t');
        if (!tb) break;
        *tb = 0;
        s = tb + 1;
      }
      if (nc >= 3 && cols[0][0] && cols[2][0]) {
        memset(dst, 0, sizeof *dst);
        snprintf(dst->imdb, sizeof dst->imdb, "%s", cols[0]);
        snprintf(dst->tipo, sizeof dst->tipo, "%s", cols[1][0] ? cols[1] : "movie");
        snprintf(dst->titulo, sizeof dst->titulo, "%s", cols[2]);
        if (cols[3]) snprintf(dst->poster, sizeof dst->poster, "%s", cols[3]);
        if (cols[4]) snprintf(dst->backdrop, sizeof dst->backdrop, "%s", cols[4]);
        if (cols[5]) snprintf(dst->genero, sizeof dst->genero, "%s", cols[5]);
        if (cols[6]) snprintf(dst->meta, sizeof dst->meta, "%s", cols[6]);
        if (nc >= 9 && cols[7] && cols[8]) {
          int epT = atoi(cols[7]);
          int epE = atoi(cols[8]);
          if (epT >= 0 && epE > 0) {
            dst->temporada = epT;
            dst->episodio = epE;
            if (nc >= 10 && cols[9] &&
                strncmp(cols[9], IDCANAL_PREFIXO, sizeof IDCANAL_PREFIXO - 1)) {
              char vidDisco[IDCANAL_LONGO_MAX + 1];
              const char *vidLido = cols[9];
              if (nc >= 12 && cols[11] && !strcmp(cols[11], "e")) {
                if (!epVidDesescapar(cols[9], vidDisco, sizeof vidDisco)) vidLido = NULL;
                else vidLido = vidDisco;
              }
              if (vidLido) {
                size_t nvid = strlen(vidLido);
                if (nvid < sizeof dst->epVid) snprintf(dst->epVid, sizeof dst->epVid, "%s", vidLido);
                else (void)idcanal_curto(vidLido, dst->epVid, sizeof dst->epVid);
              }
            }
            if (nc >= 11 && cols[10]) snprintf(dst->epNome, sizeof dst->epNome, "%s", cols[10]);
          }
        }
        usrFil[cur].nItens++;
      }
    }
    if (!nl) break;
    p = nl + 1;
  }
  free(txt);
  for (int k = 0; k < FAROL_USR_FIL_MAX; k++)
    if (usrFil[k].ativa && usrFil[k].nItens < 1) usrFil[k].ativa = 0;
}

static int usrTravar_(void) {
  if (!nv_perfil_sessao_travar(nv_perfil_sessao_ler())) return 0;
  pthread_mutex_lock(&travaUsr);
  usrCarregarSePrecisoLocked_(perfis_ativo());
  return 1;
}

static void usrDestravar_(void) {
  pthread_mutex_unlock(&travaUsr);
  nv_perfil_sessao_destravar();
}

static int usrGravarLocked_(void) {
  char nome[200];
  int ativos = 0, ok;
  for (int k = 0; k < FAROL_USR_FIL_MAX; k++)
    if (usrFil[k].ativa && usrFil[k].nItens > 0) ativos++;
  usrNomeArq_(nome, sizeof nome);
  if (!dados_gravar) return 0;
  size_t cap = (size_t)ativos * (384 + FAROL_USR_FIL_ITENS * (sizeof(FarolUsrItem) + 32)) + 64;
  for (int k = 0; k < FAROL_USR_FIL_MAX; k++) {
    if (!usrFil[k].ativa) continue;
    for (int i = 0; i < usrFil[k].nItens; i++) {
      const FarolUsrItem *it = &usrFil[k].it[i];
      char longo[IDCANAL_LONGO_MAX + 1];
      const char *ext;
      if (!it->episodio) continue;
      ext = idcanal_longo(it->epVid, longo, sizeof longo);
      if (!strncmp(ext, IDCANAL_PREFIXO, sizeof IDCANAL_PREFIXO - 1)) continue;
      cap += epVidEscapeTam(ext) + 2;
    }
  }
  char *buf = malloc(cap);
  if (!buf) return 0;
  size_t u = (size_t)snprintf(buf, cap, "SEQ\t%u\n", usrSeq);
  for (int k = 0; k < FAROL_USR_FIL_MAX; k++) {
    int w;
    if (!usrFil[k].ativa || usrFil[k].nItens < 1) continue;
    if (usrFil[k].mixTag[0])
      w = snprintf(buf + u, cap - u, "ROW\t%s\t%s\t%s\n",
                   usrFil[k].chave, usrFil[k].titulo, usrFil[k].mixTag);
    else
      w = snprintf(buf + u, cap - u, "ROW\t%s\t%s\n",
                   usrFil[k].chave, usrFil[k].titulo);
    if (w < 0 || (size_t)w >= cap - u) { free(buf); return 0; }
    u += (size_t)w;
    if (usrFil[k].diaAuto > 0) {
      w = snprintf(buf + u, cap - u, "AUTO\t%d\n", usrFil[k].diaAuto);
      if (w < 0 || (size_t)w >= cap - u) { free(buf); return 0; }
      u += (size_t)w;
    }
    for (int i = 0; i < usrFil[k].nItens; i++) {
      const FarolUsrItem *it = &usrFil[k].it[i];
      if (it->episodio > 0) {
        // O apelido "~c:" e so um endereco na tabela da sessao. No disco vai o
        // id externo inteiro; na releitura ele volta pela tabela para caber no
        // epVid[64] sem perder a identidade publicada pelo addon.
        char longo[IDCANAL_LONGO_MAX + 1], escapado[3 * IDCANAL_LONGO_MAX + 1];
        const char *epVidDisco = idcanal_longo(it->epVid, longo, sizeof longo);
        const char *marcaEscape = "";
        if (!strncmp(epVidDisco, IDCANAL_PREFIXO, sizeof IDCANAL_PREFIXO - 1)) epVidDisco = "";
        if (epVidSeparaTsv(epVidDisco)) {
          if (!epVidEscapar(epVidDisco, escapado, sizeof escapado)) epVidDisco = "";
          else {
            epVidDisco = escapado;
            marcaEscape = "e";
          }
        }
        w = snprintf(buf + u, cap - u,
                     "ITEM\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%d\t%d\t%s\t%s\t%s\n",
                     it->imdb, it->tipo, it->titulo, it->poster, it->backdrop,
                     it->genero, it->meta, it->temporada, it->episodio,
                     epVidDisco, it->epNome, marcaEscape);
      } else {
        w = snprintf(buf + u, cap - u, "ITEM\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n",
                     it->imdb, it->tipo, it->titulo, it->poster, it->backdrop,
                     it->genero, it->meta);
      }
      if (w < 0 || (size_t)w >= cap - u) { free(buf); return 0; }
      u += (size_t)w;
    }
  }
  buf[u] = 0;
  ok = dados_gravar(nome, buf) ? 1 : 0;
  free(buf);
  return ok;
}

static void usrPreencherCatItem_(const FarolUsrItem *src, CatItem *dst) {
  int idx = cat_indice_por_imdb(src->imdb);
  if (idx >= 0 && cat_copiar_item(idx, dst) && !strcmp(dst->imdb, src->imdb))
    return;
  memset(dst, 0, sizeof *dst);
  snprintf(dst->imdb, sizeof dst->imdb, "%s", src->imdb);
  snprintf(dst->tipo, sizeof dst->tipo, "%s", src->tipo[0] ? src->tipo : "movie");
  snprintf(dst->titulo, sizeof dst->titulo, "%s", src->titulo);
  snprintf(dst->poster, sizeof dst->poster, "%s", src->poster);
  snprintf(dst->backdrop, sizeof dst->backdrop, "%s", src->backdrop);
  snprintf(dst->genero, sizeof dst->genero, "%s", src->genero);
  snprintf(dst->meta, sizeof dst->meta, "%s", src->meta);
}

static int usrPrepararLinha_(const char *titulo, const char *mixTag,
                             const FarolUsrItem *itens, int n,
                             FarolUsrFil *nova) {
  int ni = 0;
  if (!titulo || !titulo[0] || !itens || n < 1 || !nova) return 0;
  memset(nova, 0, sizeof *nova);
  nova->ativa = 1;
  usrSanearCampo_(nova->titulo, sizeof nova->titulo, titulo);
  if (mixTag && mixTag[0])
    usrSanearCampo_(nova->mixTag, sizeof nova->mixTag, mixTag);
  if (!nova->titulo[0]) return 0;
  for (int i = 0; i < n && ni < FAROL_USR_FIL_ITENS; i++) {
    if (!itens[i].imdb[0] || !itens[i].titulo[0]) continue;
    usrSanearCampo_(nova->it[ni].imdb, sizeof nova->it[ni].imdb, itens[i].imdb);
    usrSanearCampo_(nova->it[ni].tipo, sizeof nova->it[ni].tipo, itens[i].tipo[0] ? itens[i].tipo : "movie");
    usrSanearCampo_(nova->it[ni].titulo, sizeof nova->it[ni].titulo, itens[i].titulo);
    usrSanearCampo_(nova->it[ni].poster, sizeof nova->it[ni].poster, itens[i].poster);
    usrSanearCampo_(nova->it[ni].backdrop, sizeof nova->it[ni].backdrop, itens[i].backdrop);
    usrSanearCampo_(nova->it[ni].genero, sizeof nova->it[ni].genero, itens[i].genero);
    usrSanearCampo_(nova->it[ni].meta, sizeof nova->it[ni].meta, itens[i].meta);
    if (itens[i].episodio > 0 && itens[i].temporada >= 0) {
      nova->it[ni].temporada = itens[i].temporada;
      nova->it[ni].episodio = itens[i].episodio;
      usrSanearCampo_(nova->it[ni].epVid, sizeof nova->it[ni].epVid, itens[i].epVid);
      usrSanearCampo_(nova->it[ni].epNome, sizeof nova->it[ni].epNome, itens[i].epNome);
    }
    ni++;
  }
  if (ni < 1) return 0;
  nova->nItens = ni;
  return 1;
}

static void usrFixarEpisodiosRow_(const FarolUsrFil *f) {
  if (!f || !cat_fixar_episodio_fileira) return;
  for (int i = 0; i < f->nItens; i++) {
    const FarolUsrItem *it = &f->it[i];
    if (it->episodio > 0)
      cat_fixar_episodio_fileira(f->chave, it->imdb, it->temporada,
                                 it->episodio, it->epVid);
  }
}

static int usrPublicarCatalogo_(const FarolUsrFil *nova) {
  if (fil_oculta(nova->chave)) return 1;
  if (!cat_publicar_fileira_extra) return 0;
  CatFileira cf;
  CatItem cat[FAROL_USR_FIL_ITENS];
  memset(&cf, 0, sizeof cf);
  snprintf(cf.chave, sizeof cf.chave, "%s", nova->chave);
  snprintf(cf.titulo, sizeof cf.titulo, "%s", nova->titulo);
  for (int i = 0; i < nova->nItens; i++)
    usrPreencherCatItem_(&nova->it[i], &cat[i]);
  return cat_publicar_fileira_extra(&cf, cat, nova->nItens);
}

int farol_fileira_usuario_criar(const char *titulo, const FarolUsrItem *itens,
                                 int n, char *chaveOut, size_t chaveCap) {
  int slot = -1, cheia;
  FarolUsrFil nova, removida;
  if (chaveOut && chaveCap) chaveOut[0] = 0;
  if (seguro_perfil_ativo() || !usrPrepararLinha_(titulo, NULL, itens, n, &nova))
    return 0;

  if (!usrTravar_()) return 0;
  for (int k = 0; k < FAROL_USR_FIL_MAX; k++)
    if (!usrFil[k].ativa) { slot = k; break; }
  snprintf(nova.chave, sizeof nova.chave, "%s%u", CAT_PREFIXO_SENSE_USR, usrSeq);
  if (!usrPublicarCatalogo_(&nova)) {
    usrDestravar_();
    return 0;
  }
  cheia = slot < 0;
  removida = usrFil[cheia ? 0 : slot];
  if (cheia) {
    memmove(usrFil, usrFil + 1, sizeof usrFil[0] * (FAROL_USR_FIL_MAX - 1));
    slot = FAROL_USR_FIL_MAX - 1;
  }
  usrSeq++;
  usrFil[slot] = nova;
  if (!usrGravarLocked_()) {
    if (cat_remover_fileira_chave) cat_remover_fileira_chave(nova.chave);
    usrSeq--;
    if (cheia) {
      memmove(usrFil + 1, usrFil, sizeof usrFil[0] * (FAROL_USR_FIL_MAX - 1));
      slot = 0;
    }
    usrFil[slot] = removida;
    usrDestravar_();
    return 0;
  }
  if (cheia && cat_remover_fileira_chave)
    cat_remover_fileira_chave(removida.chave);

  if (chaveOut && chaveCap) snprintf(chaveOut, chaveCap, "%s", nova.chave);
  usrFixarEpisodiosRow_(&nova);
  usrDestravar_();
  return 1;
}

int farol_fileira_usuario_criar_estrito(const char *titulo, const char *mixTag,
                                         const FarolUsrItem *itens, int n,
                                         char *chaveOut, size_t chaveCap,
                                         int *jaExistiaOut) {
  int slot = -1;
  unsigned seqAntes;
  FarolUsrFil nova;
  if (chaveOut && chaveCap) chaveOut[0] = 0;
  if (jaExistiaOut) *jaExistiaOut = 0;
  if (seguro_perfil_ativo() || !usrPrepararLinha_(titulo, mixTag, itens, n, &nova))
    return FAROL_USR_INVALIDO;

  if (!usrTravar_()) return 0;
  if (nova.mixTag[0]) {
    for (int k = 0; k < FAROL_USR_FIL_MAX; k++) {
      if (usrFil[k].ativa && usrFil[k].nItens > 0 &&
          !strcmp(usrFil[k].mixTag, nova.mixTag)) {
        if (chaveOut && chaveCap)
          snprintf(chaveOut, chaveCap, "%s", usrFil[k].chave);
        if (jaExistiaOut) *jaExistiaOut = 1;
        usrDestravar_();
        return FAROL_USR_OK;
      }
    }
  }
  for (int k = 0; k < FAROL_USR_FIL_MAX; k++)
    if (!usrFil[k].ativa) { slot = k; break; }
  if (slot < 0) {
    usrDestravar_();
    return FAROL_USR_CHEIA;
  }
  seqAntes = usrSeq;
  snprintf(nova.chave, sizeof nova.chave, "%s%u", CAT_PREFIXO_SENSE_USR, usrSeq++);
  usrFil[slot] = nova;
  int publicou = usrPublicarCatalogo_(&nova);
  if (!publicou || !usrGravarLocked_()) {
    if (publicou && cat_remover_fileira_chave) cat_remover_fileira_chave(nova.chave);
    usrSeq = seqAntes;
    memset(&usrFil[slot], 0, sizeof usrFil[slot]);
    usrDestravar_();
    return publicou ? FAROL_USR_FALHA_GRAVAR : FAROL_USR_CHEIA;
  }

  if (chaveOut && chaveCap) snprintf(chaveOut, chaveCap, "%s", nova.chave);
  usrFixarEpisodiosRow_(&nova);
  usrDestravar_();
  return FAROL_USR_OK;
}

int farol_fileira_usuario_gravar_tag(const char *titulo, const char *mixTag,
                                      const FarolUsrItem *itens, int n,
                                      char *chaveOut, size_t chaveCap) {
  int slot = -1, substitui = 0;
  unsigned seqAntes;
  FarolUsrFil nova, anterior;
  if (chaveOut && chaveCap) chaveOut[0] = 0;
  if (!mixTag || !mixTag[0] || seguro_perfil_ativo() ||
      !usrPrepararLinha_(titulo, mixTag, itens, n, &nova))
    return FAROL_USR_INVALIDO;

  if (!usrTravar_()) return FAROL_USR_INVALIDO;
  for (int k = 0; k < FAROL_USR_FIL_MAX; k++) {
    if (usrFil[k].ativa && usrFil[k].nItens > 0 && !strcmp(usrFil[k].mixTag, mixTag)) {
      slot = k;
      substitui = 1;
      break;
    }
  }
  if (!substitui) {
    for (int k = 0; k < FAROL_USR_FIL_MAX; k++)
      if (!usrFil[k].ativa) { slot = k; break; }
    if (slot < 0) {
      usrDestravar_();
      return FAROL_USR_CHEIA;
    }
    seqAntes = usrSeq;
    snprintf(nova.chave, sizeof nova.chave, "%s%u", CAT_PREFIXO_SENSE_USR, usrSeq++);
  } else {
    anterior = usrFil[slot];
    nova.diaAuto = anterior.diaAuto;
    snprintf(nova.chave, sizeof nova.chave, "%s", anterior.chave);
    seqAntes = usrSeq;
  }

  /* Publicar antes de trocar o estado evita a janela "sem fileira" da
     exclusao intermediaria. Se a gravacao falhar, a versao anterior volta
     ao arquivo e ao catalogo. */
  int publicou = usrPublicarCatalogo_(&nova);
  if (!publicou) {
    usrSeq = seqAntes;
    usrDestravar_();
    return FAROL_USR_CHEIA;
  }
  usrFil[slot] = nova;
  if (!usrGravarLocked_()) {
    usrSeq = seqAntes;
    if (substitui) {
      usrFil[slot] = anterior;
      (void)usrPublicarCatalogo_(&anterior);
    } else {
      memset(&usrFil[slot], 0, sizeof usrFil[slot]);
      if (cat_remover_fileira_chave) cat_remover_fileira_chave(nova.chave);
    }
    usrDestravar_();
    return FAROL_USR_FALHA_GRAVAR;
  }

  if (chaveOut && chaveCap) snprintf(chaveOut, chaveCap, "%s", nova.chave);
  usrFixarEpisodiosRow_(&nova);
  usrDestravar_();
  return FAROL_USR_OK;
}

int farol_fileira_usuario_tag_confere_imdb(const char *mixTag,
                                            const char ids[][64], int n) {
  int ok = 0;
  if (!mixTag || !mixTag[0] || !ids || n < 1 || seguro_perfil_ativo() || !usrTravar_()) return 0;
  for (int k = 0; k < FAROL_USR_FIL_MAX && !ok; k++) {
    if (!usrFil[k].ativa || usrFil[k].nItens != n || strcmp(usrFil[k].mixTag, mixTag) ||
        fil_oculta(usrFil[k].chave))
      continue;
    ok = 1;
    for (int i = 0; i < n; i++)
      if (strcmp(usrFil[k].it[i].imdb, ids[i])) { ok = 0; break; }
  }
  usrDestravar_();
  return ok;
}

int farol_fileira_usuario_remover_tag(const char *mixTag) {
  int ok = 0;
  if (!mixTag || !mixTag[0] || !usrTravar_()) return 0;
  for (int k = 0; k < FAROL_USR_FIL_MAX; k++) {
    if (!usrFil[k].ativa || strcmp(usrFil[k].mixTag, mixTag)) continue;
    usrFil[k].ativa = 0;
    if (!usrGravarLocked_()) {
      usrFil[k].ativa = 1;
      break;
    }
    if (cat_remover_fileira_chave) cat_remover_fileira_chave(usrFil[k].chave);
    else if (cat_desfixar_episodio_fileira) cat_desfixar_episodio_fileira(usrFil[k].chave);
    ok = 1;
    break;
  }
  usrDestravar_();
  return ok;
}

int farol_fileira_auto(const char *chave, int alternarDia) {
  int ativo = -1;
  if (!chave || seguro_perfil_ativo() || !usrTravar_()) return -1;
  for (int k = 0; k < FAROL_USR_FIL_MAX; k++) {
    FarolUsrFil *f = &usrFil[k];
    if (!f->ativa || strcmp(f->chave, chave)) continue;
    int antes = f->diaAuto;
    if (alternarDia > 0) {
      f->diaAuto = antes ? 0 : alternarDia;
      if (!usrGravarLocked_()) { f->diaAuto = antes; break; }
    }
    ativo = f->diaAuto > 0;
    break;
  }
  usrDestravar_();
  return ativo;
}

// Chave nula seleciona somente as fileiras vencidas. Sorteio fora da trava.
int farol_fileira_renovar(const char *chave, int dia, FarolSorteio sortear) {
  int mudou = 0;
  uint64_t sessao = nv_perfil_sessao_ler();
  if (seguro_perfil_ativo() || !sortear) return 0;
  for (int k = 0; k < FAROL_USR_FIL_MAX; k++) {
    if (!usrTravar_()) break;
    FarolUsrFil *f = &usrFil[k];
    if (!f->ativa || (chave ? strcmp(f->chave, chave) != 0 :
        (f->diaAuto <= 0 || f->diaAuto >= dia)) || fil_oculta(f->chave)) {
      usrDestravar_();
      continue;
    }
    FarolUsrFil antes = *f, nova = antes;
    usrDestravar_();
    int n = sortear(antes.mixTag, nova.it, antes.nItens);
    if (n < 1 || n > FAROL_USR_FIL_ITENS || !usrTravar_()) continue;
    if (sessao == nv_perfil_sessao_ler() && !memcmp(f, &antes, sizeof antes) &&
        !fil_oculta(f->chave)) {
      nova.nItens = n;
      if (nova.diaAuto) nova.diaAuto = dia;
      if (usrPublicarCatalogo_(&nova)) {
        *f = nova;
        if (usrGravarLocked_()) {
          usrFixarEpisodiosRow_(f);
          mudou++;
        } else {
          *f = antes;
          usrPublicarCatalogo_(f);
        }
      }
    }
    usrDestravar_();
    if (chave) break;
  }
  return mudou;
}

int farol_fileira_usuario_remover(const char *chave) {
  if (!chave || !chave[0] || !usrTravar_()) return 0;
  for (int k = 0; k < FAROL_USR_FIL_MAX; k++) {
    if (!usrFil[k].ativa || strcmp(usrFil[k].chave, chave)) continue;
    usrFil[k].ativa = 0;
    if (!usrGravarLocked_()) {
      usrFil[k].ativa = 1;
      usrDestravar_();
      return 0;
    }
    if (cat_remover_fileira_chave) cat_remover_fileira_chave(chave);
    else if (cat_desfixar_episodio_fileira) cat_desfixar_episodio_fileira(chave);
    usrDestravar_();
    return 1;
  }
  usrDestravar_();
  return 0;
}

int farol_fileira_usuario_renomear(const char *chave, const char *titulo) {
  int ok = 0;
  if (!chave || !chave[0] || !titulo || !titulo[0] || seguro_perfil_ativo() || !usrTravar_()) return 0;
  for (int k = 0; k < FAROL_USR_FIL_MAX && !ok; k++) {
    char antes[sizeof usrFil[0].titulo];
    if (!usrFil[k].ativa || strcmp(usrFil[k].chave, chave)) continue;
    snprintf(antes, sizeof antes, "%s", usrFil[k].titulo);
    snprintf(usrFil[k].titulo, sizeof usrFil[k].titulo, "%s", titulo);
    ok = usrGravarLocked_();
    if (ok) (void)usrPublicarCatalogo_(&usrFil[k]);
    else snprintf(usrFil[k].titulo, sizeof usrFil[k].titulo, "%s", antes);
    break;
  }
  usrDestravar_();
  return ok;
}

int farol_fileira_usuario_n(void) {
  int c = 0;
  if (seguro_perfil_ativo() || !usrTravar_()) return 0;
  for (int k = 0; k < FAROL_USR_FIL_MAX; k++)
    if (usrFil[k].ativa && usrFil[k].nItens > 0) c++;
  usrDestravar_();
  return c;
}

int farol_fileira_usuario_ativa(const char *chave) {
  int ok = 0;
  if (seguro_perfil_ativo() || !chave || !chave[0] || fil_oculta(chave) || !usrTravar_()) return 0;
  for (int k = 0; k < FAROL_USR_FIL_MAX; k++) {
    if (usrFil[k].ativa && usrFil[k].nItens > 0 && !strcmp(usrFil[k].chave, chave)) {
      ok = 1;
      break;
    }
  }
  usrDestravar_();
  return ok;
}

static void emitirUsrFileiras_(CatItem *lote, int *n, int cap,
                               CatFileira *fils, int *nFils, int capFils) {
  if (!lote || !n || !fils || !nFils || seguro_perfil_ativo() || !usrTravar_()) return;

  for (int k = 0; k < FAROL_USR_FIL_MAX; k++) {
    CatFileira *cf;
    int dup = 0;
    if (!usrFil[k].ativa || usrFil[k].nItens < 1) continue;
    if (fil_oculta(usrFil[k].chave)) continue;
    for (int j = 0; j < *nFils; j++)
      if (!strcmp(fils[j].chave, usrFil[k].chave)) { dup = 1; break; }
    if (dup) continue;
    if (*nFils >= capFils || *n >= cap) break;
    cf = &fils[*nFils];
    memset(cf, 0, sizeof *cf);
    snprintf(cf->chave, sizeof cf->chave, "%s", usrFil[k].chave);
    snprintf(cf->titulo, sizeof cf->titulo, "%s", usrFil[k].titulo);
    cf->ini = *n;
    cf->n = 0;
    usrFixarEpisodiosRow_(&usrFil[k]);
    for (int i = 0; i < usrFil[k].nItens && *n < cap; i++) {
      usrPreencherCatItem_(&usrFil[k].it[i], &lote[*n]);
      (*n)++;
      cf->n++;
    }
    if (cf->n > 0) (*nFils)++;
    else memset(cf, 0, sizeof *cf);
  }
  usrDestravar_();
}

int farol_trocar_titulos(const char *chaveFil) {
  char ids[FAROL_ITENS_MAX][64]; int n = 0, f, i;
  if (!chaveFil || !farol_ativo()) return 0;
  pthread_mutex_lock(&travaCena);
  for (f = 0; f < adotada.nFil && f < 2; f++)
    if (!strcmp(adotada.fil[f].chave, chaveFil))
      for (i = 0; i < adotada.fil[f].nItens; i++) snprintf(ids[n++], sizeof ids[0], "%s", adotada.fil[f].it[i].imdb);
  pthread_mutex_unlock(&travaCena);
  if (!n) return 0;
  pthread_mutex_lock(&travaTroca);
  trocadosDoPerfil_();
  // Volta completa: esgotou o que havia, recomeca so com os de agora de fora.
  if (nTrocados + n > TROCADOS_MAX || nTrocados + n > nCandAtivo) nTrocados = 0;
  for (i = 0; i < n; i++) snprintf(trocados[nTrocados++], sizeof trocados[0], "%s", ids[i]);
  pthread_mutex_unlock(&travaTroca);
  farol_gosto_atualizado();
  // Faltou titulo para uma fileira nova: ela nunca some por causa da troca.
  if (desc_montando && !desc_montando() && !farol_fileira_titulo(chaveFil)) {
    pthread_mutex_lock(&travaTroca); nTrocados = 0; pthread_mutex_unlock(&travaTroca);
    farol_gosto_atualizado();
  }
  return 1;
}
