// A FRASE VIRA UM PEDIDO. Ver sensepeca.h.
//
// Os moldes sao palavras separadas por espaco: "a|b" = uma ou outra, "?" no fim = pode
// faltar, {o} {p} {q} {r} = obra, pessoa, segunda pessoa, personagem (uma ou mais palavras).
// O primeiro molde que casa a frase INTEIRA vence; a ordem da tabela e a prioridade.
// Molde com `fraco` tambem serve a outra pergunta ("filmes de {p}" x "filmes de terror"):
// so vale se a consulta achar a pessoa ou a obra com firmeza.
#include "sensepeca.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define MAXPAL 40
typedef struct { char s[40]; int ini, fim; } Pal;   // palavra dobrada; faixa na frase original
typedef struct { int de, ate; } Cap;                // [de, ate) em palavras; de < 0 = vazio
enum { C_O, C_P, C_Q, C_R, C_N };

// Uma letra latina acentuada vira a letra simples. Devolve bytes consumidos.
static int dobrar(const unsigned char *p, char *o) {
  static const char L1[] = "aaaaaaaceeeeiiiidnooooo ouuuuyts";
  if (p[0] < 0x80) { *o = (char)tolower(p[0]); return 1; }
  if (p[0] == 0xC3 && p[1] >= 0x80) { *o = L1[(p[1] & 0x3F) & 0x1F]; if (p[1] == 0xBF) *o = 'y'; return 2; }
  if (p[0] == 0xC4 && p[1] >= 0x80) {
    static const char A[] = "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiiiiijjkkklllllll";
    *o = A[p[1] & 0x3F]; return 2;
  }
  if (p[0] == 0xC5 && p[1] >= 0x80) {
    static const char B[] = "lllnnnnnnnnnoooooooorrrrrrssssssssttttttuuuuuuuuuuuuwwyyyzzzzzzs";
    *o = B[p[1] & 0x3F]; return 2;
  }
  if (p[0] == 0xC8 && (p[1] == 0x99 || p[1] == 0x98)) { *o = 's'; return 2; }
  if (p[0] == 0xC8 && (p[1] == 0x9B || p[1] == 0x9A)) { *o = 't'; return 2; }
  if (p[0] == 0xE2 && p[1] == 0x80 && (p[2] == 0x99 || p[2] == 0x98)) { *o = '\''; return 3; }
  *o = (char)p[0];
  return 1;
}
static int corta(int c) { return c == ' ' || c == '?' || c == '!' || c == ',' || c == ';' || c == '"' || c == '\t'; }
static int palavras(const char *f, Pal *w) {
  const unsigned char *p = (const unsigned char *)f;
  int n = 0, i = 0;
  while (p[i] && n < MAXPAL) {
    int z = 0;
    while (p[i] && (corta(p[i]) || (p[i] == 0xC2 && (p[i + 1] == 0xBF || p[i + 1] == 0xA1)))) i += p[i] == 0xC2 ? 2 : 1;
    if (!p[i]) break;
    w[n].ini = i;
    while (p[i] && !corta(p[i])) {
      char c;
      if (p[i] == 0xC2 && (p[i + 1] == 0xBF || p[i + 1] == 0xA1)) break;
      i += dobrar(p + i, &c);
      if (z < (int)sizeof w[n].s - 1) w[n].s[z++] = c;
      if (c == '\'' && z > 1 && z <= 3) break;   // "l'elenco", "d'argento": o artigo e uma palavra
    }
    while (z > 1 && (w[n].s[z - 1] == '.' || w[n].s[z - 1] == ':')) z--;
    w[n].s[z] = 0;
    w[n].fim = i;
    n++;
  }
  return n;
}
// `alt` = "a|b|c" (sem o '?'), n = tamanho.
static int umaDe(const char *alt, int n, const char *s) {
  size_t z = strlen(s);
  const char *p = alt, *f = alt + n;
  while (p < f) {
    const char *b = memchr(p, '|', (size_t)(f - p));
    size_t t = (size_t)((b ? b : f) - p);
    if (t == z && !memcmp(p, s, z)) return 1;
    p += t + 1;
  }
  return 0;
}
#define UM(alt, s) umaDe(alt, (int)sizeof(alt) - 1, s)
static int casa(const char *m, const Pal *w, int i, int n, Cap *c) {
  const char *f;
  int t, opc;
  while (*m == ' ') m++;
  if (!*m) return i == n;
  for (f = m; *f && *f != ' '; f++) {}
  t = (int)(f - m);
  if (*m == '{') {
    int k = m[1] == 'o' ? C_O : m[1] == 'p' ? C_P : m[1] == 'q' ? C_Q : C_R, j;
    // O menor trecho que deixa o resto casar: "Tom Hanks | fez".
    for (j = i + 1; j <= n; j++) {
      Cap g = c[k];
      c[k].de = i; c[k].ate = j;
      if (casa(f, w, j, n, c)) return 1;
      c[k] = g;
    }
    return 0;
  }
  opc = m[t - 1] == '?';
  if (i < n && umaDe(m, t - opc, w[i].s) && casa(f, w, i + 1, n, c)) return 1;
  return opc ? casa(f, w, i, n, c) : 0;
}

