// Ajustes e camada de arquivos de produção. Só as pastas temporárias são novas.
#include "estreia21_ajustes_sync.inc"
#include <pthread.h>
#ifndef _WIN32
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

static void igual(const char *nome, const char *esperado) {
  char *texto = dados_ler(nome);
  assert(texto && esperado && !strcmp(texto, esperado));
  free(texto);
}

static void contem(const char *nome, const char *campo) {
  char *texto = dados_ler(nome);
  assert(texto && strstr(texto, campo));
  free(texto);
}

static void caminhoTeste(char *caminho, const char *nome) {
  assert(dados_caminho(caminho, NVT_MAX, nome));
}

static void escolher(int linha, int alvo) {
  for (int n = 0; n < 64 && e21_ajustes_valor(linha) != alvo; n++)
    e21_ajustes_passo(linha, 1);
  assert(e21_ajustes_valor(linha) == alvo);
}

static void instalar(void) {
  assert(perfis_n() == 0 && !ajustes_migrar_escopo());
  assert(ajustes_escopo_migrado() == 0 && e21_ajustes_ler());
  assert(nLingua == ling_opcao_n());
  int ultimo = ling_opcao_n() - 1;
  assert(!strcmp(ling_opcao_codigo(ultimo), "es-es"));
  escolher(E21_AUDIO, ultimo);
  escolher(E21_LEGENDA, 31);
  assert(e21_ajustes_salvar());
  assert(!dados_ler("ajustes-p1.txt") && !dados_ler("ajustes-escopo.txt"));
  ajustes_dir(dados_dir());
  assert(!strcmp(ling_audio(), "es-es") && !strcmp(ling_legenda(), "hr"));
  assert(dados_apagar("idiomas-206.txt"));
  // A migração de desenvolvimento não podia ter gravado a variante 36.
  ajustes_dir(dados_dir());
  assert(!strcmp(ling_audio(), "es-es"));
}

static void contorno(void) {
  // A TV ainda não tem a marca da 2.1. Um perfil truncado não é um prefixo
  // válido e nenhum dos demais arquivos pode ser publicado antes dele.
  assert(dados_apagar("contorno-21.txt"));
  const char binario[] = "vidroContornoLocal 0\n\0audioIdioma 36\n";
  const char *inteiro = "vidroContornoLocal 0\r\naudioIdioma 36\r\n";
  assert(dados_gravar("ajustes-p1.txt", inteiro));
  char caminho[NVT_MAX];
  caminhoTeste(caminho, "ajustes-p2.txt");
  FILE *f = fopen(caminho, "wb");
  assert(f && fwrite(binario, 1, sizeof binario - 1, f) == sizeof binario - 1 && !fclose(f));
  ajustes_dir(dados_dir());
  assert(contornoPendente && !dados_ler("contorno-21.txt"));
  size_t tam;
  char *bruto = dados_ler_bytes("ajustes-p2.txt", &tam, NULL);
  assert(bruto && tam == sizeof binario - 1 && !memcmp(bruto, binario, tam));
  free(bruto);
  igual("ajustes-p1.txt", inteiro);
  assert(dados_gravar("ajustes-p2.txt", inteiro));
  caminhoTeste(caminho, "ajustes-p2.txt.tmp");
  assert(!mkdir(caminho, 0700));
  ajustes_dir(dados_dir());
  assert(contornoPendente && !dados_ler("contorno-21.txt"));
  igual("ajustes-p1.txt", inteiro);
  igual("ajustes-p2.txt", inteiro);
  assert(!rmdir(caminho));
  ajustes_dir(dados_dir());
  assert(!contornoPendente);
  igual("contorno-21.txt", "1\n");
  igual("ajustes-p1.txt", "vidroContornoLocal 1\r\naudioIdioma 36\r\n");
  igual("ajustes-p2.txt", "vidroContornoLocal 1\r\naudioIdioma 36\r\n");
  assert(dados_apagar("ajustes-p1.txt") && dados_apagar("ajustes-p2.txt"));
}

