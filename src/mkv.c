#include "mkv.h"
#include "mkv_dts.h"
#include "rede.h"
#ifdef NV_RUST_MKVCORE
#include "mkvcore.h"
#endif
#include <stdint.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <regex.h>
#include <pthread.h>

// Quanto do arquivo baixar. O elemento Tracks fica logo apos o SeekHead e o
// Info, antes do primeiro Cluster — na pratica dentro dos primeiros 200 KB.
//
// 320 KB e nao 2 MB. Os 2 MB eram "folga larga" para remux com capa embutida
// antes do Tracks, e custavam caro no unico momento em que esta leitura
// acontece: COM O VIDEO JA TOCANDO, pela mesma conexao e do mesmo servidor.
// MEDIDO na TV do dono — a leitura terminou aos 45,9 s e o buffer entrou em
// falta 1,6 s depois, caindo a 2,8 s e levando 9 s para se recuperar.
//
// O caso que os 2 MB cobriam (capa antes do Tracks) e raro; o custo era pago
// em TODA reproducao. Perder o idioma num arquivo desses e melhor que engasgar
// o video em todos.
#define MKV_TRECHO  (320L * 1024)

// --- capitulos: idioma do nome e ordem (C e nucleo Rust) ----------------------
//
// NOME DO CAPITULO NO IDIOMA DO APP. Um ChapterAtom pode ter um ChapterDisplay
// por idioma (ChapLanguage ISO 639-2 "swe", ou ChapLanguageBCP47 "sv-SE"; sem
// nenhum dos dois o Matroska diz "eng"). Vale: o idioma do app > ingles > o
// primeiro. `capPref` aponta para uma das listas fixas abaixo (troca atomica de
// ponteiro: o player escreve, o fio do capmkv le).
static const char *const CAP_PREFS[][2] = {
  { "en", "en,eng" }, { "pt", "pt,por,pob" }, { "ro", "ro,rum,ron" }, { "uk", "uk,ukr" },
  { "ru", "ru,rus" }, { "fr", "fr,fre,fra" }, { "de", "de,ger,deu" }, { "es", "es,spa" },
  { "it", "it,ita" }, { "nl", "nl,dut,nld" }, { "pl", "pl,pol" }, { "tr", "tr,tur" },
  { "sv", "sv,swe" }, { "da", "da,dan" }, { "no", "no,nor,nob,nno" }, { "cs", "cs,cze,ces" },
  { "sk", "sk,slo,slk" }, { "sl", "sl,slv" }, { "hu", "hu,hun" }, { "lt", "lt,lit" },
  { "bs", "bs,bos" }, { "sr", "sr,srp" }, { "bg", "bg,bul" }, { "el", "el,gre,ell" },
  { "id", "id,ind" }, { "vi", "vi,vie" }, { "ja", "ja,jpn" }, { "zh", "zh,chi,zho" },
  { "ar", "ar,ara" },
};
static const char *capPref = "";
void mkv_capitulos_idioma(const char *iso) {
  const char *l = "";
  size_t i;
  for (i = 0; iso && i < sizeof CAP_PREFS / sizeof CAP_PREFS[0]; i++)
    if (!strncasecmp(iso, CAP_PREFS[i][0], 2)) { l = CAP_PREFS[i][1]; break; }
  __atomic_store_n(&capPref, l, __ATOMIC_RELEASE);
}
__attribute__((unused)) static const char *capitulos_pref(void) {
  return __atomic_load_n(&capPref, __ATOMIC_ACQUIRE);
}
// `cod` (ate '-' ou '_') e um dos itens de `lista` ("sv,swe")?
static int capLangNa(const char *cod, const char *lista) {
  size_t n = 0;
  while (cod[n] && cod[n] != '-' && cod[n] != '_') n++;
  if (!n) return 0;
  while (*lista) {
    const char *f = strchr(lista, ',');
    size_t k = f ? (size_t)(f - lista) : strlen(lista);
    if (k == n && !strncasecmp(cod, lista, n)) return 1;
    lista += k + (f ? 1 : 0);
  }
  return 0;
}
// 3 = idioma do app, 2 = ingles (ou sem idioma: o padrao do Matroska), 1 = outro.
__attribute__((unused)) static int capitulos_nota(const char *lang, const char *bcp, const char *pref) {
  const char *cod = bcp && bcp[0] ? bcp : lang && lang[0] ? lang : "eng";
  if (pref && pref[0] && capLangNa(cod, pref)) return 3;
  if (capLangNa(cod, "en,eng")) return 2;
  return 1;
}
// Ordena por inicio (estavel) e tira inicio repetido: o player e as regras de
// segmento contam com a lista em ordem (NuvioTV PlayerChapters.normalize).
static int capitulos_normalizar(MkvCap *c, int n) {
  int i, j, k = 0;
  for (i = 1; i < n; i++) {
    MkvCap t = c[i];
    for (j = i; j > 0 && c[j - 1].inicio > t.inicio; j--) c[j] = c[j - 1];
    c[j] = t;
  }
  for (i = 0; i < n; i++)
    if (!k || c[i].inicio != c[k - 1].inicio) c[k++] = c[i];
  return k;
}

#ifndef NV_RUST_MKVCORE
// --- EBML: inteiros de tamanho variavel --------------------------------------
//
// O primeiro byte diz, pela posicao do bit 1 mais alto, quantos bytes o numero
// ocupa. No ID esse bit FAZ PARTE do valor (por isso os IDs sao escritos como
// 0x1A45DFA3); no TAMANHO ele e mascara e sai fora. Trocar os dois e o erro
// classico de quem escreve isto pela primeira vez, e o sintoma e a arvore
// inteira sair deslocada.
static int larguraDe(unsigned char b) {
  int i;
  for (i = 0; i < 8; i++) if (b & (0x80 >> i)) return i + 1;
  return 0;                       // byte 0x00: invalido em EBML
}

// Le um ID (mantendo o bit marcador). 0 e o fim ou dado invalido.
static unsigned long lerId(const unsigned char *p, long resta, int *usou) {
  int w, i;
  unsigned long v;
  if (resta < 1) return 0;
  w = larguraDe(p[0]);
  if (w < 1 || w > 4 || resta < w) return 0;
  v = 0;
  for (i = 0; i < w; i++) v = (v << 8) | p[i];
  *usou = w;
  return v;
}

// Le um TAMANHO (removendo o bit marcador). Devolve -1 no invalido e -2 no
// tamanho "desconhecido" (todos os bits de dado em 1), que Segment usa em
// arquivo transmitido ao vivo — ali a leitura continua DENTRO do elemento em
// vez de pular por cima dele.
static long lerTam(const unsigned char *p, long resta, int *usou) {
  int w, i;
  uint64_t v;     // 64 bits: em ILP32 (webOS ARM32, Tizen armv7, wasm) `long` perde os 8 bytes
  int todosUm = 1;
  if (resta < 1) return -1;
  w = larguraDe(p[0]);
  if (w < 1 || w > 8 || resta < w) return -1;
  v = p[0] & (0xFF >> w);
  if ((unsigned char)(p[0] & (0xFF >> w)) != (unsigned char)(0xFF >> w)) todosUm = 0;
  for (i = 1; i < w; i++) {
    if (p[i] != 0xFF) todosUm = 0;
    v = (v << 8) | p[i];
  }
  *usou = w;
  if (todosUm) return -2;
  // SATURA em LONG_MAX em vez de dar a volta (negativo, ou so os 32 bits baixos
  // em ILP32): um Segment de >2 GiB continua sendo "enorme" e a descida nele
  // funciona, e um elemento com tamanho absurdo cai em `tam > n - o`, nunca em
  // aritmetica que passe do fim do buffer. Quem soma tamanhos compara por
  // `tam > resta`, nao por `o + tam > n` (estouro com tam perto de LONG_MAX).
  if (v > (uint64_t)LONG_MAX) return LONG_MAX;
  return (long)v;
}

// 64 BITS DE PROPOSITO (unsigned long tem 32 na TV ARM de 32 bits). O
// ChapterTimeStart vem em NANOSSEGUNDOS: 7405 s sao 7,4e12, e em 32 bits o
// valor dava a volta a cada 4,29 s. Era o "creditos nomeados em 0s, ultimo
// \"End Credits\" em 0s" do log da C9 (capitulo final de um filme de 7712 s).
static uint64_t lerUint(const unsigned char *p, long n) {
  uint64_t v = 0;
  long i;
  if (n < 1 || n > 8) return 0;
  for (i = 0; i < n; i++) v = (v << 8) | p[i];
  return v;
}

static void lerTexto(const unsigned char *p, long n, char *dst, size_t tam) {
  size_t k = (size_t)n;
  if (k > tam - 1) k = tam - 1;
  memcpy(dst, p, k);
  dst[k] = 0;
  // O Matroska preenche string com NUL a direita; cortar aqui evita que o
  // resto do campo vire lixo na tela.
  { size_t i; for (i = 0; i < k; i++) if (dst[i] == 0) { dst[i] = 0; break; } }
}

// --- ids que interessam ------------------------------------------------------
#define ID_SEGMENT     0x18538067UL
#define ID_TRACKS      0x1654AE6BUL
#define ID_TRACKENTRY  0xAEUL
#define ID_TRACKNUMBER 0xD7UL
#define ID_TRACKTYPE   0x83UL
#define ID_LANGUAGE    0x22B59CUL     // Language (ISO 639-2), o classico
#define ID_LANG_BCP47  0x22B59DUL     // LanguageBCP47 ("pt-BR"), mais novo
#define ID_NAME        0x536EUL
#define ID_CODECID     0x86UL
#define ID_FLAGFORCED  0x55AAUL      // FlagForced: faixa so de letreiros/falas estrangeiras
#define ID_FLAGHEARING 0x55ABUL      // FlagHearingImpaired: SDH (#287)
#define ID_AUDIO       0xE1UL        // Audio (mestre dentro da TrackEntry)
#define ID_CHANNELS    0x9FUL        // Audio > Channels
#define ID_DEFAULTDUR  0x23E383UL    // TrackEntry > DefaultDuration (ns por quadro)
#define ID_VIDEO       0xE0UL        // TrackEntry > Video
#define ID_COLOUR      0x55B0UL      // Video > Colour
#define ID_TRANSFER    0x55BAUL      // Colour > TransferCharacteristics
#define ID_MATRIZ      0x55B1UL      // Colour > MatrixCoefficients
#define ID_FAIXACOR    0x55B9UL      // Colour > Range
#define ID_BLOCKADDMAP 0x41E4UL      // BlockAdditionMapping (Dolby Vision config)
#define ID_BLOCKADDTYPE 0x41E7UL     // BlockAddIDType: 'dvcC' / 'dvvC'
#define ID_BLOCKADDDATA 0x41EDUL     // BlockAddIDExtraData: the DOVI record
#define ID_CODECPRIV   0x63A2UL      // CodecPrivate (hvcC no HEVC)

