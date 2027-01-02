// GUARDA DO VOCABULARIO DE ANIMACAO (diagnostico "animacoes v2.0.8 x 2.1", P2+P4).
//
// Uma animacao que anda uma FRACAO FIXA por quadro (`x += (alvo - x) * .35f`)
// roda a velocidade que o monitor mandar: a 60 fps ela leva ~117 ms, a 120 Hz
// 58 ms e a ~1000 fps (previa de Mac sem vsync) 7 ms — vira snap. As primitivas
// de anim.h (anim_mola, anim_mola2, anim_rampa) sao funcao de `dt` e assentam no
// mesmo tempo em qualquer taxa; este teste prende isso e varre src/ para que
// nada volte ao passo fixo.
//
//   (a) invariancia a FPS: t95 igual a 60, 120 e 1000 fps (+-5% e 1 passo de
//       60 fps) para as primitivas e para as constantes dos passos convertidos;
//       o passo fixo por quadro FALHA no mesmo criterio (controle negativo).
//   (b) politica reduzida: mola, mola2 e rampa assentam em UM passo, sem passar.
//   (c) lint estatico de src/: sem fracao fixa por quadro sem dt, sem token de
//       uma ordem na primitiva de outra, dt de alta resolucao em detmais/aovivoui.
//
// Uso: anim_vocabulario [raiz-src]   (padrao: src). Sem SDL, sem janela, sem rede.
#include <assert.h>
#include <ctype.h>
#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "anim.h"
#include "animdt.h"

static int falhas, passou;
#define CHECK(c, ...) do { if (c) passou++; else { printf("FALHA: " __VA_ARGS__); printf("\n"); falhas++; } } while (0)

#define FPS_N 3
static const double fpsLista[FPS_N] = { 60.0, 120.0, 1000.0 };
#define T95 0.95

static double tAssenta(double antes, double depois, double passo, long n) {
  double f = depois > antes ? (T95 - antes) / (depois - antes) : 1.0;
  return (double)(n - 1) * passo + passo * f;
}

static double t95Mola(double fps, float k) {
  float dt = (float)(1.0 / fps), x = 0.0f;
  for (long n = 1; n < (long)(fps * 10.0); n++) {
    float antes = x;
    x = anim_mola(x, 1.0f, dt, k);
    if (x >= T95) return tAssenta(antes, x, dt, n);
  }
  return 1e9;
}
static double t95Mola2(double fps, float w) {
  float dt = (float)(1.0 / fps), x = 0.0f, v = 0.0f;
  for (long n = 1; n < (long)(fps * 10.0); n++) {
    float antes = x;
    x = anim_mola2(&v, x, 1.0f, dt, w);
    if (x >= T95) return tAssenta(antes, x, dt, n);
  }
  return 1e9;
}
static double t95Rampa(double fps, float ms) {
  float dt = (float)(1.0 / fps), p = 0.0f;
  for (long n = 1; n < (long)(fps * 10.0); n++) {
    float antes = p;
    p = anim_rampa(p, 1.0f, dt, ms);
    if (p >= T95) return tAssenta(antes, p, dt, n);
  }
  return 1e9;
}
// O que o codigo antigo fazia: fracao `c` do que falta, a cada QUADRO.
static double t95Fracao(double fps, double c) {
  double dt = 1.0 / fps, x = 0.0;
  for (long n = 1; n < (long)(fps * 10.0); n++) {
    double antes = x;
    x += (1.0 - x) * c;
    if (x >= T95) return tAssenta(antes, x, dt, n);
  }
  return 1e9;
}

static int invariante(const char *nome, double (*t95)(double, double), double param) {
  double t60 = t95(60.0, param), tol = 0.05 * t60 + 1.0 / 60.0;
  int ok = 1;
  for (int i = 1; i < FPS_N; i++) {
    double t = t95(fpsLista[i], param);
    int bom = fabs(t - t60) <= tol;
    printf("  %-34s %6.0f fps: t95=%7.2f ms (60 fps: %7.2f, tol %5.2f) %s\n", nome, fpsLista[i], t * 1000.0,
           t60 * 1000.0, tol * 1000.0, bom ? "ok" : "FORA");
    if (!bom) ok = 0;
  }
  return ok;
}
static double adMola(double fps, double k) { return t95Mola(fps, (float)k); }
static double adMola2(double fps, double w) { return t95Mola2(fps, (float)w); }
static double adRampa(double fps, double ms) { return t95Rampa(fps, (float)ms); }
static double adFracao(double fps, double c) { return t95Fracao(fps, c); }

