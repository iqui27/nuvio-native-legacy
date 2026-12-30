#include "linguas.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

// Tabela com ACENTO — e nome de idioma na tela, nao identificador. Traz os
// codigos de tres letras (ISO 639-2) alem dos de duas, porque MKV de release
// etiqueta quase sempre com os de tres. Estava dentro de video.c, privada;
// addons.c mantinha uma versao propria com tres idiomas. Uma so agora.
static const struct { const char *cod, *nome; } NOMES[] = {
  { "pt", "Português" },  { "pob", "Português (BR)" }, { "por", "Português" },
  { "pt-br", "Português (BR)" }, { "ptb", "Português (BR)" }, { "br", "Português (BR)" },
  { "en", "Inglês" },     { "eng", "Inglês" },
  { "es", "Espanhol" },   { "spa", "Espanhol" }, { "esp", "Espanhol" },
  { "es-419", "Espanhol (Latinoam\xc3\xa9rica)" }, { "es-es", "Espanhol (Espanha)" },
  { "pt-pt", "Português (Portugal)" },
  { "fr", "Francês" },    { "fre", "Francês" },  { "fra", "Francês" },
  { "de", "Alemão" },     { "ger", "Alemão" },   { "deu", "Alemão" },
  { "it", "Italiano" },   { "ita", "Italiano" },
  { "ja", "Japonês" },    { "jpn", "Japonês" },
  { "ko", "Coreano" },    { "kor", "Coreano" },
  { "zh", "Chinês" },     { "chi", "Chinês" },   { "zho", "Chinês" },
  { "ru", "Russo" },      { "rus", "Russo" },
  { "ar", "Árabe" },      { "ara", "Árabe" },
  { "hi", "Hindi" },      { "hin", "Hindi" },
  { "nl", "Holandês" },   { "dut", "Holandês" }, { "nld", "Holandês" },
  { "sv", "Sueco" },      { "swe", "Sueco" },
  { "no", "Norueguês" },  { "nor", "Norueguês" },
  { "da", "Dinamarquês" },{ "dan", "Dinamarquês" },
  { "fi", "Finlandês" },  { "fin", "Finlandês" },
  { "pl", "Polonês" },    { "pol", "Polonês" },
  { "tr", "Turco" },      { "tur", "Turco" },
  { "he", "Hebraico" },   { "heb", "Hebraico" },
  { "th", "Tailandês" },  { "tha", "Tailandês" },
  { "cs", "Tcheco" },     { "cze", "Tcheco" },
  { "el", "Grego" },      { "gre", "Grego" },
  { "hu", "Húngaro" },    { "hun", "Húngaro" },
  { "ro", "Romeno" },     { "rum", "Romeno" }, { "ron", "Romeno" },
  { "uk", "Ucraniano" },  { "ukr", "Ucraniano" },
  { "vi", "Vietnamita" }, { "vie", "Vietnamita" },
  { "id", "Indonésio" },  { "ind", "Indonésio" },
  // #269/#201: os que o Community Subtitles e o MKV de release etiquetam e a
  // tabela nao nomeava ("HRV", "BUL"...). So as familias de 2 letras: os
  // codigos de 3 letras e as variantes chegam aqui por familia() (ling_nome).
  { "hr", "Croata" },     { "bg", "Búlgaro" },   { "sk", "Eslovaco" },
  { "sr", "Sérvio" },     { "bs", "Bósnio" },    { "sl", "Esloveno" },  { "et", "Estoniano" },
  { "lv", "Letão" },      { "lt", "Lituano" },   { "ca", "Catalão" },
  { "eu", "Basco" },      { "gl", "Galego" },    { "is", "Islandês" },
  { "fa", "Persa" },      { "ms", "Malaio" },    { "tl", "Filipino" },
};
#define NOMES_N ((int)(sizeof NOMES / sizeof *NOMES))

static const char *familia(const char *c, char *buf);

int ling_tem_nome(const char *c) {
  char fb[8];
  const char *f;
  if (!c || !*c) return 0;
  f = familia(c, fb);
  for (int i = 0; i < NOMES_N; i++)
    if (!strcasecmp(c, NOMES[i].cod) || !strcasecmp(f, NOMES[i].cod)) return 1;
  return 0;
}
const char *ling_nome(const char *c) {
  int i;
  if (!c || !*c) return "";
  for (i = 0; i < NOMES_N; i++)
    if (!strcasecmp(c, NOMES[i].cod)) return NOMES[i].nome;
  // Sem nome na tabela, devolve o CODIGO EM MAIUSCULAS — e o que o app web faz
  // quando nao sabe nomear ("ENG", "POR"). Mostrar o codigo diz alguma coisa;
  // cair em "Legenda 3" nao diz nada.
  //
  // RODIZIO DE BUFFERS, e nao um `static char` unico: com um so, duas chamadas
  // na MESMA expressao devolvem o mesmo ponteiro. O teste pegou isso valendo
  // "glg" == "cat", porque a comparacao acontecia depois das duas escritas.
  // Tambem afeta qualquer printf com dois idiomas.
  // __atomic_fetch_add: a busca de legendas chama isto de um fio por addon, e
  // um `giro++` simples deixava dois fios com a mesma posicao.
  // Variante ou sinonimo de um idioma da tabela ("ces", "pt-PT", "es-419",
  // o "jp"/"cz"/"du" do player da Samsung): o nome da FAMILIA. Antes saia o
  // codigo em maiusculas ("JP", "CZ") na folha de faixas do .tpk (#269).
  { char fb[8];
    const char *f = familia(c, fb);
    for (i = 0; i < NOMES_N; i++)
      if (!strcasecmp(f, NOMES[i].cod)) return NOMES[i].nome; }
  { static char cx[4][16]; static int giro;
    char *d = cx[__atomic_fetch_add(&giro, 1, __ATOMIC_RELAXED) & 3];
    size_t k;
    for (k = 0; c[k] && k + 1 < 16; k++)
      d[k] = (c[k] >= 'a' && c[k] <= 'z') ? (char)(c[k] - 32) : c[k];
    d[k] = 0;
    return d; }
}

