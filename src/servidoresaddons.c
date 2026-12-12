// Personal servers as ONE extra source origin of addons.c (a file apart so
// servidores.c/plex.c/jellyfin.c compile and are tested without addons).
//
// D2 (owner, 06/10/2026): the server copy is ALWAYS the first source. The
// sources are published through the origin's notice with k = ORIGEM_SERVIDOR,
// which addons.c places before every addon (streams.c keeps them first and
// pontos() puts them on top of the automatic choice).
#include "addons.h"
#include "badges.h"
#include "idioma.h"
#include "servidores.h"
#include "srvidx.h"
#include "plex.h"
#include "jellyfin.h"
#include <stdio.h>

// "Local · Casa" / "Remoto · Casa": the source chip and card say where the
// copy comes from. Badges come from the text the real media streams produced.
void servidores_rotular(Stream *l, int n) {
  int i;
  for (i = 0; i < n; i++) {
    char t[2400], nome[96];
    snprintf(nome, sizeof nome, "%s", l[i].provedor);
    snprintf(l[i].provedor, sizeof l[i].provedor, "%s \xc2\xb7 %s",
             srvidx_host_local(l[i].url) ? i18n("Local") : i18n("Remoto"), nome);
    snprintf(t, sizeof t, "%s %s", l[i].rotulo, l[i].descricao);
    l[i].badges = badges_detectar(t);
  }
}

static int origem(const char *id, const char *tipo, int (*cancelado)(void *), void *ctx,
                  OrigemAviso aviso, void *avisoU, void *saida) {
  Stream **l = (Stream **)saida;
  if (aviso) aviso(avisoU, ORIGEM_SERVIDOR, "", "", 1, NULL, 0);
  int n = servidores_consultar(id, tipo, cancelado, ctx, l);
  if (n > 0 && *l) servidores_rotular(*l, n);
  if (aviso) aviso(avisoU, ORIGEM_SERVIDOR, "", "", n < 0 ? 3 : 2, *l, n);
  return n;
}

static void *preparoCapturar(void) { return servidores_preparo_capturar(); }
static int preparoAtual(const void *p) { return servidores_preparo_atual(p); }
static int preparoConsultar(const void *p, const char *id, const char *tipo,
                            int (*cancelado)(void *), void *ctx,
                            OrigemAviso aviso, void *avisoU, Stream **saida) {
  if (aviso) aviso(avisoU, ORIGEM_SERVIDOR, "", "", 1, NULL, 0);
  int n = servidores_preparo_consultar(p, id, tipo, cancelado, ctx, saida);
  if (n > 0 && *saida) servidores_rotular(*saida, n);
  if (aviso) aviso(avisoU, ORIGEM_SERVIDOR, "", "", n < 0 ? 3 : 2, *saida, n);
  return n;
}
static void preparoLiberar(void *p) { servidores_preparo_liberar(p); }
static int legendasServidor(const char *url, Legenda *out, int max, char *id, size_t tam) {
  int n = jellyfin_legendas(url, out, max, id, tam);
  return n >= 0 ? n : emby_legendas(url, out, max, id, tam);
}
static int legendasServidorUrl(const char *url) {
  return jellyfin_eh_sessao_url(url) || emby_eh_sessao_url(url);
}
typedef void (*SrvVistoOuvinte)(const char *imdb, const char *tipo, const VistoPar *pares, int n, int visto);
#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
extern void visto_ao_marcar(SrvVistoOuvinte fn) __attribute__((weak_import));
#elif defined(__GNUC__) || defined(__clang__)
extern void visto_ao_marcar(SrvVistoOuvinte fn) __attribute__((weak));
#else
extern void visto_ao_marcar(SrvVistoOuvinte fn);
#endif

static void aoMarcarVisto(const char *imdb, const char *tipo, const VistoPar *pares, int n, int visto) {
  servidores_marcar_visto(imdb, tipo, pares, n, visto);
}

void servidores_ligar_aos_addons(void) {
  static int vistoLigado;
  addons_legendas_servidor(legendasServidor, legendasServidorUrl);
  static const OrigemPreparoOps ops = {preparoCapturar, preparoAtual, preparoConsultar, preparoLiberar};
  addons_definir_origem_extra(origem, servidores_casamento_ativo);
  addons_definir_origem_extra_preparo(origem, &ops);
  if (!vistoLigado) {
    vistoLigado = 1;
#if defined(__GNUC__) || defined(__clang__)
    if (visto_ao_marcar)
#endif
      visto_ao_marcar(aoMarcarVisto);
  }
}
