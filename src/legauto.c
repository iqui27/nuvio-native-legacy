#include "legauto.h"
#include "legsync.h"
#include "linguas.h"
#include "ajustes.h"
#include <ctype.h>
#include <string.h>
#include <strings.h>
#include <stdio.h>

#define LA_TOK 40   // o grupo vem no FIM do nome: cortar cedo o perde
#define LA_TOKLEN 16

// Palavras minusculas de 2+ letras/digitos ("1080p", "web", "dl", "yify").
// `s` ate o fim ou ate '?'; para o URL, so depois da ultima '/'.
static int palavras(const char *s, char t[LA_TOK][LA_TOKLEN], int ehUrl) {
  int n = 0, k = 0;
  const char *p;
  char cur[LA_TOKLEN];
  if (!s) return 0;
  if (ehUrl) {
    for (p = s; *p && *p != '?' && *p != '#'; p++)
      if (*p == '/') s = p + 1;
  }
  for (p = s;; p++) {
    unsigned char c = (unsigned char)*p;
    if (ehUrl && (c == '?' || c == '#')) c = 0;
    if (c && isalnum(c)) { if (k < LA_TOKLEN - 1) cur[k++] = (char)tolower(c); }
    else {
      if (k >= 2 && n < LA_TOK) { cur[k] = 0; memcpy(t[n++], cur, (size_t)k + 1); }
      k = 0;
      if (!c) break;
    }
  }
  return n;
}

static int generica(const char *w) {
  static const char *const G[] = { "srt", "sub", "ass", "vtt", "mkv", "mp4", "avi", "www", "com", "en", "pt", "br", "por", "eng", "pob" };
  size_t i;
  for (i = 0; i < sizeof G / sizeof *G; i++) if (!strcmp(w, G[i])) return 1;
  return 0;
}

// Palavras da midia (sem as genericas) em que `arquivo` tambem aparece: um bit
// por palavra da midia. Mais de 64 nao cabem (LA_TOK ja corta antes).
static uint64_t casados(const char *arquivo, char m[LA_TOK][LA_TOKLEN], int nm) {
  char a[LA_TOK][LA_TOKLEN];
  int na = palavras(arquivo, a, 0), i, j;
  uint64_t r = 0;
  for (i = 0; i < na; i++) {
    if (generica(a[i])) continue;
    for (j = 0; j < nm; j++) if (!strcmp(a[i], m[j])) r |= 1ull << j;
  }
  return r;
}

static int popcnt(uint64_t x) { int n = 0; for (; x; x &= x - 1) n++; return n; }

// Marcas de release: o que separa um corte de outro (fonte, resolucao, codec).
static int marca(const char *w) {
  static const char *const M[] = { "web", "dl", "webdl", "webrip", "bluray", "brrip", "bdrip", "hdrip",
    "hdtv", "dvdrip", "remux", "x264", "x265", "h264", "h265", "hevc", "avc", "480p", "720p", "1080p",
    "2160p", "4k", "hdr", "amzn", "nf", "dsnp", "hmax", "atvp", "proper", "repack", "extended" };
  size_t i;
  for (i = 0; i < sizeof M / sizeof *M; i++) if (!strcmp(w, M[i])) return 1;
  return 0;
}

static int midia_palavras(const char *midia, char m[LA_TOK][LA_TOKLEN]) {
  return palavras(midia, m, strchr(midia ? midia : "", '/') != NULL);
}

// Uma familia conta uma vez, mesmo em "BluRay.REMUX". Ausencia de
// metadados e neutra. So penalizamos conflitos entre marcas explicitas.
typedef struct {
  unsigned fonte, servico, corte, revisao;
  int grupo;
} Release;

