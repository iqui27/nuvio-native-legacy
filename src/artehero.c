#include "artehero.h"
#include "artereserva.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// TRES REGRAS, na ordem em que valem a pena.
//
// 1. metahub `background`: o tamanho varia por titulo. Em tt27165187,
//    medido em 15/10, medium e 1280x720 e large e 3840x2160, a MESMA foto
//    do TMDB em w1280/original. Na Alta nativa sobe para large; Padrao e
//    navegador conservam medium. small (480x270) continua servindo o card.
//    Com id do IMDb a URL e deterministica, sem consulta de metadados.
// 2. TMDB `w1280` -> `original`: a escada do TMDB para backdrop e
//    w300/w780/w1280/original, sem nada entre 1280 e 3840. Para o desenho de
//    1920 o w1280 amplia 1,5x; `original` e o unico caminho para pixel de
//    verdade. O decode e limitado a 1920 pelo teto do cache (tex_obter_hero),
//    entao o custo e o download e a decodificacao, nao a memoria da textura.
// 3. O que ja esta la. Inclui o cartaz, que a home desenha CONTIDO no lado
//    direito em vez de esticar — ver desenhaArteHero.

// O ID DO TITULO, SEM O EPISODIO COLADO.
//
// Um item de "Continuar assistindo" de serie guarda `imdb` como
// "tt26545992:1:1" — id, temporada e episodio na mesma string, que e a chave
// que o app usa para progresso. O metahub responde por id PURO: com a string
// inteira a url sai "/tt26545992:1:1/1/1/original.jpg" e o servidor devolve
// corpo vazio. MEDIDO no log local: tres downloads falhados antes de eu ver.
static const char *idLimpo(const char *imdb, char *dst, size_t tam) {
  size_t i = 0;
  if (!imdb) return "";
  while (imdb[i] && imdb[i] != ':' && i + 1 < tam) { dst[i] = imdb[i]; i++; }
  dst[i] = 0;
  return dst;
}
static int idLimpoOk(const CatItem *item, char *dst, size_t tam) {
  if (!item || strncmp(item->imdb, "tt", 2)) return 0;
  idLimpo(item->imdb, dst, tam);
  return dst[0] != 0;
}

static int (*jaFalhou)(const char *) = NULL;
void artehero_definir_falhou(int (*falhou)(const char *caminho)) {
  jaFalhou = falhou;
}
static int (*fotoDaLista)(const char *, int, int, char *, size_t) = NULL;
void artehero_definir_foto(int (*foto)(const char *imdb, int temp, int ep, char *foto, size_t tam)) {
  fotoDaLista = foto;
}
static int falhou(const char *u) { return u && jaFalhou && jaFalhou(u); }

static int (*mesmaImagem)(const char *, const char *) = NULL;
void artehero_definir_igual(int (*igual)(const char *a, const char *b)) {
  mesmaImagem = igual;
}

static int (*resolvida)(const char *, char *, size_t) = NULL;
void artehero_definir_resolvida(int (*f)(const char *url, char *saida, size_t tam)) {
  resolvida = f;
}

static int fanartLigado;
void artehero_fanart_disponivel(int sim) { fanartLigado = sim ? 1 : 0; }

static int qualidadeImg = 1;
void artehero_qualidade(int nivel) {
  if (nivel >= 0 && nivel <= 2) qualidadeImg = nivel;
}

// FUNDO EM `original` SO ONDE O DECODE E ESCALADO. Na LG o JPEG passa por
// jpegrapido.c (libjpeg da TV, reducao na DCT): um backdrop 3840x2160 sai em
// 1920 sem nunca existir inteiro na memoria. Na Samsung o decode e do
// NAVEGADOR (createImageBitmap) e devolve os 3840x2160 cheios — 33 MB em
// ABGR8888 — dentro de um heap WASM de 256 MiB. MEDIDO no registro 1450
// (Tizen 6, 2 GB, 1.4.0): tres fundos `original` decodificados em 3 s, malloc
// de 21 para 68 MiB, 5,7 MiB livres no heap e `Aborted(OOM)` nove segundos
// depois — o unico abort fatal da 1.4.0. No Tizen a ALTA fica em w1280 para
// fundo e still; o logo (PNG pequeno) continua subindo.
static int fundoOriginal(void) {
#ifdef __EMSCRIPTEN__
  return 0;
#else
  return qualidadeImg == 2;
#endif
}

// So o endpoint conhecido de FUNDO: nao muda poster, logo, still, URL
// customizada ou a foto escolhida. O navegador conserva seu limite de decode.
static int metahubGrande(const char *u, char *saida, size_t tam) {
  static const char prefixo[] = "https://images.metahub.space/background/";
  const char *id, *p;
  int n;
  if (!fundoOriginal() || !u || strncmp(u, prefixo, sizeof prefixo - 1)) return 0;
  p = u + sizeof prefixo - 1;
  if (!strncmp(p, "medium/", 7)) id = p + 7;
  else if (!strncmp(p, "small/", 6)) id = p + 6;
  else return 0;
  if (strncmp(id, "tt", 2)) return 0;
  p = id + 2;
  while (*p >= '0' && *p <= '9') p++;
  if (p == id + 2 || strcmp(p, "/img")) return 0;
  n = snprintf(saida, tam, "%slarge/%s", prefixo, id);
  // Promocao e opcional: a foto menor que ja funcionava continua valendo
  // quando o cache ja sabe que a grande nao existe.
  return n >= 0 && (size_t)n < tam && !falhou(saida);
}

// fixar() mora mais abaixo (anel de buffers); declarado aqui para o card.
static const char *fixar(const char *u, const char *tmp);

const char *artehero_url_metahub_fundo(const CatItem *item) {
  char id[32], buf[256];
  if (!idLimpoOk(item, id, sizeof id)) return NULL;
  snprintf(buf, sizeof buf, "https://images.metahub.space/background/medium/%s/img", id);
  return falhou(buf) ? NULL : fixar(buf, buf);
}

