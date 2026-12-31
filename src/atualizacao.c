// Cartao de ATUALIZACAO — "saiu a 1.0.54, e isto e o que mudou".
//
// POR QUE EXISTE: o app se instala a mao (.ipk pelo Homebrew Channel, .wgt
// assinado pelo proprio usuario) e nao ha loja que avise. Quem instalou a
// 1.0.50 continua nela ate ler o GitHub por conta propria — e os relatos de
// defeito ja corrigido ("still doing the same thing") sao em parte isso.
//
// DE ONDE VEM: a release mais recente do repositorio, pela API publica do
// GitHub (60 consultas por hora por IP sem token — uma por abertura do app
// nao chega perto). `tag_name` diz a versao, `body` sao as notas em Markdown.
// As notas sao mostradas como texto: titulos "##" viram linhas de secao,
// "- **x**" vira "• x", o resto da marcacao cai. A secao "## Notes" (como
// instalar) e o que vem depois dela nao entram: e boilerplate de toda release.
//
// UMA VEZ POR VERSAO: o arquivo-marca guarda a tag mostrada. Nova release,
// nova tag, novo cartao; a mesma nao volta.
//
// O irmao e novidades.c: mesmo cartao central, mesma regra de fechamento.
#include "horafmt.h"
#include "app_id.h"
#include "atualizacao.h"
#include "tick32.h"
#include "ilha.h"
#include "dados.h"
#include "rede.h"
#include "gfx.h"
#include "text.h"
#include "anim.h"
#include "layout.h"
#include "idioma.h"
#include "ajustes.h"
#include "ponteiro.h"
#include "rolagemtoque.h"
#include "idiomacod.h"
#include "plrui.h"
#include "qr.h"
#include "modal21.h"
#include "modal21_topo.h"
#ifdef NV_ANDROID
#include "android.h"
#include <sys/stat.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#ifndef NV_VERSAO
#define NV_VERSAO "dev"
#endif

// ===================== AUTO-ATUALIZACAO DO .tpk (SO NV_TPK) =====================
// Numa TV Samsung o Nuvio nativo E a libnuvio.so (UI, catalogo, player, sync); o
// host .NET quase nunca muda. Este bloco deixa o app se atualizar SEM o usuario
// reinstalar o .tpk: quando a release anexa uma libnuvio.so mais nova para esta
// ABI, baixamos por HTTPS, CONFERIMOS o sha256 e so entao ENCENAMOS o arquivo em
// data/ (staging). O host, no proximo arranque, memfd-carrega a .so encenada em
// vez da empacotada (Program.cs / Program40.cs).
//
// SEGURANCA: isto carrega CODIGO NATIVO REMOTO. A unica barreira e o sha256, e
// ele vem do MESMO lugar da checagem de versao — o campo `digest` do anexo no
// JSON da release do GitHub, por HTTPS (AT_URL). E o mesmo campo ja usado para o
// ipkHash da LG. Nunca carregamos em processo aqui: so encenamos; quem carrega
// e o host, no proximo arranque, e so depois de reconferir o hash do arquivo
// encenado. Em QUALQUER duvida o host apaga o staging e volta para a empacotada.
// No Android o mesmo SHA-256 confere o APK baixado (auto-atualizacao do .apk).
#if defined(NV_TPK) || defined(NV_ANDROID)
#include <stdint.h>
#include <unistd.h>
#include <strings.h>

