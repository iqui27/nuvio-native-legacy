#include "jellyfin.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define OWNER "11111111111111111111111111111111"
#define CHILD "22222222222222222222222222222222"
#define MISSING "33333333333333333333333333333333"
#define ITEM "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
#define PRIVATE "jf:beadface." ITEM
#define PRIVATE_EP "jf:beadface.e1"
#define OWNER_TOKEN "aio-fixture-owner"
#define CHILD_TOKEN "aio-fixture-child"

static void wiped(const char *pw, size_t n) {
  for (size_t i = 0; i < n; i++) assert(!pw[i]);
}

void testar_aio_protocolo(const char *root) {
  JfConta c = {.usuarioId = OWNER, .token = OWNER_TOKEN, .dispositivoId = "fixture"};
  JfConta plain = {0}, next;
  char base[512];
  int perfil, retry;
  JfAioUsuario users[8];
  JfBiblioteca lib[2];
  JfGenero genres[3];
  JfUserData data;
  CatItem *it = malloc(sizeof *it);
  JfPlayback *play = malloc(sizeof *play);
  CatEp ep[2];
  assert(it && play);
  assert(snprintf(base, sizeof base, "%s/aio", root) < (int)sizeof base);
  assert(jf_publico(base, NULL, &c) == JF_OK);
  assert(!strcmp(c.aio.logo, "https://art.example/logo.png?size=2"));
  assert(!c.aio.configureUrl[0] && c.aio.pinSignIn && !c.aio.personal);
  assert(!strcmp(c.aio.version.tag, "v2.35") && !strcmp(c.aio.version.channel, "stable") &&
         !strcmp(c.aio.version.commit, "abc123"));
  assert(c.aio.features[JF_AIO_REPORTS] == 2 && !jf_aio_tem(&c, JF_AIO_REPORTS));
  assert(jf_aio_tem(&c, JF_AIO_VERSIONS) && !jf_aio_tem(&c, JF_AIO_HISTORY));
  assert(snprintf(base, sizeof base, "%s/aio/plain", root) < (int)sizeof base);
  plain = c;
  assert(jf_publico(base, NULL, &plain) == JF_OK && !jf_aio_tem(&plain, JF_AIO_USERS) && !plain.aio.logo[0]);
  assert(jf_aio_usuarios(&plain, NULL, users, 8) == JF_ERR_FEATURE);
  assert(jf_aio_played_up_to(&plain, NULL, PRIVATE) == JF_ERR_FEATURE);
  assert(jf_aio_dropped(&plain, NULL, PRIVATE, 1) == JF_ERR_FEATURE);
  plain = c;
  plain.tipo = JF_TIPO_EMBY;
  assert(jf_publico(c.base, NULL, &plain) == JF_OK);
  assert(jf_aio_usuarios(&plain, NULL, users, 8) == 4);

  assert(jf_bibliotecas(&c, NULL, lib, 2) == 1 && lib[0].genreRequired);
  assert(jf_generos(&c, NULL, "f00d", genres, 3) == 2);
  assert(!strcmp(genres[0].nome, "None") && !strcmp(genres[1].nome, "Sci-Fi & Fantasy"));
  assert(jf_itens_filtrar(&c, NULL, &lib[0], "Sci-Fi & Fantasy", "Space Opera", 0, 1, it, 1, NULL) == 1);
  assert(!strcmp(it->tipo, "group"));

  assert(jf_episodios(&c, NULL, ITEM, ep, 2) == 2);
  assert(ep[0].filler && !ep[0].recap && !ep[1].filler && ep[1].recap);
  assert(ep[1].servidorUserData.played == 0 && ep[1].servidorUserData.favorite == 1 &&
         ep[1].servidorUserData.likes == -1);
  assert(jf_detalhe(&c, NULL, ITEM, it) == JF_OK && it->servidorUserData.played == 1 &&
         it->servidorUserData.favorite == 0 && it->servidorUserData.likes == 0);

  assert(jf_playbackinfo(&c, NULL, ITEM, JF_BACKEND_HOST, play) == JF_OK && play->n == 8 && play->mais);
  assert(!strcmp(play->sessao[0].versao.id, "stable-first") && !strcmp(play->sessao[0].fonteId, ITEM));
  assert(!strcmp(play->sessao[0].versao.nome, "Version One") &&
         !strcmp(play->sessao[0].versao.descricao, "Release notes") &&
         !strcmp(play->sessao[0].versao.bingeGroup, "fixture|1080p") &&
         !strcmp(play->fonte[0].bingeGroup, "jellyfin|DirectPlay|fixture|1080p"));
  assert(!strcmp(play->fonte[1].arquivo, "movie#1?.mkv") && !strstr(play->fonte[1].url, "/mnt/private"));
  assert(!strcmp(play->fonte[2].arquivo, "video.mp4") &&
         !strstr(play->fonte[2].url, "ApiKey=") && !strstr(play->fonte[2].url, "api_key=") &&
         !strcmp(play->fonte[2].url, "https://cdn.example/video.mp4?signature=valid"));
  JfSessaoPlay selected = play->sessao[0], resolved;
  assert(jf_aio_resolver_fonte(&c, NULL, JF_BACKEND_HOST, &selected, &resolved) == JF_OK);
  assert(!strcmp(resolved.versao.id, "stable-first") && !strcmp(resolved.fonteId, ITEM));
  assert(strstr(resolved.url, "/aio/Videos/") && strstr(resolved.url, "ApiKey="));
  assert(strstr(resolved.urlFinal, "/cdn/redirected.mp4?sig=ok") && !strstr(resolved.urlFinal, "ApiKey="));
  assert(jf_reportar(&c, NULL, JF_REL_INICIO, &resolved, 1.0) == JF_OK);
  strcpy(selected.versao.id, "stale-version");
  assert(jf_aio_resolver_fonte(&c, NULL, JF_BACKEND_HOST, &selected, &resolved) == JF_ERR_EXPIRADO);
  JfPlaybackOpcoes opts = {.refresh = 1, .inicio = 8};
  assert(jf_playbackinfo_ex(&c, NULL, ITEM, JF_BACKEND_HOST, &opts, play) == JF_OK && play->n == 2 && !play->mais);
  assert(!strcmp(play->sessao[0].versao.id, "release-8"));
  assert(jf_playbackinfo(&plain, NULL, ITEM, JF_BACKEND_HOST, play) == JF_OK && play->n == 8 && play->mais);
  assert(!strcmp(play->sessao[0].versao.bingeGroup, "fixture|1080p") &&
         !strcmp(play->fonte[0].bingeGroup, "emby|DirectPlay|fixture|1080p"));
  char external[150] = "https://cdn.example/video.mp4?signature=valid";
  jf_anexar_apikey(&c, external, sizeof external);
  assert(!strcmp(external, "https://cdn.example/video.mp4?signature=valid"));

  assert(jf_aio_usuarios(&c, NULL, users, 8) == 4);
  assert(!strcmp(users[0].id, OWNER) && users[0].needs == JF_AIO_NENHUM);
  assert(!strcmp(users[1].id, CHILD) && users[1].needs == JF_AIO_PIN && !users[1].avatar[0]);
  assert(users[2].needs == JF_AIO_SENHA && users[3].needs == JF_AIO_SENHA_PIN);
  char wrong[] = "wrong", absent[] = "0000", limited[] = "rate", reused[] = "reuse", baduser[] = "mismatch";
  assert(jf_aio_token(&c, NULL, CHILD, wrong, &next, &retry) == JF_ERR_AUTH);
  wiped(wrong, sizeof wrong);
  assert(jf_aio_token(&c, NULL, MISSING, absent, &next, &retry) == JF_ERR_EXPIRADO);
  wiped(absent, sizeof absent);
  assert(jf_aio_token(&c, NULL, CHILD, limited, &next, &retry) == JF_ERR_LIMITE && retry == 17);
  wiped(limited, sizeof limited);
  assert(jf_aio_token(&c, NULL, CHILD, reused, &next, &retry) == JF_ERR_FORMATO && !next.token[0]);
  wiped(reused, sizeof reused);
  assert(jf_aio_token(&c, NULL, CHILD, baduser, &next, &retry) == JF_ERR_FORMATO && !next.token[0]);
  wiped(baduser, sizeof baduser);
  RedeGrupo *grupo = rede_grupo_criar();
  assert(grupo);
  RedeJob *job = rede_job_criar(grupo);
  assert(job);
  rede_grupo_avancar(grupo);
  char cancelado[] = "1234";
  assert(jf_aio_token(&c, job, CHILD, cancelado, &next, &retry) == JF_ERR_CANCELADO && !next.token[0]);
  wiped(cancelado, sizeof cancelado);
  rede_job_soltar(job);
  rede_grupo_soltar(grupo);
  assert(jf_aio_played_up_to(&c, NULL, "jf:deadbeef.e1") == JF_ERR_OUTRO_SERVIDOR);
  assert(jf_aio_played_up_to(&c, NULL, ITEM) == JF_ERR_ENTRADA);
  assert(jf_aio_played_up_to(&c, NULL, PRIVATE_EP) == JF_OK);
  assert(jf_aio_dropped(&c, NULL, "jf:beadface.bbbb", 1) == JF_ERR_ENTRADA);
  assert(jf_aio_dropped(&c, NULL, PRIVATE, 1) == JF_OK);
  assert(jf_aio_dropped(&c, NULL, PRIVATE, 0) == JF_OK);
  assert(jf_detalhe(&c, NULL, ITEM, it) == JF_OK && it->servidorUserData.likes == 1);
  const char json[] = "{\"Likes\":null,\"Played\":true,\"IsFavorite\":false}";
  jf_ler_user_data(json, sizeof json - 1, &data);
  assert(data.likes == -1 && data.played == 1 && data.favorite == 0);

  unsigned gen = jf_setup_conta(0, &next, &perfil);
  assert(jf_setup_aceitar(0, &c, perfil, gen));
  gen = jf_setup_conta(0, &next, &perfil);
  assert(!strcmp(next.token, OWNER_TOKEN));
  char pin[] = "1234";
  assert(jf_aio_trocar_usuario(0, CHILD, pin, &retry) == JF_OK);
  wiped(pin, sizeof pin);
  assert(jf_setup_conta(0, &next, &perfil) != gen && !strcmp(next.usuarioId, CHILD) &&
         !strcmp(next.token, CHILD_TOKEN) && !strcmp(next.aioUsuarioLegado, OWNER));
  assert(!jf_setup_aceitar(0, &c, perfil, gen));
  assert(jf_aio_usuarios(&next, NULL, users, 8) == 1 && users[0].hidden && !strcmp(users[0].id, CHILD));
  strcpy(selected.versao.id, "stable-first");
  assert(jf_aio_resolver_fonte(&next, NULL, JF_BACKEND_HOST, &selected, &resolved) == JF_ERR_REDE);
  free(it);
  free(play);
  puts("jellyfin AIO protocol ok");
}
