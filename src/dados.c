// A medicao inclui torrents esparsos >2 GB nos ARM de 32 bits (#297).
#ifndef _FILE_OFFSET_BITS
#define _FILE_OFFSET_BITS 64
#endif
#include "app_id.h"
#include "dados.h"
#include "androidcache.h"
#include <stdio.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>
#ifndef O_CLOEXEC
#define O_CLOEXEC 0
#endif
#if defined(__linux__)
#include <sys/syscall.h>
#endif
#if !defined(__EMSCRIPTEN__) && !defined(_WIN32)
#define NV_LOTE_FCNTL
#include <dirent.h>
#include <ifaddrs.h>
#include <sys/socket.h>
#ifdef __APPLE__
#include <net/if_dl.h>
#else
#include <netpacket/packet.h>
#endif
#endif

#ifndef __EMSCRIPTEN__
static void espacoGravado(const char *nome);
#endif

#if defined(__EMSCRIPTEN__) || defined(NV_DADOS_TEST)
static volatile int sujo, sujoLeve;
// Pedido de descarga sem a espera minima (dados_sincronizar_logo).
static volatile int urgente;
#endif

#ifdef __EMSCRIPTEN__
#include <emscripten.h>

// PERSISTENCIA NO ALVO TIZEN: IDBFS, e nao o sistema de arquivos padrao.
//
// O sistema de arquivos que o Emscripten monta por padrao (MEMFS) vive na
// memoria da pagina e MORRE A CADA RECARGA. Com ele o app grava a sessao, diz
// "[dados] gravando em ...", e no arranque seguinte esqueceu tudo — o mesmo
// defeito mudo que o cabecalho de dados.h descreve para o webOS, com outra
// causa. Pior aqui do que la: cada esquecimento obriga a refazer o login por QR,
// e cada login consome cota do servidor.
//
// IDBFS guarda em IndexedDB, que sobrevive a recarga e a reinicio da TV. Nao e
// automatico: e preciso montar, carregar UMA vez na abertura (syncfs(true)) e
// gravar de volta depois das mudancas (syncfs(false)).
EM_ASYNC_JS(int, nv_idbfs_limpar_cache_arte, (const char *ponto), {
  var dbName = UTF8ToString(ponto);
  return await new Promise(function (resolve) {
    var req;
    try { req = indexedDB.open(dbName); } catch (e) { resolve(0); return; }
    req.onerror = function () { resolve(0); };
    req.onblocked = function () { resolve(0); };
    req.onsuccess = function () {
      var db = req.result;
      if (!db.objectStoreNames || !db.objectStoreNames.contains("FILE_DATA")) {
        db.close(); resolve(0); return;
      }
      var removidos = 0, tx;
      try {
        tx = db.transaction(["FILE_DATA"], "readwrite");
        var store = tx.objectStore("FILE_DATA");
        var cursorReq = store.openKeyCursor();
        cursorReq.onsuccess = function () {
          var cursor = cursorReq.result;
          if (!cursor) return;
          var path = cursor.key;
          // Guarda literal de diretorio e arquivo direto em cache/. Este DB
          // tambem guarda sessao e preferencias; nenhuma outra chave e tocada.
          if (typeof path === "string" && path.indexOf("/nuvio/cache/") === 0 &&
              path.indexOf("/", 13) < 0 && /[.](jpe?g|png|webp|gif|avif)$/i.test(path)) {
            store.delete(path); removidos++;
          }
          cursor.continue();
        };
        tx.oncomplete = function () { db.close(); resolve(removidos); };
        tx.onerror = tx.onabort = function () { db.close(); resolve(0); };
      } catch (e) { db.close(); resolve(0); }
    };
  });
});

EM_ASYNC_JS(int, nv_idbfs_montar, (const char *ponto, int nArte), {
  var caminho = UTF8ToString(ponto);
  // Falhas repetidas mudam a sessao para recovery, mas nunca apagam o banco
  // /nuvio: ele contem conta, configuracao, catalogo e progresso do usuario.
  Module.nvRecoveryMode = !!window.__nvModoRecuperacao;
  if (Module.nvRecoveryMode) {
    var msg = "[arranque] recovery ativo; " + nArte +
              " legacy art file(s) removed, personal data kept";
    if (window.__nvDiag) window.__nvDiag(msg); else console.log(msg);
  }
  try {
    FS.mkdirTree(caminho);
    FS.mount(IDBFS, {}, caminho);
  } catch (e) {
    // EBUSY = ja montado (uma segunda chamada nao e erro).
    if (!e || e.errno !== 16) { return 0; }
  }
  return await new Promise(function (r) {
    FS.syncfs(true, function (err) { r(err ? 0 : 1); });
  });
});

// DESCARGA SEM ESPERAR O IndexedDB.
//
// A versao anterior era EM_ASYNC_JS e o laco principal ficava suspenso ate a
// transacao do IndexedDB confirmar. MEDIDO no Chrome, com a conta sincronizando
// e a home baixando arte: picos isolados de 100 ms (que e o TETO do clamp de dt
// em main.c — o pico real e maior) e duas janelas de 3 s inteiras caindo para
// 11,7 e 15,7 FPS, contra 120 FPS e pior quadro de 10 ms no resto do tempo.
//
// O caro NAO e o trabalho de sistema de arquivos. FS.syncfs varre a arvore, le
// o conteudo dos arquivos mudados e entrega tudo ao IndexedDB de forma
// SINCRONA; so entao espera a transacao confirmar. Essa espera e a maior parte
// dos 100 ms, e ela nao precisa acontecer dentro do quadro — quando a chamada
// volta, os dados ja sairam do MEMFS e estao com o navegador.
//
// A bandeira em voo existe porque duas syncfs simultaneas reconciliam a mesma
// arvore contra o mesmo banco: a segunda enxerga um estado que a primeira ainda
// esta gravando.
EM_JS(void, nv_idbfs_gravar, (int tipo), {
  Module.nvSyncEmVoo = 1;
  Module.nvSyncTipo = tipo;
  Module.nvSyncResultado = 0;
  try {
    FS.syncfs(false, function (err) {
      Module.nvSyncEmVoo = 0;
      Module.nvSyncResultado = err ? -1 : 1;
      (Module.nvSyncResultados || (Module.nvSyncResultados = [])).push({ resultado: err ? -1 : 1, tipo: tipo });
      if (err) {
        Module.nvSyncFalhasTentativa = (Module.nvSyncFalhasTentativa || 0) + 1;
        var atraso = Math.min(30000, 500 * Math.pow(2, Math.min(6, Module.nvSyncFalhasTentativa - 1)));
        Module.nvSyncPodeEm = Date.now() + atraso;
        out("[dados] syncfs falhou; nova tentativa em " + atraso + " ms: " + err);
      } else {
        Module.nvSyncFalhasTentativa = 0;
        Module.nvSyncPodeEm = 0;
      }
    });
  } catch (e) {
    Module.nvSyncEmVoo = 0;
    Module.nvSyncResultado = -1;
    (Module.nvSyncResultados || (Module.nvSyncResultados = [])).push({ resultado: -1, tipo: tipo });
    Module.nvSyncFalhasTentativa = (Module.nvSyncFalhasTentativa || 0) + 1;
    var atraso = Math.min(30000, 500 * Math.pow(2, Math.min(6, Module.nvSyncFalhasTentativa - 1)));
    Module.nvSyncPodeEm = Date.now() + atraso;
    out("[dados] syncfs lancou; nova tentativa em " + atraso + " ms: " + e);
  }
});

EM_JS(int, nv_idbfs_em_voo, (), { return Module.nvSyncEmVoo ? 1 : 0; });
EM_JS(int, nv_idbfs_pode_gravar, (), { return !Module.nvSyncPodeEm || Date.now() >= Module.nvSyncPodeEm; });
EM_JS(int, nv_idbfs_resultado, (), {
  var fila = Module.nvSyncResultados || [], r = fila.shift();
  if (!r) return 0;
  Module.nvSyncTipoResultado = r.tipo;
  Module.nvSyncResultado = fila.length ? fila[fila.length - 1].resultado : 0;
  return r.resultado;
});

// REDE DE SEGURANCA DE SAIDA. A descarga periodica cobre o app rodando; ela nao
// cobre o quadro que nunca vai existir. Quando a pagina e escondida o
// requestAnimationFrame PARA, entao o laco principal para junto e a escrita mais
// recente ficaria so no MEMFS — que morre com a pagina. Sair do app na TV e
// recarregar no navegador passam por aqui, e perder a sessao nesse ponto obriga
// a refazer o login por QR.
//
// Nao ha como pegar o mutex do C a partir de um ouvinte de evento JS. O
// contador `ocupado` diz quantos fios estao DENTRO da trava; esperar alguns
// milissegundos por ele e invisivel numa pagina que esta sumindo, e a
// alternativa — uma syncfs concorrente com a escrita de um fio — e exatamente o
// congelamento silencioso descrito na nota da trava, abaixo.
EM_JS(void, nv_idbfs_rede_de_seguranca, (int *ocupado), {
  if (Module.nvSaidaArmada) return;
  Module.nvSaidaArmada = 1;
  var idx = ocupado >> 2;
  var descarregar = function () {
    var t = Date.now();
    while (Atomics.load(HEAP32, idx) !== 0 && Date.now() - t < 50) {}
    // Ja ha uma descarga em voo: os dados dela ja foram entregues ao IndexedDB
    // e comecar outra por cima e o caso que a bandeira existe para impedir.
    if (Module.nvSyncEmVoo || Atomics.load(HEAP32, idx) !== 0) return;
    nv_idbfs_gravar(1);
  };
  addEventListener("pagehide", descarregar);
  // 'hidden' e o que chega ao sair do app na TV; 'pagehide' pode nem vir.
  addEventListener("visibilitychange", function () {
    if (document.visibilityState === "hidden") descarregar();
  });
});

