// A ordem do audio automatico: ver audioescolha.h. Codigo puro mais uma
// lembranca da sessao; o disco e de audiomemoria.c, ligado por app.c
// (audioesc_definir_memoria). Sem rede, sem tela.
#include "audioescolha.h"
#include "audioinfo.h"
#include "linguas.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

// Implemented by ajustes-pro; weak on ELF/Apple so standalone audio tests link cleanly.
#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
extern int ajustes_bitstream_codec(int codec) __attribute__((weak_import));
#elif (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
extern int ajustes_bitstream_codec(int codec) __attribute__((weak));
#else
extern int ajustes_bitstream_codec(int codec);
#endif

static int bsOverride[3] = { -1, -1, -1 };

static char chaveAtual[96];
static AudioLembrada lembrada;
static int temLembrada;
static char fonteBinge[sizeof lembrada.binge];
static const AudioLembrada *(*memLer)(const char *);
static void (*memGravar)(const char *, const AudioLembrada *);

void audioesc_fonte_binge(const char *binge) {
  snprintf(fonteBinge, sizeof fonteBinge, "%s", binge ? binge : "");
}
void audioesc_definir_memoria(const AudioLembrada *(*ler)(const char *),
                              void (*gravar)(const char *, const AudioLembrada *)) {
  memLer = ler; memGravar = gravar;
}
static const char *bingeAtual(void) { return fonteBinge; }

const char *audioesc_origem_nome(int o) {
  switch (o) {
    case AUDIOESC_LEMBRADA: return "picked by hand for this title";
    case AUDIOESC_PREF1:    return "preferred language";
    case AUDIOESC_PREF2:    return "second language";
    case AUDIOESC_ORIGINAL: return "original language";
    case AUDIOESC_ESTEREO:  return "night mode: stereo track of the same language";
    default:                return "no rule";
  }
}

int audioesc_dts_truehd(const char *codec, const char *rotulo) {
  char s[128];
  size_t i;
  snprintf(s, sizeof s, " %s %s ", codec ? codec : "", rotulo ? rotulo : "");
  for (i = 0; s[i]; i++) s[i] = (char)tolower((unsigned char)s[i]);
  return strstr(s, "dts") || strstr(s, " dca") || strstr(s, "truehd") || strstr(s, "true-hd") ||
         strstr(s, "a_mlp") || strstr(s, " mlp");
}

void audioesc_titulo(const char *chave) {
  const char *c = chave ? chave : "";
  if (!strcmp(c, chaveAtual)) return;
  if (temLembrada) {
    printf("[audio] outro titulo: a faixa escolhida a mao no anterior nao vale aqui\n");
    fflush(stdout);
  }
  snprintf(chaveAtual, sizeof chaveAtual, "%s", c);
  temLembrada = 0;
  memset(&lembrada, 0, sizeof lembrada);
  // A ESCOLHA GRAVADA DESTE TITULO (o anime aberto amanha, depois de fechar o
  // app ou de passar por outro titulo): a mesma ordem, primeiro passo.
  if (c[0] && memLer) {
    const AudioLembrada *m = memLer(c);
    if (m) {
      lembrada = *m;
      temLembrada = 1;
      printf("[audio] escolha a mao gravada deste titulo: %s (%s)%s\n",
             lembrada.idioma[0] ? lembrada.idioma : "?", lembrada.rotulo,
             lembrada.binge[0] ? ", com bingeGroup" : "");
      fflush(stdout);
    }
  }
}

void audioesc_soltar(void) {
  chaveAtual[0] = 0;
  temLembrada = 0;
  memset(&lembrada, 0, sizeof lembrada);
}

