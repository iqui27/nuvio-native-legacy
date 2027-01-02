// Fluxo 07 · S-30/31/37. A identidade e a lista de contatos só existem neste
// processo. O painel e a entrada por código recebem eventos SDL de produção.
#include "fluxo07_visual.h"
#include "salvospainel.h"
#include "juntosui.h"
#include "juntosui_priv.h"
#include "juntos.h"
#include "grupoui.h"
#include "nvbackend.h"
#include "ilha.h"
#include "socialvis.h"
#include "../src/recomenda.c"

extern void nvbackend_shot_rec_ativo(int ativo);

static Uint32 instante = 1000;
static char arte[1024];

static void preparar_amigos(void) {
  static const char *const nomes[] = { "Ana", "Bruno", "Clara", "Duda", "Caio" };
  static const int dias[] = { 0, 2, 7, 12 };
  static SvEvento eventos[4];
  assert(perfis_item_ativo() && !strcmp(perfis_item_ativo()->nome, nomes[0]));
  // V_LIGA usa zero para ligado. Só esta suíte habilita a conta sintética.
  char *config = dados_ler("ajustes.txt");
  assert(config);
  char *social = strstr(config, "socialLocal 1\n");
  assert(social);
  social[strlen("socialLocal ")] = '0';
  assert(dados_gravar("ajustes.txt", config));
  free(config);
  ajustes_dir(dados_dir());
  ajustes_acento_entrada(1);
  nvbackend_shot_rec_ativo(1);
  assert(recomenda_ativo());
  // O fio não nasce no teste. Os pedidos ficam no cache do perfil sintético.
  fioLigado = 1;
  assert(dados_gravar("recomendacoes-eu.txt", "nuvio:ana\t123456\n"));
  assert(dados_gravar("recomendacoes-aparecer.txt", "2\n"));
  assert(dados_gravar("recomendacoes-alcance.txt", "-1\n"));
  recomenda_iniciar();
  assert(recomenda_ativo() && juntos_disponivel() && !juntos_ativo());
  assert(recomenda_aparecer() == REC_APARECER_SIM);
  assert(recomenda_alcance() == REC_ALCANCE_NAO_PERGUNTADO);
  nContatos = 4;
  for (int i = 0; i < nContatos; i++) {
    RecContato *c = &contatos[i];
    SvEvento *ev = &eventos[i];
    snprintf(c->id, sizeof c->id, "nuvio:%s", nomes[i+1]);
    snprintf(c->nome, sizeof c->nome, "%s", nomes[i+1]);
    snprintf(ev->pessoaId, sizeof ev->pessoaId, "%s", c->id);
    snprintf(ev->pessoaNome, sizeof ev->pessoaNome, "%s", c->nome);
    snprintf(ev->imdb, sizeof ev->imdb, "tt%07d", i+1);
    snprintf(ev->titulo, sizeof ev->titulo, "%s", "The Bear");
    snprintf(ev->tipo, sizeof ev->tipo, "%s", "series");
    ev->acao = i ? SV_FIM : SV_AGORA;
    ev->quando = (long long)time(NULL) - dias[i] * 86400LL;
  }
  socialvis_definir_feed(eventos, nContatos);
  assert(socialvis_n_amigos() == nContatos && socialvis_n_ao_vivo() == 1);
}

static void avancar_amigos(void) {
  for (int i = 0; i < 36; i++) {
    instante += 20;
    spainel_atualizar(0.02f, instante);
    juntosui_atualizar(instante);
  }
}

static void tecla_amigos(SDL_Keycode tecla) {
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = tecla;
  if (juntosui_aberta()) {
    assert(juntosui_evento_sdl(&e));
    e.type = SDL_KEYUP;
    juntosui_evento_sdl(&e);
  } else {
    assert(spainel_aberto());
    spainel_evento(&e);
    e.type = SDL_KEYUP;
    spainel_evento(&e);
  }
}

static void foco_amigos(const char *esperado) {
  assert(spainel_aberto() && spainel_aba_atual() == 2 && spainel_foco_indice() >= 0);
  assert(!strcmp(spainel_foco_social(), esperado));
}