// SAIR SO DEPOIS DE O IndexedDB CONFIRMAR (issue #120).
//
// O Voltar na home terminava assim: app_encerrar apagava a marca de sessao
// viva (dados_apagar so marca `sujo`), e main.c chamava
// tizen...exit() NA MESMA TAREFA. Nenhum quadro depois disso roda
// dados_sincronizar, e mesmo a rede de seguranca acima nao salvaria: o
// FS.syncfs(false) desta versao do Emscripten le primeiro o conjunto REMOTO por
// um cursor do IndexedDB (libidbfs.js, getRemoteSet) e so depois grava — tudo
// assincrono. O processo morria antes, a marca ficava no IndexedDB e a abertura
// seguinte dizia "a sessao anterior nao se despediu": o cartao de enviar
// registro em TODO arranque, com o app fechado do jeito certo.
//
// Aqui: espera fio nenhum dentro da trava e nenhuma descarga em voo, descarrega,
// e so no callback sai. 3 s de teto: uma TV que nao responde ainda fecha.
// `Module.nvSair` existe para o teste trocar a saida da TV por uma bandeira.
EM_JS(void, nv_idbfs_descarregar_e_sair, (int *ocupado), {
  var idx = ocupado >> 2, feito = false;
  var sair = function () {
    if (feito) return;
    feito = true;
    try {
      if (Module.nvSair) Module.nvSair();
      else tizen.application.getCurrentApplication().exit();
    } catch (e) {}
  };
  setTimeout(sair, 3000);
  (function tentar() {
    if (feito) return;
    if (Module.nvSyncEmVoo || Atomics.load(HEAP32, idx) !== 0) { setTimeout(tentar, 20); return; }
    Module.nvSyncEmVoo = 1;
    try {
      FS.syncfs(false, function () { Module.nvSyncEmVoo = 0; sair(); });
    } catch (e) { Module.nvSyncEmVoo = 0; sair(); }
  })();
});

// A DESPEDIDA EM localStorage, e nao no IDBFS (issue #120).
//
// localStorage.setItem e SINCRONO: quando volta, o valor ja esta com o
// navegador — nao depende de uma transacao que a TV pode nao deixar terminar.
// O arranque le e APAGA; a saida limpa grava "fim"; a pagina escondida grava
// "oculto" e a volta a tela apaga. Nos registros da Samsung com "nao se
// despediu" nenhuma marca trazia ultimo=oculto: o SDL_WINDOWEVENT_HIDDEN so e
// tratado no quadro seguinte, e com a pagina escondida esse quadro nao existe.
EM_JS(void, nv_despedida_armar, (void), {
  if (Module.nvDespedidaArmada) return;
  Module.nvDespedidaArmada = 1;
  document.addEventListener("visibilitychange", function () {
    try {
      var v = localStorage.getItem("nv-despedida");
      if (document.visibilityState === "hidden") { if (v !== "fim") localStorage.setItem("nv-despedida", "oculto"); }
      else if (v === "oculto") localStorage.removeItem("nv-despedida");
    } catch (e) {}
  });
});

// Marcadas por quem grava, consumidas por dados_sincronizar no laco de desenho.
//
// Gravar dentro de dados_gravar seria o obvio e esta ERRADO: dados_gravar e
// chamada de fios de trabalho, e a descarga tem de sair de UM lugar so para
// poder ser agrupada e contada. O laco principal recolhe.
//
// Duas bandeiras e nao uma: o cache de imagens suja em TODO quadro enquanto a
// home rola, e com uma bandeira so ele arrastaria a cadencia da sessao para a
// dele — ou o contrario, uma descarga por quadro, que e justamente o defeito
// que esta funcao existe para remover.
static int idbfsMontado = 0;

// Espera minima entre duas descargas de dado do USUARIO. A varredura sincrona
// da arvore custa quase o mesmo tendo mudado um arquivo ou trinta, entao
// agrupar a rajada de escritas de um ciclo de sync (perfis, progresso, addons,
// colecoes) numa descarga so troca dez varreduras por uma. 700 ms e curto o
// bastante para a rede de seguranca de saida quase nunca ser a unica coisa
// entre a escrita e o IndexedDB.
#define NV_DESC_MIN_MS   700.0
// E a do cache de imagens sozinho. Conteudo re-obtivel nao paga uma descarga
// por si so; quando o usuario grava qualquer coisa, ele pega carona.
#define NV_DESC_LEVE_MS  15000.0
static double ultimaDesc;

// TRAVA DE SISTEMA DE ARQUIVOS, e so no alvo Tizen.
//
// No webOS e no Mac cada fio abre o seu FILE* e o kernel resolve. No WASM o
// "sistema de arquivos" e uma estrutura de dados JavaScript compartilhada entre
// os workers, e ela NAO e segura entre fios: dois fios gravando ao mesmo tempo,
// ou um fio gravando enquanto o laco principal roda syncfs, corrompem o estado.
//
// MEDIDO: com o fio de sync escrevendo 169 colecoes e o blob de ajustes de 19 KB
// enquanto o laco principal descarregava para o IndexedDB, o app CONGELOU — o
// log parou em 37 linhas e o contador de quadro nunca mais imprimiu. Nao houve
// erro, nao houve excecao: so parou.
static pthread_mutex_t dadosTrava = PTHREAD_MUTEX_INITIALIZER;
// Quantos fios estao DENTRO da trava. Existe para o JS, que nao tem como pegar
// um pthread_mutex_t: e o unico jeito de a rede de seguranca de saida saber que
// nao pode chamar syncfs agora.
static volatile int fsOcupado;
#define NV_FS_TRAVAR()   do { pthread_mutex_lock(&dadosTrava); \
                              __atomic_add_fetch(&fsOcupado, 1, __ATOMIC_SEQ_CST); } while (0)
#define NV_FS_LIBERAR()  do { __atomic_sub_fetch(&fsOcupado, 1, __ATOMIC_SEQ_CST); \
                              pthread_mutex_unlock(&dadosTrava); } while (0)
#elif defined(NV_DADOS_TRAVA_TESTE)
// A MESMA TRAVA NO MAC, para teste: sem ela, travar duas vezes no mesmo fio
// (dados_fs_travar + dados_gravar, que ja trava por dentro) passa no host e
// congela so a Samsung — issue #113, diagnostico da 1.4.2. Aqui o segundo
// lock no mesmo fio aborta em vez de esperar para sempre.
#include <errno.h>
static pthread_mutex_t dadosTrava = PTHREAD_ERRORCHECK_MUTEX_INITIALIZER;
static void nvTravaTeste(void) {
  if (pthread_mutex_lock(&dadosTrava) == EDEADLK) {
    fprintf(stderr, "[dados] TRAVA DUPLA no mesmo fio: no Tizen isto congela o app\n");
    abort();
  }
}
#define NV_FS_TRAVAR()   nvTravaTeste()
#define NV_FS_LIBERAR()  pthread_mutex_unlock(&dadosTrava)
#else
#define NV_FS_TRAVAR()   ((void)0)
#define NV_FS_LIBERAR()  ((void)0)
// Uma trava por ARQUIVO (pelo nome), e nao uma para todos: o fio de desenho le e
// grava preferencia pequena, e com a trava unica esperava o fsync de qualquer
// gravacao grande do sync ou da descoberta.
#define AVULSO_N 32
#define MTX4 PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER
static pthread_mutex_t avulsoTravas[AVULSO_N] = { MTX4, MTX4, MTX4, MTX4, MTX4, MTX4, MTX4, MTX4 };
#undef MTX4
static pthread_mutex_t *avulsoDe(const char *nome) {
  unsigned h = 2166136261u;
  for (const char *p = nome; p && *p; p++) h = (h ^ (unsigned char)(*p | 0x20)) * 16777619u;
  return &avulsoTravas[(h ^ (h >> 16)) % AVULSO_N];
}
#define NV_AVULSO_TRAVAR(nome)  pthread_mutex_lock(avulsoDe(nome))
#define NV_AVULSO_LIBERAR(nome) pthread_mutex_unlock(avulsoDe(nome))
#define NV_AVULSO_TRAVAR_TODAS()  do { for (int i_ = 0; i_ < AVULSO_N; i_++) pthread_mutex_lock(&avulsoTravas[i_]); } while (0)
#define NV_AVULSO_LIBERAR_TODAS() do { for (int i_ = AVULSO_N; i_-- > 0;) pthread_mutex_unlock(&avulsoTravas[i_]); } while (0)
#endif
#ifndef NV_AVULSO_TRAVAR
#define NV_AVULSO_TRAVAR(nome)    do { (void)(nome); NV_FS_TRAVAR(); } while (0)
#define NV_AVULSO_LIBERAR(nome)   do { (void)(nome); NV_FS_LIBERAR(); } while (0)
#define NV_AVULSO_TRAVAR_TODAS()  NV_FS_TRAVAR()
#define NV_AVULSO_LIBERAR_TODAS() NV_FS_LIBERAR()
#endif

// Fora do #ifdef: main.c imprime estes numeros em todo alvo, e no webOS e no
// Mac eles ficam em zero porque nao ha descarga nenhuma a fazer.
int    dados_desc_n;
double dados_desc_ms;
void dados_desc_zerar(void) { dados_desc_n = 0; dados_desc_ms = 0.0; }
int    dados_sync_sucessos;
int    dados_sync_falhas;

