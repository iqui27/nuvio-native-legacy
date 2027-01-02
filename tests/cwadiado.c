// "Adiar por 7 dias": so esconde o cartao de Continuar, com prazo. Dados em
// memoria, por nome de arquivo (como cwoculto.c).
#include "progresso.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *arqs[4]; static char nomes[4][32];
static int perfil = 1, sinais;
static long long agora = 1798000000000LL;
static int slot(const char *n, int criar) {
  int i;
  for (i = 0; i < 4; i++) if (nomes[i][0] && !strcmp(nomes[i], n)) return i;
  if (!criar) return -1;
  for (i = 0; i < 4; i++) if (!nomes[i][0]) { snprintf(nomes[i], 32, "%s", n); return i; }
  return -1;
}
char *dados_ler(const char *n) { int i = slot(n, 0); return i >= 0 && arqs[i] ? strdup(arqs[i]) : NULL; }
static int semDisco;
int dados_gravar(const char *n, const char *c) { if (semDisco) return 0; int i = slot(n, 1); free(arqs[i]); arqs[i] = strdup(c); return 1; }
int dados_apagar(const char *n) { int i = slot(n, 0); if (i >= 0) { free(arqs[i]); arqs[i] = NULL; } return 1; }
int perfis_ativo(void) { return perfil; }
static long long relogio(void) { return agora; }
static void sinal(const char *imdb) { (void)imdb; sinais++; }   // o Farol

static int escondido(const char *id, long long ms) {
  int a = prog_oculto_vence(id, ms);
  assert(a == prog_adiado_vence(id, ms));
  assert(!prog_removido_vence(id, ms));   // adiar nao e remover
  return a;
}

