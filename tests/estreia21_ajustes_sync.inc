// Mesmo adaptador HTTP local da suíte de sincronização. Controlar a primeira
// resposta para reproduzir a pessoa salvando durante o login.
#define SYNCJANK_TEST
#define nuvem_rpc_com contaDoTeste
#include "ajustes_sync.c"
#undef nuvem_rpc_com

static int segurar, esperando, recusarEnvio, semPerfis, doisPerfis;
char *nuvem_rpc_com(const char *f, const char *c, const char *b, int *st) {
  if (semPerfis && (!strcmp(f, "sync_pull_profiles") || !strcmp(f, "sync_pull_profile_locks"))) {
    *st = 200;
    return strdup("[]");
  }
  if (doisPerfis && !strcmp(f, "sync_pull_profiles")) {
    *st = 200;
    return strdup("[{\"profile_index\":1,\"name\":\"A\"},{\"profile_index\":2,\"name\":\"B\"}]");
  }
  if (doisPerfis && !strcmp(f, "sync_pull_profile_locks")) {
    *st = 200;
    return strdup("[{\"profile_id\":1,\"pin_enabled\":false},{\"profile_id\":2,\"pin_enabled\":false}]");
  }
  if (!strcmp(f, "sync_pull_profile_settings_blob")) {
    __atomic_store_n(&esperando, 1, __ATOMIC_RELEASE);
    for (int i = 0; i < 6000 && __atomic_load_n(&segurar, __ATOMIC_ACQUIRE); i++) usleep(1000);
  }
  if (recusarEnvio && !strcmp(f, "sync_push_profile_settings_blob")) {
    *st = 503;
    return strdup("unavailable");
  }
  return contaDoTeste(f, c, b, st);
}

