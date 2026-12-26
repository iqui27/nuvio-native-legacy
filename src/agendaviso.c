#include "agendaviso.h"
#include "agenda.h"
#include "agendaui.h"
#include "gfx.h"
#include "botoes.h"
#include "text.h"
#include "tex_cache.h"
#include "anim.h"
#include "layout.h"
#include "ajustes.h"
#include "idioma.h"
#define NV_ESCALA_TELA_ATIVA   // mede pela tela do fator ativo (escala.h)
#include "escala.h"
#include <stdio.h>
#include <string.h>

// Medidas do cartao de atualizacao, que e o irmao deste: mesma largura, mesma
// entrada, mesmo rodape. Dois cartoes com geometria diferente na mesma home
// leem como dois apps.
#define AV_MAX      4
#define AV_W      820.0f
#define AV_PAD     48.0f
#define AV_LINHA  118.0f
// A SINOPSE DO EPISODIO, quando o cache tem. Entrou com a linha do tempo da
// Agenda, pelo mesmo argumento: ela ja estava dentro do /tv/<id> que agenda.c
// baixa e era descartada. Aqui vale mais que la — este cartao aparece uma unica
// vez por episodio e a pergunta que ele deixava sem resposta era "estreou o
// que, sobre o que". Duas linhas: a terceira e texto que ninguem le num cartao
// que se fecha com um OK.
#define AV_SIN_LD   30.0f
#define AV_SIN_H   (AV_SIN_LD * 2.0f + 6.0f)
#define AV_CARTAZ  72.0f
// ALTURA DO CABECALHO, e ela e UMA constante usada nos dois lugares — a
// altura do cartao e o topo da primeira linha. Estavam separadas (208 no
// desenho, 208 na conta) e o despertador, ao empurrar o titulo para baixo,
// fez a frase de apoio cair em cima do primeiro cartaz. Uma constante so.
#define AV_CAB    292.0f
#define AV_ABRIR_MS  230.0f
#define AV_FECHAR_MS 150.0f

static int   aberto;
static float entrada;
static AgItem itens[AV_MAX];
static int    n;
static Uint32 ultimaMontagem;
static int filme, abrirFilme;

int agendaviso_tomar_filme(AgItem *saida) {
  if (!abrirFilme) return 0;
  *saida = itens[0]; abrirFilme = 0; return 1;
}

void agendaviso_abrir_sessao(void) {
  /* Abrir outro perfil nao confirma os lembretes copiados do anterior. */
  aberto = 0;
  filme = abrirFilme = 0;
  entrada = 0.0f;
  n = 0;
  ultimaMontagem = 0;
  memset(itens, 0, sizeof itens);
}

static float alturaItem(int i) {
  return AV_LINHA + (itens[i].sinopse[0] ? AV_SIN_H : 0.0f);
}

static float alturaCartao(void) {
  float h = AV_CAB + 108.0f;
  int i;
  for (i = 0; i < n; i++) h += alturaItem(i);
  return h;
}

void agendaviso_mostrar_se_houver(void) {
  const AgItem *devidos[AV_MAX];
  int q, i;
  Uint32 agora;
  if (aberto) return;
  agenda_iniciar();
  if (agenda_filme_devido(&itens[0])) {
    filme = 1; n = 1; aberto = 1;
    return;
  }
  filme = 0;
  // CHAMADA A CADA QUADRO DA HOME (app.c). agenda_montar percorre o catalogo
  // inteiro, o progresso e os lembretes, com busca linear por imdb e dezenas
  // de snprintf por serie: MEDIDO no Mac (06/10/2026), 94% do `upd` da home.
  // So pode haver aviso com lembrete ainda nao avisado, e a data so vira de
  // dia em dia: sem lembrete pendente nao monta nada, e com ele monta no
  // maximo a cada 5 s.
  if (agenda_lembretes_pendentes() <= 0) return;
  agora = SDL_GetTicks();
  if (ultimaMontagem && agora - ultimaMontagem < 5000u) return;
  ultimaMontagem = agora;
  agenda_montar();
  q = agenda_devidos(devidos, AV_MAX);
  if (q <= 0) return;
  for (i = 0; i < q; i++) itens[i] = *devidos[i];
  n = q;
  aberto = 1;
}

int agendaviso_aberto(void) { return aberto; }