// hvcC (ISO/IEC 14496-15): lengthSizeMinusOne no byte 21, numOfArrays no 22,
// depois arrays {tipo&0x3F, u16 numNalus, {u16 len, NAL}...}. Marca se algum
// array e de NAL tipo 62 (RPU de Dolby Vision) — lugar NAO padrao, mas e o
// unico outro canto do cabecalho onde um remux poderia ter posto o DV.
static void lerHvcc(const unsigned char *v, long n, MkvFaixa *f) {
  long o;
  int a, nA;
  if (n < 23 || v[0] != 1) return;
  f->nalTam = (v[21] & 3) + 1;
  nA = v[22];
  o = 23;
  for (a = 0; a < nA && o + 3 <= n; a++) {
    int tipo = v[o] & 0x3F, k, nN = (v[o + 1] << 8) | v[o + 2];
    o += 3;
    if (tipo == 62) f->hvccNal62 = 1;
    for (k = 0; k < nN && o + 2 <= n; k++) o += 2 + ((v[o] << 8) | v[o + 1]);
  }
}

// Le os TrackEntry de dentro de um Tracks ja localizado.
static int lerTracks(const unsigned char *p, long n, MkvFaixa *saida, int max) {
  long o = 0;
  int achou = 0;
  while (o < n && achou < max) {
    int ui = 0, ut = 0;
    unsigned long id = lerId(p + o, n - o, &ui);
    long tam;
    if (!id) break;
    tam = lerTam(p + o + ui, n - o - ui, &ut);
    if (tam < 0) break;
    o += ui + ut;
    if (tam > n - o) break;
    if (id == ID_TRACKENTRY) {
      MkvFaixa f;
      long q = 0;
      memset(&f, 0, sizeof f);
      while (q < tam) {
        int vi = 0, vt = 0;
        unsigned long fid = lerId(p + o + q, tam - q, &vi);
        long ftam;
        if (!fid) break;
        ftam = lerTam(p + o + q + vi, tam - q - vi, &vt);
        if (ftam < 0) break;
        q += vi + vt;
        if (ftam > tam - q) break;
        { const unsigned char *v = p + o + q;
          if (fid == ID_TRACKNUMBER) f.numero = (int)lerUint(v, ftam);
          else if (fid == ID_TRACKTYPE) f.tipo = (int)lerUint(v, ftam);
          else if (fid == ID_LANGUAGE || fid == ID_LANG_BCP47) {
            // BCP47 ganha do ISO 639-2 quando os dois existem: "pt-BR" diz
            // mais que "por", e e o que o dono quer ver na lista.
            if (fid == ID_LANG_BCP47 || !f.idioma[0])
              lerTexto(v, ftam, f.idioma, sizeof f.idioma);
          }
          else if (fid == ID_NAME)    lerTexto(v, ftam, f.nome,  sizeof f.nome);
          else if (fid == ID_CODECID) lerTexto(v, ftam, f.codec, sizeof f.codec);
          else if (fid == ID_CODECPRIV) { f.cpN = ftam; lerHvcc(v, ftam, &f); }
          else if (fid == ID_FLAGFORCED) f.forcado = lerUint(v, ftam) != 0;
          else if (fid == ID_DEFAULTDUR) f.quadroNs = (unsigned long long)lerUint(v, ftam);
          // Video > Colour > TransferCharacteristics: PQ/HLG = HDR (correcao da legenda).
          else if (fid == ID_VIDEO) {
            long r = 0;
            while (r < ftam) {
              int ai = 0, at = 0;
              unsigned long aid = lerId(v + r, ftam - r, &ai);
              long atam;
              if (!aid) break;
              atam = lerTam(v + r + ai, ftam - r - ai, &at);
              if (atam < 0 || r + ai + at + atam > ftam) break;
              r += ai + at;
              if (aid == ID_COLOUR) {
                long c = 0;
                while (c < atam) {
                  int ci = 0, ct = 0;
                  unsigned long cid = lerId(v + r + c, atam - c, &ci);
                  long ctam;
                  if (!cid) break;
                  ctam = lerTam(v + r + c + ci, atam - c - ci, &ct);
                  if (ctam < 0 || c + ci + ct + ctam > atam) break;
                  c += ci + ct;
                  if (cid == ID_TRANSFER) f.transferencia = (int)lerUint(v + r + c, ctam);
                  else if (cid == ID_MATRIZ) f.matriz = (int)lerUint(v + r + c, ctam);
                  else if (cid == ID_FAIXACOR) f.faixaCor = (int)lerUint(v + r + c, ctam);
                  c += ctam;
                }
              }
              r += atam;
            }
          }
          else if (fid == ID_FLAGHEARING) f.sdh = lerUint(v, ftam) != 0;
          // Channels mora um nivel abaixo, em Audio. O .tpk nao tem outra
          // fonte para "5.1" (o Tizen.Multimedia.Player so da o idioma, #206).
          else if (fid == ID_AUDIO) {
            long r = 0;
            while (r < ftam) {
              int ai = 0, at = 0;
              unsigned long aid = lerId(v + r, ftam - r, &ai);
              long atam;
              if (!aid) break;
              atam = lerTam(v + r + ai, ftam - r - ai, &at);
              if (atam < 0 || atam > ftam - r - ai - at) break;
              r += ai + at;
              if (aid == ID_CHANNELS) f.canais = (int)lerUint(v + r, atam);
              r += atam;
            }
          }
          // DOVIDecoderConfigurationRecord (ETSI/Dolby): version major, minor,
          // then profile(7) level(6) rpu(1) el(1) bl(1), compatibility id(4).
          else if (fid == ID_BLOCKADDMAP) {
            long r = 0;
            unsigned long tipo = 0;
            const unsigned char *dado = NULL;
            long dadoN = 0;
            while (r < ftam) {
              int ai = 0, at = 0;
              unsigned long aid = lerId(v + r, ftam - r, &ai);
              long atam;
              if (!aid) break;
              atam = lerTam(v + r + ai, ftam - r - ai, &at);
              if (atam < 0 || atam > ftam - r - ai - at) break;
              r += ai + at;
              if (aid == ID_BLOCKADDTYPE) tipo = (unsigned long)lerUint(v + r, atam);
              else if (aid == ID_BLOCKADDDATA) { dado = v + r; dadoN = atam; }
              r += atam;
            }
            f.bamN++; f.bamTipo = tipo;
            if ((tipo == 0x64766343UL || tipo == 0x64767643UL) && dado && dadoN >= 5) {
              f.dvPerfil = dado[2] >> 1;
              f.dvNivel  = ((dado[2] & 1) << 5) | (dado[3] >> 3);
              f.dvRpu    = (dado[3] >> 2) & 1;
              f.dvEl     = (dado[3] >> 1) & 1;
              f.dvBl     = dado[3] & 1;
              f.dvCompat = dado[4] >> 4;
            }
          } }
        q += ftam;
      }
      f.entradaInteira = q == tam;
      if (f.numero > 0) saida[achou++] = f;
    }
    o += tam;
  }
  return achou;
}

// --- capitulos ---------------------------------------------------------------
#define ID_CHAPTERS    0x1043A770UL
#define ID_EDITION     0x45B9UL
#define ID_CHAPATOM    0xB6UL
#define ID_CHAPSTART   0x91UL
#define ID_CHAPDISPLAY 0x80UL
#define ID_CHAPSTRING  0x85UL

// ChapterTimeStart e em NANOSSEGUNDOS ABSOLUTOS, e nao em unidades de
// TimecodeScale — e a excecao do formato, e trocar os dois daria um numero mil
// vezes errado sem parecer errado (um filme de 105 min viraria 105 ms).
#define ID_CHAPHIDDEN  0x98UL
#define ID_CHAPENABLED 0x4598UL
#define ID_CHAPLANG    0x437CUL
#define ID_CHAPBCP47   0x437DUL
#define ID_EDHIDDEN    0x45BDUL
#define ID_EDDEFAULT   0x45DBUL

// Um elemento-filho a cada chamada: devolve o id (0 = fim/invalido), o dado em
// *v/*vn e avanca *q. Os mesmos limites de antes (nada passa de `n`).
static unsigned long filho(const unsigned char *p, long n, long *q, const unsigned char **v, long *vn) {
  int ui = 0, ut = 0;
  unsigned long id;
  long tam;
  if (*q >= n) return 0;
  id = lerId(p + *q, n - *q, &ui);
  if (!id) return 0;
  tam = lerTam(p + *q + ui, n - *q - ui, &ut);
  if (tam < 0 || tam > n - *q - ui - ut) return 0;
  *v = p + *q + ui + ut; *vn = tam;
  *q += ui + ut + tam;
  return id;
}
static int flagDe(const unsigned char *p, long n, unsigned long quer, int padrao) {
  long q = 0, vn;
  const unsigned char *v;
  unsigned long id;
  while ((id = filho(p, n, &q, &v, &vn)) != 0)
    if (id == quer) return lerUint(v, vn) != 0;
  return padrao;
}

