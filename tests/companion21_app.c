// Executa os mesmos ganchos da Home e do player de src/app.c, sem abrir o SDL.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint32_t Uint32;
typedef uint64_t NvPerfilSessao;
static NvPerfilSessao sessao = 1;
static int bloqueio, permitido = 1, visivel, apresentou, marcado, gravou, sincronizou;
static int vinculado, disponivel = 1, falha, consultando;
static int companion_carregando_dispositivos(void) { return consultando; }
static const char *homeTrailerBloqueio(void) { return bloqueio ? "intro" : NULL; }
static int celularesPermitidos(void) { return permitido; }
static int central_aberta(void) { return 0; }
static int comecar_visivel(void) { return 0; }
static int diagnostico_intro_aberto(void) { return 0; }
static int home_sair_modal_aberto(void) { return 0; }
static int spot_aberto(void) { return 0; }
static int companionui_folha_fechando(void) { return 0; }
static int tecladocel_aberta(void) { return 0; }
static NvPerfilSessao nv_perfil_sessao_ler(void) { return sessao; }
static int companion_disponivel(void) { return disponivel; }
static int companion_tem_vinculo(void) { return vinculado; }
static int companionui_aberta(void) { return visivel; }
static void companionui_abrir_convite(void) { ++apresentou; visivel = !falha; }
static char *dados_ler(const char *nome) {
  assert(!strcmp(nome, "companion-convite-21.txt"));
  return marcado ? strdup("1") : NULL;
}
static int dados_gravar(const char *nome, const char *valor) {
  assert(!strcmp(nome, "companion-convite-21.txt") && !strcmp(valor, "1"));
  ++gravou;
  return 1;
}
static void dados_sincronizar_logo(void) { ++sincronizou; }
#include "../src/companionconvite.inc"

#include "../src/companion.h"
typedef struct { char rotulo[96], idioma[10], url[24]; } Legenda;
typedef Legenda VideoFaixa;
static const VideoFaixa faixas[] = {
  {"Português SDH", "pt", ""}, {"Português", "pt", ""}, {"Inglês", "en", ""}
};
static const Legenda externas[] = {
  {"Francês", "fr", "vtt-fr"}, {"Espanhol", "es", "srt-es"}
};
static int lidas, ultima = -9, audio = -9, externa, avisos, sons, aberto = 1;
static const char *i18n(const char *s) { return s; }
static int player_aberto(void) { return aberto; }
static int player_com_video(void) { return aberto; }
static int video_n_audio(void) { return 3; }
static int video_n_legenda(void) { return 3; }
static const VideoFaixa *video_legenda(int i) { return &faixas[i]; }
static const VideoFaixa *video_audio(int i) { return &faixas[i]; }
static int addons_n_legendas(void) { return 2; }
static const Legenda *addons_legenda(int i) {
  ++lidas;
  return &externas[lidas == 1 ? i : 1 - i];
}
static void faixas_escolher_embutida(int i) { ultima = i; }
static int faixas_legenda_ativa(void) { return ultima; }
static void faixas_escolher_externa(const Legenda *e) { assert(!strcmp(e->url, "vtt-fr")); ++externa; }
static int video_audio_atual(void) { return audio; }
static void video_escolher_audio(int i) { audio = i; }
static void legsync_audio_trocou(void) { ++sons; }
enum { PLR_TOM_INFO = 0 };
static const char *ultimoIcone;
static void player_toast_ex(const char *t, unsigned ms, const char *ico, int c) {
  assert(t && ms == 2200u && ico && c == PLR_TOM_INFO);
  ultimoIcone = ico;
  ++avisos;
}
#include "../src/companionfaixas.inc"

static void testarFaixas(void) {
  compTrocarLegenda("Português");
  assert(!strcmp(ultimoIcone, "aj_captions"));
  compTrocarAudio("português");
  assert(!strcmp(ultimoIcone, "aj_audio-lines"));
  assert(ultima == 1 && audio == 1 && sons == 1 && avisos == 2);
  compTrocarLegenda("Portugu");
  compTrocarAudio("Faixa removida");
  assert(ultima == 1 && audio == 1 && sons == 1 && avisos == 2);
  lidas = 0;
  compTrocarLegenda("Francês");
  assert(!strcmp(ultimoIcone, "aj_captions"));
  assert(externa == 1 && lidas == 1);
  compTrocarLegenda("off");
  assert(!strcmp(ultimoIcone, "aj_captions-off"));
  assert(ultima == -1);
  compTrocarLegenda("");
  compTrocarAudio(NULL);
  assert(ultima == 0 && audio == 2 && sons == 2);
  compTrocarLegenda("EN");
  assert(ultima == 2);
  aberto = 0;
  compTrocarLegenda("-1");
  compTrocarAudio("pt");
  assert(ultima == 2 && audio == 2 && sons == 2);
  char curto[5];
  compCopiar(curto, sizeof curto, "123á");
  assert(!strcmp(curto, "123"));
}

