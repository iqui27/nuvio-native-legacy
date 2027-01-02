// Onda 4: Perfil unico do amigo, resenhas com spoiler e slot + Adicionar em C.
#define NV_REC_URL "http://127.0.0.1:8799"
// recomenda.c e amigoperfil.c compartilham nomes estaticos: isola ao incluir.
#define fila recFila
#define pessoa recPessoa
#define perf recPerf
#define entrada recEntrada
#define sair recSair
#define col recCol
#define pedido recPedido
#define temPedido recTemPedido
#include "../src/recomenda.c"
#undef fila
#undef pessoa
#undef perf
#undef entrada
#undef sair
#undef col
#undef pedido
#undef temPedido
#include "../src/amigoperfil.c"
#include "../src/amigostitulo_ui.h"
#include "../src/amigosfil.h"
#include "dados.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void verificarUtf8Valido(const char *s) {
  const unsigned char *p = (const unsigned char *)s;
  while (*p) {
    if (*p < 0x80) { p++; continue; }
    if ((*p & 0xe0) == 0xc0) {
      assert(p[1] && (p[1] & 0xc0) == 0x80);
      p += 2;
    } else if ((*p & 0xf0) == 0xe0) {
      assert(p[1] && (p[1] & 0xc0) == 0x80 && p[2] && (p[2] & 0xc0) == 0x80);
      p += 3;
    } else if ((*p & 0xf8) == 0xf0) {
      assert(p[1] && (p[1] & 0xc0) == 0x80 && p[2] && (p[2] & 0xc0) == 0x80 &&
             p[3] && (p[3] & 0xc0) == 0x80);
      p += 4;
    } else {
      assert(0 && "sequencia UTF-8 invalida");
    }
  }
}

static int contarCodepoints(const char *s) {
  const unsigned char *p = (const unsigned char *)s;
  int n = 0;
  while (*p) {
    if ((*p & 0xc0) != 0x80) n++;
    p++;
  }
  return n;
}

static void enviarTecla(SDL_Keycode sym) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = sym;
  amigoperfil_evento(&e);
  e.type = SDL_KEYUP;
  amigoperfil_evento(&e);
}

static void enviarTeclaAmtui(SDL_Keycode sym) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = sym;
  amtui_evento(&e);
}