void audioesc_lembrar_faixa(const char *idioma, const char *codec, const char *rotulo, int canais,
                            int numero) {
  memset(&lembrada, 0, sizeof lembrada);
  snprintf(lembrada.idioma, sizeof lembrada.idioma, "%s", idioma ? idioma : "");
  snprintf(lembrada.codec, sizeof lembrada.codec, "%s", codec ? codec : "");
  snprintf(lembrada.rotulo, sizeof lembrada.rotulo, "%s", rotulo ? rotulo : "");
  lembrada.canais = canais;
  lembrada.numero = numero;
  // Sem numero conhecido nao ha faixa exata: o bingeGroup nao serviria.
  if (numero >= 0) snprintf(lembrada.binge, sizeof lembrada.binge, "%s", bingeAtual());
  temLembrada = 1;
  printf("[audio] escolha a mao lembrada neste titulo: %s (%s)\n",
         lembrada.idioma[0] ? lembrada.idioma : "?", lembrada.rotulo);
  fflush(stdout);
  if (chaveAtual[0] && memGravar) memGravar(chaveAtual, &lembrada);
}
void audioesc_lembrar(const char *idioma, const char *codec, const char *rotulo, int canais) {
  audioesc_lembrar_faixa(idioma, codec, rotulo, canais, -1);
}
int audioesc_tem_lembrada(void) { return temLembrada; }
const AudioLembrada *audioesc_lembrada(void) { return temLembrada ? &lembrada : NULL; }

static int mesmoCodec(const char *a, const char *b) {
  const char *x = audioinfo_codec(a ? a : ""), *y = audioinfo_codec(b ? b : "");
  return x[0] && y[0] && !strcmp(x, y);
}

// Quanto a candidata parece a lembrada: 0 nao e ela.
// Compatibilidade com a primeira versão do formato de perfil
// Memory keeps 47 label bytes; converter rows carry the full file title.
// Os arquivos antigos paravam em 47 bytes. As gravações novas guardam
// até 111, como o player. Nos dois limites pode faltar o fim do nome.
static int rotuloPodeSerPrefixo(size_t n) {
  return n == 47 || n >= sizeof ((AudioLembrada *)0)->rotulo - 1;
}
static int mesmoRotulo(const char *c, const char *m) {
  size_t n = strlen(m);
  return c && m[0] && (rotuloPodeSerPrefixo(n) ? !strncmp(c, m, n) : !strcmp(c, m));
}
static int parecenca(const AudioCand *c, const AudioLembrada *m) {
  int p = 0, rot = mesmoRotulo(c->rotulo, m->rotulo);
  int cod = mesmoCodec(c->codec, m->codec), ch = c->canais > 0 && c->canais == m->canais;
  if (m->idioma[0]) {
    if (!c->idioma || !c->idioma[0]) return rot ? 4 : 0;
    if (!ling_casa(c->idioma, m->idioma) || !ling_casa(m->idioma, c->idioma)) return 0;
    p = 1;
  } else if (!rot && !(cod && ch)) return 0;
  return p + (rot ? 4 : 0) + (cod ? 2 : 0) + (ch ? 1 : 0);
}

// Um comentário explícito desempata só a escolha automática. "Director's
// cut" e audiodescrição não são comentários. Não inferir pelo número de canais.
static int comentario(const char *nome) {
  static const char sep[] = " \t\r\n._-+,:;/\\()[]{}|\"'";
  static const char *const termos[] = {
    "commentary", "commentaries", "comentario", "comentarios",
    "coment\xc3\xa1rio", "coment\xc3\xa1rios", "coment\xc3\x81rio", "coment\xc3\x81rios",
    "commentaire", "commentaires"
  };
  static const char *const negacoes[] = { "sem", "no", "non", "without", "sin", "sans" };
  int negado = 0;
  if (!nome) return 0;
  while (*nome) {
    nome += strspn(nome, sep);
    size_t n = strcspn(nome, sep);
    if (!n) break;
    if (!negado && (*nome == 'c' || *nome == 'C')) {
      for (size_t i = 0; i < sizeof termos / sizeof *termos; ++i)
        if (n == strlen(termos[i]) && !strncasecmp(nome, termos[i], n)) return 1;
    }
    negado = 0;
    for (size_t i = 0; i < sizeof negacoes / sizeof *negacoes; ++i)
      if (n == strlen(negacoes[i]) && !strncasecmp(nome, negacoes[i], n)) { negado = 1; break; }
    nome += n;
  }
  return 0;
}