const char *artehero_url_card(const CatItem *item) {
  if (!item) return NULL;
  if (item->backdrop[0]) return item->backdrop;
  // SEM FUNDO, A MESMA REGRA DO DESTAQUE (artehero_url): o metahub monta um
  // por id do IMDb antes de cair no cartaz. O card deitado so tinha o cartaz,
  // e o cartaz em pe dentro de um card deitado sai como uma faixa estreita no
  // meio do escuro — "AI for you" na C9 (29/09), enquanto o destaque do mesmo
  // titulo mostrava a foto larga certa.
  { char id[32], buf[256];
    if (idLimpoOk(item, id, sizeof id)) {
      snprintf(buf, sizeof buf, "https://images.metahub.space/background/medium/%s/img", id);
      if (!falhou(buf)) return fixar(buf, buf);
    } }
  if (item->poster[0]) return item->poster;
  return NULL;
}

// BUFFER DO ANEL, e nao estatico unico (issue #118, 1.4.2). O desenho do hero
// pede a arte do atual e a do anterior no MESMO quadro (home.c, arteA/arteB),
// e com um `static char buf` so o segundo pedido reescrevia o primeiro: o hero
// de Continuar assistindo desenhava o still do titulo anterior. fixar() esta
// mais abaixo e e o mesmo anel das fontes.

const char *artehero_url_episodio(const CatItem *item) {
  char buf[512];
  if (!item) return NULL;
  // The picture from the episode's own list, when the card came with one:
  // metahub may have another episode under this number (arte_reserva_still).
  if (fotoDaLista && item->temporada > 0 && item->episodio > 0 && !strncmp(item->imdb, "tt", 2) &&
      fotoDaLista(item->imdb, item->temporada, item->episodio, buf, sizeof buf)) {
    // On low, TMDB's at w780, as metahub's below.
    char *w = qualidadeImg == 0 ? strstr(buf, "image.tmdb.org/t/p/w1280/") : NULL;
    if (w) { w += strlen("image.tmdb.org/t/p/"); memmove(w + 4, w + 5, strlen(w + 5) + 1); memcpy(w, "w780", 4); }
    if (!falhou(buf)) return fixar(buf, buf);
  }
  // NA BAIXA O STILL VEM EM w780: e a mesma imagem, no tamanho que o metahub
  // serve mais rapido. O destaque amplia, e nesse nivel e isso que se pediu.
  if (qualidadeImg == 0) {
    if (item->temporada <= 0 || item->episodio <= 0) return NULL;
    if (strncmp(item->imdb, "tt", 2)) return NULL;
    { char id[32];
      idLimpo(item->imdb, id, sizeof id);
      snprintf(buf, sizeof buf,
               "https://episodes.metahub.space/%s/%d/%d/w780.jpg",
               id, item->temporada, item->episodio); }
    return fixar(buf, buf);
  }
  if (item->temporada <= 0 || item->episodio <= 0) return NULL;
  if (strncmp(item->imdb, "tt", 2)) return NULL;
  // O TAMANHO DO STILL SEGUE A QUALIDADE ESCOLHIDA, e aqui o motivo e MEDIDO na
  // C9 com a linha de decode lento:
  //
  //   fundo do metahub   1920x1080  ->   348, 379, 348 ms
  //   still `original`   3840x2160  ->  1596, 1627, 1966 ms
  //
  // Dois segundos e a arte chegando depois de a pessoa ter passado por ela, e
  // foi isso que o dono viu ("demorando bem mais para carregar as artes"). O
  // metahub nao tem um tamanho fixo para still: `original` e o que a fonte
  // tiver, e para varias series isso e 3840.
  //
  // No PADRAO o still vem em w1280 (1280x720, ~0,9 MP, da ordem de 150 ms) e o
  // desenho amplia 1,5x — a mesma conta que o fundo do TMDB fazia antes, e que
  // num still de episodio custa menos do que esperar dois segundos por ele. Na
  // ALTA vale a espera: e para isso que o nivel existe.
  { char id[32];
    const char *tam = fundoOriginal() ? "original" : "w1280";
    idLimpo(item->imdb, id, sizeof id);
    snprintf(buf, sizeof buf,
             "https://episodes.metahub.space/%s/%d/%d/%s.jpg",
             id, item->temporada, item->episodio, tam); }
  return fixar(buf, buf);
}

// IDIOMA NA URL VIRTUAL DO TMDB: ela e a chave do disco e da memoria, e sem o
// idioma a troca continuava mostrando a arte do anterior. "/pt", "/ja"...;
// ingles (ou sem resposta) fica "", a url de sempre. A definicao de verdade
// esta em descoberta.c; a fraca deixa este modulo compilar sozinho.
__attribute__((weak)) const char *desc_tmdb_idioma(void) { return ""; }
static const char *idiomaArte(char *buf, size_t n) {
  const char *i = desc_tmdb_idioma();
  buf[0] = 0;
  if (i[0] && i[1] && strncmp(i, "en", 2)) snprintf(buf, n, "/%.2s", i);
  return buf;
}

static const char *tmdbReserva(const CatItem *item, int logo) {
  char tmp[512];
  long id = item->tmdb;
  if (!strncmp(item->imdb, "tmdb:", 5)) id = atol(item->imdb + 5);
  if (id <= 0 && strncmp(item->imdb, "tt", 2)) return NULL;
  snprintf(tmp, sizeof tmp, "%s%s/%s/%s", ARTE_VIRTUAL_PREFIXO,
           logo ? "tmdblogo" : "tmdb", qualidadeImg == 2 ? "original" :
           qualidadeImg == 0 ? (logo ? "w500" : "w780") : "w1280", item->imdb);
  if (id > 0) {
    size_t len = strlen(tmp);
    snprintf(tmp + len, sizeof tmp - len, "/%c%ld", !strcmp(item->tipo, "series") ? 't' : 'm', id);
  }
  { size_t len = strlen(tmp); char ling[4];
    snprintf(tmp + len, sizeof tmp - len, "%s", idiomaArte(ling, sizeof ling)); }
  return falhou(tmp) ? NULL : fixar(tmp, tmp);
}

