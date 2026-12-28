// Capturas locais A01.2–6 pela interface real e prova dos módulos em D00.1.
// FAROL_SHOT_FONTE=tests/login_estreia_shot.c bash tests/farol_shot.sh <pasta>
#include "fluxo00_shot_common.h"
#include "ajustes.h"
#include "dados.h"
#include "login.h"
#include "logoapp.h"
#include "qr.h"

static Fluxo00Shot tela;
static Uint32 agora;
static const char *pasta;

static void quadro(void) {
  agora += 16;
  SDL_PumpEvents();
  login_atualizar(.016f, agora);
  fluxo00_shot_quadro(tela, agora);
}

static void capturar(LoginTeste t, int entrada, const char *nome) {
  char caminho[1024];
  login_teste_estado(&t);
  login_iniciar();
  login_estreia_ativar(1);
  if (entrada >= 0) assert(login_estreia_abrir(entrada));
  for (int i = 0; i < (t.estado == SES_LOGADO ? 12 : 34); i++) {
    quadro();
    assert(login_estreia_painel());
    login_desenhar(agora);
    SDL_Delay(2);
  }
  snprintf(caminho, sizeof caminho, "%s/%s.png", pasta, nome);
  fluxo00_shot_png(tela, caminho);
}

// O QR ocupa o quadrado interno sem a segunda margem do qrtex, inclusive
// depois de trocar de URL. Testa a leitura do FBO e a validade da textura.
static void conferirQr(LoginTeste t) {
  static unsigned char rgba[363][363][4];
  Qr simbolo;
  login_teste_estado(&t);
  login_iniciar();
  login_estreia_ativar(1);
  quadro();
  assert(qr_gerar(&simbolo, t.url));
  gfx_cor((GfxRect){1172, 223, 451, 451}, 0, 1, 1, 1, 1);
  assert(login_estreia_qr((GfxRect){1216, 267, 363, 363}, 1));
  glReadPixels(1216, 1080-267-363, 363, 363, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
  for (int y = 0; y < simbolo.lado; y++)
    for (int x = 0; x < simbolo.lado; x++) {
      int px = (2*x+1)*363/(2*simbolo.lado), py = (2*y+1)*363/(2*simbolo.lado);
      assert((rgba[362-py][px][0] < 128) == qr_modulo(&simbolo, x, y));
    }
  t.estado = SES_ERRO;
  t.motivo = SES_QR_EXPIRADO_REMOTO;
  login_teste_estado(&t);
  assert(!login_estreia_qr((GfxRect){1216, 267, 363, 363}, 1));
}

int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS");
  assert(argc == 2 && dir && *dir);
  pasta = argv[1];
  dados_iniciar(dir);
  assert(dados_gravar("ajustes.txt", "idioma 0\nvidroLocal 1\n"));
  ajustes_dir(dir);
  tela = fluxo00_shot_iniciar("login-estreia");
  gfx_icones_dir("deploy/app/art");
  logoapp_iniciar("deploy/app/art");
  login_recursos("deploy/app/art");
  LoginTeste t = {.nuvem=1, .estado=SES_AGUARDANDO, .url="https://example.test/vincular",
                  .codigo="035 412", .pagina="example.test/tv", .segundosCodigo=295};
  conferirQr(t);
  t.url = "https://example.test/tv?code=0123456789abcdef0123456789abcdef";
  conferirQr(t);
  capturar(t, LOGIN_ESTREIA_CELULAR, "celular");
  capturar(t, LOGIN_ESTREIA_CODIGO, "codigo");
  capturar(t, LOGIN_ESTREIA_EMAIL, "email");
  t.estado = SES_PEDINDO;
  capturar(t, LOGIN_ESTREIA_CELULAR, "preparando");
  t.estado = SES_ESCANEADO;
  capturar(t, -1, "lido");
  t.estado = SES_TROCANDO;
  capturar(t, -1, "entrando");
  t.estado = SES_LOGADO;
  capturar(t, -1, "conectado");
  t.estado = SES_ERRO;
  t.motivo = SES_QR_EXPIRADO_REMOTO;
  capturar(t, LOGIN_ESTREIA_CODIGO, "expirado");
  t.motivo = SES_QR_RECUSA;
  capturar(t, LOGIN_ESTREIA_CELULAR, "recusado");
  t.nuvem = 0;
  capturar(t, LOGIN_ESTREIA_CELULAR, "sem-servidor");
  // Uma das traduções mais longas do título de confirmação.
  assert(dados_gravar("ajustes.txt", "idioma 5\nvidroLocal 1\n"));
  ajustes_dir(dir);
  assert(ajustes_idioma() == IDIOMA_FR);
  t.nuvem = 1;
  t.estado = SES_ESCANEADO;
  t.motivo = SES_QR_OK;
  capturar(t, -1, "lido-fr");
  login_teste_estado(NULL);
  login_soltar();
  fluxo00_shot_encerrar(tela);
  puts("login_estreia_shot: ok");
  return 0;
}