static void migrar(void) {
  valor[AJ_AUD_LINGUA] = LING_OPC_ORIGINAL;
  valor[AJ_LEG_LINGUA] = 2;
  valor[AJ_VIDRO] = 0;
  valor[AJ_FOCO_ESTILO] = 0;
  valor[AJ_ANIM] = 2;
  valor[AJ_IDIOMA] = IDIOMA_PT + 1;
  assert(gravar());
  ajustes_dir(dados_dir());
  assert(dados_gravar("perfis.txt", "1\t0\t1\t0\t336699\tA\t\t\n2\t0\t0\t0\t336699\tB\t\t\n"));
  perfis_carregar_ativo();
  assert(perfis_n() == 2 && perfis_ativo() == 1);
  const char *antigo = "audioIdioma 36\r\nlegendaIdioma 4\r\nbibliotecaFonteEscolhidaLocal 1\r\n"
                       "campoFuturo 7\r\nfocoEstiloLocal 999\r\n";
  assert(dados_gravar("ajustes-p2.txt", antigo));
  igual("ajustes-p2.txt", antigo);
  char *tv = dados_ler("ajustes.txt");
  assert(!e21_ajustes_ler() && !e21_ajustes_confirmado(E21_AUDIO));
  assert(e21_ajustes_confirmado(E21_MOVIMENTO));
  e21_ajustes_cancelar();
  assert(!dados_ler("ajustes.txt.pre21") && !dados_ler("ajustes-escopo.txt"));
  // Um destino bloqueado deixa a migração toda pendente, sem publicar o perfil 1.
  char bloqueio[NVT_MAX];
  caminhoTeste(bloqueio, "ajustes-p2.txt.tmp");
  assert(!mkdir(bloqueio, 0700));
  assert(!ajustes_migrar_escopo() && !e21_ajustes_salvar());
  assert(!dados_ler("ajustes-p1.txt") && !dados_ler("ajustes.txt.pre21"));
  igual("ajustes-p2.txt", antigo);
  assert(!rmdir(bloqueio));
  caminhoTeste(bloqueio, "ajustes-escopo.txt");
  assert(!mkdir(bloqueio, 0700));
  assert(ajustes_escopo_migrado() == -1 && !e21_ajustes_salvar());
  igual("ajustes-p2.txt", antigo);
  assert(!rmdir(bloqueio));
  // Nunca tratar um perfil ilegível como ausente nem salvar só seu prefixo.
  caminhoTeste(bloqueio, "ajustes-p2.txt");
  FILE *f = fopen(bloqueio, "ab");
  assert(f && fputc(0, f) == 0 && !fclose(f));
  assert(!ajustes_migrar_escopo() && !dados_ler("ajustes.txt.pre21"));
  assert(dados_gravar("ajustes-p2.txt", antigo));
  assert(ajustes_migrar_escopo() && ajustes_escopo_migrado() == 1);
  igual("ajustes.txt.pre21", tv);
  contem("ajustes-p2.txt", antigo);
  contem("ajustes-p2.txt", "vidroLocal 0\n");
  assert(!ajustes_migrar_escopo() && e21_ajustes_ler());
  igual("ajustes.txt.pre21", tv);
  free(tv);
}

static void cancelar(void) {
  int antigos[AJ_N];
  char *tv = dados_ler("ajustes.txt"), *p = dados_ler("ajustes-p1.txt");
  memcpy(antigos, valor, sizeof valor);
  assert(e21_ajustes_ler());
  E21Quadro q = { .atualizacao = 1 };
  e21_ajustes_previa(&q, 1);
  assert(!q.linhas[0].rotulo && q.nLinhas == 6 && q.linhas[1].estado == E21_OK);
  assert(!strcmp(q.linhas[1].valor, "Original") && !strcmp(q.exemploLegenda, "Vamos voltar para casa."));
  for (int i = 0; i < E21_AJUSTES_N; i++) e21_ajustes_passo(i, 1);
  e21_ajustes_previa(&q, 0);
  assert(q.discreto && q.solido && q.reduzido && !strcmp(q.exemploLegenda, "Let’s go home."));
  assert(strstr(e21_ajustes_resumo(), "Português") && strstr(e21_ajustes_resumo(), "Inglês"));
  assert(!memcmp(antigos, valor, sizeof valor) && !strcmp(ling_legenda(), "pt"));
  e21_ajustes_cancelar();
  assert(!memcmp(antigos, valor, sizeof valor));
  igual("ajustes.txt", tv);
  igual("ajustes-p1.txt", p);
  // Todos os idiomas reais são acessíveis nos dois sentidos, sem trocar IDs.
  for (int i = E21_AUDIO; i <= E21_LEGENDA; i++) {
    int inicio = e21_ajustes_valor(i), vistos[LING_MAX_OPC] = {0};
    for (int j = 0; j < ling_opcao_n(); j++) {
      int v = e21_ajustes_valor(i);
      assert(v >= 0 && v < ling_opcao_n() && !vistos[v]++);
      if (i == E21_LEGENDA && v >= 2) {
        const char *iso = v == LING_OPC_ORIGINAL ? "en" : ling_opcao_codigo(v);
        const char *frase = idioma_amostra_legenda(iso);
        e21_ajustes_previa(&q, 0);
        assert(frase && *frase && !strcmp(q.exemploLegenda, frase));
        // O idioma da TV não pode retraduzir uma amostra que já está pronta.
        assert(!strcmp(i18n(frase), frase));
      }
      e21_ajustes_passo(i, -1);
    }
    assert(e21_ajustes_valor(i) == inicio);
  }
  e21_ajustes_passo(E21_VIDRO, 1);
  e21_ajustes_passo(E21_VIDRO, -1);
  assert(e21_ajustes_salvar());
  igual("ajustes.txt", tv);
  igual("ajustes-p1.txt", p);
  free(tv);
  free(p);
}

