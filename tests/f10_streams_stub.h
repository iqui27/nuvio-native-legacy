/* As suítes usam a folha de Fontes sem o OSD novo por padrão.
 * O desenho do OSD compartilha o mesmo corpo de funcao e precisa ligar. */
#ifndef F10_STREAMS_STUB_H
#define F10_STREAMS_STUB_H

int ajustes_player_foco, gfx_sobre_claro;
static int osdNovoTeste;
int player_osd_novo(void) { return osdNovoTeste; }
void player_pedir_ajustes_fonte(void) {}

void plrui_foco_lista(GfxRect r, float raio, float a) {}
void plrui_linha_foco_aro(GfxRect r, float raio, float a) {}
PlruiSobre plrui_sobre_ini(int on) {
  PlruiSobre anterior = { gfx_sobre_claro, gfx_opacidade_grupo };
  gfx_sobre_claro = on ? ajustes_player_foco : 0;
  return anterior;
}
void plrui_sobre_fim(PlruiSobre *anterior) {
  gfx_sobre_claro = anterior->tinta;
  gfx_opacidade_grupo = anterior->opac;
}

void ftv_item_ini(GfxRect r, float f) {}
void ftv_item_fim(void) {}
void ftv_cartao(GfxRect r, float raio, float f, float cresce, float a) {}
void ftv_linha(GfxRect r, float raio, float f, float a) {}
void ftv_foco(FtvMola *m, int on, float dt) { m->x = on ? 1.f : 0.f; }
int ftv_tinta(float f) { return 243; }
float ftv_texto(TxtEstilo e, const char *s, float x, float y, float max, int al,
                float f, float forca, float a) { return 0; }
void ftv_icone(const char *ic, float x, float y, float tam, float f, float forca, float a) {}
float ftv_viva_luz(GfxRect r, float f, float a) { return f; }
void ftv_viva_textos(float f, float *curto, float *completo) { *curto = 1 - f; *completo = f; }

// O worker testa o mapeamento do HTTP. Aqui a folha real combina a causa
// publicada e a dica, sem incentivar uma nova consulta durante a pausa.
static const char *motivoTeste, *dicaTeste;
static int repeteTeste;
static int diagnosticosTeste;
int addons_motivo_vazio_dica(char *dst, unsigned tam, const char **dica) {
  diagnosticosTeste++;
  if (dica) *dica = dicaTeste;
  if (!motivoTeste) return addons_motivo_vazio(dst, tam);
  snprintf(dst, tam, "%s", motivoTeste);
  return repeteTeste ? 2 : 1;
}

static void test_f10_orientacao_vazia(void) {
  char frase[200];
  assert(n == 0);
  motivoTeste = "Limite atingido";
  dicaTeste = "Tente novamente mais tarde";
  int voltar;
  const char *texto = fraseFolhaVazia(frase, sizeof frase, &voltar);
  assert(voltar);
  assert(!strcmp(texto, "Limite atingido. Tente novamente mais tarde"));
  assert(!strstr(texto, "Recarregar") && !strstr(texto, ".."));
  // Sem internet: a causa ja termina em ponto e o Recarregar continua.
  repeteTeste = 1;
  motivoTeste = "A TV está sem internet.";
  dicaTeste = "Confira a internet da TV.";
  texto = fraseFolhaVazia(frase, sizeof frase, &voltar);
  assert(!strcmp(texto, "A TV está sem internet. Confira a internet da TV."));
  assert(!voltar);
  repeteTeste = 0;
  motivoTeste = "Exemplo não respondeu";
  dicaTeste = NULL;
  texto = fraseFolhaVazia(frase, sizeof frase, &voltar);
  assert(!voltar);
  assert(!strcmp(texto, "Exemplo não respondeu. Use Recarregar para tentar novamente."));
  motivoTeste = NULL;
  puts("PASS: test_f10_orientacao_vazia");
}
#endif
