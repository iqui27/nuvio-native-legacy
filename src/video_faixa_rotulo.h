/* Adapted from Matis94 47dec158d/b68f3de15 (video_faixa_rotulo.h). */
#ifndef NV_VIDEO_FAIXA_ROTULO_H
#define NV_VIDEO_FAIXA_ROTULO_H
/* ROTULO DE UMA FAIXA DE AUDIO DO ARQUIVO no caminho DTS/Dolby Vision:
 * "<nome da faixa> · <codec e canais>", como o menu de audio parte
 * (partirRotulo em faixas.c: antes do "·" a linha forte, depois a de baixo).
 *
 * POR QUE (dono, 06/11/2026): no menu as faixas DTS apareciam com o nome do
 * arquivo ("Original DTS-ES Surround Mix") e as FLAC so como "Inglês / flac",
 * embora o MKV de cada comentario diga de quem e. Agora toda faixa com nome no
 * arquivo mostra o nome; sem nome, o idioma, como antes. O codec vem legivel
 * ("DTS 5.1", "FLAC 2.0") quando conhecido.
 *
 * Title that is the release/file name: the language (nv_titulo_e_arquivo).
 * O nome e cortado (com "…", sem partir UTF-8) para o rotulo inteiro caber;
 * um "·" dentro do nome viraria a divisao do menu, entao vira "-". */
#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

/* A track title that is really the release/file name
 * ("Game.of.Thrones.S01E01.2160p.BluRay.REMUX...") says nothing about the
 * track: the menu shows the language instead. Real titles ("Surround 5.1",
 * "Commentary", "Polski lektor") stay. */
static inline int nv_titulo_e_arquivo(const char *t) {
  static const char *const marcas[] = { "2160p", "1080p", "1080i", "720p", "bluray", "blu-ray",
                                        "remux", "web-dl", "webrip", "hdtv", "x264", "x265", "h.264", "h.265" };
  size_t n = t ? strlen(t) : 0, pontos = 0;
  int espaco = 0;
  if (!n) return 0;
  for (size_t i = 0; i < n; i++) {
    if (t[i] == ' ') espaco = 1;
    else if (t[i] == '.' || t[i] == '_') pontos++;
    /* An episode tag: S01E01 (any case), not inside a word. */
    if ((t[i] == 'S' || t[i] == 's') && (!i || !isalpha((unsigned char)t[i - 1])) &&
        i + 4 < n && isdigit((unsigned char)t[i + 1]) && isdigit((unsigned char)t[i + 2]) &&
        (t[i + 3] == 'E' || t[i + 3] == 'e') && isdigit((unsigned char)t[i + 4])) return 1;
  }
  if (!espaco && pontos >= 2 && n >= 12) return 1;
  for (size_t k = 0; k < sizeof marcas / sizeof *marcas; k++) {
    size_t m = strlen(marcas[k]);
    for (size_t i = 0; i + m <= n; i++) {
      size_t j = 0;
      while (j < m && tolower((unsigned char)t[i + j]) == marcas[k][j]) j++;
      if (j == m && (!i || !isalnum((unsigned char)t[i - 1])) && (i + m == n || !isalnum((unsigned char)t[i + m]))) return 1;
    }
  }
  return 0;
}

static inline void nv_rotulo_limpar_nome(const char *src, char *out, size_t n) {
  size_t k = 0;
  if (!out || !n) return;
  out[0] = 0;
  if (!src) return;
  for (const char *p = src; *p && k + 1 < n; p++) {
    if ((unsigned char)p[0] == 0xc2 && (unsigned char)p[1] == 0xb7) { out[k++] = '-'; p++; continue; }
    out[k++] = *p;
  }
  while (k && out[k - 1] == ' ') k--;
  out[k] = 0;
}

/* The menu line can carry the file track title appended after the normal
 * language/codec label (video_audio_mkv.h). That title is useful on screen but
 * file-specific: remembering it makes the next scan prefer whichever track now
 * carries the same codec words. Strip a trailing title for manual audio memory. */
static inline void nv_rotulo_sem_nome_anexado(char *out, size_t n, const char *rotulo, const char *nome) {
  char limpo[128];
  size_t r, l;
  if (!out || !n) return;
  snprintf(out, n, "%s", rotulo ? rotulo : "");
  nv_rotulo_limpar_nome(nome, limpo, sizeof limpo);
  r = strlen(out); l = strlen(limpo);
  if (!l || r <= l || strcmp(out + r - l, limpo)) return;
  r -= l;
  while (r && out[r - 1] == ' ') r--;
  if (r >= 2 && (unsigned char)out[r - 2] == 0xc2 && (unsigned char)out[r - 1] == 0xb7) r -= 2;
  while (r && out[r - 1] == ' ') r--;
  out[r] = 0;
}


static inline void nv_rotulo_faixa(char *out, size_t n, const char *titulo,
                                   const char *idioma_nome, const char *sub) {
  char nome[160];
  size_t room;
  const char *src = titulo && *titulo && !nv_titulo_e_arquivo(titulo) ? titulo : (idioma_nome ? idioma_nome : "");
  const char *sep = sub && *sub ? " \xc2\xb7 " : "";
  if (!out || !n) return;
  out[0] = 0;
  nv_rotulo_limpar_nome(src, nome, sizeof nome);
  room = n - 1;
  { size_t fixed = strlen(sep) + (sub ? strlen(sub) : 0);
    room = fixed < room ? room - fixed : 0; }
  if (strlen(nome) > room) {
    size_t cut = room >= 3 ? room - 3 : 0;   /* 3 bytes for the ellipsis */
    while (cut && ((unsigned char)nome[cut] & 0xc0) == 0x80) cut--;
    while (cut && nome[cut - 1] == ' ') cut--;
    if (room >= 3) { memcpy(nome + cut, "\xe2\x80\xa6", 3); nome[cut + 3] = 0; }
    else nome[cut] = 0;
  }
  snprintf(out, n, "%s%s%s", nome, sep, sub ? sub : "");
}
#endif