#if defined(__EMSCRIPTEN__) || defined(NV_DADOS_TEST)
static void dados_sync_aplicar_resultado(int resultado, int tipo) {
  if (resultado > 0) dados_sync_sucessos++;
  else if (resultado < 0) {
    dados_sync_falhas++;
    if (tipo == 2) sujoLeve = 1;
    else sujo = 1;
  }
}
#endif

void dados_fs_travar(void)  { NV_FS_TRAVAR(); }
void dados_fs_liberar(void) { NV_FS_LIBERAR(); }

void dados_marcar_sujo(int leve) {
#ifdef __EMSCRIPTEN__
  if (leve) sujoLeve = 1; else sujo = 1;
#else
  (void)leve;
#endif
}

void dados_sincronizar_logo(void) {
#if defined(__EMSCRIPTEN__) || defined(NV_DADOS_TEST)
  sujo = 1;
  urgente = 1;
#endif
}

static char dir[512];
static char clienteId[64];

#define LOTE_PEND ".dados-lote.pend"
#define LOTE_DONE ".dados-lote.done"
#define LOTE_TMP  ".dados-lote.tmp"
#define LOTE_LOCK ".dados-lote.lock"
#define LOTE_ESPERA_MS 200
#define LOTE_INTERVALO_MS 10

typedef enum { LOTE_BLOQUEADO, LOTE_PRONTO, LOTE_LIMPEZA_PENDENTE } LoteRecuperacao;

static LoteRecuperacao recuperarLote(void);

// O mutex precisa cobrir da abertura ao fechamento: no POSIX, fechar
// qualquer descritor desse inode libera a trava do processo inteiro.
// Mantenha o arquivo da trava no mesmo inode entre operacoes.
#ifdef _WIN32
typedef HANDLE LoteTrava;
#else
typedef int LoteTrava;
#endif

static int loteTravarProcesso(LoteTrava *trava, int esperarMs) {
#if defined(_WIN32) || defined(NV_LOTE_FCNTL)
  char caminho[600];
#ifdef _WIN32
  *trava = INVALID_HANDLE_VALUE;
  if (!dados_caminho(caminho, sizeof caminho, LOTE_LOCK)) return 1;
  HANDLE h = CreateFileA(caminho, GENERIC_READ | GENERIC_WRITE,
                         FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS,
                         FILE_ATTRIBUTE_NORMAL, NULL);
  if (h == INVALID_HANDLE_VALUE) return 0;
  OVERLAPPED regiao = {0};
  for (;;) {
    if (LockFileEx(h, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, 1, 0, &regiao)) {
      *trava = h;
      return 1;
    }
    if (GetLastError() != ERROR_LOCK_VIOLATION || esperarMs <= 0) break;
    Sleep(LOTE_INTERVALO_MS);
    esperarMs -= LOTE_INTERVALO_MS;
  }
  CloseHandle(h);
  return 0;
#else
  *trava = -1;
  if (!dados_caminho(caminho, sizeof caminho, LOTE_LOCK)) return 1;
  int fd = open(caminho, O_CREAT | O_RDWR | O_CLOEXEC, 0600);
  if (fd < 0) return errno == ENOSYS || errno == EOPNOTSUPP;
  struct flock regiao = { .l_type = F_WRLCK, .l_whence = SEEK_SET };
  int erro;
  for (;;) {
    if (fcntl(fd, F_SETLK, &regiao) == 0) {
      *trava = fd;
      return 1;
    }
    erro = errno;
    if ((erro != EACCES && erro != EAGAIN && erro != EINTR) || esperarMs <= 0) break;
    usleep(LOTE_INTERVALO_MS * 1000);
    esperarMs -= LOTE_INTERVALO_MS;
  }
  close(fd);
  return erro == ENOSYS || erro == EOPNOTSUPP;
#endif
#else
  *trava = -1;
  (void)esperarMs;
  return 1;
#endif
}

static void loteDestravarProcesso(LoteTrava trava) {
#ifdef _WIN32
  if (trava != INVALID_HANDLE_VALUE) {
    OVERLAPPED regiao = {0};
    UnlockFileEx(trava, 0, 1, 0, &regiao);
    CloseHandle(trava);
  }
#else
  if (trava >= 0) close(trava);
#endif
}

static pthread_mutex_t loteMutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t loteEstadoTrava = PTHREAD_MUTEX_INITIALIZER;
static int loteAtivo, loteProfundidade;
static pthread_t loteDono;
static LoteTrava loteProcesso;

static int loteEntrarComEspera(int esperarMs) {
  pthread_t eu = pthread_self();
  pthread_mutex_lock(&loteEstadoTrava);
  int mesmoFio = loteAtivo && pthread_equal(loteDono, eu);
  if (mesmoFio) loteProfundidade++;
  pthread_mutex_unlock(&loteEstadoTrava);
  if (mesmoFio) return 1;

  if (esperarMs) pthread_mutex_lock(&loteMutex);
  else if (pthread_mutex_trylock(&loteMutex)) return 0;
  if (!loteTravarProcesso(&loteProcesso, esperarMs)) {
    pthread_mutex_unlock(&loteMutex);
    return 0;
  }
  pthread_mutex_lock(&loteEstadoTrava);
  loteAtivo = loteProfundidade = 1;
  loteDono = eu;
  pthread_mutex_unlock(&loteEstadoTrava);
  return 1;
}

static int loteEntrar(void) { return loteEntrarComEspera(LOTE_ESPERA_MS); }

static void loteSair(void) {
  pthread_mutex_lock(&loteEstadoTrava);
  int fim = --loteProfundidade == 0;
  if (fim) loteAtivo = 0;
  pthread_mutex_unlock(&loteEstadoTrava);
  if (fim) {
    loteDestravarProcesso(loteProcesso);
    pthread_mutex_unlock(&loteMutex);
  }
}

// A revisão 2.1 confirma o espelho da TV e a cópia do perfil juntos.
// Não aceitar os demais arquivos ajustes-* (por exemplo a fila de sync).
static int ajustesDeLote(const char *nome) {
  if (!strcmp(nome, "ajustes.txt") || !strcmp(nome, DADOS_CALIBRACAO) || !strcmp(nome, "ajustes-escopo.txt") ||
      !strcmp(nome, "ajustes.txt.pre21") || !strcmp(nome, "contorno-21.txt")) return 1;
  if (strncmp(nome, "ajustes-p", sizeof "ajustes-p" - 1)) return 0;
  const char *p = nome + sizeof "ajustes-p" - 1;
  if (*p < '1' || *p > '9') return 0;
  return !strcmp(p + strspn(p, "0123456789"), ".txt");
}

// O comparador publica apenas o ponteiro da receita e a decisão, juntos.
// O PNG, imutável e versionado, já existe antes desta publicação.
static int receitaDeLote(const char *nome) {
  const char prefixo[] = "avatar-v1-";
  if (strncmp(nome, prefixo, sizeof prefixo - 1)) return 0;
  const char *p = nome + sizeof prefixo - 1;
  return strspn(p, "0123456789abcdef") == 16 && p[16] == '-' && p[17] == 'p' &&
         p[18] >= '1' && p[18] <= '8' && !strcmp(p + 19, ".txt");
}

static int arquivoDeLote(const char *nome) {
  return nome && (!strncmp(nome, "kit-home-", sizeof "kit-home-" - 1) ||
                  ajustesDeLote(nome) || !strcmp(nome, "estreia-21.txt") || receitaDeLote(nome) ||
                  !strncmp(nome, "fileirasui", sizeof "fileirasui" - 1) ||
                  !strncmp(nome, "colfixada", sizeof "colfixada" - 1) ||
                  !strncmp(nome, "ocultavistos", sizeof "ocultavistos" - 1));
}

int dados_lote_executar(int (*fn)(void *), void *contexto) {
  if (!fn || !loteEntrar()) return 0;
  int ok = fn(contexto);
  loteSair();
  return ok;
}

int dados_lote_tentar(int (*fn)(void *), void *contexto) {
  if (!fn || !loteEntrarComEspera(0)) return 0;
  // Um carregador legado pode ler com fopen, sem passar por dados_ler.
  // Só entregar um diretório estável, inclusive após uma queda de energia.
  NV_FS_TRAVAR();
  int pronto = recuperarLote() != LOTE_BLOQUEADO;
  NV_FS_LIBERAR();
  int ok = pronto && fn(contexto);
  loteSair();
  return ok;
}

static int travarArquivo(const char *nome, int lote) {
  if (lote) {
    if (!loteEntrar()) return 0;
    NV_FS_TRAVAR();
  } else NV_AVULSO_TRAVAR(nome);
  return 1;
}

static void destravarArquivo(const char *nome, int lote) {
  if (lote) {
    NV_FS_LIBERAR();
    loteSair();
  } else NV_AVULSO_LIBERAR(nome);
}

static int loteNomeTrava(const char *nome) {
  if (!nome) return 0;
  const char *barra = strrchr(nome, '/');
  if (barra) nome = barra + 1;
#ifdef _WIN32
  barra = strrchr(nome, '\\');
  if (barra) nome = barra + 1;
  size_t n = sizeof LOTE_LOCK - 1;
  return !strncasecmp(nome, LOTE_LOCK, n) && nome[n + strspn(nome + n, ". ")] == '\0';
#else
  return !strcasecmp(nome, LOTE_LOCK);
#endif
}

#ifdef NV_LOTE_FCNTL
static int travarTemporario(int fd) {
  struct flock regiao = { .l_type = F_WRLCK, .l_whence = SEEK_SET };
  int rc;
  do rc = fcntl(fd, F_SETLK, &regiao); while (rc < 0 && errno == EINTR);
  return rc == 0;
}