// Um ChapterAtom: inicio, nome no idioma preferido, e se aparece (escondido ou
// desligado nao entra, como no NuvioTV). Devolve 1 quando vale.
static int lerAtomo(const unsigned char *p, long n, MkvCap *c) {
  long q = 0, vn;
  const unsigned char *v;
  unsigned long id;
  int temInicio = 0, melhor = 0;
  const char *pref = capitulos_pref();
  memset(c, 0, sizeof *c);
  while ((id = filho(p, n, &q, &v, &vn)) != 0) {
    if (id == ID_CHAPSTART) { c->inicio = (double)lerUint(v, vn) / 1000000000.0; temInicio = 1; }
    else if (id == ID_CHAPHIDDEN && lerUint(v, vn)) return 0;
    else if (id == ID_CHAPENABLED && vn > 0 && !lerUint(v, vn)) return 0;
    else if (id == ID_CHAPDISPLAY) {
      // Varios ChapterDisplay = o mesmo nome em varios idiomas. Antes ficava o
      // ULTIMO (um arquivo ingles + russo mostrava o russo).
      long r = 0, dn;
      const unsigned char *d;
      unsigned long did;
      char nome[sizeof c->nome] = "", lang[16] = "", bcp[16] = "";
      while ((did = filho(v, vn, &r, &d, &dn)) != 0) {
        if (did == ID_CHAPSTRING) lerTexto(d, dn, nome, sizeof nome);
        else if (did == ID_CHAPLANG) lerTexto(d, dn, lang, sizeof lang);
        else if (did == ID_CHAPBCP47) lerTexto(d, dn, bcp, sizeof bcp);
      }
      if (nome[0]) {
        int nota = capitulos_nota(lang, bcp, pref);
        if (nota > melhor) { melhor = nota; memcpy(c->nome, nome, sizeof c->nome); }
      }
    }
  }
  return temInicio;
}

static int lerAtomos(const unsigned char *p, long n, MkvCap *saida, int max) {
  long q = 0, vn;
  const unsigned char *v;
  unsigned long id;
  int achou = 0;
  while (achou < max && (id = filho(p, n, &q, &v, &vn)) != 0) {
    MkvCap c;   // so escreve na saida o que vale (como antes e como o Rust)
    if (id == ID_CHAPATOM && lerAtomo(v, vn, &c)) saida[achou++] = c;
  }
  return achou;
}

// O conteudo de um Chapters: a edicao marcada como padrao, senao a primeira que
// nao e escondida (NuvioTV MatroskaChapterParser). Sem EditionEntry nenhum,
// atomos soltos no proprio Chapters. Ordenado por inicio, sem inicio repetido.
static int lerCapitulos(const unsigned char *p, long n, MkvCap *saida, int max) {
  long q = 0, vn, en = -1;
  const unsigned char *v, *ed = NULL;
  unsigned long id;
  int edicoes = 0, achou;
  while ((id = filho(p, n, &q, &v, &vn)) != 0) {
    if (id != ID_EDITION) continue;
    edicoes++;
    if (flagDe(v, vn, ID_EDHIDDEN, 0)) continue;
    if (!ed) { ed = v; en = vn; }
    if (flagDe(v, vn, ID_EDDEFAULT, 0)) { ed = v; en = vn; break; }
  }
  if (ed) achou = lerAtomos(ed, en, saida, max);
  else achou = edicoes ? 0 : lerAtomos(p, n, saida, max);
  return capitulos_normalizar(saida, achou);
}

#endif  // !NV_RUST_MKVCORE (EBML core: rust/mkvcore)

// Anda pela arvore ate achar Tracks. Entra em Segment (que e um contentor
// gigante) e PULA o resto — sem o pulo a busca varreria byte a byte e casaria
// com qualquer coincidencia dentro dos dados de video.
// 1 quando a ultima acharTracks achou Tracks CORTADO pelo fim do trecho (lista
// incompleta). So mkv_faixas_do_trecho olha: ali o trecho e o da pre-busca, e
// lista incompleta manda a sonda para a rede como antes.
static int tracksCortado;
// Para o mkv_diag: Tracks visto na ultima acharTracks, e o tamanho declarado.
static int tkAchado;
static long tkTam;
// 1 quando a ultima acharTracks deixou o Tracks fora da janela e o SeekHead
// diz onde ele mora — o caso do #483, resolvido por mkv_tracks_alem.
static int tracksNaoVisto;
// Onde o Chapters mora, pelo SeekHead (203-capitulos): posicao ABSOLUTA no
// arquivo (-1 = o SeekHead nao disse). 64 bits: Chapters no fim de um remux de
// mais de 2 GB nao cabe num long de 32 bits. `posTracks` idem para o Tracks.
static long long segIni, posChapters, posTracks;
#ifdef NV_RUST_MKVCORE
// Mesma busca, feita pelo nucleo Rust (rust/mkvcore): o estado que a versao C
// deixa em statics volta por NvMkvScan e e copiado para os daqui.
static int acharTracks(const unsigned char *p, long n, MkvFaixa *saida, int max,
                       MkvCap *caps, int maxCaps, int *nCaps) {
  NvMkvScan sc;
  int nFaixas = nv_mkvcore_achar_tracks(p, n, saida, max, caps, maxCaps, capitulos_pref(), &sc);
  if (nCaps) *nCaps = caps ? capitulos_normalizar(caps, sc.n_caps) : sc.n_caps;
  tracksCortado = sc.tracks_cortado;
  tkAchado = sc.tk_achado;
  tkTam = (long)sc.tk_tam;
  segIni = sc.seg_ini;
  posChapters = sc.pos_chapters;
  posTracks = sc.pos_tracks;
  tracksNaoVisto = sc.tracks_nao_visto;
  if (sc.tracks_cortado) {
    printf("[mkv] Tracks tem %lld bytes e o trecho baixado acaba em %lld: %d faixa(s) lidas, lista pode estar incompleta\n",
           sc.tk_tam, sc.tk_disp, nFaixas);
    fflush(stdout);
  }
  return nFaixas;
}

// Os testes que incluem este .c chamam lerCapitulos pelo nome; o corpo mora no
// nucleo Rust.
__attribute__((unused))
static int lerCapitulos(const unsigned char *p, long n, MkvCap *saida, int max) {
  return capitulos_normalizar(saida, nv_mkvcore_capitulos(p, n, saida, max, capitulos_pref()));
}
#else
#define ID_SEEKHEAD 0x114D9B74UL
#define ID_SEEK     0x4DBBUL
#define ID_SEEKID   0x53ABUL
#define ID_SEEKPOS  0x53ACUL

static void lerSeekHead(const unsigned char *p, long n) {
  long o = 0;
  while (o < n) {
    int ui = 0, ut = 0;
    unsigned long id = lerId(p + o, n - o, &ui);
    long tam;
    if (!id) return;
    tam = lerTam(p + o + ui, n - o - ui, &ut);
    if (tam < 0) return;
    o += ui + ut;
    if (tam > n - o) return;
    if (id == ID_SEEK) {
      unsigned long alvo = 0;
      long long pos = -1;
      long q = 0;
      while (q < tam) {
        int vi = 0, vt = 0;
        unsigned long fid = lerId(p + o + q, tam - q, &vi);
        long ftam;
        if (!fid) break;
        ftam = lerTam(p + o + q + vi, tam - q - vi, &vt);
        if (ftam < 0) break;
        q += vi + vt;
        if (ftam > tam - q) break;
        if (fid == ID_SEEKID) alvo = (unsigned long)lerUint(p + o + q, ftam);
        else if (fid == ID_SEEKPOS) pos = (long long)lerUint(p + o + q, ftam);
        q += ftam;
      }
      if (pos < 0) continue;
      if (alvo == ID_CHAPTERS) posChapters = segIni + pos;
      else if (alvo == ID_TRACKS) posTracks = segIni + pos;
    }
    o += tam;
  }
}

static int acharTracks(const unsigned char *p, long n, MkvFaixa *saida, int max,
                       MkvCap *caps, int maxCaps, int *nCaps) {
  long o = 0;
  int nFaixas = 0;
  if (nCaps) *nCaps = 0;
  tracksCortado = 0; tracksNaoVisto = 0;
  tkAchado = 0; tkTam = 0;
  segIni = 0; posChapters = -1; posTracks = -1;
  while (o < n) {
    int ui = 0, ut = 0;
    unsigned long id = lerId(p + o, n - o, &ui);
    long tam;
    if (!id) break;
    tam = lerTam(p + o + ui, n - o - ui, &ut);
    if (tam == -1) break;
    o += ui + ut;
    if (id == ID_SEGMENT || tam == -2) {
      // Segment: descer para dentro. Tamanho desconhecido idem — nao ha por
      // onde pular.
      if (id == ID_SEGMENT) { segIni = o; continue; }
      break;
    }
    if (id == ID_SEEKHEAD && tam <= n - o) lerSeekHead(p + o, tam);
    if (id == ID_TRACKS) {
      long disp = n - o;
      long t = tam > disp ? disp : tam;   // cabecalho maior que o trecho baixado
      tkAchado = 1; tkTam = tam;
      nFaixas = lerTracks(p + o, t, saida, max);
      // Tracks cortado pelo trecho: a lista sai INCOMPLETA e o casamento pelo
      // ordinal (mkv_casar_legendas) vai dar "nenhum" — dizer isso no log e o
      // que separa "arquivo esquisito" de "trecho curto" no #92.
      if (tam > disp) {
        tracksCortado = 1;
        printf("[mkv] Tracks tem %ld bytes e o trecho baixado acaba em %ld: %d faixa(s) lidas, lista pode estar incompleta\n",
               tam, disp, nFaixas);
        fflush(stdout);
      }
      // NAO devolve aqui: Chapters vem DEPOIS de Tracks no arquivo, e sair no
      // primeiro achado era o que deixava os capitulos para tras.
      if (!caps || tam > disp) break;
      o += tam;
      continue;
    }
    if (id == ID_CHAPTERS && caps && maxCaps > 0) {
      long disp = n - o;
      // Chapters CORTADO pelo trecho: lista pela metade erra o "ultimo
      // capitulo". Fica para a leitura por SeekHead (mkv_capitulos_alem).
      if (tam > disp) { posChapters = o - ui - ut; break; }
      if (nCaps) *nCaps = lerCapitulos(p + o, tam, caps, maxCaps);
      posChapters = -1;
      break;
    }
    if (tam > n - o) break;  // elemento passa do que baixamos
    o += tam;
  }
  // #483: Tracks alem da janela (remux remontado por mkvpropedit, com um
  // Attachments grande ou o primeiro Cluster antes dele). A busca parou nesse
  // elemento com 0 faixas — ou leu um Tracks cortado — e toda legenda ficava
  // "codec=?", devolvendo a faixa ao renderizador da TV (texto simples, falas
  // caindo). O SeekHead diz onde o Tracks mora; mkv_tracks_alem busca num Range.
  if (posTracks >= 0 && (nFaixas == 0 || tracksCortado)) tracksNaoVisto = 1;
  return nFaixas;
}
#endif  // NV_RUST_MKVCORE