typedef struct { const char *m; signed char quer, midia, ordem, extra, fraco; } Molde;
#define DE   "de|da|do|dos|das"
#define ART  "o|a|os|as?"
#define SER  "serie|series|novela|anime|seriado?"
#define TIT  "serie|series|novela|anime|seriado|filme?"
#define FAZ  "fez|faz|fizeram|participou|participa|atuou|atua|trabalhou|estrelou|dirigiu|tem|esta"
#define NV   PMID_TUDO, PORD_NOTA
static const Molde M[] = {
  // --- fileira: antes de tudo, e um pedido de fazer
  { "crie|cria|criar|faca|faz|fazer|monte|monta|montar|quero uma|a? fileira so? com|de|dos|das|do|da " ART " melhores|top? filmes|series|titulos? com|de|do|da|dos|das o|a? ator|atriz|diretor|diretora? {p}", PQ_FILEIRA, NV, 0, 0 },
  { "fileira com|de|dos|das|do|da " ART " melhores|top? filmes|series|titulos? com|de|do|da o|a? ator|atriz|diretor|diretora? {p}", PQ_FILEIRA, NV, 0, 0 },
  { "crie|cria|criar|faca|faz|monte|monta uma? fileira {p}", PQ_FILEIRA, NV, 0, 1 },
  { "create|make|build|add a|the? row|shelf with|of the? best|top? movies|films|shows|series|titles? with|of|by|from|starring? {p}", PQ_FILEIRA, NV, 0, 0 },
  { "crea|crear|haz|quiero una? fila con|de las|los? mejores? peliculas|series? de|con|del {p}", PQ_FILEIRA, NV, 0, 0 },
  { "cree|creer|fais une? rangee avec|des|de les? meilleurs? films|series? de|avec|d' {p}", PQ_FILEIRA, NV, 0, 0 },
  { "crea|fai una? riga|fila con|dei i? migliori? film|serie? di|con {p}", PQ_FILEIRA, NV, 0, 0 },
  { "erstelle|mach eine? reihe mit den|der? besten? filmen|filme|serien? von|mit {p}", PQ_FILEIRA, NV, 0, 0 },

  // --- sobre a pessoa
  { "quantos anos tem|tinha o|a? ator|atriz? {p}", PQ_PESSOA, NV, PFATO_IDADE, 1 },
  { "qual a|e? a? idade " DE " {p}", PQ_PESSOA, NV, PFATO_IDADE, 1 },
  { "que|quantos idade tem o|a? ator|atriz? {p}", PQ_PESSOA, NV, PFATO_IDADE, 0 },
  { "de onde e|eh o|a? ator|atriz {p}", PQ_PESSOA, NV, PFATO_ORIGEM, 0 },
  { "de onde e|eh o|a? {p}", PQ_PESSOA, NV, PFATO_ORIGEM, 1 },
  { "onde nasceu o|a? ator|atriz? {p}", PQ_PESSOA, NV, PFATO_ORIGEM, 0 },
  { "onde o|a? {p} nasceu", PQ_PESSOA, NV, PFATO_ORIGEM, 0 },
  { "quando|que dia nasceu o|a? ator|atriz? {p}", PQ_PESSOA, NV, PFATO_NASCEU, 0 },
  { "quando|que dia morreu o|a? ator|atriz? {p}", PQ_PESSOA, NV, PFATO_MORREU, 1 },
  { "how old is {p}", PQ_PESSOA, NV, PFATO_IDADE, 0 },
  { "where is|was {p} from|born", PQ_PESSOA, NV, PFATO_ORIGEM, 0 },
  { "when was {p} born", PQ_PESSOA, NV, PFATO_NASCEU, 0 },
  { "cuantos anos tiene {p}", PQ_PESSOA, NV, PFATO_IDADE, 0 },
  { "quel age a {p}", PQ_PESSOA, NV, PFATO_IDADE, 0 },
  { "quanti anni ha {p}", PQ_PESSOA, NV, PFATO_IDADE, 0 },
  { "wie alt ist {p}", PQ_PESSOA, NV, PFATO_IDADE, 0 },

  // --- sobre o titulo
  { "quanto custou|custaram o|a? " TIT " {o}", PQ_TITULO, NV, PFATO_CUSTO, 0 },
  { "qual o|e|foi? o? orcamento|custo " DE " " TIT " {o}", PQ_TITULO, NV, PFATO_CUSTO, 0 },
  { "orcamento " DE " " TIT " {o}", PQ_TITULO, NV, PFATO_CUSTO, 0 },
  { "quanto arrecadou|faturou|rendeu|lucrou o|a? " TIT " {o}", PQ_TITULO, NV, PFATO_BILHETERIA, 0 },
  { "quanto o|a? {o} arrecadou|faturou|rendeu|lucrou", PQ_TITULO, NV, PFATO_BILHETERIA, 0 },
  { "quanto o|a? {o} custou", PQ_TITULO, NV, PFATO_CUSTO, 0 },
  { "qual a|foi? a? bilheteria " DE " " TIT " {o}", PQ_TITULO, NV, PFATO_BILHETERIA, 0 },
  { "bilheteria " DE " " TIT " {o}", PQ_TITULO, NV, PFATO_BILHETERIA, 0 },
  { "qual a|e? a? classificacao|faixa indicativa|etaria? " DE " " TIT " {o}", PQ_TITULO, NV, PFATO_IDADE_MIN, 0 },
  { "{o} e|eh para|pra que|qual idade", PQ_TITULO, NV, PFATO_IDADE_MIN, 0 },
  { "{o} e|eh baseado|baseada|inspirado|inspirada em|no que", PQ_TITULO, NV, PFATO_BASE, 0 },
  { "em que e|foi? baseado|baseada|inspirado|inspirada o|a? {o}", PQ_TITULO, NV, PFATO_BASE, 0 },
  { "{o} e|eh baseado|baseada em|numa|num uma|um|fatos? livro|historia|fatos|jogo? reais|real?", PQ_TITULO, NV, PFATO_BASE, 0 },
  { "how much did {o} cost", PQ_TITULO, NV, PFATO_CUSTO, 0 },
  { "how much did {o} make|gross|earn", PQ_TITULO, NV, PFATO_BILHETERIA, 0 },
  { "what is|was? the? budget of {o}", PQ_TITULO, NV, PFATO_CUSTO, 0 },
  { "is {o} based on what|a? book|true? story?", PQ_TITULO, NV, PFATO_BASE, 0 },

  // --- melhor episodio (antes de data e de quanto falta)
  { "qual|quais o|e|sao|foi|os? o|os? melhor|melhores episodio|episodios|ep|capitulo " DE " " TIT " {o}", PQ_MELHOR_EP, PMID_SERIE, 0, 0, 0 },
  { "o|os? melhor|melhores episodio|episodios|ep|capitulo " DE " " TIT " {o}", PQ_MELHOR_EP, PMID_SERIE, 0, 0, 0 },
  { "qual|que episodio " DE " {o} tem|teve a maior|melhor nota", PQ_MELHOR_EP, PMID_SERIE, 0, 0, 0 },
  { "episodio mais bem? avaliado|votado " DE " {o}", PQ_MELHOR_EP, PMID_SERIE, 0, 0, 0 },
  { "vale a pena? ver|assistir o ultimo episodio " DE " {o}", PQ_MELHOR_EP, PMID_SERIE, 0, 0, 0 },
  { "what|which|what's is|are? the? best episode|episodes of|in {o}", PQ_MELHOR_EP, PMID_SERIE, 0, 0, 0 },
  { "best episode|episodes of {o}", PQ_MELHOR_EP, PMID_SERIE, 0, 0, 0 },
  { "cual es? el? mejor episodio|capitulo de {o}", PQ_MELHOR_EP, PMID_SERIE, 0, 0, 0 },
  { "quel est? le? meilleur episode de|d' {o}", PQ_MELHOR_EP, PMID_SERIE, 0, 0, 0 },
  { "qual e? il? miglior episodio di {o}", PQ_MELHOR_EP, PMID_SERIE, 0, 0, 0 },
  { "was|welche ist? die? beste folge von {o}", PQ_MELHOR_EP, PMID_SERIE, 0, 0, 0 },

  // --- data
  { "ja saiu|lancou|tem|teve o? episodio|ep|capitulo novo|de? hoje? " DE " {o}", PQ_DATA, PMID_SERIE, 0, 0, 0 },
  { "tem episodio|ep|capitulo novo " DE " {o}", PQ_DATA, PMID_SERIE, 0, 0, 0 },
  { "quanto tempo? falta para|pra|pro o|a? proximo|proxima|novo|nova|estreia episodio|temporada|capitulo|ep? " DE " " SER " {o}", PQ_DATA, PMID_SERIE, 0, 0, 0 },
  { "quando|quanto|q e|eh|vai? que? vai? sai|saem|sair|estreia|estreiam|estrear|lanca|lancam|lancar|chega|chegam|chegar|passa|volta|tem|comeca|vem o|a|os|as? proximo|proxima|proximos|proximas|novo|nova|novos|novas|ultimo|ultima|segunda|terceira|quarta|quinta|2|3|4|5? episodio|episodios|temporada|temporadas|capitulo|capitulos|ep|eps nova|novo? " DE " " SER " {o}", PQ_DATA, PMID_SERIE, 0, 0, 0 },
  { "quando e|eh? que? vai? sai|estreia|estrear|sair|volta|voltar|lanca|lancar|chega|chegar|passa o|a? " TIT " {o}", PQ_DATA, NV, 0, 0 },
  { "que|qual dia vai? sai|estreia|estrear|sair|volta|voltar|lanca|lancar|chega|passa o|a? novo|nova|proximo|proxima? episodio|temporada|ep? " DE "? " TIT " {o}", PQ_DATA, NV, 0, 0 },
  { "qual a|e|eh? a? data de|da|do estreia|lancamento|proximo|proxima|nova|novo episodio|temporada? " DE " " TIT " {o}", PQ_DATA, NV, 0, 0 },
  { "proximo|proxima|novo|nova episodio|temporada|ep|capitulo " DE " " SER " {o}", PQ_DATA, PMID_SERIE, 0, 0, 0 },
  { "data do|da|de proximo|proxima|novo|nova? episodio|temporada|estreia|lancamento " DE " {o}", PQ_DATA, NV, 0, 0 },
  { "{o} volta|estreia|sai|chega quando", PQ_DATA, NV, 0, 0 },
  { "when is|does|will|do the|a? next|new episode|episodes|season of|for {o} come|out|air|coming|released|release|be? out|released?", PQ_DATA, PMID_SERIE, 0, 0, 0 },
  { "when is|does|will the? next|new? season|episode? of|for? {o} come|coming|returning|return|back|out|release|premiere|air|start|be out|back|released?", PQ_DATA, NV, 0, 0 },
  { "when is the? next|new episode|season of|for {o}", PQ_DATA, PMID_SERIE, 0, 0, 0 },
  { "next|new episode|season of|for {o}", PQ_DATA, PMID_SERIE, 0, 0, 0 },
  { "cuando sale|estrena|vuelve|llega|se? sale|estrena? el|la|los? proximo|proxima|nuevo|nueva episodio|capitulo|temporada de|del {o}", PQ_DATA, PMID_SERIE, 0, 0, 0 },
  { "cuando sale|vuelve|llega|estrena|regresa la|el? serie|pelicula? {o}", PQ_DATA, NV, 0, 0 },
  { "quand sort|revient|arrive|commence le|la? prochain|prochaine|nouvelle|nouveau episode|saison de|d' {o}", PQ_DATA, PMID_SERIE, 0, 0, 0 },
  { "quand sort|revient|arrive|commence le|la|l'? serie|film? {o}", PQ_DATA, NV, 0, 0 },
  { "quando esce|torna|arriva il|la|l'? prossimo|prossima|nuovo|nuova? episodio|puntata|stagione? di? {o}", PQ_DATA, NV, 0, 0 },
  { "wann kommt|startet|erscheint die|der|das? nachste|neue? folge|staffel|episode? von? {o}", PQ_DATA, NV, 0, 0 },

  // --- situacao
  { "a|o? serie? {o} foi|esta|e|ta cancelada|cancelado|renovada|renovado|encerrada|finalizada", PQ_SITUACAO, PMID_SERIE, 0, 0, 0 },
  { "a|o? serie? {o} ja? acabou|terminou|continua", PQ_SITUACAO, PMID_SERIE, 0, 0, 1 },
  { "a|o? serie? {o} vai? vai|tera|tem|ter ter? uma|a? outra|nova|mais|proxima|segunda|terceira|quarta|quinta|sexta uma? temporada|temporadas", PQ_SITUACAO, PMID_SERIE, 0, 0, 0 },
  { "vai|tera ter|sair uma|a? outra|nova|mais|segunda|terceira|quarta|quinta uma? temporada|temporadas " DE " " SER " {o}", PQ_SITUACAO, PMID_SERIE, 0, 0, 0 },
  { "cancelaram|renovaram a|o? " SER " {o}", PQ_SITUACAO, PMID_SERIE, 0, 0, 0 },
  { "was|is {o} cancelled|canceled|renewed|over|ending", PQ_SITUACAO, PMID_SERIE, 0, 0, 0 },
  { "will there be another|a season of {o}", PQ_SITUACAO, PMID_SERIE, 0, 0, 0 },
  { "cancelaron|renovaron la? serie? {o}", PQ_SITUACAO, PMID_SERIE, 0, 0, 0 },

  // --- quanto falta
  { "quanto|quantos|quantas episodios|eps|capitulos|tempo|temporadas? falta|faltam eu? para|pra|de|em eu? terminar|acabar|ver|concluir? de|a|o|tudo? " SER " {o}", PQ_FALTA, PMID_SERIE, 0, 0, 0 },
  { "quanto|quantos episodios|tempo? falta|faltam " DE " " SER " {o}", PQ_FALTA, PMID_SERIE, 0, 0, 0 },
  { "quantas temporadas tem|sao|tera em|na|no|a|o|de? " SER " {o}", PQ_FALTA, PMID_SERIE, 0, PFATO_TEMPORADAS, 0 },
  { "quantos episodios|capitulos tem|sao|tera em|na|no|a|o|de? " SER " {o}", PQ_FALTA, PMID_SERIE, 0, PFATO_EPISODIOS, 0 },
  { "how much is? left of|in|to {o}", PQ_FALTA, PMID_SERIE, 0, 0, 0 },
  { "how many episodes left|are|do left|i? have? left? of|in|to {o}", PQ_FALTA, PMID_SERIE, 0, 0, 0 },
  { "how many seasons does|are|of in|of? {o} have|has?", PQ_FALTA, PMID_SERIE, 0, PFATO_TEMPORADAS, 0 },
  { "how many episodes does|in|of {o} have|has?", PQ_FALTA, PMID_SERIE, 0, PFATO_EPISODIOS, 0 },
  { "cuantas temporadas tiene|hay la|de? serie? {o}", PQ_FALTA, PMID_SERIE, 0, PFATO_TEMPORADAS, 0 },
  { "combien de saisons a|compte|dans {o}", PQ_FALTA, PMID_SERIE, 0, PFATO_TEMPORADAS, 0 },
  { "quante stagioni ha {o}", PQ_FALTA, PMID_SERIE, 0, PFATO_TEMPORADAS, 0 },
  { "wie viele staffeln hat {o}", PQ_FALTA, PMID_SERIE, 0, PFATO_TEMPORADAS, 0 },

  // --- ordem
  { "em|qual que|e|a|qual? a? ordem devo|eu|para|pra|certa|correta|cronologica|de? eu|assistir|ver|de|devo|dos|das|do|da? assistir|ver? os|as|aos|o|a|dos|das? filmes|saga|franquia de|do|da|dos|das? {o}", PQ_ORDEM, PMID_FILME, 0, 0, 0 },
  { "em|qual que|e|a|qual? a? ordem devo|eu|para|pra|certa|correta|cronologica|de|do|da|dos|das? eu|devo? assistir|ver|de? {o}", PQ_ORDEM, PMID_FILME, 0, 0, 0 },
  { "ordem certa|correta|cronologica? para|pra|de|dos|das|do|da assistir|ver|de? os|as|o|a|dos? filmes|saga|franquia de|do|da|dos|das? {o}", PQ_ORDEM, PMID_FILME, 0, 0, 0 },
  { "ordem certa|correta|cronologica? para|pra|de|dos|das|do|da assistir|ver|de? {o}", PQ_ORDEM, PMID_FILME, 0, 0, 0 },
  { "qual|o e|filme|que? que? vem depois|apos " DE " {o}", PQ_ORDEM, PMID_FILME, 0, 1, 0 },
  { "qual|o e|filme|que? que? vem antes " DE " {o}", PQ_ORDEM, PMID_FILME, 0, 2, 0 },
  { "qual a|e? a? sequencia|continuacao " DE " {o}", PQ_ORDEM, PMID_FILME, 0, 1, 0 },
  { "por onde comecar|comeco|comeco a|ver? a? ver|assistir? {o}", PQ_ORDEM, PMID_FILME, 0, 0, 1 },
  { "what|in what|which? order to|should|do|is|for i? watch? the? {o} movies|films|in?", PQ_ORDEM, PMID_FILME, 0, 0, 0 },
  { "what comes after {o}", PQ_ORDEM, PMID_FILME, 0, 1, 0 },
  { "what comes before {o}", PQ_ORDEM, PMID_FILME, 0, 2, 0 },
  { "en que orden ver|veo|mirar las|los? peliculas? de|del? {o}", PQ_ORDEM, PMID_FILME, 0, 0, 0 },
  { "dans quel ordre voir|regarder les|la? films|saga? de|d'? {o}", PQ_ORDEM, PMID_FILME, 0, 0, 0 },

  // --- onde
  { "onde|aonde eu|que|da|posso|consigo|esta|ta|tem|e? que|pra|para|eu? assistir|assisto|ver|vejo|passa|passando|tem|disponivel|encontro|acho|encontrar|passam o|a|os|as? " TIT " {o}", PQ_ONDE, NV, 0, 1 },
  { "em|qual|que qual|que? servico|streaming|plataforma|app|canal que? esta|ta|tem|passa o|a? " TIT " {o}", PQ_ONDE, NV, 0, 0 },
  { "o|a? {o} esta|ta|tem em|na|no qual|que? servico|streaming|plataforma|netflix|max|hbo|disney|disney+|prime|amazon|globoplay|apple|paramount|paramount+|star+|crunchyroll max|video|tv|plus|tv+?", PQ_ONDE, NV, 0, 0 },
  { "where can|to|is|do i? i? watch|stream|streaming|see? {o} streaming|online?", PQ_ONDE, NV, 0, 0 },
  { "donde ver|puedo|veo|esta ver? la|el? {o}", PQ_ONDE, NV, 0, 0 },
  { "ou regarder|voir le|la|les? {o}", PQ_ONDE, NV, 0, 0 },
  { "dove vedere|guardare|posso vedere? il|la? {o}", PQ_ONDE, NV, 0, 0 },
  { "wo kann|lauft|gibt ich|es? {o} sehen|schauen?", PQ_ONDE, NV, 0, 0 },

  // --- equipe
  { "quem dirigiu|dirige o|a? " TIT " {o}", PQ_EQUIPE, NV, PEQ_DIRECAO, 0 },
  { "quem e|eh|foi o|a? diretor|diretora " DE " " TIT " {o}", PQ_EQUIPE, NV, PEQ_DIRECAO, 0 },
  { "de quem e|eh o|a filme|serie {o}", PQ_EQUIPE, NV, PEQ_DIRECAO, 0 },
  { "diretor|diretora|direcao " DE " " TIT " {o}", PQ_EQUIPE, NV, PEQ_DIRECAO, 0 },
  { "quem escreveu|roteirizou o|a? roteiro? " DE "? " TIT " {o}", PQ_EQUIPE, NV, PEQ_ROTEIRO, 0 },
  { "quem e|eh|foi o|a? roteirista|autor|autora " DE " " TIT " {o}", PQ_EQUIPE, NV, PEQ_ROTEIRO, 0 },
  { "quem fez|compos|faz a|as? musica|musicas|trilha|trilhas sonora|sonoras? " DE " " TIT " {o}", PQ_EQUIPE, NV, PEQ_MUSICA, 0 },
  { "quem e|eh|foi o|a? compositor|compositora " DE " " TIT " {o}", PQ_EQUIPE, NV, PEQ_MUSICA, 0 },
  { "quem criou a|o? " TIT " {o}", PQ_EQUIPE, NV, PEQ_CRIACAO, 0 },
  { "quem e|eh|foi o|a|os? criador|criadora|criadores " DE " " TIT " {o}", PQ_EQUIPE, NV, PEQ_CRIACAO, 0 },
  { "who directed {o}", PQ_EQUIPE, NV, PEQ_DIRECAO, 0 },
  { "who is the? director of {o}", PQ_EQUIPE, NV, PEQ_DIRECAO, 0 },
  { "who wrote {o}", PQ_EQUIPE, NV, PEQ_ROTEIRO, 0 },
  { "who created {o}", PQ_EQUIPE, NV, PEQ_CRIACAO, 0 },
  { "who made|composed|scored|did the? music|score|soundtrack for|of|in {o}", PQ_EQUIPE, NV, PEQ_MUSICA, 0 },
  { "quien dirigio|dirige la|el? {o}", PQ_EQUIPE, NV, PEQ_DIRECAO, 0 },
  { "qui a realise {o}", PQ_EQUIPE, NV, PEQ_DIRECAO, 0 },
  { "chi ha diretto {o}", PQ_EQUIPE, NV, PEQ_DIRECAO, 0 },
  { "wer hat {o} gedreht|inszeniert", PQ_EQUIPE, NV, PEQ_DIRECAO, 0 },

  // --- elenco
  { "who plays|played {r} in|on {o}", PQ_PAPEL, NV, 0, 0 },
  { "wer spielt {r} in {o}", PQ_PAPEL, NV, 0, 0 },
  { "quem|qual|quais e|eh|sao|era|foi? o|a|os|as? ator|atores|atriz|atrizes|elenco|protagonista|protagonistas principal|principais? " DE "|em|na|no " TIT " {o}", PQ_ELENCO, NV, 0, 0 },
  { "o|a|os|as? elenco|atores|protagonista|protagonistas principal|principais? " DE " " TIT " {o}", PQ_ELENCO, NV, 0, 0 },
  { "quem atua|trabalha|esta|participa|aparece|estrela em|no|na|do|da " TIT " {o}", PQ_ELENCO, NV, 0, 0 },
  { "quem faz parte do elenco " DE " {o}", PQ_ELENCO, NV, 0, 0 },
  { "who is|are|stars|plays|acts|was in|the|are|is? lead? actor|actors|actress|cast|star|stars|lead? in|of|from? {o}", PQ_ELENCO, NV, 0, 1 },
  { "cast of {o}", PQ_ELENCO, NV, 0, 0 },
  { "quien|quienes es|son|sale|actua el|los|la? actor|actores|actriz|protagonista|protagonistas? de|en|del {o}", PQ_ELENCO, NV, 0, 0 },
  { "qui sont|est|joue les|l'|dans? acteurs|acteur|actrice? de|d'|dans? {o}", PQ_ELENCO, NV, 0, 0 },
  { "chi sono|e|recita gli|l'|in? attori|attore|attrice? di|in? {o}", PQ_ELENCO, NV, 0, 0 },
  { "wer spielt|sind in|die? schauspieler? in|von? {o}", PQ_ELENCO, NV, 0, 0 },

  // --- papel
  { "quem|que|qual ator|atriz? faz|interpreta|vive|fez|interpretou|viveu o|a? papel|personagem? " DE "? {r} em|no|na " TIT " {o}", PQ_PAPEL, NV, 0, 0 },
  { "quem|qual e|eh o|a? ator|atriz? que? faz|interpreta|vive o|a? {r} em|no|na|de|do|da " TIT " {o}", PQ_PAPEL, NV, 0, 0 },
  { "quem faz|interpreta|vive o|a? {r} de|do|da " TIT " {o}", PQ_PAPEL, NV, 0, 0 },
  { "quem e|eh o|a? {r} em|no|na " TIT " {o}", PQ_PAPEL, NV, 0, 1 },
  { "quien hace|interpreta de|a? {r} en {o}", PQ_PAPEL, NV, 0, 0 },
  { "qui joue {r} dans {o}", PQ_PAPEL, NV, 0, 0 },
  { "chi interpreta {r} in {o}", PQ_PAPEL, NV, 0, 0 },
  { "quem faz {o}", PQ_ELENCO, NV, 0, 1 },

  // --- filmografia
  { "quais|que|quantos sao? " ART " outros|outras|melhores? filme|filmes|serie|series|titulos que? o|a? ator|atriz|diretor|diretora? {p} ja? " FAZ, PQ_FILMES, NV, 0, 0 },
  { "em|de que|quais|quantos|qual filme|filmes|serie|series o|a? ator|atriz? {p} ja? " FAZ, PQ_FILMES, NV, 0, 0 },
  { "o que que? mais? o|a? ator|atriz? {p} ja? fez|dirigiu", PQ_FILMES, NV, 0, 1 },
  { "o que eu? ainda? nao vi|assisti ainda? do|da|com|de {p}", PQ_FILMES, NV, 0, 1 },
  { "filmografia " DE " {p}", PQ_FILMES, NV, 0, 0 },
  { "quais|qual|mostra|mostre|me|quero? me|sao|e|ver? " ART " filme|filmes|serie|series mais novo|novos|nova|novas|recente|recentes " DE "|com o|a? ator|atriz|diretor|diretora? {p}", PQ_FILMES, 0, PORD_RECENTE, 0, 1 },
  { "qual|quais e|sao? o|a|os|as? ultimo|ultima|ultimos|ultimas filme|filmes|serie|series " DE "|com o|a? ator|atriz|diretor|diretora? {p}", PQ_FILMES, 0, PORD_RECENTE, 0, 1 },
  { "qual e? o|a? trabalho? mais recente trabalho? " DE " {p}", PQ_FILMES, 0, PORD_RECENTE, 0, 1 },
  { "o|a ultimo|ultima|primeiro|primeira|mais filme|serie|recente " DE " {p}", PQ_FILMES, 0, PORD_RECENTE, 0, 1 },
  { "quais|qual|mostra|mostre|me|quero|sao? me|sao|e|ver? os|as|o|a|todos|todas? os|as? melhor|melhores|top? filme|filmes|serie|series|titulos com|estrelado|estrelados por? o|a? ator|atriz? {p}", PQ_FILMES, NV, 0, 1 },
  { "quais|qual|mostra|mostre|me|quero|sao? me|sao|e|ver? os|as|o|a|todos|todas? os|as? melhor|melhores|top? filme|filmes|serie|series|titulos " DE " o|a? ator|atriz|diretor|diretora {p}", PQ_FILMES, NV, 0, 0 },
  { "quais|qual|mostra|mostre|me|quero|sao? me|sao|e|ver? os|as|o|a|todos|todas? os|as? melhor|melhores|top? filme|filmes|serie|series|titulos " DE "|dirigidos por? {p}", PQ_FILMES, NV, 0, 1 },
  { "what|which movies|films|shows|series has|did|is|was {p} done|made|make|been|star|starred|in|do|act in?", PQ_FILMES, NV, 0, 0 },
  { "best|top|newest|latest|show|list me? movies|films|shows|series|movie|film with|by|of|starring|from {p}", PQ_FILMES, NV, 0, 1 },
  { "movies|films|shows|series with|by|starring {p}", PQ_FILMES, NV, 0, 1 },
  { "{p} movies|films|filmography|shows", PQ_FILMES, NV, 0, 1 },
  { "que|cuales peliculas|series hizo|ha|tiene hecho? {p}", PQ_FILMES, NV, 0, 0 },
  { "peliculas|series de|con|del {p}", PQ_FILMES, NV, 0, 1 },
  { "quels films a fait|tourne {p}", PQ_FILMES, NV, 0, 0 },
  { "films|series avec|de|d' {p}", PQ_FILMES, NV, 0, 1 },
  { "che|quali film ha fatto {p}", PQ_FILMES, NV, 0, 0 },
  { "film|serie con|di {p}", PQ_FILMES, NV, 0, 1 },
  { "filme|serien mit|von {p}", PQ_FILMES, NV, 0, 1 },
  { "quem e|eh|foi o|a? ator|atriz|diretor|diretora {p}", PQ_PESSOA, NV, PFATO_QUEM, 0 },
};

