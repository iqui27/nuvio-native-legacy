// Fluxo 07 · S-24–29 e S-35/36. Os dois motores recebem dados locais.
// Nenhum servidor, credencial ou pedido de rede é necessário.
#include "fluxo07_visual.h"
#include "ilha.h"
#include "../src/grupoui.c"
#include "../src/salaui.c"

static Fluxo00Shot quadro;
static const char *saida;
static int vidro;
static Uint32 instante = 1000;
static Uint32 agora_ponteiro(void) { return instante; }

static const struct {
  const char *id, *titulo, *arte, *duracao;
  int ano;
} filmes[] = {
  {"tt15239678", "Dune: Part Two", "dune-part-two", "2h46", 2024},
  {"tt2543164", "Arrival", "arrival", "1h56", 2016},
  {"tt8946378", "Knives Out", "knives-out", "2h10", 2019},
  {"tt10954984", "Nope", "nope", "2h10", 2022},
  {"tt13238346", "Past Lives", "past-lives", "1h46", 2023},
  {"tt15398776", "Oppenheimer", "oppenheimer", "3h", 2023},
  {"tt1877830", "The Batman", "the-batman", "2h56", 2022},
  {"tt1517268", "Barbie", "barbie", "1h54", 2023}
};

static void caminho_arte(char *dst, size_t tam, int indice, const char *tipo) {
  const char *dir = getenv("NV_F07_ARTE");
  assert(dir && *dir);
  int n = snprintf(dst, tam, "%s/f01/%s-%s.jpg", dir, filmes[indice].arte, tipo);
  assert(n > 0 && (size_t)n < tam);
  FILE *f = fopen(dst, "rb");
  assert(f && fclose(f) == 0);
}

static GrupoCarta carta_teste(int i) {
  GrupoCarta c = {.tipo = GR_TIPO_FILMES, .ano = filmes[i].ano};
  snprintf(c.imdb, sizeof c.imdb, "%s", filmes[i].id);
  snprintf(c.titulo, sizeof c.titulo, "%s", filmes[i].titulo);
  snprintf(c.durLabel, sizeof c.durLabel, "%s", filmes[i].duracao);
  caminho_arte(c.poster, sizeof c.poster, i, "poster");
  if (!i) caminho_arte(c.backdrop, sizeof c.backdrop, i, "hero");
  if (i == 1) {
    snprintf(c.generos, sizeof c.generos, "Science Fiction");
    snprintf(c.motivo, sizeof c.motivo, "Thought-provoking");
    snprintf(c.pitch, sizeof c.pitch,
      "A linguist is called in to decode the language of visitors who land at twelve sites on Earth.");
  }
  return c;
}

static void passo_grupo(int ms) {
  while (ms > 0) {
    int dt = ms > 16 ? 16 : ms;
    instante += dt;
    grupoui_atualizar(dt / 1000.0f, instante);
    ms -= dt;
  }
}

static void tecla_grupo(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  e.key.keysym.scancode = SDL_GetScancodeFromKey(k);
  assert(!ponteiro_evento(&e, NULL));
  assert(grupoui_evento_sdl(&e));
  e.type = SDL_KEYUP;
  assert(!ponteiro_evento(&e, NULL));
  grupoui_evento_sdl(&e);
}

static void tecla_sala(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  assert(salaui_evento(&e));
  e.type = SDL_KEYUP;
  salaui_evento(&e);
}