// Segment > Info > Duration (owner 14/11): TorBox lists every HLS segment as
// 5 s, so its burned stream reports up to 5 s more than the file; video_tpk.c
// uses the file's own length. Self-contained (the C and Rust cores alike).
static double ultimaDuracao;
double mkv_ultima_duracao(void) { return ultimaDuracao; }
static int dVint(const unsigned char *p, long n, int tiraMarca, unsigned long long *v) {
  int k = 1;
  unsigned long long x;
  if (n < 1 || !p[0]) return 0;
  while (k <= 8 && !(p[0] & (0x80 >> (k - 1)))) k++;
  if (k > 8 || k > n) return 0;
  x = tiraMarca ? (p[0] & (0xFFu >> k)) : p[0];
  for (int i = 1; i < k; i++) x = (x << 8) | p[i];
  if (tiraMarca && x == (1ULL << (7 * k)) - 1) x = ~0ULL;   // unknown size
  *v = x;
  return k;
}
static void lerDuracao(const unsigned char *p, long n) {
  long o = 0;
  ultimaDuracao = 0;
  while (o < n) {
    unsigned long long id, tam;
    int ki = dVint(p + o, n - o, 0, &id), kt;
    if (!ki) return;
    kt = dVint(p + o + ki, n - o - ki, 1, &tam);
    if (!kt) return;
    o += ki + kt;
    if (id == 0x18538067ULL) continue;                      // Segment: inside
    if (tam == ~0ULL || (unsigned long long)o + tam > (unsigned long long)n) return;
    if (id == 0x1549A966ULL) {                              // Info
      long q = o, fim = o + (long)tam;
      double dur = 0;
      unsigned long long escala = 1000000ULL;
      while (q < fim) {
        unsigned long long fid, ft, b = 0;
        int a = dVint(p + q, fim - q, 0, &fid), c;
        if (!a) break;
        c = dVint(p + q + a, fim - q - a, 1, &ft);
        if (!c || ft == ~0ULL || (unsigned long long)(q + a + c) + ft > (unsigned long long)fim) break;
        q += a + c;
        for (unsigned long long k = 0; k < ft && k < 8; k++) b = (b << 8) | p[q + (long)k];
        if (fid == 0x2AD7B1ULL) escala = b;
        else if (fid == 0x4489ULL && ft == 4) { unsigned v = (unsigned)b; float f; memcpy(&f, &v, 4); dur = f; }
        else if (fid == 0x4489ULL && ft == 8) { double d; memcpy(&d, &b, 8); dur = d; }
        q += (long)ft;
      }
      if (dur > 0 && escala > 0) ultimaDuracao = dur * (double)escala / 1e9;
      return;
    }
    if (id == 0x1654AE6BULL || id == 0x1F43B675ULL) return;  // Tracks / Cluster: Info comes first
    o += (long)tam;
  }
}

// O capitulo dos creditos: primeiro pelo NOME, depois pela posicao.
//
// Pelo nome cobre os lancamentos que etiquetam ("End Credits", "Creditos",
// "Outro"). Sem nome util, vale o ULTIMO capitulo — mas so quando ele comeca
// no ultimo quarto do arquivo: em disco com capitulo a cada 5 minutos o ultimo
// e uma cena qualquer, e trata-lo como creditos poria o painel no meio do
// terceiro ato.
//
// O ULTIMO NOME QUE CASA, e nao o primeiro (#115). Remux com "Opening Credits"
// aos 90 s e "End Credits" no fim e comum, e o primeiro casamento punha o
// painel de relacionados no comeco do filme. Varre de tras para frente.
// Nome em minusculas ASCII (o acento de "créditos" fica como esta).
static void nomeMinusculo(const char *nome, char *m, size_t tam) {
  size_t j;
  snprintf(m, tam, "%s", nome);
  for (j = 0; m[j]; j++)
    if (m[j] >= 'A' && m[j] <= 'Z') m[j] = (char)(m[j] - 'A' + 'a');
}
// `palavra` aparece em `m` como palavra inteira (nao "ed" dentro de "bed").
static int temPalavra(const char *m, const char *palavra) {
  size_t n = strlen(palavra);
  const char *p = m;
  while ((p = strstr(p, palavra)) != NULL) {
    int antes = p == m || !((p[-1] >= 'a' && p[-1] <= 'z') || (p[-1] >= '0' && p[-1] <= '9'));
    char d = p[n];
    int depois = !((d >= 'a' && d <= 'z') || (d >= '0' && d <= '9'));
    if (antes && depois) return 1;
    p += n;
  }
  return 0;
}
// Capitulo de ABERTURA que tambem diz "credits" ("Opening Credits", "OP"):
// nao e o fim. 2.0.3.
static int nomeAbertura(const char *m) {
  return strstr(m, "opening") || strstr(m, "intro") || strstr(m, "abertura") ||
         temPalavra(m, "op");
}
// Previa do proximo episodio (anime: "Preview", "Next Episode", "Yokoku"):
// vem DEPOIS do ED e nao e o inicio dos creditos.
static int nomePrevia(const char *m) {
  // "PV" so como palavra (anime: a previa curta do proximo episodio).
  return temPalavra(m, "pv") || strstr(m, "preview") || strstr(m, "next episode") || strstr(m, "next time") ||
         strstr(m, "yokoku") || strstr(m, "avance") || strstr(m, "previa") ||
         strstr(m, "prévia");
}

// Nomes EXTRA (os que o master ja aceitava): so valem para o tipo em que
// nenhum capitulo casou pela regra estrita do NuvioTV (mkv_segmentos).
static int nomeCreditosExtra(const char *m) {
  static const char *NOMES[] = { "credit", "cr\xc3\xa9" "dit", "credito", "cr\xc3\xa9" "dito",
                                 "end title", "outro", "encerrament", "ending" };
  int k;
  if (nomeAbertura(m)) return 0;
  // ANIME (2.0.3): "Ending" e "ED" sao os creditos. "ED" so como palavra.
  if (temPalavra(m, "ed")) return 1;
  for (k = 0; k < (int)(sizeof NOMES / sizeof NOMES[0]); k++)
    if (strstr(m, NOMES[k])) return 1;
  return 0;
}

double mkv_creditos_nomeados(const MkvCap *caps, int n) {
  MkvSeg s[6];
  int k = caps && n > 0 ? mkv_segmentos(caps, n, 0.0, s, 6) : 0, i;
  for (i = 0; i < k; i++) if (s[i].tipo == MKV_SEG_CREDITOS) return s[i].inicio;
  return 0.0;
}

// O ULTIMO capitulo que nao e previa nem cena pos-creditos (essas vem DEPOIS
// do ED e nao sao o inicio dos creditos).
double mkv_creditos_ultimo(const MkvCap *caps, int n) {
  int i;
  if (!caps || n < 2) return 0.0;
  for (i = n - 1; i > 0; i--) {
    int t = mkv_classificar_nome(caps[i].nome, NULL);
    if (t != MKV_SEG_PREVIA && t != MKV_SEG_POSCRED) return caps[i].inicio;
  }
  return 0.0;
}

// --- SEGMENTOS (feat/mkv-chapter-segments) -------------------------------------
//
// As expressoes sao as do NuvioTV (ChapterSkipIntervals.kt) em ERE: \s vira
// [[:space:]] e \d vira [0-9]. Compiladas a cada chamada: so roda quando os
// capitulos chegam (uma vez por reproducao), e assim nao ha estado estatico
// para dividir entre o fio lateral do capmkv e o fio do player.
static const char *RX_POS   = "(post|mid|after)[[:space:]-]credits";
static const char *RX_OP    = "^[[:space:]]*(op|opening)([[:space:]]*(credits|theme))?[[:space:]]*[0-9]*[[:space:]]*$";
static const char *RX_ED    = "^[[:space:]]*(ed|ending)([[:space:]]*(credits|theme))?[[:space:]]*[0-9]*[[:space:]]*$";
static const char *RX_CRED  = "^[[:space:]]*(end|closing)?[[:space:]]*credits[[:space:]]*$";
static const char *RX_RECAP = "^[[:space:]]*(recap|previously([[:space:]]+on.*)?)[[:space:]]*$";
static const char *RX_INTRO = "^[[:space:]]*intro[[:space:]]*$";

static int casa(const char *rx, const char *s) {
  regex_t r;
  int ok;
  if (regcomp(&r, rx, REG_EXTENDED | REG_ICASE | REG_NOSUB) != 0) return 0;
  ok = regexec(&r, s, 0, NULL, 0) == 0;
  regfree(&r);
  return ok;
}

int mkv_classificar_nome(const char *nome, int *forca) {
  char m[64];
  int f = 0, t = MKV_SEG_NENHUM;
  if (nome && nome[0]) {
    // Pos-creditos primeiro: "Post-Credits" tambem diria "credits".
    if (casa(RX_POS, nome))        { t = MKV_SEG_POSCRED;  f = 3; }
    else if (casa(RX_OP, nome))    { t = MKV_SEG_ABERTURA; f = 3; }
    else if (casa(RX_ED, nome) || casa(RX_CRED, nome)) { t = MKV_SEG_CREDITOS; f = 3; }
    else if (casa(RX_RECAP, nome)) { t = MKV_SEG_RESUMO;   f = 3; }
    else if (casa(RX_INTRO, nome)) { t = MKV_SEG_ABERTURA; f = 2; }
    else {
      nomeMinusculo(nome, m, sizeof m);
      if (nomePrevia(m))             { t = MKV_SEG_PREVIA;   f = 1; }
      else if (nomeAbertura(m))      { t = MKV_SEG_ABERTURA; f = 1; }
      else if (nomeCreditosExtra(m)) { t = MKV_SEG_CREDITOS; f = 1; }
    }
  }
  if (forca) *forca = f;
  return t;
}