/* Preferencia regional (#777): entre faixas do mesmo idioma, ling_afinidade
 * separa es-419 de es-ES (e pt-BR de pt-PT). A variante so DESEMPATA dentro
 * do idioma: a familia toda continua casando — sem a etiqueta exata, a familia
 * do idioma principal vence qualquer preferencia secundaria (F48-r2). E sem
 * variante na preferencia ("en", "pt") nao ha o que desempatar: empate geral,
 * vale a ordem da lista, como sempre foi. */
static int noIdioma(const AudioCand *c, int n, const char *pref) {
  int i, melhor = -1, nota = 0, dtsMelhor = -1, dtsNota = 0, a;
  int regional = ling_prefere_regional(pref);
  int regiaoPref = regional ? ling_regiao_pref(pref) : 0;
  for (i = 0; i < n; i++) {
    if (!c[i].pode || !c[i].idioma || !c[i].idioma[0] || !ling_casa(c[i].idioma, pref)) continue;
    a = regional ? ling_afinidade(c[i].idioma, pref) : 1;
    /* #777: etiqueta generica nao separa a regiao — o NOME da faixa desempata
     * ("Latino" x "Castellano"). Escala x4: a regiao certa no nome fica acima
     * da familia sem pista e abaixo da etiqueta exata; nome contraditorio
     * fica abaixo de quem nao diz nada; a etiqueta da regiao errada continua
     * no fundo — a etiqueta e autoridade, o nome so refine a generica. */
    if (regional && a == 2 && regiaoPref) {
      /* So a familia pedida responde: pista de outra familia nem ajuda nem
       * contradiz ("Brasil" em faixa spa nao diz nada de es-419 x es-ES), e
       * pistas misturadas guardam o que cada familia disser ("Latino /
       * Portugal" e latina para o espanhol e portuguesa para o portugues).
       * Conflito dentro da familia ja saiu neutro de ling_regioes_rotulo. */
      int famMask = (regiaoPref == 'l' || regiaoPref == 'c') ? (LING_REG_LATAM | LING_REG_CAST)
                                                             : (LING_REG_BR | LING_REG_PT);
      int prefBit = (regiaoPref == 'l') ? LING_REG_LATAM : (regiaoPref == 'c') ? LING_REG_CAST
                    : (regiaoPref == 'b') ? LING_REG_BR : LING_REG_PT;
      int r = ling_regioes_rotulo(c[i].rotulo) & famMask;
      a = a * 4 + ((r & prefBit) ? 2 : r ? 0 : 1);
    } else if (regional) {
      a = a * 4;
    }
    // A região mantém a ordem. Só um ponto separa as duas faixas empatadas.
    a = 2 * a + !comentario(c[i].rotulo);
    if (!c[i].dts) {
      if (a > nota) { nota = a; melhor = i; }
    } else if (a > dtsNota) {
      dtsNota = a; dtsMelhor = i;
    }
  }
  if (melhor >= 0) return melhor;
  return dtsMelhor;
}

