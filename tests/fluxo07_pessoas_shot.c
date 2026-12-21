// S-06..12 e S-34. Cache social e contas inteiramente sintéticos. Nenhum
// pedido chega à rede. Os eventos, foco, tempos e desenhos são os do app.
#include "fluxo07_visual.h"
#include "ilha.h"
#include "../src/recomenda.c"
extern void nvbackend_shot_rec_ativo(int ativo);
extern void teclado_teste_sistema(const char *texto);

// O transporte assíncrono de Aceitar precisa de uma sessão autenticada.
// Este teste só enfileira o handle e reproduz no cache a resposta do fio.
static char p07AceitarPub[16];
static int p07Aceitar(const char *pub) {
  assert(pubValido(pub) && !p07AceitarPub[0] && !pedidoAcaoFio);
  snprintf(p07AceitarPub, sizeof p07AceitarPub, "%s", pub);
  socEstado = REC_SOC_INDO;
  return 1;
}
#define recomenda_aceitar p07Aceitar
#include "../src/pessoas.c"
#undef recomenda_aceitar

enum { P07_ANIM = 1250, P07_ANIM_DT = 25, P07_ANIM_N = P07_ANIM / P07_ANIM_DT };
static Uint32 p07Tempo;

static void p07Tecla(SDL_Keycode k) {
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = k;
  pessoas_evento(&e);
  e.type = SDL_KEYUP;
  pessoas_evento(&e);
}

static void p07Segurar(void) {
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = SDLK_RETURN;
  e.key.keysym.scancode = SDL_SCANCODE_RETURN;
  assert(!pessoas_gesto(&e));
  pessoas_evento(&e);
  for (int r = 0; r <= 1; ++r) {
    e.key.repeat = (Uint8)r;
    assert(pessoas_gesto(&e));
    pessoas_evento(&e); // também filtra a entrega direta das telas isoladas
  }
  e.type = SDL_KEYUP;
  e.key.keysym.scancode = SDL_SCANCODE_KP_ENTER;
  assert(!pessoas_gesto(&e) && okgesto_algum_preso(&peOk));
}

static void p07Soltar(void) {
  SDL_Event e = { .type = SDL_KEYUP };
  e.key.keysym.sym = SDLK_RETURN;
  e.key.keysym.scancode = SDL_SCANCODE_RETURN;
  assert(!pessoas_gesto(&e) && !okgesto_algum_preso(&peOk));
}

static void p07Perda(void) {
  SDL_Event e = { .type = SDL_APP_WILLENTERBACKGROUND };
  assert(!pessoas_gesto(&e) && !okgesto_algum_preso(&peOk) && confirmando < 0);
}

static RecPessoa p07Perfil(const char *id, const char *nome, const char *apelido, int comum) {
  RecPessoa p = {0};
  assert(pubValido(id));
  snprintf(p.pub, sizeof p.pub, "%s", id);
  snprintf(p.nome, sizeof p.nome, "%s", nome);
  snprintf(p.apelido, sizeof p.apelido, "%s", apelido);
  p.emComum = comum;
  return p;
}

static void p07Posteres(const RecPessoa *p, const char *a, const char *b, const char *c) {
  const char *titulos[] = {a, b, c};
  const char *arte = getenv("NV_F07_ARTE");
  assert(arte && *arte && nFeedN + 3 <= REC_FEED_MAX);
  for (int i = 0; i < 3; ++i) {
    RecEvento *ev = &feedN[nFeedN++];
    memset(ev, 0, sizeof *ev);
    snprintf(ev->pessoa, sizeof ev->pessoa, "pub:%s", p->pub);
    snprintf(ev->pessoaNome, sizeof ev->pessoaNome, "%s", p->nome);
    int n = snprintf(ev->poster, sizeof ev->poster, "%s/f01/%s-poster.jpg", arte, titulos[i]);
    assert(n > 0 && (size_t)n < sizeof ev->poster);
    FILE *arquivo = fopen(ev->poster, "rb");
    assert(arquivo);
    fclose(arquivo);
  }
}

static void p07Iniciar(void) {
  assert(perfis_item_ativo() && !strcmp(perfis_item_ativo()->nome, "Ana"));
  fioLigado = 1;
  // Social é V_LIGA. Zero habilita a identidade de teste neste processo.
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
  assert(dados_gravar("recomendacoes-eu.txt", "nuvio:ana\t742918\n"));
  assert(dados_gravar("recomendacoes-aparecer.txt", "2\n"));
  assert(dados_gravar("recomendacoes-alcance.txt", "2\n"));
  recomenda_iniciar();
  assert(!fio && recomenda_ativo() && mtx);
  assert(!strcmp(recomenda_meu_codigo(), "742918"));
  assert(recomenda_alcance() == REC_ALCANCE_AMIGOS2);
  perfil = (RecPerfil){.publicado = 1, .ativ = 2, .generos = (1u<<6) | (1u<<9)};
  snprintf(perfil.apelido, sizeof perfil.apelido, "ana");
  nPedidos = 2;
  pedidosRec[0] = p07Perfil("caio000004", "Caio", "caio", 11);
  pedidosRec[1] = p07Perfil("duda000005", "Duda", "duda", 0);
  for (int i = 0; i < nPedidos; ++i) snprintf(pedidosRec[i].relacao, sizeof pedidosRec[i].relacao, "recebido");
  nBloq = 1;
  snprintf(bloq[0].pub, sizeof bloq[0].pub, "x000000001");
  bloq[0].nome[0] = 0;
  struct tm dia = { .tm_year = 126, .tm_mon = 9, .tm_mday = 12, .tm_hour = 12 };
  bloq[0].criado = (long long)mktime(&dia);
  nAchados = nFeedN = achadosOrigem = socOp = socEstado = 0;
  p07Tempo = 1000;
  assert(pessoas_abrir());
  pessoas_atualizar(.025f, p07Tempo);
  assert(pagina == PG_MENU && abaAtiva == ABA_BUSCA && foco == 0 && !fio);
}