// Codigo canonico de FAMILIA, para que uma preferencia por "pt" aceite a faixa
// etiquetada "pob", "por" ou "pt-BR". Pedir portugues e receber "nao ha
// legenda" porque o arquivo diz "pob" seria absurdo para quem assiste — a
// distincao regional importa na hora de ORDENAR, nao na de aceitar.
// `buf` (8 bytes) e do CHAMADOR: o resultado para codigo fora da tabela mora la.
// Antes era um anel estatico compartilhado, e a busca de legendas chama isto de
// um fio por addon — dois fios pegavam a mesma posicao e um lia o texto do outro.
static const char *familia(const char *c, char *buf) {
  static const struct { const char *cod, *fam; } F[] = {
    { "pob","pt" },{ "por","pt" },{ "ptb","pt" },{ "pt-br","pt" },{ "pt_br","pt" },{ "br","pt" },
    { "eng","en" },{ "en-us","en" },{ "en_us","en" },{ "en-gb","en" },{ "en_gb","en" },
    { "spa","es" },{ "esp","es" },{ "fre","fr" },{ "fra","fr" },{ "ger","de" },{ "deu","de" },
    { "ita","it" },{ "jpn","ja" },{ "kor","ko" },{ "chi","zh" },{ "zho","zh" },
    { "rus","ru" },{ "ara","ar" },{ "hin","hi" },{ "dut","nl" },{ "nld","nl" },
    { "swe","sv" },{ "nor","no" },{ "dan","da" },{ "fin","fi" },{ "pol","pl" },
    { "tur","tr" },{ "heb","he" },{ "tha","th" },{ "cze","cs" },{ "gre","el" },
    { "hun","hu" },{ "rum","ro" },{ "ron","ro" },{ "ukr","uk" },{ "vie","vi" },{ "ind","id" },
    // ISO 639-2/T, que o Community Subtitles usa (app/languages.py dele:
    // "ces", "ell", "nld", "zho", "msa"...). "ces" caia na comparacao crua e
    // a legenda tcheca de quem pediu "cs" era descartada calada.
    { "ces","cs" },{ "ell","el" },{ "slk","sk" },{ "slo","sk" },{ "bul","bg" },
    { "msa","ms" },{ "may","ms" },{ "srp","sr" },{ "scc","sr" },{ "hrv","hr" },
    { "scr","hr" },{ "slv","sl" },{ "est","et" },{ "lav","lv" },{ "lit","lt" },
    { "cat","ca" },{ "eus","eu" },{ "baq","eu" },{ "glg","gl" },{ "isl","is" },
    { "ice","is" },{ "fas","fa" },{ "per","fa" },{ "fil","tl" },{ "tgl","tl" },
    { "nob","no" },{ "nno","no" },{ "nb","no" },{ "nn","no" },{ "iw","he" },
    // Chines e espanhol regionais sem tracinho, e os codigos antigos do
    // OpenSubtitles ("pb" portugues do Brasil, "ea" espanhol latino, "ze"
    // chines bilingue).
    { "chs","zh" },{ "cht","zh" },{ "zht","zh" },{ "zhe","zh" },{ "ze","zh" },
    { "pb","pt" },{ "ptbr","pt" },{ "spn","es" },{ "ea","es" },
    // O player do .tpk da Samsung (Tizen.Multimedia GetLanguageCode) devolve
    // estes no lugar do ISO 639-1. MEDIDO no log (p2p-20, MKV com 41
    // legendas): ja->"jp", cs->"cz", nl->"du", el->"gr", id->"in", ms->"ma".
    // Nenhum deles e codigo ISO de outro idioma.
    { "jp","ja" },{ "cz","cs" },{ "du","nl" },{ "gr","el" },{ "in","id" },{ "ma","ms" },
    // #429: servo-croata. "hbs"/"sh" e o codigo conjunto que muitos MKV usam
    // para croata, servio e bosnio; ling_casa trata "sh" como os tres.
    { "bos","bs" },{ "hbs","sh" },
    // #429: variantes regionais do conjunto servo-croata que MKV etiqueta com
    // tracinho ("hbs-hrv", "hbs-srp"). Sem isto familia() devolvia "hbs" cru
    // e ling_casa nao casava com preferencia "hr".
    { "hbs-hrv","hr" },{ "hbs_hrv","hr" },{ "hbs-srp","sr" },{ "hbs_srp","sr" },
    { "hbs-bos","bs" },{ "hbs_bos","bs" },
  };
  size_t i;
  for (i = 0; i < sizeof F / sizeof *F; i++)
    if (!strcasecmp(c, F[i].cod)) return F[i].fam;
  // "pt-BR" generico: o que vem antes do tracinho ja e a familia.
  { char *d = buf;
    size_t k;
    for (k = 0; c[k] && c[k] != '-' && c[k] != '_' && k + 1 < 8; k++)
      d[k] = (char)(c[k] >= 'A' && c[k] <= 'Z' ? c[k] + 32 : c[k]);
    d[k] = 0;
    for (i = 0; i < sizeof F / sizeof *F; i++)
      if (!strcasecmp(d, F[i].cod)) return F[i].fam;
    return d; }
}

// FORCA do casamento (#429 + revisao #205): 1 = familia igual (ou etiqueta
// identica), 0 = casa so pela regra do conjunto "hbs"/"sh", -1 = nao casa.
// Quem escolhe faixa ranqueia: o match EXATO de familia (hr/sr/bs pedido e
// ofertado) vence a faixa etiquetada pelo codigo conjunto.
static int ling_casa_forca(const char *codigo, const char *pref) {
  if (!pref || !*pref) return 1;
  if (!codigo || !*codigo) return -1;
  if (!strcasecmp(codigo, pref)) return 1;
  { char a[8], b[8];
    const char *fa = familia(codigo, a), *fb = familia(pref, b);
    if (!strcasecmp(fa, fb)) return 1;
    if (!strcmp(fa, "sh") || !strcmp(fb, "sh")) {
      const char *o = !strcmp(fa, "sh") ? fb : fa;
      return !strcmp(o, "hr") || !strcmp(o, "sr") || !strcmp(o, "bs") ? 0 : -1;
    }
    return -1; }
}

// Duas etiquetas sao o MESMO idioma quando a familia coincide. Codigo que a
// tabela nao conhece cai na comparacao crua, sem inventar parentesco.
int ling_casa(const char *codigo, const char *pref) {
  return ling_casa_forca(codigo, pref) >= 0;
}

// NORMALIZA a etiqueta de idioma que o addon manda. Um addon (AIOStreams)
// manda "PORTUGUESE"/"Portuguese (Brazil)" em vez de codigo; Legenda.idioma
// tem 8 bytes e o nome saia cortado ("PORTUGU", selo "PO") e, pior, nao casava
// com a preferencia "pt". Codigo conhecido fica como veio (minusculo); nome
// vira codigo pelo radical; o resto e cortado em 7 so como ultimo recurso.
void ling_normalizar(const char *raw, char *out, unsigned tam) {
  char t[64];
  unsigned i, n = 0;
  const char *c;
  if (!out || !tam) return;
  out[0] = 0;
  if (!raw) return;
  while (*raw == ' ') raw++;
  for (i = 0; raw[i] && n + 1 < sizeof t; i++) t[n++] = (char)(raw[i] >= 'A' && raw[i] <= 'Z' ? raw[i] + 32 : raw[i]);
  while (n && t[n - 1] == ' ') n--;
  t[n] = 0;
  for (i = 0; i < NOMES_N; i++)
    if (!strcmp(t, NOMES[i].cod)) { snprintf(out, tam, "%s", t); return; }
  if (n <= 5 && n >= 2 && (n < 4 || t[2] == '-' || t[2] == '_')) {   // "pt-br", "en_us", "zh-hant"
    for (i = 0; i < n; i++) if (t[i] == ' ') break;
    if (i == n) { if (n > 2 && t[2] == '_') t[2] = '-'; snprintf(out, tam, "%s", t); return; }
  }
  c = ling_do_nome(t);
  if (c) { snprintf(out, tam, "%s", c); return; }
  snprintf(out, tam, "%.7s", t);
}

