#include <errno.h>
#define main controle_filme
#include "roteador404.c"
#undef main

static void aguardar_ate(uint64_t alvo) {
  struct timespec t = {(time_t)(alvo/1000000), (long)(alvo%1000000)*1000};
  int e;
  while ((e = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &t, NULL)) == EINTR) {}
  assert(!e);
}

static int recua(unsigned ms, int falhou) {
  FontevoltaSinais g = {.carregando = 1, .desdeMs = ms, .falhou = falhou,
                        .conferencia = fontevolta_conferencia()};
  int d = fontevolta_decidir(&g, NULL);
  assert(d == FV_ESPERAR || d == FV_RECUAR);
  return d == FV_RECUAR;
}
static long rel(uint64_t t) {
  return t ? (long)(t - rv100.origem) : -1;
}

int main(int argc, char **argv) {
  assert(argc == 8);
  fase = "volta"; caso = argv[1]; porta = atoi(argv[2]);
  int modo = atoi(argv[3]), intervalo = atoi(argv[4]), maxima = atoi(argv[5]);
  int orcamento = atoi(argv[6]), prova = atoi(argv[7]);
  assert(modo >= 0 && modo <= 3 && intervalo >= 1000 && intervalo <= 20000);
  configurar(maxima, 0);
  if (eh("manual")) assert(fontepref_guardar(filme, &fontes[0]));
  assert(ler() == RV_RECUO_HD);
  if (eh("antigo")) {
    fontevolta_guardar(filme, lab_conta(), 1, &salva, 0, SDL_GetTicks());
    assert(ler() == RV_SEM_ORIGEM);
  }
  assert(salva.altura == 1080 && salva.addonChave[0]);
  abrir_ficha();
  rv100.porta = porta; rv100.modo = modo; rv100.orcamento = orcamento;
  fontevolta_definir_sonda_prazo(lab_conferencia_cronometrada);
  int cancelar = eh("voltar") || eh("perfil") || eh("sessao") || eh("novo_pedido");
  int mudar = cancelar || eh("lista") || eh("revisao") || eh("manual_apos");
  uint64_t mudanca = 0, retorno = 0;
  uint64_t t0 = rv100.origem = rv_micros();
  acionar();
  if (entregas) retorno = rv_micros();
  int usou = rv100.viva;
  assert(usou == (modo && prova));
  uint64_t proxima = t0 + intervalo;
  // O vigia de erro da reserva é consultado nos mesmos quadros nos três braços.
  // Uma nova busca encerra a medição sem acionar outro player.
  while (((!retorno && !rv100.semURL) || rv100.viva || (mudar && !mudanca) ||
          ((rv100.semURL || rv100.tardia) && (aguardandoFonte || fioFonteVivo)) ||
          (!cancelar && voltaAtiva && altura() == 1080 && fontevolta_conferencia() != FV_OK)) &&
         rv_micros() - t0 < 3000000) {
    aguardar_ate(proxima);
    uint64_t agora = rv_micros();
    proxima = agora + intervalo;
    if (mudar && !mudanca && agora - t0 >= 25000) {
      mudanca = agora;
      if (eh("voltar")) { abertoLab = 0; limparFonteVOD(); }
      if (eh("perfil")) { perfilLab = 2; fontevolta_esquecer("perfil"); }
      if (eh("sessao")) { perfis_invalidar_sessao(); fontevolta_esquecer("sessao"); }
      if (eh("novo_pedido")) novaGeracaoFonte();
      if (eh("lista")) {
        unsigned g = stream_lista_geracao();
        stream_definir_lista(fontes, qtd);
        assert(g != stream_lista_geracao());
      }
      if (eh("revisao")) {
        unsigned g = stream_lista_geracao(), r = stream_lista_revisao();
        assert(stream_marcar_fora_cache_url(fontes[1].url));
        assert(g == stream_lista_geracao() && r != stream_lista_revisao());
      }
      if (eh("manual_apos")) assert(fontepref_guardar(filme, &fontes[0]));
    }
    if ((cancelar && mudanca) || (entregas && !rv100.tardia)) {
      rv_acompanhar();
      if (!cancelar && entregas && voltaAtiva) vigiarFonteGuardada();
    } else app_atualizar(0, SDL_GetTicks());
    if (!retorno && entregas) retorno = rv_micros();
    if (cancelar && mudanca && !rv100.viva) break;
  }
  assert(!rv100.viva && entregas <= 1 && aberturasLab == 1);
  int voltas = 0;
  uint64_t saida = 0;
  if (rv100.semURL || rv100.tardia) {
    assert(entregas == rv100.tardia && !!retorno == rv100.tardia && !aguardandoFonte && !fioFonteVivo && modo == LAB_GUARDA);
    assert(stream_folha_aberta() && !voltaAtiva && !fontevolta_pegar(filme, lab_conta(), 1, SDL_GetTicks(), NULL));
    assert(fontesmortas_idade(&fontes[0]) < 0 && fontesmortas_idade(&fontes[1]) < 0);
    assert(!atomic_load(&rv100.extras));
    saida = rv_micros();
    unsigned g = stream_lista_geracao();
    for (voltas = 0; voltas < 120; ++voltas) {
      app_atualizar(0, SDL_GetTicks());
      assert(entregas == rv100.tardia && !aguardandoFonte && !fioFonteVivo && !rv100.viva);
      assert(aberturasLab == 1 && !voltaAtiva && g == stream_lista_geracao());
      assert(!atomic_load(&rv100.extras));
    }
    assert(stream_folha_aberta());
  }
  else if (cancelar && usou) assert(!entregas && !retorno && mudanca);
  else {
    assert(entregas == 1 && retorno && (altura() == 1080 || altura() == 2160));
    if (!usou || mudar || eh("dupla") || eh("dupla_tardia") || eh("aviso") ||
        eh("intervalo") || eh("mime") || eh("truncada") || eh("grande") || eh("sem_206") || eh("erro4"))
      assert(altura() == 1080);
  }
  assert((!entregas && !rv_entrega) || (entregas && rv_entrega >= t0 && retorno >= rv_entrega));
  // Deixar os dois fios terminarem para medir liberação, depois de medir URL.
  int espera_hd = (modo >= LAB_JUNTAS && usou) || altura() == 1080;
  int expirada = eh("dupla") || eh("dupla_tardia") || eh("expira_hd") || eh("hd_antes_404") || eh("hd_500");
  uint64_t limite = rv_micros() + 7000000;
  while (espera_hd && (!atomic_load(&rv100.fimHD) || fontevolta_conferencia() == FV_CONFERINDO) &&
         rv_micros() < limite) SDL_Delay(1);
  uint64_t fimHD = atomic_load(&rv100.fimHD);
  assert(atomic_load(&rv100.iniciouHD) == espera_hd && !!fimHD == espera_hd);
  int sonda_hd = fontevolta_conferencia();
  int r150 = -1, r30000 = -1, r30001 = -1, e150 = -1;
  if (altura() == 1080 && !cancelar) {
    assert(sonda_hd == (expirada ? FV_FALHOU : FV_OK));
    assert(atomic_load(&rv100.resultadoHD) == !expirada);
    if (usou && modo >= LAB_JUNTAS) assert(rv100.compartilhada);
    r150 = recua(150, 0); r30000 = recua(30000, 0);
    r30001 = recua(30001, 0); e150 = recua(150, 1);
    assert(r150 == expirada && r30000 == expirada && r30001 && e150);
    // Sem quadro, duração ou erro do player. Rodar o vigia verdadeiro.
    assert(!prontoLab && !erroLab);
    if (!expirada && !rv100.recuou) vigiarFonteGuardada();
    if (expirada) {
      assert(rv100.recuou && !voltaAtiva && aguardandoFonte == !rv100.tardia);
      assert(fontesmortas_idade(&fontes[0]) < 0);
    } else assert(!rv100.recuou);
  }
  if (altura() == 2160) {
    assert(usou && rv100.ok && rv100.status == 206 && !rv100.erro);
    assert(rv100.terminou - t0 < (uint64_t)orcamento * 1000);
    assert(modo < LAB_JUNTAS || lab_hd_vencida() || rv100.terminou < fimHD);
    assert(sonda_hd == FV_NADA && !rv100.recuou);
  }
  if (cancelar && usou) assert(sonda_hd == FV_NADA);
  if (espera_hd) assert(atomic_load(&rv100.statusHD) == (eh("hd_500") ? 500 : expirada ? 404 : 206));
  if (modo == LAB_GUARDA && usou && altura() == 1080 && lab_hd_vencida()) {
    // A conferência não pode adivinhar a resposta futura de uma HD lenta.
    assert(rv100.decidiuEm <= fimHD && rv100.tardia);
  }
  if (rv100.semURL || rv100.tardia) {
    assert(rv100.recuou && atomic_load(&rv100.statusHD) == 404);
    assert(rv100.descartes == (rv100.dupla404 ? 2 : 1));
  }
  assert(entregas <= 1);
  printf("LAB %d,%d,%d,%ld,%ld,%ld,%ld,%ld,%ld,%ld,%d,%d,%d,%llu,%d,%d,%d,%ld,%ld,%ld,%ld,%d,%d,%d,%d,%d,%d,%d,%d,%d,%ld,%d\n",
    altura(), entregas, usou, rel(rv100.inicio), rel(rv100.decidiuEm), rel(rv_entrega), rel(retorno),
    rel(atomic_load(&rv100.comecoHD)), rel(fimHD), rel(rv100.terminou), rv100.status, rv100.erro,
    rv100.ok, (unsigned long long)rv100.bytes, sonda_hd, atomic_load(&rv100.resultadoHD),
    rv100.compartilhada, rel(mudanca), rel(rv100.cancelou),
    rv100.cancelou ? (long)rv100.terminou - (long)rv100.cancelou : -1,
    rel(rv100.recuou), r150, r30000, r30001, e150, atomic_load(&rv100.statusHD),
    rv100.semURL, rv100.dupla404, rv100.descartes, voltas, rel(saida), atomic_load(&rv100.extras));
  return 0;
}