static void p07Resposta(int op) {
  assert(!fio && socOp == op && socEstado == REC_SOC_INDO);
  socOp = 0;
  socEstado = REC_SOC_OK;
  p07Tempo += P07_ANIM_DT;
  pessoas_atualizar(.025f, p07Tempo);
  assert(!opAtual && socEstado == REC_SOC_NADA && !avisoErro);
}

static void p07Aba(int aba) {
  for (int i = 0; i < PE_MAXL && !naBarraAbas; ++i) p07Tecla(SDLK_UP);
  assert(naBarraAbas && (abaAtiva + 1 == aba || abaAtiva - 1 == aba));
  p07Tecla(abaAtiva < aba ? SDLK_RIGHT : SDLK_LEFT);
  assert(abaAtiva == aba);
  p07Tecla(SDLK_DOWN);
  assert(naBarraAbas && peDescer && peAbas.ativo);
  for (int i = 0; i < 7; ++i) {
    p07Tempo += P07_ANIM_DT;
    pessoas_atualizar(.025f, p07Tempo);
    if (i < 6) assert(naBarraAbas && peDescer);
  }
  assert(!naBarraAbas && !peDescer);
}

// Os IDs públicos do serviço têm dez caracteres. O CAPTURE-MAP usa
// o apelido e a ação de cada alvo. Conferir ambos evita registrar a chave
// esperada se a navegação caiu em outro perfil ou em outra coluna.
static void p07Chave(char *dst, size_t tam) {
  if (abaAtiva == ABA_CODIGO) {
    assert(peEmCodigo() && peTecla >= 0 && peTecla < PE_TECLA_OK);
    snprintf(dst, tam, "pessoas:codigo:tecla-%d", peTecla + 1);
    return;
  }
  assert(foco >= 0 && foco < nL && focavel(foco));
  const Linha *l = &linhas[foco];
  if (abaAtiva == ABA_PERFIL) {
    assert(l->acao == A_P_PESQ && rasc.publicado && !strcmp(rasc.apelido, "ana"));
    snprintf(dst, tam, "pessoas:meu:pesquisavel");
  } else if (abaAtiva == ABA_BLOQ) {
    assert(l->acao == A_DESBLOQ && !strcmp(l->pub, "x000000001"));
    snprintf(dst, tam, "pessoas:bloqueada:%c", l->pub[0]);
  } else {
    assert(l->tipo == T_PESSOA && l->p.apelido[0]);
    const char *grupo = abaAtiva == ABA_BUSCA ? "resultado" :
                        abaAtiva == ABA_COMUNIDADE ? "comunidade" :
                        abaAtiva == ABA_GOSTO ? "gosto" : peFeito(&l->p) ? "amigo" : "pedido";
    assert(coluna == 0 || (coluna == 1 && acaoDaPessoa(&l->p) == A_ACEITAR));
    snprintf(dst, tam, "pessoas:%s:%s%s", grupo, l->p.apelido, coluna ? "/aceitar" : "");
  }
}

static void p07Capturar(Fluxo00Shot s, const char *out, int vidro, const char *file,
                        const char *id, const char *alvo, int aba, int linha, int col) {
  for (int i = 0; i < P07_ANIM_N; ++i) {
    p07Tempo += P07_ANIM_DT;
    pessoas_atualizar(.025f, p07Tempo);
  }
  int c = -1;
  assert(aberto && !naBarraAbas && !teclado_aberto() && !fio && !pedidoAcaoFio);
  assert(abaAtiva == aba && abaPos == (float)aba && anim > .999f && !peAbas.ativo);
  assert(ajustes_vidro() == vidro && pessoas_teste_foco(&c) == linha && c == col);
  if (aba == ABA_CODIGO) assert(peEmCodigo() && peTecla == 4 && !strcmp(peCodigo, "38"));
  else {
    assert(focavel(linha) && focoAnim[linha] > .999f);
    if (linhas[linha].tipo == T_PESSOA) assert(!strcmp(linhas[linha].p.pub, id));
    if (col) assert(colAnim[linha] > .999f && temColunaAcao(linha));
  }
  int completos = 0;
  for (int i = 0; i < 120 && completos < 2; ++i) {
    f07v_begin(s, p07Tempo);
    pessoas_desenhar(p07Tempo);
    ilha_relogio_visivel(1);
    ilha_posicionar(ILHA_POS_PERFIL);
    ilha_coberta(0);
    ilha_desenhar(p07Tempo);
    completos = f07v_ready(file) ? completos + 1 : 0;
  }
  assert(completos == 2);
  char chave[128];
  p07Chave(chave, sizeof chave);
  assert(!strcmp(chave, alvo));
  f07v_save(s, out, vidro, file, chave, p07Tempo);
}