static void testar_volta_contato(void) {
  // O quarto contato exige rolagem. Depois da volta, uma mudança na ordem
  // e uma remoção exercitam, respectivamente, o id estável e o fallback.
  char id[96];
  for (int i = 0; i < 7; ++i) tecla_amigos(SDLK_DOWN);
  avancar_amigos();
  foco_amigos("amigo");
  assert(spainel_foco_indice() == 7);
  for (int passo = 0; passo < 3; ++passo) {
    tecla_amigos(SDLK_RETURN);
    assert(!spainel_aberto() && spainel_pediu_perfil(id, sizeof id));
    assert(!strcmp(id, "nuvio:Caio") && !spainel_pediu_perfil(id, sizeof id));
    if (passo == 1) {
      RecContato t = contatos[3];
      contatos[3] = contatos[2];
      contatos[2] = t;
    } else if (passo == 2) {
      contatos[2] = contatos[3];
      --nContatos;
    }
    spainel_voltar_amigo(id);
    avancar_amigos();
    foco_amigos("amigo");
    assert(spainel_foco_indice() == (passo == 0 ? 7 : passo == 1 ? 6 : 4));
  }
  for (int i = 0; i < 4; ++i) tecla_amigos(SDLK_UP);
  avancar_amigos();
  foco_amigos("grupo_escolher");
}

static void foco_codigo(int pos) {
  assert(juntosui_aberta() && juntosui_codigo_tela());
  assert(juntosui_shot_camada_atual() == F10_CAM_CODIGO);
  assert(juntosui_shot_foco_atual() == pos);
}

static void evento_grupo(const SDL_Event *evento) {
  if (spainel_gesto(evento)) return;
  if (grupoui_aberta()) grupoui_evento_sdl(evento);
  else if (juntosui_aberta()) juntosui_evento_sdl(evento);
  else if (spainel_aberto()) spainel_evento(evento);
}

// O clique usa os retângulos que a tela registrou no quadro. O teste não
// injeta foco nem chama a função de ativação no lugar do ponteiro.
static Uint32 relogio_grupo(void) { return instante; }

static void clicar_grupo(Fluxo00Shot s, int alvo) {
  const PonteiroAlvo *lista;
  SDL_Event mover = { .type = SDL_MOUSEMOTION };
  SDL_Event botao = { .type = SDL_MOUSEBUTTONDOWN };
  avancar_amigos();
  mover.motion.x = mover.motion.y = 4;
  ponteiro_evento(&mover, evento_grupo);
  f07v_begin(s, instante);
  if (juntosui_aberta()) juntosui_desenhar(instante);
  else spainel_desenhar(instante);
  ponteiro_desenhar();
  int n = ponteiro_teste_lista(&lista), i = 0;
  while (i < n && (!lista[i].focar || lista[i].a != alvo)) ++i;
  assert(i < n);
  botao.button.button = SDL_BUTTON_LEFT;
  botao.button.x = mover.motion.x = (int)(lista[i].x + lista[i].w * .5f);
  botao.button.y = mover.motion.y = (int)(lista[i].y + lista[i].h * .5f);
  assert(ponteiro_teste_hit(mover.motion.x, mover.motion.y) == i);
  ponteiro_evento(&mover, evento_grupo);
  ponteiro_evento(&botao, evento_grupo);
  botao.type = SDL_MOUSEBUTTONUP;
  ponteiro_evento(&botao, evento_grupo);
}

static SDL_Event ok_fisico(void) {
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = SDLK_RETURN;
  e.key.keysym.scancode = SDL_SCANCODE_RETURN;
  return e;
}

static void soltar_ok_grupo(int perdeuFoco) {
  SDL_Event ok = ok_fisico(), soltar = ok;
  assert(spainel_gesto(&ok));  // A TV pode repetir com repeat=0.
  ok.key.repeat = 1;
  assert(spainel_gesto(&ok));
  soltar.type = SDL_KEYUP;
  soltar.key.keysym.scancode = SDL_SCANCODE_KP_ENTER;
  assert(!spainel_gesto(&soltar)); // Mesmo sym, outra tecla física.
  ok.key.repeat = 0;
  assert(spainel_gesto(&ok));
  if (perdeuFoco) soltar.type = SDL_APP_WILLENTERBACKGROUND;
  else soltar.key.keysym.scancode = SDL_SCANCODE_RETURN;
  assert(!spainel_gesto(&soltar));
  if (grupoui_aberta()) grupoui_evento_sdl(&soltar);
  else if (spainel_aberto()) spainel_evento(&soltar);
}