const char *artehero_url(const CatItem *item) {
  char buf[512];   // sai pelo anel (fixar): ver artehero_url_episodio
  const char *b;
  if (!item) return NULL;
  // A ESCOLHA A MAO VENCE (#142): player, fundo da pausa e o detalhe passam
  // por aqui.
  if ((b = artehero_url_escolhida(item)) != NULL) return b;
  b = item->backdrop;
  // Search seeds may repeat the poster as a backdrop. Resolve by TMDB ID.
  if (!strncmp(item->imdb, "tmdb:", 5) &&
      (!b[0] || !strcmp(b, item->poster) || falhou(b))) {
    if (item->backdropTmdb[0] && !falhou(item->backdropTmdb)) return item->backdropTmdb;
    const char *u = tmdbReserva(item, 0);
    if (u) return u;
  }
  // A MESMA IMAGEM DO CARD, SEMPRE (19/09, pedido do dono): "clicar no card e
  // as coisas simplesmente se posicionarem, nao uma mudanca de pagina". Ate
  // aqui o heroi e o detalhe pediam o fundo do METAHUB para todo titulo com
  // id do IMDb — outra foto, outro download, e quando o metahub nao tinha o
  // titulo (404) o detalhe abria SEM arte enquanto o card mostrava uma. Agora
  // heroi e detalhe sao o arquivo que o card ja baixou, decodificado inteiro
  // (a promocao de tex_cache): zero download novo, zero troca de foto. O
  // w1280 do TMDB amplia 1,5x na tela cheia; o Metahub tambem pode ser 1280.
  // Na ALTA o Metahub sobe para large e o TMDB para `original`, que com o
  // decode escalado (jpegrapido.c) sai em 1920 sem custar os 3840 inteiros.
  if (b[0]) {
    if (fundoOriginal()) {
      if (metahubGrande(b, buf, sizeof buf)) return fixar(buf, buf);
      const char *p = strstr(b, "/t/p/w1280/");
      if (!p) p = strstr(b, "/t/p/w780/");
      if (p) {
        size_t pre = (size_t)(p - b);
        const char *resto = strchr(p + 5, '/');   // depois do tamanho
        if (pre < sizeof buf && resto && resto[1]) {
          snprintf(buf, sizeof buf, "%.*s/t/p/original/%s", (int)pre, b, resto + 1);
          return fixar(buf, buf);
        }
      }
      { const char *p2 = strstr(b, "/medium/");
        if (p2 && strstr(b, "media.trakt.tv")) {
          size_t pre = (size_t)(p2 - b);
          if (pre < sizeof buf) {
            snprintf(buf, sizeof buf, "%.*s/full/%s", (int)pre, b, p2 + strlen("/medium/"));
            return fixar(buf, buf);
          }
        } }
    }
    return b;
  }
  // SEM FUNDO NENHUM: o metahub monta um por id do IMDb — fundo de verdade em
  // vez do cartaz esticado. Se ja falhou, o cartaz.
  if (!strncmp(item->imdb, "tt", 2)) {
    char id[32];
    idLimpo(item->imdb, id, sizeof id);
    snprintf(buf, sizeof buf,
             "https://images.metahub.space/background/medium/%s/img", id);
    { char grande[sizeof buf];
      if (metahubGrande(buf, grande, sizeof grande)) return fixar(grande, grande); }
    if (!falhou(buf)) return fixar(buf, buf);
  }
  if (item->poster[0]) return item->poster;
  return NULL;
}

// POR QUE O AJUSTE "BACKGROUND DO HERO" NAO FAZIA NADA (22/09, dono: "a
// settings de selecionar o source das artes nao ta funcionando").
//
// A versao anterior so devolvia TMDB/Trakt quando o item JA trazia a url
// daquela fonte (backdropTmdb/backdropTrakt), e NULL no resto — e o chamador
// (home.c, arte_hero_do_item) caia em artehero_url(), a arte automatica. Um
// item do Cinemeta chega com `background` = metahub/<tt> (curl no top de
// filmes em 22/09: os tres primeiros, os tres assim) e mais nada:
//   1 Catalogo  = backdropCatalogo = backdrop = metahub/<tt>
//   2 Metahub   = metahub/<tt>, montado pelo id: o MESMO arquivo
//   3 TMDB      = NULL -> automatico -> metahub/<tt>
//   4 Trakt     = NULL -> automatico -> metahub/<tt>
// Cinco escolhas, uma imagem. backdropTmdb so nasce quando o titulo e ABERTO
// (fotosDoElenco, descoberta.c) ou vem de catalogo do TMDB; backdropTrakt so
// em item vindo de lista do Trakt. E o card nunca lia o ajuste.
//
// Agora TMDB e Trakt sem url no item viram url VIRTUAL pelo id do IMDb
// (artereserva.h), resolvida no fio de rede do tex_cache: uma consulta por
// titulo, cacheada em disco sob a virtual.
// O ANO do titulo, da linha "2022 · 3 temporadas" do catalogo. 0 = nao ha.
static int anoDoItem(const CatItem *item) {
  const char *p = item->meta;
  for (; p && p[0]; p++)
    if (p[0] >= '0' && p[0] <= '9' && p[1] >= '0' && p[1] <= '9' &&
        p[2] >= '0' && p[2] <= '9' && p[3] >= '0' && p[3] <= '9' &&
        !(p[4] >= '0' && p[4] <= '9')) {
      int a = atoi(p);
      if (a > 1880 && a < 2100) return a;
    }
  return 0;
}

static int ehSerie(const CatItem *item) { return !strcmp(item->tipo, "series"); }

// O titulo num segmento da url virtual: o mesmo codigo de af_codificar
// (artefontes.c, que o resolvedor usa para decodificar), repetido aqui para
// este modulo continuar sem dependencia — varios testes o compilam sozinho.
static void codificar(const char *s, char *dst, size_t n) {
  static const char hex[] = "0123456789ABCDEF";
  size_t k = 0;
  for (; s && *s && k + 4 < n; s++) {
    unsigned char c = (unsigned char)*s;
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
        c == '-' || c == '_' || c == '.' || c == '~') dst[k++] = (char)c;
    else { dst[k++] = '%'; dst[k++] = hex[c >> 4]; dst[k++] = hex[c & 15]; }
  }
  if (n) dst[k] = 0;
}

// ANIME: id de addon de anime (kitsu:, mal:, anilist:) ou, para um tt,
// genero Animacao/Anime E pais Japao. So o genero pegaria Pixar e Disney,
// e cada um custaria duas buscas (Kitsu e AniList) para nada.
int artehero_eh_anime(const CatItem *item) {
  if (!strncmp(item->imdb, "kitsu:", 6) || !strncmp(item->imdb, "mal:", 4) ||
      !strncmp(item->imdb, "anilist:", 8)) return 1;
  if (strncmp(item->imdb, "tt", 2)) return 0;
  if (!strstr(item->genero, "Anima") && !strstr(item->genero, "Anime")) return 0;
  return strstr(item->pais, "Jap") != NULL;
}