static GrupoMotor *montar(int n) {
  static const char *const nomes[] = {"Ana", "Bruno", "Clara", "Daniel", "Eva", "Felipe"};
  assert(n > 0 && n <= (int)(sizeof nomes / sizeof nomes[0]));
  grupoui_teste_esquecer();
  GrupoMotor *m = grupoui_teste_motor_mut();
  grupo_motor_iniciar(m, 7u);
  grupo_motor_definir_base_url(m, "https://grupo.invalid");
  grupo_motor_definir_codigo(m, "328278");
  m->conectado = n > 1;
  m->offlineFallback = !m->conectado;
  assert(grupo_motor_definir_membro_eu(m, "ana", nomes[0], "", "TV"));
  for (int i = 1; i < n; ++i)
    assert(grupo_motor_adicionar_membro(m, nomes[i], nomes[i], "", "Phone", 1) == i);
  // A sugestão de Dune chegou antes da atualização da pilha (S-25).
  const int sugestoes[] = {5, 6, 0, 7};
  for (int i = 0; i < 4; ++i) {
    GrupoCarta c = carta_teste(sugestoes[i]);
    assert(grupo_motor_adicionar_sugestao(m, &c));
  }
  for (int i = 0; i < 5; ++i) {
    GrupoCarta c = carta_teste(i);
    assert(grupo_motor_adicionar_pool(m, &c));
  }
  assert(m->nPilha == 5 && m->nSugestoes == 4 && m->nMembros == n);
  // Entra com o motor local já preparado, sem o POST de grupo_abrir_sessao.
  gr_abrir_tela();
  assert(grupoui_aberta() && G.prog == 0);
  passo_grupo(320);
  assert(G.prog == 1.0f);
  return m;
}

static const char *foco_grupo(void) {
  int zona, idx, modal, item;
  const GrupoMotor *m = grupo_motor();
  assert(grupoui_aberta() && !grupoui_teste_sorteando() && G.prog == 1.0f);
  grupoui_teste_foco(&zona, &idx);
  grupoui_teste_modal_sugerir(&modal, &item);
  if (modal) {
    assert(m->fase == GR_MONTANDO && zona == Z_MODAL_SUG && item == 0);
    assert(G.folha.v == 1 && G.folha.dir == 0);
    assert(!strcmp(m->sugestoes[item].imdb, filmes[5].id));
    return "grupo:sugerir:oppenheimer";
  }
  if (m->fase == GR_MONTANDO) {
    assert(zona == Z_MONT_ACOES && idx == 0 && m->nPilha > 0);
    return "grupo:abrir-votacao";
  }
  if (m->fase == GR_VOTANDO) {
    assert(!ponteiro_mouse());
    assert(zona == Z_VOT_ACOES && idx == 2 && m->cartaAtual == 1);
    assert(!strcmp(m->pilha[m->cartaAtual].imdb, filmes[1].id));
    assert(!grupo_motor_votos_revelados(m) && grupo_motor_super_disponivel(m));
    return "grupo:voto:topo";
  }
  if (m->fase == GR_DESEMPATE) {
    assert(!ponteiro_mouse());
    assert(zona == Z_DES_CONT && idx == 0 && m->desempate.idxA == 1 && m->desempate.idxB == 2);
    return "grupo:desempate:escolher-a";
  }
  assert(m->fase == GR_MATCH && zona == Z_MATCH_ACOES);
  if (m->semMatch) {
    assert(idx == 1 && m->vencedorIdx == -1);
    return "grupo:nova";
  }
  assert(idx == 0 && m->vencedorIdx == 0 && m->unanime);
  return "grupo:assistir";
}

static void desenhar_ilha(void) {
  ilha_relogio_visivel(1);
  ilha_posicionar(ILHA_POS_PERFIL);
  ilha_coberta(0);
  ilha_desenhar(instante);
}

static void desenhar_grupo(void) {
  grupoui_desenhar(instante);
  desenhar_ilha();
}

static void capturar(const char *arquivo, const char *foco, int ms) {
  int completos = 0;
  int celular = salaui_aberta();
  for (int i = 0; i < 64 && completos < 2; ++i) {
    f07v_begin(quadro, instante);
    if (celular) {
      assert(!grupoui_aberta() && sala.fase == SALA_ENTRANDO && !sala.nGente);
      assert(suTela.estado == M21_ABERTO && suTela.alfaConteudo == 1.0f);
      assert(suEsperaCelular() && !interativa() && !strcmp(foco, "sem alvo"));
      salaui_desenhar();
      assert(salaui_mostra_relogio());
      desenhar_ilha();
    } else {
      desenhar_grupo();
      assert(!strcmp(foco_grupo(), foco));
    }
    completos = f07v_ready(arquivo) ? completos + 1 : 0;
  }
  assert(completos == 2);
  f07v_save(quadro, saida, vidro, arquivo, foco, ms);
}