// Selo de 2 a 5 letras para o rosto da linha: "PT-BR" para o portugues do
// Brasil, "PT", "EN"... pela familia. Etiqueta que a tabela nao conhece: as 2
// primeiras letras em caixa alta.
const char *ling_selo(const char *cod) {
  static char b[4][8];
  static int giro;
  char *d = b[__atomic_fetch_add(&giro, 1, __ATOMIC_RELAXED) & 3];
  char fam[8];
  const char *f;
  size_t k;
  if (!cod || !*cod) { d[0] = '?'; d[1] = 0; return d; }
  if (!strcasecmp(cod, "pob") || !strcasecmp(cod, "pt-br") || !strcasecmp(cod, "pt_br") ||
      !strcasecmp(cod, "ptb") || !strcasecmp(cod, "br") || !strcasecmp(cod, "pb") ||
      !strcasecmp(cod, "ptbr")) return "PT-BR";
  if (!strcasecmp(cod, "pt-pt") || !strcasecmp(cod, "pt_pt") || !strcasecmp(cod, "ptp"))
    return "PT-PT";
  if (!strcasecmp(cod, "es-419") || !strcasecmp(cod, "es_419") || !strcasecmp(cod, "es-mx") ||
      !strcasecmp(cod, "es_mx"))
    return "LA";
  if (!strcasecmp(cod, "es-es") || !strcasecmp(cod, "es_es") || !strcasecmp(cod, "es-cast"))
    return "ES";
  f = familia(cod, fam);
  for (k = 0; f[k] && k < 2; k++) d[k] = (char)(f[k] >= 'a' && f[k] <= 'z' ? f[k] - 32 : f[k]);
  d[k] = 0;
  return d;
}

// O quanto `cod` serve a preferencia `pref`: 0 nao casa, 2 mesma familia, 3 o
// melhor (portugues: o do Brasil ganha do de Portugal; o resto: codigo igual).
int ling_afinidade(const char *cod, const char *pref) {
  if (!pref || !*pref) return 1;
  if (!cod || !*cod || !ling_casa(cod, pref)) return 0;
  { char fpb[8], fcb[8];
    const char *fp = familia(pref, fpb), *fc = familia(cod, fcb);
    if (!strcmp(fp, "pt")) {
      if (!strcasecmp(pref, "pt-br") || !strcasecmp(pref, "pt_br")) {
        const char *s = ling_selo(cod);
        if (!strcmp(s, "PT-BR")) return 3;
        if (!strcmp(s, "PT-PT")) return 1;
        return 2;
      }
      if (!strcasecmp(pref, "pt-pt") || !strcasecmp(pref, "pt_pt")) {
        const char *s = ling_selo(cod);
        if (!strcmp(s, "PT-PT")) return 3;
        if (!strcmp(s, "PT-BR")) return 1;
        return 2;
      }
      /* Legenda com pref genérica pt: PT-BR (pob) ganha de pt genérico (#777). */
      if (!strcmp(fc, "pt"))
        return !strcmp(ling_selo(cod), "PT-BR") ? 3 : 2;
    }
    if (!strcmp(fp, "es") && !strcmp(fc, "es")) {
      if (!strcasecmp(pref, "es-419") || !strcasecmp(pref, "es_419")) {
        if (!strcasecmp(cod, "es-419") || !strcasecmp(cod, "es_419") || !strcasecmp(cod, "es-mx") ||
            !strcasecmp(cod, "es_mx") || !strcasecmp(cod, "es_MX"))
          return 3;
        if (!strcasecmp(cod, "es-es") || !strcasecmp(cod, "es_es")) return 1;
        return 2;
      }
      if (!strcasecmp(pref, "es-es") || !strcasecmp(pref, "es_es")) {
        if (!strcasecmp(cod, "es-es") || !strcasecmp(cod, "es_es")) return 3;
        if (!strcasecmp(cod, "es-419") || !strcasecmp(cod, "es_419") || !strcasecmp(cod, "es-mx"))
          return 1;
        return 2;
      }
    }
  }
  return !strcasecmp(cod, pref) ? 3 : 2;
}

/* Regiao lida do NOME da faixa (#777): quando a etiqueta e so a familia
 * ("spa", "por"), o rotulo costuma ser a unica pista — "Latino",
 * "Latinoamerica", "LatAm" x "Castellano", "Castilian", "Espana"; "Brasil"
 * x "Portugal". Devolve a letra da regiao ou 0 sem evidencia. Conservador de
 * proposito: palavra inteira ou prefixo de palavra, nunca substring solta. */
/* Palavra de regiao no rotulo com inicio em fronteira de palavra; o resto do
 * proprio radical pode continuar ("latino" cobre "Latinoamerica"). ASCII
 * compara sem caixa; bytes UTF-8 (>=0x80) comparam exatos — assim "españa"
 * com o ene til casa a grafia real. Sem fronteira a esquerda nada casa:
 * "esplanada" nao e "Espana". */
static int rotuloTem(const char *rot, const char *palavra) {
  size_t n = strlen(palavra), i, j;
  if (!rot || !*rot) return 0;
  for (i = 0; rot[i]; i++) {
    int antes = (i == 0) || !((rot[i-1] >= 'a' && rot[i-1] <= 'z') || (rot[i-1] >= 'A' && rot[i-1] <= 'Z'));
    if (!antes) continue;
    for (j = 0; j < n && rot[i+j]; j++) {
      unsigned char x = (unsigned char)rot[i+j], y = (unsigned char)palavra[j];
      if (x < 0x80 && x >= 'A' && x <= 'Z') x += 32;
      if (y < 0x80 && y >= 'A' && y <= 'Z') y += 32;
      if (x != y) break;
    }
    if (j == n) return 1;
  }
  return 0;
}

/* Mascara de regioes lidas do nome da faixa (#777). Conflito DENTRO da
 * familia apaga os dois bits — "Latino / Castellano" ou "Brasil / Portugal"
 * nao dizem nada. Pistas de familias diferentes convivem: "Latino /
 * Portugal" guarda as duas, e quem pergunta olha so a familia que lhe
 * interessa. */
/* Palavra de regiao que TAMBEM aparece no nome do video que toca nao diz
 * nada sobre a legenda: e o titulo do filme ("Brazil", o filme de 1985) ou a
 * marca do release do VIDEO ("Movie.LATINO.1080p" — o latino ali e o audio
 * daquele arquivo, nao a variante da legenda). O que sobra no rotulo da
 * legenda alem do nome do video e a pista de verdade. `midia` NULL/vazio:
 * nada e descontado (faixa embutida de MKV nao carrega nome de release). */
static int temForaDaMidia(const char *rot, const char *midia, const char *palavra) {
  return rotuloTem(rot, palavra) && !(midia && rotuloTem(midia, palavra));
}

/* Bits crus, sem a neutralizacao do conflito: distinguem "sem pista nenhuma"
 * de "pista contraditoria" — o conflito e metadado (fica neutro), a ausencia
 * e o vazio que deixa olhar o nome do arquivo (#777, independencia dos
 * rotulos de addon). */
static int regioesCrusDe(const char *rotulo, const char *midia) {
  int m = 0;
  if (!rotulo || !*rotulo) return 0;
  if (temForaDaMidia(rotulo, midia, "latino") || temForaDaMidia(rotulo, midia, "latam") ||
      temForaDaMidia(rotulo, midia, "latin america")) m |= LING_REG_LATAM;
  if (temForaDaMidia(rotulo, midia, "castellano") || temForaDaMidia(rotulo, midia, "castilian") ||
      temForaDaMidia(rotulo, midia, "espana") || temForaDaMidia(rotulo, midia, "españa") ||
      temForaDaMidia(rotulo, midia, "espaÑa")) m |= LING_REG_CAST;
  if (temForaDaMidia(rotulo, midia, "brasil") || temForaDaMidia(rotulo, midia, "brazil")) m |= LING_REG_BR;
  if (temForaDaMidia(rotulo, midia, "portugal")) m |= LING_REG_PT;
  return m;
}