static int mesmoTemporario(int fd, const char *caminho) {
  struct stat aberto, atual;
  return fstat(fd, &aberto) == 0 && S_ISREG(aberto.st_mode) && aberto.st_nlink > 0 &&
         lstat(caminho, &atual) == 0 && aberto.st_dev == atual.st_dev && aberto.st_ino == atual.st_ino;
}

static int temporarioAvulso(const char *entrada, const char *nome) {
  const char *sufixo = NULL;
  for (const char *p = entrada; (p = strstr(p, ".tmp.")); p++) sufixo = p;
  if (!sufixo || sufixo == entrada) return 0;
  size_t prefixo = (size_t)(sufixo - entrada);
  if (nome && (strlen(nome) != prefixo || strncmp(entrada, nome, prefixo))) return 0;
  sufixo += sizeof ".tmp." - 1;
  if (strspn(sufixo, "0123456789abcdefABCDEF") == 16 && !sufixo[16]) return 1;

  // O formato legado tem dois campos decimais. O Farol usa apenas um.
  const char *ponto = sufixo + strspn(sufixo, "0123456789");
  if (ponto == sufixo || *ponto != '.') return 0;
  const char *contador = ponto + 1;
  size_t digitos = strspn(contador, "0123456789");
  return digitos && !contador[digitos];
}

// A trava do arquivo (avulsoDe) impede que a varredura solte uma trava deste processo por close().
// Para outros processos, a trava do inode cobre da escrita ate o rename.
static void limparTemporarios(const char *pasta, const char *nome) {
  DIR *d = opendir(pasta);
  if (!d) return;
  char caminho[1024];
  struct dirent *item;
  while ((item = readdir(d))) {
    const char *entrada = item->d_name;
    if (!temporarioAvulso(entrada, nome)) continue;
    int tam = snprintf(caminho, sizeof caminho, "%s/%s", pasta, entrada);
    if (tam < 0 || tam >= (int)sizeof caminho) continue;
    int fd = open(caminho, O_RDWR | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0) continue;
    if (travarTemporario(fd) && mesmoTemporario(fd, caminho)) unlink(caminho);
    close(fd);
  }
  closedir(d);
}
#endif

static void abrirDiretorio(const char *caminho) {
  char tmp[600];
  LoteTrava trava;
  pthread_mutex_lock(&loteMutex);
  NV_AVULSO_TRAVAR_TODAS();
  snprintf(dir, sizeof dir, "%s", caminho);
#ifdef NV_LOTE_FCNTL
  limparTemporarios(dir, NULL);
#endif
  NV_AVULSO_LIBERAR_TODAS();
  if (loteTravarProcesso(&trava, 0)) {
    NV_FS_TRAVAR();
    if (dados_caminho(tmp, sizeof tmp, LOTE_TMP)) unlink(tmp);
    recuperarLote();
    NV_FS_LIBERAR();
    loteDestravarProcesso(trava);
  }
  pthread_mutex_unlock(&loteMutex);
  printf("[dados] gravando em %s\n", dir);
  fflush(stdout);
}

// Tenta criar a pasta e escrever nela. Criar nao basta: em varios pontos do
// sistema de arquivos do aparelho o mkdir passa e o open falha depois, e um
// teste que so olha o mkdir escolheria uma pasta onde nada e gravado.
static int serve(const char *candidato) {
  char teste[600];
  FILE *f;
  if (!candidato || !*candidato) return 0;
  mkdir(candidato, 0755);   // ja existir nao e erro para o que interessa aqui
  snprintf(teste, sizeof teste, "%s/.escrita", candidato);
  f = fopen(teste, "w");
  if (!f) return 0;
  if (fputs("ok\n", f) < 0) { fclose(f); return 0; }
  if (fclose(f) != 0) return 0;
  remove(teste);
  return 1;
}

#ifndef NV_DADOS_TEMP_DIR
#define NV_DADOS_TEMP_DIR "/media/developer/temp"
#endif

void dados_iniciar(const char *dirArte) {
  char lar[512], envLar[512], arteLar[512], tempLar[512];
  int isolado = strcmp(NV_APP_ID, NV_APP_ID_PRODUCTION) != 0;
  const char *env = getenv("NUVIO_DADOS");
  const char *home = getenv("HOME");
  const char *candidatos[5];
  int n = 0, i;

#ifdef NV_DESKTOP_UI
  // Capture/proof runs must never probe a default or developer profile if their
  // explicit isolated directory fails (reconciles mac-fontes, mac-perfis,
  // mac-busca and mac-ajustes): absolute path, real directory (no symlink),
  // writable, else exit 78 before any fallback.
  if (getenv("NV_CAPTURA")) {
#ifdef _WIN32
    int absoluto = env && (env[0] == '/' || env[0] == '\\' ||
                           (((env[0] | 32) >= 'a' && (env[0] | 32) <= 'z') && env[1] == ':'));
    int diretorio = 1;
#else
    struct stat st;
    int absoluto = env && env[0] == '/';
    int diretorio = absoluto && !lstat(env, &st) && S_ISDIR(st.st_mode);
#endif
    if (!env || !absoluto || strlen(env) >= sizeof dir || !diretorio || !serve(env)) {
      fputs("[dados] capture requires writable isolated NUVIO_DADOS; refusing default data\n", stderr);
      exit(78);
    }
    abrirDiretorio(env);
    return;
  }
#endif

#ifdef __EMSCRIPTEN__
  // Primeiro candidato, e nao mais um da fila: no navegador todos os outros
  // caminhos existem e aceitam escrita (MEMFS aceita tudo), entao qualquer um
  // deles "venceria" a sonda e a escrita seria perdida na recarga seguinte sem
  // uma linha de log sequer.
  int nArte = 0;
  if (EM_ASM_INT({ return !!window.__nvModoRecuperacao; }))
    nArte = nv_idbfs_limpar_cache_arte("/nuvio");
  if (nv_idbfs_montar("/nuvio", nArte)) {
    candidatos[n++] = "/nuvio";
    idbfsMontado = 1;
    nv_idbfs_rede_de_seguranca((int *)&fsOcupado);
  } else {
    // ESTA LINHA ROLAVA DO PAINEL e o defeito passava por outra coisa.
    //
    // Sem IDBFS nada persiste: Trakt reautentica a cada abertura, progresso nao
    // e gravado e o sync nao tem o que empurrar — os tres sintomas que o dono
    // relatou juntos. E o widget roda em origem file:// (os rastros de erro
    // mostram file:///index.js), onde o Chromium BLOQUEIA IndexedDB; entao esta
    // e uma falha esperada neste alvo, nao um acidente.
    //
    // Por isso o estado passa a sair TAMBEM no relatorio de 3 s, onde nao rola:
    // um estado assim precisa ser visivel o tempo todo, nao uma vez no arranque.
    printf("[dados] IDBFS NAO MONTOU: nada persiste — Trakt, progresso e sync\n"
           "        morrem ao fechar. Origem file:// bloqueia IndexedDB.\n");
  }
#endif
  if (env && *env) {
    if (!isolado) candidatos[n++] = env;
    else {
      int size = snprintf(envLar, sizeof envLar, "%s/%s", env, NV_APP_ID);
      if (size > 0 && size < (int)sizeof envLar) candidatos[n++] = envLar;
    }
  }
  if (home && *home) {
    int size = snprintf(lar, sizeof lar, isolado ? "%s/.%s" : "%s/.nuvio", home, NV_APP_ID);
    if (size > 0 && size < (int)sizeof lar) candidatos[n++] = lar;
  }
  // A pasta do PROPRIO APP antes do temp de desenvolvedor (#1183): no webOS
  // o diretorio da instalacao e o armazenamento persistente canonico do app
  // jailed, enquanto /media/developer/temp e — como o nome diz — area de
  // rascunho de modo desenvolvedor, sem garantia de sobreviver ao ciclo de
  // desligar/ligar. Preferir o temp fazia a sessao morrer a cada arranque na
  // TV — e so ela aparecia no relato, porque perfis, ajustes e progresso
  // ressincronizam da conta depois do login e ninguem nota a perda local.
  // Onde o pacote e so-leitura de verdade (Tizen MEMFS/.wgt), a sonda serve()
  // reprova o dirArte e o temp segue como reserva: a ordem nova so muda quem
  // tem os dois gravaveis, que e exatamente o caso do webOS.
  if (dirArte && *dirArte) {
    if (!isolado) candidatos[n++] = dirArte;
    else {
      int size = snprintf(arteLar, sizeof arteLar, "%s/.%s", dirArte, NV_APP_ID);
      if (size > 0 && size < (int)sizeof arteLar) candidatos[n++] = arteLar;
    }
  }
  // The debug package never probes or reads the production developer folder.
  { int size = snprintf(tempLar, sizeof tempLar, isolado ? NV_DADOS_TEMP_DIR "/" NV_APP_ID
                                                         : NV_DADOS_TEMP_DIR "/nuvio");
    if (size > 0 && size < (int)sizeof tempLar) candidatos[n++] = tempLar; }

  for (i = 0; i < n; i++) {
    if (serve(candidatos[i])) {
      abrirDiretorio(candidatos[i]);
      return;
    }
    printf("[dados] recusou %s\n", candidatos[i]);
  }
  dir[0] = 0;
  printf("[dados] NENHUMA pasta gravavel: sessao e ajustes nao vao sobreviver "
         "ao proximo arranque\n");
  fflush(stdout);
}

const char *dados_dir(void) { return dir; }

int dados_modo_recuperacao(void) {
#ifdef __EMSCRIPTEN__
  return EM_ASM_INT({ return Module.nvRecoveryMode ? 1 : 0; });
#else
  return 0;
#endif
}

int dados_sync_pendente(void) {
#ifdef __EMSCRIPTEN__
  return nv_idbfs_em_voo();
#else
  return 0;
#endif
}