static void testeInvariancia(void) {
  printf("[a] invariancia a FPS (t95 a 60/120/1000 fps)\n");
  anim_politica_reduzida = 0;
  CHECK(invariante("anim_mola K=25 (foco)", adMola, 25.0), "anim_mola K=25 depende de fps");
  CHECK(invariante("anim_mola2 w=11.5 (rolagem)", adMola2, 11.5), "anim_mola2 w=11.5 depende de fps");
  CHECK(invariante("anim_rampa 180 ms", adRampa, 180.0), "anim_rampa depende de fps");
  // Passos convertidos de fracao fixa: taxa = -ln(1-c) * 60 (curva igual a 60 fps).
  static const struct { const char *onde; double c; double k; } conv[] = {
    { "detail_rolagem.inc rolagemTempDesl .35 -> NV_MOLA_FOCO", 0.35, NV_MOTION_FOCUS_K },
    { "guia.c gpRol .35 -> NV_MOLA_FOCO", 0.35, NV_MOTION_FOCUS_K },
    { "ctxmenu.c opsScroll .28 -> 19.7", 0.28, 19.7 },
    { "ctxmenu.c infoH .22 -> 14.9", 0.22, 14.9 },
    { "avisos.c rol .25 -> 17.3", 0.25, 17.3 },
    { "ilha.c atvBarraA .14 -> 9.05", 0.14, 9.05 },
  };
  for (size_t i = 0; i < sizeof conv / sizeof conv[0]; i++) {
    CHECK(invariante(conv[i].onde, adMola, conv[i].k), "%s depende de fps", conv[i].onde);
    double antigo = t95Fracao(60.0, conv[i].c), novo = t95Mola(60.0, (float)conv[i].k);
    CHECK(fabs(novo - antigo) <= 0.05 * antigo, "%s: a 60 fps mudou de %.1f para %.1f ms", conv[i].onde,
          antigo * 1000.0, novo * 1000.0);
  }
  int fixoFalha = 0;
  printf("  controle negativo: fracao fixa por quadro (deve FALHAR o mesmo criterio)\n");
  fixoFalha = !invariante("fracao .35 por quadro", adFracao, 0.35);
  CHECK(fixoFalha, "a fracao fixa .35 passou no criterio de invariancia: o teste nao detecta o defeito");
  fixoFalha = !invariante("fracao .28 por quadro", adFracao, 0.28);
  CHECK(fixoFalha, "a fracao fixa .28 passou no criterio de invariancia: o teste nao detecta o defeito");
}

static void testeReduzida(void) {
  printf("[b] politica reduzida: assenta em 1 passo, sem overshoot\n");
  float v = 3.0f;
  anim_politica_reduzida = 1;
  for (int i = 0; i < FPS_N; i++) {
    float dt = (float)(1.0 / fpsLista[i]);
    CHECK(anim_mola(0.0f, 100.0f, dt, 25.0f) == 100.0f, "anim_mola nao foi direto ao alvo a %.0f fps", fpsLista[i]);
    CHECK(anim_mola(100.0f, 0.0f, dt, 25.0f) == 0.0f, "anim_mola (descida) nao foi direto ao alvo");
    v = 3.0f;
    CHECK(anim_mola2(&v, 0.0f, 100.0f, dt, 11.5f) == 100.0f && v == 0.0f, "anim_mola2 nao foi direto ao alvo a %.0f fps", fpsLista[i]);
    v = -3.0f;
    CHECK(anim_mola2(&v, 100.0f, 0.0f, dt, 11.5f) == 0.0f && v == 0.0f, "anim_mola2 (descida) nao foi direto ao alvo");
    CHECK(anim_rampa(0.0f, 1.0f, dt, 180.0f) == 1.0f, "anim_rampa nao foi direto ao alvo");
  }
  anim_politica_reduzida = 0;
  float x = 0.0f, vel = 0.0f, maior = 0.0f;
  for (int i = 0; i < 2000; i++) {
    x = anim_mola2(&vel, x, 1.0f, 1.0f / 120.0f, 11.5f);
    if (x > maior) maior = x;
  }
  CHECK(maior <= 1.0f, "anim_mola2 passou do alvo (%.6f)", maior);
}

// ---------------------------------------------------------------- lint -----
typedef struct { char *s; size_t n; } Texto;