int main(void) {
  ProgRegistro r;
  long long t0, visto;
  prog_definir_relogio(relogio);
  prog_ao_retirar(sinal);
  // Serie no meio do episodio, e um filme.
  assert(prog_gravar_local("tt100", 1, 3, 600.0, 3000.0, 1));
  assert(prog_gravar_local("tt200", 0, 0, 900.0, 6000.0, 1));
  visto = agora;
  agora += 60000;
  assert(!escondido("tt100:1:3", visto));
  t0 = agora;
  assert(prog_adiar_continuar("tt100:1:3", visto) == t0 + PROG_ADIAR_MS);
  assert(prog_adiar_continuar("tt200", visto) == t0 + PROG_ADIAR_MS);
  assert(escondido("tt100:1:3", visto) && escondido("tt200", visto));
  // Episodio novo: o "a seguir" chega com o instante do ultimo visto (ou sem
  // nenhum) e continua fora.
  assert(escondido("tt100:1:4", visto) && escondido("tt100:1:4", 0));
  // Progresso intacto, nada contado como remocao nem recusa no Farol.
  { char ch[48]; prog_chave(ch, sizeof ch, "tt100", 1, 3);
    assert(prog_por_chave(ch, &r) && r.posSeg == 600.0 && r.durSeg == 3000.0); }
  assert(sinais == 0);
  assert(!prog_oculto_soltar("tt100", 0));
  // Outro perfil nao ve.
  perfil = 2; assert(!escondido("tt100", visto)); perfil = 1;
  // Reabrir o app: relido do disco.
  prog_invalidar();
  assert(escondido("tt100", visto) && escondido("tt200", visto));
  // Desfazer.
  prog_adiar_desfazer("tt200");
  assert(!escondido("tt200", visto) && escondido("tt100", visto));
  prog_invalidar(); assert(!escondido("tt200", visto));
  // Progresso mais novo de outro aparelho: no cartao remoto ou no sync.
  assert(!escondido("tt100", t0 + 5000));
  assert(prog_adiar_continuar("tt400", visto));
  assert(escondido("tt400", 0));
  { ProgRegistro rem;
    memset(&rem, 0, sizeof rem);
    snprintf(rem.contentId, sizeof rem.contentId, "tt400");
    rem.posSeg = 1200; rem.durSeg = 6000; rem.lastWatchedMs = agora + 1000;
    assert(prog_aplicar_remoto(&rem));
    assert(!escondido("tt400", 0)); }
  // Relogio do servidor a frente do da TV: o proprio cartao adiado nao volta.
  assert(prog_adiar_continuar("tt300", agora + 30000));
  assert(escondido("tt300", agora + 30000));
  assert(!escondido("tt300", agora + 30001));
  // Assistir nesta TV devolve na hora, mesmo com o relogio dela atras.
  assert(prog_adiar_continuar("tt300", agora + 30000));
  assert(prog_gravar_local("tt300", 0, 0, 100.0, 5000.0, 1));
  assert(!escondido("tt300", 0));
  // Titulo de servidor pessoal: nao grava ponto, mas solta.
  assert(prog_adiar_continuar("jf:abc", 0));
  assert(escondido("jf:abc", 0));
  assert(!prog_gravar_local("jf:abc", 0, 0, 100.0, 5000.0, 1));
  assert(!escondido("jf:abc", 0));
  // Prazo: 7 x 24 h exatas.
  agora = t0 + PROG_ADIAR_MS - 1; assert(escondido("tt100", visto));
  agora = t0 + PROG_ADIAR_MS;     assert(!escondido("tt100", visto));
  // Salto enorme para a frente, ou para tras: aparece.
  agora = t0 + 3650LL * 86400000; assert(!escondido("tt100", visto));
  agora = t0 - 30 * 60000;        assert(escondido("tt100", visto));   // ajuste pequeno
  agora = t0 - 2 * 3600000;       assert(!escondido("tt100", visto));
  agora = 0;                      assert(!escondido("tt100", visto));
  agora = t0;                     assert(escondido("tt100", visto));
  // Arquivo corrompido ou ausente: nada escondido, sem cair.
  dados_gravar("cwadiado.txt", "lixo\n1\t\t\t\n\t\n1\ttt900\tx\n");
  prog_invalidar();
  assert(!escondido("tt900", 0) && !escondido("tt100", visto));
  dados_apagar("cwadiado.txt"); prog_invalidar();
  assert(!escondido("tt100", visto));
  // Teto de 64: cheio, sai o mais velho.
  { char id[16]; int i;
    for (i = 0; i < 65; i++) {
      snprintf(id, sizeof id, "tt%d", 1000 + i);
      agora = t0 + i;
      assert(prog_adiar_continuar(id, 0));
    }
    assert(!escondido("tt1000", 0) && escondido("tt1001", 0) && escondido("tt1064", 0)); }
  // Id longo de addon: duas obras com o mesmo comeco nao se confundem.
  agora = t0;
  assert(prog_adiar_continuar("catalogo:minha-serie-favorita-a", 0));
  assert(escondido("catalogo:minha-serie-favorita-a", 0));
  assert(!escondido("catalogo:minha-serie-favorita-b", 0));
  prog_invalidar(); assert(escondido("catalogo:minha-serie-favorita-a", 0));
  agora = t0 + 10;
  assert(prog_gravar_local("catalogo:minha-serie-favorita-a", 0, 0, 100.0, 5000.0, 1));
  assert(!escondido("catalogo:minha-serie-favorita-a", 0));
  // Adiar de novo sem instante (app.c soltando a faixa) nao perde o que foi
  // visto do servidor adiantado, nem o ponto.
  { ProgAdiado p;
    assert(prog_adiar_continuar("tt500", agora + 30000));
    memset(&p, 0, sizeof p);
    p.pct = 40; p.restanteMin = 60; p.pontoMs = agora + 30000;
    prog_adiar_guardar("tt500", &p);
    assert(prog_adiar_continuar("tt500", 0));
    assert(escondido("tt500", agora + 30000));
    prog_invalidar();
    assert(prog_adiar_ler("tt500", &p) && p.visto == agora + 30000 && p.pct == 40 &&
           p.restanteMin == 60 && p.pontoMs == agora + 30000); }
  // Disco cheio: nada fica adiado nem na memoria.
  semDisco = 1;
  assert(!prog_adiar_continuar("tt600", 0));
  assert(!escondido("tt600", 0));
  semDisco = 0;
  // Logout apaga tudo.
  prog_esquecer_tudo();
  assert(!escondido("tt1064", 0));
  assert(!dados_ler("cwadiado.txt"));
  assert(sinais == 0);
  printf("cwadiado: ok\n");
  return 0;
}