static void p07TocarAcao(Fluxo00Shot s, int linha, int revelar) {
  f07v_begin(s, p07Tempo);
  pessoas_desenhar(p07Tempo);
  ponteiro_desenhar();
  const PonteiroAlvo *lista;
  int n = ponteiro_teste_lista(&lista), j = 0;
  while (j < n && !(lista[j].focar == ponteiroLinha && lista[j].a == linha && lista[j].b == 1)) ++j;
  assert(j < n && !!lista[j].ativar == revelar);
  float x = lista[j].x + lista[j].w * .5f, y = lista[j].y + lista[j].h * .5f;
  assert(ponteiro_teste_hit(x, y) == j);
  SDL_Event e = {.type = SDL_FINGERDOWN};
  e.tfinger.touchId = e.tfinger.fingerId = 1;
  e.tfinger.x = x / NV_TELA_W;
  e.tfinger.y = y / NV_TELA_H;
  assert(ponteiro_evento(&e, pessoas_evento));
  e.type = SDL_FINGERUP;
  assert(ponteiro_evento(&e, pessoas_evento));
  assert(foco == linha && coluna == 1 && !fio);
}

static void p07ToquePilha(Fluxo00Shot s) {
  ponteiro_teste_toque(1);
  for (int fase = 0; fase < 2; ++fase) {
    for (int i = 0; i < P07_ANIM_N; ++i)
      pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
    p07TocarAcao(s, 1, !fase);
    if (!fase) assert(!opAtual && !socOp);
    else {
      assert(opAtual == A_PEDIR && socOp == SOC_PEDIR && !strcmp(socArg, "tati000003"));
      p07Resposta(SOC_PEDIR);
    }
  }
  ponteiro_teste_toque(0);
  ponteiro_ocultar();
}

static void p07TestarCartao(Fluxo00Shot s) {
  char id[96];
  const char *caio = "nuvio:caio-contato-que-ultrapassa-quinze-bytes";
  nContatos = 1;
  memset(contatos, 0, sizeof contatos);
  snprintf(contatos[0].id, sizeof contatos[0].id, "%s", caio);
  snprintf(contatos[0].nome, sizeof contatos[0].nome, "Caio");
  const char *json[] = {
    "{\"pub\":\"caio000004\",\"apelido\":\"caio\",\"relacao\":\"amigo\",\"contatoId\":\"nuvio:caio-contato-que-ultrapassa-quinze-bytes\"}",
    "{\"pub\":\"caio000004\",\"apelido\":\"caio\",\"relacao\":\"amigo\"}",
    "{\"pub\":\"caio000004\",\"apelido\":\"caio\",\"relacao\":\"recebido\",\"contatoId\":\"nuvio:caio-contato-que-ultrapassa-quinze-bytes\"}",
    "{\"pub\":\"caio000004\",\"apelido\":\"caio\",\"relacao\":\"amigo\",\"contatoId\":\"nuvio:outra-conta\"}"
  };
  temCartao = 1;
  for (int i = 0; i < 4; ++i) {
    assert(lerCartaoPessoa(json[i], json[i] + strlen(json[i])));
    assert(recomenda_cartao_amigo("caio000004", id, sizeof id) == !i);
    assert(!recomenda_cartao_amigo("duda000005", id, sizeof id));
  }
  p07Tecla(SDLK_RETURN);
  assert(socOp == SOC_VER && !strcmp(socArg, "caio000004"));
  assert(lerCartaoPessoa(json[0], json[0] + strlen(json[0])));
  p07Resposta(SOC_VER);
  assert(!pessoas_pediu_amigo(id, 16));
  assert(pessoas_pediu_amigo(id, sizeof id) && !strcmp(id, caio));
  assert(!pessoas_aberto() && !pessoas_pediu_amigo(id, sizeof id));
  assert(pessoas_voltar_amigo() && !pessoas_voltar_amigo());
  assert(aberto && pagina == PG_PEDIDOS && foco == 0 && peFeito(&linhas[0].p));
  assert(!coluna && temColunaAcao(foco));
  ponteiro_teste_toque(1);
  p07TocarAcao(s, 0, 1); // o estado Amigos só revela o botão
  assert(confirmando < 0 && !opAtual && !socOp);
  p07Tempo = feitoAte + 1;
  pessoas_atualizar(.025f, p07Tempo);
  assert(peFeito(&linhas[0].p) && coluna == 1 && (Sint32)(feitoAte - p07Tempo) > 0);
  p07TocarAcao(s, 0, 0);
  assert(confirmando == 0 && !strcmp(peAlvoConfirmacao, "caio000004") && !socOp);
  ponteiro_teste_toque(0);
  ponteiro_ocultar();
  p07Tecla(SDLK_ESCAPE);
  assert(confirmando < 0 && coluna == 1 && !socOp);
  p07Tecla(SDLK_LEFT);
  assert(!coluna && peFeito(&linhas[foco].p));
}