static int lerArquivo(const char *caminho, Texto *t) {
  FILE *f = fopen(caminho, "rb");
  if (!f) return 0;
  if (fseek(f, 0, SEEK_END)) { fclose(f); return 0; }
  long n = ftell(f);
  if (n < 0 || fseek(f, 0, SEEK_SET)) { fclose(f); return 0; }
  t->s = (char *)malloc((size_t)n + 1);
  if (!t->s) { fclose(f); return 0; }
  t->n = fread(t->s, 1, (size_t)n, f);
  t->s[t->n] = 0;
  fclose(f);
  return 1;
}

// Troca comentarios e literais de string/char por espaco (mantem as quebras de
// linha para a numeracao): o que sobra e codigo.
static void limpar(char *s, size_t n) {
  enum { COD, LIN, BLO, STR, CHR } e = COD;
  for (size_t i = 0; i < n; i++) {
    char c = s[i], p = i + 1 < n ? s[i + 1] : 0;
    switch (e) {
      case COD:
        if (c == '/' && p == '/') { e = LIN; s[i] = s[i + 1] = ' '; i++; }
        else if (c == '/' && p == '*') { e = BLO; s[i] = s[i + 1] = ' '; i++; }
        else if (c == '"') { e = STR; s[i] = ' '; }
        else if (c == '\'') { e = CHR; s[i] = ' '; }
        break;
      case LIN: if (c == '\n') e = COD; else s[i] = ' '; break;
      case BLO:
        if (c == '*' && p == '/') { e = COD; s[i] = s[i + 1] = ' '; i++; }
        else if (c != '\n') s[i] = ' ';
        break;
      case STR:
        if (c == '\\') { s[i] = ' '; if (i + 1 < n && s[i + 1] != '\n') s[++i] = ' '; }
        else if (c == '"') { e = COD; s[i] = ' '; }
        else if (c != '\n') s[i] = ' ';
        break;
      case CHR:
        if (c == '\\') { s[i] = ' '; if (i + 1 < n && s[i + 1] != '\n') s[++i] = ' '; }
        else if (c == '\'') { e = COD; s[i] = ' '; }
        else if (c != '\n') s[i] = ' ';
        break;
    }
  }
}

static int linhaDe(const char *s, size_t pos) {
  int l = 1;
  for (size_t i = 0; i < pos; i++) if (s[i] == '\n') l++;
  return l;
}
static size_t fechaParen(const char *s, size_t abre) {
  int nivel = 0;
  for (size_t i = abre; s[i]; i++) {
    if (s[i] == '(') nivel++;
    else if (s[i] == ')' && --nivel == 0) return i;
  }
  return abre;
}
static size_t pulaEsp(const char *s, size_t i) { while (s[i] && isspace((unsigned char)s[i])) i++; return i; }
static int identCh(char c) { return isalnum((unsigned char)c) || c == '_'; }

// Constante de ponto flutuante com ponto decimal em s[i..] (parenteses opcionais).
static int literalFracao(const char *s, size_t i, double *valor) {
  i = pulaEsp(s, i);
  while (s[i] == '(') i = pulaEsp(s, i + 1);
  if (!(isdigit((unsigned char)s[i]) || s[i] == '.')) return 0;
  char *fim;
  double v = strtod(s + i, &fim);
  if (fim == s + i || !memchr(s + i, '.', (size_t)(fim - (s + i)))) return 0;
  if (*fim == 'f' || *fim == 'F') fim++;
  if (identCh(*fim)) return 0;
  *valor = v;
  return 1;
}
static int contem(const char *s, size_t a, size_t b, const char *agulha) {
  size_t m = strlen(agulha);
  for (size_t i = a; i + m <= b; i++) if (!strncmp(s + i, agulha, m)) return 1;
  return 0;
}

// Fracoes fixas por quadro que NAO sao animacao: media movel de periodo de
// quadro e mistura estatica de cor (nao dependem do tempo percebido).
static const char *const permitidoFracao[] = {
  "swapint.h",      // EMA do periodo de swap, uma amostra por quadro medido
  "pessoas.c",      // clareia o avatar para branco (cor estatica)
  "recomenda.c",    // idem
};
static int permitidaFracao(const char *caminho) {
  for (size_t i = 0; i < sizeof permitidoFracao / sizeof permitidoFracao[0]; i++) {
    size_t m = strlen(permitidoFracao[i]), n = strlen(caminho);
    if (n >= m && !strcmp(caminho + n - m, permitidoFracao[i]) && (n == m || caminho[n - m - 1] == '/')) return 1;
  }
  return 0;
}