static void abrir_votacao(GrupoMotor *m) {
  assert(m->fase == GR_MONTANDO);
  tecla_grupo(SDLK_RETURN);
  assert(m->fase == GR_VOTANDO && m->cartaAtual == 0 && !grupo_motor_votos_revelados(m));
}

static void montagem(void) {
  GrupoMotor *m = montar(3);
  m->membros[2].online = 0;
  capturar("after-s-24-sXVpK.png", "grupo:abrir-votacao", 320);
  char url[256];
  assert(grupoui_teste_qr_tex() != 0 && grupoui_teste_ultimo_qr_url(url, sizeof url));
  assert(!strcmp(url, m->qrUrl));
  // Uma segunda sala cujo endereço não cabe no QR preserva somente seu
  // código digitável. Jamais exibe o símbolo que convidava para a anterior.
  grupo_motor_definir_codigo(m, "456789");
  memset(m->qrUrl, 'x', QR_MAX_BYTES + 1);
  m->qrUrl[QR_MAX_BYTES + 1] = 0;
  qr_sincronizar(m);
  assert(!grupoui_teste_qr_tex() && !grupoui_teste_ultimo_qr_url(url, sizeof url));
  assert(grupoui_codigo_ativo(url, sizeof url) && !strcmp(url, "456789"));
  grupo_motor_definir_codigo(m, "328278");
  qr_sincronizar(m);
  assert(grupoui_teste_qr_tex() && grupoui_teste_ultimo_qr_url(url, sizeof url));
  assert(!strcmp(url, m->qrUrl));
  tecla_grupo(SDLK_RIGHT);
  tecla_grupo(SDLK_RETURN);
  passo_grupo(320);
  capturar("after-s-25-C38mN.png", "grupo:sugerir:oppenheimer", 320);
  tecla_grupo(SDLK_DOWN);
  tecla_grupo(SDLK_DOWN);
  assert(G.modalIdx == 3 && gr_na_pilha(m, 2));
  tecla_grupo(SDLK_UP);
  assert(G.modalIdx == 1);
  tecla_grupo(SDLK_ESCAPE);
  assert(!G.modalSugerir && G.zona == Z_MONT_ACOES && G.idx == 1);
  passo_grupo(180);
  assert(!G.folha.v);
  tecla_grupo(SDLK_LEFT);
  tecla_grupo(SDLK_UP);
  assert(G.zona == Z_MONT_PILHA && G.idx == 0);
  for (int i = 0; i < 6; ++i) tecla_grupo(SDLK_RIGHT);
  assert(G.idx == m->nPilha - 1);
  tecla_grupo(SDLK_DOWN);
  assert(G.zona == Z_MONT_ACOES && G.idx == 0);
  m->membros[2].online = 1;
  abrir_votacao(m);
  // O alvo da montagem já foi descartado quando o controle abriu a votação.
  cb_ativar(Z_MONT_ACOES, 1);
  assert(!G.modalSugerir && G.zona == Z_VOT_ACOES && G.idx == 2);
  tecla_grupo(SDLK_RETURN);
  for (int i = 0; i < 5; ++i) {
    if (i < 4) assert(grupo_motor_registrar_voto_membro(m, 1, i, GR_VOTO_TOPO));
    assert(grupo_motor_registrar_voto_membro(m, 2, i, GR_VOTO_PASSO));
  }
  assert(m->membros[1].pos == 4 && m->membros[2].pronto);
  passo_grupo(320);
  capturar("after-s-26-YRGIT.png", "grupo:voto:topo", 320);
  tecla_grupo(SDLK_DOWN);
  assert(G.zona == Z_VOT_ACOES && G.idx == 3);
  tecla_grupo(SDLK_RIGHT);
  assert(G.zona == Z_VOT_EXTRA);
  tecla_grupo(SDLK_LEFT);
  tecla_grupo(SDLK_RETURN);
  assert(m->fase == GR_VOTANDO && m->cartaAtual == 0);
  tecla_grupo(SDLK_UP);
  tecla_grupo(SDLK_LEFT);
  tecla_grupo(SDLK_RETURN);
  assert(!grupo_motor_super_disponivel(m) && G.idx == 2);
  tecla_grupo(SDLK_LEFT);
  assert(G.idx == 0);
  tecla_grupo(SDLK_ESCAPE);
  assert(m->fase == GR_VOTANDO && m->cartaAtual == 0 && grupo_motor_super_disponivel(m));
}