int mkv_segmentos(const MkvCap *caps, int n, double dur, MkvSeg *out, int max) {
  int tipo[MKV_MAX_CAPS], forca[MKV_MAX_CAPS];
  int i, t, k = 0, temOpEstrito = 0, estrito[6] = { 0 }, escolhido[6];
  if (!caps || n <= 0 || !out || max <= 0) return 0;
  if (n > MKV_MAX_CAPS) n = MKV_MAX_CAPS;
  for (i = 0; i < n; i++) {
    tipo[i] = mkv_classificar_nome(caps[i].nome, &forca[i]);
    if (tipo[i] == MKV_SEG_ABERTURA && forca[i] == 3) temOpEstrito = 1;
  }
  // "Intro" vira abertura so quando nao ha capitulo OP/Opening (NuvioTV).
  for (i = 0; i < n; i++)
    if (forca[i] == 2) { if (temOpEstrito) tipo[i] = MKV_SEG_NENHUM; else forca[i] = 3; }
  for (i = 0; i < n; i++) if (tipo[i] && forca[i] == 3) estrito[tipo[i]] = 1;

  for (t = 0; t < 6; t++) escolhido[t] = -1;
  for (i = 0; i < n; i++) {
    double ini = caps[i].inicio, fim, len;
    int ultimo = i + 1 >= n;
    t = tipo[i];
    if (!t) continue;
    if (estrito[t] && forca[i] != 3) continue;     // o estrito manda no tipo
    fim = !ultimo ? caps[i + 1].inicio : (dur > 0.0 ? dur : 0.0);
    if (fim > 0.0 && fim <= ini) continue;
    len = fim > 0.0 ? fim - ini : -1.0;             // -1: ate o fim, sem medida
    if (len >= 0.0 && len < MKV_SEG_MIN_S) continue;
    if ((t == MKV_SEG_ABERTURA || t == MKV_SEG_RESUMO) && (len < 0.0 || len > MKV_SEG_MAX_S)) continue;
    // A previa so como ULTIMO capitulo (regra do master): no meio, e cena.
    if (t == MKV_SEG_PREVIA && !ultimo) continue;
    // Creditos: o ULTIMO que casa (#115, "Opening Credits" + "End Credits").
    // Os outros: o primeiro.
    if (t == MKV_SEG_CREDITOS || escolhido[t] < 0) escolhido[t] = i;
  }
  // Cena pos-creditos antes dos creditos escolhidos nao e pos-creditos.
  if (escolhido[MKV_SEG_POSCRED] >= 0 && escolhido[MKV_SEG_CREDITOS] >= 0 &&
      escolhido[MKV_SEG_POSCRED] < escolhido[MKV_SEG_CREDITOS]) {
    int j = -1;
    for (i = escolhido[MKV_SEG_CREDITOS] + 1; i < n && j < 0; i++)
      if (tipo[i] == MKV_SEG_POSCRED) {
        // As mesmas guardas da selecao: sem elas o realinhamento ressuscita um
        // capitulo recusado — pos-creditos alem da duracao do arquivo sai com
        // fim < inicio (dur), e a janela invertida vai parar no intro.c.
        double fi = caps[i].inicio;
        double ff = i + 1 >= n ? (dur > 0.0 ? dur : 0.0) : caps[i + 1].inicio;
        if (estrito[MKV_SEG_POSCRED] && forca[i] != 3) continue;
        if (ff > 0.0 && ff <= fi) continue;
        if (ff > 0.0 && ff - fi < MKV_SEG_MIN_S) continue;
        j = i;
      }
    escolhido[MKV_SEG_POSCRED] = j;
  }
  for (i = 0; i < n && k < max; i++) {
    for (t = 1; t < 6; t++) if (escolhido[t] == i) break;
    if (t == 6) continue;
    out[k].inicio = caps[i].inicio;
    out[k].fim = i + 1 < n ? caps[i + 1].inicio : (dur > 0.0 ? dur : 0.0);
    out[k].tipo = t;
    out[k].estrito = forca[i] == 3;
    out[k].cap = i;
    k++;
  }
  return k;
}

// PALPITES POR DURACAO (capitulos sem nome util: "Chapter 1".."Chapter 5", o
// Attack on Titan da C9). So quando NENHUM capitulo tem nome que classifique.
// Abertura e encerramento de anime tem ~1:30: um capitulo de 75-105 s entre os
// tres primeiros (comecando antes dos 10 min) e a abertura; um entre os tres
// ultimos, depois dela, e o encerramento. O ultimo capitulo nao tem medida sem
// a duracao e fica de fora. intro.c so usa os palpites em anime.
#define MKV_PALPITE_MIN_S 75.0
#define MKV_PALPITE_MAX_S 105.0
int mkv_segmentos_palpite(const MkvCap *caps, int n, MkvSeg *out, int max) {
  int i, op = -1, ed = -1, k = 0;
  if (!caps || n < 3 || !out || max <= 0) return 0;
  if (n > MKV_MAX_CAPS) n = MKV_MAX_CAPS;
  for (i = 0; i < n; i++) if (mkv_classificar_nome(caps[i].nome, NULL)) return 0;
  for (i = 0; i < n - 1 && i < 3 && op < 0; i++) {
    double len = caps[i + 1].inicio - caps[i].inicio;
    if (len >= MKV_PALPITE_MIN_S && len <= MKV_PALPITE_MAX_S && caps[i].inicio < 600.0) op = i;
  }
  for (i = n - 2; i >= 0 && i >= n - 4 && i > op; i--) {
    double len = caps[i + 1].inicio - caps[i].inicio;
    if (len >= MKV_PALPITE_MIN_S && len <= MKV_PALPITE_MAX_S) { ed = i; break; }
  }
  if (op >= 0 && k < max)
    out[k++] = (MkvSeg){ caps[op].inicio, caps[op + 1].inicio, MKV_SEG_ABERTURA, 0, op };
  if (ed >= 0 && k < max)
    out[k++] = (MkvSeg){ caps[ed].inicio, caps[ed + 1].inicio, MKV_SEG_CREDITOS, 0, ed };
  return k;
}

// --- capitulos fora da janela (203-capitulos) ----------------------------------
//
// O SeekHead diz onde o Chapters mora; quando ele nao esta na janela do
// cabecalho (remux com capa/fontes antes, ou Chapters no fim do arquivo), UM
// Range busca o elemento INTEIRO — o mesmo que o 203-308 fez com o Tracks de
// 96 KB. Pequeno primeiro (64 KB cobre quase todo Chapters); se o elemento
// declara mais, um segundo pedido com o tamanho exato, limitado a 2 MB.
#define MKV_CAP_PRIMEIRO (64L * 1024)
#define MKV_CAP_TETO     (2L * 1024 * 1024)

// #483: o mesmo para o TRACKS que o SeekHead aponta fora da janela (remux
// remontado, Attachments grande na frente). O CodecPrivate de um fansub leva
// o Tracks a ~100 KB, mas ha remuxes com 4.4 e 17.1 MB (Fate/strange Fake PMR,
// log 9, 23/11/2026): teto 32 MB (era 4; dono: a RAM sobra, lido uma vez).
#define MKV_TRK_PRIMEIRO (64L * 1024)
#define MKV_TRK_TETO     (32L * 1024 * 1024)

static int tracksPorPosicao(const char *url, long long pos, MkvFaixa *saida, int max, int *status) {
  long n = 0, need;
  int ui = 0, ut = 0, achou = 0, st = 0;
#ifndef NV_RUST_MKVCORE
  unsigned long id;
#endif
  long tam;
  char *b = rede_baixar_trecho_st(url, 15, pos, pos + MKV_TRK_PRIMEIRO - 1, &n, &st, NULL, NULL, 0);
  if (status) *status = st;
  if (!b) return 0;
#ifdef NV_RUST_MKVCORE
  { long long t = nv_mkvcore_elem_cabecalho((const unsigned char *)b, n, 0x1654AE6BUL, &ui);
    tam = (t < 0 || t > MKV_TRK_TETO) ? -1 : (long)t; ut = 0; }
#else
  id = lerId((const unsigned char *)b, n, &ui);
  tam = id == ID_TRACKS ? lerTam((const unsigned char *)b + ui, n - ui, &ut) : -1;
#endif
  if (tam < 0 || tam > MKV_TRK_TETO) { free(b); return 0; }
  need = ui + ut + tam;
  if (need > n) {
    free(b);
    b = rede_baixar_trecho_st(url, 15, pos, pos + need - 1, &n, &st, NULL, NULL, 0);
    if (status) *status = st;
    if (!b || n < need) { free(b); return 0; }
  }
#ifdef NV_RUST_MKVCORE
  achou = nv_mkvcore_ler_tracks((const unsigned char *)b + ui + ut, tam, saida, max);
#else
  achou = lerTracks((const unsigned char *)b + ui + ut, tam, saida, max);
#endif
  free(b);
  return achou;
}

// Tracks fora da janela do cabecalho (#483): se a ultima sonda nao o alcancou
// e o SeekHead diz onde ele mora, UM Range (dois se o elemento for maior que
// 64 KB) le o elemento inteiro. Devolve quantas faixas; `status` (opcional)
// recebe o HTTP do pedido (0 = sem resposta), -1 quando nao houve pedido.
// BLOQUEIA: chamar de fio proprio.
int mkv_tracks_alem(const char *url, MkvFaixa *saida, int max, int *status) {
  int n;
  if (status) *status = -1;
  if (!url || !url[0] || !saida || max < 1 || posTracks < 0 || !tracksNaoVisto) return 0;
  n = tracksPorPosicao(url, posTracks, saida, max, status);
  printf("[mkv] faixas pelo SeekHead (pos %lld): %d\n", posTracks, n);
  fflush(stdout);
  return n;
}

