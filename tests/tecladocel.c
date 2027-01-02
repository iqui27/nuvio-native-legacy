// A folha "Digitar pelo celular" (src/tecladocel.c) com um celular de mentira: cada fase,
// as saidas, o segredo mascarado, e o texto que so e gravado depois do Salvar.
#include "../src/tecladocel.c"
#include <assert.h>
extern int teclado_teste_fileira(void);
extern void teclado_teste_concluir(void);
static const char *ALFA = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:/.-_";
static Folha folha;
static void tecla(SDL_Keycode k) { SDL_Event e = { 0 }; e.type = SDL_KEYDOWN; e.key.keysym.sym = k; teclado_evento(&e); }
static void anda(float s) { for (int i = 0; i < (int)(s * 60); i++) teclado_atualizar(1.0f / 60, 0); }
static int fase(const char *f) { if (strcmp(tecladocel_teste_fase(), f)) { fprintf(stderr, "fase %s, esperava %s\n", tecladocel_teste_fase(), f); return 0; } return 1; }
static void campoNovo(int senha, const char *valor) {
  teclado_apresentacao(TECLADO_FOLHA_TV);
  teclado_abrir_com("Servidor da conta Xtream", "", 200, ALFA, valor);
  if (senha) teclado_tipo(TECLADO_TIPO_SENHA);
  anda(0.05f);
}
static void monta(void) { teclado_folha_montar(&folha, 9); assert(tfCena(&folha)->pergunta == tecladocel_aberta()); }
int main(void) {
  int n, a[4];
  tecladocel_ligar();
  // Sem companion: o teclado da TV continua como era.
  FK.pode = 0; campoNovo(0, NULL); assert(teclado_teste_fileira() == 0);
  teclado_celular_abrir(); assert(!tecladocel_aberta() && fase("fora")); teclado_esquecer(); tecla(SDLK_ESCAPE); teclado_resultado();
  // Primeira vez: convite, codigo, permissao (foco em Agora nao), escrevendo, voo, chegou, salvar.
  FK.pode = 1; campoNovo(0, NULL);
  assert(teclado_teste_fileira() < 0); tecla(SDLK_RETURN);   // o foco ja comeca no botao do celular
  assert(tecladocel_aberta() && fase("convite") && tecladocel_teste_acao() == A_CONECTAR); monta();
  tecla(SDLK_RETURN); assert(fase("conectar") && FK.iniciou == 1); anda(0.1f); monta();
  assert(!strcmp(C.par.codigo, "482917"));
  FK.estado = COMP_PAR_EXPIRADO; anda(0.05f); n = acoes(a); assert(n == 3 && a[1] == A_REDE);
  tecla(SDLK_RETURN); assert(FK.iniciou == 2 && fase("conectar"));
  FK.estado = COMP_PAR_PENDENTE; anda(0.05f); assert(fase("permitir") && tecladocel_teste_acao() == A_NAO); monta();
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN); assert(FK.decidiu == 1);
  FK.estado = COMP_PAR_CONFIRMANDO; FK.pares = 0; anda(0.1f);
  assert(fase("permitir") && !acoes(a)); monta();
  tecla(SDLK_RETURN); assert(FK.estado == COMP_PAR_CONFIRMANDO);
  FK.estado = COMP_PAR_EXPIRADO; anda(0.1f); assert(fase("conectar") && parFalhou());
  tecla(SDLK_RETURN); FK.estado = COMP_PAR_PENDENTE; anda(0.1f);
  assert(fase("permitir") && tecladocel_teste_acao() == A_NAO);
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN); anda(0.1f); assert(fase("escrevendo")); monta();
  assert(!teclado_campo_receber(teclado_campo_id() + 1, "errado", 1));   // pedido de outro campo
  tecladocel_remetente("Pixel da sala");
  assert(teclado_campo_receber(teclado_campo_id(), "http://tv.exemplo.com:8080", 1));
  assert(teclado_aberto() && fase("voo") && C.nVoo == 26); monta(); anda(1.0f); assert(fase("chegou"));
  for (int i = 1; i < C.nVoo; i++) assert(C.vooX[i] >= C.vooX[i - 1]);   // sem fonte carregada, tudo mede zero
  assert(!strcmp(mostra(), "http://tv.exemplo.com:8080") && !strcmp(C.nome, "Pixel da sala"));
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN); assert(fase("escrevendo") && teclado_aberto());   // corrigir
  assert(teclado_campo_receber(teclado_campo_id(), "http://outro.exemplo.com", 1)); anda(1.0f);
  assert(fase("chegou")); tecla(SDLK_RETURN);
  assert(!teclado_aberto() && !tecladocel_aberta() && teclado_resultado() == TECLADO_PRONTO && !strcmp(teclado_texto(), "http://outro.exemplo.com"));
  // Ja pareado: abre a folha do celular automaticamente e chama sozinho; senha so mostra o fim.
  campoNovo(1, NULL); assert(tecladocel_aberta() && fase("chamando")); monta();
  teclado_celular_abrir(); assert(tecladocel_aberta() && fase("chamando"));   // chamar de novo nao reinicia
  FK.abertos++; anda(0.05f); assert(fase("escrevendo"));
  assert(teclado_campo_receber(teclado_campo_id(), "segredoABCD", 1)); anda(1.0f);
  assert(fase("chegou") && !strstr(mostra(), "segredo") && !strcmp(mostra() + strlen(mostra()) - 4, "ABCD"));
  for (int i = 0; i < C.nVoo - 4; i++) assert(!strcmp(C.voo[i], "•"));
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RETURN);   // usar o controle: o texto fica no teclado
  assert(!tecladocel_aberta() && teclado_aberto() && !strcmp(teclado_texto(), "segredoABCD")); monta();
  assert(!C.nVoo && !C.voo[0][0]);   // nada do segredo sobra na folha
  tecla(SDLK_ESCAPE); teclado_resultado(); teclado_esquecer();
  // Sem resposta em 25 s; chamar de novo; se ele abrir depois, a folha segue.
  campoNovo(0, "abc"); teclado_celular_abrir(); anda(24.5f); assert(fase("chamando")); anda(1.0f); assert(fase("timeout")); monta();
  tecla(SDLK_RETURN); assert(fase("chamando")); anda(25.5f); assert(fase("timeout"));
  FK.abertos++; anda(0.05f); assert(fase("escrevendo"));
  tecla(SDLK_ESCAPE); assert(!tecladocel_aberta() && teclado_aberto() && !strcmp(teclado_texto(), "abc"));   // voltar nao perde o que havia
  // Nenhum celular alcancavel; e Voltar durante a chamada cancela o aviso.
  FK.alcanca = 0; teclado_celular_abrir(); assert(fase("timeout")); tecla(SDLK_ESCAPE);
  FK.alcanca = 1; n = FK.cancelou; teclado_celular_abrir(); assert(fase("chamando")); tecla(SDLK_ESCAPE); assert(FK.cancelou == n + 1);
  // O teclado fechou por outro motivo: a folha vai junto e o pareamento para.
  FK.pares = 0; teclado_celular_abrir(); tecla(SDLK_RETURN); assert(fase("conectar") && FK.estado == COMP_PAR_PRONTO);
  teclado_teste_concluir(); assert(fase("fora") && FK.estado == COMP_PAR_NENHUM);
  // PIN nunca vai para o celular.
  FK.pares = 1; teclado_apresentacao(TECLADO_FOLHA_TV); teclado_abrir_com("PIN", "", 8, "0123456789", NULL); teclado_tipo(TECLADO_TIPO_SENHA); anda(0.05f);
  assert(teclado_teste_fileira() == 0); teclado_celular_abrir(); assert(!tecladocel_aberta());
  puts("tecladocel: PASS");
  return 0;
}