// Tamanho do TMDB por aparelho e qualidade (23/09/2026). MEDIDO na C9 com
// conexao nova, backdrop de Um Sonho de Liberdade: w780 63 KB 0,84-1,05 s,
// w1280 208 KB 1,14-1,19 s, original (1920 neste titulo) 446 KB 1,23-1,34 s;
// com a conexao reusada 0,26 / 0,32 / 0,37 s. A rede quase nao separa os
// tres: o que separa e o decode (o original de varios titulos e 3840, ~1,6 s
// na C9). Baixa = w780, Padrao = w1280, Alta na LG = original; Samsung nunca
// original (fundoOriginal).
static const char *tamTmdb(int grande) {
  if (qualidadeImg == 0) return "w780";
  return grande && fundoOriginal() ? "original" : "w1280";
}

// "/m278" ou "/t1399" quando o item ja sabe o id do TMDB (moviedb_id do
// Cinemeta): o resolvedor pula o /find. Depois vem o idioma (idiomaArte).
static const char *sufixoTmdb(const CatItem *item, char *buf, size_t n) {
  char ling[4];
  size_t len;
  buf[0] = 0;
  if (item->tmdb > 0 && item->tipo[0])
    snprintf(buf, n, "/%c%ld", ehSerie(item) ? 't' : 'm', item->tmdb);
  len = strlen(buf);
  snprintf(buf + len, n - len, "%s", idiomaArte(ling, sizeof ling));
  return buf;
}

static const char *urlDaFonte(const CatItem *item, int fonte, int grande,
                              char *saida, size_t tam) {
  const char *b = NULL;
  char id[32], suf[32];
  int temTt;
  if (!item) return NULL;
  temTt = !strncmp(item->imdb, "tt", 2);
  if (temTt) idLimpo(item->imdb, id, sizeof id);
  switch (fonte) {
    case ARTEHERO_TMDB_OUTRO:
      if (!temTt) return NULL;
      snprintf(saida, tam, "%s" "tmdbalt/%s/%s%s", ARTE_VIRTUAL_PREFIXO,
               tamTmdb(grande), id, sufixoTmdb(item, suf, sizeof suf));
      return saida;
    case ARTEHERO_APPLE: {
      // Um tamanho para card e destaque (o mesmo arquivo): 1920 na LG, 1280
      // na Samsung e na Baixa.
      char enc[200];
      int ano = anoDoItem(item);
#ifdef __EMSCRIPTEN__
      const char *t = "1280";
#else
      const char *t = qualidadeImg == 0 ? "1280" : "1920";
#endif
      if (!temTt || !ano || !item->titulo[0]) return NULL;
      codificar(item->titulo, enc, sizeof enc);
      // v2 separa no disco a arte antiga, que podia vir do tipo oposto.
      snprintf(saida, tam, "%s" "apple/%s/v2/%s/%c/%d/%s", ARTE_VIRTUAL_PREFIXO,
               t, id, ehSerie(item) ? 's' : 'm', ano, enc);
      return saida;
    }
    case ARTEHERO_FANART:
      if (!fanartLigado || !temTt) return NULL;
      snprintf(saida, tam, "%s" "fanart/full/%s/%c/%ld", ARTE_VIRTUAL_PREFIXO,
               id, ehSerie(item) ? 's' : 'm', item->tmdb > 0 ? item->tmdb : 0L);
      return saida;
    case ARTEHERO_ANIME: {
      char enc[200], aid[40];
      if (!artehero_eh_anime(item)) return NULL;
      if (temTt) snprintf(aid, sizeof aid, "%s", id);
      else {
        // "kitsu:7442" inteiro; um ":<episodio>" depois dele sai.
        const char *d = strchr(item->imdb, ':');
        const char *d2 = d ? strchr(d + 1, ':') : NULL;
        size_t n = d2 ? (size_t)(d2 - item->imdb) : strlen(item->imdb);
        if (n >= sizeof aid) return NULL;
        memcpy(aid, item->imdb, n); aid[n] = 0;
      }
      codificar(item->titulo, enc, sizeof enc);
      snprintf(saida, tam, "%s" "anime/large/%s/%c/%d/%s", ARTE_VIRTUAL_PREFIXO,
               aid, ehSerie(item) ? 's' : 'm', anoDoItem(item), enc);
      return saida;
    }
    case ARTEHERO_CATALOGO:
      b = item->backdropCatalogo[0] ? item->backdropCatalogo
        : item->backdrop[0] ? item->backdrop : NULL;
      break;
    case ARTEHERO_METAHUB:
      // O card conserva medium; so a tela cheia na Alta nativa sobe.
      if (!temTt) return NULL;
      snprintf(saida, tam, "https://images.metahub.space/background/medium/%s/img", id);
      if (grande) {
        char maior[512];
        if (metahubGrande(saida, maior, sizeof maior)) snprintf(saida, tam, "%s", maior);
      }
      return saida;
    case ARTEHERO_TMDB:
      if (!temTt && !strncmp(item->imdb, "tmdb:", 5)) return tmdbReserva(item, 0);
      b = item->backdropTmdb[0] ? item->backdropTmdb :
          strstr(item->backdrop, "image.tmdb.org/t/p/") ? item->backdrop : NULL;
      if (!b && temTt) {
        snprintf(saida, tam, "%s" "tmdb/%s/%s%s", ARTE_VIRTUAL_PREFIXO,
                 tamTmdb(grande), id, sufixoTmdb(item, suf, sizeof suf));
        return saida;
      }
      break;
    case ARTEHERO_TRAKT:
      b = item->backdropTrakt[0] ? item->backdropTrakt :
          strstr(item->backdrop, "media.trakt.tv/") ? item->backdrop : NULL;
      if (!b && temTt) {
        snprintf(saida, tam, "%s" "trakt/%s/%s", ARTE_VIRTUAL_PREFIXO,
                 grande && fundoOriginal() ? "full" : "medium", id);
        return saida;
      }
      break;
    default: return NULL;
  }
  if (!b || !b[0]) return NULL;
  if (!grande || !fundoOriginal()) return b;
  if (metahubGrande(b, saida, tam)) return saida;
  // Tela cheia na ALTA: a mesma subida para o original que artehero_url faz.
  { const char *p = strstr(b, "/t/p/w1280/");
    if (!p) p = strstr(b, "/t/p/w780/");
    if (p) {
      size_t pre = (size_t)(p - b);
      const char *resto = strchr(p + 5, '/');
      if (pre < tam && resto && resto[1]) {
        snprintf(saida, tam, "%.*s/t/p/original/%s", (int)pre, b, resto + 1);
        return saida;
      }
    } }
  { const char *p2 = strstr(b, "/medium/");
    if (p2 && strstr(b, "media.trakt.tv/")) {
      size_t pre = (size_t)(p2 - b);
      if (pre < tam) {
        snprintf(saida, tam, "%.*s/full/%s", (int)pre, b, p2 + strlen("/medium/"));
        return saida;
      }
    } }
  return b;
}