static void escolher(int linha, int alvo);
static void contaDaEstreia(const char *modo) {
  int lento = !strcmp(modo, "lento");
  int igual = !strcmp(modo, "igual");
  semPerfis = !strcmp(modo, "implicito");
  doisPerfis = !strcmp(modo, "troca");
  player_dir(dados_dir());
  fil_definir_perfil(1);
  login();
  assert(sync_ajustes_restaurando());
  assert(e21_ajustes_ler());
  e21_ajustes_passo(E21_AUDIO, 1);
  assert(!e21_ajustes_salvar() && e21_ajustes_aguardando_conta());
  if (semPerfis) {
    cloud = strdup("{}");
    cycle();
    assert(!perfis_n() && perfis_ativo() == 1 && perfis_pin_snapshot_confirmado());
    assert(sync_perfil_pronto() && sync_estado() == SYNC_PRONTO);
    assert(e21_ajustes_ler() && !e21_ajustes_aguardando_conta());
    escolher(E21_AUDIO, 2);
    escolher(E21_MOVIMENTO, 1);
    assert(e21_ajustes_salvar() && valor[AJ_AUD_LINGUA] == 2 && valor[AJ_ANIM] == 1);
    assert(!dados_ler("ajustes-p1.txt") && !dados_ler("ajustes-escopo.txt"));
    assert(ajustes_estreia_pendentes() > 0);
    cycle();
    assert(pushes == 1 && ajustes_estreia_pendentes() == 0);
    free(cloud);
    return;
  }
  assert(dados_gravar("perfis.txt", doisPerfis ?
      "1\t0\t1\t0\t336699\tA\t\t\n2\t0\t0\t0\t336699\tB\t\t\n" : "1\t0\t1\t0\t336699\tA\t\t\n"));
  perfis_carregar_ativo();
  perfis_definir_ativo(1);
  assert(perfis_item_ativo() && ajustes_migrar_escopo());
  char json[768];
  snprintf(json, sizeof json,
           "{\"futuro\":7,\"hero_section_enabled\":false,"
           "\"c_settings_v1\":{\"values\":{\"c_audioIdioma\":4,\"c_legendaIdioma\":5}},"
           "\"c_devices_v1\":{\"%s\":{\"values\":{\"c_vidroLocal\":2,"
           "\"c_animacoes\":0,\"c_focoEstiloLocal\":0}}}}", dados_aparelho_id());
  cloud = strdup(json);
  assert(cloud);
  valor[AJ_AUD_LINGUA] = valor[AJ_LEG_LINGUA] = 0;
  valor[AJ_ANIM] = valor[AJ_VIDRO] = valor[AJ_FOCO_ESTILO] = 0;
  valor[AJ_HERO] = 0;
  assert(gravar() && e21_ajustes_ler());
  escolher(E21_AUDIO, 2);
  if (lento) escolher(E21_LEGENDA, 3);
  escolher(E21_VIDRO, 1);
  escolher(E21_FOCO, 1);
  escolher(E21_MOVIMENTO, 1);
  if (lento) {
    __atomic_store_n(&segurar, 1, __ATOMIC_RELEASE);
    sync_iniciar();
    for (int i = 0; i < 5000 && !__atomic_load_n(&esperando, __ATOMIC_ACQUIRE); i++) usleep(1000);
    assert(esperando && e21_ajustes_aguardando_conta());
    assert(!e21_ajustes_salvar() && e21_ajustes_valor(E21_AUDIO) == 2);
    assert(!valor[AJ_AUD_LINGUA] && !ajustes_estreia_pendentes());
    __atomic_store_n(&segurar, 0, __ATOMIC_RELEASE);
    cycleSettle();
    assert(!sync_ajustes_restaurando() && !e21_ajustes_aguardando_conta());
    assert(valor[AJ_AUD_LINGUA] == 4 && valor[AJ_LEG_LINGUA] == 5);
    assert(e21_ajustes_salvar());
    assert(ajustes_estreia_pendentes());
  } else {
    assert(!e21_ajustes_aguardando_conta() && e21_ajustes_salvar());
    unsigned mascara = (1u << E21_AUDIO) | (1u << E21_VIDRO) |
                       (1u << E21_FOCO) | (1u << E21_MOVIMENTO);
    assert(ajustes_estreia_pendentes() == mascara);
    ajustes_perfil_guardar(1);
    char *t = dados_ler("ajustes-p1.txt");
    assert(t && !strstr(t, sessao_usuario()) &&
           e21Mascara(t, 1) == (mascara & ~(1u << E21_MOVIMENTO)) && !e21Mascara(t, 2));
    char *tag = (char *)perfilCampo(t, e21ChaveFila);
    assert(tag && !strncmp(tag, "v1 ", 3));
    tag += 3;
    *tag = *tag == '0' ? '1' : '0';
    assert(!e21Mascara(t, 1));
    free(t);
    // Outra abertura ainda sem o primeiro blob não pode perder a seleção.
    ajustes_dir(dados_dir());
    sync_reaplicar_ajustes();
    assert(ajustes_estreia_pendentes() == mascara);
    if (doisPerfis) {
      perfis_definir_ativo(2);
      sync_trocar_perfil(1);
      assert(ajustes_estreia_pendentes() == 0);
      cycle();
      assert(valor[AJ_ANIM] == 1 && valor[AJ_AUD_LINGUA] == 4);
      assert(!pushes && !ajustes_estreia_pendentes());
      perfis_definir_ativo(1);
      sync_trocar_perfil(2);
      assert(valor[AJ_ANIM] == 1 && ajustes_estreia_pendentes() == mascara);
    } else if (!igual) {
      char caminho[NVT_MAX];
      assert(dados_caminho(caminho, sizeof caminho, "ajustes-p1.txt"));
      char *salvo = dados_ler("ajustes-p1.txt");
      FILE *f = fopen(caminho, "ab");
      assert(salvo && f && !fputc(0, f) && !fclose(f));
      assert(ajustes_estreia_pendentes() == -1);
      cycle();
      assert(sync_ajustes_restaurando() && !pushes && valor[AJ_AUD_LINGUA] == 2);
      assert(dados_gravar("ajustes-p1.txt", salvo));
      free(salvo);
    }
    recusarEnvio = 1;
    cycle();
    assert(!sync_ajustes_restaurando() && ajustes_estreia_pendentes() == mascara);
    cycle();
    assert(!pushes && ajustes_estreia_pendentes() == mascara);
    recusarEnvio = 0;
  }
  assert(valor[AJ_AUD_LINGUA] == 2 && valor[AJ_LEG_LINGUA] == (lento ? 3 : 5));
  assert(valor[AJ_ANIM] == 1 && valor[AJ_VIDRO] == 1 && valor[AJ_FOCO_ESTILO] == 1);
  assert(valor[AJ_HERO] == 1);  // uma opção que veio somente da conta
  char *mescla = NULL;
  assert(ajustes_mesclar_blob_estado("{", &mescla) == -1 && !mescla);
  if (igual) {
    assert(ajustes_mesclar_blob_estado(cloud, &mescla) > 0 && mescla);
    free(cloud);
    cloud = mescla;
    mescla = NULL;
    assert(ajustes_mesclar_blob_estado(cloud, &mescla) == 0 && !mescla);
    cycle();
    assert(!pushes);
  } else if (!lento && !doisPerfis) {
    char tmp[NVT_MAX];
    assert(dados_caminho(tmp, sizeof tmp, "ajustes-p1.txt.tmp"));
    assert(!mkdir(tmp, 0700));
    cycle();
    assert(pushes == 1 && ajustes_estreia_pendentes() > 0);
    assert(!rmdir(tmp));
    cycle();
    assert(pushes == 1);
  } else {
    cycle();
    assert(pushes == 1);
  }
  assert(!ajustes_estreia_pendentes());
  assert(strstr(cloud, "\"futuro\":7") && strstr(cloud, "\"c_audioIdioma\":2"));
  assert(!strstr(cloud, e21ChaveFila));
  free(cloud);
  cloud = strdup(json);
  sync_reaplicar_ajustes();
  cycle();
  assert(valor[AJ_AUD_LINGUA] == 4 && valor[AJ_ANIM] == 0);
  free(cloud);
}