static int regioesDe(const char *rotulo, const char *midia) {
  int m = regioesCrusDe(rotulo, midia);
  if ((m & LING_REG_LATAM) && (m & LING_REG_CAST)) m &= ~(LING_REG_LATAM | LING_REG_CAST);
  if ((m & LING_REG_BR) && (m & LING_REG_PT)) m &= ~(LING_REG_BR | LING_REG_PT);
  return m;
}

/* A mascara da familia da preferencia regional: latino x castelhano ou
 * brasil x portugal. \'\'\'l\'\'\' e \'\'\'c\'\'\' na espanhola, \'\'\'b\'\'\' e \'\'\'p\'\'\' na portuguesa. */
static int famMaskDeRegiao(int regiaoPref) {
  return (regiaoPref == 'l' || regiaoPref == 'c') ? (LING_REG_LATAM | LING_REG_CAST)
                                                  : (LING_REG_BR | LING_REG_PT);
}

int ling_regioes_rotulo(const char *rotulo) {
  return regioesDe(rotulo, NULL);
}

int ling_regioes_rotulo_exceto(const char *rotulo, const char *midia) {
  return regioesDe(rotulo, midia);
}

int ling_rotulo_prova_regiao(const char *rotulo, const char *pref, const char *midia) {
  if (!ling_prefere_regional(pref)) return 0;
  return (regioesCrusDe(rotulo, midia) & famMaskDeRegiao(ling_regiao_pref(pref))) != 0;
}

int ling_regiao_rotulo(const char *rotulo) {
  int m = ling_regioes_rotulo(rotulo);
  if (m == LING_REG_LATAM) return 'l';
  if (m == LING_REG_CAST) return 'c';
  if (m == LING_REG_BR) return 'b';
  if (m == LING_REG_PT) return 'p';
  return 0;
}

/* A regiao que a preferencia regional pede, na mesma letra de
 * ling_regiao_rotulo; 0 quando a preferencia nao e regional. */
int ling_regiao_pref(const char *pref) {
  if (!pref) return 0;
  if (!strcasecmp(pref, "es-419") || !strcasecmp(pref, "es_419")) return 'l';
  if (!strcasecmp(pref, "es-es") || !strcasecmp(pref, "es_es")) return 'c';
  if (!strcasecmp(pref, "pt-br") || !strcasecmp(pref, "pt_br")) return 'b';
  if (!strcasecmp(pref, "pt-pt") || !strcasecmp(pref, "pt_pt")) return 'p';
  return 0;
}

int ling_prefere_regional(const char *pref) {
  if (!pref || !*pref) return 0;
  return !strcasecmp(pref, "es-419") || !strcasecmp(pref, "es_419") ||
         !strcasecmp(pref, "es-es") || !strcasecmp(pref, "es_es") ||
         !strcasecmp(pref, "pt-br") || !strcasecmp(pref, "pt_br") ||
         !strcasecmp(pref, "pt-pt") || !strcasecmp(pref, "pt_pt");
}

/* Nota de afinidade com o refinamento do NOME da faixa (#777), a mesma regra
 * do audio (PR 1130) valendo para a legenda: etiqueta generica nao separa a
 * regiao — "Latino" x "Castellano", "Brasil" x "Portugal" no rotulo desempatam.
 * Escala x4: a regiao certa no nome fica acima da familia sem pista e abaixo
 * da etiqueta exata; nome contraditorio fica abaixo de quem nao diz nada; a
 * etiqueta da regiao errada continua no fundo — a etiqueta e autoridade, o
 * nome so refina a generica. Preferencia sem variante regional: a afinidade
 * crua, como sempre foi. */
static int notaComRegioes(int a, int r, int regiaoPref) {
  int famMask, prefBit;
  if (a != 2 || !regiaoPref) return a * 4;
  /* So a familia pedida responde: pista de outra familia nem ajuda nem
   * contradiz, e conflito dentro da familia ja saiu neutro de regioesDe. */
  famMask = famMaskDeRegiao(regiaoPref);
  prefBit = (regiaoPref == 'l') ? LING_REG_LATAM : (regiaoPref == 'c') ? LING_REG_CAST
            : (regiaoPref == 'b') ? LING_REG_BR : LING_REG_PT;
  r &= famMask;
  return a * 4 + ((r & prefBit) ? 2 : r ? 0 : 1);
}

int ling_nota_regional(const char *cod, const char *rotulo, const char *pref) {
  int a = ling_afinidade(cod, pref);
  if (!ling_prefere_regional(pref)) return a;
  return notaComRegioes(a, ling_regioes_rotulo(rotulo), ling_regiao_pref(pref));
}

int ling_nota_regional_midia(const char *cod, const char *rotulo, const char *pref, const char *midia) {
  int a = ling_afinidade(cod, pref);
  if (!ling_prefere_regional(pref)) return a;
  return notaComRegioes(a, ling_regioes_rotulo_exceto(rotulo, midia), ling_regiao_pref(pref));
}

// ------------------------------------------------------------ preferencias

static char contaLeg[16], contaLeg2[16], contaAud[16], contaAud2[16];
static char localLeg[16], localAud[16], localLeg2[16], localAud2[16];
static int contaAudLivre, contaAudOriginal;

// As sentinelas do web viram vazio (= sem filtro) ou "none" (= nenhuma).
// "DEVICE"/"DEFAULT"/"ORIGINAL" dizem "deixe o arquivo decidir", que deste lado
// e exatamente nao filtrar.
static void guardar(char *dest, size_t n, const char *v) {
  if (!v || !*v) { dest[0] = 0; return; }
  if (!strcasecmp(v, "off") || !strcasecmp(v, "device") ||
      !strcasecmp(v, "default") || !strcasecmp(v, "original") ||
      !strcasecmp(v, "system") || !strcmp(v, "*") ||
      // #378: "forced" e o "Usar legendas forcadas" do app oficial, nao um
      // idioma; como codigo nao casa com faixa nenhuma e "Da conta" ficava sem
      // legenda. Vale como conta sem idioma (a escolha a mao decide).
      !strcasecmp(v, "forced") || !strcasecmp(v, "force")) { dest[0] = 0; return; }
  snprintf(dest, n, "%s", v);
}

void ling_conta_legenda(const char *v)  { guardar(contaLeg,  sizeof contaLeg,  v); }
void ling_conta_legenda2(const char *v) { guardar(contaLeg2, sizeof contaLeg2, v); }
void ling_conta_audio(const char *v) {
  // Preserve the account's explicit unfiltered/original choice for the
  // optional source chip, without changing playback's existing preferences.
  contaAudOriginal = v && (!strcmp(v, "~") || !strcasecmp(v, "original"));
  contaAudLivre = v && (!strcmp(v, "*") || !strcasecmp(v, "original") || !strcasecmp(v, "off"));
  guardar(contaAud, sizeof contaAud, v);
}
void ling_conta_audio2(const char *v)   { guardar(contaAud2, sizeof contaAud2, v); }
const char *ling_conta_legenda_valor(void)  { return contaLeg; }
const char *ling_conta_legenda2_valor(void) { return contaLeg2; }
const char *ling_conta_audio_valor(void)    { return contaAud; }
const char *ling_conta_audio2_valor(void)   { return contaAud2; }
// A escolha LOCAL preserva o "*": "Todas" e uma decisao ("nao filtre"), nao a
// ausencia de decisao. Tratar as duas como vazio fazia escolher "Todas" cair de
// volta na preferencia da conta — ou seja, o ajuste nao obedecia.
static void guardarLocal(char *dest, size_t n, const char *v) {
  if (v && !strcmp(v, "*")) { snprintf(dest, n, "*"); return; }
  // "~" pelo mesmo motivo do "*": e uma DECISAO ("o original deste titulo"), e
  // deixar a conta sobrescrever faria o ajuste nao obedecer.
  if (v && !strcmp(v, "~")) { snprintf(dest, n, "~"); return; }
  guardar(dest, n, v);
}
void ling_local_legenda(const char *v)  { guardarLocal(localLeg, sizeof localLeg, v); }
void ling_local_audio(const char *v)    { guardarLocal(localAud, sizeof localAud, v); }
void ling_local_legenda2(const char *v) { guardarLocal(localLeg2, sizeof localLeg2, v); }
void ling_local_audio2(const char *v)   { guardarLocal(localAud2, sizeof localAud2, v); }