static int capsPorPosicao(const char *url, long long pos, MkvCap *caps, int max, int *status) {
  long n = 0, need;
  int ui = 0, ut = 0, achou = 0, st = 0;
#ifndef NV_RUST_MKVCORE
  unsigned long id;
#endif
  long tam;
  char *b = rede_baixar_trecho_st(url, 15, pos, pos + MKV_CAP_PRIMEIRO - 1, &n, &st, NULL, NULL, 0);
  if (status) *status = st;
  if (!b) return 0;
#ifdef NV_RUST_MKVCORE
  { long long t = nv_mkvcore_cap_cabecalho((const unsigned char *)b, n, &ui);
    tam = (t < 0 || t > MKV_CAP_TETO) ? -1 : (long)t; }
#else
  id = lerId((const unsigned char *)b, n, &ui);
  tam = id == ID_CHAPTERS ? lerTam((const unsigned char *)b + ui, n - ui, &ut) : -1;
#endif
  if (tam < 0 || tam > MKV_CAP_TETO) { free(b); return 0; }
  need = ui + ut + tam;
  if (need > n) {
    free(b);
    b = rede_baixar_trecho_st(url, 15, pos, pos + need - 1, &n, &st, NULL, NULL, 0);
    if (status) *status = st;
    if (!b || n < need) { free(b); return 0; }
  }
#ifdef NV_RUST_MKVCORE
  achou = capitulos_normalizar(caps, nv_mkvcore_capitulos((const unsigned char *)b + ui + ut, tam, caps, max, capitulos_pref()));
#else
  achou = lerCapitulos((const unsigned char *)b + ui + ut, tam, caps, max);
#endif
  free(b);
  return achou;
}

int mkv_capitulos_alem(const char *url, const unsigned char *cab, long cabN,
                       MkvCap *caps, int maxCaps, int *status) {
  MkvFaixa fx[MKV_MAX_FAIXAS];
  int n = 0;
  if (status) *status = -1;
  if (!url || !url[0] || !caps || maxCaps < 1 || !cab || cabN < 64 || cab[0] != 0x1A ||
      cab[1] != 0x45 || cab[2] != 0xDF || cab[3] != 0xA3) return 0;
  acharTracks(cab, cabN, fx, MKV_MAX_FAIXAS, caps, maxCaps, &n);
  if (n > 0) return n;                   // ja estava na janela
  if (posChapters < 0) return 0;         // SeekHead nao diz: nao chuta
  n = capsPorPosicao(url, posChapters, caps, maxCaps, status);
  printf("[mkv] capitulos pelo SeekHead (pos %lld): %d\n", posChapters, n);
  fflush(stdout);
  return n;
}

int mkv_intro_nomeada(const MkvCap *caps, int n, double *ini, double *fim) {
  MkvSeg s[6];
  int k = caps && n > 0 ? mkv_segmentos(caps, n, 0.0, s, 6) : 0, i;
  for (i = 0; i < k; i++)
    if (s[i].tipo == MKV_SEG_ABERTURA && s[i].fim > s[i].inicio) {
      if (ini) *ini = s[i].inicio;
      if (fim) *fim = s[i].fim;
      return 1;
    }
  return 0;
}

double mkv_previa_nomeada(const MkvCap *caps, int n) {
  MkvSeg s[6];
  int k = caps && n >= 2 ? mkv_segmentos(caps, n, 0.0, s, 6) : 0, i;
  for (i = 0; i < k; i++) if (s[i].tipo == MKV_SEG_PREVIA) return s[i].inicio;
  return 0.0;
}

// --- RPU de Dolby Vision em banda (203-dvrpu) ----------------------------------
//
// Ha remux com o RPU (NAL HEVC tipo 62, UNSPEC62) em todo quadro e SEM o dvcC
// no cabecalho: ffmpeg antigo e muxers que nao conhecem BlockAdditionMapping
// copiam o fluxo e perdem a configuracao. O Kodi tambem nao os reconhece
// (DVDDemuxFFmpeg::DetermineHdrType so olha AV_PKT_DATA_DOVI_CONF). Aqui so se
// MEDE: o primeiro quadro de video do primeiro Cluster tem NAL 62 ou nao.
#define ID_CLUSTER     0x1F43B675UL
#define ID_SIMPLEBLOCK 0xA3UL
#define ID_BLOCKGROUP  0xA0UL
#define ID_BLOCK       0xA1UL

static MkvDiag diag = { 0, 0, 0, 0, -1, 0, -1, -1, -1, -1 };
const MkvDiag *mkv_diag(void) { return &diag; }

#ifdef NV_RUST_MKVCORE
int mkv_quadro_tem_rpu(const unsigned char *p, long n, int nalTam, int *rpuTipo, int *rpuPerfil) {
  return nv_mkvcore_quadro_tem_rpu(p, n, nalTam, rpuTipo, rpuPerfil);
}

// A varredura do primeiro Cluster mora no nucleo Rust; aqui fica so o estado.
static void diagTrecho(const unsigned char *p, long n, const MkvFaixa *fx, int nf) {
  int faixa = 0, nalTam = 0, j;
  NvDiagOut o;
  for (j = 0; j < nf; j++) if (fx[j].tipo == 1) { faixa = fx[j].numero; nalTam = fx[j].nalTam; break; }
  nv_mkvcore_diag_trecho(p, n, faixa, nalTam, &o);
  memset(&diag, 0, sizeof diag);
  diag.lidos = n; diag.tracksAchado = tkAchado; diag.tracksTam = tkTam;
  diag.tracksInteiro = tkAchado && !tracksCortado;
  diag.rpu = o.rpu; diag.quadros = o.quadros;
  diag.rpuTipo = o.rpu_tipo; diag.rpuPerfil = o.rpu_perfil;
  diag.blocoIni = o.bloco_ini; diag.blocoFim = o.bloco_fim;
}
#else
int mkv_quadro_tem_rpu(const unsigned char *p, long n, int nalTam, int *rpuTipo, int *rpuPerfil) {
  long o = 0;
  if (!p || nalTam < 1 || nalTam > 4) return -1;
  while (o + nalTam + 2 <= n) {
    long len = 0;
    int i;
    for (i = 0; i < nalTam; i++) len = (len << 8) | p[o + i];
    o += nalTam;
    if (len < 2 || o + len > n) return -1;
    if (((p[o] >> 1) & 0x3F) == 62) {
      // rbsp sem os bytes de prevencao (00 00 03) dos primeiros bytes; depois
      // rpu_nal_prefix 0x19, rpu_type u(6), rpu_format u(11) e, se rpu_type
      // for 2, vdr_rpu_profile u(4) (0 = perfil 5; 1 = perfil 7 ou 8).
      unsigned char b[8];
      long k = o + 2;
      int m = 0, zeros = 0;
      while (k < o + len && m < 8) {
        if (zeros >= 2 && p[k] == 3) { zeros = 0; k++; continue; }
        zeros = p[k] == 0 ? zeros + 1 : 0;
        b[m++] = p[k++];
      }
      if (rpuTipo) *rpuTipo = -1;
      if (rpuPerfil) *rpuPerfil = -1;
      if (m >= 5 && b[0] == 0x19) {
        unsigned long bits = ((unsigned long)b[1] << 24) | ((unsigned long)b[2] << 16) |
                             ((unsigned long)b[3] << 8) | b[4];
        int tipo = (int)(bits >> 26);
        if (rpuTipo) *rpuTipo = tipo;
        if (tipo == 2 && rpuPerfil) *rpuPerfil = (int)((bits >> 11) & 0xF);
      }
      return 1;
    }
    o += len;
  }
  return o == n ? 0 : -1;
}

// Um Block/SimpleBlock: numero da faixa (vint), 2 bytes de tempo, 1 de flags.
// Devolve o deslocamento dos dados do quadro, ou -1 (outra faixa, lacing, curto).
static long cabBloco(const unsigned char *p, long n, int faixa) {
  int u = 0;
  long num = lerTam(p, n, &u);
  if (num != faixa || n < u + 3) return -1;
  if ((p[u + 2] >> 1) & 3) return -1;      // lacing: video nao usa
  return u + 3;
}

// Elementos de um Cluster (ou BlockGroup) a partir de p[0]; `base` e a posicao
// absoluta de p[0] e `fim` o fim do contentor (ou do trecho). 1 = decidiu.
static int rpuNoContentor(const unsigned char *p, long n, long long base, int faixa, int nalTam, int prof) {
  long o = 0;
  while (o < n) {
    int ui = 0, ut = 0;
    unsigned long id = lerId(p + o, n - o, &ui);
    long tam, h;
    if (!id) return 0;
    tam = lerTam(p + o + ui, n - o - ui, &ut);
    if (tam < 0) return 0;
    o += ui + ut;
    if (id == ID_BLOCKGROUP) {
      // Profundidade limitada (o nucleo Rust usa 8): BlockGroup aninhado em
      // cadeia num arquivo hostil estourava a pilha da sonda.
      if (prof < 8 && rpuNoContentor(p + o, tam > n - o ? n - o : tam, base + o, faixa, nalTam, prof + 1)) return 1;
    } else if (id == ID_SIMPLEBLOCK || id == ID_BLOCK) {
      long disp = tam > n - o ? n - o : tam;
      h = cabBloco(p + o, disp, faixa);
      if (h >= 0) {
        if (tam > n - o) {                 // quadro cortado pelo trecho
          diag.blocoIni = base + o + h; diag.blocoFim = base + o + tam;
          return 1;
        }
        { int r = mkv_quadro_tem_rpu(p + o + h, tam - h, nalTam, &diag.rpuTipo, &diag.rpuPerfil);
          if (r >= 0) diag.quadros++;
          if (r == 1) { diag.rpu = 1; return 1; }
          if (r == 0) { diag.rpu = 0; return 1; } }   // DV poe RPU em TODO quadro
      }
    }
    if (tam > n - o) return 0;
    o += tam;
  }
  return 0;
}

static void diagTrecho(const unsigned char *p, long n, const MkvFaixa *fx, int nf) {
  int faixa = 0, nalTam = 0, j;
  long o = 0;
  memset(&diag, 0, sizeof diag);
  diag.rpu = -1; diag.rpuTipo = diag.rpuPerfil = -1; diag.blocoIni = diag.blocoFim = -1;
  diag.lidos = n; diag.tracksAchado = tkAchado; diag.tracksTam = tkTam;
  diag.tracksInteiro = tkAchado && !tracksCortado;
  for (j = 0; j < nf; j++) if (fx[j].tipo == 1) { faixa = fx[j].numero; nalTam = fx[j].nalTam; break; }
  if (!faixa || !nalTam) return;
  while (o < n) {
    int ui = 0, ut = 0;
    unsigned long id = lerId(p + o, n - o, &ui);
    long tam;
    if (!id) return;
    tam = lerTam(p + o + ui, n - o - ui, &ut);
    if (tam == -1) return;
    o += ui + ut;
    if (id == ID_SEGMENT) continue;
    if (id == ID_CLUSTER) {
      long t = (tam < 0 || tam > n - o) ? n - o : tam;
      if (!rpuNoContentor(p + o, t, o, faixa, nalTam, 0) && diag.quadros > 0 && tam >= 0 && tam <= n - o)
        diag.rpu = 0;                     // Cluster inteiro varrido, quadros sem RPU
      return;
    }
    if (tam < 0 || tam > n - o) return;
    o += tam;
  }
}
#endif  // NV_RUST_MKVCORE