static void pilha_cheia(void) {
  GrupoMotor *m = montar(3);
  tecla_grupo(SDLK_RIGHT);
  tecla_grupo(SDLK_RETURN);
  passo_grupo(320);
  assert(G.modalSugerir && G.folha.v == 1);
  // Um participante adiciona outros títulos pelo celular enquanto a folha
  // está aberta. Não manter o foco em uma ação que deixou de ser possível.
  for (int i = m->nPool; i < GR_MAX_CARTAS; ++i) {
    GrupoCarta c = { .tipo = GR_TIPO_FILMES };
    snprintf(c.imdb, sizeof c.imdb, "tt8800%03d", i);
    snprintf(c.titulo, sizeof c.titulo, "Extra %d", i);
    assert(grupo_motor_adicionar_carta(m, &c));
  }
  passo_grupo(16);
  assert(!G.modalSugerir && G.zona == Z_MONT_ACOES && G.idx == 0);
  passo_grupo(180);
  tecla_grupo(SDLK_RIGHT);
  assert(G.idx == 2);
  tecla_grupo(SDLK_UP);
  for (int i = 0; i < GR_MAX_CARTAS; i++) tecla_grupo(SDLK_RIGHT);
  assert(G.zona == Z_MONT_PILHA && G.idx == m->nPilha - 1);
  f07v_begin(quadro, instante);
  grupoui_desenhar(instante);
  assert(G.pilhaDesl + NV_GR_PILHA_VIS == m->nPilha);
  tecla_grupo(SDLK_DOWN);
  assert(G.zona == Z_MONT_ACOES && G.idx == 0);
}

static void resultado(void) {
  // 6 pessoas, 3 Super de 2 pontos e 3 votos simples. A contagem é do motor.
  GrupoMotor *m = montar(6);
  abrir_votacao(m);
  for (int p = 0; p < m->nMembros; ++p) {
    const int votos[] = {
      p < 3 ? GR_VOTO_SUPER : GR_VOTO_TOPO, p < 5 ? GR_VOTO_TOPO : GR_VOTO_PASSO,
      p < 3 ? GR_VOTO_TOPO : GR_VOTO_PASSO, GR_VOTO_PASSO, GR_VOTO_PASSO
    };
    for (int i = 0; i < m->nPilha; ++i)
      assert(grupo_motor_registrar_voto_membro(m, p, i, votos[i]));
  }
  assert(m->fase == GR_MATCH && m->nRunners == 2 && grupo_motor_votos_revelados(m));
  assert(grupo_motor_pontos_carta(m, 0) == 9 && grupo_motor_pontos_carta(m, 1) == 5 &&
         grupo_motor_pontos_carta(m, 2) == 3);
  passo_grupo(320);
  capturar("after-s-27-vKuEu.png", "grupo:assistir", 320);
  tecla_grupo(SDLK_RETURN);
  char id[GR_IMDB_MAX], titulo[GR_TITULO_MAX];
  assert(grupoui_pediu_assistir_juntos(id, sizeof id, titulo, sizeof titulo));
  assert(!strcmp(id, filmes[0].id) && !strcmp(titulo, filmes[0].titulo));
  assert(!grupoui_pediu_assistir_juntos(id, sizeof id, titulo, sizeof titulo));
  tecla_grupo(SDLK_DOWN);
  tecla_grupo(SDLK_RIGHT);
  int tituloAlternativo = m->runners[1];
  assert(G.zona == Z_MATCH_RUNNERS && G.idx == 1);
  tecla_grupo(SDLK_RETURN);
  assert(m->vencedorIdx == tituloAlternativo && G.zona == Z_MATCH_ACOES && G.idx == 0);
}

