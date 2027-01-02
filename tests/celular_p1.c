// Dois P1 do celular pareado (#1820), sem janela e sem rede:
//   - o "Servidor Nuvio" nao muda pelo celular (nem por link_salvar, nem digitando
//     no campo que a TV abriu): o app manda o token da conta para esse endereco;
//   - Salvar com o campo vazio nao apaga o que estava gravado;
//   - WebDAV/SMB: na mesma URL, vazio preserva; em URL nova, usuario e senha
//     antigos nunca vao junto.
//   bash tests/celular_p1.sh
#include "../src/ajustes.c"
#include "farolgostoui.h"
#include "senseregras.h"
#include <assert.h>
#include <unistd.h>

static int falhas;
#define CONFERE(x) do { if (!(x)) { fprintf(stderr, "FALHA linha %d: %s\n", __LINE__, #x); falhas++; } } while (0)

static void abrirCampo(int op) {
  SDL_Event e = { 0 };
  e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN;
  focarOpcao(op);
  eventoTela(&e);
}
static void nuvioUrl(char *dst, size_t n) { nvbackend_url_personalizada(dst, n); }
static void smb(char *host, char *share, char *user) {
  int temPass = 0;
  dvr_smb_info(host, 160, share, 128, user, 96, &temPass);
}
// A senha nao tem getter (e vai cifrada para o disco): quem a recebe e o
// "testar conexao" do DVR, trocado aqui por um que so a anota.
static char senhaUsada[160];
static int anotarSenha(const char *h, const char *sh, const char *u, const char *pw, char *msg, size_t n) {
  (void)h; (void)sh; (void)u; (void)msg; (void)n;
  snprintf(senhaUsada, sizeof senhaUsada, "%s", pw);
  return 1;
}
static const char *senhaGravada(void) {
  char msg[160];
  snprintf(senhaUsada, sizeof senhaUsada, "(sem teste)");
  dvr_smb_testar(msg, sizeof msg);
  return senhaUsada;
}

