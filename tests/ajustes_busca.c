/* Settings search still finds every option on screen: by its label and by
 * its old place ("Caminho antigo"), and by the names it had before the
 * ajustes UX rewrite (renomes below). */
#include "../src/ajustes.c"
#include <stdio.h>

static AjusteBuscaResultado res[AJ_N];

// Labels renamed by the ajustes UX work: the old name must still find it.
static const struct { int op; const char *antigo; } renomes[] = {
  { AJ_FONTE_REGEX, "Filtrar fontes pelo nome (regex)" },
  { AJ_LEG_FORCADA, "Só os letreiros quando o áudio já é no seu idioma" },
  { AJ_PLR_CLASSIF, "Classificação indicativa no player" },
  { AJ_PULAR_CREDITOS, "Pular os créditos automaticamente" },
  { AJ_PROXIMO_AUTO, "Tocar o próximo episódio automaticamente" },
  { AJ_JF_LIGADO, "Servidores pessoais (experimental)" },
  { AJ_HIST_CONTA, "Enviar histórico para a conta Nuvio" },
  { -1, NULL },
};

static int acha(const char *q, int op) {
  int i, n = ajustes_buscar(q, res, AJ_N);
  for (i = 0; i < n; i++) if (res[i].op == op) return 1;
  return 0;
}

int main(void) {
  int i, vezes[AJ_N] = { 0 }, ruins = 0, total = 0;
  int vis[AJ_N] = { 0 }, oldLayout = valor[AJ_HOME_LAYOUT];
  for (i = 0; i < AJ_N_TELA; i++)
    if (TELA[i].tipo == IT_OPC && TELA[i].op >= 0 && TELA[i].op < AJ_N) {
      vezes[TELA[i].op]++;
      if (visivelSemMais(i)) vis[TELA[i].op] = 1;
    }
  for (i = 0; i < AJ_N; i++) {
    const char *antigo;
    // the same doors ajustes_buscar keeps shut: not on this TV, or not unlocked
    if (!vezes[i] || !vis[i] || foraDestaPlataforma(i)) continue;
    total++;
    if (rotuloOpcao(i)[0] && !acha(rotuloOpcao(i), i)) { printf("FAIL: label \"%s\" (%s) not found\n", rotuloOpcao(i), CHAVE[i]); ruins++; }
    antigo = uxCaminhoAntigo(i);
    if (antigo && antigo[0] && !acha(antigo, i)) { printf("FAIL: old path \"%s\" (%s) not found\n", antigo, CHAVE[i]); ruins++; }
  }
  for (i = 0; renomes[i].antigo; i++)
    if (!acha(renomes[i].antigo, renomes[i].op)) { printf("FAIL: old name \"%s\" (%s) not found\n", renomes[i].antigo, CHAVE[renomes[i].op]); ruins++; }
  valor[AJ_HOME_LAYOUT] = HOME_LAYOUT_MODERNA;

  if (acha(rotuloOpcao(AJ_FUNDO_DIN), AJ_FUNDO_DIN)) { printf("FAIL: hidden option AJ_FUNDO_DIN appeared in search\n"); ruins++; }
  valor[AJ_HOME_LAYOUT] = oldLayout;
  if (!previaOpenSeek() && acha(rotuloOpcao(AJ_OPENSEEK_SERVIDOR), AJ_OPENSEEK_SERVIDOR)) { printf("FAIL: hidden option AJ_OPENSEEK_SERVIDOR appeared in search\n"); ruins++; }
  if (!previaLocal() && acha(rotuloOpcao(AJ_MINIATURA_RES), AJ_MINIATURA_RES)) { printf("FAIL: hidden option AJ_MINIATURA_RES appeared in search\n"); ruins++; }

  // Wave 2: Search indexes hidden-by-dependency and OPCA advanced items even when
  // Advanced is OFF and parent toggles are OFF.
  valor[AJ_AVANCADAS] = 1; valor[AJ_JF_LIGADO] = 1; valor[AJ_DEBRID_LIGADO] = 1; valor[AJ_SEEKR_LIGADO] = 1;
  if (!acha(rotuloOpcao(AJ_TEX_MB), AJ_TEX_MB)) { printf("FAIL: advanced AJ_TEX_MB missing from search when Avancado OFF\n"); ruins++; }
  if (!acha(rotuloOpcao(AJ_SRV_GUIADO), AJ_SRV_GUIADO)) { printf("FAIL: AJ_SRV_GUIADO missing from search when Servidores OFF\n"); ruins++; }
  if (!acha(rotuloOpcao(AJ_DEBRID_TB), AJ_DEBRID_TB)) { printf("FAIL: AJ_DEBRID_TB missing from search when Debrid OFF\n"); ruins++; }
  if (!acha(rotuloOpcao(AJ_SEEKR_FITA), AJ_SEEKR_FITA)) { printf("FAIL: AJ_SEEKR_FITA missing from search when Seekr OFF\n"); ruins++; }

  // Wave 2: Service action aliases ("Testar TorBox" / "Sair do Plex") populate acao/subacao.
  {
    int n = ajustes_buscar("Testar TorBox", res, AJ_N), achou = 0;
    for (i = 0; i < n; i++) if (res[i].op == AJ_DEBRID_TB && res[i].subacao == 1 && res[i].acao[0]) achou = 1;
    if (!achou) { printf("FAIL: Testar TorBox alias missing subacao=1\n"); ruins++; }
    n = ajustes_buscar("Sair do Plex", res, AJ_N); achou = 0;
    for (i = 0; i < n; i++) if (res[i].op == AJ_PX_ENTRAR && res[i].subacao == 2 && res[i].acao[0]) achou = 1;
    if (!achou) { printf("FAIL: Sair do Plex alias missing subacao=2\n"); ruins++; }
  }

  if (ruins) return 1;
  printf("PASS: search finds all %d options on screen + Wave 2 hidden/alias hits.\n", total);
  return 0;
}
