// O BALAO DO CH+ (prancha Expansao 04), no app inteiro com GL:
//   1. aparece no primeiro aviso que abre e so vale depois de lido;
//   2. ensinado, nao volta, nem depois de reler o disco;
//   3. "novidades" e "sense" tem licao propria, uma vez cada;
//   4. aviso que so informa, ou tela em que o CH+ nao chega nele: sem balao;
//   5. tirado antes de ser lido, volta no proximo; abrir o aviso tambem ensina.
//   bash tests/ilha_balao.sh [pasta das capturas]
#define main fluxo01_main
#include "fluxo01_ilha_shot.c"
#undef main
#include "avisodisp.h"
#include "faroltexto.h"
#include "idioma.h"
float ilha_shot_balao(void);

static void andar(int quadros, int pode) {
  for (int i = 0; i < quadros; i++) { ilha_balao_permitir(pode && ilha_aviso_abre()); passo(16); }
}
static void zerar(void) {
  cena(azul); andar(60, 1);
  assert(ilha_shot_balao() == 0.f);
  assert(dados_gravar(AVD_ARQ, "")); avisodisp_esquecer();
}
static void convite(const char *chave) {
  IlhaModal m = {.nBotoes = 1};
  snprintf(m.titulo, sizeof m.titulo, "Assistir Ruptura juntos?");
  snprintf(m.botao[0], sizeof m.botao[0], "Entrar");
  ilha_avisar_ex(&(IlhaAvisoEx){.chave = chave, .tipo = ILHA_ACENTO, .texto = "Ana te chamou",
    .rostoNome = "Ana", .ms = 60000u, .modal = &m, .comHora = 1});
}
static void aviso1(const IlhaAvisoEx *e, int esperado, const char *licao, const char *png) {
  cena(azul); andar(60, 1);
  ilha_avisar_ex(e); andar(200, 1);
  assert((ilha_shot_balao() == 1.f) == esperado);
  if (licao) assert(avisodisp_tem(licao));
  if (png) capturar(png, "Ilha");
}

int main(int argc, char **argv) {
  assert(argc == 2);
  setvbuf(stdout, NULL, _IOLBF, 0);
  saida = argv[1]; motion = stderr;
  artes_iniciar();
  const char *dados = getenv("NUVIO_DADOS"); assert(dados);
  dados_iniciar(dados);
  assert(dados_gravar("aparencia-20.txt", "1\n"));
  assert(dados_gravar("ajustes.txt", "idioma 0\nescalaTextoVersaoLocal 1\nescalaTextoLocal 2\ncollapseSidebar 1\n"));
  assert(dados_gravar("perfis.txt", "1\t0\t1\t0\t#4831A1\tMaya\t\t\t0\n2\t1\t0\t0\t#1E88E5\tJake\t\t\t0\n"));
  assert(dados_gravar("perfil.txt", "1\n"));
  perfis_carregar_ativo(); ajustes_dir(dados); layout_modo_definir(0);
  assert(layout_tv_ativo() && ajustes_idioma() == IDIOMA_PT);
  app_shot_sessao_pronta(); layout_tela_definir(SHOT_W, SHOT_H);
  shot = fluxo00_shot_iniciar("Balao da Ilha");
  gfx_escala_ui_definir(1.f); gfx_escala_txt_definir(1.f);
  gfx_icones_dir("deploy/app/art");
  assert(gfx_snap_iniciar(SHOT_W, SHOT_H)); assert(menu_iniciar());
  carregarArte(azul); carregarArte(clara);

  // 1. Nasce com o aviso, e so fica ensinado depois de lido.
  zerar(); convite("a");
  andar(50, 1);
  assert(ilha_shot_balao() > .5f && !avisodisp_tem("dica:ilha-abre"));
  andar(100, 1);
  assert(ilha_shot_balao() == 1.f && avisodisp_tem("dica:ilha-abre"));
  capturar("balao-1-primeira-vez", "Ilha");
  andar(200, 1); assert(ilha_shot_balao() == 1.f);   // gravado, segue ate o aviso sair
  ilha_retirar("a"); andar(40, 1); assert(ilha_shot_balao() == 0.f);

  // 2. O proximo aviso vem limpo, tambem com o disco relido.
  avisodisp_esquecer(); convite("b"); andar(200, 1);
  assert(ilha_shot_balao() == 0.f);
  capturar("balao-2-depois", "Ilha");

  // 3. As licoes proprias.
  const IlhaAvisoEx nova = {.chave = "av:update:9", .tipo = ILHA_ACENTO, .icone = "aj_download", .ms = 60000u, .acao = 1,
    .titulo = "Atualização disponível", .texto = "Versão 2.1.4 disponível. Você está na 2.1.3.",
    .dica = "Ver o que mudou", .balao = "Aperte para ver o que mudou", .balaoId = "novidades"};
  const IlhaAvisoEx falha = {.chave = "farol", .tipo = ILHA_ERRO, .prior = ILHA_P1, .icone = "aj_sparkles", .ms = 60000u,
    .texto = FT_PILULA_FALHA, .dica = FT_ABRE_O_FAROL, .balao = FT_BALAO_FALHA, .balaoId = "sense", .tecla = 1, .acao = 1};
  aviso1(&nova, 1, "dica:ilha-abre:novidades", "balao-3-novidades");
  aviso1(&falha, 1, "dica:ilha-abre:sense", "balao-4-sense");
  aviso1(&nova, 0, NULL, NULL);
  aviso1(&falha, 0, NULL, "balao-5-sense-depois");

  // 4. So informa, ou o CH+ nao chega nele.
  zerar();
  ilha_avisar("info", ILHA_OK, "aj_wifi", "Internet de volta", 60000u, 0); andar(200, 1);
  assert(ilha_shot_balao() == 0.f);
  zerar(); convite("c"); andar(200, 0);
  assert(ilha_shot_balao() == 0.f && !avisodisp_tem("dica:ilha-abre"));

  // 5. Tirado antes de ser lido, volta no proximo; abrir tambem ensina.
  zerar(); convite("d"); andar(45, 1); assert(ilha_shot_balao() > 0.f);
  ilha_retirar("d"); andar(60, 1); assert(!avisodisp_tem("dica:ilha-abre"));
  convite("e"); andar(45, 1); assert(ilha_shot_balao() > 0.f && !avisodisp_tem("dica:ilha-abre"));
  ilha_relogio_focar(1); ilha_ok_armar(); assert(ilha_ok_soltar() == ILHA_OK_CONSUMIDO && ilha_modal_aberto());
  assert(avisodisp_tem("dica:ilha-abre"));
  ilha_relogio_focar(0); andar(60, 1); assert(ilha_shot_balao() == 0.f);
  ilha_modal_fechar(1);

  // 6. A carga da Home: frase, hora e rosto, sem " · Detalhes".
  cena(clara);
  for (int i = 0; i < 80; i++) {
    ilha_atividade_detalhes("Carregamento da Home", "Carregando fileiras…");
    ilha_atividade("Carregando fileiras…", -1.f); passo(16);
  }
  capturar("balao-6-home", "Ilha");
  fluxo00_shot_fechar(shot);
  puts("ilha_balao: ok");
  return 0;
}