// SHA-256 compacto (FIPS 180-4). So para conferir o anexo baixado; nao ha
// sha256 alcancavel sob NV_TPK (a libcrypto do aparelho nao e garantida).
typedef struct { uint32_t h[8]; uint64_t n; unsigned char b[64]; size_t k; } At_Sha;
static void at_sha_bloco(At_Sha *s, const unsigned char *p) {
  static const uint32_t K[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
  uint32_t w[64], a,b,c,d,e,f,g,h; int i;
  for (i = 0; i < 16; i++)
    w[i] = (uint32_t)p[i*4]<<24 | (uint32_t)p[i*4+1]<<16 | (uint32_t)p[i*4+2]<<8 | p[i*4+3];
  for (i = 16; i < 64; i++) {
    uint32_t s0 = (w[i-15]>>7|w[i-15]<<25) ^ (w[i-15]>>18|w[i-15]<<14) ^ (w[i-15]>>3);
    uint32_t s1 = (w[i-2]>>17|w[i-2]<<15) ^ (w[i-2]>>19|w[i-2]<<13) ^ (w[i-2]>>10);
    w[i] = w[i-16] + s0 + w[i-7] + s1;
  }
  a=s->h[0];b=s->h[1];c=s->h[2];d=s->h[3];e=s->h[4];f=s->h[5];g=s->h[6];h=s->h[7];
  for (i = 0; i < 64; i++) {
    uint32_t S1 = (e>>6|e<<26) ^ (e>>11|e<<21) ^ (e>>25|e<<7);
    uint32_t ch = (e&f) ^ (~e&g);
    uint32_t t1 = h + S1 + ch + K[i] + w[i];
    uint32_t S0 = (a>>2|a<<30) ^ (a>>13|a<<19) ^ (a>>22|a<<10);
    uint32_t maj = (a&b) ^ (a&c) ^ (b&c);
    uint32_t t2 = S0 + maj;
    h=g;g=f;f=e;e=d+t1;d=c;c=b;b=a;a=t1+t2;
  }
  s->h[0]+=a;s->h[1]+=b;s->h[2]+=c;s->h[3]+=d;s->h[4]+=e;s->h[5]+=f;s->h[6]+=g;s->h[7]+=h;
}
static void at_sha_init(At_Sha *s) {
  s->h[0]=0x6a09e667;s->h[1]=0xbb67ae85;s->h[2]=0x3c6ef372;s->h[3]=0xa54ff53a;
  s->h[4]=0x510e527f;s->h[5]=0x9b05688c;s->h[6]=0x1f83d9ab;s->h[7]=0x5be0cd19;
  s->n=0;s->k=0;
}
static void at_sha_up(At_Sha *s, const unsigned char *p, size_t n) {
  s->n += (uint64_t)n * 8;
  while (n) {
    size_t take = 64 - s->k; if (take > n) take = n;
    memcpy(s->b + s->k, p, take); s->k += take; p += take; n -= take;
    if (s->k == 64) { at_sha_bloco(s, s->b); s->k = 0; }
  }
}
static void at_sha_fim(At_Sha *s, char *hex65) {
  unsigned char len[8]; int i;
  uint64_t bits = s->n;
  unsigned char um = 0x80;
  for (i = 0; i < 8; i++) len[7-i] = (unsigned char)(bits >> (i*8));
  at_sha_up(s, &um, 1);
  while (s->k != 56) { unsigned char z = 0; at_sha_up(s, &z, 1); }
  at_sha_up(s, len, 8);
  for (i = 0; i < 8; i++)
    snprintf(hex65 + i*8, 9, "%08x", s->h[i]);
}
// sha256 hex de um buffer inteiro em memoria -> hex65 (64 chars + NUL).
static void at_sha256_hex(const unsigned char *buf, size_t n, char *hex65) {
  At_Sha s; at_sha_init(&s); at_sha_up(&s, buf, n); at_sha_fim(&s, hex65);
}
#endif

#define AT_URL   "https://api.github.com/repos/iqui27/nuvio-native-legacy/releases/latest"
#define AT_ARQ   "atualizacao-vista.txt"
#define AT_PAGINA "https://github.com/iqui27/nuvio-native-legacy/releases"
#define AT_APPID  NV_APP_ID
#define AT_LUNA_PUB "/usr/bin/luna-send-pub"
#define AT_LOG_INST "/tmp/nuvio-instalar.log"
#define AT_HB_DIR   "/media/developer/apps/usr/palm/applications/org.webosbrew.hbchannel"

// AGENDA DA RECONSULTA (ver atualizacao_agenda_vence).
#ifndef AT_INTERVALO_S
#define AT_INTERVALO_S        (6L * 3600L)   // ~6 h entre consultas que responderam
#endif
#define AT_REPETIR_FALHA_S    (30L * 60L)    // sem resposta: tenta de novo em 30 min
#define AT_MIN_ENTRE_MS       (10u * 60u * 1000u)  // nunca duas em menos de 10 min
#define AT_ESPERA_RETOMAR_MS  (45u * 1000u)  // depois de voltar do segundo plano

// O CARTAO E A ILHA DO RELOGIO CRESCIDA (Glass UI v2, mockup ajustes-v2
// "v2-upd-*", aprovado em 03/10): 1300 x 1008, ancorado no canto da pilula
// (cresce para a esquerda com o relogio a direita), raio 40, veu de 45%, miolo
// a 90% no vidro e #15161A no solido. Medidas do mockup em AT_*.
#define AT_PADX       MODAL21_FOLHA_PADX
#define AT_PADY       MODAL21_FOLHA_PADY
#define AT_LINHAS_MAX 48
#define AT_LEADING    35.0f   // weRF0: 27 da linha + 8
#define AT_PASSO      (AT_LEADING * 3.0f)
#define AT_ITEM_LINHAS 8
#define AT_CROSSFADE_MS 160.0f

static SDL_mutex *mtx;
static SDL_Thread *fio;
static int pronto, aberto;
// RECONSULTA (pedido do dono, 01/10/2026: "o aviso so aparece se fechar o app
// totalmente"). Antes a consulta era UMA por processo (`disparado`), e webOS,
// Tizen e Android guardam o app suspenso por dias: a release saia e a TV nunca
// perguntava de novo. Agora atualizacao_verificar() e chamada a cada quadro da
// home e quem decide se ja e hora e atualizacao_agenda_vence() (pura, testada
// em tests/atualizacao_agenda.c).
//
// emCurso: um fio de consulta vivo (nunca dois). consultas: quantas terminaram.
// ultRel/ultTk: relogio de parede (time) e SDL_GetTicks do INICIO da ultima.
// O de parede e o que enxerga a TV dormindo (o monotonico pode parar no
// suspend); o monotonico segura a rajada quando o de parede salta (NTP
// acertando a hora logo depois do boot). naoAntesTk: depois de voltar do
// segundo plano espera um pouco, para nao disputar a rede com o resto do app
// que tambem acorda. ultFalhou: a ultima nao teve resposta (tenta mais cedo).
static int emCurso, disparos, consultas, ultFalhou;
static long ultRel;
static Uint32 ultTk, naoAntesTk;
// GERACAO: sobe a cada consulta que traz uma tag nova diferente da conhecida.
// O cartao automatico abre uma vez por geracao (antes: `mostrado`, uma vez por
// processo) e, dentro dela, a marca AT_ARQ continua dizendo "essa ja foi vista".
static int geracao, geracaoVista = -1;
// O botao dos Ajustes (atualizacao_procurar_agora): o que a ultima consulta
// respondeu, e se a pessoa pediu para abrir o cartao quando ela chegar.
static int busca = ATUALIZACAO_BUSCA_NADA, manualPendente, manualAchou;
// A FORMA (atualizacao_atualizar): cartaoT vai de 0 (a pilula da ilha) a 1 (o
// cartao) na mola subamortecida; `origem` e a pilula de onde ele nasceu e para
// onde volta (ilha_rect). conteudoA e o texto, que entra AT_CONTEUDO_MS depois.
static Modal21P5 atP5;
static int testePodeAgir;
static int estVisualAnt = -1;
static float crossfadeMs = (float)AT_CROSSFADE_MS;
// "Atualizar o aplicativo" nos Ajustes: a ilha mostra a consulta e a resposta
// (mockup v2-upd-procurando / v2-upd-em-dia). So a pedida, nunca a da agenda.
static int manualIlha;
static char tagNova[32];          // "1.0.54", vazio se nao ha nada mais novo
static char notas[6144];          // texto ja limpo, linhas separadas por \n
// URL do .ipk da release. Vazia quando a release nao anexou um (ou quando este
// alvo nao sabe instalar, e ai nem se procura).
static char ipkUrl[512];
static char ipkHash[80];          // sha256 em hex; vazio quando a release nao diz
#ifdef NV_TPK
// Anexo libnuvio.so desta ABI (auto-atualizacao do .tpk). soUrl/soHash vem do
// JSON da release; soVer e a tag (== tagNova) que essa .so entrega.
static char soUrl[512];
static char soHash[80];
static char soVer[32];
#endif
#ifdef NV_ANDROID
// Anexo "Nuvio-<versao>-android.apk" da release (auto-atualizacao no Android).
// apkPerm: o sistema pediu a permissao de instalar apps desta fonte; o cartao
// avisa e deixa tentar de novo.
static char apkUrl[512];
static char apkHash[80];
static char apkVer[32];
static int  apkPerm;
#endif

// INSTALAR DE DENTRO DO APP so existe no webOS, e a razao e de plataforma:
// aqui o app roda como ROOT (webosbrew) e alcanca o luna-send, que e quem fala
// com o appInstallService. No Tizen o .wgt vive num runtime de navegador
// isolado, sem API para instalar widget — la o cartao continua sendo so o
// aviso. No Mac nao ha o que instalar.
//
// A CAPTURA PRECISA DO CASO DA LG RODANDO NO MAC. Este cartao so existe quando
// ha versao nova, e o ramo com botoes e barra so existe onde ha instalador —
// ou seja, fotografa-lo de verdade exigiria segurar uma release, uma TV e o
// Homebrew Channel ao mesmo tempo. NV_AT_INSTALA e o unico jeito de o harness
// alcancar esse ramo; ele NAO e definido por nenhum build de produto (ver
// tools/env.sh e tools/arm.sh), so por tests/atualizacao_shot.sh.
#if defined(NV_AT_INSTALA)
#define AT_INSTALA NV_AT_INSTALA
#elif !defined(__EMSCRIPTEN__) && !defined(__APPLE__) && !defined(NV_LINUX_DESKTOP) && !defined(NV_TPK) && !defined(NV_ANDROID)
#define AT_INSTALA 1
#else
#define AT_INSTALA 0
#endif

enum { AT_PARADO = 0, AT_BAIXANDO, AT_INSTALANDO, AT_PRONTO, AT_FALHOU };
// Quanto o instalador ja andou (0..100) e em que passo ele esta. Os dois saem
// do log do proprio servico, que publica `progress` e `statusText` a cada
// volta — sem isso a tela ficaria com uma frase parada por dois minutos, que e
// exatamente o tempo em que a pessoa acha que travou.
static float instPct;
static char  instPasso[48];
static int estado;
// .so nova ENCENADA nesta sessao (so NV_TPK). O host escolhe a lib no arranque
// de um processo NOVO, e na Samsung "sair" nem sempre acaba o processo: a TV o
// guarda e a reabertura retoma o antigo (#184, S90D Tizen 9: cinco arranques
// seguidos na 1.5.4 com a 1.6.0 ja encenada). Por isso o cartao oferece
// "Reiniciar agora", que encerra o app de verdade (SDL_QUIT -> fim do main ->
// o host sai e a vigia dele forca o _exit).
static int soEncenada;
static int foco;                  // U1/U4: 0 = "Depois", 1 = acao; U5: 0 = "Tentar de novo"
static int anexoMb;               // Tamanho arredondado em MB do anexo da release (0 = desconhecido).
// ROLAGEM DAS NOTAS. Relato de mackojanko (Samsung Tizen 6.0, 1.4.5): "quando
// o aviso aparece nao consigo descer e nao vejo o botao de atualizar". As
// notas da 1.4.4 e da 1.4.5 sao longas, e o laco de desenho so parava de COMECAR itens perto do
// rodape — o ultimo item, com ate 3 linhas, descia por cima dos botoes (e, no
// Tizen, por cima do endereco e do "OK para fechar"), e cima/baixo nao faziam
// nada. Agora o rodape e fixo, as notas ficam recortadas na area de cima e
// cima/baixo rolam essa area. `rolarAlvo` e para onde o controle mandou,
// `rolar` e onde o desenho esta (anda ate o alvo); `notasH` e a altura do texto
// inteiro medida no quadro anterior e `vistaH` a da janela visivel.
static float rolar, rolarAlvo, notasH, vistaH;
#ifdef NV_TOUCH_UI
static ToqueRolagem toqueNotas;
#endif
static SDL_Thread *fioInst;

const char *atualizacao_nova(void) { return tagNova; }

int atualizacao_aberta(void) { return aberto; }

// "1.0.54" > "1.0.53"? Compara numero a numero; o que nao e numero vale 0.
static int maisNova(const char *a, const char *b) {
  while (*a || *b) {
    long na = strtol(a, (char **)&a, 10), nb = strtol(b, (char **)&b, 10);
    if (na != nb) return na > nb;
    if (*a == '.') a++;
    if (*b == '.') b++;
    if (!*a && !*b) break;
    if ((*a && *a != '.' && (*a < '0' || *a > '9')) ||
        (*b && *b != '.' && (*b < '0' || *b > '9'))) break;
  }
  return 0;
}

// Copia o valor da string JSON `chave` decodificando escapes de verdade —
// js_texto troca \n por espaco, e aqui a QUEBRA DE LINHA e a estrutura das
// notas. \uXXXX vira espaco (emoji nas notas nao merece decodificador UTF-16).
static int textoJson(const char *corpo, const char *chave, char *dst, size_t tam) {
  char busca[64];
  const char *p;
  size_t k = 0;
  snprintf(busca, sizeof busca, "\"%s\":", chave);
  p = strstr(corpo, busca);
  if (!p) return 0;
  p += strlen(busca);
  while (*p == ' ') p++;
  if (*p != '"') return 0;
  p++;
  while (*p && *p != '"' && k + 1 < tam) {
    if (*p == '\\') {
      p++;
      if (*p == 'n') dst[k++] = '\n';
      else if (*p == 'r' || *p == 't') { /* nada */ }
      else if (*p == 'u') { int q; dst[k++] = ' '; for (q = 0; q < 4 && p[1]; q++) p++; }
      else if (*p) dst[k++] = *p;
      if (*p) p++;
      continue;
    }
    dst[k++] = *p++;
  }
  dst[k] = 0;
  return 1;
}

// O .ipk DENTRO DE assets[]. textoJson acha a PRIMEIRA ocorrencia de uma chave
// e serve para "tag_name"/"body", que sao da raiz; aqui a chave se repete uma
// vez por anexo (o .ipk e o .wgt) e o que decide e o SUFIXO. Por isso o laco:
// varre todas as ocorrencias e fica com a que termina em ".ipk".
// SUFIXO DO ANEXO QUE ESTA BUILD DEVE BAIXAR.
//
// Desde a v1.1.0 a release traz DOIS .ipk — o normal e o "-highcache", que so
// muda o teto de textura (NV_TEX_MB_FIXO). O id do pacote e a versao sao
// IGUAIS nos dois, entao instalar um por cima do outro troca a variante sem
// dizer nada.
//
// E era isso que acontecia: acharIpk devolvia o PRIMEIRO anexo terminado em
// ".ipk", e o GitHub lista em ordem alfabetica, onde "_arm-highcache.ipk" vem
// antes de "_arm.ipk" ('-' e menor que '.'). Ou seja, "Atualizar agora"
// instalava a highcache em TODA LG, inclusive em quem nunca a escolheu.
//
// DOIS NOMES POR VARIANTE, desde 20/09/2026. As releases 1.3.1 e 1.3.2 subiram
// os anexos como "NuvioTV-1.3.N-webos.ipk" / "-webos-highcache.ipk" — nome
// mais legivel, mas "-webos.ipk" nao termina em "_arm.ipk", entao toda LG
// normal ficou SEM o botao "Atualizar agora" por duas versoes (a highcache
// nao sentiu: "-webos-highcache.ipk" ainda termina em "-highcache.ipk"). A
// 1.3.3 volta ao nome de contrato, e este codigo passa a aceitar os dois para
// o proximo nome bonito nao quebrar de novo. A regra que nao muda: a normal
// NUNCA casa com um nome que tenha "highcache".
//
// APOSENTADA NA 2.0.5. A build de cache grande (NV_TEX_MB_FIXO) tambem pega o
// .ipk NORMAL: a 2.0.5 e a ultima highcache, e quem a instalou sai dela no
// proximo "Atualizar agora". O teto de 300 MB vem da Ajustes > Memória para
// imagens (migracao unica em ajustes.c). A highcache continua sendo empacotada
// na 2.0.5 so para essa migracao chegar a quem a usa.
#define AT_SUFIXO "_arm.ipk"
#define AT_SUFIXO2 "-webos.ipk"

static int terminaEm(const char *s, size_t n, const char *sufixo) {
  size_t k = strlen(sufixo);
  if (n >= k && !strncmp(s + n - k, sufixo, k)) return 1;
  k = strlen(AT_SUFIXO2);
  return n >= k && !strncmp(s + n - k, AT_SUFIXO2, k);
}

// ---- O que se aceita do JSON da release --------------------------------------
// O JSON traz a URL e o sha256 do que sera instalado como codigo. Dois freios,
// alem do TLS verificado em baixarJsonSeguro: a URL tem de ser a de anexo de
// release deste repositorio (nenhum outro host, nenhum caractere de shell), e o
// hash tem de ser sha256 hex.
#define AT_DL_PREFIXO "https://github.com/iqui27/nuvio-native-legacy/releases/download/"
static int urlOficial(const char *u, size_t n) {
  size_t k = strlen(AT_DL_PREFIXO), i;
  if (n <= k || strncmp(u, AT_DL_PREFIXO, k)) return 0;
  for (i = k; i < n; i++) {
    unsigned char c = (unsigned char)u[i];
    if (!(isalnum(c) || c == '.' || c == '_' || c == '-' || c == '+' || c == '/' || c == '%' || c == '~')) return 0;
  }
  for (i = k; i + 1 < n; i++) if (u[i] == '.' && u[i + 1] == '.') return 0;
  return 1;
}
static int hashHexValido(const char *h) {
  size_t i;
  if (!h || strlen(h) != 64) return 0;
  for (i = 0; i < 64; i++) if (!isxdigit((unsigned char)h[i])) return 0;
  return 1;
}

// A consulta do JSON da release com TLS VERIFICADO (rede_pedir). O caminho
// generico (rede_baixar) nao verifica o certificado, e um JSON forjado vira
// download de codigo. So o JSON precisa disso: o binario e conferido pelo sha256
// vindo dele. No navegador (.wgt) o TLS e sempre do navegador; no Android, sem
// libcurl, o caminho Java tambem verifica.
static char *baixarJsonSeguro(const char *url, int segundos) {
#ifdef __EMSCRIPTEN__
  return rede_baixar(url, segundos);
#else
  RedePedido p;
  RedeResposta r;
  char *out = NULL;
  memset(&p, 0, sizeof p);
  p.url = url;
  p.prazo_ms = (unsigned)segundos * 1000u;
  p.max_bytes = 2u * 1024u * 1024u;
  p.seguir = 1;
  if (rede_pedir(&p, &r) && r.status >= 200 && r.status < 300 && r.corpo && r.n_corpo) {
    out = (char *)malloc(r.n_corpo + 1);
    if (out) { memcpy(out, r.corpo, r.n_corpo); out[r.n_corpo] = 0; }
  }
#ifdef NV_ANDROID
  if (!out && r.erro == REDE_INDISPONIVEL) { rede_resposta_limpar(&r); return rede_baixar(url, segundos); }
#endif
  rede_resposta_limpar(&r);
  return out;
#endif
}

// O sha256 hex do anexo cuja browser_download_url comeca em `ini`. O digest
// tem de ser do PROPRIO OBJETO JSON do anexo — a busca antiga pegava a ultima
// ocorrência de "digest": desde o comeco do corpo ate a URL, e um anexo sem
// digest herdava o do anexo ANTERIOR (o .ipk ficava com o sha256 do .wgt e o
// instalador conferia contra o hash errado). A delimitacao rastreia `{`/`}`
// fora de string: no `ini` o objeto aberto mais interno e o do anexo que tem
// a URL, e so a chave "digest" DO NIVEL DELE conta — uma dentro de objeto
// aninhado (uploader) ou dentro de string nao e o digest do arquivo. Escreve
// "" quando o anexo nao tem digest proprio ou quando nao da para delimitar.
static int objetoAnexoDe(const char *corpo, const char *ini, const char **objOut, const char **fimOut) {
  const char *pilha[32], *p, *fim = NULL;
  char tipos[32];
  int topo = 0, extra = 0, emStr = 0, iObj;
  if (!corpo || !ini || ini <= corpo || !objOut || !fimOut) return 0;
  for (p = corpo; p < ini && *p; p++) {
    char c = *p;
    if (emStr) {
      if (c == '\\' && p + 1 < ini) p++;
      else if (c == '"') emStr = 0;
      continue;
    }
    if (c == '"') emStr = 1;
    else if (c == '{' || c == '[') {
      if (topo < 32) { pilha[topo] = p; tipos[topo] = c; topo++; }
      else extra++;
    } else if (c == '}' || c == ']') {
      if (extra) extra--;
      else if (topo) topo--;
    }
  }
  if (extra) return 0;
  for (iObj = topo - 1; iObj >= 0 && tipos[iObj] != '{'; iObj--) {}
  if (iObj < 0) return 0;
  for (; *p; p++) {
    char c = *p;
    if (emStr) {
      if (c == '\\' && p[1]) p++;
      else if (c == '"') emStr = 0;
      continue;
    }
    if (c == '"') emStr = 1;
    else if (c == '{' || c == '[') {
      if (topo < 32) { pilha[topo] = p; tipos[topo] = c; topo++; }
      else extra++;
    } else if (c == '}' || c == ']') {
      if (extra) extra--;
      else if (topo > iObj + 1) topo--;
      else { fim = p; break; }
    }
  }
  if (!fim) return 0;
  *objOut = pilha[iObj];
  *fimOut = fim;
  return 1;
}

static const char *campoAnexoDe(const char *obj, const char *fim, const char *chaveAspas) {
  const char *p, *res = NULL;
  size_t klen = strlen(chaveAspas);
  int prof = 0, emStr = 0;
  for (p = obj; p < fim; p++) {
    char c = *p;
    if (emStr) {
      if (c == '\\' && p + 1 < fim) p++;
      else if (c == '"') emStr = 0;
      continue;
    }
    if (c == '"') {
      emStr = 1;
      if (prof == 1 && (size_t)(fim - p) > klen + 1 && !memcmp(p + 1, chaveAspas, klen)) {
        const char *t = p + 1 + klen;
        while (t < fim && (*t == ' ' || *t == '\t' || *t == '\r' || *t == '\n')) t++;
        if (t < fim && *t == ':') res = t + 1;
      }
      continue;
    }
    if (c == '{' || c == '[') prof++;
    else if (c == '}' || c == ']') prof--;
  }
  return res;
}

static void hashAntesDe(const char *corpo, const char *ini, char *hash, size_t tamHash) {
  const char *obj = NULL, *fim = NULL, *d;
  if (!hash || !tamHash) return;
  hash[0] = 0;
  if (!objetoAnexoDe(corpo, ini, &obj, &fim)) return;
  d = campoAnexoDe(obj, fim, "digest\"");
  if (!d) return;
  while (d < fim && (*d == ' ' || *d == '\t' || *d == '\r' || *d == '\n')) d++;
  if (d >= fim || *d != '"') return;
  d++;
  if (!strncmp(d, "sha256:", 7)) d += 7;   // so o hex interessa
  { const char *e = strchr(d, '"');
    if (e && e < fim && (size_t)(e - d) < tamHash) { memcpy(hash, d, (size_t)(e - d)); hash[e - d] = 0; }
    // Um digest que nao seja sha256 hex de 64 caracteres nao e hash: descarta.
    if (hash[0] && !hashHexValido(hash)) hash[0] = 0; }
}

static int tamanhoPorUrl(const char *corpo, const char *url) {
  const char *hit, *obj = NULL, *fim = NULL, *d;
  long long bytes;
  if (!corpo || !url || !url[0]) return 0;
  hit = strstr(corpo, url);
  if (!hit || !objetoAnexoDe(corpo, hit, &obj, &fim)) return 0;
  d = campoAnexoDe(obj, fim, "size\"");
  if (!d) return 0;
  while (d < fim && (*d == ' ' || *d == '\t' || *d == '\r' || *d == '\n')) d++;
  if (d >= fim || !isdigit((unsigned char)*d)) return 0;
  bytes = strtoll(d, NULL, 10);
  if (bytes <= 0) return 0;
  int mb = (int)((bytes + 524288LL) / 1048576LL);
  return mb > 0 ? mb : 1;
}

// `sufixo` obrigatorio. NAO ha reserva para "qualquer .ipk": uma release sem o
// anexo desta variante e motivo para NAO oferecer o botao e mandar a pessoa
// para a pagina — trocar de variante calada e justamente o defeito.
static int acharIpk(const char *corpo, char *dst, size_t tam,
                   char *hash, size_t tamHash, const char *sufixo) {
  const char *p = corpo;
  const char *chave = "\"browser_download_url\":";
  dst[0] = 0;
  if (hash && tamHash) hash[0] = 0;
  while ((p = strstr(p, chave)) != NULL) {
    const char *ini;
    size_t n;
    p += strlen(chave);
    while (*p == ' ') p++;
    if (*p != '"') continue;
    ini = ++p;
    while (*p && *p != '"') p++;
    n = (size_t)(p - ini);
    if (n > 4 && n < tam && terminaEm(ini, n, sufixo) && urlOficial(ini, n)) {
      char h[80] = "";
      // O SHA-256 DO MESMO ANEXO, e ele e OBRIGATORIO: sem ele o instalador
      // do Homebrew Channel compara o hash calculado contra `undefined` e
      // responde `returnValue: false` com "Invalid file checksum" — MEDIDO
      // na C9, e o arquivo ate chegou a ser instalado, o que e pior: sucesso
      // reportado como falha. Digest ausente ou invalido = anexo descartado,
      // como no acharAnexo do .tpk/.apk, e o cartao fica sem o botao.
      hashAntesDe(corpo, ini, h, sizeof h);
      if (!h[0]) continue;
      memcpy(dst, ini, n); dst[n] = 0;
      snprintf(hash, tamHash, "%s", h);
      return 1;
    }
  }
  return 0;
}

#if defined(NV_TPK) || defined(NV_ANDROID)
// Anexo cujo nome termina em `sufixo` (casamento EXATO, sem o AT_SUFIXO2 do
// .ipk) e o sha256 do MESMO anexo (hashAntesDe). Sem digest ignora o anexo: sem
// hash nao ha como confiar em codigo remoto. Serve ao .so do .tpk e ao .apk.
static int acharAnexo(const char *corpo, char *dst, size_t tam, char *hash, size_t tamHash,
                      const char *sufixo) {
  const char *p = corpo;
  const char *chave = "\"browser_download_url\":";
  size_t k = strlen(sufixo);
  dst[0] = 0;
  if (hash && tamHash) hash[0] = 0;
  while ((p = strstr(p, chave)) != NULL) {
    const char *ini;
    size_t n;
    p += strlen(chave);
    while (*p == ' ') p++;
    if (*p != '"') continue;
    ini = ++p;
    while (*p && *p != '"') p++;
    n = (size_t)(p - ini);
    if (n > k && n < tam && !strncmp(ini + n - k, sufixo, k) && urlOficial(ini, n)) {
      char h[80] = "";
      hashAntesDe(corpo, ini, h, sizeof h);
      if (!h[0]) continue;                 // sem digest: nao confiar
      memcpy(dst, ini, n); dst[n] = 0;
      snprintf(hash, tamHash, "%s", h);
      return 1;
    }
  }
  return 0;
}
#endif

#ifdef NV_ANDROID
// Match the installed variant exactly. Pointer width follows the running
// process, including 32-bit Fire OS on 64-bit hardware.
#ifdef NV_APK_LITE
#if UINTPTR_MAX == UINT32_MAX
#define AT_APK_SUFIXO "-android-lite-armv7.apk"
#else
#define AT_APK_SUFIXO "-android-lite-arm64.apk"
#endif
#else
#define AT_APK_SUFIXO "-android.apk"
#endif
static int acharApk(const char *corpo, char *dst, size_t tam, char *hash, size_t tamHash) {
  return acharAnexo(corpo, dst, tam, hash, tamHash, AT_APK_SUFIXO);
}
#endif

#ifdef NV_TPK
// O anexo da libnuvio.so DESTA ABI e o seu sha256. Uma release do .tpk anexa UMA
// libnuvio.so (a build de tpk.sh e unica, ARMv7 softfp, compartilhada pelos
// quatro pacotes), com o sufixo AT_SO_SUFIXO. Casa por sufixo EXATO (sem o
// AT_SUFIXO2 do .ipk) e le o digest do MESMO anexo por hashAntesDe. Sem o
// digest, ignora o anexo: sem hash nao ha como confiar em codigo nativo remoto.
// O 4/5 (NV_TPK40) roda a lib SEM TLS, que o carregador ELF exige: baixa o
// anexo proprio. "-tpk-arm.so" nao casa com "-tpk40-arm.so", entao um pacote
// nunca pega a lib do outro.
#ifdef NV_TPK40
#define AT_SO_SUFIXO "-tpk40-arm.so"
#else
#define AT_SO_SUFIXO "-tpk-arm.so"
#endif
static int acharSo(const char *corpo, char *dst, size_t tam, char *hash, size_t tamHash) {
  return acharAnexo(corpo, dst, tam, hash, tamHash, AT_SO_SUFIXO);
}
#endif

// Markdown das notas -> linhas de tela. Devolve em `dst`, linhas por \n.
static void limparNotas(const char *md, char *dst, size_t tam) {
  size_t k = 0;
  const char *p = md;
  int linhas = 0;
  while (*p && k + 2 < tam && linhas < AT_LINHAS_MAX) {
    const char *fim = strchr(p, '\n');
    size_t n = fim ? (size_t)(fim - p) : strlen(p);
    char linha[1024];
    size_t i, j = 0;
    if (n >= sizeof linha) n = sizeof linha - 1;
    memcpy(linha, p, n); linha[n] = 0;
    p = fim ? fim + 1 : p + n;
    // recorta espaco a direita
    while (n > 0 && (linha[n - 1] == ' ' || linha[n - 1] == '\r')) linha[--n] = 0;
    if (!n) continue;
    if (!strncmp(linha, "---", 3)) break;
    // Imagem (banner, captura) nao e texto do cartao: "![x](url)" ou <img/<p>.
    if (!strncmp(linha, "![", 2) || !strncmp(linha, "<img", 4) || !strncmp(linha, "<p", 2)) continue;
    if (linha[0] == '#') {
      const char *t = linha;
      while (*t == '#') t++;
      while (*t == ' ') t++;
      // "Notes" e o rodape fixo de toda release: instalar, assinar.
      if (!strncmp(t, "Notes", 5) || !strncmp(t, "Notas", 5)) break;
      j = (size_t)snprintf(linha, sizeof linha, "\x01%s", t);   // \x01 = secao
      if (j >= sizeof linha) j = sizeof linha - 1;
    } else {
      char lim[1024];
      const char *s = linha;
      if (*s == '-' || *s == '*') { s++; while (*s == ' ') s++; j = (size_t)snprintf(lim, sizeof lim, "\xe2\x80\xa2 "); }
      for (i = 0; s[i] && j + 4 < sizeof lim; i++) {
        if (s[i] == '*' || s[i] == '`') continue;
        lim[j++] = s[i];
      }
      lim[j] = 0;
      memcpy(linha, lim, j + 1);
    }
    if (k + j + 1 >= tam) break;
    memcpy(dst + k, linha, j); k += j;
    dst[k++] = '\n';
    linhas++;
  }
  dst[k] = 0;
}

// A CONSULTA. Com a reconsulta ela pode rodar com o app ja usando o que a
// anterior achou, entao tudo e lido em variaveis LOCAIS e so copiado para as
// globais sob o mutex, e so quando a release e mais nova que a instalada.
static int fioConsulta(void *arg) {
  char *corpo;
  static char body[8192];          // so um fio de consulta por vez (emCurso)
  char tag[48] = "";
  char lIpk[512] = "", lIpkH[80] = "";
  int lMb = 0;
#ifdef NV_TPK
  char lSo[512] = "", lSoH[80] = "";
#endif
#ifdef NV_ANDROID
  char lApk[512] = "", lApkH[80] = "";
#endif
  (void)arg;
  body[0] = 0;
#ifdef NV_VIDAA
  SDL_LockMutex(mtx);
  // Sem consulta, mas ela TEM de encerrar: senao "Procurando…" fica ate fechar
  // o app e o OK seguinte e ignorado.
  ultFalhou = 0;
  busca = ATUALIZACAO_BUSCA_EM_DIA;
  manualPendente = 0; manualAchou = 0;
  consultas++;
  emCurso = 0;
  pronto = 1;
  SDL_UnlockMutex(mtx);
  return 0;  // hosted app e sempre current
#endif
  corpo = baixarJsonSeguro(AT_URL, 12);
  if (!corpo) { printf("[atualizacao] sem resposta do GitHub\n"); fflush(stdout); }
  else {
    textoJson(corpo, "tag_name", tag, sizeof tag);
    textoJson(corpo, "body", body, sizeof body);
    // Sem anexo da variante desta build, ipkUrl fica vazio e podeInstalar()
    // devolve 0: o cartao aparece so com a URL da pagina.
    if (AT_INSTALA) {
      acharIpk(corpo, lIpk, sizeof lIpk, lIpkH, sizeof lIpkH, AT_SUFIXO);
      if (lIpk[0]) lMb = tamanhoPorUrl(corpo, lIpk);
    }
#ifdef NV_TPK
    // Anexo libnuvio.so para a auto-atualizacao do .tpk (staging por hash).
    acharSo(corpo, lSo, sizeof lSo, lSoH, sizeof lSoH);
    if (!lMb && lSo[0]) lMb = tamanhoPorUrl(corpo, lSo);
#endif
#ifdef NV_ANDROID
    acharApk(corpo, lApk, sizeof lApk, lApkH, sizeof lApkH);
    if (!lMb && lApk[0]) lMb = tamanhoPorUrl(corpo, lApk);
#endif
    free(corpo);
  }
  SDL_LockMutex(mtx);
  if (tag[0]) {
    const char *v = tag[0] == 'v' ? tag + 1 : tag;
    if (maisNova(v, NV_VERSAO)) {
      if (strcmp(v, tagNova) != 0) geracao++;
      snprintf(tagNova, sizeof tagNova, "%s", v);
      limparNotas(body, notas, sizeof notas);
      snprintf(ipkUrl, sizeof ipkUrl, "%s", lIpk);
      snprintf(ipkHash, sizeof ipkHash, "%s", lIpkH);
      anexoMb = lMb;
#ifdef NV_TPK
      snprintf(soUrl, sizeof soUrl, "%s", lSo);
      snprintf(soHash, sizeof soHash, "%s", lSoH);
      // So a versao mais nova entra: soVer marca a .so encenada e o host a
      // compara com a versao empacotada antes de aplicar.
      snprintf(soVer, sizeof soVer, "%s", v);
#endif
#ifdef NV_ANDROID
      snprintf(apkUrl, sizeof apkUrl, "%s", lApk);
      snprintf(apkHash, sizeof apkHash, "%s", lApkH);
      snprintf(apkVer, sizeof apkVer, "%s", v);
#endif
    }
    printf("[atualizacao] instalada %s, no GitHub %s%s (consulta %d)\n", NV_VERSAO, v,
           tagNova[0] ? " -- NOVA" : "", consultas + 1);
    fflush(stdout);
  }
  ultFalhou = !tag[0];
  busca = !tag[0] ? ATUALIZACAO_BUSCA_ERRO
        : tagNova[0] ? ATUALIZACAO_BUSCA_NOVA : ATUALIZACAO_BUSCA_EM_DIA;
  if (manualPendente) { manualPendente = 0; manualAchou = tagNova[0] != 0; }
  consultas++;
  pronto = 1;
  emCurso = 0;
  SDL_UnlockMutex(mtx);
  return 0;
}

// MANDA O SISTEMA INSTALAR o .ipk da release.
//
// MEDIDO NA C9, e foi o que derrubou a primeira versao disto: o app NAO roda
// como root. O arquivo que ele grava sai com uid 5152, e `/usr/bin/luna-send`
// e `-rwx------ root root` — a chamada morria com "can't execute 'luna-send':
// Permission denied" no log do nohup, depois de ja ter baixado 36 MB. Root
// nesta TV e o que EU tenho por SSH; o app continua no jail.
//
// O que o app alcanca: `/usr/bin/luna-send-pub` (-rwxr-xr-x) e, por ele, o
// servico do Homebrew Channel, que ESTE roda como root e existe justamente
// para instalar ipk. Ele tem os metodos install/uninstall/exec/spawn, e o
// install aceita `ipkUrl` — entao passamos a URL da release direto e nem
// baixamos: quem baixa e ele, sem 36 MB passando pelo nosso heap.
//
// Sem o Homebrew Channel instalado nao ha caminho nenhum, e o cartao volta a
// ser so aviso (ver podeInstalar).
static int fioInstalar(void *arg) {
#ifdef NV_DTS_DEBUG
  /* Production release IPKs carry the production ID; never install them from
   * an isolated diagnostic app, including through a stale update card. */
  (void)arg; return 0;
#endif
#ifdef NV_IOS
  // iOS: the App Store / TestFlight installs updates; the card stays an advice.
  (void)arg; return 0;
#else
  char cmd[900];
  (void)arg;
#ifdef NV_VIDAA
  SDL_LockMutex(mtx);
  pronto = 1;
  SDL_UnlockMutex(mtx);
  return 0;  // hosted app e sempre current
#endif
  // O URL e o hash vao dentro de um comando de shell entre aspas simples. Eles
  // vem do JSON da release: revalida aqui, na ponta, e nunca monta o comando com
  // algo que nao seja o endereco oficial e 64 hex (sem aspas, espaco, $, crase).
  if (!urlOficial(ipkUrl, strlen(ipkUrl)) || !hashHexValido(ipkHash)) {
    SDL_LockMutex(mtx); estado = AT_FALHOU; SDL_UnlockMutex(mtx);
    printf("[atualizacao] endereco ou hash do .ipk fora do padrao: nao instalo\n"); fflush(stdout);
    return 0;
  }
  { char extra[110] = "";
    if (ipkHash[0]) snprintf(extra, sizeof extra, ",\"ipkHash\":\"%s\"", ipkHash);
    snprintf(cmd, sizeof cmd,
      "nohup %s -i -f luna://org.webosbrew.hbchannel.service/install "
      "'{\"ipkUrl\":\"%s\"%s,\"subscribe\":true}' "
      "> %s 2>&1 &", AT_LUNA_PUB, ipkUrl, extra, AT_LOG_INST); }
  printf("[atualizacao] instalando %s\n", ipkUrl);
  fflush(stdout);
  if (system(cmd) != 0) {
    SDL_LockMutex(mtx); estado = AT_FALHOU; SDL_UnlockMutex(mtx);
    printf("[atualizacao] o instalador nao aceitou o pedido\n"); fflush(stdout);
    return 0;
  }
  // ACOMPANHA O LOG. O servico responde por subscribe e o luna-send vai
  // escrevendo cada resposta no arquivo; ler o arquivo e mais simples e mais
  // robusto do que abrir o barramento aqui — e o arquivo tem poucos KB.
  //
  // Teto de 8 minutos: sao ~36 MB numa TV, e passar disso e sinal de que a
  // resposta nao vem mais. Sem teto o fio ficaria vivo para sempre.
  { Uint32 ate = SDL_GetTicks() + 8 * 60 * 1000;
    while (!nv_tick32_venceu(SDL_GetTicks(), ate)) {
      FILE *f = fopen(AT_LOG_INST, "rb");
      SDL_Delay(300);
      if (!f) continue;
      { static char buf[8192];
        size_t n = fread(buf, 1, sizeof buf - 1, f);
        const char *p, *ult;
        float pct = -1.0f;
        char passo[48] = "";
        int fim = 0, erro = 0;
        fclose(f);
        buf[n] = 0;
        // O ARQUIVO CRESCE, entao o que vale e a ULTIMA ocorrencia de cada
        // campo — a primeira e o comeco do download, e ficaria congelada.
        for (p = buf, ult = NULL; (p = strstr(p, "\"progress\":")) != NULL; p += 11) ult = p;
        if (ult) pct = (float)atof(ult + 11);
        for (p = buf, ult = NULL; (p = strstr(p, "\"statusText\":")) != NULL; p += 13) ult = p;
        if (ult) {
          const char *ini = strchr(ult + 13, '"');
          if (ini) {
            const char *e = strchr(++ini, '"');
            size_t k = e ? (size_t)(e - ini) : 0;
            if (k && k < sizeof passo) { memcpy(passo, ini, k); passo[k] = 0; }
          }
        }
        if (strstr(buf, "\"finished\": true") || strstr(buf, "\"finished\":true")) fim = 1;
        if (strstr(buf, "\"errorText\"")) erro = 1;
        SDL_LockMutex(mtx);
        if (pct >= 0.0f) instPct = pct;
        if (passo[0]) snprintf(instPasso, sizeof instPasso, "%s", passo);
        if (fim)       estado = AT_PRONTO;
        else if (erro) estado = AT_FALHOU;
        SDL_UnlockMutex(mtx);
        if (fim || erro) {
          printf("[atualizacao] instalador terminou: %s\n", fim ? "ok" : "falhou");
          fflush(stdout);
          return 0;
        } } } }
  SDL_LockMutex(mtx); estado = AT_FALHOU; SDL_UnlockMutex(mtx);
  printf("[atualizacao] instalador nao respondeu no prazo\n"); fflush(stdout);
  return 0;
#endif
}

// 1 quando existe o que instalar: alvo que sabe, release com .ipk anexado e
// nenhuma instalacao em andamento.
// O Homebrew Channel precisa ESTAR no aparelho: sem ele o servico nao existe e
// o botao prometeria o que nao acontece. Conferido uma vez, no primeiro uso.
static int temInstalador(void) {
  static int visto = -1;
  FILE *f;
#if defined(NV_AT_INSTALA)
  // No harness nao ha Homebrew Channel em disco para achar; quem forcou
  // AT_INSTALA esta dizendo justamente "encene a TV que tem".
  return NV_AT_INSTALA;
#endif
  if (visto >= 0) return visto;
  f = fopen(AT_HB_DIR "/appinfo.json", "r");
  visto = f != NULL;
  if (f) fclose(f);
  return visto;
}

static int podeInstalar(void) {
#ifdef NV_DTS_DEBUG
  return 0;
#endif
  return AT_INSTALA && ipkUrl[0] && estado == AT_PARADO && temInstalador();
}

#ifdef NV_TPK
// BAIXA E ENCENA a libnuvio.so nova. NUNCA carrega em processo: grava
// data/libnuvio.staged.so (+ .sha256 e .ver) e o host memfd-carrega no proximo
// arranque. A barreira e o sha256: baixa para data/libnuvio.download, confere o
// hash contra soHash (do digest da release, por HTTPS) e so entao renomeia
// atomicamente. Hash errado, download parcial ou erro de escrita => apaga tudo e
// nao encena nada. Em duvida, o app segue com a .so empacotada.
static int fioBaixarSo(void *arg) {
  char dl[600] = "", so[600] = "", sh[600] = "", vr[600] = "";
  char hex[65] = "", verLocal[32];
  char *buf;
  long n = 0;
  FILE *f;
  int ok = 0;
  (void)arg;
  SDL_LockMutex(mtx); snprintf(verLocal, sizeof verLocal, "%s", soVer); SDL_UnlockMutex(mtx);
  if (!dados_caminho(dl, sizeof dl, "libnuvio.download") ||
      !dados_caminho(so, sizeof so, "libnuvio.staged.so") ||
      !dados_caminho(sh, sizeof sh, "libnuvio.staged.sha256") ||
      !dados_caminho(vr, sizeof vr, "libnuvio.staged.ver")) {
    printf("[atualizacao] sem pasta de dados para encenar a .so\n"); fflush(stdout);
    SDL_LockMutex(mtx); estado = AT_FALHOU; SDL_UnlockMutex(mtx);
    return 0;
  }
  printf("[atualizacao] baixando libnuvio.so nova (%s)\n", soUrl); fflush(stdout);
  buf = rede_baixar_bin_seguro(soUrl, 120, &n);
  if (!buf || n <= 0) {
    printf("[atualizacao] download da .so falhou\n"); fflush(stdout);
    free(buf);
    SDL_LockMutex(mtx); estado = AT_FALHOU; SDL_UnlockMutex(mtx);
    return 0;
  }
  SDL_LockMutex(mtx); snprintf(instPasso, sizeof instPasso, "Verificando"); SDL_UnlockMutex(mtx);
  at_sha256_hex((const unsigned char *)buf, (size_t)n, hex);
  if (strcasecmp(hex, soHash) != 0) {
    printf("[atualizacao] sha256 NAO confere: baixado %.12s... esperado %.12s...\n", hex, soHash);
    fflush(stdout);
    free(buf);
    SDL_LockMutex(mtx); estado = AT_FALHOU; SDL_UnlockMutex(mtx);
    return 0;
  }
  // Hash confere: grava o arquivo temporario e renomeia atomicamente. So depois
  // vem o .sha256 e o .ver — se o processo morrer no meio, faltar o .sha256 faz
  // o host ignorar o staging (ele reconfere o hash do arquivo encenado).
  f = fopen(dl, "wb");
  if (f) {
    ok = fwrite(buf, 1, (size_t)n, f) == (size_t)n;
    if (fflush(f) != 0) ok = 0;
    fclose(f);
  }
  free(buf);
  if (!ok) {
    printf("[atualizacao] nao consegui gravar %s\n", dl); fflush(stdout);
    unlink(dl);
    SDL_LockMutex(mtx); estado = AT_FALHOU; SDL_UnlockMutex(mtx);
    return 0;
  }
  if (rename(dl, so) != 0) {
    printf("[atualizacao] rename para staged falhou\n"); fflush(stdout);
    unlink(dl);
    SDL_LockMutex(mtx); estado = AT_FALHOU; SDL_UnlockMutex(mtx);
    return 0;
  }
  { char linha[80]; snprintf(linha, sizeof linha, "%s\n", hex); dados_gravar("libnuvio.staged.sha256", linha); (void)sh; }
  { char linha[48]; snprintf(linha, sizeof linha, "%s\n", verLocal); dados_gravar("libnuvio.staged.ver", linha); (void)vr; }
  printf("[atualizacao] libnuvio.so %s encenada; aplica no proximo arranque\n", verLocal);
  fflush(stdout);
  SDL_LockMutex(mtx); estado = AT_PRONTO; soEncenada = 1; SDL_UnlockMutex(mtx);
  return 0;
}

// 1 quando ha uma libnuvio.so nova para encenar e nada em andamento.
static int podeAtualizarTpk(void) {
  return soUrl[0] && soHash[0] && soVer[0] && estado == AT_PARADO;
}
#else
static int podeAtualizarTpk(void) { return 0; }
#endif

#ifdef NV_ANDROID
// BAIXA O APK para <dados>/atualizacao/Nuvio-<v>.apk, CONFERE o sha256 contra o
// digest da release (HTTPS) e entrega ao instalador do sistema (NuvioActivity).
// Hash errado ou download parcial: apaga e nao instala nada. Se o arquivo ja
// esta la com o hash certo (a pessoa foi conceder a permissao e voltou), nao
// baixa de novo. Termina em AT_PARADO quando o instalador abriu (se ela cancelar,
// o cartao deixa tentar outra vez; se confirmar, o sistema mata o app).
static void apkFalhou(void) {
  SDL_LockMutex(mtx); estado = AT_FALHOU; SDL_UnlockMutex(mtx);
}

static int fioInstalarApk(void *arg) {
  char dir[600] = "", nome[96], rel[128], arq[600] = "", hex[65] = "", ver[32], hash[80];
  char *buf = NULL;
  long n = 0;
  int ok = 0, r;
  FILE *f;
  (void)arg;
  SDL_LockMutex(mtx);
  snprintf(ver, sizeof ver, "%s", apkVer);
  snprintf(hash, sizeof hash, "%s", apkHash);
  apkPerm = 0;
  SDL_UnlockMutex(mtx);
  snprintf(nome, sizeof nome, "Nuvio-%s.apk", ver);
  snprintf(rel, sizeof rel, "atualizacao/%s", nome);
  if (!dados_caminho(dir, sizeof dir, "atualizacao") || !dados_caminho(arq, sizeof arq, rel)) {
    printf("[atualizacao] sem pasta de dados para o APK\n"); fflush(stdout);
    apkFalhou(); return 0;
  }
  mkdir(dir, 0755);
  if (!android_preparar_apk(arq)) { apkFalhou(); return 0; }
  // Ja baixado e conferido numa tentativa anterior?
  f = fopen(arq, "rb");
  if (f) {
    long t;
    fseek(f, 0, SEEK_END); t = ftell(f); fseek(f, 0, SEEK_SET);
    if (t > 0 && (buf = malloc((size_t)t)) != NULL) {
      if (fread(buf, 1, (size_t)t, f) == (size_t)t) {
        at_sha256_hex((const unsigned char *)buf, (size_t)t, hex);
        ok = strcasecmp(hex, hash) == 0;
      }
      free(buf); buf = NULL;
    }
    fclose(f);
    if (!ok) unlink(arq);
  }
  if (!ok) {
    printf("[atualizacao] baixando o APK (%s)\n", apkUrl); fflush(stdout);
    // TRES TENTATIVAS. Logo depois de um anexo novo o GitHub respondeu 504 por
    // uns minutos (medido em 01/10/2026 com a 1.6.5: o .ipk antigo baixava, o
    // .apk recem-enviado dava 504, e a mesma URL serviu 30 s depois).
    { int tent;
      for (tent = 0; tent < 3; tent++) {
        if (tent) { printf("[atualizacao] tentando de novo em %d s\n", 10 * tent); fflush(stdout); SDL_Delay(10000u * (unsigned)tent); }
        n = 0;
        buf = rede_baixar_bin_seguro(apkUrl, 600, &n);
        if (buf && n > 0) break;
        free(buf); buf = NULL;
      } }
    if (!buf || n <= 0) {
      printf("[atualizacao] download do APK falhou\n"); fflush(stdout);
      free(buf); apkFalhou(); return 0;
    }
    SDL_LockMutex(mtx); snprintf(instPasso, sizeof instPasso, "Verificando"); SDL_UnlockMutex(mtx);
    at_sha256_hex((const unsigned char *)buf, (size_t)n, hex);
    if (strcasecmp(hex, hash) != 0) {
      printf("[atualizacao] sha256 do APK NAO confere: baixado %.12s... esperado %.12s...\n", hex, hash);
      fflush(stdout);
      free(buf); apkFalhou(); return 0;
    }
    f = fopen(arq, "wb");
    ok = 0;
    if (f) {
      ok = fwrite(buf, 1, (size_t)n, f) == (size_t)n;
      if (fflush(f) != 0) ok = 0;
      fclose(f);
    }
    free(buf);
    if (!ok) {
      printf("[atualizacao] nao consegui gravar %s\n", arq); fflush(stdout);
      unlink(arq); apkFalhou(); return 0;
    }
  }
  SDL_LockMutex(mtx); snprintf(instPasso, sizeof instPasso, "Install"); SDL_UnlockMutex(mtx);
  // A troca de pacote mata o processo sem saida limpa: grava a despedida "fim"
  // ANTES, para o modo seguro nao contar a atualizacao como queda. A Activity
  // a desfaz se o instalador for cancelado e o app continuar vivo.
  dados_despedida_fim();
  r = android_instalar_apk(arq);
  SDL_LockMutex(mtx);
  if (r == 0) estado = AT_FALHOU;
  else { estado = AT_PARADO; apkPerm = (r == 2); }
  SDL_UnlockMutex(mtx);
  if (r == 2) {   // so a tela de permissao abriu: nada foi instalado, desfaz a despedida
    char d[600];
    if (dados_caminho(d, sizeof d, "despedida.txt")) unlink(d);
  }
  return 0;
}

static int podeAtualizarApk(void) {
  return apkUrl[0] && apkHash[0] && apkVer[0] && estado == AT_PARADO;
}
#else
static int podeAtualizarApk(void) { return 0; }
#endif

// Ha um botao de acao (instalar .ipk na LG, ou encenar .so nova no .tpk)?
static int podeAgir(void) { return testePodeAgir || podeInstalar() || podeAtualizarTpk() || podeAtualizarApk(); }

static int etapaDe(int est, const char *passo);
static int uEstadoVisual(int est, int etapa) {
  if (est == AT_PRONTO) return 4;
  if (est == AT_FALHOU) return 5;
  if (est == AT_INSTALANDO) return etapa >= 1 ? 3 : 2;
  return 1;
}
// Tabela E 10/12: U1 e U4 iniciam no botao seguro "Depois" (0); U5 inicia em "Tentar de novo" (0).
static int focoInicialEstado(int est) {
  (void)est;
  return 0;
}
static int iniciarInstalacaoThread(void) {
  if (mtx) {
    SDL_LockMutex(mtx);
    int jaInst = (estado == AT_INSTALANDO);
    SDL_UnlockMutex(mtx);
    if (jaInst) return 0;
  }
  if (podeInstalar()) {
    SDL_Thread *t;
    SDL_LockMutex(mtx); estado = AT_INSTALANDO; SDL_UnlockMutex(mtx);
    t = SDL_CreateThread(fioInstalar, "nv-instalar", NULL);
    if (t) { SDL_DetachThread(t); fioInst = t; return 1; }
    SDL_LockMutex(mtx); estado = AT_FALHOU; SDL_UnlockMutex(mtx);
    return 1;
  }
#ifdef NV_TPK
  if (podeAtualizarTpk()) {
    SDL_Thread *t;
    SDL_LockMutex(mtx); estado = AT_INSTALANDO; SDL_UnlockMutex(mtx);
    t = SDL_CreateThread(fioBaixarSo, "nv-baixar-so", NULL);
    if (t) { SDL_DetachThread(t); fioInst = t; return 1; }
    SDL_LockMutex(mtx); estado = AT_FALHOU; SDL_UnlockMutex(mtx);
    return 1;
  }
#endif
#ifdef NV_ANDROID
  if (podeAtualizarApk()) {
    SDL_Thread *t;
    SDL_LockMutex(mtx); estado = AT_INSTALANDO; instPct = 0.0f; instPasso[0] = 0; SDL_UnlockMutex(mtx);
    t = SDL_CreateThread(fioInstalarApk, "nv-instalar-apk", NULL);
    if (t) { SDL_DetachThread(t); fioInst = t; return 1; }
    SDL_LockMutex(mtx); estado = AT_FALHOU; SDL_UnlockMutex(mtx);
    return 1;
  }
#endif
  return 0;
}
static float rolarMax(void) {
  float m = notasH - vistaH;
  return m > 0.0f ? m : 0.0f;
}
static void reiniciarVista(void) {
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toqueNotas);
#endif
  foco = focoInicialEstado(estado);
  rolar = rolarAlvo = 0.0f;
}