/* DTS kind of each DTS audio track of the last probe (mkv_dts.h), kept apart
 * from MkvFaixa: the Rust core fills that struct with its own layout.
 * kind is what the frames showed; nome what the track's name states, used
 * only while the frames are unknown. The scan runs in the probe's own MkvDts
 * and only the finished result is published under dtsLock: a detached worker
 * of a previous generation (video_tpk.c fioMkv) can still be scanning while
 * the current probe runs, and neither touches the other's fields. */
typedef struct {
  int num[MKV_MAX_FAIXAS], kind[MKV_MAX_FAIXAS], nome[MKV_MAX_FAIXAS], n;
  long bytes;
} MkvDts;
static MkvDts dtsPub;
static unsigned dtsSeq, dtsSondaPub;
static pthread_mutex_t dtsLock = PTHREAD_MUTEX_INITIALIZER;
/* Issues the probe's sequence at scan start; dtsPublicar only accepts a
 * context that is still the newest issued, so a detached worker of a previous
 * generation finishing late cannot overwrite the active probe's result.
 * `geracao`/`esperada` extend that identity to the caller's own generation
 * (video_tpk.c fioMkv): a worker already detached when its title changed is
 * refused here (0 = do not even start the read), so it cannot reserve a
 * sequence above the probe of the title that replaced it, and is refused
 * again under this same lock when it would publish. */
static unsigned dtsSondaNova(const _Atomic unsigned *geracao, unsigned esperada) {
  pthread_mutex_lock(&dtsLock);
  unsigned s = !geracao || *geracao == esperada ? ++dtsSeq : 0;
  pthread_mutex_unlock(&dtsLock);
  return s;
}
/* Advances the caller's generation (video_tpk.c mkvGeracao) under the same
 * lock as the sequence reservation and the publication: an advance cannot
 * slip between the generation check and the write in dtsPublicar — either the
 * whole publication linearizes before the title change (and the new title's
 * probe overwrites it), or it already sees the new generation and is refused. */
void mkv_geracao_avancar(_Atomic unsigned *geracao) {
  pthread_mutex_lock(&dtsLock);
  ++*geracao;
  pthread_mutex_unlock(&dtsLock);
}
static void dtsPublicar(const MkvDts *c, unsigned sonda,
                        const _Atomic unsigned *geracao, unsigned esperada) {
  pthread_mutex_lock(&dtsLock);
  if (sonda == dtsSeq) {
    // The generation is the last gate, read right next to the write: the
    // advance takes this same dtsLock, so it cannot come between the two.
    if (!geracao || *geracao == esperada) {
      dtsPub = *c;
      dtsSondaPub = sonda;
    }
  }
  pthread_mutex_unlock(&dtsLock);
}
static void dtsLog(const MkvDts *c, const char *quando) {
  int j, hd = 0, ma = 0, core = 0, nome = 0;
  for (j = 0; j < c->n; j++) {
    hd += c->kind[j] == NV_DTS_KIND_HD; ma += c->kind[j] == NV_DTS_KIND_MA; core += c->kind[j] == NV_DTS_KIND_CORE;
    nome += c->kind[j] == NV_DTS_KIND_UNKNOWN && c->nome[j] != NV_DTS_KIND_UNKNOWN;
  }
  printf("[mkv] DTS tracks%s: %d (Master Audio %d, DTS-HD %d, DTS %d, by name %d, not in the probe %d; %ld bytes)\n",
         quando, c->n, ma, hd, core, nome, c->n - ma - hd - core, c->bytes);
  fflush(stdout);
}
/* Adds the DTS tracks of fx not listed yet (a Tracks read past the probe). */
static void dtsListar(MkvDts *c, const MkvFaixa *fx, int nf) {
  int j, k;
  for (j = 0; fx && j < nf && c->n < MKV_MAX_FAIXAS; j++) {
    if (fx[j].tipo != 2 || strncmp(fx[j].codec, "A_DTS", 5)) continue;
    for (k = 0; k < c->n; k++) if (c->num[k] == fx[j].numero) break;
    if (k < c->n) { if (!c->nome[k]) c->nome[k] = nv_mkv_dts_nome(fx[j].nome); continue; }
    c->num[c->n] = fx[j].numero;
    c->kind[c->n] = !strcmp(fx[j].codec, "A_DTS/LOSSLESS") ? NV_DTS_KIND_MA : NV_DTS_KIND_UNKNOWN;
    c->nome[c->n++] = nv_mkv_dts_nome(fx[j].nome);
  }
}
static void dtsTrecho(MkvDts *c, const unsigned char *p, long n, const MkvFaixa *fx, int nf) {
  memset(c, 0, sizeof *c); c->bytes = n;
  dtsListar(c, fx, nf);
  if (!c->n) return;
  nv_mkv_dts_scan(p, n, c->num, c->kind, c->n);
  dtsLog(c, "");
}
int mkv_dts_kind(int numero) {
  int j, r = NV_DTS_KIND_UNKNOWN;
  pthread_mutex_lock(&dtsLock);
  for (j = 0; j < dtsPub.n; j++)
    if (dtsPub.num[j] == numero) {
      r = dtsPub.kind[j] != NV_DTS_KIND_UNKNOWN ? dtsPub.kind[j] : dtsPub.nome[j];
      break;
    }
  pthread_mutex_unlock(&dtsLock);
  return r;
}
int mkv_dts_kind_estrito(int numero) {
  int j, r = NV_DTS_KIND_UNKNOWN;
  pthread_mutex_lock(&dtsLock);
  for (j = 0; j < dtsPub.n; j++)
    if (dtsPub.num[j] == numero) { r = dtsPub.kind[j]; break; }
  pthread_mutex_unlock(&dtsLock);
  return r;
}
int mkv_dts_alem(const char *url, const MkvFaixa *fx, int nf) {
  int j, left = 0;
  long n = 0, lidos;
  unsigned pub;
  char *b;
  pthread_mutex_lock(&dtsLock);
  pub = dtsSondaPub;
  dtsListar(&dtsPub, fx, nf);
  for (j = 0; j < dtsPub.n; j++) left += dtsPub.kind[j] == NV_DTS_KIND_UNKNOWN;
  lidos = dtsPub.bytes;
  pthread_mutex_unlock(&dtsLock);
  // Only after a short probe (the prefetched head, 16-64 KB): the 320 KB one
  // already had every frame it could have.
  if (!left || !url || !url[0] || lidos >= MKV_TRECHO) return 0;
  // A short timeout: this only improves a label, the audio list waits for it.
  b = rede_baixar_trecho(url, 6, 0, MKV_TRECHO - 1, &n);
  if (!b) {
    printf("[mkv] DTS tracks: the longer read failed, kinds stay as they are\n");
    fflush(stdout);
    return 0;
  }
  pthread_mutex_lock(&dtsLock);
  if (pub != dtsSondaPub) {
    // A newer probe published while the Range was in flight: the bytes in b
    // belong to the header that started this call, and would mislabel the
    // tracks the new probe just classified.
    printf("[mkv] DTS tracks (longer read): discarded, a newer probe owns the list\n");
    fflush(stdout);
  } else {
    if (n > dtsPub.bytes) {
      dtsPub.bytes = n;
      nv_mkv_dts_scan((const unsigned char *)b, n, dtsPub.num, dtsPub.kind, dtsPub.n);
    }
    dtsLog(&dtsPub, " (longer read)");
  }
  pthread_mutex_unlock(&dtsLock);
  free(b);
  return 1;
}

int mkv_rpu_alem(const char *url, int nalTam, long teto) {
  long n = 0, quer;
  char *b;
  if (!url || !url[0] || diag.rpu != -1 || diag.blocoIni < 0) return diag.rpu;
  quer = (long)(diag.blocoFim - diag.blocoIni);
  if (quer < 1 || quer > teto) return diag.rpu;
  b = rede_baixar_trecho_st(url, 20, diag.blocoIni, diag.blocoFim - 1, &n, NULL, NULL, NULL, 0);
  if (!b) return diag.rpu;
  if (n == quer) {
    int r = mkv_quadro_tem_rpu((const unsigned char *)b, n, nalTam, &diag.rpuTipo, &diag.rpuPerfil);
    if (r >= 0) { diag.quadros++; diag.rpu = r; }
  }
  free(b);
  return diag.rpu;
}

// Ver a nota em mkv.h (MKV_CONT_*). Estado estatico como `diag`: le-se no
// mesmo fio, logo depois da sonda.
static int ultimoContentor;
#ifndef NV_RUST_MKVCORE
static int caixaIso(const unsigned char *t) {
  static const char *tipos[] = { "ftyp", "styp", "moov", "mdat", "free", "skip", "wide", "pdin" };
  size_t i;
  for (i = 0; i < sizeof tipos / sizeof tipos[0]; i++) if (!memcmp(t, tipos[i], 4)) return 1;
  return 0;
}
int mkv_contentor(const unsigned char *p, long n) {
  long i = 0;
  if (!p || n < 4) return MKV_CONT_NADA;
  if (p[0] == 0x1A && p[1] == 0x45 && p[2] == 0xDF && p[3] == 0xA3) return MKV_CONT_MKV;
  if (n >= 8 && caixaIso(p + 4)) return MKV_CONT_MP4;
  if (p[0] == 0x47 && (n <= 188 || p[188] == 0x47)) return MKV_CONT_TS;
  if (n >= 5 && p[4] == 0x47 && (n <= 196 || p[196] == 0x47)) return MKV_CONT_TS;
  if (n >= 3 && p[0] == 0xEF && p[1] == 0xBB && p[2] == 0xBF) i = 3;   // BOM do UTF-8
  while (i < n && i < 64 && (p[i] == ' ' || p[i] == '\t' || p[i] == '\r' || p[i] == '\n')) i++;
  if (i < n && (p[i] == '<' || p[i] == '{' || p[i] == '[')) return MKV_CONT_TEXTO;
  return MKV_CONT_OUTRO;
}
#endif
#ifdef NV_RUST_MKVCORE
int mkv_contentor(const unsigned char *p, long n) { return nv_mkvcore_contentor(p, n); }
#endif
int mkv_ultimo_contentor(void) { return ultimoContentor; }
int mkv_contentor_definitivo(int c) {
  return c == MKV_CONT_MP4 || c == MKV_CONT_TS || c == MKV_CONT_OUTRO;
}
const char *mkv_contentor_nome(int c) {
  switch (c) {
    case MKV_CONT_MKV:   return "mkv";
    case MKV_CONT_MP4:   return "mp4";
    case MKV_CONT_TS:    return "mpeg-ts";
    case MKV_CONT_TEXTO: return "texto";
    case MKV_CONT_OUTRO: return "outro";
    default:             return "nada";
  }
}