static void desempate_e_vazio(void) {
  GrupoMotor *m = montar(5);
  abrir_votacao(m);
  for (int p = 0; p < 5; ++p)
    for (int i = 0; i < 5; ++i)
      assert(grupo_motor_registrar_voto_membro(m, p, i, i == 1 || i == 2 ? GR_VOTO_TOPO : GR_VOTO_PASSO));
  assert(m->fase == GR_DESEMPATE && m->desempate.votosA == 5 && m->desempate.votosB == 5);
  passo_grupo(320);
  capturar("after-s-28-QFEWc.png", "grupo:desempate:escolher-a", 320);
  tecla_grupo(SDLK_RETURN);
  assert(m->fase == GR_MATCH && m->vencedorIdx == 1);
  tecla_grupo(SDLK_RIGHT);
  tecla_grupo(SDLK_RETURN);
  abrir_votacao(m);
  for (int p = 0; p < 5; ++p)
    for (int i = 0; i < 5; ++i) assert(grupo_motor_registrar_voto_membro(m, p, i, GR_VOTO_PASSO));
  assert(m->fase == GR_MATCH && m->semMatch);
  passo_grupo(320);
  capturar("after-s-35-e0IOZ9.png", "grupo:nova", 320);
  tecla_grupo(SDLK_RIGHT);
  tecla_grupo(SDLK_RETURN);
  passo_grupo(80);
  assert(G.modalSugerir && G.folha.v > 0 && G.folha.v < 1);
  float antes = G.folha.v;
  tecla_grupo(SDLK_ESCAPE);
  assert(!G.modalSugerir && G.folha.v == antes && G.zona == Z_MATCH_ACOES && G.idx == 2 && m->semMatch);
  passo_grupo(32);
  antes = G.folha.v;
  tecla_grupo(SDLK_RETURN);
  assert(G.modalSugerir && G.folha.v == antes && G.folha.dir > 0);
  passo_grupo(320);
  tecla_grupo(SDLK_RETURN);
  assert(!G.modalSugerir && m->nPilha == 6 && m->pilha[5].extra);
  assert(G.aceitaIdx == 0 && !strcmp(G.aceita.imdb, m->pilha[5].imdb));
  passo_grupo(90);
  assert(G.folha.v > 0 && G.aceitaIdx == 0);
  passo_grupo(90);
  assert(G.folha.v == 0 && G.aceitaIdx == -1);
  assert(m->fase == GR_MONTANDO && !m->semMatch);
  m = montar(1);
  assert(!m->conectado && m->offlineFallback);
  capturar("after-s-36-mav5t.png", "grupo:abrir-votacao", 320);
  SDL_Event ok = {0};
  ok.type = SDL_KEYDOWN;
  ok.key.keysym.sym = SDLK_RETURN;
  // O controle pode fornecer somente o código lógico da tecla.
  ok.key.keysym.scancode = vidro ? SDL_SCANCODE_RETURN : SDL_SCANCODE_UNKNOWN;
  assert(grupoui_evento_sdl(&ok) && m->fase == GR_VOTANDO);
  assert(grupoui_evento_sdl(&ok));
  ok.key.repeat = 1;
  assert(grupoui_evento_sdl(&ok) && m->cartaAtual == 0);
  ok.type = SDL_KEYUP;
  assert(grupoui_evento_sdl(&ok) && !okgesto_algum_preso(&G.ok));
  tecla_grupo(SDLK_ESCAPE);
  assert(m->fase == GR_MONTANDO);
  tecla_grupo(SDLK_ESCAPE);
  passo_grupo(180);
  assert(!grupoui_aberta() && !G.prog);
  grupoui_teste_esquecer();
}

static void abrir_sessao_local(void) {
  // Mesma Tela P5 do Fluxo 09, antes da entrada do primeiro participante.
  aberta = 1;
  semRede = semBaralho = viaCompanion = suFoco = 0;
  transicaoMs = SU_TRANSICAO_MS;
  verificarEm = 2000;
  tempoMs = 1;
  nCartas = 5;
  sala_iniciar(&sala, nCartas);
  for (int i = 0; i < nCartas; i++) {
    snprintf(cartas[i].imdb, sizeof cartas[i].imdb, "%s", filmes[i].id);
    snprintf(cartas[i].titulo, sizeof cartas[i].titulo, "%s", filmes[i].titulo);
    caminho_arte(cartas[i].poster, sizeof cartas[i].poster, i, "poster");
  }
  snprintf(suUrl, sizeof suUrl, "http://192.0.2.1:47802/ABCD4821");
  snprintf(suCodigo, sizeof suCodigo, "ABCD4821");
  assert(abrirTela() && suTela.durMs == 500);
  for (int i = 0; i < 25; i++) {
    salaui_atualizar(0.020f);
    instante += 20;
  }
  SDL_Event soltar = {0};
  soltar.type = SDL_KEYUP;
  soltar.key.keysym.sym = SDLK_RETURN;
  assert(salaui_evento(&soltar) && modal21_p5_pode_ativar(&suTela));
  assert(sala.fase == SALA_ENTRANDO && !sala.nGente && salaui_mostra_relogio());
}