int atualizacao_agenda_vence(long rel, long relUlt, Uint32 tk, Uint32 tkUlt,
                             Uint32 tkNaoAntes, int jaConsultou, int falhou) {
  long intervaloS = falhou ? AT_REPETIR_FALHA_S : AT_INTERVALO_S;
  Uint32 desdeTk = tk - tkUlt;
  if (!jaConsultou) return 1;                        // a primeira, com a home de pe
  if ((Sint32)(tk - tkNaoAntes) < 0) return 0;       // acabou de voltar do segundo plano
  if (desdeTk < AT_MIN_ENTRE_MS) return 0;           // nunca em rajada
  if (desdeTk >= (Uint32)intervaloS * 1000u) return 1;  // o app ficou aberto o tempo todo
  // Relogio de parede: anda com a TV dormindo. Para tras = hora acertada
  // depois da ultima consulta; nao da para saber quanto passou, entao consulta.
  if (rel < relUlt || rel - relUlt >= intervaloS) return 1;
  return 0;
}

// Dispara o fio. Chamar so com o mutex criado e nada em curso.
static void disparar(void) {
  SDL_Thread *t;
  SDL_LockMutex(mtx);
  if (emCurso) { SDL_UnlockMutex(mtx); return; }
  emCurso = 1;
  disparos++;
  ultRel = (long)time(NULL);
  ultTk = SDL_GetTicks();
  if (busca != ATUALIZACAO_BUSCA_NOVA) busca = ATUALIZACAO_BUSCA_PROCURANDO;
  SDL_UnlockMutex(mtx);
  t = SDL_CreateThread(fioConsulta, "nv-atualizacao", NULL);
  if (t) { SDL_DetachThread(t); fio = t; }
  else {
    SDL_LockMutex(mtx);
    emCurso = 0; ultFalhou = 1; busca = ATUALIZACAO_BUSCA_ERRO;
    if (manualPendente) { manualPendente = 0; manualAchou = 0; }
    SDL_UnlockMutex(mtx);
  }
}