// A escolha desta TV ganha da conta. Quem mexeu no aparelho quis mexer AQUI, e
// ver a proxima sincronizacao desfazer isso e o tipo de comportamento que faz a
// pessoa parar de confiar no ajuste.
// O IDIOMA ORIGINAL DO TITULO QUE ESTA ABERTO AGORA.
//
// Quem sabe disso e a ficha do TMDB (extras_idioma_original), e quem abre o
// titulo e quem avisa. Este arquivo nao consulta ninguem de proposito: ele e a
// politica de idioma e nao a fonte do dado — fazer linguas.c incluir extras.h
// amarraria a tabela de idiomas ao pedido de rede da tela de titulo.
static char origAtual[8];
void ling_definir_original(const char *cod) {
  if (!cod || !*cod) { origAtual[0] = 0; return; }
  snprintf(origAtual, sizeof origAtual, "%s", cod);
}
const char *ling_original(void) { return origAtual; }

static const char *emVigor(const char *local, const char *conta) {
  if (!local[0]) return conta;      // sem escolha local: a conta manda
  if (local[0] == '*') return "";   // "Todas": sem filtro, e a conta nao volta
  // "Original": vale o idioma DESTE titulo. Sem ele — titulo aberto direto da
  // home, ou TMDB que nao respondeu — devolve "" e o comportamento e o de
  // sempre: nao trocar de faixa. Chutar um idioma aqui seria pior que nao
  // trocar, porque a pessoa nao teria como saber que foi o app que escolheu.
  if (local[0] == '~') return origAtual;
  return local;
}
const char *ling_legenda(void)  { return emVigor(localLeg, contaLeg); }
// A SECUNDARIA (F04): Ajustes desta TV agora tem a linha dela. Escolhida
// aqui, vale a regra da principal (emVigor). Em "Da conta" fica o
// comportamento de antes: a da conta, a nao ser que a PRINCIPAL tenha sido
// escolhida nesta TV (ai a conta nao manda em nenhuma das duas).
const char *ling_legenda2(void) {
  if (localLeg2[0]) return emVigor(localLeg2, contaLeg2);
  return localLeg[0] ? "" : contaLeg2;
}
const char *ling_audio(void)    { return emVigor(localAud, contaAud); }
static int preferirOriginal;
void ling_preferir_original(int ligado) { preferirOriginal=ligado!=0; }
int ling_prefere_original(void) { return preferirOriginal; }
const char *ling_audio_preferido(void) { return preferirOriginal && origAtual[0]?origAtual:ling_audio(); }
const char *ling_audio_preferencia(void) {
  return localAud[0] ? localAud : contaAudOriginal ? "~" : contaAud;
}
// O SEGUNDO IDIOMA DE AUDIO (secondary_preferred_audio_language do app
// oficial): a mesma regra da segunda legenda acima.
const char *ling_audio2(void) {
  if (localAud2[0]) return emVigor(localAud2, contaAud2);
  return localAud[0] ? "" : contaAud2;
}

const char *ling_audio_fonte(const char *padrao) {
  const char *pref = ling_audio();
  if (localAud[0] == '*' || localAud[0] == '~' || (!localAud[0] && contaAudLivre)) return pref;
  return pref[0] ? pref : padrao ? padrao : "";
}

// ------------------------------------------------------------ lista da UI

// A LISTA COBRE TODA A TABELA DE NOMES, e nao um recorte de doze idiomas.
//
// O recorte anterior parava em "hi" e deixava de fora sueco, holandes, polones,
// turco, tcheco, grego, hebraico e mais — todos com nome nesta mesma tabela e
// todos aceitos por ling_casa. O efeito e o do relato do Reddit: um usuario
// sueco abre Ajustes, nao encontra "Sueco" para escolher, e fica com o que a
// conta trouxe. Nao havia motivo tecnico para o recorte; a linha de Ajustes
// percorre a lista com esquerda/direita e nao tem teto proprio (ver
// LING_MAX_OPC em ajustes.c, que acompanha este tamanho).
//
// ORDEM: os tres primeiros sao os idiomas com mais legenda publicada no acervo
// que este app consulta, e depois vem o resto por nome. Ordenar tudo por nome
// poria "Alemão" na frente de "Português" numa lista de trinta itens navegada
// tecla por tecla.
static const char *OPCOES_COD[] = {
  "", "*",
  "pt", "en", "es",
  "de", "ar", "zh", "da", "ko", "fr", "el", "he", "nl", "hi", "hu",
  "id", "it", "ja", "no", "pl", "ro", "ru", "sv", "th", "cs", "tr", "uk", "vi", "fi",
  // "~" = ORIGINAL DO TITULO. Nao e um idioma: e "descubra qual e o idioma
  // deste filme e toque esse". Quem resolve e ling_definir_original(), chamado
  // por quem abre o titulo; aqui so mora o marcador.
  //
  // O ajustes.txt grava o INDICE da opcao, nao o codigo ("audioIdioma 30"),
  // entao inserir um item no meio desta lista REINTERPRETA o arquivo de quem
  // ja atualizou: na 1.1.2 o "~" entrou no indice 2 e todo mundo que tinha
  // audio "Portugues" (2) passava a ter "Original", quem tinha "Ingles" (3)
  // passava a ter "Portugues", e assim por diante nos 28 idiomas — em audio
  // E em legenda, que leem a MESMA lista. Foi pego na revisao antes de
  // publicar. Na revisao do #429 (2.0.6) quase aconteceu de novo: "hr",
  // "sr" e "bs" entraram nos indices 16-18 e todo indice gravado >=16
  // (id->hr, ..., fi->bs, ~->bs) trocava de idioma em silencio.
  //
  // REGRA PARA QUEM MEXER AQUI: item novo entra NO FIM, DEPOIS do "~". O "~"
  // NAO pode andar junto — mover ele regravaria o indice de quem tem audio no
  // original (LING_OPC_ORIGINAL). Reordenar ou inserir no meio exige migracao
  // do ajustes.txt, que hoje nao tem marca de versao.
  "~",
  // #429 (2.0.6): croata, servio e bosnio, adicionados NO FIM pela regra
  // acima. Ficam fora da ordem alfabetica de proposito — a ordem e
  // compatibilidade, nao estetica.
  "hr", "sr", "bs",
  // #777: variantes regionais NO FIM (regra do ajustes.txt).
  "es-419", "pt-pt", "es-es"
};
// LING_OPC_ORIGINAL e o indice do "~": fixo por compatibilidade com todo
// ajustes.txt ja gravado (ver o comentario acima). Os idiomas novos entram
// DEPOIS dele; so o tamanho total pode crescer. O C99 nao deixa conferir o
// CONTEUDO de OPCOES_COD em tempo de compilacao num typedef de arquivo, entao
// a trava mora em ling_opcao_n() abaixo: subir a build com o "~" fora do
// indice 30 quebra o programa de cara, em vez de trocar a lingua salva em
// silencio (a mesma funcao do typedef que havia aqui).
typedef char nv_checa_tamanho[
  (sizeof OPCOES_COD / sizeof *OPCOES_COD) > LING_OPC_ORIGINAL ? 1 : -1];
