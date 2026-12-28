// Navegação da estreia e do Começar de produção, sem janela ou conta real.
#include <assert.h>
#include "estreia21_biblioteca.h"
#include "sync.h"
#include "../src/comecar.c"

static int logado, infantil, travado, escolher, pin = 1, gravou;
static uint64_t visita = 1;
static ContaPerfil pessoa = {.indice = 1};
int sessao_logada(void) { return logado; }
int perfis_ativo(void) { return pessoa.indice; }
int perfis_n(void) { return 1; }
int perfis_precisa_escolher(void) { return escolher; }
int perfis_pin_snapshot_confirmado(void) { return pin; }
const ContaPerfil *perfis_item_ativo(void) { return &pessoa; }
uint64_t perfis_identidade_geracao(void) { return visita; }
int perfis_identidade_atual(uint64_t g) { return visita == g; }
int perfil_infantil_ativo(void) { return infantil; }
int perfil_ajustes_travados(int i) { (void)i; return travado; }
const char *i18n(const char *s) { return s; }

static SyncEstado ciclo = SYNC_PRONTO;
static int aplicado = 1, fora, pendente, tentativas, montando, fonteCw, historico = 1;
SyncEstado sync_estado(void) { return ciclo; }
int sync_perfil_pronto(void) { return aplicado; }
int sync_servidor_fora(void) { return fora; }
int sync_historico_pendente(void) { return pendente; }
void sync_iniciar(void) { tentativas++; ciclo = SYNC_RODANDO; }
int desc_montando(void) { return montando; }
void desc_refazer_continuar(void) { montando++; }
int ajustes_cw_fonte(void) { return fonteCw; }
int ajustes_hist_conta(void) { return historico; }

static int tra, smk, falhaT, falhaS, expirado, cancelarT, cancelarS;
static TraEstado estadoT;
static SmkEstado estadoS;
int trakt_ativo(void) { return tra; }
int simkl_ativo(void) { return smk; }
int trakt_continuar_falhou(void) { return falhaT; }
int simkl_continuar_falhou(void) { return falhaS; }
int trakt_sessao_e_morta(void) { return expirado; }
TraEstado traktauth_estado(void) { return estadoT; }
SmkEstado simklauth_estado(void) { return estadoS; }
void traktauth_comecar(void) { estadoT = TRA_PEDINDO; }
void simklauth_comecar(void) { estadoS = SMK_PEDINDO; }
void traktauth_cancelar(void) { cancelarT++; estadoT = tra ? TRA_LIGADO : TRA_PARADO; }
void simklauth_cancelar(void) { cancelarS++; estadoS = smk ? SMK_LIGADO : SMK_PARADO; }

static int origem;
static ImpfEstado importacao;
void importarfluxo_comecar(int i) { origem = i; importacao = IMPF_ESPERA; }
void importarfluxo_cancelar(void) { origem = 0; importacao = IMPF_PARADO; }
int importarfluxo_fonte(void) { return origem; }
ImpfEstado importarfluxo_estado(void) { return importacao; }
int importarfluxo_addons(void) { return origem == IMPF_STREMIO ? 2 : 1; }
int importarfluxo_titulos(void) { return 7; }
int celb_sem_qr(int i) { (void)i; return 0; }
int celb_regerar(int i) { (void)i; return 0; }
void celb_qr_soltar(void) {}

// Dependências do assistente completo. Nenhum painel pode gravar preferências.
char *dados_ler(const char *arq) { (void)arq; return NULL; }
int dados_gravar(const char *arq, const char *s) { (void)arq; (void)s; gravou++; return 1; }
int perfil_infantil_definir(int i, int b) { (void)i; (void)b; abort(); }
int perfis_acesso_protegido(const ContaPerfil *p) { (void)p; return 0; }
int ajustes_rapido_op(const char *s) { (void)s; return -1; }
int ajustes_rapido_passo(int i, int d) { (void)i; (void)d; abort(); }
int ajustes_idioma_passo(int d) { (void)d; abort(); }
NvLook avatar_kit_exemplo(int i) { (void)i; abort(); }
int avatar_store_salvar(int i, NvLook l) { (void)i; (void)l; abort(); }
float gfx_escala_txt(void) { return 1; }
int layout_modo_mobile(void) { return 0; }
void teclado_abrir_fluxo00(int t, const char *s, const char *d, int m, const char *a, const char *v) {
  (void)t; (void)s; (void)d; (void)m; (void)a; (void)v; abort();
}

static E21Quadro q;
static void bloqueado(void) {
  e21_biblioteca_linhas(&q);
  for (int i = 1; i < 5; i++) {
    assert(q.linhas[i].estado == E21_NEUTRO && !e21_biblioteca_abrir(i));
    assert(!comecar_abrir_servico(i));
  }
}

static void painel(int linha, int etapa, int item) {
  assert(e21_biblioteca_abrir(linha) && comecar_aberto());
  assert(comecar_passo() == etapa && comecar_foco() == item);
  Item itens[] = {{0, {0}}, {1, {0}}, {B_VOLTAR, {0}}, {B_PRINC, {0}}, {B_PULAR, {0}}};
  assert(itensServico(itens, 5) == 2 && itens[0].id == item && itens[1].id == B_PRINC);
  assert(!e21_biblioteca_abrir(linha));
}