// O que vem antes ou depois da pergunta e nao muda o pedido.
static const char *const ANTES[] = {
  "por favor", "me diz", "me diga", "me fala", "me fale", "diga", "fala", "sabe", "voce sabe", "vc sabe", "queria saber",
  "quero saber", "gostaria de saber", "pode me dizer", "sense", "ei", "oi", "ola", "hey", "e ai", "entao", "please",
  "can you tell me", "tell me", "do you know", "i want to know", "dime", "sabes", "dis moi", "dimmi", "sag mir", NULL };
static const char *const DEPOIS[] = {
  "por favor", "pf", "pfv", "please", "hein", "mesmo", "na tv", "no brasil", "por favor sense", "ta", "ne", "agora", NULL };
// Palavras que, no lugar de uma pessoa, mostram que a frase pede outra coisa.
static const char *const NAO_PESSOA =
  "|terror|comedia|acao|drama|romance|suspense|ficcao|aventura|animacao|guerra|crime|fantasia|faroeste|documentario|"
  "infantil|infantis|familia|natal|halloween|misterio|musical|historia|historicos|epoca|heroi|herois|super-herois|"
  "carros|futebol|esporte|zumbi|zumbis|vampiro|vampiros|cachorro|cachorros|hoje|ontem|ano|anos|decada|netflix|disney|"
  "marvel|dc|hbo|max|prime|anime|animes|oscar|legenda|legendas|dublado|dublados|audio|noite|semana|mes|duas|horas|"
  "minutos|menos|mais|curtos|curto|longos|boa|bom|bons|boas|final|finais|horror|comedy|action|war|christmas|kids|"
  "family|tonight|sad|happy|triste|tristes|feliz|alguma|algum|qualquer|minha|meu|meus|minhas|mim|nos|lancamento|"
  "lancamentos|estreia|sucesso|fatos|reais|dinossauro|dinossauros|espaco|robos|robo|serie|filme|policial|policiais|"
  "investigacao|pessoas|que|quando|nota|notas|qualidade|4k|hd|lista|salvos|miedo|amor|horreur|paura|tribunal|medicos|";