// Fechar MARCA, e por isso fechar e a unica saida. A marca e por episodio: se
// o TMDB anunciar outra data para a mesma serie, agenda_registrar zera o
// avisado e o cartao volta — uma vez, para o episodio novo.
static void fechar(void) {
  int i;
  for (i = 0; i < n; i++) {
    if (filme) agenda_filme_aberto(itens[i].imdb);
    else agenda_marcar_avisado(itens[i].imdb);
  }
  aberto = 0;
}

void agendaviso_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!aberto || e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    if (filme) abrirFilme = 1;
    fechar();
  } else if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE) fechar();
}

void agendaviso_atualizar(float dt, Uint32 agora) {
  (void)agora;
  if (!aberto && entrada < 0.002f) { entrada = 0.0f; return; }
  entrada = anim_rampa(entrada, aberto ? 1.0f : 0.0f, dt,
                       aberto ? AV_ABRIR_MS : AV_FECHAR_MS);
}

static void agendaviso_desenharCorpo_(Uint32 agora);
// Cartao de tela quase cheia: ampliado so se ainda couber (escala.h).
void agendaviso_desenhar(Uint32 agora) {
  ESCALA_SE_COUBER_INI(AV_W, 860.0f);
  agendaviso_desenharCorpo_(agora);
  ESCALA_SE_COUBER_FIM();
}
static void agendaviso_desenharCorpo_(Uint32 agora) {
  float a = anim_suave(entrada), dy, x, y, h;
  int i;
  if (entrada < 0.002f) return;

  h = alturaCartao();
  dy = (1.0f - a) * 36.0f;
  x = (NV_TELA_W - AV_W) * 0.5f;
  y = (NV_TELA_H - h) * 0.5f + dy;

  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0, 0, 0, 0.72f * entrada);
  { GfxRect c = { x, y, AV_W, h };
    // CARTAO FLUTUANTE na "cara nova" (menu.c, 21/09/2026): o raio do gfx_cor
    // e FRACAO DO MENOR LADO — 28 px sobre ele —, fundo translucido e UMA luz
    // difusa na cor de realce entrando pelo canto superior esquerdo, presa
    // aos cantos do cartao (GFX_LUZ; com a tesoura o canto saia quadrado).
    float ar, ag, ab, menor = h < AV_W ? h : AV_W;
    ajustes_acento(&ar, &ag, &ab);
    gfx_vidro_ou_solido(c, 28.0f / menor, GFX_VIDRO_DENS_MODAL, a, 0.055f, 0.058f, 0.068f, 0.94f);
    if (!ajustes_vidro()) gfx_luz_canto(c, 28.0f / menor, AV_W * 0.05f, -AV_W * 0.15f, AV_W * 0.5f, ar, ag, ab, 0.22f * a);
    gfx_recorte(x, y, AV_W, h); }

  { float tx = x + AV_PAD, ty = y + 44.0f;
    // O DESPERTADOR abre o cartao, com o mesmo desenho e a mesma animacao da
    // tela Agenda e do botao do hero: e por ele que o dono reconhece de que
    // cartao se trata antes de ler uma palavra.
    // VERDE, como em toda parte onde este app fala de lembrete LIGADO — e este
    // cartao so existe porque um lembrete estava ligado. Sobre a superficie
    // escura do cartao entra o esmeralda cheio; ver agendaui_cor_lembrete.
    { GfxRect ic = { tx, ty, 56.0f, 56.0f };
      float cr, cg, cb;
      agendaui_cor_lembrete(1, 0, &cr, &cg, &cb);
      agendaui_despertador(ic, 1, cr, cg, cb, a, agora, 0); }
    { TxtLinha t = txt_linha(TXT_CAPTION2, i18n("LEMBRETE"), 150, 154, 165, 255);
      txt_desenhar_alpha(t, tx + 74.0f, ty + 12.0f, a * 0.92f); }
    ty += 74.0f;
    { const char *tit = filme ? i18n("Já disponível") : n == 1 ? i18n("Estreou hoje") : i18n("Estrearam hoje");
      TxtLinha t = txt_linha(TXT_TITULO1, tit, 246, 247, 252, 255);
      txt_desenhar_alpha(t, tx, ty, a); ty += (float)t.h + 8.0f; }
    // A FRASE QUE DIZ A VERDADE SOBRE O MECANISMO. Sem ela o cartao poderia ser
    // lido como "a TV me avisou", e a TV nao avisou nada: ele apareceu porque o
    // app foi aberto. Dizer isso uma vez, no lugar onde a duvida nasce.
    { TxtLinha t = txt_linha(TXT_CAPTION,
        i18n(filme ? "Você pediu um aviso quando houvesse uma fonte." : "Você pediu para ser lembrado destes episódios."),
        176, 180, 190, 255);
      txt_desenhar_alpha(t, tx, ty, a * 0.9f); }

    ty = y + AV_CAB;
    for (i = 0; i < n; i++) {
      const AgItem *it = &itens[i];
      GfxRect cz = { tx, ty + (AV_LINHA - AV_CARTAZ * 1.5f) * 0.5f,
                     AV_CARTAZ, AV_CARTAZ * 1.5f };
      GLuint tex = it->poster[0] ? tex_obter_larg(it->poster, AV_CARTAZ) : 0;
      float px = tx + AV_CARTAZ + 24.0f;
      char linha[220];
      if (tex) {
        gfx_tex_aspect_atual = 1.0f / 1.5f;
        gfx_rect(cz, tex, GFX_CARD, 0, 0, 0, 0.14f, 0, 0, 0, a);
      } else gfx_cor(cz, 0.14f, 0.18f, 0.19f, 0.21f, a);
      char titulo[220];
      if (filme) snprintf(titulo, sizeof titulo, i18n("Já disponível: %s"), it->titulo);
      else snprintf(titulo, sizeof titulo, "%s", it->titulo[0] ? it->titulo : i18n("Série"));
      { TxtLinha t = txt_linha_corta(TXT_HEADLINE,
          titulo, 246, 247, 252, 255,
          AV_W - (px - x) - AV_PAD);
        txt_desenhar_alpha(t, px, ty + 26.0f, a); }
      linha[0] = 0;
      if (it->temporada > 0 && it->episodio > 0) {
        if (it->nomeEp[0])
          snprintf(linha, sizeof linha, i18n("T%dE%d · %s"),
                   it->temporada, it->episodio, it->nomeEp);
        else
          snprintf(linha, sizeof linha, i18n("T%dE%d"), it->temporada, it->episodio);
      }
      if (linha[0]) {
        float ar, ag, ab;
        ajustes_acento(&ar, &ag, &ab);
        TxtLinha t = txt_linha_corta(TXT_CAPTION, linha,
                                     (int)(ar * 255.0f + 0.5f),
                                     (int)(ag * 255.0f + 0.5f),
                                     (int)(ab * 255.0f + 0.5f), 255,
                                     AV_W - (px - x) - AV_PAD);
        txt_desenhar_alpha(t, px, ty + 68.0f, a);
      }
      // A sinopse comeca ALINHADA COM O TITULO, e nao sob o cartaz: o cartaz e
      // uma coluna propria, e texto correndo por baixo dele desfaz a unica
      // estrutura que este cartao tem.
      if (it->sinopse[0])
        agendaui_sinopse(TXT_CAPTION, it->sinopse, px, ty + AV_LINHA - 8.0f,
                         AV_W - (px - x) - AV_PAD, AV_SIN_LD, 2,
                         168, 172, 182, a * 0.92f);
      ty += alturaItem(i);
    }

    // Um botao so, sempre em foco: nao ha escolha a fazer aqui. Pilula clara
    // com texto escuro, o vocabulario de modal deste app.
    // A PILULA DA TABELA (botoes.h), primaria e em foco: 72 px, realce,
    // tinta da regra e brilho difuso.
    { const char *rot = i18n(filme ? "Abrir" : "Entendi");
      GfxRect b = { tx, y + h - 32.0f - BOTAO_H_PRIMARIO, botao_largura(rot, NULL, 1), BOTAO_H_PRIMARIO };
      botao_pilula(b, rot, NULL, 1.0f, 1, 0, a); }
    { TxtLinha t = txt_linha(TXT_CAPTION2, i18n(filme ? "Voltar para dispensar" : "Ver tudo em Agenda"),
                             150, 154, 165, 255);
      txt_desenhar_alpha(t, x + AV_W - AV_PAD - (float)t.w, y + h - 72.0f,
                         a * 0.85f); } }
  gfx_sem_recorte();
}