// NAO RECONSULTA com o cartao aberto, instalando ou com a .so ja encenada: a
// consulta reescreveria a URL/hash que o instalador esta usando.
static int podeReconsultar(void) {
  return !aberto && estado != AT_INSTALANDO && estado != AT_PRONTO && !soEncenada;
}

void atualizacao_verificar(void) {
#ifdef NV_DTS_DEBUG
  return; /* Debug IPKs are installed explicitly, outside production updates. */
#endif
  static long ultChamada;
  long rel = (long)time(NULL);
  int vence;
  if (!mtx) mtx = SDL_CreateMutex();
  if (!mtx) return;
  // VOLTA DO SEGUNDO PLANO SEM EVENTO. Nem toda plataforma avisa o C (o host
  // .NET do .tpk nao repassa o OnResume; no webOS o relaunch nao e garantido
  // como evento de janela). Um buraco de mais de 2 min no relogio de parede
  // entre dois quadros da home e o mesmo sinal: a TV dormiu ou o app ficou
  // fora da home. A consulta vencida espera um pouco do mesmo jeito.
  if (ultChamada && (rel - ultChamada > 120 || rel < ultChamada)) atualizacao_retomou();
  ultChamada = rel;
  if (!podeReconsultar()) return;
  SDL_LockMutex(mtx);
  vence = !emCurso && atualizacao_agenda_vence(rel, ultRel, SDL_GetTicks(), ultTk,
                                               naoAntesTk, disparos > 0, ultFalhou);
  SDL_UnlockMutex(mtx);
  if (vence) disparar();
}