// Com a pilha local, Grupo começa em Iniciar. O mesmo KEYDOWN que abriu
// a página não pode iniciar a votação, mesmo depois de assentada a tela.
static void testar_inicio_votacao(int retido, int perdeuFoco) {
  char url[2];
  assert(!nv_rec_url_copiar(url, sizeof url));  // Sem POST de criação.
  assert(!grupoui_aberta() && !juntosui_aberta() && !spainel_aberto());
  grupoui_abrir();
  instante += (Uint32)GRUPOUI_ABRIR_MS;
  grupoui_atualizar(GRUPOUI_ABRIR_MS / 1000.f, instante);
  assert(grupoui_aberta() && grupo_motor()->nPilha > 0);
  assert(grupoui_fase_atual() == GR_MONTANDO);
  SDL_Event ok = ok_fisico();
  if (retido) {
    evento_grupo(&ok);
    assert(grupoui_fase_atual() == GR_MONTANDO);
    soltar_ok_grupo(perdeuFoco);
  }
  evento_grupo(&ok);
  assert(grupoui_fase_atual() == GR_VOTANDO);
  ok.type = SDL_KEYUP;
  evento_grupo(&ok);
  grupoui_teste_esquecer();
}

static void escolher_grupo(Fluxo00Shot s, int mouse, int alvo) {
  if (mouse) { clicar_grupo(s, alvo); return; }
  SDL_Event ok = ok_fisico();
  assert(!spainel_gesto(&ok));
  if (alvo == 7) {
    assert(juntosui_evento_sdl(&ok));
    // Fora da pergunta, o roteador preserva os holds das outras telas.
    assert(!spainel_gesto(&ok));
    return;  // A tecla de Juntos continua presa até a primeira pergunta.
  }
  spainel_evento(&ok);
  if (alvo != 3) soltar_ok_grupo(0);  // Concluir continua retido em Grupo.
}

static void testar_consentimento_grupo(Fluxo00Shot s, int mouse) {
  assert(!strcmp(recomenda_meu_id(), "nuvio:ana"));
  assert(spainel_consentir_grupo() == 1 && !spainel_aberto());
  meuId[0] = 0;
  assert(spainel_consentir_grupo() == -1 && !spainel_aberto());
  meuId[0] = 'n';
  nvbackend_shot_rec_ativo(0);
  assert(spainel_consentir_grupo() == -1 && !spainel_aberto());
  nvbackend_shot_rec_ativo(1);
  // Um perfil novo ainda não respondeu a nenhuma pergunta.
  aparecer = REC_APARECER_NAO_PERGUNTADO;
  alcance = REC_ALCANCE_NAO_PERGUNTADO;
  aparecerPendente = -1;
  alcancePendente = -2;
  if (mouse) ponteiro_teste_relogio(relogio_grupo);
  for (int cancelar = 1; cancelar >= 0; --cancelar) {
    foco_codigo(7);
    escolher_grupo(s, mouse, 7);
    assert(!juntosui_aberta() && juntosui_pediu_escolher_grupo() && !juntosui_pediu_escolher_grupo());
    assert(spainel_consentir_grupo() == 0 && !spainel_resposta_grupo());
    avancar_amigos();
    if (!mouse) soltar_ok_grupo(cancelar);
    foco_amigos("consent_aparecer_nao");
    tecla_amigos(SDLK_UP);
    tecla_amigos(SDLK_RIGHT);
    foco_amigos("consent_aparecer_nao");
    if (cancelar && !mouse) tecla_amigos(SDLK_DOWN);
    escolher_grupo(s, mouse, cancelar);
    foco_amigos("consent_ninguem");
    if (cancelar && !mouse) tecla_amigos(SDLK_DOWN);
    escolher_grupo(s, mouse, cancelar);
    foco_amigos("consent_concluir");
    assert(!spainel_resposta_grupo() && !spainel_pediu_grupo());
    assert(recomenda_aparecer() == REC_APARECER_NAO_PERGUNTADO);
    assert(recomenda_alcance() == REC_ALCANCE_NAO_PERGUNTADO);
    assert(aparecerPendente == -1 && alcancePendente == -2);
    if (cancelar) tecla_amigos(SDLK_ESCAPE);
    else escolher_grupo(s, mouse, 3);
    assert(!spainel_aberto() && spainel_resposta_grupo() == (cancelar ? -1 : 1));
    assert(!spainel_resposta_grupo());
    if (cancelar) {
      assert(aparecerPendente == -1 && alcancePendente == -2);
      assert(recomenda_aparecer() == REC_APARECER_NAO_PERGUNTADO);
      assert(recomenda_alcance() == REC_ALCANCE_NAO_PERGUNTADO);
    } else {
      assert(recomenda_aparecer() == REC_APARECER_NAO);
      assert(recomenda_alcance() == REC_ALCANCE_NINGUEM);
      testar_inicio_votacao(!mouse, 0);
    }
    avancar_amigos();
    juntosui_voltar_grupo();
    foco_codigo(7);
  }
  if (mouse) { ponteiro_teste_relogio(NULL); ponteiro_ocultar(); }
  tecla_amigos(SDLK_ESCAPE);
  alcance = REC_ALCANCE_NAO_PERGUNTADO;
  assert(spainel_consentir_grupo() == 0);
  foco_amigos("consent_ninguem");
  spainel_cancelar_consentimento_grupo();
  assert(!spainel_visivel() && !spainel_resposta_grupo());
  assert(recomenda_alcance() == REC_ALCANCE_NAO_PERGUNTADO);
}

