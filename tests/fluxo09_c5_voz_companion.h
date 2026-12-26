/* Incluído no harness para ligar a folha e os eventos reais do C4. */
static int pareado, convites;
static const char *previaCelular;

int __wrap_companion_convidar_perfil(const char *motivo, char *nome, size_t n) {
  assert(!strcmp(motivo, COMP_MOTIVO_BUSCA) && n);
  convites++;
  snprintf(nome, n, "%s", pareado ? "Alex" : "");
  return pareado;
}

int __wrap_companion_pegar_busca(char *texto, size_t n) {
  if (!previaCelular) return 0;
  snprintf(texto, n, "%s", previaCelular);
  previaCelular = NULL;
  return 1;
}

static void eventoC4(SDL_Keycode teclaFisica, Uint32 tipo) {
  SDL_Event e = { .key = { .type = tipo, .keysym = { .sym = teclaFisica } } };
  if (!companionui_busca_evento(&e)) farolvozui_evento(&e, &back, &opened);
}

static void gestoC4(SDL_Keycode teclaFisica) {
  eventoC4(teclaFisica, SDL_KEYDOWN);
  eventoC4(teclaFisica, SDL_KEYUP);
}

static void atualizar(float dt, Uint32 clock);
static void abrirCelular(void);

static void provarComposicao(void) {
  int salas = qrStarts;
  int pedidos = posts;
  int chamadas = convites;
  pareado = rm = 1;

  abrirCelular();
  assert(farolvozui_modo_atual() == FV_MODO_COMPANION && companionui_busca_folha());
  assert(!qrOpen && convites == chamadas);
  atualizar(0.120f, 10);
  atualizar(0, 20010);
  assert(companionui_busca_ativa() && !qrOpen && qrStarts == salas && convites == chamadas + 1);
  assert(companionui_busca_comando("uma frase"));
  assert(!strcmp(companionui_busca_consulta(), "uma frase"));
  previaCelular = "  ação \t curta  ";
  atualizar(0.016f, 20026);
  assert(!previaCelular && !strcmp(companionui_busca_consulta(), "  ação \t curta  "));
  eventoC4(SDLK_RETURN, SDL_KEYDOWN);
  assert(farolvozui_estado() == FV_REVISAO && !strcmp(farolvozui_frase(), "ação curta"));
  assert(!companionui_busca_folha() && !companionui_busca_comando("texto tardio"));
  eventoC4(SDLK_RETURN, SDL_KEYDOWN);
  assert(posts == pedidos);
  eventoC4(SDLK_RETURN, SDL_KEYUP);
  gestoC4(SDLK_RETURN);
  assert(posts == ++pedidos && farolvozui_estado() == FV_BUSCANDO);
  eventoC4(SDLK_ESCAPE, SDL_KEYDOWN);
  assert(back && !farolvozui_ativo());

  abrirCelular();
  atualizar(0.120f, 50);
  gestoC4(SDLK_RIGHT);
  gestoC4(SDLK_RETURN);
  atualizar(0, 50);
  assert(companionui_busca_folha() && !companionui_busca_ativa() && qrOpen);
  assert(!companionui_busca_comando("texto após fallback"));
  qrText = "um filme";
  atualizar(0, 60);
  assert(farolvozui_estado() == FV_REVISAO && !qrOpen && posts == pedidos);
  eventoC4(SDLK_ESCAPE, SDL_KEYDOWN);
  assert(back && !farolvozui_ativo());

  pareado = 0;
  abrirCelular();
  atualizar(0.120f, 100);
  assert(qrOpen && companionui_busca_folha() && !companionui_busca_ativa());
  atualizar(0, 20099);
  assert(farolvozui_estado() == FV_QR && !strcmp(celular_url(), "http://192.0.2.1:47802/abcd4821"));
  atualizar(0, 20100);
  assert(farolvozui_estado() == FV_QR_LOCAL && !companionui_busca_folha());
  assert(farolvozui_foco() == FV_FOCO_FALAR && qrOpen);
  salas = qrStarts;
  gestoC4(SDLK_RETURN);
  assert(qrStarts == salas + 1 && qrOpen && !companionui_busca_folha());
  eventoC4(SDLK_ESCAPE, SDL_KEYDOWN);
  assert(back && !qrOpen && !farolvozui_ativo());

  qrOk = 0;
  abrirCelular();
  atualizar(0, 30000);
  assert(farolvozui_estado() == FV_AVISO && !qrOpen && !companionui_busca_folha());
  qrOk = 1;
  gestoC4(SDLK_RETURN);
  assert(farolvozui_estado() == FV_QR_LOCAL && qrOpen);
  farolvozui_reset();
  companionui_busca_reset();
  assert(!qrOpen && !farolvozui_ativo());
  rm = 0;
  puts("PASS C4 + C5: convite antes da LAN, prévia, OK retido, fallback, E04, retorno e erro de rede");
}