void atualizacao_procurar_agora(void) {
#ifdef NV_DTS_DEBUG
  return;
#endif
  if (!mtx) mtx = SDL_CreateMutex();
  if (!mtx || !podeReconsultar()) return;
  SDL_LockMutex(mtx);
  manualPendente = 1; manualAchou = 0; manualIlha = 1;
  busca = ATUALIZACAO_BUSCA_PROCURANDO;
  SDL_UnlockMutex(mtx);
  disparar();
}

int atualizacao_busca(void) {
  int b;
  if (!mtx) return ATUALIZACAO_BUSCA_NADA;
  SDL_LockMutex(mtx); b = busca; SDL_UnlockMutex(mtx);
  return b;
}

int atualizacao_busca_achou(void) {
  int r;
  if (!mtx) return 0;
  SDL_LockMutex(mtx); r = manualAchou; manualAchou = 0; SDL_UnlockMutex(mtx);
  return r;
}

void atualizacao_retomou(void) {
  if (!mtx) return;               // ainda nem consultou: a home faz a primeira
  SDL_LockMutex(mtx);
  naoAntesTk = SDL_GetTicks() + AT_ESPERA_RETOMAR_MS;
  SDL_UnlockMutex(mtx);
}

#ifdef AJUSTES_TESTE
// tests/ajustes_shot.c (NUVIO_AJUSTES_ATUALIZAR): fotografa a linha dos Ajustes
// em cada resposta sem rede. `tag` "" = nenhuma versao nova conhecida.
void atualizacao_teste_estado(int b, const char *tag) {
  if (!mtx) mtx = SDL_CreateMutex();
  SDL_LockMutex(mtx);
  busca = b;
  snprintf(tagNova, sizeof tagNova, "%s", tag ? tag : "");
  SDL_UnlockMutex(mtx);
}
#endif

