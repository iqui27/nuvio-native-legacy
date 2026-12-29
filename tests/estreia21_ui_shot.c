// Capturas isoladas da biblioteca visual da Estreia 2.1. O controlador,
// login, Companion e Novidades não participam: este teste monta E21Quadro
// diretamente e comprova alvos, repintura determinística e as seis pranchas.
#include "fluxo00_shot_common.h"
#include "estreia21_ui.h"
#include "estreia21_tokens.h"
#include "logoapp.h"
#include <assert.h>
#include <stdint.h>

static Fluxo00Shot shot;
static const char *saida;
static unsigned char *pixels;

static void imagemTeste(int tipo, GfxRect r, float opacidade, int expressao) {
  (void)expressao;
  if (opacidade <= 0 || r.w <= 0 || r.h <= 0) return;
  if (tipo == E21_QR) {
    gfx_cor(r, 0, GFX_TOK_RGBA(NV_E21_TINTA) * opacidade);
    int n = 21;
    float passo = r.w / n;
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
      int quadro = (x * 7 + y * 11 + x * y) % 5 < 2;
      int olho = (x < 7 && y < 7) || (x >= n - 7 && y < 7) || (x < 7 && y >= n - 7);
      if (olho) quadro = x == 0 || y == 0 || x == n - 1 || y == n - 1 || (x % 6 == 0 && y < 7) || (y % 6 == 0 && x < 7) ||
                         (x >= 2 && x <= 4 && y >= 2 && y <= 4) || (x >= n - 5 && x <= n - 3 && y >= 2 && y <= 4) ||
                         (x >= 2 && x <= 4 && y >= n - 5 && y <= n - 3);
      if (quadro) gfx_cor((GfxRect){r.x + x * passo, r.y + y * passo, passo + .5f, passo + .5f}, 0,
                          GFX_TOK_RGBA(NV_E21_BRANCO) * opacidade);
    }
    return;
  }
  unsigned cor = tipo == E21_ANTERIOR ? NV_E21_LUZ_ORIGINAL : tipo == E21_CELULAR ? NV_E21_LUZ_CONTROLE : NV_E21_LUZ_STUDIO;
  gfx_cor(r, .5f, GFX_TOK_RGBA(cor) * (.22f * opacidade));
  gfx_anel(r, .5f, 3, GFX_TOK_RGBA(cor) * opacidade);
  gfx_icone((GfxRect){r.x + r.w * .31f, r.y + r.h * .31f, r.w * .38f, r.h * .38f}, "aj_user",
            GFX_TOK_RGBA(NV_E21_BRANCO) * opacidade);
}

static void quadro(const E21Quadro *q) {
  fluxo00_shot_quadro(shot, q->agora);
  estreia21_ui_desenhar(q);
}

