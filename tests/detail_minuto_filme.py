#!/usr/bin/env python3
"""Compara a capa com a fita sem capítulos, usando os trechos C reais sem GL."""
from pathlib import Path
import subprocess
import tempfile


def trecho(src, inicio, fim):
    a = src.index(inicio)
    return src[a:src.index(fim, a)]


detail = Path("src/detail.c").read_text()
corrida = Path("src/corrida.inc").read_text()
inicio = detail.index("static void duracaoEspacada(")
fim = detail.index("\n}", detail.index("static int heroSpecRestanteMin("))
tempos = detail[inicio:fim + 2]
capa = trecho(detail, "int vis = filmeMinTotal() - rm;", "duracaoEspacada(rm,")
fita = trecho(corrida, "crDur = min * 60.0;", "return crN;")

programa = r'''
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { int restanteMin, progresso; char imdb[16]; } CatItem;
static CatItem item = { 0, 23, "tt1" };
static int idx, total = 9, catalogo = 12, serie;
static const CatItem *cat_item(int i) { return &item; }
static int extras_ficha_duracao(void) { return total; }
static int heroSpecRetomadaPct(int *t, int *e) { return item.progresso; }
static int ehSerie(void) { return serie; }
static int rewatch_ativa(const char *id) { return 0; }
#define fichaDe(i) "filme"
#define partirMeta(f,a,n,d,m) snprintf(d,m,"%d",catalogo)
#define minutosDe(d) atoi(d)
#define i18n(s) (s)
#define cbartes_url(i) NULL
#define arteDe(i) NULL
''' + tempos + r'''
static int conferir(int restante, int minuto, int percentual) {
  const CatItem *ci = &item;
  typedef struct { double ini, fim; char nome[64], img[64]; } CrCena;
  CrCena crCena[7];
  int i, crAtual = 0, crN = 0, crPartes, nf = 0, min = filmeMinTotal();
  double crDur, crPos;
  char prog[64], q[32], esperado[64];
  item.restanteMin = restante;
  int rm = heroSpecRestanteMin();
  ''' + capa + fita + r'''
  int pct = (int)(crPos / crDur * 100 + 0.5);
  printf("restante=%d: %s | %s (%d%%)\n", restante, prog, crCena[crAtual].nome, pct);
  snprintf(esperado, sizeof esperado, "Parou em %d min", minuto);
  if (strcmp(prog, esperado) || rm != min - minuto) return 1;
  snprintf(esperado, sizeof esperado, "Aos %d minutos", minuto);
  return strcmp(crCena[crAtual].nome, esperado) || pct != percentual;
}
int main(void) {
  int erros = conferir(9, 2, 23);
  erros += conferir(10, 2, 23);
  erros += conferir(0, 2, 23);
  erros += conferir(6, 3, 33);
  total = 0;
  catalogo = 8;
  erros += conferir(0, 2, 23);
  serie = 1;
  item.restanteMin = 35;
  if (heroSpecRestanteMin() != 35) erros++;
  return erros;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "minuto"
    subprocess.run(["cc", "-std=c99", "-x", "c", "-", "-o", exe],
                   input=programa, text=True, check=True)
    raise SystemExit(subprocess.run([exe]).returncode)
