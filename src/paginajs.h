// TEXTO TRADUZIDO DENTRO DE UMA PAGINA SERVIDA AO CELULAR.
//
// As paginas montadas com snprintf poem a traducao dentro de aspas simples, num
// <script> ou num atributo. O apostrofo do dinamarques ("tv'et"), do turco
// ("TV'de") ou do frances ("d'accès") fechava as aspas e o navegador recusava o
// script inteiro. Todo texto que entra assim passa por aqui; o que vai como texto
// comum da pagina, entre tags, nao precisa.
#ifndef NV_PAGINAJS_H
#define NV_PAGINAJS_H
#include <stddef.h>
#include <string.h>

// Para dentro de '...' ou "..." de um <script>. Devolve dst; corta sem partir um escape.
static inline const char *pagina_js(char *dst, size_t cap, const char *s) {
  size_t k = 0;
  if (!dst || !cap) return "";
  for (; s && *s && k + 7 < cap; s++) {
    unsigned char c = (unsigned char)*s;
    if (c == '\'' || c == '"' || c == '\\') { dst[k++] = '\\'; dst[k++] = (char)c; }
    else if (c == '<') { memcpy(dst + k, "\\u003c", 6); k += 6; }
    else if (c == '\n') { memcpy(dst + k, "\\n", 2); k += 2; }
    else if (c < 32) dst[k++] = ' ';
    else dst[k++] = (char)c;
  }
  dst[k] = 0;
  return dst;
}
// Para dentro de um atributo ('...' ou "...").
static inline const char *pagina_atr(char *dst, size_t cap, const char *s) {
  size_t k = 0;
  if (!dst || !cap) return "";
  for (; s && *s && k + 7 < cap; s++) {
    const char *e = *s == '\'' ? "&#39;" : *s == '"' ? "&quot;" : *s == '&' ? "&amp;" : *s == '<' ? "&lt;" : NULL;
    if (e) { size_t m = strlen(e); memcpy(dst + k, e, m); k += m; }
    else dst[k++] = *s;
  }
  dst[k] = 0;
  return dst;
}
// Direto na lista de argumentos do snprintf: PAGINA_JS(i18n("Oculto")).
#define PAGINA_JS(s)  pagina_js((char[512]){0}, 512, (s))
#define PAGINA_ATR(s) pagina_atr((char[512]){0}, 512, (s))
#endif