// O hero pede a arte atual e a anterior no mesmo quadro durante a mistura, e
// o card e o destaque do mesmo titulo tambem. Um buffer unico faria a ultima
// url montada sobrescrever as outras. As tentativas montam num buffer LOCAL e
// so a vencedora ocupa o anel — assim cada chamada gasta UMA posicao, e 16
// cobre destaque atual/anterior, prefetch e os cards do quadro com folga.
static const char *fixar(const char *u, const char *tmp) {
  static char anel[16][512];
  static int vez;
  char *b;
  if (u != tmp) return u;              // url do proprio item: ja e estavel
  b = anel[vez++ % 16];
  snprintf(b, sizeof anel[0], "%s", tmp);
  return b;
}

// --- A ESCOLHA A MAO (#142) --------------------------------------------------
// Ver artehero.h. Tudo aqui e barato de proposito: com a tabela vazia as duas
// funcoes registradas devolvem NULL na primeira linha, e e o caso da home de
// quase todo mundo.
static const char *(*escFundo)(const char *) = NULL;
static const char *(*escLogo)(const char *) = NULL;
static int escSuspensa;

void artehero_definir_escolha(const char *(*fundo)(const char *id),
                              const char *(*logo)(const char *id)) {
  escFundo = fundo;
  escLogo = logo;
}
void artehero_escolha_suspender(int sim) { escSuspensa = sim ? 1 : 0; }

void artehero_id_escolha(const CatItem *item, char *dst, size_t n) {
  if (!n) return;
  dst[0] = 0;
  if (!item) return;
  if (item->imdb[0]) snprintf(dst, n, "%s", item->imdb);
  else if (item->tmdb > 0)
    snprintf(dst, n, "tmdb:%c%ld", ehSerie(item) ? 't' : 'm', item->tmdb);
}

const char *artehero_url_escolhida(const CatItem *item) {
  char id[64];
  const char *u;
  if (!item || !escFundo || escSuspensa) return NULL;
  artehero_id_escolha(item, id, sizeof id);
  if (!id[0] || !(u = escFundo(id)) || !u[0]) return NULL;
  u = artehero_url_escolha_grande(u);
  return falhou(u) ? NULL : u;
}

// GUARDADA NO TAMANHO DO CARD (TMDB w1280), PEDIDA NO DE TELA CHEIA: a mesma
// escada de tamTmdb — w780 na baixa, original na alta da LG. Sem isto a
// escolha feita na Samsung pediria original na LG e vice-versa. A tela de
// escolha pede a previa por aqui tambem: a textura que ela carrega e a mesma
// que o destaque vai pedir depois do OK.
const char *artehero_url_escolha_grande(const char *u) {
  static const char apple[] = ARTE_VIRTUAL_PREFIXO "apple/";
  char buf[512];
  const char *p;
  if (!u || !u[0]) return u;
  // Escolha Apple antiga: invalida a chave do disco sem alterar a persistencia.
  if (!strncmp(u, apple, sizeof apple - 1) &&
      (p = strchr(u + sizeof apple - 1, '/')) != NULL && !strncmp(p, "/tt", 3)) {
    if (snprintf(buf, sizeof buf, "%.*s/v2%s", (int)(p - u), u, p) < (int)sizeof buf)
      return fixar(buf, buf);
  }
  if (metahubGrande(u, buf, sizeof buf)) return fixar(buf, buf);
  if ((p = strstr(u, "/t/p/")) != NULL) {
    const char *nome = strchr(p + 5, '/');
    size_t pre = (size_t)(p - u);
    if (nome && nome[1] && pre < 300) {
      snprintf(buf, sizeof buf, "%.*s/t/p/%s%s", (int)pre, u, tamTmdb(1), nome);
      return fixar(buf, buf);
    }
  }
  return u;
}

const char *artehero_logo_escolhido(const CatItem *item) {
  char id[64];
  const char *u;
  if (!item || !escLogo || escSuspensa) return NULL;
  artehero_id_escolha(item, id, sizeof id);
  if (!id[0] || !(u = escLogo(id)) || !u[0]) return NULL;
  u = artehero_url_logo(u);
  return u && !falhou(u) ? u : NULL;
}

const char *artehero_url_fonte(const CatItem *item, int fonte) {
  char tmp[512];
  if (!item) return NULL;
  if (fonte <= ARTEHERO_AUTO) return artehero_url(item);
  return fixar(urlDaFonte(item, fonte, 1, tmp, sizeof tmp), tmp);
}