static void salvar(void) {
  int antigos[AJ_N];
  memcpy(antigos, valor, sizeof valor);
  char *tv = dados_ler("ajustes.txt"), *p = dados_ler("ajustes-p1.txt"), *outro = dados_ler("ajustes-p2.txt");
  char bloqueio[NVT_MAX];
  assert(e21_ajustes_ler());
  for (int i = 0; i < E21_AJUSTES_N; i++) e21_ajustes_passo(i, 1);
  caminhoTeste(bloqueio, "ajustes-p1.txt.tmp");
  assert(!mkdir(bloqueio, 0700));
  assert(!e21_ajustes_salvar());
  assert(!memcmp(antigos, valor, sizeof valor) && e21_ajustes_valor(E21_LEGENDA) == 3);
  igual("ajustes.txt", tv);
  igual("ajustes-p1.txt", p);
  assert(!rmdir(bloqueio));
  assert(e21_ajustes_salvar() && e21_ajustes_confirmados());
  assert(!strcmp(ling_audio(), "pt") && !strcmp(ling_legenda(), "en"));
  assert(ajustes_animacoes_reduzidas_usuario() && ajustes_foco_estilo() == AJ_FOCO_DISCRETO);
  assert(valor[AJ_VIDRO] == 1);
  for (int i = 0; i < E21_AJUSTES_N; i++) antigos[e21Op[i]] = valor[e21Op[i]];
  assert(!memcmp(antigos, valor, sizeof valor));
  contem("ajustes.txt", "animacoes 1\n");
  contem("ajustes-p1.txt", "audioIdioma 2\n");
  contem("ajustes-p1.txt", "legendaIdioma 3\n");
  char *perfil = dados_ler("ajustes-p1.txt");
  assert(perfil && !strstr(perfil, "animacoes "));
  assert(!ajustes_migrar_escopo());
  igual("ajustes.txt.pre21", tv);
  igual("ajustes-p2.txt", outro);
  ajustes_dir(dados_dir());
  assert(valor[AJ_ANIM] == 1 && valor[AJ_AUD_LINGUA] == 2 && valor[AJ_LEG_LINGUA] == 3);
  assert(e21_ajustes_ler());
  e21_ajustes_passo(E21_MOVIMENTO, -1);
  assert(e21_ajustes_salvar());
  igual("ajustes-p1.txt", perfil);
  igual("ajustes-p2.txt", outro);
  free(perfil);
  free(tv);
  free(p);
  free(outro);
}