static float alturaFolhaF03(int est, float pct);
static GfxRect origemDaIlhaRect(void) {
  float x, y, w, h;
  if (ilha_rect(&x, &y, &w, &h) && w > 1.0f && h > 1.0f) {
    float e = gfx_escala_ui();
    return (GfxRect){ x * e, y * e, w * e, h * e };
  }
  return modal21_p5_origem_padrao();
}
static void nascer(void) {
  float alt = alturaFolhaF03(estado, instPct);
  GfxRect orig = origemDaIlhaRect();
  memset(&atP5, 0, sizeof atP5);
  modal21_p5_abrir(&atP5, MODAL21_FORMA_FOLHA, orig, orig.h * 0.5f,
                   modal21_p5_destino_folha(MODAL21_FOLHA_W, alt), (float)NV_R_ISLAND,
                   1, 0, anim_politica_reduzida || ajustes_animacoes_reduzidas());
  estVisualAnt = uEstadoVisual(estado, etapaDe(estado, instPasso));
  crossfadeMs = (float)AT_CROSSFADE_MS;
}

void atualizacao_mostrar_se_houver(void) {
  char *visto;
  int g;
  if (!ajustes_update_notifications() || aberto || !mtx) return;
  SDL_LockMutex(mtx);
  if (!pronto || !tagNova[0] || geracaoVista == geracao) { SDL_UnlockMutex(mtx); return; }
  g = geracao;
  SDL_UnlockMutex(mtx);
  geracaoVista = g;
  visto = dados_ler(AT_ARQ);
  if (visto) {
    int igual = !strncmp(visto, tagNova, strlen(tagNova)) &&
                (visto[strlen(tagNova)] == '\n' || visto[strlen(tagNova)] == 0);
    free(visto);
    if (igual) return;
  }
  aberto = 1;
  nascer();
  reiniciarVista();
}

// Fecha e ANOTA a versao vista: o cartao e uma vez por tag.
static void fechar(void) {
  char s[40];
  aberto = 0;
  modal21_p5_fechar(&atP5);
  snprintf(s, sizeof s, "%s\n", tagNova);
  dados_gravar(AT_ARQ, s);
}

void atualizacao_abrir(void) {
  if (!mtx) return;
  SDL_LockMutex(mtx);
  if (tagNova[0]) { aberto = 1; geracaoVista = geracao; nascer(); reiniciarVista(); }
  SDL_UnlockMutex(mtx);
}

void atualizacao_evento(const SDL_Event *e) {
#ifdef NV_TOUCH_UI
  if (toquerol_navegacao(e)) {
    if (toquerol_livre(&toqueNotas)) rolarAlvo = rolar;
    toquerol_limpar(&toqueNotas);
  }
#endif
  if (!aberto || !e) return;
  int acaoAtivar = 0, acaoVoltar = 0;
  int consumido = modal21_p5_evento(&atP5, e, &acaoAtivar, &acaoVoltar);
  if (acaoVoltar || (consumido && (atP5.estado == M21_FECHANDO || atP5.estado == M21_FECHADO))) {
    fechar();
    return;
  }
  if (consumido && !acaoAtivar) return;
  if (e->type != SDL_KEYDOWN) return;
  SDL_Keycode k = e->key.keysym.sym;
  if (k == SDLK_UP || k == SDLK_DOWN) {
    rolarAlvo += k == SDLK_DOWN ? AT_PASSO : -AT_PASSO;
    if (rolarAlvo > rolarMax()) rolarAlvo = rolarMax();
    if (rolarAlvo < 0.0f) rolarAlvo = 0.0f;
    return;
  }
  if (estado == AT_INSTALANDO) {
    if (acaoAtivar) fechar();
    return;
  }
  if (estado == AT_PRONTO) {
    if (soEncenada && !e->key.repeat && (k == SDLK_LEFT || k == SDLK_RIGHT)) {
      foco = (k == SDLK_LEFT) ? 0 : 1;
      return;
    }
    if (acaoAtivar) {
      if (soEncenada && foco == 1) {
        SDL_Event q;
        printf("[atualizacao] reiniciar agora: encerrando para o host carregar a lib nova\n");
        fflush(stdout);
        memset(&q, 0, sizeof q);
        q.type = SDL_QUIT;
        SDL_PushEvent(&q);
      }
      fechar();
    }
    return;
  }
  if (estado == AT_FALHOU) {
    if (!e->key.repeat && (k == SDLK_LEFT || k == SDLK_RIGHT)) {
      foco = (k == SDLK_LEFT) ? 0 : 1;
      return;
    }
    if (acaoAtivar) {
      if (foco == 0) {
        SDL_LockMutex(mtx); estado = AT_PARADO; instPct = 0.0f; instPasso[0] = 0; SDL_UnlockMutex(mtx);
        if (!iniciarInstalacaoThread()) {
          foco = focoInicialEstado(AT_PARADO);
        }
        return;
      }
      fechar();
    }
    return;
  }
  if (podeAgir() && !e->key.repeat && (k == SDLK_LEFT || k == SDLK_RIGHT)) {
    foco = (k == SDLK_LEFT) ? 0 : 1;
    return;
  }
  if (acaoAtivar) {
    if (podeAgir() && foco == 1 && iniciarInstalacaoThread()) return;
    fechar();
  }
}


// O PASSO EM QUE O INSTALADOR ESTA, para as etapas Baixar · Conferir · Instalar:
// 0 baixando, 1 conferindo (o sha256 do .so/.apk, ou o "Verificando" da LG), 2
// instalando, 3 tudo feito. O texto vem de quem instala (instPasso).
static int etapaDe(int est, const char *passo) {
  if (est == AT_PRONTO) return 3;
  if (!strncmp(passo, "Install", 7)) return 2;
  if (!strncmp(passo, "Verif", 5)) return 1;
  return 0;
}
static const char *fraseDaEtapa(int etapa) {
  return etapa == 1 ? i18n("Conferindo o arquivo...")
       : etapa == 2 ? i18n("Instalando...")
       : i18n("Baixando a atualização...");
}
// A barra: o numero do instalador. Passado o download, o arquivo inteiro ja
// chegou: sem numero do instalador (o .tpk e o .apk nao informam), a barra
// fica cheia em vez de voltar a zero.
static float pctDaEtapa(int etapa, float pct) {
  if (etapa >= 1 && pct <= 0.0f) pct = 100.0f;
  if (pct < 0.0f) pct = 0.0f;
  if (pct > 100.0f) pct = 100.0f;
  return pct;
}

int atualizacao_cobre_ilha(void) { return aberto || atP5.estado != M21_FECHADO; }