static int mkvSonda(const char *url, MkvFaixa *saida, int max,
                    MkvCap *caps, int maxCaps, int *nCaps,
                    const _Atomic unsigned *geracao, unsigned esperada) {
  char *buf;
  long n = 0;
  int achou;
  const unsigned sonda = dtsSondaNova(geracao, esperada);
  ultimoContentor = MKV_CONT_NADA;
  if (!sonda || !url || !url[0] || !saida || max < 1) return 0;
  ultimaDuracao = 0;
  buf = rede_baixar_trecho(url, 20, 0, MKV_TRECHO - 1, &n);
  if (!buf) return 0;
  ultimoContentor = mkv_contentor((const unsigned char *)buf, n);
  // Assinatura EBML. Sem ela nao e Matroska (pode ser MP4, ou um HTML de erro
  // que o servidor devolveu com 200), e seguir seria interpretar lixo.
  if (n < 64 || (unsigned char)buf[0] != 0x1A || (unsigned char)buf[1] != 0x45 ||
      (unsigned char)buf[2] != 0xDF || (unsigned char)buf[3] != 0xA3) {
    free(buf);
    return 0;
  }
  lerDuracao((const unsigned char *)buf, n);
  achou = acharTracks((const unsigned char *)buf, n, saida, max,
                      caps, maxCaps, nCaps);
  diagTrecho((const unsigned char *)buf, n, saida, achou);
  { MkvDts c; dtsTrecho(&c, (const unsigned char *)buf, n, saida, achou); dtsPublicar(&c, sonda, geracao, esperada); }
  // Tracks cortado pela janela: uma lista PELA METADE faria o casamento das
  // legendas dar "nenhum" e deixaria TODA faixa ASS com a TV (#483 so cobria o
  // caso de 0 faixas). O SeekHead diz onde o elemento inteiro mora. Sem ele (ou
  // se o Range falha) ficam so as faixas COMPLETAS que nao sao legenda: video e
  // audio continuam servindo ao DV/DTS/rotulos, e sem TrackEntry de legenda o
  // casamento da TV cai em "nenhum" em vez de errar com uma lista incompleta.
  if (tracksCortado) {
    int alem = mkv_tracks_alem(url, saida, max, NULL);
    if (alem > 0) achou = alem;
    else {
      int i, m = 0;
      for (i = 0; i < achou; i++) if (saida[i].tipo != 17) saida[m++] = saida[i];
      achou = m;
    }
    tracksNaoVisto = 0;   // uma tentativa por sonda: o lerMkv nao repete o mesmo Range
  }
  if (caps && nCaps && !*nCaps && posChapters >= 0)
    *nCaps = capsPorPosicao(url, posChapters, caps, maxCaps, NULL);
  free(buf);
  printf("[mkv] %d faixas e %d capitulos lidos do cabecalho (%ld bytes)\n",
         achou, (nCaps && caps) ? *nCaps : 0, n);
  fflush(stdout);
  return achou;
}

int mkv_faixas_do_trecho(const unsigned char *buf, long n, MkvFaixa *saida, int max,
                         MkvCap *caps, int maxCaps, int *nCaps) {
  int achou;
  const unsigned sonda = dtsSondaNova(NULL, 0);
  if (nCaps) *nCaps = 0;
  ultimaDuracao = 0;
  if (!buf || n < 64 || !saida || max < 1 || buf[0] != 0x1A || buf[1] != 0x45 ||
      buf[2] != 0xDF || buf[3] != 0xA3) return 0;
  lerDuracao(buf, n);
  achou = acharTracks(buf, n, saida, max, caps, maxCaps, nCaps);
  diagTrecho(buf, n, saida, achou);
  { MkvDts c; dtsTrecho(&c, buf, n, saida, achou); dtsPublicar(&c, sonda, NULL, 0); }
  if (tracksCortado) return 0;
  return achou;
}

int mkv_faixas_e_caps(const char *url, MkvFaixa *saida, int max,
                      MkvCap *caps, int maxCaps, int *nCaps) {
  return mkvSonda(url, saida, max, caps, maxCaps, nCaps, NULL, 0);
}

int mkv_faixas(const char *url, MkvFaixa *saida, int max) {
  return mkvSonda(url, saida, max, NULL, 0, NULL, NULL, 0);
}

/* Sonda disparada por um fio que pode sobreviver ao titulo que a pediu (o
 * fioMkv do TPK): `geracao` e relida sob dtsLock ao reservar a sequencia e ao
 * publicar, entao um worker da geracao anterior nao reserva sequencia acima da
 * sonda do titulo novo nem sobrescreve o resultado dela. */
int mkv_faixas_geracao(const char *url, MkvFaixa *saida, int max,
                       const _Atomic unsigned *geracao, unsigned esperada) {
  return mkvSonda(url, saida, max, NULL, 0, NULL, geracao, esperada);
}

// Legenda de imagem (BD: PGS; DVD: VobSub; DVB). O mesmo criterio de faixasmkv.c.
static int legendaImagemMkv(const MkvFaixa *f) {
  return !strncmp(f->codec, "S_HDMV", 6) || !strncmp(f->codec, "S_VOBSUB", 8) ||
         !strncmp(f->codec, "S_DVBSUB", 8);
}

// Ver a nota em mkv.h. Puro: sem rede, sem estado — e o que o teste
// tests/mkv_legendas.sh exercita com um MKV de varias faixas ASS.
int mkv_casar_legendas(const MkvFaixa *fx, int n, const int *tvNum, int nTv,
                       int *idxFx) {
  int leg[MKV_MAX_FAIXAS], nLeg = 0, i, j, ok;
  const int TIPO_LEG = 17;
  if (!fx || !tvNum || !idxFx || nTv < 1) return MKV_CASA_NADA;
  for (i = 0; i < nTv; i++) idxFx[i] = -1;
  for (j = 0; j < n && nLeg < MKV_MAX_FAIXAS; j++)
    if (fx[j].tipo == TIPO_LEG) leg[nLeg++] = j;
  if (!nLeg) return MKV_CASA_NADA;

  // ORDINAL: a contagem precisa bater. Se a TV escondeu uma faixa (codec que
  // ela nao le), o ordinal dela ja nao aponta para a mesma TrackEntry, e casar
  // assim trocaria idiomas em silencio.
  // Cada ordinal uma vez so: repetido, alguma faixa da TV nao e quem diz ser.
  ok = nTv == nLeg;
  { unsigned char visto[MKV_MAX_FAIXAS] = {0};
    for (i = 0; ok && i < nTv; i++) {
      if (tvNum[i] < 0 || tvNum[i] >= nLeg || visto[tvNum[i]]) ok = 0;
      else visto[tvNum[i]] = 1;
    } }
  if (ok) {
    for (i = 0; i < nTv; i++) idxFx[i] = leg[tvNum[i]];
    return MKV_CASA_ORDINAL;
  }
  // A TV pode esconder as legendas de IMAGEM (PGS/VobSub) — e todo BD/remux de
  // anime as traz ao lado das ASS. Com elas fora do arquivo as contagens
  // batem. Primeiro o ordinal no arquivo inteiro (a TV so omitiu a lista, e o
  // trackNum seguiu a numeracao do arquivo); depois renumerado 0..k-1 entre as
  // de texto. Os dois so valem quando TODAS caem em faixa de texto, para o
  // ordinal nunca apontar uma imagem.
  { int txt[MKV_MAX_FAIXAS], nTxt = 0;
    for (j = 0; j < nLeg; j++) if (!legendaImagemMkv(&fx[leg[j]])) txt[nTxt++] = leg[j];
    if (nTxt != nLeg && nTxt == nTv) {
      unsigned char visto[MKV_MAX_FAIXAS] = {0};
      ok = 1;
      for (i = 0; ok && i < nTv; i++) {
        if (tvNum[i] < 0 || tvNum[i] >= nLeg || visto[tvNum[i]] || legendaImagemMkv(&fx[leg[tvNum[i]]])) ok = 0;
        else visto[tvNum[i]] = 1;
      }
      if (ok) {
        for (i = 0; i < nTv; i++) idxFx[i] = leg[tvNum[i]];
        return MKV_CASA_SEM_IMAGEM;
      }
      memset(visto, 0, sizeof visto);
      ok = 1;
      for (i = 0; ok && i < nTv; i++) {
        if (tvNum[i] < 0 || tvNum[i] >= nTxt || visto[tvNum[i]]) ok = 0;
        else visto[tvNum[i]] = 1;
      }
      if (ok) {
        for (i = 0; i < nTv; i++) idxFx[i] = txt[tvNum[i]];
        return MKV_CASA_SEM_IMAGEM;
      }
    } }

  ok = 1;
  for (i = 0; ok && i < nTv; i++) {
    int achou = -1;
    for (j = 0; j < nLeg; j++) if (fx[leg[j]].numero == tvNum[i]) { achou = leg[j]; break; }
    if (achou < 0) ok = 0; else idxFx[i] = achou;
  }
  if (ok) return MKV_CASA_NUMERO;
  for (i = 0; i < nTv; i++) idxFx[i] = -1;
  return MKV_CASA_NADA;
}