static int achados;
static int silencio;

static void relata(const char *caminho, const Texto *t, size_t pos, const char *msg) {
  if (!silencio) printf("  LINT %s:%d: %s\n", caminho, linhaDe(t->s, pos), msg);
  achados++;
}

// Identificador INTEIRO `palavra` em s[a..b): `width` nao contem o token `dt`.
static int temToken(const char *s, size_t a, size_t b, const char *palavra) {
  size_t m = strlen(palavra);
  for (size_t i = a; i + m <= b; i++) {
    if (strncmp(s + i, palavra, m)) continue;
    if (i > a && identCh(s[i - 1]) && identCh(palavra[0])) continue;
    if (i + m < b && identCh(s[i + m]) && identCh(palavra[m - 1])) continue;
    return 1;
  }
  return 0;
}
// Constante de ponto flutuante logo ANTES de um `*` que antecede s[abre] (forma `0.14f * (a - x)`).
static int literalAntes(const char *s, size_t abre, size_t piso, double *valor) {
  size_t i = abre;
  while (i > piso && isspace((unsigned char)s[i - 1])) i--;
  if (i == piso || s[i - 1] != '*') return 0;
  i--;
  while (i > piso && isspace((unsigned char)s[i - 1])) i--;
  size_t fim = i;
  while (i > piso && (isdigit((unsigned char)s[i - 1]) || s[i - 1] == '.' || s[i - 1] == 'f' || s[i - 1] == 'F')) i--;
  if (i == fim || (i > piso && identCh(s[i - 1]))) return 0;
  char tmp[48];
  size_t n = fim - i;
  if (n >= sizeof tmp) return 0;
  memcpy(tmp, s + i, n);
  tmp[n] = 0;
  if (!strchr(tmp, '.')) return 0;
  *valor = strtod(tmp, NULL);
  return 1;
}
// `-` binario (subtracao) dentro de s[abre+1..fecha)?
static int temSubtracao(const char *s, size_t abre, size_t fecha) {
  for (size_t i = abre + 1; i < fecha; i++) {
    if (s[i] != '-' || s[i + 1] == '>' || s[i + 1] == '=' || s[i - 1] == '-') continue;
    size_t q = i;
    while (q > abre + 1 && isspace((unsigned char)s[q - 1])) q--;
    if (q > abre + 1 && (identCh(s[q - 1]) || s[q - 1] == ')' || s[q - 1] == ']' || s[q - 1] == '.')) return 1;
  }
  return 0;
}

// Uma instrucao [a, b): `L = ... (alvo - L) * 0.NNf ...`, `L += (alvo - L) * 0.NNf`,
// ternario (`L = cond ? alvo : L + (alvo - L) * 0.NNf`) ou `0.NNf * (alvo - L)`,
// sem `dt`, `expf` nem anim_mola*. O `L` (lado esquerdo) tem de reaparecer dentro
// do parentese da diferenca: e isso que separa animacao de layout.
static void lintInstrucao(const char *caminho, const Texto *t, size_t a, size_t b) {
  const char *s = t->s;
  int profundidade = 0;
  size_t igual = b;
  for (size_t k = a; k < b; k++) {
    char c = s[k];
    if (c == '(' || c == '[') profundidade++;
    else if (c == ')' || c == ']') profundidade--;
    else if (c == '=' && profundidade == 0 && s[k + 1] != '=' && k > a && !strchr("=!<>", s[k - 1])) { igual = k; break; }
  }
  if (igual == b) return;
  size_t fimL = igual;
  if (strchr("+-*/%&|^", s[igual - 1])) fimL--;
  while (fimL > a && isspace((unsigned char)s[fimL - 1])) fimL--;
  size_t iniL = fimL;
  while (iniL > a) {
    char c = s[iniL - 1];
    if (c == ']') {
      int n = 0;
      while (iniL > a) { iniL--; if (s[iniL] == ']') n++; else if (s[iniL] == '[' && --n == 0) break; }
    } else if (identCh(c) || c == '.' || c == '*' || (c == '>' && iniL > a + 1 && s[iniL - 2] == '-')) {
      iniL -= (c == '>') ? 2 : 1;
    } else break;
  }
  if (iniL == fimL) return;
  char lhs[160];
  size_t nl = fimL - iniL;
  if (nl >= sizeof lhs) return;
  memcpy(lhs, s + iniL, nl);
  lhs[nl] = 0;
  if (temToken(s, a, b, "dt") || temToken(s, a, b, "expf") || contem(s, a, b, "anim_mola")) return;
  for (size_t p = igual + 1; p < b; p++) {
    if (s[p] != '(') continue;
    size_t fecha = fechaParen(s, p);
    if (fecha == p || fecha >= b || !temSubtracao(s, p, fecha) || !temToken(s, p, fecha, lhs)) continue;
    double c;
    size_t j = pulaEsp(s, fecha + 1);
    int achou = (s[j] == '*' && literalFracao(s, j + 1, &c)) || literalAntes(s, p, igual + 1, &c);
    if (!achou || c <= 0.0 || c >= 1.0 || c == 0.5) continue;   // .5: centralizar, layout
    char msg[160];
    snprintf(msg, sizeof msg, "fracao fixa %.3g por quadro sem dt (use anim_mola(x, alvo, dt, K))", c);
    if (!silencio) printf("  LINT %s:%d: %s\n", caminho, linhaDe(s, p), msg);
    achados++;
    return;
  }
}

