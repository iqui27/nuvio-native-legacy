// Exercício isolado de mudança de contexto durante o diagnóstico HTTP 404.
// A primeira sonda de cada URL usa a pilha real. Se a seleção de recuo
// pedir outra resolução, registrá-la e negar localmente, antes da rede.
#define __real_rede_url_final_tipo lab_rede_sem_repeticao
#define main controle_filme
#include "roteador404.c"
#undef main
#undef __real_rede_url_final_tipo

extern int __real_rede_url_final_tipo(const char *, int, const char *const *, char *,
                                      unsigned, int *, char *, unsigned, long *);
static _Atomic int repetirHD, repetir4;
int lab_rede_sem_repeticao(const char *url, int seg, const char *const *cab,
                            char *dst, unsigned n, int *http, char *mime, unsigned m, long *corpo) {
  if (lab_hd_local)
    return __real_rede_url_final_tipo(url, seg, cab, dst, n, http, mime, m, corpo);
  if (!strcmp(url, fontes[0].url)) atomic_fetch_add(&repetirHD, 1);
  else if (!strcmp(url, fontes[1].url)) atomic_fetch_add(&repetir4, 1);
  else assert(!"URL estranha");
  if (dst && n) *dst = 0;
  if (http) *http = 404;
  if (mime && m) *mime = 0;
  if (corpo) *corpo = -1;
  return 0;
}

static void mudar(void) {
  if (eh("voltar")) { abertoLab = 0; limparFonteVOD(); }
  else if (eh("perfil")) { perfilLab = 2; fontevolta_esquecer("perfil"); }
  else if (eh("sessao")) { perfis_invalidar_sessao(); fontevolta_esquecer("sessao"); }
  else if (eh("novo_pedido")) novaGeracaoFonte();
  else if (eh("lista")) {
    unsigned g = stream_lista_geracao();
    stream_definir_lista(fontes, qtd);
    assert(g != stream_lista_geracao());
  } else if (eh("revisao")) {
    unsigned g = stream_lista_geracao(), r = stream_lista_revisao();
    assert(stream_marcar_fora_cache_url(fontes[1].url));
    assert(g == stream_lista_geracao() && r != stream_lista_revisao());
  } else if (eh("manual_apos")) assert(fontepref_guardar(filme, &fontes[0]));
  else if (eh("imagem")) prontoLab = 1;
  else assert(eh("inalterada"));
}

static long rel(uint64_t t) {
  return t ? (long)(t - rv100.origem) : -1;
}

int main(int argc, char **argv) {
  assert(argc == 5);
  fase = "volta"; caso = argv[1]; porta = atoi(argv[2]);
  int maxima = atoi(argv[3]), momento = atoi(argv[4]);
  int fim = eh("voltar") || eh("perfil") || eh("sessao") || eh("novo_pedido");
  configurar(maxima, 0);
  assert(ler() == RV_RECUO_HD && salva.altura == 1080);
  abrir_ficha();
  rv100.porta = porta; rv100.modo = LAB_GUARDA; rv100.orcamento = 100;
  fontevolta_definir_sonda_prazo(lab_conferencia_cronometrada);
  uint64_t t0 = rv100.origem = rv_micros();
  acionar();
  assert(rv100.viva && !entregas && aberturasLab == 1);
  assert(momento >= 0 && momento <= 2 && !(fim && momento == 2));
  // 0. HD recusada, 4K inconclusiva. 1. 4K recusada, HD pendente.
  // 2. HD enviada após a janela, ainda sem resposta HTTP.
  while ((momento == 0 ? !lab_hd_vencida() :
          momento == 1 ? !atomic_load(&rv100.fim) : !entregas) && rv_micros() - t0 < 500000) {
    if (momento == 2) app_atualizar(0, SDL_GetTicks());
    SDL_Delay(1);
  }
  uint64_t alteracao = rv_micros();
  assert((momento != 0 || (lab_hd_vencida() && !atomic_load(&rv100.fim))) &&
         (momento != 1 || (rv100.status == 404 && !atomic_load(&rv100.fimHD))) &&
         (momento != 2 || (entregas == 1 && altura() == 1080 && !atomic_load(&rv100.fimHD))));
  assert(momento == 2 || alteracao - t0 < 100000);
  mudar();
  // Encerramentos de tela ou sessão invalidam o trabalho e não simulam a próxima tela.
  for (int i = 0; i < 3000; ++i) {
    if (fim) rv_acompanhar();
    else if (entregas && voltaAtiva) { rv_acompanhar(); vigiarFonteGuardada(); }
    else app_atualizar(0, SDL_GetTicks());
    if (!rv100.viva && !aguardandoFonte && !fioFonteVivo && !voltaAtiva &&
        (fim || entregas || stream_folha_aberta())) break;
    SDL_Delay(1);
  }
  assert(!rv100.viva && !aguardandoFonte && !fioFonteVivo && !voltaAtiva && aberturasLab == 1);
  if (!fim) {
    for (int i = 0; i < 120; ++i) app_atualizar(0, SDL_GetTicks());
    assert(!aguardandoFonte && !fioFonteVivo && !rv100.viva && aberturasLab == 1);
  }
  uint64_t maximo = rv_micros() + 1000000;
  while ((!atomic_load(&rv100.fimHD) || fontevolta_conferencia() == FV_CONFERINDO) && rv_micros() < maximo)
    SDL_Delay(1);
  assert(lab_hd_vencida() && atomic_load(&rv100.iniciouHD) == 1);
  int tentativas = atomic_load(&repetirHD) + atomic_load(&repetir4);
  assert(atomic_load(&rv100.extras) == tentativas);
  assert(entregas <= 1 && (altura() == 1080 || !entregas));
  if (fim) assert(!entregas && !tentativas && !rv100.semURL && !rv100.tardia && !rv100.descartes);
  if (eh("imagem")) assert(entregas == 1 && !tentativas && !rv100.recuou && !stream_folha_aberta());
  if (eh("manual_apos")) assert(fontepref_do_titulo(filme));
  if (momento == 0) assert(!entregas && !rv100.descartes);
  if (eh("inalterada")) assert(!tentativas && rv100.descartes == 2 && stream_folha_aberta());
  printf("LAB %ld,%ld,%ld,%ld,%ld,%ld,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
    rel(alteracao), rel(rv100.decidiuEm), rel(rv100.terminou), rel(atomic_load(&rv100.fimHD)),
    rel(rv_entrega), rel(rv100.recuou), rv100.status, rv100.erro, atomic_load(&rv100.statusHD),
    rv100.semURL, rv100.tardia, rv100.descartes, entregas, altura(), !!stream_folha_aberta(),
    atomic_load(&repetirHD), atomic_load(&repetir4), !!fontepref_do_titulo(filme),
    fontesmortas_idade(&fontes[0]) >= 0, fontesmortas_idade(&fontes[1]) >= 0);
  return 0;
}
