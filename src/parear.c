#include "parear.h"
#include "js.h"
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#if !defined(_WIN32)
#include <fcntl.h>
#include <unistd.h>
#endif

#define PAREAR_URL_MAX 400

int parear_codigo_d64(const char *s) {
  if (!s || strlen(s) != 9 || s[4] != '-') return 0;
  for (int i = 0; i < 4; i++)
    if (s[i] < 'A' || s[i] > 'Z' || s[5 + i] < '0' || s[5 + i] > '9') return 0;
  return 1;
}

int parear_codigo_valido(const char *s) {
  if (!s) return 0;
  if (parear_codigo_d64(s)) return 1;
  for (int i = 0; i < PAREAR_DIGITOS; i++)
    if (s[i] < '0' || s[i] > '9') return 0;
  return s[PAREAR_DIGITOS] == 0;
}

void parear_formatar(const char *codigo, char *dst, size_t tam) {
  if (!dst || !tam) return;
  dst[0] = 0;
  if (!parear_codigo_valido(codigo)) return;
  if (parear_codigo_d64(codigo)) snprintf(dst, tam, "%s", codigo);
  else snprintf(dst, tam, "%.3s %.3s", codigo, codigo + 3);
}

static int httpOk(const char *url) {
  const char *p;
  size_t n;
  if (!url) return 0;
  if (!strncmp(url, "https://", 8)) p = url + 8;
  else if (!strncmp(url, "http://", 7)) p = url + 7;
  else return 0;
  n = strlen(url);
  if (!*p || *p == '/' || n > PAREAR_URL_MAX) return 0;
  for (; *p; p++)
    if ((unsigned char)*p <= ' ' || *p == '"' || *p == '\'' || *p == '<' || *p == '>' || *p == '\\')
      return 0;
  return 1;
}

int parear_endereco_ok(const char *url) { return httpOk(url); }

int parear_ler_resposta(int status, const char *corpo, char *codigo, size_t nCodigo,
                        char *pagina, size_t nPagina, int *validade) {
  char c[16], p[200];
  const char *fim;
  double d;
  int v;
  if (status != 200 || !corpo || !codigo || !pagina || nCodigo <= PAREAR_DIGITOS || !nPagina) return 0;
  fim = corpo + strlen(corpo);
  if (!js_texto(corpo, fim, "codigo", c, sizeof c) || (!parear_codigo_valido(c) || strlen(c) >= nCodigo)) return 0;
  if (!js_texto(corpo, fim, "pagina", p, sizeof p) || !httpOk(p) || strlen(p) >= nPagina) return 0;
  // Faixa conferida NO double, antes do cast: NaN, infinito ou 1e300 virariam
  // comportamento indefinido em (int). So inteiro de 1 a 3600 segundos passa.
  d = js_num(corpo, fim, "validade", 0.0);
  if (!(d >= 1.0 && d <= 3600.0) || d != (double)(int)d) return 0;
  if (parear_codigo_d64(c) && d > PAREAR_D64_TTL_SEG) return 0;
  v = (int)d;
  snprintf(codigo, nCodigo, "%s", c);
  snprintf(pagina, nPagina, "%s", p);
  if (validade) *validade = v;
  return 1;
}

void parear_pagina_curta(const char *pagina, char *dst, size_t tam) {
  size_t n;
  if (!dst || !tam) return;
  dst[0] = 0;
  if (!pagina) return;
  if (!strncmp(pagina, "https://", 8)) pagina += 8;
  else if (!strncmp(pagina, "http://", 7)) pagina += 7;
  if (!strncmp(pagina, "www.", 4)) pagina += 4;
  snprintf(dst, tam, "%s", pagina);
  n = strlen(dst);
  while (n > 0 && dst[n - 1] == '/') dst[--n] = 0;
}

int parear_espera(int status, int tentativa) {
  if (tentativa >= 3) return -1;
  if (status == 200) return 5;                 // 200 com corpo que nao serve
  if (status == 429) return 60;
  if (status >= 400 && status < 500) return -1;
  if (status == 503) return -1;
  return tentativa <= 1 ? 5 : 20;              // sem resposta ou 5xx passageiro
}

int parear_vencendo(long agora, long expira) { return expira - agora < 30; }

void parear_ctl_zerar(ParearCtl *c) {
  unsigned g = c->geracao + 1;
  memset(c, 0, sizeof *c);
  c->geracao = g;
}