static unsigned assinatura(void) {
  unsigned h = 2166136261u;
  glBindFramebuffer(GL_FRAMEBUFFER, shot.fbo);
  glReadPixels(0, 0, SHOT_W, SHOT_H, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
  assert(glGetError() == GL_NO_ERROR);
  for (size_t i = 0; i < SHOT_W * SHOT_H * 4u; i += 17) h = (h ^ pixels[i]) * 16777619u;
  return h;
}

static void salvar(const char *nome) {
  char caminho[1200];
  snprintf(caminho, sizeof caminho, "%s/%s.png", saida, nome);
  fluxo00_shot_png(shot, caminho);
  printf("estreia21_ui %s\n", nome);
}

static void capturar(const char *nome, E21Quadro *q) {
  // Ícones entram por decode assíncrono. Esvaziar a fila antes da janela
  // determinística evita capturar a transição de carregamento como se fosse layout.
  int pendente = 0;
  for (int i = 0; i < 160; i++) {
    quadro(q);
    tex_estatisticas(NULL,&pendente,NULL,NULL,NULL);
    if (!pendente) break;
    SDL_Delay(20);
  }
  assert(!pendente);
  SDL_Delay(240);
  for (int i = 0; i < 80; i++) quadro(q);
  unsigned a = assinatura();
  quadro(q);
  unsigned b = assinatura();
  assert(a && a == b);
  salvar(nome);
}

static void preencherLinhas(E21Quadro *q) {
  static const char *rotulos[8] = {
    "Avatar", "Áudio", "Legendas", "Aparência", "Foco do controle", "Reduzir movimento",
    "Biblioteca e histórico", "Nuvio Companion"
  };
  static const char *valores[8] = {
    "Pronto", "Português", "Português", "Vidro", "Claro", "Automático", "Sincronizada", "Opcional"
  };
  static const char *icones[8] = {
    "aj_user", "aj_audio-lines", "aj_captions", "aj_layers", "aj_focus", "aj_activity",
    "aj_library", "aj_messages-square"
  };
  q->nLinhas = 8;
  for (int i = 0; i < 8; i++)
    q->linhas[i] = (E21Linha){rotulos[i], valores[i], icones[i], i < 5 ? E21_OK : E21_NORMAL};
}

static E21Quadro base(int tela) {
  E21Quadro q = {0};
  q.tela = tela;
  q.atualizacao = tela != E21_NOVA;
  q.foco = 0;
  q.focoAnterior = -1;
  q.reduzido = 1;
  q.manual = 1;
  q.progresso = .66f;
  q.etapa = 5;
  q.agora = 10000;
  q.tempoTela = 1200;
  q.tempoFoco = 1000;
  q.titulo = "A 2.1 chegou";
  q.apoio = "A revisão preserva o que já era seu antes de começar.";
  q.nota = "Nada é publicado antes da sua confirmação.";
  q.nome = "Henrique";
  q.selo = q.atualizacao ? "Atualização 2.1" : "Primeira instalação";
  q.exemploAudio = "Áudio: Português";
  q.exemploLegenda = "A jornada continua.";
  q.geracao = 7;
  q.imagem = imagemTeste;
  preencherLinhas(&q);
  q.botoes[0] = (E21Botao){"Manter o anterior", "aj_check", 304};
  q.botoes[1] = (E21Botao){"Usar novo avatar", "aj_sparkles", 288};
  q.nBotoes = 2;
  return q;
}

static void linhasResumo(E21Quadro *q) {
  q->linhas[0] = (E21Linha){"Perfis e avatares", "Henrique · Personalizar o novo avatar", "aj_smile", E21_OK};
  q->linhas[1] = (E21Linha){"Ajustes da TV", "Português · Português · Vidro", "aj_sliders-horizontal", E21_OK};
  q->linhas[2] = (E21Linha){"Biblioteca e histórico", "Sincronizada", "aj_library", E21_OK};
  q->linhas[3] = (E21Linha){"Nuvio Companion", "Parear depois", "aj_smartphone", E21_NEUTRO};
  q->nLinhas = 4;
}

static void alvos(void) {
  E21Quadro q = base(E21_AJUSTES);
  assert(estreia21_ui_alvo(&q, 120, 365) == 0);
  assert(estreia21_ui_alvo(&q, 120, 365 + NV_E21_PASSO_PAINEL) == 1);
  q.nLinhas = 5;
  assert(estreia21_ui_alvo(&q, 132, NV_E21_Y_ACOES + 8) == E21_BOTOES);
  assert(estreia21_ui_alvo(&q, 1800, 1040) == -1);
  assert(estreia21_ui_alvo(NULL, 120, 365) == -1);
}

int main(int argc, char **argv) {
  assert(argc == 2);
  saida = argv[1];
  shot = fluxo00_shot_iniciar("estreia21-ui");
  char arte[4096];
  assert(realpath("deploy/app/art", arte));
  gfx_icones_dir(arte);
  logoapp_iniciar(arte);
  pixels = malloc(SHOT_W * SHOT_H * 4u);
  assert(pixels);

  alvos();

  E21Quadro instalacao = base(E21_NOVA);
  instalacao.titulo = "Boas-vindas ao Nuvio";
  instalacao.apoio = "Entre pelo celular, por e-mail ou com o código da TV.";
  instalacao.nLinhas = 0;
  instalacao.foco = -1;
  instalacao.qr = 1;
  instalacao.nBotoes = 3;
  instalacao.botoes[0] = (E21Botao){"Usar o código QR", "aj_qr-code", 288};
  instalacao.botoes[1] = (E21Botao){"Usar e-mail", "aj_mail", 212};
  instalacao.botoes[2] = (E21Botao){"Usar código", "aj_hash", 216};
  instalacao.codigo = "123 456";
  instalacao.statusQR = "Válido por 4:56";
  capturar("01-instalacao", &instalacao);

  E21Quadro migrando = base(E21_MIGRANDO);
  migrando.nBotoes = 0;
  capturar("02-transformacao", &migrando);

  E21Quadro comparar = base(E21_COMPARAR);
  comparar.titulo = "Seu Nuvio foi atualizado.";
  comparar.apoio = "Henrique, escolha o avatar que quer usar neste perfil.";
  comparar.nota = "A escolha do avatar vale só para este perfil.";
  linhasResumo(&comparar);
  comparar.botoes[0] = (E21Botao){"Usar novo avatar", "aj_check", 276};
  comparar.botoes[1] = (E21Botao){"Manter o anterior", NULL, 242};
  comparar.botoes[2] = (E21Botao){"Novidades da 2.1", "aj_sparkles", 269};
  comparar.botoes[3] = (E21Botao){"Rever migração", "aj_rotate-ccw", 254};
  comparar.nBotoes = 4;
  comparar.foco = E21_BOTOES;
  comparar.focoAnterior = 0;
  capturar("03-comparacao", &comparar);

  E21Quadro ajustes = base(E21_AJUSTES);
  ajustes.titulo = "Seus ajustes";
  ajustes.apoio = "Use as setas para ajustar. Confirme em Salvar ajustes.";
  ajustes.nota = NULL;
  ajustes.nLinhas = 5;
  ajustes.linhas[0] = (E21Linha){"Áudio", "Português", "aj_audio-lines", E21_OK};
  ajustes.linhas[1] = (E21Linha){"Legendas", "Português", "aj_captions", E21_OK};
  ajustes.linhas[2] = (E21Linha){"Aparência", "Vidro", "aj_layers", E21_OK};
  ajustes.linhas[3] = (E21Linha){"Foco do controle", "Claro", "aj_focus", E21_OK};
  ajustes.linhas[4] = (E21Linha){"Reduzir movimento", "Automático", "aj_activity", E21_OK};
  ajustes.botoes[0] = (E21Botao){"Salvar ajustes", "aj_check", 248};
  ajustes.botoes[1] = (E21Botao){"Cancelar", NULL, 166};
  capturar("04-ajustes", &ajustes);

  E21Quadro biblioteca = base(E21_BIBLIOTECA);
  biblioteca.titulo = "Biblioteca e histórico";
  biblioteca.apoio = "Confira suas conexões. Suas listas continuam no perfil.";
  biblioteca.nota = NULL;
  biblioteca.nLinhas = 5;
  biblioteca.linhas[0] = (E21Linha){"Conta Nuvio", "Sincronizada", "aj_cloud", E21_OK};
  biblioteca.linhas[1] = (E21Linha){"Stremio", "Vinculado", "aj_blocks", E21_OK};
  biblioteca.linhas[2] = (E21Linha){"AIOManager", "Sem vínculo", "aj_settings", E21_NEUTRO};
  biblioteca.linhas[3] = (E21Linha){"Trakt", "Tentar novamente", "aj_refresh-cw", E21_ALERTA};
  biblioteca.linhas[4] = (E21Linha){"Simkl", "Vinculado", "aj_circle-check", E21_OK};
  biblioteca.botoes[0] = (E21Botao){"Concluir", "aj_check", 189};
  biblioteca.nBotoes = 1;
  capturar("05-biblioteca", &biblioteca);

  E21Quadro pendente = base(E21_PENDENTE);
  pendente.titulo = "Falta sincronizar.";
  pendente.apoio = "A sincronização está pendente. Tente de novo ou continue nesta TV.";
  pendente.nota = "Você poderá sincronizar mais tarde.";
  linhasResumo(&pendente);
  pendente.botoes[0] = (E21Botao){"Tentar de novo", "aj_refresh-cw", 258};
  pendente.botoes[1] = (E21Botao){"Usar a cópia local", NULL, 252};
  pendente.nBotoes = 2;
  pendente.erro = "A sincronização ainda está pendente; você pode continuar nesta TV.";
  pendente.semPrevia = 1;
  capturar("06-pendente", &pendente);

  free(pixels);
  fluxo00_shot_encerrar(shot);
  puts("estreia21_ui_shot: seis capturas, alvos e repintura determinística OK");
  return 0;
}