static void testeAmigoParseEResenhas(void) {
  RecAmigo a;
  RecResenha revs[4];
  long long agora = (long long)time(NULL);
  char json[4096];
  int nr;

  snprintf(json, sizeof json,
    "{\"id\":\"nuvio:marina\",\"nome\":\"Marina Costa\",\"avatar\":\"http://img/m.png\","
    "\"grau\":1,\"desde\":%lld,\"origem\":\"codigo\",\"compartilha\":1,"
    "\"mes\":{\"mes\":\"2026-11\",\"seg\":7200,\"filmes\":4,\"series\":2},"
    "\"gostou\":[{\"imdb\":\"tt9900001\",\"midia\":\"movie\",\"titulo\":\"Já Visto\",\"criado\":%lld},"
    "{\"imdb\":\"tt9900002\",\"midia\":\"movie\",\"titulo\":\"Fresh\",\"criado\":%lld}],"
    "\"recs\":[{\"id\":77,\"criado\":%lld,\"imdb\":\"tt9900002\",\"tipo\":\"movie\","
    "\"titulo\":\"Fresh\",\"estado\":\"entregue\",\"resposta\":\"Vamos ver!\"}],"
    "\"gosto\":{\"total\":3,\"iguais\":2,\"pct\":67,"
    "\"filmes\":{\"total\":2,\"iguais\":2},\"series\":{\"total\":1,\"iguais\":0},"
    "\"comum\":{\"filmes\":4,\"series\":1},"
    "\"generos\":[\"Ficção científica\",\"Drama\",\"ExtraIgnored\"]},"
    "\"conquistas\":[{\"chave\":\"trilha:ficcao\",\"nome\":\"Explorador\",\"nivel\":2,\"vistos\":5,\"total\":10,\"quando\":%lld},"
    "{\"chave\":\"dir:nolan\",\"nome\":\"Nolan\",\"nivel\":4,\"vistos\":8,\"total\":8,\"quando\":%lld}],"
    "\"resenhas\":[{\"imdb\":\"tt9900002\",\"midia\":\"movie\",\"nota10\":9,\"tags\":5,"
    "\"texto\":\"Final incrível que vira tudo.\",\"spoiler\":1,\"atualizado\":%lld}]}",
    agora - 60 * 86400, agora - 300, agora - 200, agora - 100, agora - 500, agora - 400, agora - 150);

  assert(amigoParse(json, &a));
  assert(a.compartilha == 1);
  assert(a.nConquistas == 2);
  assert(!strcmp(a.conquistas[0].chave, "trilha:ficcao"));
  assert(!strcmp(a.conquistas[0].nome, "Explorador"));
  assert(a.conquistas[0].nivel == 2 && a.conquistas[0].vistos == 5 && a.conquistas[0].total == 10);
  assert(!strcmp(a.conquistas[1].chave, "dir:nolan") && a.conquistas[1].nivel == 4);
  assert(a.nResenhas == 1);
  assert(!strcmp(a.resenhas[0].imdb, "tt9900002"));
  assert(!strcmp(a.resenhas[0].pessoaId, "nuvio:marina"));
  assert(!strcmp(a.resenhas[0].pessoaNome, "Marina Costa"));
  assert(a.resenhas[0].nota10 == 9 && a.resenhas[0].tags == 5 && a.resenhas[0].spoiler == 1);
  assert(strstr(a.resenhas[0].texto, "Final") != NULL);
  assert(a.nGeneros == 2);
  assert(!strcmp(a.generos[0], "Ficção científica"));
  assert(!strcmp(a.generos[1], "Drama"));

  // Privado (compartilha = 0): deve zerar conquistas, resenhas, gostos e generos.
  snprintf(json, sizeof json,
    "{\"id\":\"nuvio:marina\",\"nome\":\"Marina Costa\",\"compartilha\":0,"
    "\"mes\":{\"seg\":999},\"agora\":{\"imdb\":\"tt1\"},\"gostou\":[{\"imdb\":\"tt1\"}],"
    "\"gosto\":{\"total\":10,\"iguais\":8,\"pct\":80,\"generos\":[\"Drama\"]},"
    "\"conquistas\":[{\"chave\":\"trilha:cult\",\"nome\":\"Cult\",\"nivel\":1}],"
    "\"resenhas\":[{\"imdb\":\"tt9900002\",\"nota10\":8,\"texto\":\"segredo\",\"spoiler\":1}]}");
  assert(amigoParse(json, &a));
  assert(a.compartilha == 0);
  assert(a.temMes == 0 && a.temAgora == 0 && a.temGosto == 0 && a.nGostou == 0 && a.temCmp == 0);
  assert(a.nConquistas == 0 && a.nResenhas == 0 && a.nGeneros == 0);
  assert(a.conquistas[0].chave[0] == 0 && a.resenhas[0].texto[0] == 0 && a.generos[0][0] == 0);

  // resenhasParse e fila nao bloqueante
  nr = resenhasParse(
    "{\"itens\":[{\"pessoaId\":\"nuvio:p1\",\"pessoaNome\":\"Paulo\",\"imdb\":\"tt0133093\","
    "\"midia\":\"movie\",\"nota10\":9,\"tags\":3,\"texto\":\"Obra-prima!\",\"spoiler\":1,\"atualizado\":1700000000}]}",
    "tt0133093", revs, 4);
  assert(nr == 1);
  assert(!strcmp(revs[0].pessoaId, "nuvio:p1") && revs[0].nota10 == 9 && revs[0].spoiler == 1);

  assert(recomenda_resenha_enviar("tt0133093", "movie", 12, 5, "Excelente", 1, 1) == 1);
  assert(resenhaEnv.pendente == 1 && resenhaEnv.nota10 == 10 && resenhaEnv.spoiler == 1);
  assert(recomenda_resenha_enviar("invalido", "movie", 5, 0, "x", 0, 1) == 0);
  recomenda_resenhas_pedir("tt0133093");
  assert(!strcmp(resenhasPedido, "tt0133093") && resenhasBuscar == 1);
}