static Release release(char t[][LA_TOKLEN], int n, const char *nome) {
  Release r = { .grupo = -1 };
  int i;
  for (i = 0; i < n; i++) {
    const char *w = t[i], *prox = i + 1 < n ? t[i + 1] : "";
    if (!strcmp(w, "bluray") || !strcmp(w, "remux") || !strcmp(w, "bdrip") ||
        !strcmp(w, "brrip") || (!strcmp(w, "blu") && !strcmp(prox, "ray"))) r.fonte |= 1;
    else if (!strcmp(w, "web") || !strcmp(w, "webdl") || !strcmp(w, "webrip")) r.fonte |= 2;
    else if (!strcmp(w, "hdtv")) r.fonte |= 4;
    else if (!strcmp(w, "amzn")) r.servico |= 1;
    else if (!strcmp(w, "nf")) r.servico |= 2;
    else if (!strcmp(w, "atvp")) r.servico |= 4;
    else if (!strcmp(w, "dsnp")) r.servico |= 8;
    else if (!strcmp(w, "extended")) r.corte |= 1;
    else if (!strcmp(w, "imax")) r.corte |= 2;
    else if ((!strcmp(w, "director") || !strcmp(w, "directors")) && !strcmp(prox, "cut")) r.corte |= 4;
    else if (!strcmp(w, "theatrical")) r.corte |= 8;
    else if (!strcmp(w, "proper")) r.revisao |= 1;
    else if (!strcmp(w, "repack")) r.revisao |= 2;
  }
  // Sufixo -GRUPO no video. A legenda pode separar o mesmo grupo por ponto.
  if (nome) {
    const char *h = NULL, *p;
    for (p = nome; *p && *p != '?' && *p != '#'; p++) {
      if (*p == '/') h = NULL;
      if (*p == '-') h = p + 1;
    }
    i = n - 1;
    while (i >= 0 && generica(t[i])) i--;
    if (h && i >= 0 && !marca(t[i]) && strncasecmp(h, t[i], strlen(t[i])) == 0 &&
        !isalnum((unsigned char)h[strlen(t[i])])) r.grupo = i;
  }
  return r;
}

static int compararMarca(unsigned a, unsigned b, int peso) {
  if (!a || !b) return 0;
  return (a & b) ? peso : -peso;
}

static int notaRelease(Release m, const char *arquivo, uint64_t comuns) {
  char t[LA_TOK][LA_TOKLEN];
  int n = palavras(arquivo, t, 0);
  Release a = release(t, n, NULL);
  return compararMarca(m.fonte, a.fonte, 24) + compararMarca(m.servico, a.servico, 14)
       + compararMarca(m.corte, a.corte, 24) + compararMarca(m.revisao, a.revisao, 12)
       + (m.grupo >= 0 && (comuns >> m.grupo & 1) ? 16 : 0);
}

int legauto_afinidade_release(const char *arquivo, const char *midia) {
  char m[LA_TOK][LA_TOKLEN];
  int nm = midia_palavras(midia, m);
  return popcnt(casados(arquivo, m, nm));
}

// O arquivo que toca: o nome declarado pela fonte (behaviorHints.filename), que
// o app.c informa; o URL de debrid/torrent quase nunca carrega o nome do release.
static char fonteNome[512];
void legauto_fonte(const char *arquivo) { snprintf(fonteNome, sizeof fonteNome, "%s", arquivo ? arquivo : ""); }
const char *legauto_midia(const char *url) { return fonteNome[0] ? fonteNome : url; }

static const char separadores[] = " ._-()[]+/&{}:,;|\t\r\n";

// Como na variante regional, desconte o titulo repetido no release. Exija
// duas palavras em comum para preservar um rotulo isolado como "Signs".
static int parNoVideo(const char *p, const char *prox, const char *midia) {
  if (!p || !prox) return 0;
  size_t n = strlen(p), m = strlen(prox);
  while (*midia) {
    midia += strspn(midia, separadores);
    size_t k = strcspn(midia, separadores);
    const char *seguinte = midia + k + strspn(midia + k, separadores);
    if (k == n && !strncasecmp(p, midia, n) && strcspn(seguinte, separadores) == m &&
        !strncasecmp(prox, seguinte, m)) return 1;
    midia = seguinte;
  }
  return 0;
}