// Mesmo grupo, mesmo idioma e mesmo formato, mas o arquivo pode ter trocado
// a ordem do som principal e do comentario. Mudar o numero so se a faixa
// antiga ganhou outro nome e ha UM destino com a assinatura completa.
static int faixaReordenada(const AudioCand *c, int n, const AudioLembrada *m, int atual) {
  const AudioCand *a = &c[atual];
  int destino = -1;
  if (!m->rotulo[0] || rotuloPodeSerPrefixo(strlen(m->rotulo)) ||
      !a->rotulo || !a->rotulo[0] || mesmoRotulo(a->rotulo, m->rotulo) ||
      !m->idioma[0] || !a->idioma || strcasecmp(a->idioma, m->idioma) ||
      m->canais <= 0 || a->canais != m->canais || !mesmoCodec(a->codec, m->codec)) return atual;
  for (int j = 0; j < n; j++) {
    if (!c[j].pode || c[j].numero < 0 || c[j].numero == m->numero ||
        !mesmoRotulo(c[j].rotulo, m->rotulo) || !c[j].idioma ||
        strcasecmp(c[j].idioma, m->idioma) || c[j].canais != m->canais ||
        !mesmoCodec(c[j].codec, m->codec)) continue;
    if (destino >= 0) return atual;
    destino = j;
  }
  return destino >= 0 ? destino : atual;
}

// A MESMA RELEASE: o bingeGroup e a declaracao do addon de que estes episodios
// saem do mesmo lugar, com o mesmo arranjo de faixas. Ali a faixa de mesmo
// numero e a que a pessoa escolheu, mesmo quando duas tem o mesmo idioma e
// rotulo (dublagem e comentario, "Japanese 2.0" duas vezes). O idioma ainda
// confere quando os dois lados tem etiqueta: um arranjo que mudou no meio da
// temporada cai para a parecenca, nunca para a faixa errada.
static int faixaExata(const AudioCand *c, int n, const AudioLembrada *m, const char *binge) {
  int i;
  if (!m || m->numero < 0 || !m->binge[0] || !binge || strcmp(binge, m->binge)) return -1;
  for (i = 0; i < n; i++) {
    if (!c[i].pode || c[i].numero != m->numero) continue;
    if (m->idioma[0] && c[i].idioma && c[i].idioma[0] &&
        (!ling_casa(c[i].idioma, m->idioma) || !ling_casa(m->idioma, c[i].idioma))) return -1;
    if (m->codec[0] && c[i].codec && c[i].codec[0] &&
        audioinfo_codec(m->codec)[0] && audioinfo_codec(c[i].codec)[0] &&
        !mesmoCodec(c[i].codec, m->codec)) return -1;
    if (m->canais > 0 && c[i].canais > 0 && c[i].canais != m->canais) return -1;
    return faixaReordenada(c, n, m, i);
  }
  return -1;
}

int audioesc_escolher_com(const AudioCand *c, int n, const AudioLembrada *m,
                          const char *pref1, const char *pref2, const char *original, int *origem) {
  return audioesc_escolher_binge(c, n, m, NULL, pref1, pref2, original, origem);
}

int audioesc_escolher_binge(const AudioCand *c, int n, const AudioLembrada *m, const char *binge,
                            const char *pref1, const char *pref2, const char *original, int *origem) {
  const char *prefs[3] = { pref1, pref2, original };
  static const int ORIG[3] = { AUDIOESC_PREF1, AUDIOESC_PREF2, AUDIOESC_ORIGINAL };
  int i, k, j;
  if (origem) *origem = AUDIOESC_NADA;
  if (!c || n < 1) return -1;
  if ((i = faixaExata(c, n, m, binge)) >= 0) {
    if (origem) *origem = AUDIOESC_LEMBRADA;
    return i;
  }
  if (m) {
    int melhor = -1, nota = 0;
    for (i = 0; i < n; i++) {
      int p = c[i].pode ? parecenca(&c[i], m) : 0;
      if (p > nota) { nota = p; melhor = i; }
    }
    if (melhor >= 0) { if (origem) *origem = AUDIOESC_LEMBRADA; return melhor; }
  }
  for (k = 0; k < 3; k++) {
    const char *p = prefs[k];
    int repetida = 0;
    if (!p || !p[0] || !strcmp(p, "none")) continue;
    for (j = 0; j < k; j++) if (prefs[j] && prefs[j][0] && ling_casa(p, prefs[j]) && ling_casa(prefs[j], p)) repetida = 1;
    if (repetida) continue;
    if ((i = noIdioma(c, n, p)) >= 0) { if (origem) *origem = ORIG[k]; return i; }
  }
  return -1;
}