static void lintFracao(const char *caminho, const Texto *t) {
  const char *s = t->s;
  if (permitidaFracao(caminho)) return;
  size_t a = 0;
  for (size_t i = 0;; i++) {
    if (s[i] && s[i] != ';' && s[i] != '{' && s[i] != '}') continue;
    if (i > a) lintInstrucao(caminho, t, a, i);
    if (!s[i]) break;
    a = i + 1;
  }
}

// Token de uma ordem na primitiva de outra. T21_SCROLL/NV_MOLA2_SCROLL/
// NV_MOTION_GLIDE_W sao a frequencia (rad/s) da mola de 2a ordem; T21_FOCO/
// NV_MOLA_FOCO/NV_MOLA_DESFOCO/NV_MOTION_FOCUS_K sao a taxa da de 1a ordem.
static const char *const tokensRolagem[] = { "T21_SCROLL", "NV_MOLA2_SCROLL", "NV_MOTION_GLIDE_W", NULL };
static const char *const tokensFoco[] = { "T21_FOCO", "NV_MOLA_FOCO", "NV_MOLA_DESFOCO", "NV_MOTION_FOCUS_K", NULL };

// Pendencias CONHECIDAS e dos donos de outras PRs (Guia v5, #1104): enquanto a
// base as tiver, o lint as conta mas nao reprova; cada entrada e `arquivo|token|n`
// e o n e EXATO — uma ocorrencia nova passa de n e reprova. Remova a linha quando
// o arquivo for corrigido (o teste avisa se a pendencia sumiu).
static const struct { const char *arquivo; const char *token; int n; } pendente[] = {
  { "guiasetup.inc", "T21_FOCO", 1 },   // guiasetup.inc:37 anim_mola2(..., T21_FOCO)
  { "guiav5ui.c", "T21_FOCO", 1 },      // guiav5ui.c:3157 anim_mola2(..., T21_FOCO)
};
static int pendencias[sizeof pendente / sizeof pendente[0]];

static int terminaCom(const char *s, const char *fim) {
  size_t a = strlen(s), b = strlen(fim);
  return a >= b && !strcmp(s + a - b, fim) && (a == b || s[a - b - 1] == '/');
}