// O teste de protocolo injeta os comandos emitidos pelo serviço e lê o
// estado serializado pelo motor real. O catálogo e o vídeo são locais.
static int ponte(void) {
  CompMotor m;
  CompEstadoTela st = {0};
  CompCmd cmd;
  char buf[16384];
  comp_motor_iniciar(&m, 1u);
  comp_motor_marcar_ws_aberto(&m, 1);
  strcpy(st.tela, "player");
  strcpy(st.perfilNome, "Henrique");
  strcpy(st.titulo, "Luzes do Norte");
  strcpy(st.imdb, "tt100");
  st.perfil = 1;
  st.pos = 45;
  st.dur = 1800;
  st.tocando = 1;
  st.segundaLegenda = 2;
  ultima = audio = 2;
  for (int i = 0; i < 3; ++i) {
    compCopiar(st.legendas[i], sizeof st.legendas[i], faixas[i].rotulo);
    compCopiar(st.audios[i], sizeof st.audios[i], faixas[i].rotulo);
  }
  for (;;) {
    compCopiar(st.legenda, sizeof st.legenda, ultima < 0 ? "" : faixas[ultima].rotulo);
    compCopiar(st.audio, sizeof st.audio, faixas[audio].rotulo);
    comp_motor_publicar_estado(&m, &st);
    assert(comp_motor_gerar_estado_json(&m, buf, sizeof buf));
    puts(buf);
    fflush(stdout);
    if (!fgets(buf, sizeof buf, stdin)) return 0;
    assert(comp_motor_receber_ws(&m, buf, strlen(buf)));
    assert(comp_motor_pegar_cmd(&m, &cmd));
    switch (cmd.tipo) {
      case COMP_CMD_LEGENDA:
        compTrocarLegenda(cmd.valor);
        if (ultima != 2) st.segundaLegenda = 0;
        break;
      case COMP_CMD_AUDIO: compTrocarAudio(cmd.valor); break;
      case COMP_CMD_PAUSA: st.tocando = 0; break;
      case COMP_CMD_PLAY: st.tocando = 1; break;
      case COMP_CMD_SEEK_REL: st.pos += cmd.delta; break;
      case COMP_CMD_SEEK: st.pos = cmd.pos; break;
      default: assert(0);
    }
  }
}

int main(int argc, char **argv) {
  assert(argc == 2);
  if (!strcmp(argv[1], "protocolo")) return ponte();
  marcado = !strcmp(argv[1], "visto");
  vinculado = !strcmp(argv[1], "ativo");
  falha = !strcmp(argv[1], "falha");
  disponivel = strcmp(argv[1], "indisponivel") != 0;
  permitido = 0;
  companionOferecerNaHome(0);
  companionOferecerNaHome(1000);
  permitido = 1;
  companionOferecerNaHome(1100);
  bloqueio = 1;
  companionOferecerNaHome(2000);
  bloqueio = 0;
  companionOferecerNaHome(2001);
  ++sessao;
  companionOferecerNaHome(3000);
  companionOferecerNaHome(3849);
  assert(!apresentou && !gravou);
  consultando = !strcmp(argv[1], "legado") || !strcmp(argv[1], "consulta");
  companionOferecerNaHome(3850);
  if (consultando) {
    companionOferecerNaHome(5500);
    assert(!apresentou && !gravou);
    vinculado = !strcmp(argv[1], "legado");
    consultando = 0;
    companionOferecerNaHome(5650);
    assert(apresentou == !vinculado);
  }
  visivel = 0;
  companionOferecerNaHome(9000);
  assert(apresentou == (disponivel && !marcado && !vinculado));
  assert(gravou == (disponivel && !marcado && !falha));
  assert(sincronizou == gravou);
  testarFaixas();
  printf("Companion 2.1 • %s e faixas OK\n", argv[1]);
  return 0;
}