static void p07Contatos(void) {
  char id[96];
  nPedidos = nSugestoes = nAchados = 0;
  nContatos = 2;
  const char *a = "nuvio:alias-com-prefixo-comum-1";
  const char *b = "nuvio:alias-com-prefixo-comum-2";
  for (int i = 0; i < 2; ++i) {
    contatos[i] = (RecContato){ .nome = "Homônimo" };
    snprintf(contatos[i].id, sizeof contatos[i].id, "%s", i ? b : a);
  }
  assert(pessoas_abrir());
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  p07Tecla(SDLK_DOWN);
  assert(linhas[foco].acao == A_CONTATO && !linhas[foco].p.pub[0]);
  p07Segurar();
  assert(pessoas_pediu_amigo(id, sizeof id) && !strcmp(id, a) && !socOp);
  p07Soltar();
  RecContato troca = contatos[0]; contatos[0] = contatos[1]; contatos[1] = troca;
  assert(pessoas_voltar_amigo() && foco == 2 && !strcmp(linhas[foco].id, a));
  assert(!coluna && temColunaAcao(foco));
  p07Tecla(SDLK_RIGHT);
  p07Segurar(); p07Soltar();
  assert(coluna == 1 && confirmando == foco && !strcmp(peAlvoConfirmacao, a) && !socOp);
  troca = contatos[0]; contatos[0] = contatos[1]; contatos[1] = troca;
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(foco == 1 && !strcmp(linhas[foco].id, a) && confirmando < 0 && !coluna && !socOp);
  troca = contatos[0]; contatos[0] = contatos[1]; contatos[1] = troca;
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  p07Tecla(SDLK_RIGHT); p07Tecla(SDLK_RETURN);
  assert(confirmando == foco && !strcmp(peAlvoConfirmacao, a));
  pessoas_atualizar(.025f, p07Tempo += PE_CONFIRMAR_MS);
  assert(confirmando < 0 && !socOp);
  p07Tecla(SDLK_RETURN);
  assert(confirmando == foco && !socOp);
  p07Tecla(SDLK_LEFT);
  assert(!coluna && confirmando < 0 && !socOp);
  snprintf(contatos[0].ids[0], sizeof contatos[0].ids[0], "trakt:alias-com-vinculo-verificado");
  contatos[0].nIds = 1;
  snprintf(contatos[1].id, sizeof contatos[1].id, "%s", contatos[0].ids[0]);
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  p07Tecla(SDLK_RETURN);
  assert(pessoas_pediu_amigo(id, sizeof id) && !strcmp(id, b));
  assert(nL == 2 && !strcmp(linhas[1].id, b));
  pessoas_fechar_imediato();
  assert(!pessoas_voltar_amigo() && !aberto && !rascVivo && !nL && !peAmigo.id[0]);
  // Sem vínculo explícito no cartão antigo, a primeira ação é segura.
  nPedidos = 1;
  pedidosRec[0] = p07Perfil("caio000004", "Caio", "caio", 0);
  snprintf(pedidosRec[0].relacao, sizeof pedidosRec[0].relacao, "amigo");
  assert(pessoas_abrir());
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  p07Tecla(SDLK_DOWN); p07Tecla(SDLK_RETURN);
  const char *legado = "{\"pub\":\"caio000004\",\"apelido\":\"caio\",\"relacao\":\"amigo\"}";
  assert(lerCartaoPessoa(legado, legado + strlen(legado)));
  p07Resposta(SOC_VER);
  assert(pagina == PG_CARTAO && linhas[foco].acao == A_VOLTAR && !pessoas_pediu_amigo(id, sizeof id));
  p07Tecla(SDLK_DOWN);
  assert(linhas[foco].acao == A_BLOQUEAR);
  p07Segurar(); p07Soltar();
  assert(confirmando == foco && !opAtual && !socOp);
  p07Tecla(SDLK_ESCAPE);
  assert(confirmando < 0 && pagina == PG_CARTAO);
  p07Tecla(SDLK_ESCAPE);
  assert(pagina == PG_MENU && foco == 1);
  nPedidos = 0;
  nSugestoes = 1;
  sugestoes[0] = (RecSugestao){ .id = "nuvio:sugestao-com-identificador-completo", .nome = "Bia" };
  assert(pessoas_abrir());
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  p07Tecla(SDLK_DOWN); p07Tecla(SDLK_RETURN);
  assert(coluna == 1 && !sugAdicionar[0] && !pessoas_pediu_amigo(id, sizeof id));
  p07Segurar(); p07Soltar();
  assert(!strcmp(sugAdicionar, "nuvio:sugestao-com-identificador-completo") && !socOp && !fio);
  sugAdicionar[0] = 0;
  p07Tecla(SDLK_UP);
  assert(linhas[foco].tipo == T_BUSCA);
  p07Segurar();
  assert(teclado_aberto() && tecladoPara == A_BUSCAR && !teclado_texto()[0]);
  pessoas_fechar_imediato();
  assert(!teclado_aberto() && !tecladoPara && !ultimaBusca[0] && !peCodigo[0] && !rasc.apelido[0]);
  nContatos = 0;
}