int ling_opcao_n(void) {
  // Trava do "~" no indice fixo: C99 nao deixa conferir o CONTEUDO do vetor
  // num typedef de arquivo, entao a guarda e esta checagem no arranque
  // (rotulosDeIdioma chama aqui antes de ler o ajustes.txt). Quem mover o
  // "~" descobre no primeiro boot do proprio build, em vez de trocar a
  // lingua salva de todo mundo em silencio.
  if (OPCOES_COD[LING_OPC_ORIGINAL][0] != '~') {
    fprintf(stderr, "[linguas] \"~\" fora do indice %d: lista reordenada sem "
            "migracao do ajustes.txt\n", LING_OPC_ORIGINAL);
    abort();
  }
  return (int)(sizeof OPCOES_COD / sizeof *OPCOES_COD);
}
const char *ling_opcao_codigo(int i) {
  return (i >= 0 && i < ling_opcao_n()) ? OPCOES_COD[i] : "";
}

// ------------------------------------------------------------ nome da faixa

// `p` comeca uma PALAVRA em `ini`? Byte anterior que e letra ASCII ou parte de
// um caractere UTF-8 (acentuado) conta como letra: "Design" nao e "sign".
static int inicioPalavra(const char *ini, const char *p) {
  unsigned char c;
  if (p == ini) return 1;
  c = (unsigned char)p[-1];
  return !((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c >= 0x80);
}

// Alguma palavra de `nome` COMECA com `radical` (sem caixa)?
static int temRadical(const char *nome, const char *radical) {
  size_t n = strlen(radical);
  const char *p;
  for (p = nome; *p; p++)
    if (inicioPalavra(nome, p) && !strncasecmp(p, radical, n)) return 1;
  return 0;
}

// `nome` tem a palavra `w` inteira (sem caixa)? Para siglas curtas ("CC"),
// que como radical casariam com o comeco de outra palavra.
static int temPalavra(const char *nome, const char *w) {
  size_t n = strlen(w);
  const char *p;
  for (p = nome; *p; p++) {
    unsigned char c;
    if (!inicioPalavra(nome, p) || strncasecmp(p, w, n)) continue;
    c = (unsigned char)p[n];
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c >= 0x80)) return 1;
  }
  return 0;
}

// #743: nome de faixa ou de arquivo de legenda INDICA SDH/CC? Os radicais sao
// os do classificador de tipo (abaixo) — "cc" so como palavra inteira, senao
// "access" e "account" casavam.
int ling_nome_sdh(const char *nome) {
  static const char *const SURDO[] = { "sdh", "hearing", "surdo", "deaf", "sourd", "closed caption", "closed-caption" };
  size_t i;
  if (!nome) return 0;
  for (i = 0; i < sizeof SURDO / sizeof *SURDO; i++) if (temRadical(nome, SURDO[i])) return 1;
  return temPalavra(nome, "cc") || temPalavra(nome, "hoh");
}

int ling_tipo_legenda(const char *nome, int forcado, int sdh) {
  // Palavras inteiras: o nome do release pode incluir Signal ou Songbird.
  static const char *const SIGNS[] = {
    "sign", "signs", "song", "songs", "letreiro", "letreiros",
    "signssongs", "songsigns", "songssigns", "signsandsongs", "songsandsigns"
  };
  // Termos de busca em bytes, para a varredura de i18n nao os tratar como texto de tela.
#define FORCAD 'f', 'o', 'r', (char)0xc3, (char)0xa7, 'a', 'd'
  static const char FORC[][sizeof "forcednarrative"] = {
    "forcedsub", "forcedsubs", "forcedsubtitle", "forcedsubtitles", "forcednarrative",
    "forced", "forzado", "forzada", "forzados", "forzadas",
    { FORCAD, 'o' }, { FORCAD, 'a' }, { FORCAD, 'o', 's' }, { FORCAD, 'a', 's' }
  };
#undef FORCAD
  int temSigns = 0, temForc = 0, temSurdo = sdh != 0;
  size_t i;
  if (!nome) nome = "";
  for (i = 0; i < sizeof SIGNS / sizeof *SIGNS; i++) if (temPalavra(nome, SIGNS[i])) temSigns = 1;
  for (i = 0; i < sizeof FORC / sizeof *FORC; i++) if (temPalavra(nome, FORC[i])) temForc = 1;
  if (ling_nome_sdh(nome)) temSurdo = 1;
  // A FLAG manda: o arquivo diz que a faixa e forcada, seja qual for o nome.
  if (forcado) return temSigns ? LING_LEG_LETREIROS : LING_LEG_FORCADA;
  // "Full + Songs", "Dialogue & Signs": a faixa inteira que TAMBEM traz as
  // placas. Essa e a legenda de verdade, nao a de letreiros.
  if (temRadical(nome, "full") || temRadical(nome, "dialog") || temRadical(nome, "complet"))
    return temSurdo ? LING_LEG_SDH : LING_LEG_COMPLETA;
  if (temSigns) return LING_LEG_LETREIROS;
  if (temForc) return LING_LEG_FORCADA;
  if (temSurdo) return LING_LEG_SDH;
  return LING_LEG_COMUM;
}

int ling_letreiro(const char *nome, int forcado) {
  int t = ling_tipo_legenda(nome, forcado, 0);
  return t == LING_LEG_FORCADA || t == LING_LEG_LETREIROS;
}

const char *ling_tipo_legenda_rotulo(int tipo) {
  switch (tipo) {
    case LING_LEG_FORCADA:   return "For\xc3\xa7" "ada";
    case LING_LEG_LETREIROS: return "Letreiros";
    case LING_LEG_SDH:       return "SDH";
    case LING_LEG_COMPLETA:  return "Legenda completa";   // "Completa" ja e outra chave (legsyncui)
    default:                 return NULL;
  }
}