static void lintTokens(const char *caminho, const Texto *t) {
  const char *s = t->s;
  static const struct { const char *prim; int ehMola2; } prim[] = { { "anim_mola2_reduzida", 1 }, { "anim_mola2", 1 }, { "anim_mola", 0 } };
  for (int p = 0; p < 3; p++) {
    size_t m = strlen(prim[p].prim);
    for (size_t i = 0; s[i]; i++) {
      if (strncmp(s + i, prim[p].prim, m) || (i > 0 && identCh(s[i - 1]))) continue;
      size_t abre = pulaEsp(s, i + m);
      if (s[abre] != '(') continue;
      size_t fecha = fechaParen(s, abre);
      const char *const *proibidos = prim[p].ehMola2 ? tokensFoco : tokensRolagem;
      for (int k = 0; proibidos[k]; k++) {
        size_t tm = strlen(proibidos[k]);
        for (size_t j = abre; j + tm <= fecha; j++) {
          if (strncmp(s + j, proibidos[k], tm) || identCh(s[j + tm]) || (j > 0 && identCh(s[j - 1]))) continue;
          int tolerado = 0;
          for (size_t q = 0; q < sizeof pendente / sizeof pendente[0]; q++)
            if (terminaCom(caminho, pendente[q].arquivo) && !strcmp(pendente[q].token, proibidos[k]) && prim[p].ehMola2) {
              if (++pendencias[q] <= pendente[q].n) tolerado = 1;
            }
          if (tolerado) {
            if (!silencio) printf("  PENDENTE (outra PR) %s:%d: %s com %s\n", caminho, linhaDe(s, i), prim[p].prim, proibidos[k]);
          } else {
            char msg[160];
            snprintf(msg, sizeof msg, "%s com token de %s (%s)", prim[p].prim,
                     prim[p].ehMola2 ? "1a ordem" : "2a ordem", proibidos[k]);
            relata(caminho, t, i, msg);
          }
        }
      }
    }
  }
}

// Corpo da funcao `assinatura` (do `{` ao `}` correspondente), limpo de comentarios.
static int corpoDe(const Texto *t, const char *assinatura, size_t *ini, size_t *fim) {
  const char *p = strstr(t->s, assinatura);
  if (!p) return 0;
  const char *chave = strchr(p, '{');
  if (!chave) return 0;
  int nivel = 0;
  for (const char *q = chave; *q; q++) {
    if (*q == '{') nivel++;
    else if (*q == '}' && --nivel == 0) { *ini = (size_t)(chave - t->s); *fim = (size_t)(q - t->s); return 1; }
  }
  return 0;
}

// dt de alta resolucao: SDL_GetTicks em ms inteiros da dt=0 a ~1000 fps e as
// molas andam em degraus (ou nao andam).
static void lintRelogio(const char *raiz) {
  static const struct { const char *arquivo; const char *assinatura; } alvo[] = {
    { "detmais.c", "void detmais_desenhar(GfxRect anc, float a)" },
    { "aovivoui.c", "static float tic(" },
  };
  for (size_t i = 0; i < sizeof alvo / sizeof alvo[0]; i++) {
    char caminho[512];
    Texto t;
    snprintf(caminho, sizeof caminho, "%s/%s", raiz, alvo[i].arquivo);
    if (!lerArquivo(caminho, &t)) { CHECK(0, "nao li %s", caminho); continue; }
    limpar(t.s, t.n);
    size_t ini, fim;
    if (!corpoDe(&t, alvo[i].assinatura, &ini, &fim)) { CHECK(0, "%s: funcao '%s' nao encontrada", caminho, alvo[i].assinatura); free(t.s); continue; }
    int ticks = contem(t.s, ini, fim, "SDL_GetTicks");
    int perf = contem(t.s, ini, fim, "SDL_GetPerformanceCounter") && contem(t.s, ini, fim, "SDL_GetPerformanceFrequency");
    CHECK(!ticks, "%s: o dt de %s usa SDL_GetTicks (ms inteiros)", caminho, alvo[i].assinatura);
    CHECK(perf, "%s: o dt de %s nao usa SDL_GetPerformanceCounter/Frequency", caminho, alvo[i].assinatura);
    CHECK(contem(t.s, ini, fim, "anim_dt_contador"), "%s: o dt de %s nao usa anim_dt_contador (freq == 0 / agora < ult)", caminho, alvo[i].assinatura);
    free(t.s);
  }
}

static int ehFonte(const char *nome) {
  size_t n = strlen(nome);
  return (n > 2 && !strcmp(nome + n - 2, ".c")) || (n > 2 && !strcmp(nome + n - 2, ".h")) ||
         (n > 4 && !strcmp(nome + n - 4, ".inc"));
}
static int arquivosVarridos;
static void varre(const char *dir) {
  DIR *d = opendir(dir);
  if (!d) return;
  struct dirent *e;
  while ((e = readdir(d))) {
    if (e->d_name[0] == '.') continue;
    char caminho[1024];
    snprintf(caminho, sizeof caminho, "%s/%s", dir, e->d_name);
    struct stat st;
    if (stat(caminho, &st)) continue;
    if (S_ISDIR(st.st_mode)) { varre(caminho); continue; }
    if (!ehFonte(e->d_name)) continue;
    Texto t;
    if (!lerArquivo(caminho, &t)) continue;
    limpar(t.s, t.n);
    arquivosVarridos++;
    lintFracao(caminho, &t);
    lintTokens(caminho, &t);
    free(t.s);
  }
  closedir(d);
}