static void testeNomeCurtoUtf8(void) {
  char out[64], tiny[7];

  socialvis_nome_curto("Ana", out, sizeof out);
  assert(!strcmp(out, "Ana"));

  socialvis_nome_curto("JoaoPedroAvila1", out, sizeof out);
  assert(contarCodepoints(out) == 15 && !strcmp(out, "JoaoPedroAvila1"));

  socialvis_nome_curto("JoãoPedroÁvila1", out, sizeof out);
  verificarUtf8Valido(out);
  assert(contarCodepoints(out) == 15 && !strcmp(out, "JoãoPedroÁvila1"));

  socialvis_nome_curto("alexandre_maratonista", out, sizeof out);
  verificarUtf8Valido(out);
  assert(contarCodepoints(out) == 11);
  assert(!strcmp(out, "alexandre_\xe2\x80\xa6"));

  // Acentos multi-byte: 20 codepoints -> 10 codepoints + "..." sem cortar UTF-8
  socialvis_nome_curto("JoséÁlvaresDeAzevedo", out, sizeof out);
  verificarUtf8Valido(out);
  assert(contarCodepoints(out) == 11);
  assert(!strcmp(out, "JoséÁlvare\xe2\x80\xa6"));

  // Emojis 4 bytes: 16 emojis -> 10 emojis + "..." (40 + 3 = 43 bytes)
  socialvis_nome_curto("🎬🍿🎭🎬🍿🎭🎬🍿🎭🎬🍿🎭🎬🍿🎭🎬", out, sizeof out);
  verificarUtf8Valido(out);
  assert(contarCodepoints(out) == 11);
  assert(strlen(out) == 43);

  // Buffer pequeno nao estoura e termina em UTF-8 valido
  socialvis_nome_curto("JoséÁlvaresDeAzevedo", tiny, sizeof tiny);
  verificarUtf8Valido(tiny);
}

static void semearAmigoServidor(const char *id, const char *nome, int gostoTotal, int gostoIguais,
                                int spoiler, int soVisto) {
  long long agora = (long long)time(NULL);
  char json[4096];
  snprintf(json, sizeof json,
    "{\"id\":\"%s\",\"nome\":\"%s\",\"grau\":1,\"desde\":%lld,\"origem\":\"codigo\",\"compartilha\":1,"
    "\"mes\":{\"mes\":\"2026-11\",\"seg\":3600,\"filmes\":2,\"series\":1},"
    "\"gostou\":[{\"imdb\":\"tt9900001\",\"midia\":\"movie\",\"titulo\":\"Já Visto\",\"criado\":%lld}%s],"
    "\"recs\":[{\"id\":9,\"criado\":%lld,\"imdb\":\"tt9900002\",\"tipo\":\"movie\",\"titulo\":\"Fresh\",\"estado\":\"aberta\"}],"
    "\"gosto\":{\"total\":%d,\"iguais\":%d,\"pct\":%d,"
    "\"filmes\":{\"total\":%d,\"iguais\":%d},\"comum\":{\"filmes\":3,\"series\":1},"
    "\"generos\":[\"Ficção científica\",\"Drama\"]},"
    "\"conquistas\":[{\"chave\":\"trilha:terror\",\"nome\":\"Terror\",\"nivel\":3,\"vistos\":4,\"total\":5,\"quando\":%lld}],"
    "\"resenhas\":[{\"imdb\":\"tt9900002\",\"midia\":\"movie\",\"nota10\":9,\"tags\":5,"
    "\"texto\":\"Reviravolta secreta no ato final.\",\"spoiler\":%d,\"atualizado\":%lld}]}",
    id, nome, agora - 90 * 86400, agora - 200,
    soVisto ? "" : ",{\"imdb\":\"tt9900002\",\"midia\":\"movie\",\"titulo\":\"Fresh\",\"criado\":1700000100}",
    agora - 150, gostoTotal, gostoIguais,
    gostoTotal > 0 ? (100 * gostoIguais + gostoTotal / 2) / gostoTotal : 0,
    gostoTotal, gostoIguais, agora - 300, spoiler, agora - 120);

  SDL_LockMutex(mtx);
  snprintf(amigoPedido, sizeof amigoPedido, "%s", id);
  assert(amigoParse(json, &amigo));
  temAmigo = 1;
  amigoEstado = REC_SOC_OK;
  SDL_UnlockMutex(mtx);
}