static void fundo_amigos(void *pronto) {
  GLuint imagem = tex_obter_hero(arte);
  *(int *)pronto = imagem != 0;
  if (imagem)
    gfx_rect((GfxRect){0, 0, SHOT_W, SHOT_H}, imagem, GFX_ARTE, 0, 0, 0, 0, 1, 1, 1, 1);
}

static void capturar_amigos(Fluxo00Shot s, const char *dir, int vidro, int codigo) {
  const char *arquivo = codigo == 30 ? "after-s-30-Vay9V.png" :
                        codigo == 31 ? "after-s-31-yNwyP.png" : "after-s-37-CkF9e.png";
  const char *chave = codigo == 30 ? "salvos:amigos:escolher-grupo" :
                      codigo == 31 ? "salvos:consent:amigos" : "juntos:escolher-grupo";
  int completos = 0;
  avancar_amigos();
  for (int i = 0; i < 120 && completos < 2; i++) {
    int pronto = 1;
    f07v_begin(s, instante);
    if (codigo == 37) {
      assert(!spainel_visivel());
      foco_codigo(7);
      juntosui_desenhar(instante);
    } else {
      assert(spainel_mostra_relogio() && !juntosui_aberta());
      foco_amigos(codigo == 30 ? "grupo_escolher" : "consent_amigos");
      spainel_fundo(0, 0, fundo_amigos, &pronto);
      spainel_desenhar(instante);
    }
    ilha_relogio_visivel(ajustes_relogio_ligado());
    ilha_posicionar(ILHA_POS_PERFIL);
    ilha_coberta(juntosui_cobre_ilha() || (spainel_visivel() && !spainel_mostra_relogio()));
    ilha_desenhar(instante);
    completos = f07v_ready(arquivo) && pronto ? completos + 1 : 0;
  }
  assert(completos == 2 && ajustes_vidro() == vidro);
  f07v_save(s, dir, vidro, arquivo, chave, 0);
}

// A busca resolve o ID inteiro. A capacidade da fileira não limita o cartão.
static void testar_contatos_fora_da_fileira(void) {
  static SvPerfil p;
  assert(REC_CONTATOS_MAX > SV_AMIGOS_MAX);
  for (int i = 0; i < REC_CONTATOS_MAX; ++i) {
    RecContato *c = &contatos[i];
    memset(c, 0, sizeof *c);
    snprintf(c->id, sizeof c->id, "nuvio:contato-%02d", i + 1);
    snprintf(c->nome, sizeof c->nome, "Contato %d", i + 1);
    snprintf(c->apelido, sizeof c->apelido, "amigo%d", i + 1);
  }
  nContatos = REC_CONTATOS_MAX - 1;
  socialvis_definir_feed(NULL, 0);
  assert(socialvis_n_amigos() == SV_AMIGOS_MAX);
  const RecContato *fora = &contatos[SV_AMIGOS_MAX];
  assert(socialvis_amigo_indice(fora->id) < 0);
  assert(socialvis_perfil(fora->id, &p));
  assert(!strcmp(p.a.id, fora->id) && !strcmp(p.a.apelido, fora->apelido));
  assert(!socialvis_perfil("nuvio:contato-1", &p));
  const RecContato *novo = &contatos[nContatos];
  assert(!socialvis_perfil(novo->id, &p));
  ++nContatos; // aceite após o último refresh do feed
  assert(socialvis_perfil(novo->id, &p) && !strcmp(p.a.nome, novo->nome));
  assert(!p.a.nTit && !p.a.agora && !p.nResenhas);
  assert(socialvis_n_amigos() == SV_AMIGOS_MAX && socialvis_amigo_indice(novo->id) < 0);
  assert(!strcmp(socialvis_amigo(0)->id, contatos[0].id));
  --nContatos;
  assert(!socialvis_perfil(novo->id, &p));
}