static void primeiro_participante(void) {
  Sala antes = sala;
  assert(sala_mensagem(&sala, "j:111111111111:Bruno") == SALA_OK);
  publicarMudanca(&antes);
  assert(!salaui_mostra_relogio() && interativa() && !suFoco);
  tecla_sala(SDLK_RETURN);
  assert(sala.fase == SALA_VOTANDO);
}

static void sair_sessao(void) {
  tecla_sala(SDLK_ESCAPE);
  salaui_atualizar(.2f);
  assert(!salaui_aberta() && !salaui_mostra_relogio());
  assert(!suUrl[0] && !suCodigo[0] && !sala.nGente);
}

static void sessao(void) {
  abrir_sessao_local();
  tecla_sala(SDLK_RETURN);
  assert(sala.fase == SALA_ENTRANDO && !sala.nGente);
  capturar("after-s-29-xDP83.png", "sem alvo", 500);
  if (vidro) tecla_sala(SDLK_RIGHT);
  else {
    // O clique no próprio QR equivale à direção. O ponteiro não recebe
    // um alvo de foco e OK continua inerte até entrar alguém.
    ponteiro_teste_toque(1);
    f07v_begin(quadro, instante);
    salaui_desenhar();
    ponteiro_desenhar();
    const PonteiroAlvo *alvos;
    assert(ponteiro_teste_lista(&alvos) == 1);
    assert(!alvos[0].focar && alvos[0].ativar == suMostrarControles);
    SDL_Event e = {0};
    e.type = SDL_MOUSEBUTTONDOWN;
    e.button.button = SDL_BUTTON_LEFT;
    e.button.x = (int)(alvos[0].x + alvos[0].w * .5f);
    e.button.y = (int)(alvos[0].y + alvos[0].h * .5f);
    assert(ponteiro_evento(&e, NULL));
    e.type = SDL_MOUSEBUTTONUP;
    assert(ponteiro_evento(&e, NULL));
    ponteiro_teste_toque(0);
    ponteiro_ocultar();
  }
  assert(suManual && interativa() && suFoco == ultimoBotao() && !salaui_mostra_relogio());
  primeiro_participante();
  sair_sessao();

  abrir_sessao_local();
  primeiro_participante(); // O celular entrou sem interagir com o controle.
  sair_sessao();
  abrir_sessao_local();
  sair_sessao(); // Voltar fecha a sala vazia mesmo sem um botão em foco.

  abrir_sessao_local();
  viaCompanion = 1;
  snprintf(suConvite, sizeof suConvite, "Bruno");
  assert(!salaui_mostra_relogio() && interativa() && ultimoBotao() == 2);
  primeiro_participante();
  assert(!viaCompanion && !suConvite[0]);
  sair_sessao();
}