static void testePerfilAfinidadeSalvosSpoiler(void) {
  CatItem visto = {0}, naoVisto = {0}, catSeed[2];
  SvPerfil sp;
  char notaTxt[32], *arqSalvos;
  char pid[96];

  salvos_iniciar();
  snprintf(visto.imdb, sizeof visto.imdb, "tt9900001");
  snprintf(visto.tipo, sizeof visto.tipo, "movie");
  snprintf(visto.titulo, sizeof visto.titulo, "Já Visto");
  visto.progresso = 100;

  snprintf(naoVisto.imdb, sizeof naoVisto.imdb, "tt9900002");
  snprintf(naoVisto.tipo, sizeof naoVisto.tipo, "movie");
  snprintf(naoVisto.titulo, sizeof naoVisto.titulo, "Fresh");
  naoVisto.progresso = 0;

  catSeed[0] = visto;
  catSeed[1] = naoVisto;
  cat_definir(catSeed, 2);
  cat_historico_definir_id("tt9900001", "movie", 1);
  assert(socialvis_meu_estado("tt9900001", NULL, NULL, NULL) == 2);

  nContatos = 2;
  memset(contatos, 0, sizeof contatos);
  snprintf(contatos[0].id, sizeof contatos[0].id, "nuvio:marina");
  snprintf(contatos[0].nome, sizeof contatos[0].nome, "Marina Costa");
  snprintf(contatos[0].origem, sizeof contatos[0].origem, "codigo");
  snprintf(contatos[1].id, sizeof contatos[1].id, "nuvio:lucas");
  snprintf(contatos[1].nome, sizeof contatos[1].nome, "Lucas_Muito_Comprido_Demais");
  snprintf(contatos[1].origem, sizeof contatos[1].origem, "codigo");

  // 1) "Em formacao" (3 de 5) vs 84% (21 de 25)
  socialvis_atualizar();
  socialvis_abrir_perfil("nuvio:marina");
  semearAmigoServidor("nuvio:marina", "Marina Costa", 3, 2, 1, 0);
  assert(socialvis_perfil("nuvio:marina", &sp));
  assert(sp.cmp[SV_CMP_MATCH].estado == SV_CMPE_POUCOS);
  assert(sp.cmp[SV_CMP_MATCH].total == 3);
  assert(sp.nConquistas == 1 && sp.nResenhas == 1);
  assert(!strcmp(sp.generosComum, "Ficção científica · Drama"));

  // A presença compartilhada no perfil não depende de outro evento igual no feed.
  assert(!sp.a.agora);
  SDL_LockMutex(mtx);
  assert(amigoParse("{\"id\":\"nuvio:marina\",\"nome\":\"Marina\",\"compartilha\":1,"
                    "\"agora\":{\"imdb\":\"tt9900002\",\"midia\":\"movie\",\"titulo\":\"Fresh\"}}",
                    &amigo));
  amigo.agora.quando = (long long)time(NULL);
  SDL_UnlockMutex(mtx);
  assert(socialvis_perfil("nuvio:marina", &sp));
  assert(sp.a.agora && sp.nAssistindo && sp.assistindo[0].acao == SV_AGORA);
  assert(!strcmp(sp.assistindo[0].titulo, "Fresh"));
  SDL_LockMutex(mtx);
  amigo.agora.quando -= 16 * 60;
  SDL_UnlockMutex(mtx);
  assert(socialvis_perfil("nuvio:marina", &sp) && !sp.a.agora);

  semearAmigoServidor("nuvio:marina", "Marina Costa", 25, 21, 1, 0);
  assert(socialvis_perfil("nuvio:marina", &sp));
  assert(sp.cmp[SV_CMP_MATCH].estado == SV_CMPE_OK);
  assert(sp.cmp[SV_CMP_MATCH].pct == 84);
  socialvis_nota_texto(sp.resenhas[0].nota10, notaTxt, sizeof notaTxt);
  assert(strstr(notaTxt, "4") != NULL && strstr(notaTxt, "/ 5") != NULL);

  // 2) Fallback util quando todos os titulos do amigo ja foram vistos
  amigoperfil_abrir("nuvio:lucas");
  semearAmigoServidor("nuvio:lucas", "Lucas_Muito_Comprido_Demais", 10, 8, 1, 1);
  amigoperfil_atualizar(1.0f / 60.0f, SDL_GetTicks() + 2000u);
  assert(apTodosVistos == 1 && apNPrat == 1 && !strcmp(apPrat[0].imdb, "tt9900001"));

  // 3) Filtragem dos ja vistos + Salvar persistente + Acoes Juntos/Trava
  amigoperfil_abrir("nuvio:marina");
  semearAmigoServidor("nuvio:marina", "Marina Costa", 3, 2, 1, 0);
  amigoperfil_atualizar(1.0f / 60.0f, SDL_GetTicks() + 4000u);
  assert(apTodosVistos == 0 && apNPrat == 1 && !strcmp(apPrat[0].imdb, "tt9900002"));
  assert(!salvos_tem("tt9900002"));
  if (fila == AP_F_HERO) {
    enviarTecla(SDLK_DOWN); // AP_F_LINK
    enviarTecla(SDLK_DOWN); // AP_F_CARTAZ
  }
  assert(fila == AP_F_CARTAZ && col == 0);
  enviarTecla(SDLK_DOWN); // -> AP_F_SALVAR
  assert(fila == AP_F_SALVAR && col == 0);
  enviarTecla(SDLK_RETURN);
  assert(salvos_tem("tt9900002") == 1);
  assert(fila == AP_F_SALVAR && col == 0); // mantem foco ao salvar
  arqSalvos = dados_ler("salvos-p1.txt");
  assert(arqSalvos && strstr(arqSalvos, "tt9900002") != NULL);
  free(arqSalvos);
  enviarTecla(SDLK_RETURN); // desfaz
  assert(salvos_tem("tt9900002") == 0);

  // Assistir Juntos & Travar serie
  enviarTecla(SDLK_UP); // AP_F_CARTAZ
  enviarTecla(SDLK_UP); // AP_F_LINK
  enviarTecla(SDLK_UP); // AP_F_HERO col 0 (Assistir Juntos)
  assert(fila == AP_F_HERO && col == 0);
  enviarTecla(SDLK_RETURN);
  assert(amigoperfil_pediu_juntos(pid, sizeof pid) == 1 && !strcmp(pid, "nuvio:marina"));
  assert(amigoperfil_pediu_juntos(pid, sizeof pid) == 0);
  enviarTecla(SDLK_RIGHT); // col 1 (Travar serie)
  enviarTecla(SDLK_RETURN);
  assert(amigoperfil_pediu_trava(pid, sizeof pid) == 1 && !strcmp(pid, "nuvio:marina"));
  assert(amigoperfil_pediu_trava(pid, sizeof pid) == 0);

  // 4) Sub-visao Avaliacoes e indicacoes + veu de spoiler + reset ao sair/trocar amigo
  enviarTecla(SDLK_DOWN); // AP_F_LINK
  assert(fila == AP_F_LINK);
  enviarTecla(SDLK_RETURN);
  assert(apVisao == 1 && apSpoilerVisivel[0] == 0);
  assert(fila == AP_R_SPOILER);
  enviarTecla(SDLK_RETURN);
  assert(apSpoilerVisivel[0] == 1);
  enviarTecla(SDLK_RETURN);
  assert(apSpoilerVisivel[0] == 0);
  enviarTecla(SDLK_RETURN);
  assert(apSpoilerVisivel[0] == 1);
  enviarTecla(SDLK_ESCAPE); // Voltar reseta spoiler
  assert(apVisao == 0 && apSpoilerVisivel[0] == 0);

  // Entrar de novo, revelar, voltar e trocar amigo via barra horizontal
  enviarTecla(SDLK_RETURN);
  enviarTecla(SDLK_RETURN);
  assert(apSpoilerVisivel[0] == 1);
  enviarTecla(SDLK_DOWN); // AP_R_ACOES
  enviarTecla(SDLK_RIGHT); // Vamos ver juntos!
  enviarTecla(SDLK_RETURN);
  assert(apJuntosEnviado == 1);
  assert(amigoperfil_pediu_juntos(pid, sizeof pid) == 1);
  enviarTecla(SDLK_ESCAPE);
  assert(apVisao == 0 && apSpoilerVisivel[0] == 0);
  enviarTecla(SDLK_UP); // AP_F_HERO
  enviarTecla(SDLK_UP); // AP_F_AMIGOS
  assert(fila == AP_F_AMIGOS);
  enviarTecla(SDLK_RIGHT); // troca para nuvio:lucas e reseta estado
  assert(!strcmp(pessoa, "nuvio:lucas") && apSpoilerVisivel[0] == 0 && apJuntosEnviado == 0);
}