int dados_sync_em_recuo(void) {
#ifdef __EMSCRIPTEN__
  return EM_ASM_INT({ return Module.nvSyncFalhasTentativa && Module.nvSyncPodeEm && Date.now() < Module.nvSyncPodeEm; });
#else
  return 0;
#endif
}

void dados_sincronizar(void) {
#ifdef __EMSCRIPTEN__
  double agora, espera, custo;
  int resultado, tipo;
  if (!idbfsMontado) return;
  while ((resultado = nv_idbfs_resultado()) != 0) {
    // Callback concluido: sucesso e falha so entram na telemetria agora. Em
    // caso de falha, rearmar a classe que estava em voo.
    int tipoResultado = EM_ASM_INT({ return Module.nvSyncTipoResultado || 0; });
    dados_sync_aplicar_resultado(resultado, tipoResultado);
  }
  if (!sujo && !sujoLeve) return;
  agora = emscripten_get_now();
  // URGENTE PULA SO A ESPERA MINIMA, nao a descarga em voo nem o recuo apos
  // falha logo abaixo. A sessao gravada no login esperava a vez como qualquer
  // arquivo: 700 ms depois da descarga anterior, mais o que estivesse em voo.
  // MEDIDO no app (24/09, gravar -> registro no IndexedDB, arquivos de
  // dados_gravar): 23 a 774 ms. Se a pagina morre nesse intervalo (travou, a
  // TV fechou o app) o login fica so no MEMFS e a proxima abertura pede QR.
  espera = urgente ? 0.0 : sujo ? NV_DESC_MIN_MS : NV_DESC_LEVE_MS;
  if (agora - ultimaDesc < espera) return;
  if (nv_idbfs_em_voo()) return;
  if (!nv_idbfs_pode_gravar()) return;
  // Limpar ANTES de chamar, e nao depois, e o que garante que nenhuma escrita
  // se perde: quem gravar durante a varredura ou ja entrou nela (e a bandeira
  // volta a 1 para uma descarga extra, inofensiva) ou esta bloqueado na trava
  // e sera pego na proxima. O caro seria o contrario — limpar depois apagaria a
  // marca de uma escrita que a varredura nao viu.
  tipo = sujo ? 1 : 2;
  sujo = 0; sujoLeve = 0; urgente = 0;
  ultimaDesc = agora;
  // A trava cobre a parte SINCRONA do syncfs, que e onde a arvore e lida.
  NV_FS_TRAVAR();
  nv_idbfs_gravar(tipo);
  NV_FS_LIBERAR();
  custo = emscripten_get_now() - agora;
  dados_desc_n++;
  if (custo > dados_desc_ms) dados_desc_ms = custo;
#endif
}

char *dados_caminho(char *dst, unsigned tam, const char *nome) {
  // CONFINAMENTO (TASK-238): nome e um NOME DE ARQUIVO, nunca um caminho.
  // A validacao existia so no diario de lote (loteCaminhos) — o caminho
  // avulso montava "%s/%s" direto, e dados_gravar("../x") escrevia FORA do
  // diretorio de dados (reproduzido em probe com HOME controlado). Hoje
  // nenhum chamador passa separadores — os nomes sao literais, inteiros ou
  // hex — entao a rejeicao aqui nao quebra nada legitimo e impede que um
  // chamador futuro (ou um fluxo de dados externo que escape da validacao
  // a montante) transforme isso em path traversal.
  if (!dir[0] || !nome || !*nome || nome[0] == '/') return NULL;
  // Subdiretorios de primeiro nivel sao legitimos (atualizacao/, tendencia/):
  // a validacao e por COMPONENTE — nenhum pode ser vazio, "." ou "..", e
  // barra invertida/controles nunca valem (Windows trata \ como separador).
  { const char *p = nome, *comp = nome;
    for (;; p++) {
      if (*p != '/' && *p) continue;
      { size_t n = (size_t)(p - comp);
        if (!n || (n == 1 && comp[0] == '.') ||
            (n == 2 && comp[0] == '.' && comp[1] == '.')) return NULL; }
      if (!*p) break;
      comp = p + 1;
    }
    for (p = nome; *p; p++)
      if ((unsigned char)*p < 32 || (unsigned char)*p == 127 || *p == '\\') return NULL;
  }
  const char *base = dir;
#ifdef NV_ANDROID
  if (nv_android_cache_name(nome)) base = nv_android_cache_dir();
#endif
  if (!base[0]) return NULL;
  snprintf(dst, tam, "%s/%s", base, nome);
  return dst;
}

static FILE *abrirTemporario(const char *tmp, const char *conteudo) {
  // Um lote pode republicar bytes lidos em rb. No Windows, o modo texto
  // acrescentaria mais um CR a cada LF de um arquivo que já usa CRLF.
  FILE *f = fopen(tmp, "wb");
  if (!f) return NULL;
  size_t n = conteudo ? strlen(conteudo) : 0;
  if (n && fwrite(conteudo, 1, n, f) != n) { fclose(f); remove(tmp); return NULL; }
  return f;
}

static int fecharTemporario(FILE *f, int duravel) {
  int ok = 1;
#ifdef _WIN32
  if (duravel) ok = fflush(f) == 0 && _commit(_fileno(f)) == 0;
#elif defined(NV_LOTE_FCNTL)
  if (duravel) ok = fflush(f) == 0 && fsync(fileno(f)) == 0;
#else
  (void)duravel;
#endif
  return fclose(f) == 0 && ok;
}

static int sincronizarDiretorio(void) {
  // Windows usa MOVEFILE_WRITE_THROUGH. No navegador, dados_marcar_sujo descarrega o FS.
#ifdef NV_LOTE_FCNTL
  int fd = open(dir, O_RDONLY | O_DIRECTORY);
  if (fd < 0) return 0;
  int ok = fsync(fd) == 0;
  close(fd);
  return ok;
#else
  return 1;
#endif
}

typedef struct {
  char caminho[600], tmp[604], reserva[608];
  int tinhaOriginal;
} LoteArquivo;

static int loteCaminhos(LoteArquivo *arq, const char *nome) {
  // O diario contem so nomes de arquivos do perfil. Sufixos reservados nao
  // podem ser destinos de outro arquivo do lote.
  if (!nome || !*nome || strpbrk(nome, "/\\:\r\n") || !strcmp(nome, ".") || !strcmp(nome, "..") ||
      !strncasecmp(nome, ".dados-lote.", sizeof ".dados-lote." - 1)) return 0;
  const char *ext = strrchr(nome, '.');
  if (ext && (!strcmp(ext, ".tmp") || !strcmp(ext, ".kit-bak"))) return 0;
  if (!dir[0]) return 0;
  int n = snprintf(arq->caminho, sizeof arq->caminho, "%s/%s", dir, nome);
  if (n < 0 || n >= (int)sizeof arq->caminho) return 0;
  snprintf(arq->tmp, sizeof arq->tmp, "%s.tmp", arq->caminho);
  snprintf(arq->reserva, sizeof arq->reserva, "%s.kit-bak", arq->caminho);
  return 1;
}

static int loteEstado(const char *caminho) {
  struct stat st;
  if (lstat(caminho, &st) == 0) return S_ISREG(st.st_mode) ? 1 : -1;
  return errno == ENOENT ? 0 : -1;
}

static int loteApagar(const char *caminho) {
  return unlink(caminho) == 0 || errno == ENOENT;
}

static int recuperarArquivo(const LoteArquivo *arq, int concluido) {
  if (concluido) {
    if (!loteApagar(arq->reserva)) return 0;
  } else if (arq->tinhaOriginal) {
    int reserva = loteEstado(arq->reserva);
    // Sem reserva, o original ainda esta no destino ou ja foi restaurado.
    if (reserva < 0 || (reserva && rename(arq->reserva, arq->caminho) != 0)) return 0;
  } else if (!loteApagar(arq->caminho)) {
    return 0;
  }
  return loteApagar(arq->tmp);
}

// Sob a trava dos arquivos. Reexecutar a limpeza ou a reversao apos outra
// interrupcao e seguro. O diario so sai depois de concluir todos os registros.
static LoteRecuperacao recuperarLote(void) {
  char diario[600], linha[604];
  if (!dados_caminho(diario, sizeof diario, LOTE_PEND)) return LOTE_PRONTO;
  int concluido = 0;
  FILE *f = fopen(diario, "rb");
  if (!f && errno == ENOENT) {
    concluido = 1;
    dados_caminho(diario, sizeof diario, LOTE_DONE);
    f = fopen(diario, "rb");
  }
  if (!f) return errno == ENOENT ? LOTE_PRONTO : LOTE_BLOQUEADO;

  // Confirma o marcador antes de descartar as reservas de um lote concluido.
  int ok = !concluido || sincronizarDiretorio();
  while (ok && fgets(linha, sizeof linha, f)) {
    LoteArquivo arq;
    char *fim = strchr(linha, '\n');
    if (!fim || (linha[0] != '0' && linha[0] != '1') || linha[1] != ' ') {
      ok = 0;
      break;
    }
    *fim = 0;
    arq.tinhaOriginal = linha[0] == '1';
    ok = loteCaminhos(&arq, linha + 2) && recuperarArquivo(&arq, concluido);
  }
  if (ferror(f)) ok = 0;
  if (fclose(f) != 0) ok = 0;
  if (ok) ok = sincronizarDiretorio() && loteApagar(diario);
  if (ok) {
    dados_marcar_sujo(0);
    return LOTE_PRONTO;
  }
  fprintf(stderr, "[dados] falha ao recuperar gravacao em lote: %s\n", diario);
  return concluido ? LOTE_LIMPEZA_PENDENTE : LOTE_BLOQUEADO;
}