static void p07BloquearAmigo(Fluxo00Shot s) {
  nPedidos = 1;
  pedidosRec[0] = p07Perfil("duda000005", "Duda", "duda", 0);
  snprintf(pedidosRec[0].relacao, sizeof pedidosRec[0].relacao, "recebido");
  nSugestoes = 0;
  nContatos = REC_CONTATOS_MAX;
  for (int i = 0; i < nContatos; ++i) {
    contatos[i] = (RecContato){.nome = "Amigo"};
    snprintf(contatos[i].id, sizeof contatos[i].id, "nuvio:contato-com-id-completo-%d", i);
  }
  assert(pessoas_abrir());
  for (int i = 0; i < P07_ANIM_N; ++i)
    pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(nL == 2 + REC_CONTATOS_MAX && !strcmp(linhas[1].p.pub, "duda000005"));
  assert(linhas[2].acao == A_CONTATO && !linhas[2].p.pub[0]);
  for (int i = 1; i < nL; ++i) p07Tecla(SDLK_DOWN);
  for (int i = 0; i < P07_ANIM_N; ++i) pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(foco == nL - 1 && !strcmp(linhas[foco].id, contatos[REC_CONTATOS_MAX - 1].id));
  assert(rolagem > 0 && linhaY[foco] - rolagem >= 0 &&
         linhaY[foco] + alturaLinha(&linhas[foco]) - rolagem <= janelaFoco() + 1.f);
  nPedidos = 0;
  nSugestoes = 1;
  sugestoes[0] = (RecSugestao){.nome = "Amigo"};
  snprintf(sugestoes[0].id, sizeof sugestoes[0].id, "%s", contatos[0].id);
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(nL == 1 + REC_CONTATOS_MAX && foco == nL - 1 && !strcmp(linhas[foco].id, contatos[nContatos-1].id));
  nSugestoes = 0;
  nPedidos = 1;
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(foco == nL - 1);
  for (int i = 1; i < nL; ++i) p07Tecla(SDLK_UP);
  for (int i = 0; i < P07_ANIM_N; ++i) pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(foco == 0 && !naBarraAbas && rolagem < 1.f);
  ponteiro_teste_toque(1);
  p07TocarAcao(s, 2, 0);
  assert(confirmando == 2 && !socOp && !strcmp(peAlvoConfirmacao, contatos[0].id));
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  p07TocarAcao(s, 2, 0);
  assert(opAtual == A_BLOQUEAR && socOp == SOC_BLOQUEAR && !strcmp(socArg, "i:nuvio:contato-com-id-completo-0"));
  ponteiro_teste_toque(0);
  ponteiro_ocultar();
  // O transporte real mantém o bloqueio na fila. O teste só entrega o
  // sucesso sintético e a atualização de contatos, sem ligar o fio.
  --nContatos;
  memmove(contatos, contatos + 1, nContatos * sizeof contatos[0]);
  p07Resposta(SOC_BLOQUEAR);
  assert(pagina == PG_MENU && foco == 0 && confirmando < 0);
  for (int i = 1; i < nL; ++i) p07Tecla(SDLK_DOWN);
  assert(foco == nL - 1 && !coluna && !linhas[foco].p.pub[0]);
  assert(!strcmp(linhas[foco].id, contatos[nContatos - 1].id));
  p07Tecla(SDLK_RIGHT); p07Segurar(); p07Soltar();
  assert(confirmando == foco && !socOp);
  p07Tecla(SDLK_RETURN);
  assert(opAtual == A_BLOQUEAR && socOp == SOC_BLOQUEAR && !strncmp(socArg, "i:", 2));
  assert(!strcmp(socArg + 2, contatos[nContatos - 1].id) && !fio);
  nPedidos = nContatos = 0;
  p07Resposta(SOC_BLOQUEAR);
  pessoas_fechar_imediato();
}

