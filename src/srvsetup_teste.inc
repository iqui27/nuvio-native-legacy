// Estados sinteticos do assistente para as capturas do harness: nada daqui entra
// no app (AJUSTES_TESTE). `quem` e o servico; os dados sao os das pranchas.
void srvsetup_teste(const char *estado, int quem) {
  static const char *const LIB[] = { "Filmes", "Séries", "Documentários" };
  static const int N[] = { 1284, 312, 88 };
  srvTeste = 1;
  if (!opened) { opened = 1; nHistory = 0; profile = perfis_ativo(); entry = 0; }
  provider = quem; message[0] = 0; worker.kind = 0; authReturned = 1; freshSetup = 1;
  snprintf(addressText, sizeof addressText, "http://192.168.0.20:8096");
  if (!strcmp(estado, "senha")) { change(PASSWORD); snprintf(username, sizeof username, "marina"); snprintf(password, sizeof password, "teste123"); selected = 1; }
  else if (!strcmp(estado, "connect")) { change(CONNECT_PASSWORD); snprintf(username, sizeof username, "marina@exemplo.com"); snprintf(password, sizeof password, "teste123"); selected = 1; }
  else if (!strcmp(estado, "erro")) { change(LOGIN); worker.kind = JOB_USERS; stepError("O servidor não respondeu dentro do prazo.", 2); }
  else if (!strcmp(estado, "codigo") || !strcmp(estado, "expirou")) {
    change(CODE); makeQR("https://plex.tv/link"); snprintf(code, sizeof code, "%s", quem ? "482913" : "H7KM");
    codeSince = SDL_GetTicks() - (quem ? 58000 : 58000);
    if (estado[0] == 'e') stepError("o código expirou — OK pede outro", 1);
  }
  else if (!strcmp(estado, "bibliotecas") || !strcmp(estado, "pronto")) {
    int i;
    change(LIBRARIES); nLibraries = 3;
    for (i = 0; i < 3; i++) { memset(&libraries[i], 0, sizeof libraries[i]); snprintf(libraries[i].titulo, sizeof libraries[i].titulo, "%s", LIB[i]); snprintf(libraries[i].chave, sizeof libraries[i].chave, "%s%d", prefix[quem], i); libraries[i].n = N[i]; checked[i] = i < 2; }
    selected = 0;
    if (estado[0] == 'p') change(READY);
  }
  else if (!strcmp(estado, "usuarios")) {
    change(LOGIN); worker.kind = JOB_USERS; nUsers = 2; memset(worker.users, 0, sizeof worker.users);
    snprintf(worker.users[0].nome, 90, "Marina"); worker.users[0].senha = 1; snprintf(worker.users[1].nome, 90, "Sala"); selected = 5;
  }
  else if (!strcmp(estado, "rede")) {
    change(DISCOVER); nDiscovered = 2; snprintf(worker.servers[0].nome, 90, "Casa"); snprintf(worker.servers[0].url, 90, "http://192.168.0.20:8096");
    snprintf(worker.servers[1].nome, 90, "Escritório"); snprintf(worker.servers[1].url, 90, "http://192.168.0.31:8096");
  }
  else if (!strcmp(estado, "vazia")) { change(DISCOVER); nDiscovered = 0; }
  else if (!strcmp(estado, "fileiras")) { srvsetup_teste("bibliotecas", quem); change(ROWS); }
  else if (!strcmp(estado, "reproducao")) { playbackHls = 1; change(PLAYBACK); }
  else if (!strcmp(estado, "remover")) change(REMOVE);
  else if (!strcmp(estado, "offline")) { freshSetup = 0; recoveryAuth = 0; change(ERROR_SCREEN); }
  sfSujo = 1;
}
