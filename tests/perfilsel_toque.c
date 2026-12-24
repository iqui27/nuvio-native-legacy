// Selecionar perfil por toque usa a mesma regra de PIN do controle remoto.
#include <assert.h>
#include <unistd.h>
#include "../src/perfilsel.c"

static ContaPerfil ps[2] = {{.indice = 1}, {.indice = 2, .temPin = 1}};
static int selecionado = 1, total = 2, pinSnapshotConhecido = 1;
const ContaPerfil *perfis_item(int i) { return i >= 0 && i < total ? &ps[i] : NULL; }
int perfis_n(void) { return total; }
int perfis_pin_snapshot_confirmado(void) { return pinSnapshotConhecido; }
uint64_t perfis_identidade_geracao(void) { return 1; }
int perfis_identidade_atual(uint64_t g) { return g == 1; }
uint64_t perfis_sessao_geracao(void) { return 1; }
int perfis_sessao_atual(uint64_t g) { return g == 1; }
int perfis_indice_livre(void) { return total < CONTA_PERFIL_MAX ? total + 1 : 0; }
int ajustes_ps_fundo(void) { return PS_FUNDO_LISTRAS; }
static int editorOpened, editorAdd, editorTV;
void perfisedit_abrir(int opcoes) {
  editorOpened++;
  editorAdd = opcoes & PERFISEDIT_ADICIONAR;
  editorTV = opcoes & PERFISEDIT_FLUXO00;
}
PerfilAcao perfis_acao(int i) {
  if (i < 0 || i >= total) return PERFIL_ACAO_NADA;
  if (ps[i].temPin) return PERFIL_ACAO_PIN;
  return pinSnapshotConhecido ? PERFIL_ACAO_ENTRAR : PERFIL_ACAO_BLOQUEADA;
}
int perfis_acesso_protegido(const ContaPerfil *p) {
  return !p || !pinSnapshotConhecido || p->temPin;
}
int perfis_entrada_autorizada(int i, int pinConfirmado) {
  return i >= 0 && i < total && (pinConfirmado || perfis_acao(i) == PERFIL_ACAO_ENTRAR);
}
void perfis_definir_ativo(int i) { selecionado = i; }
static char pinVisto[16]; static _Atomic int verificacoes;
int perfis_verificar_pin(int i, const char *p) {
  (void)i; snprintf(pinVisto, sizeof pinVisto, "%s", p); atomic_fetch_add(&verificacoes, 1); return 0;
}
SyncEstado sync_estado(void) { return SYNC_FALHOU; }
int main(void) {
  foco = 0; pinDe = -1; preparando = verificando = concluido = 0;
  perfilFocar(1, 2); assert(foco == 1);
  perfilAtivar(1, 2); assert(pinDe == 1 && selecionado == 1 && !concluido);
  perfilAtivar(0, 1); assert(selecionado == 1 && pinDe == 1 && !concluido);
  pinFocar(0, 1); eventoPin(SDLK_RETURN); assert(!strcmp(pin, "1"));
  pinFocar(PS_PIN_ZERO, 1); eventoPin(SDLK_RETURN); assert(!strcmp(pin, "10"));
  pinFocar(PS_PIN_APAGAR, 1); eventoPin(SDLK_RETURN); assert(!strcmp(pin, "1"));
  verificando = 1; int anterior = pinFoco;
  pinFocar(3, 1); assert(pinFoco == anterior);
  verificando = 0; eventoPin(SDLK_ESCAPE); eventoPin(SDLK_ESCAPE); assert(pinDe == -1);

  // #289: no OK key; the 4th digit verifies by itself, number keys type.
  perfilAtivar(1, 2); assert(pinDe == 1 && pinFoco == PS_PIN_INICIO);
  eventoPin(SDLK_1); eventoPin(SDLK_KP_2); eventoPin(SDLK_3);
  assert(!strcmp(pin, "123") && !verificando && atomic_load(&verificacoes) == 0);
  eventoPin(SDLK_BACKSPACE); assert(!strcmp(pin, "12"));
  eventoPin(SDLK_3);
  pinFocar(PS_PIN_ZERO, 1); eventoPin(SDLK_RETURN);   // 4th digit from the pad
  assert(verificando);
  for (int i = 0; i < 2000 && !atomic_load(&resultadoPin); i++) usleep(1000);
  assert(atomic_load(&verificacoes) == 1 && !strcmp(pinVisto, "1230"));
  assert(atomic_load(&resultadoPin) == -1);   // stub says wrong
  eventoPin(SDLK_5); assert(strlen(pin) <= PS_PIN_LEN);  // ignored while checking
  unsigned geracaoAntes = atomic_load(&pinGeracao);
  eventoPin(SDLK_ESCAPE);
  assert(!verificando && !pin[0] && pinDe == 1);
  assert(atomic_load(&pinGeracao) != geracaoAntes && !atomic_load(&resultadoPin));
  PinTarefa *tardia = calloc(1, sizeof *tardia);
  assert(tardia);
  tardia->geracao = geracaoAntes;
  tardia->sessao = 1;
  tardia->indice = 2;
  fioVerificar(tardia);
  assert(atomic_load(&verificacoes) == 1 && !atomic_load(&resultadoPin));
  // The blank cell is never focusable: down from "7" lands on "0", left from
  // "0" stays, and touch on it does nothing.
  pinFoco = 6; eventoPin(SDLK_DOWN); assert(pinFoco == PS_PIN_ZERO);
  eventoPin(SDLK_LEFT); assert(pinFoco == PS_PIN_ZERO);
  pinFocar(PS_PIN_VAZIO, 1); assert(pinFoco == PS_PIN_ZERO);
  eventoPin(SDLK_RIGHT); assert(pinFoco == PS_PIN_APAGAR);
  eventoPin(SDLK_7); eventoPin(SDLK_RETURN); assert(pin[0] == 0);  // delete
  eventoPin(SDLK_ESCAPE); assert(pinDe == -1);
  // PR #1102 R2: Voltar por toque no PIN, sem teclado fisico.
  pinDe = -1; preparando = verificando = concluido = 0;
  selecionado = 1;
  perfilAtivar(1, 2); assert(pinDe == 1);
  eventoPin(SDLK_1); eventoPin(SDLK_2); assert(!strcmp(pin, "12"));
  pinCancelarToque(0, 0);
  assert(pinDe == -1 && !pin[0] && !verificando && !concluido && selecionado == 1);
  perfilAtivar(1, 2); assert(pinDe == 1 && !pin[0]);
  int verificacoesAntes = atomic_load(&verificacoes);
  eventoPin(SDLK_1); eventoPin(SDLK_2); eventoPin(SDLK_3); eventoPin(SDLK_4);
  assert(verificando && atomic_load(&verificacoes) <= verificacoesAntes + 1);
  unsigned geracaoToque = atomic_load(&pinGeracao);
  pinCancelarToque(0, 0);
  assert(pinDe == -1 && !pin[0] && !verificando && !concluido && selecionado == 1);
  assert(atomic_load(&pinGeracao) != geracaoToque);
  usleep(20000);
  assert(!atomic_load(&resultadoPin) && !concluido);
  pinCancelarToque(0, 0); assert(pinDe == -1);
  preparando = 1; pinDe = 1; pinCancelarToque(0, 0); assert(pinDe == 1);
  preparando = 0; pinDe = -1;
  puts("perfilsel R2: Voltar por toque sai do PIN, limpa digitos e invalida a verificacao");
  puts("perfilsel #289: 4th digit verifies, number keys, no OK key, blank cell skipped");
  preparando = 1; perfilAtivar(0, 1); assert(!concluido);
  preparando = 0; perfilAtivar(0, 2); assert(!concluido); // alvo antigo/identidade trocada
  perfilAtivar(0, 1); assert(concluido && selecionado == 1);
  repetir = 0; perfisRetentar(0, 0); assert(!repetir);
  total = 0; perfisRetentar(0, 0); assert(repetir);
  puts("perfilsel toque: PIN, bloqueio durante preparo, identidade e retentativa ok");
  total = 2; concluido = 0;
  pinSnapshotConhecido = 0;
  repetir = 0;
  escolher(0);
  assert(!concluido && selecionado == 1 && pinDe == -1);
  assert(perfilsel_pediu_repetir());
  assert(!perfis_pin_snapshot_confirmado() && perfis_acesso_protegido(&ps[0]));
  pinSnapshotConhecido = 1;
  escolher(0);
  assert(concluido && selecionado == 1);
  concluido = 0;
  assert(nFila() == 3);
  tileAtivar(2, 0); assert(editorOpened == 1 && editorAdd);
  botaoAtivar(1, 0); assert(editorOpened == 2 && !editorAdd && fase == 1);
  preparando = 1; tileAtivar(2, 0); botaoAtivar(1, 0); assert(editorOpened == 2);
  preparando = 0; pinDe = 0; tileAtivar(2, 0); assert(editorOpened == 2);
  pinDe = -1; total = CONTA_PERFIL_MAX;
  assert(nFila() == CONTA_PERFIL_MAX && !podeAdicionar());
  botaoAtivar(0, 0); assert(editorOpened == 2);
  botaoAtivar(1, 0); assert(editorOpened == 3 && !editorAdd && !editorTV);
  p8Ativo = 1;
  botaoAtivar(1, 0); assert(editorOpened == 4 && !editorAdd && editorTV);
  puts("profiles 2.1: add tile, manage footer, capacity and input guards pass");
}