int parear_ctl_renovar(ParearCtl *c, long agora) {
  if (c->renovadoEm && agora - c->renovadoEm < PAREAR_RENOVAR_INTERVALO) return 0;
  c->geracao++;
  if (c->codigo[0]) memcpy(c->anterior, c->codigo, sizeof c->anterior);
  c->codigo[0] = 0;
  c->expira = 0;
  c->proxima = 0;
  c->tentativa = 0;
  c->novo = 1;
  c->renovadoEm = agora;
  return 1;
}

int parear_ctl_falhou(const ParearCtl *c, int fioVivo) {
  return !c->codigo[0] && !fioVivo && c->proxima < 0;
}

int parear_ctl_quer_pedir(ParearCtl *c, long agora, int fioVivo) {
  // Codigo vencendo: some da tela e pede outro (o servidor devolve um novo).
  if (parear_codigo_d64(c->codigo)) return 0; // D64 espera renovação explícita.
  if (c->codigo[0] && parear_vencendo(agora, c->expira)) { c->codigo[0] = 0; c->proxima = 0; }
  if (c->codigo[0] || fioVivo || c->proxima < 0 || agora < c->proxima) return 0;
  c->tentativa++;
  return 1;
}

void parear_ctl_resposta(ParearCtl *c, unsigned g, int ok, const char *codigo,
                         int validade, int status, long agora) {
  if (g != c->geracao) return;
  if (ok && parear_codigo_valido(codigo) && validade > 0) {
    snprintf(c->codigo, sizeof c->codigo, "%s", codigo);
    c->anterior[0] = 0;
    c->expira = agora + validade;
    c->tentativa = 0;
    c->proxima = 0;
    c->novo = 0;
  } else {
    int espera = parear_espera(status, c->tentativa);
    c->codigo[0] = 0;
    c->proxima = espera < 0 ? -1 : agora + espera;
  }
}

void parear_edremoto_normalizar(const char *src, char *dst, size_t tam) {
  char raw[9];
  int k = 0;
  if (!dst || !tam) return;
  dst[0] = 0;
  if (!src) return;
  for (; *src; src++) {
    unsigned char ch = (unsigned char)*src;
    if (ch == '-' || ch == ' ') continue;
    if (!isalnum(ch) || k >= PAREAR_ED_DIGITOS) return;
    raw[k++] = (char)toupper(ch);
  }
  if (k != PAREAR_ED_DIGITOS || tam < 10) return;
  snprintf(dst, tam, "%.4s-%.4s", raw, raw + 4);
}

int parear_edremoto_codigo_valido(const char *s) {
  char norm[16];
  parear_edremoto_normalizar(s, norm, sizeof norm);
  return strlen(norm) == 9 && norm[4] == '-';
}

int parear_edremoto_gerar(char *codigo, size_t tam, long agora, long *expiraEm) {
  static const char alf[] = "23456789ABCDEFGHJKMNPQRSTUVWXYZ";
  static uint64_t seq;
  uint8_t rb[8];
  char raw[9];
  long baseAgora = agora > 0 ? agora : (long)time(NULL);
  if (!codigo || tam < 10) return 0;
#if !defined(_WIN32)
  int fd = open("/dev/urandom", O_RDONLY);
  ssize_t got = fd >= 0 ? read(fd, rb, sizeof rb) : 0;
  if (fd >= 0) close(fd);
  if (got != (ssize_t)sizeof rb) {
#endif
    uint64_t x = ((uint64_t)baseAgora << 17) ^ ((uint64_t)(uintptr_t)&codigo) ^ (++seq * 0x9E3779B97F4A7C15ULL);
    for (int i = 0; i < 8; i++) {
      x ^= x >> 12; x ^= x << 25; x ^= x >> 27;
      rb[i] = (uint8_t)((x * 0x2545F4914F6CDD1DULL) >> 56);
    }
#if !defined(_WIN32)
  }
#endif
  for (int i = 0; i < 8; i++) raw[i] = alf[rb[i] % (sizeof alf - 1)];
  raw[8] = 0;
  snprintf(codigo, tam, "%.4s-%.4s", raw, raw + 4);
  if (expiraEm) *expiraEm = baseAgora + PAREAR_ED_TTL_SEG;
  return 1;
}

int parear_edremoto_expirou(long agora, long expiraEm, int usado) {
  long t = agora > 0 ? agora : (long)time(NULL);
  if (usado) return 1;
  return expiraEm <= 0 || t >= expiraEm;
}