// T1. O gesto é desfeito durante a entrada, refeito durante a saída e
// finalmente fechado a partir do repouso. O relógio usa os tempos da cena.
static void folha_t1(int reduzido) {
  f07v_mode(vidro, "en", reduzido);
  GrupoMotor *m = montar(3);
  m->membros[2].online = 0;
  tecla_grupo(SDLK_RIGHT);
  int video = getenv("NV_F07_VIDEO") != NULL;
  int capturas = 0, passadas = 0;
  char nome[80];
  snprintf(nome, sizeof nome, "t1-grupo-%s-%s", vidro ? "vidro" : "solido",
           reduzido ? "reduzido" : "normal");
  int ant = 0;
  for (int quadroN = 0; quadroN <= 60; ++quadroN) {
    int t = (quadroN * 1000 + 30) / 60;
    const char *entrada = "";
    passo_grupo(t - ant);
    ant = t;
    float antes = G.folha.v;
    if (quadroN == 6 || quadroN == 12) {
      if (quadroN == 12) assert(antes > 0 && antes < 1 && G.folha.dir == -1);
      tecla_grupo(SDLK_RETURN);
      assert(G.folha.dir == 1 && G.folha.red == reduzido);
      entrada = "OK";
    } else if (quadroN == 10 || quadroN == 42) {
      if (quadroN == 10) assert(antes > 0 && antes < 1 && G.folha.dir == 1);
      else assert(antes == 1);
      tecla_grupo(SDLK_ESCAPE);
      assert(G.folha.dir == -1);
      entrada = "Back";
    }
    assert(G.folha.v == antes);
    int modal = (quadroN >= 6 && quadroN < 10) || (quadroN >= 12 && quadroN < 42);
    assert(G.modalSugerir == modal);
    assert(gr_focado(Z_MONT_ACOES, 1) == !modal);
    if (modal) assert(G.zona == Z_MODAL_SUG && G.modalIdx == 0);
    if (quadroN >= (reduzido ? 20 : 32) && quadroN < 42) assert(G.folha.v == 1);
    if (quadroN >= (reduzido ? 50 : 53)) assert(!G.folha.v);
    if (video || quadroN == 6 || quadroN == 7 || quadroN == 10 || quadroN == 12 ||
        quadroN == 32 || quadroN == 42 || quadroN == 48) {
      int pronto = 0;
      for (int i = 0; i < 64 && !pronto; i++) {
        f07v_begin(quadro, instante);
        desenhar_grupo();
        if (gfx_modal_blur_capturas)
          assert(vidro && quadroN == 6 && gfx_modal_blur_w == 480 && gfx_modal_blur_h == 270);
        capturas += gfx_modal_blur_capturas;
        passadas += gfx_modal_blur_passadas;
        pronto = f07v_ready(nome);
      }
      assert(pronto);
      if (video)
        f07v_video(quadro, saida, nome, t, entrada, modal ? "grupo:sugerir:oppenheimer" : "grupo:sugerir");
    }
  }
  if (video) f07v_video_end();
  printf("T1 %s  blur=%d passadas=%d\n", nome, capturas, passadas);
  assert(capturas == vidro && passadas == 2 * capturas);
  if (vidro) {
    // Efeitos mínimos preservam o gesto sem alocar um novo blur.
    gfx_definir_efeitos_minimos(1);
    tecla_grupo(SDLK_RETURN);
    passo_grupo(320);
    f07v_begin(quadro, instante);
    grupoui_desenhar(instante);
    assert(G.modalSugerir && !G.folhaBlur && !gfx_modal_blur_capturas && !gfx_modal_blur_passadas);
    tecla_grupo(SDLK_ESCAPE);
    passo_grupo(180);
    gfx_definir_efeitos_minimos(0);
  }
  f07v_begin(quadro, instante);
  grupoui_desenhar(instante);
  assert(grupoui_teste_qr_tex() && grupoui_visivel());
  if (reduzido) {
    grupoui_fechar();
    passo_grupo(60);
    assert(!grupoui_aberta() && grupoui_visivel());
  }
  grupoui_fechar_imediato();
  char codigo[GR_CODIGO_MAX];
  assert(!grupoui_aberta() && !grupoui_visivel() && !grupoui_teste_qr_tex());
  assert(!grupoui_codigo_ativo(codigo, sizeof codigo));
  assert(!grupoui_teste_ultimo_qr_url(codigo, sizeof codigo));
  grupoui_desenhar(instante);
  assert(!grupoui_teste_qr_tex());
  grupoui_teste_esquecer();
}

int main(int argc, char **argv) {
  assert(argc == 2 && argv[1][0] == '/');
  saida = argv[1];
  quadro = f07v_start("Fluxo 07 – Noite em grupo");
  ponteiro_teste_relogio(agora_ponteiro);
  for (vidro = 1; vidro >= 0; --vidro) {
    f07v_mode(vidro, "en", 0);
    montagem();
    pilha_cheia();
    resultado();
    desempate_e_vazio();
    sessao();
    folha_t1(0);
    folha_t1(1);
  }
  ponteiro_teste_relogio(NULL);
  f07v_end(quadro);
  return 0;
}