static void uuidBits(unsigned char *bytes, size_t n);

static int gravarArquivoDeLote(const char *caminho, const char *conteudo) {
  char tmp[604];
  snprintf(tmp, sizeof tmp, "%s.tmp", caminho);
  FILE *f = abrirTemporario(tmp, conteudo);
  if (!f) return 0;
  if (fecharTemporario(f, 0) && rename(tmp, caminho) == 0) return 1;
  remove(tmp);
  return 0;
}

static int gravarAvulso(char *caminho, const char *conteudo, int duravel) {
  char tmp[621];
  for (int tentativa = 0; tentativa < 32; tentativa++) {
    uint64_t bits;
    uuidBits((unsigned char *)&bits, sizeof bits);
    snprintf(tmp, sizeof tmp, "%s.tmp.%016" PRIx64, caminho, bits);
#ifdef _WIN32
    HANDLE h = CreateFileA(tmp, GENERIC_READ | GENERIC_WRITE, 0, NULL,
                           CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
      DWORD erro = GetLastError();
      if (erro == ERROR_FILE_EXISTS || erro == ERROR_ALREADY_EXISTS) continue;
      return 0;
    }
    int fd = _open_osfhandle((intptr_t)h, O_RDWR | O_BINARY);
    if (fd < 0) { CloseHandle(h); remove(tmp); return 0; }
#else
    int fd = open(tmp, O_CREAT | O_EXCL | O_RDWR | O_CLOEXEC, 0600);
    if (fd < 0) {
      if (errno == EEXIST) continue;
      return 0;
    }
#ifdef NV_LOTE_FCNTL
    if (!travarTemporario(fd)) {
      int erro = errno;
      if (erro == EACCES || erro == EAGAIN) {
        close(fd);
        continue;
      }
      int semSuporte = erro == EOPNOTSUPP || erro == ENOSYS || erro == EINVAL;
#if defined(ENOTSUP) && ENOTSUP != EOPNOTSUPP
      semSuporte = semSuporte || erro == ENOTSUP;
#endif
      // Sem suporte a trava, a criacao exclusiva reserva o temporario.
      if (!semSuporte) {
        if (mesmoTemporario(fd, tmp)) unlink(tmp);
        close(fd);
        return 0;
      }
    }
    if (!mesmoTemporario(fd, tmp)) { close(fd); continue; }
#endif
#endif
    FILE *f = fdopen(fd, "wb");
    if (!f) {
#ifndef _WIN32
      remove(tmp);
#endif
      close(fd);
#ifdef _WIN32
      remove(tmp);
#endif
      return 0;
    }
    size_t n = conteudo ? strlen(conteudo) : 0;
    int ok = !n || fwrite(conteudo, 1, n, f) == n;
#ifdef _WIN32
    ok = fecharTemporario(f, ok && duravel) && ok && rename(tmp, caminho) == 0;
    if (!ok) remove(tmp);
#else
    if (ok) ok = fflush(f) == 0;
#ifdef NV_LOTE_FCNTL
    if (ok && duravel) ok = fsync(fd) == 0;
#endif
    // O descritor mantem a trava do inode ate a publicacao.
    if (ok) ok = rename(tmp, caminho) == 0;
    if (!ok) remove(tmp);
    ok = fclose(f) == 0 && ok;
#endif
    if (!ok || (duravel && !sincronizarDiretorio())) return 0;
#ifdef NV_LOTE_FCNTL
    char *barra = strrchr(caminho, '/');
    *barra = 0;
    limparTemporarios(caminho, barra + 1);
    *barra = '/';
#endif
    return 1;
  }
  return 0;
}

// GRAVACAO QUE NAO MERECE UMA DESCARGA SO PARA ELA.
//
// `leve` escolhe entre os dois relogios do topo deste arquivo: 700 ms para dado
// do usuario, 15 s para conteudo re-obtivel. A diferenca aparece na TV Samsung
// e nao na LG, porque no WASM a descarga e FS.syncfs e ela custa 30 a 52 ms
// SINCRONOS — medido no aparelho do relator do #21, uma descarga a cada janela
// de relatorio enquanto ele so andava com o foco.
//
// A posicao da home era o gatilho: ela e gravada quando o foco descansa, e ia
// pelo caminho de 700 ms. Andar pela home virava uma descarga a cada movimento.
// Posicao de cursor e re-obtivel — perde-la ao fechar o app custa uma rolagem,
// contra 30-52 ms de quadro travado a cada passo.
static int gravarInterno(const char *nome, const char *conteudo, int leve) {
  // O Studio também salva sem o comparador. Só libere a remoção do PNG
  // anterior depois de persistir a receita nova e a entrada no diretório.
  if (nome && (receitaDeLote(nome) || !strcmp(nome, "estreia-21.txt"))) {
    const DadosGravacao item = {nome, conteudo ? conteudo : ""};
    return dados_gravar_lote(&item, 1);
  }
  char caminho[600];
  int lote = arquivoDeLote(nome);
  if (loteNomeTrava(nome) || !travarArquivo(nome, lote)) return 0;
  int ok = 0;
  if (dados_caminho(caminho, sizeof caminho, nome)) {
    // Progress must survive power loss, including the directory entry rename.
    if (lote) ok = recuperarLote() != LOTE_BLOQUEADO && gravarArquivoDeLote(caminho, conteudo);
    else {
      int duravel = !strcmp(nome, "progresso.txt") ||
                    !strcmp(nome, "skip-voto-fila.jsonl") ||
                    !strncmp(nome, "edremoto-", sizeof "edremoto-" - 1) ||
                    !strcmp(nome, "dvr-agenda.txt") ||
                    !strcmp(nome, "dvr-gravacoes.txt") ||
                    !strncmp(nome, "avatar-v1-", sizeof "avatar-v1-" - 1) ||
                    !strncmp(nome, "diario-u", sizeof "diario-u" - 1) ||
                    !strncmp(nome, "diario-pend-u", sizeof "diario-pend-u" - 1) ||
                    !strncmp(nome, "diario-del-", sizeof "diario-del-" - 1) ||
                    !strncmp(nome, "diario-delloc-", sizeof "diario-delloc-" - 1) ||
                    !strncmp(nome, "diario-rev-u", sizeof "diario-rev-u" - 1) ||
                    !strncmp(nome, "diario-revog-u", sizeof "diario-revog-u" - 1) ||
                    !strncmp(nome, "trakt-p", sizeof "trakt-p" - 1) ||
                    !strncmp(nome, "simkl-p", sizeof "simkl-p" - 1) ||
                    !strncmp(nome, "trakt-mig-p", sizeof "trakt-mig-p" - 1) ||
                    !strncmp(nome, "salvar-fila-remota", sizeof "salvar-fila-remota" - 1);
      ok = gravarAvulso(caminho, conteudo, duravel);
    }
    if (ok) dados_marcar_sujo(leve);
  }
  destravarArquivo(nome, lote);
  return ok;
}

int dados_gravar(const char *nome, const char *conteudo) {
  return gravarInterno(nome, conteudo, 0);
}

static int gravarDiario(const char *pend, const DadosGravacao *gravacoes,
                        const LoteArquivo *arq, int n) {
  char tmp[600];
  if (!dados_caminho(tmp, sizeof tmp, LOTE_TMP) || !loteApagar(tmp)) return 0;
  FILE *f = fopen(tmp, "wb");
  if (!f) return 0;
  int ok = 1;
  for (int i = 0; i < n && ok; i++)
    ok = fprintf(f, "%d %s\n", arq[i].tinhaOriginal, gravacoes[i].nome) > 0;
  if (!fecharTemporario(f, ok)) ok = 0;
  if (ok && rename(tmp, pend) == 0) return sincronizarDiretorio();
  loteApagar(tmp);
  return 0;
}

typedef struct {
  const DadosGravacao *gravacoes;
  int n;
} LoteGravacao;

static int gravarLoteArquivos(const LoteGravacao *lote) {
  const DadosGravacao *gravacoes = lote->gravacoes;
  int n = lote->n;
  if (recuperarLote() != LOTE_PRONTO) return 0;
  if (!n) return 1;
  int ok = 0, temDiario = 0;
  LoteArquivo *arq = calloc((size_t)n, sizeof *arq);
  if (!arq) return 0;
  char pend[600], done[600];
  if (!dados_caminho(pend, sizeof pend, LOTE_PEND) ||
      !dados_caminho(done, sizeof done, LOTE_DONE)) goto fim;
  for (int i = 0; i < n; i++) {
    if (!loteCaminhos(&arq[i], gravacoes[i].nome)) goto fim;
    for (int j = 0; j < i; j++)
      if (!strcmp(arq[j].caminho, arq[i].caminho)) goto fim;
    arq[i].tinhaOriginal = loteEstado(arq[i].caminho);
    if (arq[i].tinhaOriginal < 0 || loteEstado(arq[i].reserva) != 0 ||
        loteEstado(arq[i].tmp) < 0) goto fim;
  }
  if (!gravarDiario(pend, gravacoes, arq, n)) goto fim;
  temDiario = 1;
  for (int i = 0; i < n; i++) {
    if (!gravacoes[i].conteudo) continue;
    FILE *f = abrirTemporario(arq[i].tmp, gravacoes[i].conteudo);
    if (!f || !fecharTemporario(f, 1)) goto fim;
  }
  for (int i = 0; i < n; i++)
    if (arq[i].tinhaOriginal && rename(arq[i].caminho, arq[i].reserva) != 0) goto fim;
  // Nenhum destino novo pode ficar duravel antes das reservas dos originais.
  if (!sincronizarDiretorio()) goto fim;
  for (int i = 0; i < n; i++)
    if (gravacoes[i].conteudo && rename(arq[i].tmp, arq[i].caminho) != 0) goto fim;
  // O rename do diario e o ponto de commit. No Windows vale o rename com
  // substituicao do platform.h, inclusive ao restaurar uma reserva.
  if (!sincronizarDiretorio() || rename(pend, done) != 0) goto fim;
  ok = 1;
  if (!sincronizarDiretorio()) {
    temDiario = 0;  // Guarda o marcador e as reservas para a proxima recuperacao.
    dados_marcar_sujo(0);
  }

fim:
  if (temDiario && recuperarLote() != LOTE_PRONTO && ok) dados_marcar_sujo(0);
  free(arq);
  return ok;
}