// A MESMA FOTO em tamanhos diferentes conta como igual: TMDB w1280 e
// original do mesmo arquivo, Trakt medium e full, metahub pelo id. Sem isto o
// modo "diferente" aceitaria como "outra arte" o original do proprio card.
static void chaveFoto(const char *u, char *k, size_t n) {
  const char *p;
  if (!u) { k[0] = 0; return; }
  if ((p = strstr(u, "/t/p/")) != NULL && (p = strchr(p + 5, '/')) != NULL) {
    snprintf(k, n, "tmdb%s", p); return;
  }
  if (strstr(u, "media.trakt.tv/") &&
      ((p = strstr(u, "/medium/")) != NULL || (p = strstr(u, "/full/")) != NULL)) {
    snprintf(k, n, "trakt%s", strchr(p + 1, '/')); return;
  }
  if ((p = strstr(u, "images.metahub.space/background/")) != NULL &&
      (p = strchr(p + 32, '/')) != NULL) {
    snprintf(k, n, "metahub%s", p); return;
  }
  if (!strncmp(u, ARTE_VIRTUAL_PREFIXO, strlen(ARTE_VIRTUAL_PREFIXO))) {
    const char *f = u + strlen(ARTE_VIRTUAL_PREFIXO), *t = strchr(f, '/');
    if (t && (p = strchr(t + 1, '/')) != NULL) {
      snprintf(k, n, "v%.*s%s", (int)(t - f), f, p); return;
    }
  }
  snprintf(k, n, "%s", u);
}
static int mesmaFoto(const char *a, const char *b) {
  char ka[512], kb[512];
  if (!a || !b) return 0;
  chaveFoto(a, ka, sizeof ka);
  chaveFoto(b, kb, sizeof kb);
  if (!strcmp(ka, kb)) return 1;
  // Uma virtual ja resolvida compara pela url REAL: o outro do TMDB que caiu
  // no mesmo backdrop do card (em outro tamanho) e a mesma foto.
  if (resolvida) {
    char ra[600], rb[600];
    const char *xa = resolvida(a, ra, sizeof ra) ? ra : a;
    const char *xb = resolvida(b, rb, sizeof rb) ? rb : b;
    if (xa != a || xb != b) {
      chaveFoto(xa, ka, sizeof ka);
      chaveFoto(xb, kb, sizeof kb);
      if (!strcmp(ka, kb)) return 1;
    }
  }
  // Caminhos diferentes, mesmo arquivo: catalogo do Cinemeta x metahub pelo
  // id (1763947 bytes nos dois no relatorio 1669), ou uma virtual que
  // resolveu para a url do card. So se sabe depois do download.
  return mesmaImagem && mesmaImagem(a, b);
}

int artehero_mesma_foto(const char *a, const char *b) { return mesmaFoto(a, b); }

// "FUNDO DO DESTAQUE DO ADDON" (ajuste local, desligado de fabrica). Ligado,
// o `background` que o addon mandou no catalogo vence a fonte escolhida e o
// "outra arte" — so a escolha a mao (#142) vem antes. Conta como fundo do
// addon: item com origem (veio de um catalogo de addon) e backdropCatalogo que
// nao e o proprio poster (deMeta copia o poster quando o addon nao manda
// fundo). Sem isso, ou se ja falhou, NULL e vale a politica de sempre.
static int fundoAddon;
void artehero_fundo_addon(int sim) { fundoAddon = sim ? 1 : 0; }
static const char *urlAddon(const CatItem *item, int grande, char *tmp, size_t tam) {
  const char *u;
  if (!fundoAddon || !item || !item->origem[0] || !item->backdropCatalogo[0] ||
      !strcmp(item->backdropCatalogo, item->poster)) return NULL;
  u = urlDaFonte(item, ARTEHERO_CATALOGO, grande, tmp, tam);
  return (u && !falhou(u)) ? u : NULL;
}

const char *artehero_url_card_fonte(const CatItem *item, int fonte, int diferente) {
  char tmp[512];
  const char *u;
  if (!item) return NULL;
  if ((u = urlAddon(item, 0, tmp, sizeof tmp)) != NULL) return fixar(u, tmp);
  // Diferente LIGADO: o card fica com a arte do catalogo, sempre; a fonte
  // escolhida vai so para o destaque e o detalhe (regra no .h).
  if (diferente || fonte <= ARTEHERO_AUTO) return artehero_url_card(item);
  u = urlDaFonte(item, fonte, 0, tmp, sizeof tmp);
  if (u && !falhou(u)) return fixar(u, tmp);
  return artehero_url_card(item);
}

const char *artehero_url_destaque(const CatItem *item, int fonte, int diferente) {
  // Ordem de busca de "outra arte" quando a escolhida nao serve: TMDB e Trakt
  // primeiro porque sao as que costumam ser OUTRA foto do metahub/Cinemeta
  // (o fanart do Trakt vem do fanart.tv); o metahub e o catalogo por ultimo.
  // (23/09) Apple e o OUTRO do TMDB primeiro: sao as unicas que nao saem da
  // mesma pilha de backdrops do TMDB que o metahub usa (ver ARTEHERO_TMDB_OUTRO
  // no .h). A Apple tambem e a mais rapida medida na C9 (busca 0,4-0,5 s +
  // imagem 0,25-0,29 s, contra 0,7 + 1,2 s do TMDB com conexao nova).
  // (23/09) O Trakt SAIU da busca automatica: a fanart dele nao diz idioma
  // nem se tem letreiro, e na C9 veio cartaz com titulo por cima (The Runner
  // em polones, Batman Knightfall com o nome gigante atras do nosso logo).
  // Continua valendo quando o dono escolhe Trakt a mao (`fonte` acima).
  static const int ORDEM[] = { ARTEHERO_APPLE, ARTEHERO_TMDB_OUTRO,
                               ARTEHERO_FANART, ARTEHERO_ANIME,
                               ARTEHERO_TMDB,
                               ARTEHERO_METAHUB, ARTEHERO_CATALOGO };
  char tmp[512];
  const char *card, *u;
  int i;
  if (!item) return NULL;
  // A escolha a mao vence a fonte dos Ajustes e o "outra arte" (#142).
  if ((u = artehero_url_escolhida(item)) != NULL) return u;
  if ((u = urlAddon(item, 1, tmp, sizeof tmp)) != NULL) return fixar(u, tmp);
  if (!diferente) {
    // PADRAO: a mesma imagem do card (19/09), agora com a fonte escolhida
    // valendo para os dois. Sem a fonte, a arte automatica.
    if (fonte <= ARTEHERO_AUTO) return artehero_url(item);
    u = urlDaFonte(item, fonte, 1, tmp, sizeof tmp);
    if (u && !falhou(u)) return fixar(u, tmp);
    return artehero_url(item);
  }
  card = artehero_url_card(item);
  // Com outra arte, TMDB e o OUTRO backdrop do TMDB, nao o padrao.
  if (fonte == ARTEHERO_TMDB) fonte = ARTEHERO_TMDB_OUTRO;
  if (fonte > ARTEHERO_AUTO) {
    u = urlDaFonte(item, fonte, 1, tmp, sizeof tmp);
    if (u && !falhou(u) && !mesmaFoto(u, card)) return fixar(u, tmp);
  }
  for (i = 0; i < (int)(sizeof ORDEM / sizeof *ORDEM); i++) {
    if (ORDEM[i] == fonte) continue;
    u = urlDaFonte(item, ORDEM[i], 1, tmp, sizeof tmp);
    if (u && !falhou(u) && !mesmaFoto(u, card)) return fixar(u, tmp);
  }
  // Nenhuma outra existe (sem id do IMDb, tudo falhou): a do card, que e
  // melhor que tela vazia.
  return artehero_url(item);
}