static void perfis(void) {
  assert(e21_ajustes_ler());
  e21_ajustes_passo(E21_AUDIO, -1);
  perfis_definir_ativo(2);
  ajustes_perfil_padrao();
  assert(ajustes_perfil_restaurar(2));
  char *outro = dados_ler("ajustes-p2.txt");
  assert(!e21_ajustes_salvar() && !e21_ajustes_confirmados());
  assert(e21_ajustes_valor(E21_AUDIO) == 36 && !strcmp(ling_audio(), "es-es"));
  igual("ajustes-p2.txt", outro);
  assert(bibliotecaFonteEscolhida == 1);
  assert(!e21_ajustes_ler() && e21_ajustes_prontos());
  for (int i = 0; i < E21_AJUSTES_N; i++) assert(e21_ajustes_confirmado(i) == (i != E21_FOCO));
  assert(!e21_ajustes_salvar());
  e21_ajustes_cancelar();
  igual("ajustes-p2.txt", outro);
  e21_ajustes_passo(E21_FOCO, 1);
  assert(e21_ajustes_salvar());
  contem("ajustes-p2.txt", "bibliotecaFonteEscolhidaLocal 1\r\ncampoFuturo 7\r\n");
  char *corrigido = dados_ler("ajustes-p2.txt");
  assert(corrigido && !strstr(corrigido, "focoEstiloLocal 999") && !strstr(corrigido, "\r\r\n"));
  free(corrigido);
  free(outro);
  assert(e21_ajustes_ler());
  e21_ajustes_passo(E21_FOCO, 1);
  perfis_invalidar_sessao();
  assert(!e21_ajustes_salvar());
  assert(e21_ajustes_ler());
  e21_ajustes_passo(E21_FOCO, 1);
  assert(perfil_infantil_definir(2, 1) && perfil_ajustes_travar(2, 1));
  assert(!e21_ajustes_salvar());
  assert(perfil_ajustes_travar(2, 0));
  perfis_invalidar_token(); // A mesma conta renovou o token.
  assert(e21_ajustes_salvar());
  assert(e21_ajustes_ler());
  e21_ajustes_passo(E21_AUDIO, 1);
  valor[AJ_AUD_LINGUA] = 5; // A conta chegou depois da abertura da tela.
  assert(!e21_ajustes_salvar() && valor[AJ_AUD_LINGUA] == 5);
  e21_ajustes_cancelar();
  assert(e21_ajustes_valor(E21_AUDIO) == 5);
  escolher(E21_LEGENDA, 0);
  ling_conta_legenda("ja");
  E21Quadro q = { .reduzido = 1 };
  e21_ajustes_previa(&q, -1);
  assert(!strcmp(q.exemploLegenda, "家に帰ろう。") && q.reduzido && q.nLinhas == 0);
  ling_conta_legenda("none");
  e21_ajustes_previa(&q, 0);
  assert(!*q.exemploLegenda && !strcmp(q.linhas[1].valor, "Da conta · Desligadas"));
  e21_ajustes_cancelar();
}

static void validar(void) {
  char caminho[NVT_MAX];
  caminhoTeste(caminho, "ajustes-p2.txt");
  FILE *f = fopen(caminho, "a");
  assert(f);
  fputs("campoFuturo 7\nfocoEstiloLocal 999\n", f);
  assert(fclose(f) == 0);
  char *antes = dados_ler("ajustes-p2.txt");
  E21Quadro q = { .atualizacao = 1 };
  assert(!e21_ajustes_ler());
  e21_ajustes_previa(&q, 1);
  for (int i = 0; i < E21_AJUSTES_N; i++)
    assert(q.linhas[1 + i].estado == (i == E21_FOCO ? E21_ALERTA : E21_OK));
  assert(!e21_ajustes_salvar());
  igual("ajustes-p2.txt", antes);
  free(antes);
  e21_ajustes_passo(E21_FOCO, 1);
  assert(e21_ajustes_salvar() && e21_ajustes_ler());
  contem("ajustes-p2.txt", "campoFuturo 7\n");
  assert(ajustes_edicao_iniciar(1));
  assert(!e21_ajustes_ler() && !e21_ajustes_salvar());
  ajustes_edicao_encerrar();
  assert(e21_ajustes_ler());
  valor[AJ_IDIOMA] = IDIOMA_EN + 1;
  e21_ajustes_previa(&q, 0);
  assert(q.nLinhas == 5 && !strcmp(q.linhas[E21_AUDIO].rotulo, "Audio"));
  assert(!strcmp(q.linhas[E21_FOCO].rotulo, i18n("Foco do controle")));
  assert(strcmp(q.linhas[E21_FOCO].rotulo, "Foco do controle"));
  valor[AJ_IDIOMA] = IDIOMA_PT + 1;
}

static void recuperar(void) {
  // Estado após interrupção entre o primeiro e o segundo rename de um lote.
  char *tv = dados_ler("ajustes.txt"), *perfil = dados_ler("ajustes-p2.txt");
  assert(dados_gravar("ajustes.txt.kit-bak", tv));
  assert(dados_gravar("ajustes-p2.txt.kit-bak", perfil));
  assert(dados_gravar("ajustes.txt", "incompleto\n"));
  assert(dados_apagar("ajustes-p2.txt"));
  assert(dados_gravar(".dados-lote.pend", "1 ajustes.txt\n1 ajustes-p2.txt\n"));
  assert(e21_ajustes_ler());
  igual("ajustes.txt", tv);
  igual("ajustes-p2.txt", perfil);
  assert(!dados_ler(".dados-lote.pend"));
  DadosGravacao proibidos[] = {
    { "ajustes-locais-p1.txt", "x" }, { "ajustes-p1.txt.tmp", "x" },
    { "ajustes-p1extra.txt", "x" }, { "ajustes-p0.txt", "x" }
  };
  for (size_t i = 0; i < sizeof proibidos / sizeof *proibidos; i++)
    assert(!dados_gravar_lote(proibidos + i, 1));
  free(tv);
  free(perfil);
}