static int gravarLoteTrancado(void *contexto) {
  NV_FS_TRAVAR();
  int ok = gravarLoteArquivos(contexto);
  NV_FS_LIBERAR();
  return ok;
}

int dados_gravar_lote(const DadosGravacao *gravacoes, int n) {
  if (n < 0 || (n && !gravacoes)) return 0;
  for (int i = 0; i < n; i++)
    if (!arquivoDeLote(gravacoes[i].nome)) return 0;
  LoteGravacao lote = { gravacoes, n };
  return dados_lote_executar(gravarLoteTrancado, &lote);
}

int dados_gravar_leve(const char *nome, const char *conteudo) {
  int ok = gravarInterno(nome, conteudo, 1);
#ifndef __EMSCRIPTEN__
  if (ok) espacoGravado(nome);
#endif
  return ok;
}

char *dados_ler_bytes_ate(const char *nome, size_t max, size_t *tam, DadosLerEstado *estado) {
  char caminho[600];
  char *buf = NULL;
  if (tam) *tam = 0;
  if (estado) *estado = DADOS_LER_ERRO;
  int lote = arquivoDeLote(nome);
  if (loteNomeTrava(nome) || !travarArquivo(nome, lote)) return NULL;
  if (!dados_caminho(caminho, sizeof caminho, nome)) goto fim;
  if (lote && recuperarLote() == LOTE_BLOQUEADO) goto fim;
  FILE *f = fopen(caminho, "rb");
  if (!f) {
    if (errno == ENOENT && estado) *estado = DADOS_LER_AUSENTE;
    goto fim;
  }
#ifdef NV_ANDROID
  if (nv_android_cache_name(nome)) nv_android_cache_touch(caminho);
#endif
  struct stat st;
  if (fstat(fileno(f), &st) == 0 && S_ISREG(st.st_mode) && fseek(f, 0, SEEK_END) == 0) {
    long n = ftell(f);
    if (n >= 0 && (uintmax_t)n <= max && (uintmax_t)n < SIZE_MAX && fseek(f, 0, SEEK_SET) == 0) {
      buf = malloc((size_t)n + 1);
      if (buf) {
        if (fread(buf, 1, (size_t)n, f) != (size_t)n || ferror(f)) {
          free(buf);
          buf = NULL;
        } else {
          buf[n] = 0;
          if (tam) *tam = (size_t)n;
          if (estado) *estado = DADOS_LER_OK;
        }
      }
    }
  }
  fclose(f);
fim:
  destravarArquivo(nome, lote);
  return buf;
}

char *dados_ler_bytes(const char *nome, size_t *tam, DadosLerEstado *estado) {
  return dados_ler_bytes_ate(nome, SIZE_MAX, tam, estado);
}

char *dados_ler_estado(const char *nome, DadosLerEstado *estado) {
  return dados_ler_bytes(nome, NULL, estado);
}

char *dados_ler(const char *nome) {
  return dados_ler_estado(nome, NULL);
}

int dados_apagar(const char *nome) {
  char caminho[600];
  int lote = arquivoDeLote(nome);
  if (loteNomeTrava(nome) || !travarArquivo(nome, lote)) return 0;
  int ok = dados_caminho(caminho, sizeof caminho, nome) &&
           (!lote || recuperarLote() != LOTE_BLOQUEADO) && remove(caminho) == 0;
  if (ok) dados_marcar_sujo(0);
  destravarArquivo(nome, lote);
  return ok;
}

// Semeadura UMA vez por pthread_once — nativo ate sob NV_UM_FIO, igual a
// clienteIdUmaVez — e bytes aleatorios por chamada vindos de ENTROPIA DO
// SISTEMA, nao de PRNG semeado. Sem nenhum estatico mutavel fora da once e do
// contador atomico, o primeiro UUID do worker de add-ons (clienteIdIniciar)
// pode correr com a chamada direta da tela de Diagnostico: o estatico semeado
// e o srand/rand globais corriam sem sincronizacao entre esses dois chamadores
// (regressao apontada na revisao r3 do Farol 10). O rand_r da correcao r4
// tinha defeito pior na glibc: rand_r(&s) so deriva 20 bits da semente de 32,
// entao o espaco total de UUIDs despencava para 2^20 e processos distintos
// repetiam IDs — os 122 bits agora vem de crypto.getRandomValues via EM_JS
// no WASM e de getrandom//dev/urandom no nativo, com splitmix64 de 64 bits
// so se toda fonte falhar.

// Um passo do finalizador do splitmix64 (plano B sem nenhuma fonte de
// entropia): 64 bits embaralhados por iteracao.
static unsigned long long uuidMistura(unsigned long long x) {
  x += 0x9e3779b97f4a7c15ULL;
  x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
  x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
  return x ^ (x >> 31);
}

static pthread_once_t uuidUmaVez = PTHREAD_ONCE_INIT;
// Semente do plano B, fixa por processo (relogio, PID e endereco colhidos
// UMA vez), e contador atomico. A entrada do splitmix64 e semente XOR
// contador — nunca uma soma de valores que variam: o x+contador da r5
// repetia a entrada quando o relogio recuava exatamente o passo do contador
// entre chamadas (regressao apontada na revisao r5 do Farol 10).
static unsigned long long uuidSemente;
static unsigned uuidChamadas;
static void uuidSemear(void) {
  struct timespec ts = {0, 0};
  unsigned long long s = 0x9e3779b97f4a7c15ULL;
  if (clock_gettime(CLOCK_REALTIME, &ts) == 0)
    s ^= (unsigned long long)ts.tv_sec * 1000000000ULL +
         (unsigned long long)ts.tv_nsec;
  s ^= (unsigned long long)time(NULL) * 0xbf58476d1ce4e5b9ULL;
  s ^= (unsigned long long)(size_t)getpid() << 17;
  s ^= (unsigned long long)(size_t)&uuidSemente;
  uuidSemente = uuidMistura(s);
}

#if !defined(__EMSCRIPTEN__) && !defined(_WIN32)
// fork() herda a semente, o estado da once e o contador: com as fontes
// nativas fora, pai e filho repetiam a mesma sequencia do plano B
// (regressao apontada na revisao r6 do Farol 10). O handler do filho roda
// quando so o fio do fork existe, entao a re-semeadura nao corre com
// ninguem e nao reabre a corrida que a pthread_once fecha (TSan). O
// contador segue: a semente nova mistura o PID do filho, entao nenhuma
// entrada do splitmix64 se repete entre os dois processos.
static void uuidSemearFilho(void) { uuidSemear(); }
#endif

static void uuidIniciar(void) {
  uuidSemear();
#if !defined(__EMSCRIPTEN__) && !defined(_WIN32)
  pthread_atfork(NULL, NULL, uuidSemearFilho);
#endif
}

#if defined(__EMSCRIPTEN__)
// crypto.getRandomValues com try/catch do lado do JS: se a API falta ou
// lanca, devolve 0 e a reserva de dados_uuid assume — a excecao nao
// atravessa a fronteira do WASM como atravessava pelo random_get sincrono
// do getentropy do SDK (regressao apontada na revisao r5 do Farol 10).
// A vista tem de ser um Uint8Array local: sob -pthread o HEAPU8 e um
// SharedArrayBuffer e o Chromium rejeita getRandomValues sobre ele com
// TypeError, o que derrubava tudo para a reserva no fio principal e no
// worker (regressao apontada na revisao r6 do Farol 10). Copia para o
// heap DEPOIS do preenchimento.
EM_JS(int, nv_uuid_crypto, (unsigned char *b, int n), {
  try {
    var c = globalThis.crypto;
    if (!c || !c.getRandomValues) return 0;
    var t = new Uint8Array(n);
    c.getRandomValues(t);
    HEAPU8.set(t, b);
    return 1;
  } catch (e) {
    return 0;
  }
});
#endif