int main(void) {
  e21_biblioteca_linhas(&q);
  assert(q.nLinhas == 5 && e21_biblioteca_estado() == E21_NEUTRO);
  for (int i = -1; i <= 5; i++) assert(!e21_biblioteca_abrir(i));
  e21_biblioteca_tentar();
  assert(!tentativas);
  logado = 1;
  infantil = 1; bloqueado(); infantil = 0;
  travado = 1; bloqueado(); travado = 0;
  escolher = 1; bloqueado(); escolher = 0;
  pin = 0; bloqueado(); pin = 1;
  assert(!e21_biblioteca_abrir(0) && !e21_biblioteca_abrir(5));
  aplicado = 0;
  assert(e21_biblioteca_estado() == E21_AGUARDA);
  aplicado = 1;
  fora = 1;
  assert(e21_biblioteca_estado() == E21_ALERTA);
  fora = 0;
  pendente = 1;
  assert(e21_biblioteca_resumo(1, 0, 0).estado == E21_ALERTA);
  assert(!strcmp(e21_biblioteca_resumo(1, 1, 1).valor, "Só nesta TV"));
  assert(e21_biblioteca_estado() == E21_ALERTA && logado);
  e21_biblioteca_tentar();
  assert(tentativas == 1 && e21_biblioteca_estado() == E21_AGUARDA);
  ciclo = SYNC_PRONTO;
  assert(e21_biblioteca_estado() == E21_ALERTA);
  pendente = 0;
  assert(e21_biblioteca_estado() == E21_OK);
  historico = 0;
  assert(!strcmp(e21_biblioteca_resumo(0, 0, 1).valor, "Só nesta TV"));

  painel(1, 1, I_STREMIO);
  assert(origem == IMPF_STREMIO);
  ciclo = SYNC_RODANDO;
  pin = 0;
  assert(comecar_servico_permitido()); // revalidação da mesma visita
  visita++;
  assert(!comecar_servico_permitido());
  voltar();
  assert(!comecar_visivel() && !origem && !comecar_importado(1));
  bloqueado();
  ciclo = SYNC_PRONTO;
  pin = 1;
  painel(1, 1, I_STREMIO);
  importacao = IMPF_OK;
  ok();
  painel(2, 1, I_AIO);
  assert(origem == IMPF_AIOM);
  importacao = IMPF_OK;
  foco = B_PRINC;
  ok();
  e21_biblioteca_linhas(&q);
  assert(strstr(q.linhas[1].valor, "2 add-ons e 7 salvos") && strstr(q.linhas[2].valor, "1 add-on."));
  visita++;
  assert(!comecar_importado(1) && !comecar_importado(2));
  painel(2, 1, I_AIO);
  visita++;
  importacao = IMPF_OK;
  ok();
  assert(!comecar_importado(2));

  painel(3, 2, I_TRAKT);
  assert(estadoT == TRA_PEDINDO);
  voltar();
  assert(cancelarT == 1);
  estadoT = TRA_AGUARDANDO;
  painel(3, 2, I_TRAKT);
  voltar();
  assert(cancelarT == 1);  // pedido iniciado em outra tela
  painel(4, 2, I_SIMKL);
  assert(estadoS == SMK_PEDINDO);
  voltar();
  assert(cancelarS == 1);
  painel(4, 2, I_SIMKL);
  estadoS = SMK_ERRO;
  voltar();
  e21_biblioteca_linhas(&q);
  assert(cancelarS == 1 && q.linhas[4].estado == E21_ALERTA);
  tra = smk = 1;
  estadoT = TRA_LIGADO;
  estadoS = SMK_LIGADO;
  e21_biblioteca_linhas(&q);
  assert(q.linhas[3].estado == E21_OK && q.linhas[4].estado == E21_OK);
  assert(!e21_biblioteca_abrir(3) && !e21_biblioteca_abrir(4));
  assert(!strcmp(e21_biblioteca_resumo(1, 0, 1).valor, "Trakt · Simkl"));
  falhaS = 1;
  fonteCw = AJ_CWF_CONTA;
  assert(e21_biblioteca_estado() == E21_OK);
  fonteCw = AJ_CWF_AMBAS;
  e21_biblioteca_linhas(&q);
  assert(q.linhas[3].estado == E21_OK && q.linhas[4].estado == E21_ALERTA);
  e21_biblioteca_tentar();
  assert(montando == 1 && e21_biblioteca_estado() == E21_AGUARDA);
  montando = falhaS = 0;
  falhaT = 1;
  assert(e21_biblioteca_estado() == E21_ALERTA);
  falhaT = 0;
  expirado = 1;
  estadoT = TRA_INVALIDO;
  e21_biblioteca_tentar();
  assert(comecar_aberto() && estadoT == TRA_PEDINDO);
  voltar();
  assert(!comecar_visivel() && !gravou && !decidido && tra && smk && logado);
  comecar_decidir(1);
  assert(comecar_aberto() && comecar_passo() == 0);
  voltar();
  assert(!comecar_aberto() && !gravou);
  puts("estreia21_biblioteca: ok");
  return 0;
}