static void p07Fluxo(Fluxo00Shot s, const char *out, int vidro) {
  p07Iniciar();
  snprintf(ultimaBusca, sizeof ultimaBusca, "mari");
  pedirLista(1, p07Tempo);
  assert(opAtual == A_BUSCAR && !strcmp(socArg, "mari"));
  achadosOrigem = 1;
  nAchados = 3;
  achados[0] = p07Perfil("marina0001", "Marina", "marina", 12);
  achados[0].motivoGeneros = 1u << 9;
  achados[1] = p07Perfil("marilopes0", "Mariana Lopes", "marilopes", 0);
  snprintf(achados[1].bio, sizeof achados[1].bio, "Also likes Dune");
  achados[2] = p07Perfil("mario00000", "Mário", "mario.tv", 0);
  snprintf(achados[2].vendo, sizeof achados[2].vendo, "Andor");
  p07Posteres(&achados[0], "arrival", "dune-part-two", "interstellar");
  p07Resposta(SOC_BUSCAR);
  // Nem homônimos, nem prefixos, nem o próximo título de outra pessoa.
  char urls[3][NV_ARTE_URL_MAX];
  RecPessoa outro = p07Perfil("marina0002", "Marina", "marina", 0);
  assert(!coletarPosteresPrevia(&outro, urls, 3) && !peMesmoPerfil("pub:marina00010", achados[0].pub));
  assert(coletarPosteresPrevia(&achados[0], urls, 3) == 3);
  p07Capturar(s, out, vidro, "after-s-06-gQn4N.png", "marina0001", "pessoas:resultado:marina", ABA_BUSCA, 1, 0);

  // Trocar de aba antes de terminar o pedido do cartão não pode
  // substituir o teclado por uma resposta da página que ficou para trás.
  p07Tecla(SDLK_RETURN);
  assert(opAtual == A_PESSOA && socOp == SOC_VER && !fio);
  p07Aba(ABA_CODIGO);
  p07Resposta(SOC_VER);
  assert(peEmCodigo() && !naBarraAbas);
  p07Tecla(SDLK_UP); p07Tecla(SDLK_RIGHT); p07Segurar(); p07Soltar();
  assert(!strcmp(peCodigo, "3"));
  p07Tecla(SDLK_LEFT); p07Tecla(SDLK_DOWN); p07Tecla(SDLK_DOWN);
  p07Tecla(SDLK_RETURN); p07Tecla(SDLK_UP);
  assert(!peVinculando);
  p07Capturar(s, out, vidro, "after-s-07-RXgLE.png", "tecla:5", "pessoas:codigo:tecla-5", ABA_CODIGO, 0, 0);
  p07Tecla(SDLK_9); p07Tecla(SDLK_8); p07Tecla(SDLK_7); p07Tecla(SDLK_6);
  assert(peTecla == PE_TECLA_OK && !peVinculando && !strcmp(peCodigo, "389876"));
  p07Tecla(SDLK_RIGHT); p07Tecla(SDLK_RIGHT); p07Tecla(SDLK_RETURN);
  assert(!strcmp(peCodigo, "38987") && !peVinculando);

  p07Tecla(SDLK_6); p07Segurar();
  assert(peVinculando && vincEstado == REC_VINC_INDO && !strcmp(vincCodigo, "389876") && !fio);
  vincCodigo[0] = 0;
  vincEstado = REC_VINC_NAO_ACHOU;
  p07Tempo += P07_ANIM_DT;
  pessoas_atualizar(.025f, p07Tempo);
  assert(!peVinculando && vincEstado == REC_VINC_NADA && avisoErro && aviso[0] && !fio);
  SDL_Event preso = {.type = SDL_KEYDOWN};
  preso.key.keysym.sym = SDLK_RETURN;
  preso.key.keysym.scancode = SDL_SCANCODE_RETURN;
  pessoas_evento(&preso);
  assert(!peVinculando && !vincCodigo[0]);
  p07Soltar();
  p07Tecla(SDLK_UP); p07Tecla(SDLK_UP); p07Tecla(SDLK_UP); p07Tecla(SDLK_UP);
  assert(peTecla == PE_TECLA_CAMPO);
  p07Segurar();
  assert(teclado_aberto() && tecladoPara == A_CODIGO && !strcmp(teclado_texto(), "389876"));
  p07Soltar();
  p07Tecla(SDLK_ESCAPE);
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(!teclado_aberto() && !peVinculando);

  p07Aba(ABA_COMUNIDADE);
  achadosOrigem = 3;
  nAchados = 4;
  achados[0] = p07Perfil("joao000000", "João", "joao", 3);
  achados[0].motivo = REC_MOTIVO_ATIVOS;
  achados[1] = p07Perfil("lia0000000", "Lia", "lia", 0);
  snprintf(achados[1].vendo, sizeof achados[1].vendo, "Past Lives");
  achados[2] = p07Perfil("rafa000007", "Rafa", "rafa", 0);
  achados[2].motivo = REC_MOTIVO_GENEROS;
  achados[2].motivoGeneros = 1u << 9;
  achados[3] = p07Perfil("tati000003", "Tati", "tati", 8);
  p07Posteres(&achados[0], "oppenheimer", "past-lives", "the-batman");
  p07Resposta(SOC_COMUNIDADE);
  p07Capturar(s, out, vidro, "after-s-08-q7uuPC.png", "joao000000", "pessoas:comunidade:joao", ABA_COMUNIDADE, 0, 0);

  p07Aba(ABA_GOSTO);
  achadosOrigem = 2;
  nAchados = 3;
  achados[0] = p07Perfil("lia0000000", "Lia", "lia", 21);
  achados[0].motivoGeneros = (1u << 6) | (1u << 9);
  achados[1] = p07Perfil("tati000003", "Tati", "tati", 14);
  achados[1].motivoGeneros = 1u << 13;
  achados[2] = p07Perfil("caio000004", "Caio", "caio", 11);
  achados[2].motivoGeneros = 1u << 2;
  for (int i = 0; i < nAchados; ++i)
    p07Posteres(&achados[i], "arrival", "past-lives", "dune-part-two");
  p07Resposta(SOC_GOSTO);
  p07Capturar(s, out, vidro, "after-s-09-yf6FW.png", "lia0000000", "pessoas:gosto:lia", ABA_GOSTO, 0, 0);

  p07ToquePilha(s);

  // A lista antiga está no cache. A perda de visibilidade deve escondê-la
  // sem precisar que uma nova resposta de rede limpe o cache primeiro.
  perfil.publicado = 0;
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(recomenda_n_achados() == 3 && nL == 2 && linhas[0].tipo == T_VAZIO &&
         linhas[1].acao == A_PERFIL);
  perfil.publicado = 1;
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(nL == 3 && linhas[0].tipo == T_PESSOA);

  p07Aba(ABA_PERFIL);
  assert(rasc.publicado && !strcmp(rasc.apelido, "ana") && linhas[foco].acao == A_P_PESQ);
  p07Tecla(SDLK_DOWN); p07Tecla(SDLK_DOWN); p07Tecla(SDLK_RETURN);
  assert(pagina == PG_GEN);
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  p07Tecla(SDLK_DOWN); p07Tecla(SDLK_DOWN);
  assert(linhas[foco].acao == A_GEN && linhas[foco].n == 2 && !linhas[foco].sw);
  p07Tecla(SDLK_RETURN);
  assert(!fio && rasc.generos == ((1u << 6) | (1u << 9) | (1u << 2)));
  assert(perfil.generos == rasc.generos && perfil.ativ == 2);
  p07Tecla(SDLK_ESCAPE); assert(linhas[foco].acao == A_P_GEN);
  assert(linhas[foco].n == 3 && strstr(linhas[foco].sub, "Drama, Science Fiction, Animation"));
  p07Tecla(SDLK_UP); p07Tecla(SDLK_UP);
  p07Capturar(s, out, vidro, "after-s-10-BwlRi.png", "perfil:ana/busca", "pessoas:meu:pesquisavel", ABA_PERFIL, 0, 0);
  p07Tecla(SDLK_DOWN); p07Tecla(SDLK_DOWN); assert(linhas[foco].acao == A_P_GEN);
  p07Tecla(SDLK_DOWN); p07Tecla(SDLK_RETURN);
  assert(pagina == PG_PRIVACIDADE);
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(linhas[foco].acao == A_P_ALCANCE);
  p07Segurar(); p07Soltar();
  assert(pagina == PG_ALCANCE && foco == REC_ALCANCE_AMIGOS2);
  p07Tecla(SDLK_UP); p07Tecla(SDLK_RETURN);
  assert(pagina == PG_PRIVACIDADE && recomenda_alcance() == REC_ALCANCE_AMIGOS && perfil.ativ == 2);
  assert(!strcmp(linhas[foco].sub, i18n("Amigos")));
  // Restringir o feed não altera os dois consentimentos anteriores.
  assert(!strcmp(linhas[foco].rot, "Quem vê sua atividade no feed?"));
  p07Tecla(SDLK_DOWN); p07Tecla(SDLK_DOWN); p07Tecla(SDLK_DOWN);
  assert(linhas[foco].acao == A_P_REC && !perfil.recentes);
  p07Tecla(SDLK_RETURN);
  assert(perfil.recentes && perfil.ativ == 2);
  p07Tecla(SDLK_UP); p07Tecla(SDLK_UP); p07Tecla(SDLK_UP);
  p07Tecla(SDLK_RETURN);
  assert(pagina == PG_ALCANCE && foco == REC_ALCANCE_AMIGOS);
  p07Tecla(SDLK_UP); p07Tecla(SDLK_RETURN);
  assert(pagina == PG_PRIVACIDADE && recomenda_alcance() == REC_ALCANCE_NINGUEM);
  assert(!strcmp(linhas[foco].sub, i18n("Ninguém")) && perfil.recentes && perfil.ativ == 2);
  for (int i = 0; i < nL; ++i) p07Tecla(SDLK_DOWN);
  assert(linhas[foco].acao == A_P_APAGAR);
  p07Segurar();
  assert(confirmando == foco && !apagarPendente && perfil.publicado);
  p07Perda();
  p07Segurar(); p07Soltar();
  assert(confirmando == foco && !apagarPendente && perfil.publicado);
  p07Tecla(SDLK_ESCAPE);
  assert(confirmando < 0 && pagina == PG_PRIVACIDADE);
  p07Tecla(SDLK_ESCAPE); assert(linhas[foco].acao == A_P_PRIVACIDADE);

  p07Aba(ABA_PEDIDOS);
  nFeedN = 0;
  p07Posteres(&pedidosRec[0], "knives-out", "nope", "arrival");
  p07Resposta(SOC_PEDIDOS);
  assert(recomenda_n_pedidos() == 2);
  p07Capturar(s, out, vidro, "after-s-11-gdixe.png", "caio000004", "pessoas:pedido:caio/aceitar", ABA_PEDIDOS, 0, 1);

  p07Aba(ABA_BLOQ);
  p07Resposta(SOC_BLOQUEADOS);
  assert(recomenda_n_pedidos() == 2);
  assert(linhas[foco].acao == A_DESBLOQ && recomenda_n_bloqueados() == 1);
  p07Capturar(s, out, vidro, "after-s-12-O3mQk.png", "bloqueio:1/desbloquear", "pessoas:bloqueada:x", ABA_BLOQ, 0, 0);
  assert(!strcmp(linhas[foco].sub, "Blocked on Oct 12 · can't see or find you"));
  long long criado = bloq[0].criado;
  bloq[0].criado = 0;
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(!strcmp(linhas[foco].sub, i18n("Não pode te ver nem te encontrar na busca")));
  bloq[0].criado = criado;
  p07Segurar(); p07Soltar();
  assert(confirmando == 0 && !opAtual && !socOp);
  snprintf(bloq[0].pub, sizeof bloq[0].pub, "y000000002");
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(confirmando < 0 && !opAtual);
  p07Tecla(SDLK_RETURN);
  assert(confirmando == 0 && !opAtual && !socOp && !strcmp(peAlvoConfirmacao, "y000000002"));
  p07Tecla(SDLK_ESCAPE); assert(confirmando == -1 && aberto);

  p07Aba(ABA_PEDIDOS);
  p07Resposta(SOC_PEDIDOS);
  assert(recomenda_n_pedidos() == 2 && coluna == 1 && !strcmp(linhas[foco].p.pub, "caio000004"));
  p07Tecla(SDLK_RIGHT); assert(coluna == 2);
  p07Tecla(SDLK_LEFT); p07Tecla(SDLK_RETURN);
  assert(opAtual == A_ACEITAR && !strcmp(p07AceitarPub, pedidosRec[0].pub));
  pedidosRec[0] = pedidosRec[1];
  nPedidos = 1;
  p07AceitarPub[0] = 0;
  p07Resposta(0);
  assert(nL == 2 && peIndiceAceito == 0 && peFeito(&linhas[0].p) && !aviso[0]);
  assert(recomenda_n_pedidos() == 1 && !strcmp(linhas[1].p.pub, "duda000005"));
  p07Capturar(s, out, vidro, "after-s-34-qgMgN.png", "caio000004", "pessoas:amigo:caio", ABA_PEDIDOS, 0, 0);
  p07TestarCartao(s);
  pessoas_atualizar(.025f, feitoAte - 1);
  assert(nL == 2 && peFeito(&linhas[0].p));
  p07Tempo = feitoAte;
  pessoas_atualizar(.001f, p07Tempo);
  assert(nL == 1 && peIndiceAceito < 0 && !strcmp(linhas[0].p.pub, "duda000005"));

  // A resposta da busca chega em outra aba. Ao voltar, ela já terminou
  // e o campo de pesquisa continua navegável, sem nova consulta.
  ponteiroAbaAtivar(ABA_BUSCA, 0);
  assert(opAtual == A_BUSCAR && listaCarregando && !fio);
  ponteiroAbaAtivar(ABA_CODIGO, 0);
  achadosOrigem = 1;
  nAchados = 0;
  p07Resposta(SOC_BUSCAR);
  assert(peEmCodigo() && !listaCarregando);
  ponteiroAbaAtivar(ABA_BUSCA, 0);
  assert(!opAtual && !listaCarregando && foco == 0 && nL == 2 && linhas[0].tipo == T_BUSCA);
  p07Tecla(SDLK_ESCAPE); assert(!aberto && !fio && !pedidoAcaoFio);
  p07Contatos();
  p07BloquearAmigo(s);
}