// Enche b com n bytes de entropia do sistema; 0 se nenhuma fonte serviu.
static int uuidEntropia(unsigned char *b, size_t n) {
#if defined(__EMSCRIPTEN__)
  return nv_uuid_crypto(b, (int)n);
#elif defined(_WIN32)
  return BCryptGenRandom(NULL, b, (ULONG)n, BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0;
#else
  size_t lidos = 0;
#if defined(SYS_getrandom)
  // getrandom(2) cru, para nao depender da idade da libc nos alvos Tizen;
  // flag 1 (GRND_NONBLOCK): ENOSYS/EAGAIN em kernel velho ou arranque cedo
  // caem no /dev/urandom abaixo em vez de bloquear.
  while (lidos < n) {
    long r = syscall(SYS_getrandom, b + lidos, n - lidos, 1);
    if (r > 0) { lidos += (size_t)r; continue; }
    if (r < 0 && errno == EINTR) continue;
    break;
  }
  if (lidos == n) return 1;
  lidos = 0;
#endif
  {
    // O mesmo padrao de addons.c, admin.c, celular.c, jellyfin.c e plex.c,
    // mas com o fd mantido aberto entre chamadas: /dev/urandom e sem estado
    // e leituras concorrentes sao seguras, entao o open/close sincrono nao
    // volta a custar no fio de UI a cada UUID (ressalva da revisao r5 — so
    // a primeira chamada paga o open).
    // O_CLOEXEC: sem ele o fd sobrevivia a fork+exec e, se o numero fosse
    // fechado e reaproveitado (outro dispositivo, arquivo regular), cada
    // leitura devolia bytes que nao sao entropia e os UUIDs saiam repetidos
    // (regressao apontada na revisao r6 do Farol 10). Antes de ler, o fstat
    // confere que o fd continua sendo o char device que abrimos (st_rdev de
    // /dev/urandom); se nao bater, reabre uma vez e depois cai na reserva.
    // Nunca se fecha o fd cacheado: um numero invalido ja pode ser de outro.
    static int fdUrandom = -1;
    static dev_t fdUrandomRdev;
    int tentativa;
    for (tentativa = 0; tentativa < 2 && lidos < n; ++tentativa) {
      int f = __atomic_load_n(&fdUrandom, __ATOMIC_ACQUIRE);
      if (f < 0) {
        struct stat st;
        int esperado = -1;
        int novo = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
        if (novo < 0) return 0;
        if (fstat(novo, &st) != 0 || !S_ISCHR(st.st_mode)) {
          close(novo);
          return 0;
        }
        fdUrandomRdev = st.st_rdev;
        if (__atomic_compare_exchange_n(&fdUrandom, &esperado, novo, 0,
                                        __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
          f = novo;
        } else {
          close(novo);
          f = esperado;
        }
      }
      {
        struct stat st;
        if (fstat(f, &st) != 0 || !S_ISCHR(st.st_mode) ||
            st.st_rdev != fdUrandomRdev) {
          int esperado = f;
          __atomic_compare_exchange_n(&fdUrandom, &esperado, -1, 0,
                                      __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
          continue;
        }
      }
      while (lidos < n) {
        ssize_t r = read(f, b + lidos, n - lidos);
        if (r > 0) { lidos += (size_t)r; continue; }
        if (r < 0 && errno == EINTR) continue;
        break;
      }
    }
  }
  return lidos == n;
#endif
}

static void uuidBits(unsigned char *b, size_t n) {
  pthread_once(&uuidUmaVez, uuidIniciar);
  if (uuidEntropia(b, n)) return;
  // O contador garante uma entrada distinta do splitmix64 para cada bloco.
  while (n) {
    unsigned long long v = uuidMistura(
        uuidSemente ^ (unsigned long long)__atomic_add_fetch(&uuidChamadas, 1, __ATOMIC_RELAXED));
    size_t bloco = n < sizeof v ? n : sizeof v;
    memcpy(b, &v, bloco);
    b += bloco;
    n -= bloco;
  }
}

void dados_uuid(char *dst, unsigned tam) {
  static const char *hex = "0123456789abcdef";
  unsigned char b[16];
  unsigned n = 0;
  int i;
  if (tam < 37) { if (tam) dst[0] = 0; return; }
  uuidBits(b, sizeof b);
  b[6] = (unsigned char)((b[6] & 0x0f) | 0x40);   // versao 4
  b[8] = (unsigned char)((b[8] & 0x3f) | 0x80);   // variante 10xx
  for (i = 0; i < 36; i++) {
    if (i == 8 || i == 13 || i == 18 || i == 23) { dst[i] = '-'; continue; }
    dst[i] = hex[(n & 1) ? b[n >> 1] & 15 : b[n >> 1] >> 4];
    n++;
  }
  dst[36] = 0;
}

const char *dados_aparelho_id(void) {
  static char id[64];
  if (id[0]) return id;
  const char *raw = getenv("NUVIO_DEVICE_ID");
  char hardware[128] = "";
#if !defined(__EMSCRIPTEN__) && !defined(_WIN32)
  if (!raw || !*raw) {
    // Native TV network interfaces survive uninstall. Prefer wired over Wi-Fi;
    // enumerate interfaces, not currently connected routes.
    struct ifaddrs *list = NULL;
    char best[64] = "";
    if (!getifaddrs(&list)) {
      for (struct ifaddrs *p = list; p; p = p->ifa_next) {
        if (!p->ifa_addr || !p->ifa_name || !strncmp(p->ifa_name, "lo", 2)) continue;
        const unsigned char *mac = NULL;
#ifdef __APPLE__
        if (p->ifa_addr->sa_family == AF_LINK) {
          struct sockaddr_dl *a = (struct sockaddr_dl *)p->ifa_addr;
          if (a->sdl_alen == 6) mac = (const unsigned char *)LLADDR(a);
        }
#else
        if (p->ifa_addr->sa_family == AF_PACKET) {
          struct sockaddr_ll *a = (struct sockaddr_ll *)p->ifa_addr;
          if (a->sll_halen == 6) mac = a->sll_addr;
        }
#endif
        if (!mac || !(mac[0] | mac[1] | mac[2] | mac[3] | mac[4] | mac[5])) continue;
        if (!best[0] || strcmp(p->ifa_name, best) < 0) {
          snprintf(best, sizeof best, "%s", p->ifa_name);
          snprintf(hardware, sizeof hardware, "%02x%02x%02x%02x%02x%02x",
                   mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
        }
      }
      freeifaddrs(list);
    }
    raw = hardware;
  }
#else
  (void)hardware;
#endif
  if (!raw || !*raw) return "";
  // Opaque identifier, never upload/log the raw DUID, Android ID or MAC.
  unsigned long long h = 1469598103934665603ULL;
  for (; *raw; raw++) { h ^= (unsigned char)*raw; h *= 1099511628211ULL; }
  snprintf(id, sizeof id, "device-%016llx", h);
  return id;
}

// Inicializacao preguicosa e unica: o primeiro chamador le ou gera o ID e
// grava cliente.txt; os demais esperam na once e leem o buffer ja publicado.
// pthread_once nunca e impersonado pelo fio1 (ferramenta mantem nativo), entao
// funciona igual no VIDAA de um fio e nos alvos com pthread de verdade.
static pthread_once_t clienteIdUmaVez = PTHREAD_ONCE_INIT;

static void clienteIdIniciar(void) {
  DadosLerEstado estado;
  char *lido = dados_ler_estado("cliente.txt", &estado);
  if (lido) {
    char *fim = lido + strlen(lido);
    while (fim > lido && (fim[-1] == '\n' || fim[-1] == '\r' || fim[-1] == ' ')) *--fim = 0;
    if (lido[0]) snprintf(clienteId, sizeof clienteId, "%s", lido);
    free(lido);
    if (clienteId[0]) return;
  }

  // Formato de UUID v4 porque e o que o servidor recebe do Android e do web; a
  // aleatoriedade nao precisa ser criptografica — este numero identifica um
  // aparelho para nao ecoar a propria escrita, nao protege nada.
  dados_uuid(clienteId, sizeof clienteId);
  if (estado == DADOS_LER_ERRO) return;

  { char linha[sizeof clienteId + 2];
    snprintf(linha, sizeof linha, "%s\n", clienteId);
    dados_gravar("cliente.txt", linha); }
}

const char *dados_cliente_id(void) {
  pthread_once(&clienteIdUmaVez, clienteIdIniciar);
  return clienteId;
}

int dados_despedida_ler(void) {
#ifdef __EMSCRIPTEN__
  // Le e apaga na mesma chamada: a despedida vale para UMA sessao, a anterior.
  // Esta, se cair, tem de encontrar a chave vazia.
  int r = EM_ASM_INT({
    try {
      var v = localStorage.getItem("nv-despedida") || "";
      localStorage.removeItem("nv-despedida");
      return v === "fim" ? 1 : v === "oculto" ? 2 : 0;
    } catch (e) { return 0; }
  });
  nv_despedida_armar();
  return r;
#elif defined(NV_ANDROID) || defined(NV_TPK)
  // ANDROID: mesmo papel do localStorage do Tizen, em arquivo. Quem escreve
  // "oculto" e o NuvioActivity no onStop (Home, outro app, TV desligada: o
  // Android mata o processo depois, sem saida limpa) e apaga no onStart. Sem
  // isto toda volta pelo Home contava como queda e o modo seguro desfazia os
  // ajustes em prova (TCL Smart TV Pro, 30/09/2026).
  // .tpk (Samsung nativo): quem escreve "oculto" e tpkdesp.c, pelas linhas do
  // host (janela escondida, pause, terminate) e por Exit/PowerOff.
  char *v = dados_ler("despedida.txt");
  int r = 0;
  if (v) { r = !strncmp(v, "fim", 3) ? 1 : !strncmp(v, "oculto", 6) ? 2 : 0; free(v); }
  dados_apagar("despedida.txt");
  return r;
#else
  return 0;
#endif
}

void dados_despedida_fim(void) {
#ifdef __EMSCRIPTEN__
  EM_ASM({ try { localStorage.setItem("nv-despedida", "fim"); } catch (e) {} });
#elif defined(NV_ANDROID) || defined(NV_TPK)
  dados_gravar("despedida.txt", "fim\n");
#endif
}

void dados_descarregar_e_sair(void) {
#ifdef __EMSCRIPTEN__
  if (idbfsMontado) { nv_idbfs_descarregar_e_sair((int *)&fsOcupado); return; }
  EM_ASM({
    try { if (Module.nvSair) Module.nvSair(); else tizen.application.getCurrentApplication().exit(); } catch (e) {}
  });
#endif
}

int dados_persistente(void) {
#ifdef __EMSCRIPTEN__
  return idbfsMontado;
#else
  return dir[0] != 0;
#endif
}

#include "espaco.inc"