// O LOGO DO TITULO. Mesmo problema do fundo, numa escada diferente.
//
// O Cinemeta devolve o logo do TMDB em `/t/p/original/`, e o desenho maior que
// existe para ele tem 1000 px de largura (NV_DETW_LOGO_MAXW). MEDIDO em 17/09
// com curl no logo de um titulo real (xSj9QrjsR8fZnSuEt6e7QZvrqSy.png):
// `original` e 4127x2000 e 11,9 MB, `w1280` e 1279x620 e 828 KB, `w780` e
// 780x378 e 321 KB, `w500` e 499x242 e 144 KB. Sao dez vezes menos pixels para
// decodificar chegando ao mesmo desenho — no log da C9 esse `original` levou
// 1303, 1464 e 1480 ms, tres vezes, para sair a 480, 512 e 640 px de largura.
//
// A escada documentada do TMDB para logo para em w500, mas o CDN responde a
// w780 e w1280 (conferido acima, os dois com 200 e PNG do tamanho pedido) — o
// redimensionador e o mesmo para todos os tipos.
//
// Na alta a interface e desenhada em 2x, entao o logo pode ocupar 2000 px e so
// `original` tem pixel para isso.
// POR QUE UM ANEL DE BUFFERS e nao um estatico so, como o resto deste arquivo:
// o fundo de tela cheia e UM por quadro, mas o logo nao. A home desenha o do
// destaque, o da colecao e o do card focado no MESMO quadro, e cada um chama
// tex_obter, tex_aspecto e tex_marca_escura com a string — se todos
// compartilhassem um buffer, o segundo desenho reescreveria a url que o
// primeiro ainda esta usando e as texturas sairiam trocadas. Quatro cobre os
// desenhos simultaneos que existem hoje com folga.
#define LOGO_ANEL 4
const char *artehero_url_logo(const char *logo) {
  return artehero_url_logo_larg(logo, 0.0f);
}

// TAMANHO PELO DESENHO. O TMDB serve o mesmo logo em w300, w500, w780, w1280
// e original; um card de fileira desenha o logo com ~300 px e o detalhe com
// ate 1000. MEDIDO na C9 em 19/09: logos de 1280x1152 e 1280x1307 (PNG, w1280)
// levavam 300 a 460 ms para virar 480 a 640 px de textura — o decode de um
// backdrop inteiro por um logo de card. `larg` 0 = nao se sabe: fica o teto
// da qualidade, como antes. Qualidade baixa desce um degrau; alta pede sempre
// o original.
const char *artehero_url_logo_larg(const char *logo, float larg) {
  static char anel[LOGO_ANEL][512];
  static int vez;
  char *buf;
  const char *p, *nome;
  const char *tam;
  // UM TAMANHO SO, para todo lugar (dono, 20/09/2026: "a arte do titulo
  // demora muito pra carregar e ja temos a arte no card — nao da para usar
  // uma em alta para tudo?"). Antes a escada w300/w500/w780/w1280 seguia a
  // largura pedida: o card aberto pedia w500, o heroi e o detalhe w1280 — tres
  // ARQUIVOS diferentes da mesma logo, e abrir o titulo baixava a w1280 do
  // zero mesmo com a w500 ja na tela. Agora a URL e a mesma em todos: o
  // primeiro a mostrar baixa uma vez, os outros reaproveitam o arquivo (a
  // decodificacao sobe de tamanho localmente, sem rede). O card paga um PNG
  // maior (~150 KB contra ~60), uma vez por titulo.
  (void)larg;
  if (qualidadeImg == 2) tam = "original";
  else tam = qualidadeImg == 0 ? "w500" : "w1280";
  if (!logo || !logo[0]) return logo;
  // SVG NAO DECODIFICA. Item com logo .svg pode ja estar gravado no cache do
  // catalogo (entrado antes do filtro da descoberta); devolver a url faria o
  // desenho pedir uma textura que morre em "resposta nao e imagem" e fica
  // FALHOU para sempre — e enquanto isso a caixa do logo ficava vazia em vez
  // de cair no nome escrito, porque para quem desenha "svg" e "carregando"
  // sao indistinguiveis. NULL devolve o fallback de sempre.
  { size_t n = strlen(logo);
    if (n > 4 && !strcmp(logo + n - 4, ".svg")) return NULL; }
  p = strstr(logo, "/t/p/");
  if (!p) return logo;                       // metahub, arquivo local, etc.
  nome = strchr(p + 5, '/');                 // pula o tamanho que veio
  if (!nome || !nome[1]) return logo;
  buf = anel[vez];
  vez = (vez + 1) % LOGO_ANEL;
  { size_t pre = (size_t)(p - logo);
    if (pre >= sizeof anel[0]) return logo;
    snprintf(buf, sizeof anel[0], "%.*s/t/p/%s%s", (int)pre, logo, tam, nome); }
  return buf;
}

typedef struct {
  char imdb[sizeof(((CatItem *)0)->imdb)];
  char tipo[sizeof(((CatItem *)0)->tipo)];
  char url[512];
  char idioma[4];   // trocar o idioma refaz a escolha, mesmo no mesmo titulo
  int ativo;
} LogoSessao;

static LogoSessao logoSessao;

static int logo_sessao_mesma(const CatItem *item) {
  char ling[4];
  return item && item->imdb[0] && logoSessao.ativo &&
         !strcmp(logoSessao.idioma, idiomaArte(ling, sizeof ling)) &&
         !strcmp(logoSessao.imdb, item->imdb) &&
         !strcmp(logoSessao.tipo, item->tipo);
}

