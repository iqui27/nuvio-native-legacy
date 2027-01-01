#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "../src/playmotivo.h"
static int foraDeCache, soP2p, vazioTipo = 1;

enum { ILHA_INFO = 0, ILHA_OK, ILHA_ERRO, ILHA_ACENTO };
typedef struct { const char *chave; int tipo; const char *texto; unsigned ms; int comHora; } IlhaAvisoEx;
static char avisoTexto[300], erroTitulo[200], canalId[80], canalNome[80], motivoAddon[80];
static int avisos, tipoAviso, mini, erros;
static const char *dicaAddon, *ultimaDica;
static int filtroBloqueou, semPlanoTeste;
static const char *i18n(const char *s) { return s; }
static const char *ilha_forte(char *d, size_t n, const char *s) { snprintf(d, n, "\x02%s\x02", s); return d; }
static void ilha_avisar_ex(const IlhaAvisoEx *a) {
  avisos++; tipoAviso = a->tipo; snprintf(avisoTexto, sizeof avisoTexto, "%s", a->texto);
}
static const char *player_id_canal(void) { return canalId; }
static const char *player_titulo_canal(void) { return canalNome; }
static int player_mini_ativo(void) { return mini; }
// Como no player: fechar a miniatura encerra a sessao do canal.
static void player_fechar_mini(void) { mini = 0; canalId[0] = canalNome[0] = 0; }
static int xtream_e_id(const char *id) { return !strncmp(id, "xtream:", 7); }
static void motivoCanalXtream(char *t, size_t nt, char *d, size_t nd) {
  snprintf(t, nt, "A assinatura Xtream venceu."); snprintf(d, nd, "x");
}
static void player_erro_fonte(void) { erros++; }
static void player_erro_fonte_motivo(const char *t, const char *d) { ultimaDica = d; erros++; snprintf(erroTitulo, sizeof erroTitulo, "%s", t); }
static int debrid_sem_plano(void) { return semPlanoTeste; }
static int debrid_sem_plano_novo(void) { return 0; }
static const char *debrid_sem_plano_frase(int m) { (void)m; return ""; }
static int debrid_fora_de_cache(void) { return foraDeCache; }
static int debrid_ativo(void) { return 0; }
static int p2p_ativo(void) { return soP2p; }
static int stream_filtro_bloqueou(void) { return filtroBloqueou; }
static int stream_qtd_torrents(void) { return soP2p; }
static int stream_torrents_para_p2p(void) { return 0; }
static int stream_n(void) { return 0; }
static int motivoDebridExpiracao(char *m, size_t n) { (void)m; (void)n; return 0; }
static int addons_motivo_vazio(char *m, size_t n) {
  if (!motivoAddon[0]) return 0;
  snprintf(m, n, "%s", motivoAddon); return 1;
}
static int addons_motivo_vazio_dica(char *m, size_t n, const char **dica) {
  *dica = dicaAddon;
  return addons_motivo_vazio(m, n) ? vazioTipo : 0;
}
static PlayEtapa addons_etapa_vazio(void) { return PE_LIMITE; }
typedef unsigned Uint32;
static Uint32 cartaoSemResposta;
#define SDL_GetTicks() 1u
#include "recorte.inc"

static void canal(const char *id, const char *nome, int naPrevia) {
  snprintf(canalId, sizeof canalId, "%s", id); snprintf(canalNome, sizeof canalNome, "%s", nome);
  mini = naPrevia; avisos = erros = 0; avisoTexto[0] = erroTitulo[0] = motivoAddon[0] = 0;
}

// O registro diz a etapa de cada ramo, so com palavras fixas e numeros.
static void conferirEtapa(const char *etapa) {
  char log[600] = "", esperado[80];
  FILE *f = tmpfile();
  assert(f);
  fflush(stdout);
  int antes = dup(1);
  assert(antes >= 0 && dup2(fileno(f), 1) == 1);
  erroSemFonte();
  fflush(stdout);
  assert(dup2(antes, 1) == 1);
  close(antes);
  rewind(f);
  log[fread(log, 1, sizeof log - 1, f)] = 0;
  fclose(f);
  snprintf(esperado, sizeof esperado, "[fonte] cartao etapa=%s total=0 motivo=0\n", etapa);
  assert(!strcmp(log, esperado));   // a linha inteira: nada do titulo nem do add-on
}
static void etapas(void) {
  canal("", "", 0);
  snprintf(motivoAddon, sizeof motivoAddon, "AddonSecreto https://host.invalid nao respondeu");
  dicaAddon = NULL;
  conferirEtapa("limite");
  vazioTipo = 2; conferirEtapa("offline"); vazioTipo = 1;
  filtroBloqueou = 1; conferirEtapa("filtro"); filtroBloqueou = 0;
  semPlanoTeste = 1; conferirEtapa("plano"); semPlanoTeste = 0;
  foraDeCache = 1; conferirEtapa("cache"); foraDeCache = 0;
  soP2p = 1; conferirEtapa("p2p"); soP2p = 0;
  motivoAddon[0] = 0; conferirEtapa("desconhecida");
  puts("PASS: cada ramo de erroSemFonte registra a etapa certa");
}

int main(void) {
  canal("m3u:1", "TV Fictícia", 1);
  falhaCanalMini(NULL);
  assert(!mini && avisos == 1 && tipoAviso == ILHA_ERRO);
  assert(!strcmp(avisoTexto, "\x02TV Fictícia\x02 · Nenhuma fonte deste canal abriu agora"));

  canal("xtream:1", "TV Fictícia", 1);
  falhaCanalMini(NULL);
  assert(strstr(avisoTexto, "TV Fictícia") && strstr(avisoTexto, "A assinatura Xtream venceu."));

  canal("addon:1", "", 1); snprintf(motivoAddon, sizeof motivoAddon, "O addon não respondeu");
  erroSemFonte();
  assert(!mini && avisos == 1 && !erros && !strcmp(avisoTexto, "O addon não respondeu"));

  // Em tela cheia segue o cartao do canal, sem aviso na ilha.
  canal("m3u:1", "TV Fictícia", 0);
  erroSemFonte();
  assert(!avisos && erros == 1 && !strcmp(erroTitulo, "Nenhuma fonte deste canal abriu agora"));
  puts("PASS: falha de canal na previa avisa pela ilha; tela cheia segue com o cartao");

  canal("", "", 0);
  snprintf(motivoAddon, sizeof motivoAddon, "Limite atingido");
  dicaAddon = "Tente novamente mais tarde";
  assert(erroSemFonte() == dicaAddon && ultimaDica == dicaAddon);
  assert(erros == 1 && !strcmp(erroTitulo, motivoAddon));
  // Filtros e debrid têm precedência sobre o erro informado por um add-on.
  filtroBloqueou = 1;
  assert(!erroSemFonte() && strstr(ultimaDica, "filtros"));
  filtroBloqueou = 0;
  semPlanoTeste = 1;
  assert(!erroSemFonte() && strstr(ultimaDica, "fonte direta"));
  semPlanoTeste = 0;
  dicaAddon = NULL;
  assert(!erroSemFonte() && strstr(ultimaDica, "recarregar"));
  puts("PASS: VOD usa a mesma dica no cartao e na folha, sem sugerir recarga no limite");
  etapas();
  return 0;
}