// Sem filename, procure contexto de titulo, sem contar o idioma, a extensao
// ou o complemento de uma etiqueta ("Forced Narrative", "Signs Only").
static int palavraDeTitulo(const char *p) {
  if (!p || generica(p) || marca(p) || ling_nome_sdh(p) || ling_tem_nome(p) ||
      ling_do_nome(p) || ling_regioes_rotulo(p) || ling_letreiro(p, 0))
    return 0;
  // "#2" numera a faixa. Numeros sem # podem ser do titulo ("Signs.2002").
  if (*p == '#' && p[1] && strspn(p + 1, "0123456789") == strlen(p + 1)) return 0;
  static const char *const etiquetas[] = {
    "subs", "subtitle", "subtitles", "narrative", "only", "and", "cc", "hi",
    "foreign", "netflix", "pgs", "karaoke", "subsplease",
    "latin", "latino", "latina", "latam", "america"
  };
  for (size_t i = 0; i < sizeof etiquetas / sizeof *etiquetas; i++)
    if (!strcmp(p, etiquetas[i])) return 0;
  // Um token so de pontuacao/simbolos nao e palavra de titulo.
  if (!strpbrk(p, "abcdefghijklmnopqrstuvwxyz0123456789")) return 0;
  return 1;
}

static int marcadorNoTitulo(const char *ant, const char *p, const char *prox, const char *video) {
  if (parNoVideo(ant, p, video) || parNoVideo(p, prox, video)) return 1;
  // "Swan Song" e "The Last Sign" podem terminar no proprio marcador.
  if (!strcmp(p, "sign") || !strcmp(p, "song"))
    return palavraDeTitulo(ant) || palavraDeTitulo(prox);
  // Preserve os sufixos de faixa como "Film.Forced.srt" e "Film.Signs".
  if (!strcmp(p, "forced") || !strcmp(p, "signs") || !strcmp(p, "songs"))
    return palavraDeTitulo(prox);
  return 0;
}

static int letreiroRelease(const char *nome, const char *midia) {
  char copia[sizeof ((Legenda *)0)->arquivo + sizeof ((Legenda *)0)->rotulo];
  char video[sizeof fonteNome];
  if (!ling_letreiro(nome, 0)) return 0;
  if (!midia) midia = "";
  const char *fim = midia + strcspn(midia, "?#");
  for (const char *q = midia; q < fim; q++)
    if (*q == '/') midia = q + 1;
  snprintf(video, sizeof video, "%.*s", (int)(fim - midia), midia);
  snprintf(copia, sizeof copia, "%s", nome);
  for (char *c = copia; *c; c++) *c = (char)tolower((unsigned char)*c);
  char *ctx = NULL, *ant = NULL;
  char *p = strtok_r(copia, separadores, &ctx);
  while (p) {
    char *prox = strtok_r(NULL, separadores, &ctx);
    if (ling_letreiro(p, 0) && !marcadorNoTitulo(ant, p, prox, video)) return 1;
    ant = p;
    p = prox;
  }
  return 0;
}