static int temNaoPessoa(const Pal *w, const Cap *c) {
  char k[48];
  for (int i = c->de; i < c->ate; i++) {
    snprintf(k, sizeof k, "|%s|", w[i].s);
    if (strstr(NAO_PESSOA, k) || isdigit((unsigned char)w[i].s[0])) return 1;
  }
  return 0;
}
// Uma obra que e, na verdade, um lugar do app ("onde vejo minha lista").
static int obraDoApp(const Pal *w, const Cap *c) {
  static const char *const P = "|minha|meu|meus|minhas|ajuste|ajustes|configuracao|configuracoes|legenda|legendas|audio|"
                               "salvos|historico|perfil|addon|addons|fonte|fontes|app|nuvio|my|settings|isso|algo|filmes|series|hoje|sofa|";
  char k[48];
  snprintf(k, sizeof k, "|%s|", w[c->de].s);
  if (strstr(P, k)) return 1;
  snprintf(k, sizeof k, "|%s|", w[c->ate - 1].s);
  return c->ate - c->de > 1 ? 0 : strstr(P, k) != NULL;
}

static void trecho(const char *f, const Pal *w, const Cap *c, char *dst, size_t n) {
  size_t z;
  dst[0] = 0;
  if (c->de < 0 || c->ate <= c->de) return;
  z = (size_t)(w[c->ate - 1].fim - w[c->de].ini);
  if (z >= n) z = n - 1;
  while (z && ((unsigned char)f[w[c->de].ini + z] & 0xC0) == 0x80) z--;
  memcpy(dst, f + w[c->de].ini, z);
  dst[z] = 0;
  while (z && (dst[z - 1] == '.' || dst[z - 1] == ' ' || dst[z - 1] == ':')) dst[--z] = 0;
}
static int prefixo(const Pal *w, int i, int n, const char *f) {   // quantas palavras de `f` casam a partir de i
  int k = 0;
  while (*f) {
    const char *b = strchr(f, ' ');
    size_t z = b ? (size_t)(b - f) : strlen(f);
    if (i + k >= n || strlen(w[i + k].s) != z || memcmp(w[i + k].s, f, z)) return 0;
    k++;
    f += z;
    while (*f == ' ') f++;
  }
  return k;
}
static int temPal(const Pal *w, int n, const char *alt) {
  for (int i = 0; i < n; i++) if (umaDe(alt, (int)strlen(alt), w[i].s)) return 1;
  return 0;
}