static void testeLint(const char *raiz) {
  printf("[c] lint estatico de %s/\n", raiz);
  achados = 0;
  varre(raiz);
  CHECK(arquivosVarridos > 300, "so %d arquivos varridos em %s: raiz errada?", arquivosVarridos, raiz);
  CHECK(achados == 0, "%d achado(s) de lint em %s (frações fixas sem dt / token cruzado)", achados, raiz);
  for (size_t q = 0; q < sizeof pendente / sizeof pendente[0]; q++)
    if (pendencias[q] == 0) printf("  AVISO: a pendencia %s/%s foi corrigida: remova-a de `pendente`.\n", pendente[q].arquivo, pendente[q].token);
  lintRelogio(raiz);
  printf("  %d arquivos varridos\n", arquivosVarridos);
}


// --------------------------------------------- o proprio lint e testado -----
static int lintAmostra(void (*lint)(const char *, const Texto *), const char *codigo) {
  Texto t;
  t.n = strlen(codigo);
  t.s = (char *)malloc(t.n + 1);
  memcpy(t.s, codigo, t.n + 1);
  limpar(t.s, t.n);
  int antes = achados;
  silencio = 1;
  lint("amostra.c", &t);
  silencio = 0;
  free(t.s);
  int novos = achados - antes;
  achados = antes;
  return novos;
}
static void testeLintSeAutoTesta(void) {
  printf("[c0] o lint pega o que deve (e so isso)\n");
  static const struct { const char *codigo; int esperado; const char *nome; } fracao[] = {
    { "void f(void){ x += (alvo - x) * 0.35f; }", 1, "x += (alvo - x) * .35" },
    { "void f(void){ x = x + (alvo - x) * .14f; }", 1, "x = x + (alvo - x) * .14" },
    { "void f(void){ x = quieto ? alvo : x + (alvo - x) * 0.14f; }", 1, "ternario" },
    { "void f(void){ x = quieto ? alvo : 0.14f * (alvo - x) + x; }", 1, "forma comutada" },
    { "void f(void){ x += 0.2f * (alvo - x); }", 1, "x += 0.2f * (alvo - x)" },
    { "void f(void){ r->x += (alvo - r->x) * 0.3f; }", 1, "lado esquerdo r->x" },
    { "void f(void){ v[i] += (alvo - v[i]) * 0.3f; }", 1, "lado esquerdo v[i]" },
    { "void f(void){ int width; x += (alvo - x) * 0.3f + width; }", 1, "`width` nao burla o token dt" },
    { "void f(void){ int edit, updtime; x += (alvo - x) * 0.3f * edit; }", 1, "`edit` nao burla o token dt" },
    { "void f(float dt){ x += (alvo - x) * 0.3f * dt; }", 0, "token dt inteiro isenta" },
    { "void f(void){ x += (alvo - x) * (1.0f - expf(-9.0f * t)); }", 0, "expf isenta" },
    { "void f(void){ x = anim_mola(x, alvo, dt, 9.0f); }", 0, "anim_mola isenta" },
    { "void f(void){ y += (alvo - h) * .5f; }", 0, "centralizar (.5) e layout" },
    { "void f(void){ y += (a - b) * 0.3f; }", 0, "o lado esquerdo nao esta na diferenca" },
    { "void f(void){ /* x += (alvo - x) * 0.35f; */ }", 0, "comentario" },
    { "void f(void){ s = \"x += (alvo - x) * 0.35f;\"; }", 0, "literal de string" },
  };
  for (size_t i = 0; i < sizeof fracao / sizeof fracao[0]; i++) {
    int n = lintAmostra(lintFracao, fracao[i].codigo);
    CHECK(n == fracao[i].esperado, "lintFracao '%s': %d achado(s), esperava %d", fracao[i].nome, n, fracao[i].esperado);
  }
  static const struct { const char *codigo; int esperado; const char *nome; } tokens[] = {
    { "void f(void){ a = anim_mola2(&v, a, b, dt, T21_FOCO); }", 1, "anim_mola2 com T21_FOCO" },
    { "void f(void){ a = anim_mola(a, b, dt, T21_SCROLL); }", 1, "anim_mola com T21_SCROLL" },
    { "void f(void){ a = anim_mola2_reduzida(&v, a, b, dt, NV_MOLA_FOCO, 0); }", 1, "anim_mola2_reduzida com NV_MOLA_FOCO" },
    { "void f(void){ a = anim_mola2_reduzida(&v, a, b, dt, NV_MOLA2_SCROLL, 0); }", 0, "anim_mola2_reduzida com token de rolagem" },
    { "void f(void){ a = anim_mola2(&v, a, b, dt, T21_SCROLL); }", 0, "anim_mola2 com token de rolagem" },
    { "void f(void){ a = anim_mola(a, b, dt, NV_MOLA_FOCO); }", 0, "anim_mola com token de foco" },
  };
  for (size_t i = 0; i < sizeof tokens / sizeof tokens[0]; i++) {
    int n = lintAmostra(lintTokens, tokens[i].codigo);
    CHECK(n == tokens[i].esperado, "lintTokens '%s': %d achado(s), esperava %d", tokens[i].nome, n, tokens[i].esperado);
  }
}