int main(int argc, char **argv) {
  const char *base = getenv("NV_F07_ARTE");
  assert(argc == 2 && argv[1][0] == '/' && base && *base);
  assert(snprintf(arte, sizeof arte, "%s/f01/severance-hero.jpg", base) < (int)sizeof arte);
  Fluxo00Shot s = f07v_start("Fluxo 07 · Amigos");
  for (int vidro = 1; vidro >= 0; vidro--) {
    f07v_mode(vidro, "en", 0);
    preparar_amigos();
    spainel_ir_aba(2);
    avancar_amigos();
    foco_amigos("consent_ninguem");
    tecla_amigos(SDLK_DOWN);
    capturar_amigos(s, argv[1], vidro, 31);
    assert(recomenda_alcance() == REC_ALCANCE_NAO_PERGUNTADO && !spainel_pediu_grupo());
    // Salvos recebe o gesto diretamente. A tecla retida não confirma a
    // escolha que acabou de levar o foco a Concluir.
    SDL_Event repetir = ok_fisico(), soltar = repetir;
    spainel_evento(&repetir);
    foco_amigos("consent_concluir");
    spainel_evento(&repetir);
    repetir.key.repeat = 1;
    spainel_evento(&repetir);
    soltar.type = SDL_KEYUP;
    soltar.key.keysym.scancode = SDL_SCANCODE_KP_ENTER;
    spainel_evento(&soltar);
    repetir.key.repeat = 0;
    spainel_evento(&repetir);
    foco_amigos("consent_concluir");
    assert(recomenda_alcance() == REC_ALCANCE_NAO_PERGUNTADO);
    soltar.key.keysym.scancode = SDL_SCANCODE_RETURN;
    spainel_evento(&soltar);
    tecla_amigos(SDLK_ESCAPE);
    foco_amigos("consent_amigos");
    tecla_amigos(SDLK_DOWN);
    tecla_amigos(SDLK_DOWN);
    foco_amigos("consent_concluir");
    tecla_amigos(SDLK_RETURN);
    foco_amigos("consent_ninguem");
    assert(recomenda_alcance() == REC_ALCANCE_NAO_PERGUNTADO);
    tecla_amigos(SDLK_DOWN);
    spainel_evento(&repetir);
    foco_amigos("consent_concluir");
    SDL_Event perda = { .type = SDL_WINDOWEVENT };
    perda.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
    spainel_evento(&perda);
    spainel_evento(&repetir);
    assert(recomenda_alcance() == REC_ALCANCE_AMIGOS);
    spainel_evento(&repetir);
    assert(!spainel_pediu_grupo());
    foco_amigos("grupo_escolher");
    spainel_evento(&soltar);
    // S-30 é outro estado de conta: já compartilha com amigos de amigos.
    recomenda_responder_alcance(REC_ALCANCE_AMIGOS2);
    capturar_amigos(s, argv[1], vidro, 30);
    tecla_amigos(SDLK_DOWN);
    foco_amigos("encontrar");
    tecla_amigos(SDLK_UP);
    foco_amigos("grupo_escolher");
    SDL_Event abrir = ok_fisico();
    evento_grupo(&abrir);
    assert(!spainel_aberto() && spainel_pediu_grupo() && !spainel_pediu_grupo());
    assert(spainel_consentir_grupo() == 1);
    testar_inicio_votacao(1, 0);
    spainel_voltar_grupo();
    avancar_amigos();
    foco_amigos("grupo_escolher");
    testar_volta_contato();
    tecla_amigos(SDLK_ESCAPE);
    avancar_amigos();
    assert(!spainel_visivel());
    juntosui_abrir_codigo();
    foco_codigo(0);
    for (const char *p = "k7q2m9"; *p; p++) tecla_amigos(*p);
    foco_codigo(5);
    tecla_amigos(SDLK_RIGHT);
    foco_codigo(6);
    tecla_amigos(SDLK_DOWN);
    capturar_amigos(s, argv[1], vidro, 37);
    if (!vidro) ponteiro_teste_relogio(relogio_grupo);
    escolher_grupo(s, !vidro, 7);
    assert(!juntosui_aberta() && juntosui_pediu_escolher_grupo() && !juntosui_pediu_escolher_grupo());
    assert(spainel_consentir_grupo() == 1);
    testar_inicio_votacao(vidro, 1);
    juntosui_voltar_grupo();
    foco_codigo(7);
    testar_consentimento_grupo(s, !vidro);
    assert(!juntosui_aberta());
  }
  testar_contatos_fora_da_fileira();
  f07v_end(s);
  return 0;
}