static void outraInstancia(void) {
#ifndef _WIN32
  char trava[NVT_MAX], arquivo[NVT_MAX], reserva[NVT_MAX];
  caminhoTeste(trava, ".dados-lote.lock");
  caminhoTeste(arquivo, "ajustes.txt");
  caminhoTeste(reserva, "ajustes.txt.kit-bak");
  char *tv = dados_ler("ajustes.txt");
  assert(tv && dados_gravar(".dados-lote.pend", "1 ajustes.txt\n"));
  int entrou[2], sair[2];
  assert(!pipe(entrou) && !pipe(sair));
  pid_t filho = fork();
  assert(filho >= 0);
  if (!filho) {
    close(entrou[0]); close(sair[1]);
    int fd = open(trava, O_RDWR);
    struct flock f = {.l_type = F_WRLCK, .l_whence = SEEK_SET};
    char b;
    if (fd < 0 || fcntl(fd, F_SETLK, &f) || rename(arquivo, reserva) ||
        write(entrou[1], "1", 1) != 1 || read(sair[0], &b, 1) != 1) _exit(1);
    close(fd);
    _exit(0);  // A primeira instância caiu antes de publicar o arquivo.
  }
  close(entrou[1]); close(sair[0]);
  char b;
  assert(read(entrou[0], &b, 1) == 1);
  Uint32 inicio = SDL_GetTicks();
  assert(!gravarArquivoVetor(valor));
  ajustes_dir(dados_dir());
  assert(ajustesCargaPendente && !gravar() && !e21_ajustes_ler() && !e21_ajustes_prontos());
  assert(SDL_GetTicks() - inicio < 170 && access(arquivo, F_OK) != 0);
  assert(write(sair[1], "1", 1) == 1);
  close(entrou[0]); close(sair[1]);
  int status;
  assert(waitpid(filho, &status, 0) == filho && WIFEXITED(status) && !WEXITSTATUS(status));
  ajustes_dir(dados_dir());
  assert(!ajustesCargaPendente && !dados_ler(".dados-lote.pend") && e21_ajustes_ler());
  igual("ajustes.txt", tv);
  free(tv);
#endif
}

static int sessaoOcupada;
static void *ocuparSessao(void *arg) {
  (void)arg;
  assert(nv_perfil_sessao_travar(nv_perfil_sessao_ler()));
  __atomic_store_n(&sessaoOcupada, 1, __ATOMIC_RELEASE);
  for (int i = 0; i < 5000 && __atomic_load_n(&sessaoOcupada, __ATOMIC_ACQUIRE); i++) SDL_Delay(1);
  nv_perfil_sessao_destravar();
  return NULL;
}

static void leituraDisputada(void) {
  pthread_t t;
  assert(!pthread_create(&t, NULL, ocuparSessao, NULL));
  for (int i = 0; i < 5000 && !__atomic_load_n(&sessaoOcupada, __ATOMIC_ACQUIRE); i++) SDL_Delay(1);
  assert(__atomic_load_n(&sessaoOcupada, __ATOMIC_ACQUIRE));
  assert(!e21_ajustes_ler() && !e21_ajustes_prontos());
  __atomic_store_n(&sessaoOcupada, 0, __ATOMIC_RELEASE);
  assert(!pthread_join(t, NULL));
  assert(e21_ajustes_ler() && e21_ajustes_prontos());
}

int main(int argc, char **argv) {
  char dir[NVT_MAX];
  nvt_set(dir, sizeof dir, "/estreia21-ajustes-XXXXXX");
  assert(mkdtemp(dir));
  assert(!setenv("NUVIO_DADOS", dir, 1));
  dados_iniciar(dir);
  assert(!strcmp(dados_dir(), dir));
  ajustes_dir(dir);
  if (argc > 1) {
    contaDaEstreia(argv[1]);
    printf("estreia21_ajustes %s: ok\n", argv[1]);
    return 0;
  }
  instalar();
  contorno();
  migrar();
  cancelar();
  salvar();
  perfis();
  validar();
  recuperar();
  outraInstancia();
  leituraDisputada();
  puts("estreia21_ajustes: ok");
  return 0;
}
