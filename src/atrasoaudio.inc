// Fio SDL. Só lê o arquivo na primeira faixa identificada de cada perfil.
// Guarda as últimas 150 combinações título/faixa, sem URLs ou nomes em disco.
#include "atrasosaida.h"
#include "dados.h"
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

#define ATRASOS_MAX 150
#define ATRASOS_BYTES (ATRASOS_MAX * 24)  // 16 hex, espaço, sinal, 4 dígitos e quebra
static struct { uint64_t chave; int ms; } atrasos[ATRASOS_MAX];
static int nAtrasos, atrasoPerfil = -1;
static uint64_t atrasoChave;
static int atrasoLeituraOk;

// Sem chave (doadora ou faixa ainda desconhecida), só a sessão guarda
// o pedido. Não consultar a saída aqui: o PCM pode estar suspenso.
static int atrasoPerfilSessao = -1;
static int atrasoTemporario;

// A lista própria pode chegar por JNI mesmo com o doador tocando.
static uint64_t atrasoFaixaAtiva(void) {
  return audioext_tocando() ? 0 : video_audio_atraso_faixa();
}

// O que vai à TV é o do título somado ao da saída em uso; em cima fica só o do
// título, que é o que o arquivo por título guarda.
static int atrasoTitMs;
static int somGrupo, somMs;   // a saída aplicada e o valor dela
static int somCanal;          // canal ao vivo: sem atraso, como sempre

static void atrasoAplicar(void) {
  somGrupo = somCanal ? SOM_DESCONHECIDA : som_grupo_atual();
  somMs = som_atraso(somGrupo);
  video_audio_atraso_definir(som_somar(somMs, atrasoTitMs));
}
static void atrasoTituloAplicar(int ms) { atrasoTitMs = ms; atrasoAplicar(); }

static void atrasoReiniciar(int mesmoTitulo) {
  int perfil = perfis_ativo();
  if (!mesmoTitulo || perfil != atrasoPerfilSessao) atrasoTemporario = 0;
  atrasoTituloAplicar(atrasoTemporario);
  atrasoPerfilSessao = perfil;
  atrasoPerfil = -1;
  atrasoChave = 0;
}

static void atrasoCarregar(int perfil) {
  char nome[48];
  atrasoArquivo(nome, perfil);
  DadosLerEstado estado;
  char *buf = dados_ler_bytes_ate(nome, ATRASOS_BYTES, NULL, &estado);
  atrasoLeituraOk = estado != DADOS_LER_ERRO;
  nAtrasos = 0;
  atrasoPerfil = perfil;
  if (!buf) return;
  char *prox;
  for (char *linha = strtok_r(buf, "\n", &prox); linha && nAtrasos < ATRASOS_MAX;
       linha = strtok_r(NULL, "\n", &prox)) {
    uint64_t chave;
    int ms;
    char extra;
    if (sscanf(linha, "%16" SCNx64 " %5d%c", &chave, &ms, &extra) != 2 ||
        !chave || !ms || abs(ms) > VIDEO_AUDIO_ATRASO_MAX_MS || ms % VIDEO_AUDIO_ATRASO_PASSO_MS) continue;
    atrasos[nAtrasos].chave = chave;
    atrasos[nAtrasos++].ms = ms;
  }
  free(buf);
}

static int atrasoIndice(void) {
  for (int i = 0; i < nAtrasos; i++)
    if (atrasos[i].chave == atrasoChave) return i;
  return -1;
}

static void atrasoSincronizar(const char *titulo) {
  if (!titulo[0] || !video_audio_atraso_suportado()) return;
  if (perfis_ativo() != atrasoPerfilSessao) atrasoReiniciar(0);
  uint64_t faixa = atrasoFaixaAtiva();
  if (!faixa) {
    if (atrasoChave) atrasoTituloAplicar(atrasoTemporario);
    atrasoChave = 0;
    return;
  }
  uint64_t chave = atrasoHash(faixa, titulo);
  int perfil = perfis_ativo();
  if (perfil == atrasoPerfil && chave == atrasoChave) return;
  if (perfil != atrasoPerfil) atrasoCarregar(perfil);
  atrasoChave = chave;
  int i = atrasoIndice();
  atrasoTituloAplicar(i < 0 ? 0 : atrasos[i].ms);
}

static void atrasoEscrever(int ms);
static void atrasoGuardar(const char *titulo, int ms) {
  // Uma releitura de faixas por JNI pode coincidir com o passo da folha.
  uint64_t faixa = atrasoFaixaAtiva();
  if (!faixa && !atrasoChave && titulo[0] && atrasoPerfilSessao == perfis_ativo())
    atrasoTemporario = ms;
  if (!faixa || !atrasoChave || atrasoPerfil != perfis_ativo() ||
      atrasoHash(faixa, titulo) != atrasoChave) return;
  atrasoEscrever(ms);
}

// Grava `ms` na chave corrente, sem olhar a faixa.
static void atrasoEscrever(int ms) {
  int i = atrasoIndice();
  if (i >= 0 && atrasos[i].ms == ms) return;
  if (i < 0 && !ms) return;
  if (i < 0 && nAtrasos == ATRASOS_MAX) i = 0;
  if (i >= 0) {
    nAtrasos--;
    memmove(atrasos + i, atrasos + i + 1, (nAtrasos - i) * sizeof atrasos[0]);
  }
  if (ms) {
    atrasos[nAtrasos].chave = atrasoChave;
    atrasos[nAtrasos++].ms = ms;
  }
  if (!atrasoLeituraOk) return;
  char nome[48], buf[ATRASOS_BYTES + 1] = "";
  size_t k = 0;
  for (i = 0; i < nAtrasos; i++)
    k += snprintf(buf + k, sizeof buf - k, "%016" PRIx64 " %d\n", atrasos[i].chave, atrasos[i].ms);
  atrasoArquivo(nome, atrasoPerfil);
  if (!dados_gravar(nome, buf)) fprintf(stderr, "[audio] falha ao gravar atraso local\n");
}

// Desfazer: a trilha pode já ter saído, então vale a chave de quando a régua abriu.
static void atrasoRepor(uint64_t chave, int ms) {
  if (!chave || atrasoPerfil != perfis_ativo()) return;
  uint64_t atual = atrasoChave;
  atrasoChave = chave;
  atrasoEscrever(ms);
  atrasoChave = atual;
}