// Radicais em ASCII, a partir do comeco da palavra: "portugu" cobre
// Português/Portuguese/Portugues, "ingl" cobre Inglês/Ingles. Os que comecam
// com letra acentuada ("Árabe") ficam de fora — sem como casar sem caixa em
// UTF-8, melhor nao casar do que casar errado.
static const struct { const char *radical, *cod; } NOME_IDIOMA[] = {
  { "brazil", "pob" }, { "brasil", "pob" }, { "portugu", "por" },
  { "english", "eng" }, { "ingl", "eng" },
  { "spanish", "spa" }, { "espa\xc3\xb1ol", "spa" }, { "espa\xc3\x91ol", "spa" }, { "espanol", "spa" }, { "espanhol", "spa" },
  { "castellano", "spa" }, { "castilian", "spa" },
  { "french", "fre" }, { "fran", "fre" },      // Français, Francês
  { "german", "ger" }, { "deutsch", "ger" }, { "alem", "ger" },   // Alemão
  { "italian", "ita" }, { "japanese", "jpn" }, { "japon", "jpn" },
  { "korean", "kor" }, { "coreano", "kor" }, { "chin", "chi" },   // Chinese, Chinês
  { "russian", "rus" }, { "russo", "rus" }, { "arabic", "ara" },
  { "العربية", "ara" }, { "عربي", "ara" }, { "arabe", "ara" },
  { "dutch", "dut" }, { "nederlands", "dut" }, { "holand", "dut" },
  { "polish", "pol" }, { "polski", "pol" }, { "turkish", "tur" }, { "turco", "tur" },
  // Nomes em ingles que addons mandam no "lang" (o Auto-Subs rotula
  // "Hebrew (Auto-Subs)"); sem radical aqui, ling_normalizar cortava o nome em
  // 7 letras e a legenda nao casava com preferencia nenhuma.
  { "hebrew", "heb" }, { "hindi", "hin" }, { "greek", "gre" }, { "hungarian", "hun" },
  { "magyar", "hun" }, { "czech", "cze" }, { "romanian", "rum" }, { "ukrainian", "ukr" },
  { "indonesian", "ind" }, { "swedish", "swe" }, { "svensk", "swe" }, { "danish", "dan" },
  { "dansk", "dan" }, { "norwegian", "nor" }, { "norsk", "nor" }, { "finnish", "fin" },
  { "suomi", "fin" }, { "thai", "tha" }, { "vietnamese", "vie" }, { "croatian", "hrv" },
  { "hrvatski", "hrv" }, { "serbian", "srp" }, { "bulgarian", "bul" }, { "slovak", "slk" },
  { "slovenian", "slv" }, { "slovene", "slv" }, { "persian", "fas" }, { "farsi", "fas" },
  { "malay", "msa" }, { "filipino", "fil" }, { "tagalog", "fil" }, { "catalan", "cat" },
  { "estonian", "est" }, { "latvian", "lav" }, { "lithuanian", "lit" }, { "icelandic", "isl" },
};

const char *ling_do_nome(const char *nome) {
  const char *achado = NULL;
  size_t i;
  if (!nome || !*nome) return NULL;
  for (i = 0; i < sizeof NOME_IDIOMA / sizeof *NOME_IDIOMA; i++) {
    const char *c = NOME_IDIOMA[i].cod;
    if (!temRadical(nome, NOME_IDIOMA[i].radical)) continue;
    if (!achado) { achado = c; continue; }
    // "Brazilian Portuguese": mesma familia, fica o mais especifico (pob).
    char fa[8], fc[8];
    if (!strcasecmp(familia(achado, fa), familia(c, fc))) {
      if (!strcmp(c, "pob")) achado = c;
      continue;
    }
    return NULL;    // dois idiomas diferentes no nome: nao da para saber
  }
  return achado;
}

// ------------------------------------------------------------ legenda automatica

// A afinidade so reordena quando a preferencia TEM variante regional
// (es-419, pt-pt...): sem ela, o empate mantem a ordem da lista, como na base
// (F48-r2 — "en" com [eng,en] fica na primeira, nao pula para a "en").
static int melhorLegendaMidia(const char *const *ids, const char *const *rot, int n, const char *pref, int forca,
                              const char *midia) {
  int i, melhor = -1, nota = -1, a, regional = ling_prefere_regional(pref);
  for (i = 0; i < n; i++) {
    if (!ids[i] || !ids[i][0] || ling_casa_forca(ids[i], pref) != forca) continue;
    /* O rotulo de addon carrega o nome do release; com `midia` o que e so
     * titulo do filme ou marca do audio do video sai da conta (#777). */
    a = regional ? ling_nota_regional_midia(ids[i], rot ? rot[i] : NULL, pref, midia) : 1;
    if (a > nota) { nota = a; melhor = i; }
  }
  return melhor;
}

static int melhorLegenda(const char *const *ids, const char *const *rot, int n, const char *pref, int forca) {
  return melhorLegendaMidia(ids, rot, n, pref, forca, NULL);
}

static int fmtDe(const int *fmtEmb, int i) { return fmtEmb ? fmtEmb[i] : LING_FMT_TEXTO; }

// `fmt` (2.0.9): so faixas daquele LING_FMT_*; -1 = qualquer formato.
static int melhorLegendaEmbTipo(const char *const *emb, const char *const *rotEmb,
                                const int *tipoEmb, const int *fmtEmb, int nEmb,
                                const char *pref, int forca, int tipo, int sdh, int evitaSdh, int fmt,
                                int *empatou) {
  int i, melhor = -1, nota = -1, a, regional = ling_prefere_regional(pref);
  if (empatou) *empatou = 0;
  for (i = 0; i < nEmb; i++) {
    int t = tipoEmb ? tipoEmb[i] : LING_LEG_COMUM;
    if (tipo >= 0) {
      if (t != tipo) continue;
    } else {
      if (t == LING_LEG_FORCADA || t == LING_LEG_LETREIROS) continue;
      if ((t == LING_LEG_SDH) != sdh) continue;
      if (evitaSdh && t == LING_LEG_SDH) continue;
    }
    if (fmt >= 0 && fmtDe(fmtEmb, i) != fmt) continue;
    if (!emb[i] || !emb[i][0] || ling_casa_forca(emb[i], pref) != forca) continue;
    a = regional ? ling_nota_regional(emb[i], rotEmb ? rotEmb[i] : NULL, pref) : 1;
    if (a > nota) { nota = a; melhor = i; if (empatou) *empatou = 0; }
    else if (a == nota && empatou) *empatou = 1;
  }
  return melhor;
}

/* Empate neutro de familia generica com a sonda do MKV aberta (#777): duas
 * faixas "spa" sem regiao no nome ainda empatam pela ordem, mas a sonda pode
 * trazer os nomes e desempatar — decidir agora fecha a escolha errada na
 * automatica. So conta o empate entre genericas SEM pista regional (afinidade
 * 2, ajuste neutro): faixa exata, rotulo contraditorio ou regiao ja lida nao
 * melhoram com a sonda. */
static int esperaSondaRegional(const char *const *emb, const char *const *rotEmb,
                               const char *pref, int r, int empatou) {
  int famMask;
  if (!empatou || r < 0 || !rotEmb || !ling_prefere_regional(pref)) return 0;
  if (ling_afinidade(emb[r], pref) != 2) return 0;
  famMask = famMaskDeRegiao(ling_regiao_pref(pref));
  return (regioesDe(rotEmb[r], NULL) & famMask) == 0;
}

int ling_legenda_auto(const char *pref,
                      const char *const *emb, int nEmb, int embFechado,
                      const char *const *add, int nAdd, int addFechado) {
  // Sem preferencia nao ha o que ligar: "sem filtro" nao e "ligue qualquer
  // uma". E "none" e a pessoa pedindo NENHUMA — ligar seria desobedecer.
  if (!pref || !*pref || !strcasecmp(pref, "none")) return LING_AUTO_NADA;
  // EMBUTIDA PRIMEIRO: vem do proprio arquivo, entao o tempo das falas bate com
  // este corte. A do addon e um arquivo de outra pessoa para outro release.
  // Faixa sem etiqueta ("") nunca casa: ling_casa so aceita tudo quando a
  // PREFERENCIA e vazia, e aqui ela nao e.
  // Dois passes (#205): quem pediu "hr" prefere a faixa "hr" a uma "hbs" que
  // apenas serve — o casamento EXATO de familia vem antes do conjunto.
  { int forca, r;
    for (forca = 1; forca >= 0; forca--) {
      r = melhorLegenda(emb, NULL, nEmb, pref, forca);
      if (r >= 0) return r;
    } }
  // Os idiomas embutidos ainda podem chegar (a sonda do MKV nao voltou): pular
  // para o addon agora trocaria a legenda certa do arquivo por uma de fora.
  if (!embFechado) return LING_AUTO_ESPERA;
  { int forca, r;
    for (forca = 1; forca >= 0; forca--) {
      r = melhorLegenda(add, NULL, nAdd, pref, forca);
      if (r >= 0) return nEmb + r;
    } }
  return addFechado ? LING_AUTO_NADA : LING_AUTO_ESPERA;
}