void atualizacao_teste_f03(int est, float pct, const char *passo, const char *tag,
                           const char *notasTxt, int encenada, int podeInst) {
  if (!mtx) mtx = SDL_CreateMutex();
  SDL_LockMutex(mtx);
  testePodeAgir = podeInst ? 1 : 0;
  anexoMb = podeInst ? 340 : 0;
  estado = est;
  instPct = pct;
  snprintf(instPasso, sizeof instPasso, "%s", passo ? passo : "");
  snprintf(tagNova, sizeof tagNova, "%s", (tag && tag[0]) ? tag : "2.1.4");
  if (notasTxt) snprintf(notas, sizeof notas, "%s", notasTxt);
  soEncenada = encenada ? 1 : 0;
  busca = ATUALIZACAO_BUSCA_NOVA;
  pronto = 1;
  SDL_UnlockMutex(mtx);
  aberto = 1;
  reiniciarVista();
  float alt = alturaFolhaF03(estado, instPct);
  memset(&atP5, 0, sizeof atP5);
  modal21_p5_abrir(&atP5, MODAL21_FORMA_FOLHA,
                   modal21_p5_origem_padrao(), 0.0f,
                   modal21_p5_destino_folha(MODAL21_FOLHA_W, alt), (float)NV_R_ISLAND,
                   1, 0, 1);
  atP5.estado = M21_ABERTO;
  atP5.p = 1.0f; atP5.veuA = 1.0f; atP5.alfaConteudo = 1.0f; atP5.formaA = 1.0f;
  atP5.curRect = atP5.destino; atP5.curRaio = atP5.rDestino;
  estVisualAnt = uEstadoVisual(estado, etapaDe(estado, instPasso));
  crossfadeMs = (float)AT_CROSSFADE_MS;
}

void atualizacao_atualizar(float dt, Uint32 agora) {
  (void)agora;
  // VOLTAR FECHA O CARTAO NO MEIO DO DOWNLOAD (ver atualizacao_evento) e o
  // fio segue: sem isto a pessoa ficava sem saber se ainda baixava. A barra
  // passa para a ilha do relogio enquanto o cartao estiver fechado (mockup
  // v2-upd-ilha: icone, a frase da etapa, o trilho e a porcentagem); pronto,
  // vira um aviso curto.
  { static int estAnt;
    int est; float pct; char passo[48];
    if (mtx) SDL_LockMutex(mtx);
    est = estado; pct = instPct; snprintf(passo, sizeof passo, "%s", instPasso);
    if (mtx) SDL_UnlockMutex(mtx);
    if (!aberto && est == AT_INSTALANDO) {
      int etapa = etapaDe(est, passo);
      ilha_atividade_ex(fraseDaEtapa(etapa),
                        pct < 0.0f && etapa == 0 ? -1.0f : pctDaEtapa(etapa, pct) / 100.0f, "aj_download");
    }
    if (!aberto && estAnt == AT_INSTALANDO && est == AT_PRONTO)
      ilha_avisar("atualizacao", ILHA_OK, "aj_download", i18n("Atualizado. Feche e abra o app para usar."), 7000u, 0);
    if (est != estAnt) {
      foco = focoInicialEstado(est);
    }
    if (aberto || atP5.estado != M21_FECHADO) {
      int red = anim_politica_reduzida || ajustes_animacoes_reduzidas();
      int uv = uEstadoVisual(est, etapaDe(est, passo));
      if (estVisualAnt >= 0 && uv != estVisualAnt)
        crossfadeMs = red ? (float)AT_CROSSFADE_MS : 0.0f;
      estVisualAnt = uv;
      if (atP5.estado == M21_ABERTO) {
        float alt = alturaFolhaF03(est, pct);
        atP5.destino = modal21_p5_destino_folha(MODAL21_FOLHA_W, alt);
        atP5.curRect = atP5.destino;
      }
    }
    estAnt = est; }
  // A CONSULTA PEDIDA NOS AJUSTES fala pela ilha: a atividade enquanto o
  // GitHub nao responde e, no fim, "Em dia" (ou o neutro sem resposta). Com
  // versao nova quem fala e o cartao, que os Ajustes abrem.
  if (manualIlha) {
    int b = atualizacao_busca();
    if (b == ATUALIZACAO_BUSCA_PROCURANDO) ilha_atividade_ex(i18n("Procurando atualização…"), -1.0f, "");
    else {
      manualIlha = 0;
      if (b == ATUALIZACAO_BUSCA_EM_DIA) {
        char t[160];
        IlhaAvisoEx e;
        memset(&e, 0, sizeof e);
        snprintf(t, sizeof t, i18n("Você está na versão mais recente (%s)"), NV_VERSAO);
        e.chave = "atualizacao"; e.tipo = ILHA_OK; e.icone = "check"; e.texto = t;
        e.kicker = i18n("Em dia"); e.ms = 6000u;
        ilha_avisar_ex(&e);
      } else if (b == ATUALIZACAO_BUSCA_ERRO)
        ilha_avisar("atualizacao", ILHA_ERRO, "aj_download", i18n("Não deu para consultar agora"), 6000u, 0);
    }
  }
  if (!aberto && atP5.estado != M21_FECHADO) {
    atP5.origem = origemDaIlhaRect();
    atP5.rOrigem = atP5.origem.h * 0.5f;
  }
  if (dt > 0.05f) dt = 0.05f;
  modal21_p5_atualizar(&atP5, dt);
  if (anim_politica_reduzida || ajustes_animacoes_reduzidas()) {
    crossfadeMs = (float)AT_CROSSFADE_MS;
  } else if (crossfadeMs < (float)AT_CROSSFADE_MS) {
    crossfadeMs += (dt > 0.0f ? dt * 1000.0f : 0.0f);
    if (crossfadeMs > (float)AT_CROSSFADE_MS) crossfadeMs = (float)AT_CROSSFADE_MS;
  }
#ifdef NV_TOUCH_UI
  if (!toquerol_livre(&toqueNotas))
#endif
  { float d = rolarAlvo - rolar, f = dt * 1000.0f / 120.0f;
    if (f > 1.0f) f = 1.0f;
    rolar = (d > -0.5f && d < 0.5f) ? rolarAlvo : rolar + d * f; }
}

// Folha F03-U1..U5 (640 px no topo direito, Tabela E de foco, sem <kbd>, crossfade T3a/T3b).
static const char *paginaCurta(void) {
  const char *p = AT_PAGINA;
  return !strncmp(p, "https://", 8) ? p + 8 : p;
}

static GLuint texQr;
static GLuint qrPagina(void) {
  Qr q;
  int lado, xq, yq;
  unsigned char *px;
  if (texQr) return texQr;
  if (!qr_gerar(&q, AT_PAGINA)) return 0;
  lado = q.lado + 6;
  px = (unsigned char *)malloc((size_t)lado * lado * 3);
  if (!px) return 0;
  memset(px, 255, (size_t)lado * lado * 3);
  for (yq = 0; yq < q.lado; yq++)
    for (xq = 0; xq < q.lado; xq++)
      if (qr_modulo(&q, xq, yq)) {
        size_t k = ((size_t)(yq + 3) * lado + (xq + 3)) * 3;
        px[k] = 11; px[k + 1] = 12; px[k + 2] = 14;
      }
  glGenTextures(1, &texQr);
  glBindTexture(GL_TEXTURE_2D, texQr);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lado, lado, 0, GL_RGB, GL_UNSIGNED_BYTE, px);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(0);
  free(px);
  return texQr;
}

// Extrai ate `maxItens` itens concisos do changelog (`notas`) em F03-U1/U2/U3.
static int extrairChangelogItens(char out[3][140], int maxItens) {
  const char *p = notas;
  int n = 0;
  if (!out || maxItens <= 0) return 0;
  if (maxItens > 3) maxItens = 3;
  while (*p && n < maxItens) {
    const char *fim = strchr(p, '\n');
    size_t len = fim ? (size_t)(fim - p) : strlen(p);
    char lin[256];
    const char *s = lin;
    if (len >= sizeof lin) len = sizeof lin - 1;
    memcpy(lin, p, len); lin[len] = 0;
    p = fim ? fim + 1 : p + len;
    while (*s == ' ' || *s == '\t') s++;
    if (!*s || (unsigned char)s[0] == 0x01u) continue;
    if (!strncmp(s, "\xe2\x80\xa2", 3)) s += 3;
    else if ((s[0] == '-' || s[0] == '*') && s[1] == ' ') s += 2;
    while (*s == ' ' || *s == '\t') s++;
    if (!*s) continue;
    {
      size_t slen = strlen(s);
      if (slen > 139u) {
        slen = 139u;
        while (slen > 0u && ((unsigned char)s[slen] & 0xC0u) == 0x80u) slen--;
      }
      memcpy(out[n], s, slen);
      out[n][slen] = 0;
    }
    n++;
  }
  return n;
}

int atualizacao_teste_changelog(char out[3][140], int maxItens) {
  return extrairChangelogItens(out, maxItens);
}

static float alturaFolhaF03(int est, float pct) {
  if (est == AT_PRONTO || est == AT_FALHOU) {   // fCZVR, tSZrD: 262 com duas linhas
    char msg[256];
    if (est == AT_FALHOU)
      snprintf(msg, sizeof msg, i18n("O download parou antes de terminar. Você segue na %s e nada mudou."), NV_VERSAO);
    else
      snprintf(msg, sizeof msg, "%s", soEncenada
        ? i18n("Reiniciar leva cerca de 10 segundos. O que você via continua de onde parou.")
        : i18n("Atualizado. Feche e abra o app para usar."));
    float mh = txt_bloco_corta_bruto(TXT_PAPEL_BODY_L, msg, GFX_TOK_BYTES(NV_C_GLASS_FG), 0.0f, -4000.0f,
                                     MODAL21_FOLHA_W - AT_PADX - MODAL21_FOLHA_DIR, MODAL21_LINHA, 0.0f, 3);
    return AT_PADY + MODAL21_CAB_H + mh + MODAL21_ACOES_VAO + MODAL21_BOTAO_H + MODAL21_FOLHA_BASE;
  }
  char itens[3][140];
  int nIt = extrairChangelogItens(itens, 3);
  float chH = nIt > 0 ? (51.0f + (float)nIt * AT_LEADING - 8.0f) : 0.0f;
  if (est == AT_INSTALANDO) {
    float barH = (pct >= 0.0f) ? (14.0f + 16.0f) : 0.0f;
    return AT_PADY + MODAL21_CAB_H + chH + 24.0f + barH + 22.0f + MODAL21_ACOES_VAO + MODAL21_BOTAO_H + MODAL21_FOLHA_BASE;
  }
  if (podeAgir()) {
    return AT_PADY + MODAL21_CAB_H + MODAL21_LINHA + chH + MODAL21_ACOES_VAO + MODAL21_BOTAO_H + MODAL21_FOLHA_BASE;
  }
  return AT_PADY + MODAL21_CAB_H + MODAL21_LINHA + chH + 24.0f + 128.0f + MODAL21_ACOES_VAO + MODAL21_BOTAO_H + MODAL21_FOLHA_BASE;
}

static void ponteiroBotao(int i, int b) {
  (void)b;
  if (!aberto || (i != 0 && i != 1)) return;
  foco = i;
}
static void ponteiroBotaoOk(int i, int b) {
  (void)b;
  if (!aberto || !modal21_p5_pode_ativar(&atP5)) return;
  foco = i;
  if (estado == AT_INSTALANDO) { fechar(); return; }
  if (estado == AT_PRONTO) {
    if (soEncenada && i == 1) {
      SDL_Event q;
      memset(&q, 0, sizeof q);
      q.type = SDL_QUIT;
      SDL_PushEvent(&q);
    }
    fechar();
    return;
  }
  if (estado == AT_FALHOU) {
    if (i == 0) {
      SDL_LockMutex(mtx); estado = AT_PARADO; instPct = 0.0f; instPasso[0] = 0; SDL_UnlockMutex(mtx);
      if (!iniciarInstalacaoThread()) foco = focoInicialEstado(AT_PARADO);
      return;
    }
    fechar();
    return;
  }
  if (podeAgir() && i == 1 && iniciarInstalacaoThread()) return;
  fechar();
}
static void ponteiroForaF03(int a, int b) { (void)a; (void)b; fechar(); }
int atualizacao_teste_foco(void) { return foco; }