static void logo_sessao_guardar(const char *url) {
  if (url && url[0]) snprintf(logoSessao.url, sizeof logoSessao.url, "%s", url);
}

void artehero_logo_sessao_iniciar(const CatItem *item) {
  const char *url;
  if (!item || !item->imdb[0]) {
    memset(&logoSessao, 0, sizeof logoSessao);
    return;
  }
  if (logo_sessao_mesma(item)) {
    // Só uma falha definitiva libera a seleção. Enquanto está pendente, a
    // tela continua apontando para a arte que já estava escolhida.
    if (logoSessao.url[0] && falhou(logoSessao.url)) logoSessao.url[0] = 0;
  } else {
    memset(&logoSessao, 0, sizeof logoSessao);
    logoSessao.ativo = 1;
    snprintf(logoSessao.imdb, sizeof logoSessao.imdb, "%s", item->imdb);
    snprintf(logoSessao.tipo, sizeof logoSessao.tipo, "%s", item->tipo);
    idiomaArte(logoSessao.idioma, sizeof logoSessao.idioma);
  }
  if (!logoSessao.url[0] && item->logo[0]) {
    url = artehero_url_logo(item->logo);
    if (url && !falhou(url)) logo_sessao_guardar(url);
  }
}

static const char *logoAutomatico(const CatItem *item) {
  if (!item) return NULL;
  const char *url = artehero_url_logo(item->logo);
  if (url && url[0] && !falhou(url)) return url;
  return tmdbReserva(item, 1);
}

const char *artehero_logo_sessao(const CatItem *item) {
  const char *url;
  if ((url = artehero_logo_escolhido(item)) != NULL) return url;
  if (!item) return NULL;
  if (logo_sessao_mesma(item)) {
    if (logoSessao.url[0] && !falhou(logoSessao.url)) return logoSessao.url;
    logoSessao.url[0] = 0;
    url = logoAutomatico(item);
    if (url) logo_sessao_guardar(url);
    return url;
  }
  // A Home sem uma sessão aberta apenas normaliza o item corrente; não o
  // transforma em snapshot, para um card vizinho nunca roubar a identidade.
  return logoAutomatico(item);
}

const char *artehero_logo_sessao_observar(const CatItem *item) {
  { const char *e = artehero_logo_escolhido(item); if (e) return e; }
  if (!item || !item->imdb[0])
    return item && item->logo[0] ? artehero_url_logo(item->logo) : NULL;
  if (!logo_sessao_mesma(item)) {
    memset(&logoSessao, 0, sizeof logoSessao);
    logoSessao.ativo = 1;
    snprintf(logoSessao.imdb, sizeof logoSessao.imdb, "%s", item->imdb);
    snprintf(logoSessao.tipo, sizeof logoSessao.tipo, "%s", item->tipo);
    idiomaArte(logoSessao.idioma, sizeof logoSessao.idioma);
  }
  if (logoSessao.url[0] && !falhou(logoSessao.url)) return logoSessao.url;
  logoSessao.url[0] = 0;
  const char *url = logoAutomatico(item);
  if (url) logo_sessao_guardar(url);
  return url;
}

// Um lote do destaque (8) ou do Continuar assistindo (32) tem o titulo em foco e
// outros, e qualquer deles pode ser o da sessao quando o aviso chega: ficam os
// ultimos.
#define LOGO_LOC_N 40
static struct { char imdb[sizeof(((CatItem *)0)->imdb)]; char tipo[sizeof(((CatItem *)0)->tipo)];
                char logo[sizeof(((CatItem *)0)->logo)]; }
  logoLoc[LOGO_LOC_N];
static int logoLocProx, logoLocHa;
static pthread_mutex_t logoLocTrava = PTHREAD_MUTEX_INITIALIZER;

void artehero_logo_sessao_localizado(const char *imdb, const char *tipo, const char *logo) {
  int i;
  if (!imdb || !imdb[0] || !tipo || !tipo[0] || !logo || !logo[0]) return;
  pthread_mutex_lock(&logoLocTrava);
  for (i = 0; i < LOGO_LOC_N &&
       (strcmp(logoLoc[i].imdb, imdb) || strcmp(logoLoc[i].tipo, tipo)); i++) ;
  if (i == LOGO_LOC_N) { i = logoLocProx; logoLocProx = (logoLocProx + 1) % LOGO_LOC_N; }
  snprintf(logoLoc[i].imdb, sizeof logoLoc[i].imdb, "%s", imdb);
  snprintf(logoLoc[i].tipo, sizeof logoLoc[i].tipo, "%s", tipo);
  snprintf(logoLoc[i].logo, sizeof logoLoc[i].logo, "%s", logo);
  __atomic_store_n(&logoLocHa, 1, __ATOMIC_RELEASE);
  pthread_mutex_unlock(&logoLocTrava);
}

const char *artehero_logo_sessao_troca(const CatItem *item) {
  const char *url;
  int i, meu = 0;
  if (!__atomic_load_n(&logoLocHa, __ATOMIC_ACQUIRE) || !logo_sessao_mesma(item) ||
      !logoSessao.url[0] || artehero_logo_escolhido(item)) return NULL;
  // So o logo que o item mostra agora: o catalogo pode ter mudado depois do aviso.
  pthread_mutex_lock(&logoLocTrava);
  for (i = 0; i < LOGO_LOC_N && !meu; i++)
    meu = !strcmp(logoLoc[i].imdb, item->imdb) && !strcmp(logoLoc[i].tipo, item->tipo) &&
          !strcmp(logoLoc[i].logo, item->logo);
  pthread_mutex_unlock(&logoLocTrava);
  if (!meu) return NULL;
  url = artehero_url_logo(item->logo);
  return url && strcmp(url, logoSessao.url) && !falhou(url) ? url : NULL;
}

void artehero_logo_sessao_trocar(const CatItem *item, const char *url) {
  if (logo_sessao_mesma(item)) logo_sessao_guardar(url);
}

const char *artehero_logo_sessao_larg(const CatItem *item, float larg) {
  { const char *e = artehero_logo_escolhido(item); if (e) return e; }
  if (logo_sessao_mesma(item)) return artehero_logo_sessao(item);
  (void)larg;
  return logoAutomatico(item);
}