static void testeAmtuiEASlotsHome(void) {
  AmigosTitulo at = {0};

  // Resenha com spoiler em amigostitulo_ui: OK revela/oculta sem fechar a folha
  SDL_LockMutex(mtx);
  nResenhasTitulo = 1;
  snprintf(resenhasImdb, sizeof resenhasImdb, "tt0133093");
  memset(&resenhasTitulo[0], 0, sizeof resenhasTitulo[0]);
  snprintf(resenhasTitulo[0].pessoaId, sizeof resenhasTitulo[0].pessoaId, "nuvio:marina");
  snprintf(resenhasTitulo[0].pessoaNome, sizeof resenhasTitulo[0].pessoaNome, "Marina");
  snprintf(resenhasTitulo[0].imdb, sizeof resenhasTitulo[0].imdb, "tt0133093");
  snprintf(resenhasTitulo[0].texto, sizeof resenhasTitulo[0].texto, "Spoilers pesados do final.");
  resenhasTitulo[0].nota10 = 9;
  resenhasTitulo[0].tags = 5;
  resenhasTitulo[0].spoiler = 1;
  SDL_UnlockMutex(mtx);

  snprintf(at.imdb, sizeof at.imdb, "tt0133093");
  at.n = 1;
  at.total = 1;
  snprintf(at.a[0].id, sizeof at.a[0].id, "nuvio:marina");
  snprintf(at.a[0].nome, sizeof at.a[0].nome, "Marina");
  at.a[0].reacao = SV_REAC_GOSTOU;

  amtui_abrir(&at, 0, 0, "Matrix");
  assert(amtui_aberta() == 1);
  enviarTeclaAmtui(SDLK_RETURN);
  assert(amtui_aberta() == 1); // spoiler revelado, folha NAO fechou
  enviarTeclaAmtui(SDLK_RETURN);
  assert(amtui_aberta() == 1); // reocultado, folha continua aberta
  enviarTeclaAmtui(SDLK_ESCAPE);
  assert(amtui_aberta() == 0);

  // Linha sem spoiler fecha normalmente no OK
  SDL_LockMutex(mtx);
  resenhasTitulo[0].spoiler = 0;
  SDL_UnlockMutex(mtx);
  amtui_abrir(&at, 0, 0, "Matrix");
  assert(amtui_aberta() == 1);
  enviarTeclaAmtui(SDLK_RETURN);
  assert(amtui_aberta() == 0);

  // Estilos M5 (0..2) na fileira da Home (sem card "+ Adicionar")
  socialvis_atualizar();
  assert(!amigosfil_convite());
  {
    int op = ajustes_rapido_op("friendsRowStyleLocal");
    int style;
    assert(op >= 0);
    // Estilo 0 (Em alta entre amigos)
    assert(ajustes_amigos_estilo() == 0);
    assert(amigosfil_n_colunas() >= 1);
    amigosfil_ok(0);
    assert(amigosfil_pediu_adicionar() == 0);
    // Passa pelos demais estilos M5 (1..2)
    for (style = 1; style <= 2; style++) {
      assert(ajustes_rapido_passo(op, 1));
      assert(ajustes_amigos_estilo() == style);
      assert(amigosfil_n_colunas() >= 1);
      amigosfil_ok(0);
      assert(amigosfil_pediu_adicionar() == 0);
    }
  }
}

int main(void) {
  const char *ddir = getenv("NUVIO_DADOS");
  dados_iniciar("deploy/app/art");
  if (ddir && ddir[0]) ajustes_dir(ddir);
  recomenda_iniciar();
  aparecer = REC_APARECER_SIM;
  alcance = 1;
  testeAmigoParseEResenhas();
  testeNomeCurtoUtf8();
  testePerfilAfinidadeSalvosSpoiler();
  testeAmtuiEASlotsHome();
  puts("PASS: amigo_onda4");
  return 0;
}