// "e as series dele?", "so os que nao vi", "e o elenco?": o resto vem da resposta anterior.
static int continuar(const Pal *w, int n, const PecaPedido *a, PecaPedido *o) {
  int dele, i0 = 0;
  static const char *const OBRA[][2] = {
    { "quem|quais sao|e|esta? os|o|no? atores|ator|elenco", "e" }, { "o|os? elenco|atores", "e" }, { "quando volta|sai|estreia o? proximo? episodio?", "d" },
    { "o? proximo episodio?", "d" }, { "quanto falta", "f" }, { "quantas temporadas tem?", "t" }, { "o? melhor episodio", "m" },
    { "onde assistir|assisto|passa|vejo", "o" }, { "quem dirigiu|dirige", "q" }, { "qual? a? ordem", "r" } };
  Cap c[C_N];
  if (!a || !a->quer) return 0;
  while (i0 < n && UM("e|and|y|et", w[i0].s)) i0++;
  if (i0 >= n || n - i0 > 7) return 0;
  dele = temPal(w, n, "dele|dela|deles|delas|desse|dessa|his|her|their");
  *o = *a;
  o->naoVistos = 0;
  if ((a->pessoa[0] && (a->quer == PQ_FILMES || a->quer == PQ_FILEIRA || a->quer == PQ_PESSOA)) || (dele && a->pessoa[0])) {
    int ser = temPal(w, n, "series|serie|shows"), fil = temPal(w, n, "filmes|filme|movies|films");
    int nv = casa("so|apenas|somente|e? os|as|o|a? que eu? ainda? nao vi|assisti ainda?", w, i0, n, c) || casa("only? the? ones|unseen i? haven't? seen?", w, i0, n, c);
    int rec = casa("os|as|o|a? mais recentes|recente|novos|novo", w, i0, n, c) || casa("newest|latest ones|one?", w, i0, n, c);
    int idade = casa("quantos anos tem|ele|ela ele|ela|tem?", w, i0, n, c) || casa("quantos anos ele|ela tem", w, i0, n, c);
    int fila = temPal(w, n, "fileira|row") && temPal(w, n, "crie|cria|faz|faca|monte|create|make");
    int cont = ser || fil || nv || rec;
    if (idade) { o->quer = PQ_PESSOA; o->fato = PFATO_IDADE; return 1; }
    if (fila) { o->quer = PQ_FILEIRA; return 1; }
    if (cont && (dele || nv || rec || n - i0 <= 3)) {
      if (n - i0 > 5 && !dele && !nv) return 0;
      o->quer = PQ_FILMES;
      if (ser != fil) o->midia = ser ? PMID_SERIE : PMID_FILME;
      if (nv) o->naoVistos = 1;
      if (rec) o->ordem = PORD_RECENTE;
      o->fraco = 0;
      return 1;
    }
  }
  if (a->obra[0]) {
    int m = n;
    while (m > i0 + 1 && UM("dela|dele|dessa|desse|serie|filme", w[m - 1].s)) m--;
    for (size_t k = 0; k < sizeof OBRA / sizeof *OBRA; k++) {
      if (!casa(OBRA[k][0], w, i0, m, c)) continue;
      o->fato = 0; o->papel[0] = 0; o->fraco = 0;
      switch (OBRA[k][1][0]) {
        case 'e': o->quer = PQ_ELENCO; break;
        case 'd': o->quer = PQ_DATA; break;
        case 'f': o->quer = PQ_FALTA; break;
        case 't': o->quer = PQ_FALTA; o->fato = PFATO_TEMPORADAS; break;
        case 'm': o->quer = PQ_MELHOR_EP; break;
        case 'o': o->quer = PQ_ONDE; break;
        case 'q': o->quer = PQ_EQUIPE; o->equipe = PEQ_DIRECAO; break;
        default: o->quer = PQ_ORDEM; break;
      }
      return 1;
    }
  }
  return 0;
}