// ---------------------- dt de contador de alta resolucao (detmais/aovivoui) --
static void testeDtContador(void) {
  printf("[d] anim_dt_contador: freq == 0 e agora < ult nao viram NaN nem salto\n");
  const uint64_t freq = 1000000000ull;
  float dt = anim_dt_contador(2000000, 1000000, freq, 0.1f);
  CHECK(fabsf(dt - 0.001f) < 1e-7f, "1 ms a 1 GHz deu %.9f", dt);
  dt = anim_dt_contador(1000000 + 200000, 1000000, freq, 0.1f);
  CHECK(fabsf(dt - 0.0002f) < 1e-8f, "0,2 ms (5000 fps) deu %.9f", dt);
  CHECK(anim_dt_contador(5ull * freq, 1000000, freq, 0.1f) == 0.1f, "suspensao nao bateu no teto de 100 ms");
  CHECK(anim_dt_contador(5ull * freq, 1000000, freq, 0.05f) == 0.05f, "suspensao nao bateu no teto de 50 ms");
  dt = anim_dt_contador(1000, 1000, 0, 0.1f);
  CHECK(!isnan(dt) && dt == 0.0f, "freq == 0 com agora == ult deu %f (esperava 0, nunca NaN)", dt);
  dt = anim_dt_contador(2000000, 1000000, 0, 0.1f);
  CHECK(!isnan(dt) && dt == 0.0f, "freq == 0 deu %f (esperava 0, nunca NaN)", dt);
  dt = anim_dt_contador(1000000, 2000000, freq, 0.1f);
  CHECK(dt == 0.0f, "agora < ult deu %f (esperava 0, nao o teto)", dt);
  CHECK(anim_dt_contador(1000000, 1000000, freq, 0.1f) == 0.0f, "agora == ult nao deu 0");
  CHECK(anim_dt_contador(1000000, 0, freq, 0.1f) == 0.0f, "sem quadro anterior (ult == 0) nao deu 0");
  // Controle negativo: a conta de antes (sem guarda) QUEBRA nos mesmos casos.
  volatile uint64_t agora = 1000, ult = 1000, zero = 0;
  double velho = (double)(agora - ult) / (double)zero;
  CHECK(isnan(velho), "controle: a formula antiga com freq == 0 deveria dar NaN");
  volatile uint64_t menor = 1000000, maior = 2000000;
  double salto = (double)(menor - maior) / (double)freq;
  CHECK(salto > 1e9, "controle: a formula antiga com agora < ult deveria dar um salto enorme (%g)", salto);
  // E o efeito na mola: NaN envenena o estado para sempre, 0 nao.
  float x = anim_mola(0.0f, 1.0f, (float)velho, 25.0f);
  CHECK(isnan(x), "controle: dt NaN deveria envenenar anim_mola");
  x = anim_mola(0.0f, 1.0f, anim_dt_contador(1000, 1000, 0, 0.1f), 25.0f);
  CHECK(x == 0.0f, "dt 0 deveria deixar a mola parada (%f)", x);
}

int main(int argc, char **argv) {
  const char *raiz = argc > 1 ? argv[1] : "src";
  testeInvariancia();
  testeReduzida();
  testeDtContador();
  testeLintSeAutoTesta();
  testeLint(raiz);
  printf("anim_vocabulario: %d ok, %d falha(s)\n", passou, falhas);
  return falhas ? 1 : 0;
}