// Entrega o texto pelo mesmo filtro do sistema e confirma em Pronto.
static void p07DigitarApelido(const char *apelido) {
  assert(teclado_aberto());
  teclado_teste_sistema(apelido);
  for (int i = 0; i < 12 && teclado_foco_tipo() != TECLADO_FOCO_ACOES; ++i) p07Tecla(SDLK_DOWN);
  assert(teclado_foco_tipo() == TECLADO_FOCO_ACOES);
  p07Tecla(SDLK_RIGHT); p07Tecla(SDLK_RIGHT); p07Tecla(SDLK_RETURN);
  assert(!teclado_aberto() && !strcmp(teclado_texto(), apelido));
}

static void p07Privado(unsigned versao) {
  RecPerfil real;
  assert(recomenda_perfil(&real) && !real.publicado && !recomenda_pesquisavel());
  assert(!real.apelido[0] && !real.bio[0] && !real.generos && !real.foto && !real.recentes);
  assert(real.ativ == 2 && recomenda_aparecer() == REC_APARECER_NAO);
  assert(perfilVersao == versao && perfilPendente == 2 && !fio);
}

static void p07PrivacidadeApelido(void) {
  teclado_teste_modos(0, 0, 0);
  assert(!aberto && perfil.publicado && perfil.generos && perfil.recentes);
  perfil.foto = 1;
  snprintf(perfil.bio, sizeof perfil.bio, "bio privada");
  assert(pessoas_abrir_perfil());
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(linhas[foco].acao == A_P_PESQ && rasc.publicado);
  p07Segurar(); p07Soltar();
  unsigned versao = perfilVersao;
  p07Privado(versao);
  p07Tecla(SDLK_DOWN);
  assert(linhas[foco].acao == A_P_APELIDO);
  p07Tecla(SDLK_RETURN);
  assert(tecladoPara == A_P_APELIDO);
  p07DigitarApelido("ana-nova");
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(!tecladoPara && !rasc.publicado && !strcmp(rasc.apelido, "ana nova"));
  assert(rasc.foto && rasc.recentes && rasc.generos && !strcmp(rasc.bio, "bio privada"));
  p07Privado(versao);
  p07Tecla(SDLK_RETURN); teclado_teste_sistema("descartar"); p07Tecla(SDLK_ESCAPE);
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(!tecladoPara && !strcmp(rasc.apelido, "ana nova"));
  p07Privado(versao);

  // Com apelido, só o interruptor publica o rascunho completo.
  p07Tecla(SDLK_UP); p07Segurar(); p07Soltar();
  assert(perfilVersao == versao + 1 && perfilPendente == 1 && recomenda_pesquisavel());
  assert(!strcmp(perfil.apelido, "ana nova") && !strcmp(perfil.bio, "bio privada"));
  assert(perfil.foto && perfil.recentes && perfil.generos == rasc.generos && perfil.ativ == 2);
  p07Tecla(SDLK_DOWN); p07Tecla(SDLK_RETURN);
  p07DigitarApelido("publico");
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(perfilVersao == versao + 2 && !strcmp(perfil.apelido, "publico"));

  // A revogação durante a edição vence a cópia em memória.
  p07Tecla(SDLK_RETURN);
  recomenda_perfil_despublicar();
  versao = perfilVersao;
  p07DigitarApelido("reservado");
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(!rasc.publicado && !strcmp(rasc.apelido, "reservado"));
  p07Privado(versao);
  pessoas_fechar_imediato();

  // Sem apelido, cancelar o teclado cancela também o pedido de ativação.
  assert(pessoas_abrir_perfil());
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(!rasc.apelido[0] && linhas[foco].acao == A_P_PESQ);
  p07Segurar(); p07Soltar();
  assert(tecladoPara == A_P_PESQ && teclado_aberto());
  teclado_teste_sistema("descartar"); p07Tecla(SDLK_ESCAPE);
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(!tecladoPara && !rasc.apelido[0]);
  p07Privado(versao);
  p07Tecla(SDLK_RETURN);
  p07DigitarApelido("ativado");
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(perfilVersao == versao + 1 && perfilPendente == 1 && recomenda_pesquisavel());
  assert(!strcmp(perfil.apelido, "ativado") && recomenda_aparecer() == REC_APARECER_SIM);
  p07Tecla(SDLK_RETURN);
  versao = perfilVersao;
  p07Privado(versao);
  pessoas_fechar_imediato();

  // Uma confirmação pendente da sessão anterior não pode chegar à próxima.
  assert(!pessoas_definir_pesquisavel(1) && tecladoPara == A_P_PESQ);
  p07DigitarApelido("anterior");
  perfis_invalidar_sessao();
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(!aberto && !tecladoPara && !rascVivo && !rasc.apelido[0]);
  assert(!teclado_texto()[0] && teclado_resultado() == TECLADO_NADA);
  p07Privado(versao);
  assert(pessoas_abrir_perfil());
  pessoas_atualizar(.025f, p07Tempo += P07_ANIM_DT);
  assert(!rasc.apelido[0] && !rasc.publicado && !teclado_aberto());
  p07Privado(versao);
  pessoas_fechar_imediato();
  teclado_teste_modos(-1, -1, -1);
}

int main(int argc, char **argv) {
  assert(argc == 2 && argv[1][0] == '/');
  Fluxo00Shot s = f07v_start("Fluxo 07 - Pessoas");
  for (int vidro = 1; vidro >= 0; --vidro) {
    f07v_mode(vidro, "en", 0);
    p07Fluxo(s, argv[1], vidro);
  }
  p07PrivacidadeApelido();
  f07v_end(s);
  return 0;
}