int main(void) {
  char dir[] = "/tmp/nuvio-cel-p1.XXXXXX";
  char url[400], host[160], share[128], user[96], re[256];
  assert(mkdtemp(dir)); assert(setenv("NUVIO_DADOS", dir, 1) == 0); unsetenv("NUVIO_CEL");
  dados_iniciar(dir); player_dir(dir); ajustes_dir(dir); layout_modo_definir(0); ajustes_iniciar(); montarTela();

  // 1. Servidor Nuvio nao muda pelo celular.
  assert(nvbackend_definir_url("https://bom.exemplo.test"));
  CONFERE(!ajustes_celular_link("nuvio_url", "https://mau.exemplo.test"));
  nvbackend_descobrir_limpar();
  nuvioUrl(url, sizeof url); CONFERE(!strcmp(url, "https://bom.exemplo.test"));
  CONFERE(!ajustes_celular_link("nuvio_url", ""));
  nuvioUrl(url, sizeof url); CONFERE(!strcmp(url, "https://bom.exemplo.test"));

  teclado_teste_modos(0, 0, 1);   // um aparelho que oferece o celular
  abrirCampo(AJ_NUVIO_BACKEND_URL);
  assert(teclado_aberto() && stCampo == AJ_NUVIO_BACKEND_URL);
  CONFERE(!teclado_campo_id());
  CONFERE(!teclado_campo_receber(teclado_campo_id(), "https://mau.exemplo.test", 1));
  CONFERE(!teclado_modo_existe(TECLADO_MODO_CELULAR));
  teclado_fechar_imediato();
  // O campo seguinte volta a aceitar o celular.
  abrirCampo(AJ_CURADORIA_URL);
  assert(teclado_aberto() && stCampo == AJ_CURADORIA_URL);
  CONFERE(teclado_campo_id() != 0);
  CONFERE(teclado_modo_existe(TECLADO_MODO_CELULAR));
  teclado_fechar_imediato();

  // 2. Campo vazio nao salva.
  CONFERE(ajustes_celular_chave_api("gemini", "AIzaChaveDeTeste123456"));
  CONFERE(ajustes_celular_chave_api("fanart", "0123456789abcdef0123456789abcdef"));
  CONFERE(ajustes_celular_chave_api("animeskip", "cliente-teste"));
  CONFERE(!ajustes_celular_chave_api("gemini", ""));
  CONFERE(!ajustes_celular_chave_api("fanart", "   "));
  CONFERE(!ajustes_celular_chave_api("animeskip", NULL));
  CONFERE(geminiChave[0] && fanartChave[0] && animeskipId[0]);

  CONFERE(ajustes_celular_link("curadoria", "https://exemplo.test/c.json"));
  CONFERE(!ajustes_celular_link("curadoria", ""));
  CONFERE(!strcmp(curadoria_url(), "https://exemplo.test/c.json"));
  CONFERE(ajustes_celular_link("p2p", "192.168.1.5:11470"));
  snprintf(url, sizeof url, "%s", ajustes_p2p_url());
  CONFERE(!ajustes_celular_link("p2p", ""));
  CONFERE(url[0] && !strcmp(ajustes_p2p_url(), url));
  CONFERE(!ajustes_celular_link("kit_home", ""));

  CONFERE(ajustes_celular_filtro("regex", "ESP|Latino"));
  CONFERE(!ajustes_celular_filtro("regex", ""));
  fonteregra_regex(re, sizeof re); CONFERE(!strcmp(re, "ESP|Latino"));
  CONFERE(ajustes_celular_filtro("grupos", "YTS, EZTV"));
  CONFERE(!ajustes_celular_filtro("grupos", ""));
  { FonteFiltroConfig cfg; fontefalha_filtro(&cfg); CONFERE(cfg.grupos[0]); }

  CONFERE(farolgostoui_celular_regra("sem anime"));
  CONFERE(!farolgostoui_celular_regra(""));
  CONFERE(!farolgostoui_celular_regra("  "));
  { SenseRegras r; memset(&r, 0, sizeof r); senseregras_ler(perfis_ativo(), &r);
    SenseRegras zero; memset(&zero, 0, sizeof zero);
    CONFERE(memcmp(&r.livre, &zero.livre, sizeof r.livre)); }

  // WebDAV/SMB: mesma URL, vazio preserva.
  { static const DvrSmbOps ops = { .testar = anotarSenha }; dvr_smb_definir_ops(&ops); }
  CONFERE(ajustes_celular_servidor(3, "https://nas.exemplo.test:5006", "Gravacoes", "ana", "senha-antiga-1"));
  CONFERE(ajustes_celular_servidor(3, "https://nas.exemplo.test:5006", "", "", ""));
  smb(host, share, user);
  CONFERE(!strcmp(share, "Gravacoes") && !strcmp(user, "ana") && !strcmp(senhaGravada(), "senha-antiga-1"));
  CONFERE(ajustes_celular_servidor(3, "https://nas.exemplo.test:5006", "", "", "senha-trocada-2"));
  smb(host, share, user);
  CONFERE(!strcmp(user, "ana") && !strcmp(senhaGravada(), "senha-trocada-2"));
  // URL nova: aplica o que veio, mesmo vazio.
  CONFERE(ajustes_celular_servidor(3, "https://outro.exemplo.test", "", "", ""));
  smb(host, share, user);
  CONFERE(!strcmp(host, "https://outro.exemplo.test") && !share[0] && !user[0] && !senhaGravada()[0]);
  CONFERE(ajustes_celular_servidor(3, "https://nas.exemplo.test:5006", "Fitas", "bia", "senha-nova-3"));
  CONFERE(ajustes_celular_servidor(3, "https://outro.exemplo.test", "", "caio", ""));
  smb(host, share, user);
  CONFERE(!strcmp(user, "caio") && !share[0] && !senhaGravada()[0]);

  if (falhas) { fprintf(stderr, "celular_p1: %d falha(s)\n", falhas); return 1; }
  puts("celular_p1: PASS");
  return 0;
}