void atualizacao_desenhar(Uint32 agora) {
  (void)agora;
  if (atP5.estado == M21_FECHADO) return;

  modal21_p5_desenhar_fundo(&atP5, 1.0f);
  float ca = atP5.alfaConteudo;
  if (ca <= 0.01f) return;

  GfxRecorteAnt rec = modal21_p5_recorte_iniciar(&atP5);
  GfxRect box = atP5.destino;
  int est, etapa;
  float pct;
  char passo[48], tit[128], buf[256];
  SDL_LockMutex(mtx);
  est = estado;
  pct = instPct;
  snprintf(passo, sizeof passo, "%s", instPasso);
  SDL_UnlockMutex(mtx);
  etapa = etapaDe(est, passo);

  int red = anim_politica_reduzida || ajustes_animacoes_reduzidas();
  float cfA = modal21_crossfade(crossfadeMs, (float)AT_CROSSFADE_MS, red);
  float visA = ca * cfA;

  const char *ver = tagNova[0] ? tagNova : NV_VERSAO;
  float x = box.x + AT_PADX;
  float w = box.w - AT_PADX - MODAL21_FOLHA_DIR;

  if (aberto && ca > 0.5f && ponteiro_ativo()) {
    ponteiro_camada();
    ponteiro_alvo(0.0f, 0.0f, NV_TELA_W, NV_TELA_H, NULL, ponteiroForaF03, 0, 0);
    ponteiro_alvo(box.x, box.y, box.w, box.h, NULL, NULL, 0, 0);
  }

  if (est == AT_FALHOU) {
    snprintf(tit, sizeof tit, "%s", i18n("Não foi possível atualizar"));
    snprintf(buf, sizeof buf, i18n("O download parou antes de terminar. Você segue na %s e nada mudou."), NV_VERSAO);
    modal21_desenhar_erro(box, tit, buf, foco, visA);
    float by = box.y + box.h - MODAL21_FOLHA_BASE - MODAL21_BOTAO_H;
    float natW[2] = { modal21_botao_largura(i18n("Tentar de novo"), NULL) + MODAL21_FOLHA_BOTAO_FOLGA,
                      modal21_botao_largura(i18n("Fechar"), NULL) + MODAL21_FOLHA_BOTAO_FOLGA };
    float outW[2] = { natW[0], natW[1] };
    modal21_botoes_caber(w, 2, natW, outW);
    if (aberto && ca > 0.5f && ponteiro_ativo()) {
      ponteiro_alvo(x, by, outW[0], MODAL21_BOTAO_H, ponteiroBotao, ponteiroBotaoOk, 0, 0);
      ponteiro_alvo(x + outW[0] + MODAL21_BOTAO_GAP, by, outW[1], MODAL21_BOTAO_H, ponteiroBotao, ponteiroBotaoOk, 1, 0);
    }
    modal21_p5_recorte_encerrar(rec);
    return;
  }

  if (est == AT_PRONTO) snprintf(tit, sizeof tit, i18n("%s pronta"), ver);
  else if (est == AT_INSTALANDO) {
    snprintf(tit, sizeof tit, etapa >= 1 ? i18n("Instalando %s") : i18n("Baixando %s"), ver);
  } else {
    snprintf(tit, sizeof tit, i18n("Nuvio %s disponível"), ver);
  }

  float y = modal21_cabecalho_relogio(box, AT_PADX, box.y + AT_PADY, tit, ca);

  if (est == AT_PRONTO) {
    const char *msg = soEncenada
      ? i18n("Reiniciar leva cerca de 10 segundos. O que você via continua de onde parou.")
      : i18n("Atualizado. Feche e abra o app para usar.");
    txt_bloco_corta_bruto(TXT_PAPEL_BODY_L, msg, GFX_TOK_BYTES(NV_C_GLASS_FG),
                          x, y, w, MODAL21_LINHA, visA * GFX_TOK_A(NV_C_GLASS_FG_66), 3);
    float by = box.y + box.h - MODAL21_FOLHA_BASE - MODAL21_BOTAO_H;
    if (soEncenada) {
      const char *r0 = i18n("Depois"), *r1 = i18n("Reiniciar agora");
      float natW[2] = { modal21_botao_largura(r0, NULL), modal21_botao_largura(r1, NULL) };
      float outW[2] = { natW[0], natW[1] };
      modal21_botoes_dividir(w, 2, natW, outW);
      modal21_botao((GfxRect){ x, by, outW[0], MODAL21_BOTAO_H }, r0, NULL, foco == 0, MODAL21_BTN_NORMAL, visA);
      modal21_botao((GfxRect){ x + outW[0] + MODAL21_BOTAO_GAP, by, outW[1], MODAL21_BOTAO_H }, r1, NULL, foco == 1, MODAL21_BTN_NORMAL, visA);
      if (aberto && ca > 0.5f && ponteiro_ativo()) {
        ponteiro_alvo(x, by, outW[0], MODAL21_BOTAO_H, ponteiroBotao, ponteiroBotaoOk, 0, 0);
        ponteiro_alvo(x + outW[0] + MODAL21_BOTAO_GAP, by, outW[1], MODAL21_BOTAO_H, ponteiroBotao, ponteiroBotaoOk, 1, 0);
      }
    } else {
      const char *r0 = i18n("Fechar");
      float w0 = modal21_botao_largura(r0, NULL) + MODAL21_FOLHA_BOTAO_FOLGA;
      modal21_botao((GfxRect){ x, by, w0, MODAL21_BOTAO_H }, r0, NULL, 1, MODAL21_BTN_NORMAL, visA);
      if (aberto && ca > 0.5f && ponteiro_ativo())
        ponteiro_alvo(x, by, w0, MODAL21_BOTAO_H, ponteiroBotao, ponteiroBotaoOk, 0, 0);
    }
    modal21_p5_recorte_encerrar(rec);
    return;
  }

  // U1 / U2 / U3: tamanho/versao + ate 3 itens de changelog
  if (est == AT_PARADO) {
    if (podeAgir()) {
      if (anexoMb > 0) snprintf(buf, sizeof buf, i18n("Pronto para baixar · %d MB."), anexoMb);
      else snprintf(buf, sizeof buf, "%s", i18n("Pronto para baixar."));
    } else {
      snprintf(buf, sizeof buf, i18n("Você está na %s"), NV_VERSAO);
    }
    TxtLinha lVer = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, buf, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w);
    txt_desenhar_alpha(lVer, x, y + (MODAL21_LINHA - (float)lVer.h) * 0.5f, visA * GFX_TOK_A(NV_C_GLASS_FG_66));
    y += MODAL21_LINHA;
  }

  {
    char itens[3][140];
    int nIt = extrairChangelogItens(itens, 3);
    if (nIt > 0) {
      snprintf(buf, sizeof buf, i18n("Novidades da %s"), ver);
      TxtLinha lNov = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, buf, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w);
      txt_desenhar_alpha(lNov, x, y + 23.0f + (22.0f - (float)lNov.h) * 0.5f, visA * GFX_TOK_A(NV_C_GLASS_FG_66));
      y += 51.0f;
      notasH = (float)nIt * AT_LEADING;
      vistaH = notasH;
      for (int i = 0; i < nIt; i++) {
        float cy = y + (float)i * AT_LEADING + (AT_LEADING - 8.0f) * 0.5f;
        gfx_icone((GfxRect){ x, cy - 8.0f, 18.0f, 18.0f }, "aj_check",
                  GFX_TOK_RGB(NV_C_GLASS_FG), visA * GFX_TOK_A(NV_C_GLASS_FG_66));
        TxtLinha li = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, itens[i], GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 30.0f);
        txt_desenhar_alpha(li, x + 30.0f, cy - (float)li.h * 0.5f, visA * GFX_TOK_A(NV_C_GLASS_FG_88));
      }
      y += notasH - 8.0f;
    } else {
      notasH = 0.0f; vistaH = 0.0f;
    }
  }

  float by = box.y + box.h - MODAL21_FOLHA_BASE - MODAL21_BOTAO_H;
  if (est == AT_INSTALANDO) {
    y += 24.0f;
    if (pct >= 0.0f) {
      float p = pctDaEtapa(etapa, pct);
      float barH = 8.0f;
      gfx_cor((GfxRect){ x, y, w, barH }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * visA);
      if (w * p / 100.0f > 0.5f) {
        float fw = w * p / 100.0f;
        gfx_cor((GfxRect){ x, y, fw, barH }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), visA);
      }
      y += barH + 14.0f;
      snprintf(buf, sizeof buf, "%d%% · %s", (int)(p + 0.5f), fraseDaEtapa(etapa));
    } else {
      snprintf(buf, sizeof buf, "%s", fraseDaEtapa(etapa));
    }
    TxtLinha ls = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, buf, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w);
    txt_desenhar_alpha(ls, x, y, visA * GFX_TOK_A(NV_C_GLASS_FG_66));

    const char *r0 = i18n("Ocultar");
    float w0 = modal21_botao_largura(r0, NULL) + MODAL21_FOLHA_BOTAO_FOLGA;
    modal21_botao((GfxRect){ x, by, w0, MODAL21_BOTAO_H }, r0, NULL, 1, MODAL21_BTN_NORMAL, visA);
    if (aberto && ca > 0.5f && ponteiro_ativo())
      ponteiro_alvo(x, by, w0, MODAL21_BOTAO_H, ponteiroBotao, ponteiroBotaoOk, 0, 0);
  } else if (podeAgir()) {
    const char *r0 = i18n("Depois"), *r1 = i18n("Atualizar agora");
    float natW[2] = { modal21_botao_largura(r0, NULL) + MODAL21_FOLHA_BOTAO_FOLGA,
                      modal21_botao_largura(r1, NULL) + MODAL21_FOLHA_BOTAO_FOLGA };
    float outW[2] = { natW[0], natW[1] };
    modal21_botoes_caber(w, 2, natW, outW);   // weRF0: os dois no tamanho natural
    modal21_botao((GfxRect){ x, by, outW[0], MODAL21_BOTAO_H }, r0, NULL, foco == 0, MODAL21_BTN_NORMAL, visA);
    modal21_botao((GfxRect){ x + outW[0] + MODAL21_BOTAO_GAP, by, outW[1], MODAL21_BOTAO_H }, r1, NULL, foco == 1, MODAL21_BTN_NORMAL, visA);
    if (aberto && ca > 0.5f && ponteiro_ativo()) {
      ponteiro_alvo(x, by, outW[0], MODAL21_BOTAO_H, ponteiroBotao, ponteiroBotaoOk, 0, 0);
      ponteiro_alvo(x + outW[0] + MODAL21_BOTAO_GAP, by, outW[1], MODAL21_BOTAO_H, ponteiroBotao, ponteiroBotaoOk, 1, 0);
    }
  } else {
    GLuint q = qrPagina();
    float tx = x;
    y += 24.0f;
    if (q) {
      gfx_cor((GfxRect){ x, y, 128.0f, 128.0f }, 12.0f / 128.0f, GFX_TOK_RGB(NV_C_QR_PAPER), visA);
      gfx_rect((GfxRect){ x + 6.0f, y + 6.0f, 116.0f, 116.0f }, q, GFX_SNAP, 0, 0, 0, 0, 0, 0, 0, visA);
      tx = x + 128.0f + 18.0f;
    }
    TxtLinha l = txt_linha_corta_bruta(TXT_PAPEL_BODY, i18n("Baixe a versão nova no celular ou no computador:"),
                                       GFX_TOK_BYTES(NV_C_GLASS_FG), 255, box.x + box.w - AT_PADX - tx);
    TxtLinha u = txt_linha_corta_bruta(TXT_PAPEL_BODY_L_STRONG, paginaCurta(),
                                       GFX_TOK_BYTES(NV_C_GLASS_FG), 255, box.x + box.w - AT_PADX - tx);
    txt_desenhar_alpha(l, tx, y + 20.0f, visA * GFX_TOK_A(NV_C_GLASS_FG_66));
    txt_desenhar_alpha(u, tx, y + 54.0f, visA);

    const char *r0 = i18n("Fechar");
    float w0 = modal21_botao_largura(r0, NULL) + MODAL21_FOLHA_BOTAO_FOLGA;
    modal21_botao((GfxRect){ x, by, w0, MODAL21_BOTAO_H }, r0, NULL, 1, MODAL21_BTN_NORMAL, visA);
    if (aberto && ca > 0.5f && ponteiro_ativo())
      ponteiro_alvo(x, by, w0, MODAL21_BOTAO_H, ponteiroBotao, ponteiroBotaoOk, 0, 0);
  }
  modal21_p5_recorte_encerrar(rec);
}