static int preferirEstereo;
void audioesc_preferir_estereo(int ligado) { preferirEstereo = ligado ? 1 : 0; }

// Comentario do diretor e audiodescricao tambem sao estereo: nao servem.
static int extra(const char *rotulo) {
  static const char *const P[] = { "comment", "coment", "descri", "director", "diretor",
                                   "audiodescri", "audio desc", "narra", "visually impaired" };
  char b[96];
  size_t i;
  if (!rotulo) return 0;
  for (i = 0; i + 1 < sizeof b && rotulo[i]; i++) b[i] = (char)tolower((unsigned char)rotulo[i]);
  b[i] = 0;
  for (i = 0; i < sizeof P / sizeof *P; i++) if (strstr(b, P[i])) return 1;
  return 0;
}

int audioesc_estereo(const AudioCand *c, int n, int escolhida, int origem) {
  const char *id;
  int i, exata;
  if (!c || escolhida < 0 || escolhida >= n || origem == AUDIOESC_LEMBRADA) return escolhida;
  if (c[escolhida].canais >= 1 && c[escolhida].canais <= 2) return escolhida;
  id = c[escolhida].idioma;
  if (!id || !id[0]) return escolhida;
  // Exact tag first; a regional dub never falls back to another region for
  // the tags ling_prefere_regional knows (pt-*, es-*): en-US still goes en-GB.
  for (exata = 1; exata >= 0; exata--) for (i = 0; i < n; i++) {
    if (i == escolhida || !c[i].pode || c[i].dts || c[i].canais < 1 || c[i].canais > 2) continue;
    if (!c[i].idioma || !c[i].idioma[0] || !ling_casa(c[i].idioma, id) || !ling_casa(id, c[i].idioma)) continue;
    if (exata && strcasecmp(c[i].idioma, id)) continue;
    if (!exata && ling_prefere_regional(id) && ling_prefere_regional(c[i].idioma) &&
        strcasecmp(c[i].idioma, id) != 0)
      continue;
    if (extra(c[i].rotulo)) continue;
    return i;
  }
  return escolhida;
}

int audioesc_escolher(const AudioCand *c, int n, int *origem) {
  int o = AUDIOESC_NADA;
  int k = audioesc_escolher_binge(c, n, temLembrada ? &lembrada : NULL, bingeAtual(),
                                  ling_audio_preferido(), ling_prefere_original()?ling_audio():ling_audio2(),
                                  ling_prefere_original()?ling_audio2():ling_original(), &o);
  if (preferirEstereo) {
    int e = audioesc_estereo(c, n, k, o);
    if (e != k) { k = e; o = AUDIOESC_ESTEREO; }
  }
  if (origem) *origem = o;
  return k;
}

void audioesc_bitstream_definir(int bsCodec, int permitido) {
  if (bsCodec < 0 || bsCodec >= 3) return;
  bsOverride[bsCodec] = permitido < 0 ? -1 : (permitido ? 1 : 0);
}

int audioesc_bitstream_permitido(const char *codec, const char *rotulo) {
  int bs = audioinfo_bitstream_codec(codec, rotulo);
  if (bs < 0 || bs >= 3) return 1;
  if (bsOverride[bs] >= 0) return bsOverride[bs];
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
  { int (*fn)(int) = ajustes_bitstream_codec;
    if (fn) return fn(bs) ? 1 : 0; }
  return 1;
#else
  return ajustes_bitstream_codec(bs) ? 1 : 0;
#endif
}

int audioesc_negociar_superficie(int passthrough, const char *codec, const char *rotulo,
                                 int canais, int atmos, int matCapaz) {
  int permit = audioesc_bitstream_permitido(codec, rotulo);
  return audioinfo_superficie(passthrough, codec, rotulo, canais, atmos, matCapaz, permit);
}
