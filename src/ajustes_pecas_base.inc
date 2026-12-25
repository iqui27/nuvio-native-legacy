// O que as pecas geradas (ajustes_pecas_dados.inc) usam para calcular: contas,
// comparacoes e texto montado. Sem desenho, para o teste compilar sozinho.
// Antes de incluir: pcV, pcX, novo() (um pedaco de memoria do anel), i18n.
#ifndef PC_TEXTO_CRU
#define pcR pcX
#endif
#ifndef PC_ACENTO
#define PC_ACENTO(token) (token)
#endif
#define PC_C(token) (PC_ACENTO(token) >> 8)   // 0xRRGGBB
static int pcFocoOp = -1;   // a funcao em foco: a parte dela ganha o contorno
static float pcMi(float a, float b, float t) { return a + (b - a) * t; }
static float pcCl(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
static float pcSen(float f, float d) { return sinf((f + d) * 6.2831853f); }
static float pcOuN(float a, float b) { return a != 0.0f ? a : b; }
static int pcI(float i, int n) { int k = (int)(i + 0.5f); return k < 0 ? 0 : k >= n ? n - 1 : k; }
static int pcIgual(const char *a, const char *b) { return !strcmp(a, b); }
static int pcTem(const char *a, const char *b) { return strstr(a, b) != NULL; }
static float pcInt(const char *s) { return (float)atoi(s); }
static int pcLetras(const char *s) { int n = 0; for (; *s; s++) n += (*s & 0xC0) != 0x80; return n; }
static float pcPw(const char *s) { return (float)pcLetras(s) * 5.0f + 16.0f; }
static const char *pcOuS(const char *a, const char *b) { return a[0] ? a : b; }
static int pcFoco(int n, ...) {
  va_list l;
  int i, r = 0;
  va_start(l, n);
  for (i = 0; i < n; i++) r |= va_arg(l, int) == pcFocoOp;
  va_end(l);
  return r && pcFocoOp >= 0;
}
static const char *pcJ(int n, ...) {   // junta os pedacos
  char *b = novo();
  size_t u = 0;
  va_list l;
  b[0] = 0;
  va_start(l, n);
  while (n-- > 0 && u < 511) u += (size_t)snprintf(b + u, 512 - u, "%s", va_arg(l, const char *));
  va_end(l);
  return b;
}
static const char *pcD(const char *f, ...) {   // um caminho com numeros
  char *b = novo();
  va_list l;
  va_start(l, f);
  vsnprintf(b, 512, f, l);
  va_end(l);
  return b;
}
static const char *pcSem(const char *s, const char *tira) {
  char *b = novo();
  const char *p = strstr(s, tira);
  if (!p) return s;
  snprintf(b, 512, "%.*s%s", (int)(p - s), s, p + strlen(tira));
  return b;
}