int sensepeca_entender(const char *frase, const PecaPedido *antes, PecaPedido *out) {
  Pal w0[MAXPAL], *w = w0;
  Cap c[C_N];
  int n, k, nv = 0;
  if (!out) return 0;
  memset(out, 0, sizeof *out);
  if (!frase || !frase[0]) return 0;
  n = palavras(frase, w0);
  for (int volta = 1; volta && n > 1;) {
    volta = 0;
    for (int i = 0; ANTES[i]; i++) if ((k = prefixo(w, 0, n, ANTES[i])) && k < n) { w += k; n -= k; volta = 1; break; }
  }
  for (int volta = 1; volta && n > 2;) {
    volta = 0;
    for (int i = 0; DEPOIS[i]; i++) {
      int z = 1;
      for (const char *q = DEPOIS[i]; *q; q++) z += *q == ' ';
      if (z < n && prefixo(w, n - z, n, DEPOIS[i]) == z) { n -= z; volta = 1; break; }
    }
  }
  if (n < 2) return 0;
  if (continuar(w, n, antes, out)) { snprintf(out->frase, sizeof out->frase, "%s", frase); return 1; }
  memset(out, 0, sizeof *out);
  // "… que eu ainda nao vi": sai da frase e fica como filtro.
  for (int i = 1; i + 2 < n && !nv; i++) {
    int e = 0;
    for (e = i + 1; e < n && UM("eu|ainda|nao|vi|assisti|i|haven't|seen", w[e].s); e++) {}
    if (UM("que|i", w[i].s) && e == n && temPal(w + i, n - i, "nao|haven't") && temPal(w + i, n - i, "vi|assisti|seen")) { n = i; nv = 1; }
  }
  for (size_t m = 0; m < sizeof M / sizeof *M; m++) {
    const Molde *g = &M[m];
    for (int i = 0; i < C_N; i++) c[i].de = -1;
    if (!casa(g->m, w, 0, n, c)) continue;
    if (c[C_O].de >= 0 && obraDoApp(w, &c[C_O])) return 0;
    out->quer = g->quer;
    out->fraco = g->fraco;
    out->naoVistos = nv;
    if (g->quer == PQ_EQUIPE) out->equipe = g->extra; else out->fato = g->extra;
    out->ordem = g->ordem;
    out->midia = g->midia;
    if (g->quer == PQ_FILMES || g->quer == PQ_FILEIRA) {
      int fim = c[C_P].de >= 0 ? c[C_P].de : n;
      int s = temPal(w, fim, "serie|series|shows|serien"), f = temPal(w, fim, "filme|filmes|movies|movie|films|film|peliculas|filmen");
      if (c[C_P].de == 0) { s = temPal(w + c[C_P].ate, n - c[C_P].ate, "shows"); f = !s; }
      if (s != f) out->midia = s ? PMID_SERIE : PMID_FILME;
      if (temPal(w, fim, "primeiro|primeira")) out->ordem = PORD_ANTIGO;
      if (temPal(w, fim, "newest|latest")) out->ordem = PORD_RECENTE;
      // "Tom Hanks e Meg Ryan": duas pessoas.
      if (c[C_P].de >= 0)
        for (int i = c[C_P].de + 1; i + 1 < c[C_P].ate; i++)
          if (UM("e|and|y|et|und|com|with", w[i].s)) {
            c[C_Q].de = i + 1; c[C_Q].ate = c[C_P].ate; c[C_P].ate = i;
            if (c[C_Q].ate - c[C_Q].de > 1 && UM("a|o", w[c[C_Q].de].s)) c[C_Q].de++;
            break;
          }
    }
    if (c[C_P].de >= 0) {
      if (temNaoPessoa(w, &c[C_P]) || c[C_P].ate - c[C_P].de > 5) { memset(out, 0, sizeof *out); return 0; }
      if (c[C_P].ate - c[C_P].de > 1 && UM("o|a|the", w[c[C_P].de].s)) c[C_P].de++;
    }
    trecho(frase, w, &c[C_O], out->obra, sizeof out->obra);
    trecho(frase, w, &c[C_P], out->pessoa, sizeof out->pessoa);
    trecho(frase, w, &c[C_Q], out->pessoa2, sizeof out->pessoa2);
    trecho(frase, w, &c[C_R], out->papel, sizeof out->papel);
    snprintf(out->frase, sizeof out->frase, "%s", frase);
    if (!out->obra[0] && !out->pessoa[0]) { memset(out, 0, sizeof *out); return 0; }
    return 1;
  }
  return 0;
}