int ling_formato_legenda(const char *c) {
  if (!c || !*c) return LING_FMT_TEXTO;   // fora de MKV: sem formato conhecido, todas iguais
  if (!strncmp(c, "S_TEXT/ASS", 10) || !strncmp(c, "S_TEXT/SSA", 10)) return LING_FMT_ASS;
  if (!strncmp(c, "S_HDMV/PGS", 10) || !strncmp(c, "S_VOBSUB", 8) || !strncmp(c, "S_DVBSUB", 8)) return LING_FMT_IMAGEM;
  return LING_FMT_TEXTO;
}

int ling_legenda_auto_tipo(const char *pref, const char *audio, int forcadaAuto,
                           const char *const *emb, const int *tipoEmb, int nEmb, int embFechado,
                           const char *const *add, int nAdd, int addFechado) {
  return ling_legenda_auto_fmt2(pref, audio, forcadaAuto, 0, emb, tipoEmb, NULL,
                                nEmb, embFechado, add, nAdd, addFechado);
}

int ling_legenda_auto_tipo2(const char *pref, const char *audio, int forcadaAuto, int evitaSdh,
                            const char *const *emb, const int *tipoEmb, int nEmb, int embFechado,
                            const char *const *add, int nAdd, int addFechado) {
  return ling_legenda_auto_fmt2(pref, audio, forcadaAuto, evitaSdh, emb, tipoEmb, NULL,
                                nEmb, embFechado, add, nAdd, addFechado);
}

int ling_legenda_auto_fmt(const char *pref, const char *audio, int forcadaAuto,
                          const char *const *emb, const int *tipoEmb, const int *fmtEmb,
                          int nEmb, int embFechado,
                          const char *const *add, int nAdd, int addFechado) {
  return ling_legenda_auto_fmt2(pref, audio, forcadaAuto, 0, emb, tipoEmb, fmtEmb,
                                nEmb, embFechado, add, nAdd, addFechado);
}

// `evitaSdh` (#743): SDH/CC nunca e escolha automatica — nem como ultimo
// recurso da lista embutida. E o que a pessoa pede quando o arquivo so traz a
// faixa para surdos e ela prefere a do addon (ou nenhuma) a ler "[trovao]".
// `fmtEmb` (2.0.9): LING_FMT_* por faixa; NULL = todas iguais.
int ling_legenda_auto_fmt2(const char *pref, const char *audio, int forcadaAuto, int evitaSdh,
                           const char *const *emb, const int *tipoEmb, const int *fmtEmb,
                           int nEmb, int embFechado,
                           const char *const *add, int nAdd, int addFechado) {
  return ling_legenda_auto_fmt3(pref, audio, forcadaAuto, evitaSdh, emb, tipoEmb, fmtEmb, NULL,
                                nEmb, embFechado, add, NULL, nAdd, addFechado, NULL);
}

/* fmt3 (#777): `rotEmb`/`rotAdd` trazem o NOME de cada faixa (NULL = sem nomes,
 * a decisao de antes). Com a preferencia regional e a etiqueta generica, o
 * nome desempata — a regra de ling_nota_regional. */
int ling_legenda_auto_fmt3(const char *pref, const char *audio, int forcadaAuto, int evitaSdh,
                           const char *const *emb, const int *tipoEmb, const int *fmtEmb,
                           const char *const *rotEmb,
                           int nEmb, int embFechado,
                           const char *const *add, const char *const *rotAdd, int nAdd, int addFechado,
                           const char *midia) {
  int passo, forca, fmt;
  if (!pref || !*pref || !strcasecmp(pref, "none")) return LING_AUTO_NADA;
  // AUDIO NO IDIOMA DA LEGENDA: a forcada/letreiros daquele idioma, ou nada.
  // So a embutida tem tipo; legenda de addon e sempre a inteira. Ordem (2.0.9):
  // letreiros ASS, forcada ASS, forcada (outros formatos), letreiros (outros
  // formatos). Dentro de cada passo, familia exata antes (#205).
  if (forcadaAuto && audio && *audio && ling_casa(audio, pref)) {
    static const struct { int tipo, soAss; } ordem[4] = {
      { LING_LEG_LETREIROS, 1 }, { LING_LEG_FORCADA, 1 }, { LING_LEG_FORCADA, 0 }, { LING_LEG_LETREIROS, 0 }
    };
    for (passo = 0; passo < 4; passo++)
      for (forca = 1; forca >= 0; forca--)
        for (fmt = LING_FMT_ASS; fmt <= LING_FMT_IMAGEM; fmt++) {
          int r;
          if (ordem[passo].soAss ? fmt != LING_FMT_ASS : fmt == LING_FMT_ASS) continue;
          r = melhorLegendaEmbTipo(emb, rotEmb, tipoEmb, fmtEmb, nEmb, pref, forca, ordem[passo].tipo, 0, 0, fmt, NULL);
          if (r >= 0) return r;
        }
    // A forcada pode estar numa faixa cujo tipo ainda nao chegou (sonda do MKV).
    return embFechado ? LING_AUTO_NADA : LING_AUTO_ESPERA;
  }
  // A inteira: comum/completa primeiro, SDH so se nao houver outra; dentro de
  // cada tipo, familia exata antes do conjunto "hbs", e entao ASS > texto > imagem.
  for (passo = 0; passo < 2; passo++)
    for (forca = 1; forca >= 0; forca--)
      for (fmt = LING_FMT_ASS; fmt <= LING_FMT_IMAGEM; fmt++) {
        int empatou = 0;
        int r = melhorLegendaEmbTipo(emb, rotEmb, tipoEmb, fmtEmb, nEmb, pref, forca, -1, passo, evitaSdh, fmt, &empatou);
        // #777: com a sonda aberta, o empate neutro de generica espera os
        // nomes — o embFechado do chamador vira 1 no teto de espera e a
        // decisao sai pela ordem, como antes, se os nomes nunca chegarem.
        if (r >= 0 && !embFechado && esperaSondaRegional(emb, rotEmb, pref, r, empatou))
          return LING_AUTO_ESPERA;
        if (r >= 0) return r;
      }
  if (!embFechado) return LING_AUTO_ESPERA;
  for (forca = 1; forca >= 0; forca--) {
    int r = melhorLegendaMidia(add, rotAdd, nAdd, pref, forca, midia);
    if (r >= 0) return nEmb + r;
  }
  return addFechado ? LING_AUTO_NADA : LING_AUTO_ESPERA;
}

// #1289: o player Samsung .tpk devolve "der" para o alemao (MEDIDO no log da
// S95H, Tizen 9: faixas eng/fre/der/ita/...). NAO entra na tabela generica de
// familia(): "der" e o codigo ISO 639-3 do deori, e um MKV com faixa em deori
// tem de continuar deori. So o que vem do player Tizen passa por aqui.
const char *ling_do_player_tizen(const char *codigo) {
  if (codigo && !strcmp(codigo, "der")) return "de";
  return codigo;
}