int legauto_escolher(const Legenda *v, int n, const char *pref, const char *midia,
                     const uint64_t *excl, int nExcl, uint64_t lembrada) {
  char m[LA_TOK][LA_TOKLEN];
  int nm = midia_palavras(midia, m), df[LA_TOK] = {0}, elegiveis = 0, i, j, k, melhor = -1;
  Release video = release(m, nm, midia);
  long ms = -1;
  unsigned char ok[LEG_MAX];
  if (n > LEG_MAX) n = LEG_MAX;
  // 1. quem entra, e em quantas candidatas cada palavra da midia aparece.
  for (i = 0; i < n; i++) {
    uint64_t h, c;
    int af, jaFoi = 0;
    ok[i] = 0;
    if (!v[i].url[0]) continue;
    af = ling_afinidade(v[i].idioma, pref);
    if (af <= 0 || !v[i].idioma[0]) continue;
    h = legsync_hash_url(v[i].url);
    for (k = 0; k < nExcl; k++) if (excl[k] == h) jaFoi = 1;
    if (jaFoi) continue;
    // #743: nome do arquivo E rotulo contam — "movie.srt" com rotulo "SDH"
    // e tao SDH quanto "movie.SDH.srt".
    if (ajustes_legenda_evitar_sdh() &&
        (ling_nome_sdh(v[i].arquivo) || ling_nome_sdh(v[i].rotulo)))
      continue;
    if (letreiroRelease(v[i].arquivo, midia) || letreiroRelease(v[i].rotulo, midia)) continue;
    ok[i] = 1; elegiveis++;
    c = casados(v[i].arquivo, m, nm);
    for (j = 0; j < nm; j++) if (c >> j & 1) df[j]++;
  }
  // 2. Limitar palavras comuns para resolucao e codec so desempatarem.
  for (i = 0; i < n; i++) {
    long s;
    uint64_t c;
    int pesoRel = 0;
    if (!ok[i]) continue;
    // #1096: o nome da generica pode parecer mais proximo do release.
    // So e reserva se o mesmo addon tiver uma opcao elegivel com extras.
    if (!v[i].comExtras) {
      for (j = 0; j < n; j++)
        if (ok[j] && v[j].comExtras && v[j].addonIndice == v[i].addonIndice &&
            !strcmp(v[i].idioma, v[j].idioma)) break;
      if (j < n) continue;
    }
    c = casados(v[i].arquivo, m, nm);
    for (j = 0; j < nm; j++)
      if (c >> j & 1) pesoRel += df[j] < elegiveis ? 2 : 1;
    // Ate 80 pontos de palavras. Cada marca forte vale pelo menos 120.
    pesoRel += 10 * notaRelease(video, v[i].arquivo, c);
    // #777: com preferencia regional e etiqueta generica ("spa", "por"), o
    // NOME desempata — rotulo do addon primeiro; vazio, o nome do arquivo.
    // Descontado o que tambem esta no nome do video: titulo do filme e marca
    // de audio do release nao sao a variante da legenda.
    { const char *rot = ling_rotulo_prova_regiao(v[i].rotulo, pref, midia) ? v[i].rotulo : v[i].arquivo;
      s = (long)ling_nota_regional_midia(v[i].idioma, rot, pref, midia) * 10000 + (long)pesoRel * 2 + (v[i].arquivo[0] ? 1 : 0); }
    if (lembrada && legsync_hash_url(v[i].url) == lembrada) s += 1000000;
    if (melhor < 0 || s > ms) { ms = s; melhor = i; }
  }
  return melhor;
}

static struct { char chave[96]; uint64_t hash; unsigned ordem; } mem[4];
static unsigned ordemMem;

static void chave(const char *t, const char *l, char *d, size_t n) {
  char f[8];
  ling_normalizar(l, f, sizeof f);
  // So a familia ("pob", "pt-BR" e "pt" sao a mesma chave): a pessoa pede "pt",
  // a legenda aplicada diz "pob".
  snprintf(d, n, "%s|%.2s", t ? t : "", ling_selo(f));
}

void legauto_lembrar(const char *titulo, const char *idioma, uint64_t hash) {
  char k[96];
  int i, v = 0;
  if (!titulo || !*titulo || !hash) return;
  chave(titulo, idioma, k, sizeof k);
  for (i = 0; i < 4; i++) if (!strcmp(mem[i].chave, k)) { v = i; goto grava; }
  for (i = 1; i < 4; i++) if (mem[i].ordem < mem[v].ordem) v = i;
grava:
  snprintf(mem[v].chave, sizeof mem[v].chave, "%s", k);
  mem[v].hash = hash; mem[v].ordem = ++ordemMem;
}

uint64_t legauto_lembrada(const char *titulo, const char *idioma) {
  char k[96];
  int i;
  if (!titulo || !*titulo) return 0;
  chave(titulo, idioma, k, sizeof k);
  for (i = 0; i < 4; i++) if (mem[i].chave[0] && !strcmp(mem[i].chave, k)) return mem[i].hash;
  return 0;
}
