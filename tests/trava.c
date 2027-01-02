// Trava de serie: a regra do limite, o gate de spoiler, as frases, o arquivo e
// a fusao com o servidor. Sem SDL e sem rede (trava.c + dados.c + js.c).
#include "trava.h"
#include "dados.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

// i18n identidade: as frases saem na chave em portugues.
const char *i18n(const char *s) { return s; }

static long long fixo = 1700000000;
static long long relogioFixo(void) { return fixo; }

static int eps10(void *ctx, int t) { (void)ctx; return t == 1 ? 10 : t == 2 ? 8 : 0; }
static const char *nomes[] = { "Henrique", "Jerry", "Sandra", "Ana" };
static const char *nomeDe(void *ctx, int i) { (void)ctx; return i >= 0 && i < 4 ? nomes[i] : "?"; }

static Trava base(int modo) {
  Trava t;
  int i;
  memset(&t, 0, sizeof t);
  snprintf(t.id, sizeof t.id, "x1");
  snprintf(t.serie, sizeof t.serie, "tt0001");
  t.modo = modo;
  t.n = 3;
  for (i = 0; i < 3; i++) { t.m[i].perfil = i + 1; t.m[i].estado = TRAVA_DENTRO; }
  return t;
}
static void pos(Trava *t, int i, int te, int e) { t->m[i].t = te; t->m[i].e = e; }

static void regra(void) {
  Trava t = base(TRAVA_SEPARADOS);
  int quem[8], n, lt, le;

  // Ninguem comecou: so o T1E1 esta liberado; o T1E2 espera os dois.
  assert(trava_liberado(&t, 0, 1, 1, 0, eps10, NULL, quem, &n) && n == 0);
  assert(!trava_liberado(&t, 0, 1, 2, 0, eps10, NULL, quem, &n) && n == 2);
  assert(trava_limite(&t, 0, eps10, NULL, &lt, &le) && lt == 1 && le == 1);

  // Jerry no E3, Sandra no E1: eu posso ate o E2 (o proximo depois de Sandra).
  pos(&t, 1, 1, 3); pos(&t, 2, 1, 1); pos(&t, 0, 1, 2);
  assert(trava_limite(&t, 0, eps10, NULL, &lt, &le) && lt == 1 && le == 2);
  assert(trava_liberado(&t, 0, 1, 2, 0, eps10, NULL, NULL, NULL));
  assert(!trava_liberado(&t, 0, 1, 3, 0, eps10, NULL, quem, &n));
  assert(n == 1 && quem[0] == 2);                       // so Sandra segura
  // Mais a frente, os dois seguram.
  assert(!trava_liberado(&t, 0, 1, 5, 0, eps10, NULL, quem, &n) && n == 2);

  // Rever: o que EU ja vi nunca e bloqueado.
  assert(trava_liberado(&t, 0, 1, 5, 1, eps10, NULL, NULL, NULL));
  // Especial (temporada 0) fica fora da regra.
  assert(trava_liberado(&t, 0, 0, 7, 0, eps10, NULL, NULL, NULL));

  // Passar a frente nao muda o limite dos outros: o meu ponto no E9 so
  // libera para eles ate o E10.
  pos(&t, 0, 1, 9);
  assert(trava_limite(&t, 2, eps10, NULL, &lt, &le) && lt == 1 && le == 4);   // de Jerry (E3) -> E4

  // Virada de temporada: com 10 episodios na T1, o proximo depois do E10 e o
  // T2E1. Sem a contagem (NULL), espera no T1E11 — o erro seguro.
  pos(&t, 1, 1, 10); pos(&t, 2, 1, 10);
  assert(trava_liberado(&t, 0, 2, 1, 0, eps10, NULL, NULL, NULL));
  assert(!trava_liberado(&t, 0, 2, 2, 0, eps10, NULL, NULL, NULL));
  assert(!trava_liberado(&t, 0, 2, 1, 0, NULL, NULL, NULL, NULL));

  // Juntos e pausada: ninguem espera.
  t.modo = TRAVA_JUNTOS;
  pos(&t, 1, 0, 0);
  assert(trava_liberado(&t, 0, 3, 3, 0, eps10, NULL, NULL, NULL));
  assert(!trava_limite(&t, 0, eps10, NULL, &lt, &le));
  t.modo = TRAVA_SEPARADOS; t.pausada = 1;
  assert(trava_liberado(&t, 0, 3, 3, 0, eps10, NULL, NULL, NULL));
  t.pausada = 0;

  // Quem saiu (ou ainda e convidado, a onda dos amigos) nao segura ninguem.
  t.m[1].estado = TRAVA_SAIU;
  assert(trava_liberado(&t, 0, 2, 1, 0, eps10, NULL, quem, &n) && n == 0);
  assert(!trava_liberado(&t, 0, 2, 2, 0, eps10, NULL, quem, &n) && n == 1 && quem[0] == 2);
  printf("regra do limite: ok\n");
}

static void frases(void) {
  Trava t = base(TRAVA_SEPARADOS);
  char s[256];
  int q[2] = { 1, 2 }, q3[3] = { 1, 2, 3 };
  assert(trava_frase(&t, 0, nomeDe, NULL, s, sizeof s) == TRAVA_FRASE_NAO_COMECARAM);
  pos(&t, 0, 1, 1); pos(&t, 1, 1, 1); pos(&t, 2, 1, 1);
  assert(trava_frase(&t, 0, nomeDe, NULL, s, sizeof s) == TRAVA_FRASE_MESMO);
  assert(!strcmp(s, "Vocês estão no mesmo episódio, T1E1."));
  pos(&t, 0, 1, 4); pos(&t, 1, 1, 4); pos(&t, 2, 1, 2);
  assert(trava_frase(&t, 0, nomeDe, NULL, s, sizeof s) == TRAVA_FRASE_ESPERA_UM);
  assert(!strcmp(s, "Sandra está 2 episódios atrás: você espera no T1E5."));
  pos(&t, 2, 1, 3);
  trava_frase(&t, 0, nomeDe, NULL, s, sizeof s);
  assert(!strcmp(s, "Sandra está 1 episódio atrás: você espera no T1E5."));
  pos(&t, 1, 1, 2);
  assert(trava_frase(&t, 0, nomeDe, NULL, s, sizeof s) == TRAVA_FRASE_ESPERA_VARIOS);
  assert(!strcmp(s, "Você espera por Jerry e Sandra no T1E5."));
  assert(trava_frase(&t, 1, nomeDe, NULL, s, sizeof s) == TRAVA_FRASE_ATRAS);
  assert(!strcmp(s, "Você está atrás: Henrique está no T1E4."));
  pos(&t, 2, 0, 0);
  pos(&t, 1, 1, 4);
  trava_frase(&t, 0, nomeDe, NULL, s, sizeof s);
  assert(!strcmp(s, "Sandra ainda não começou: você espera no T1E5."));
  t.modo = TRAVA_JUNTOS;
  assert(trava_frase(&t, 0, nomeDe, NULL, s, sizeof s) == TRAVA_FRASE_JUNTOS);
  assert(!strcmp(s, "Assistir Juntos: vocês estão no T1E4."));
  t.pausada = 1;
  assert(trava_frase(&t, 0, nomeDe, NULL, s, sizeof s) == TRAVA_FRASE_PAUSADA);
  // Amigo convidado que ainda nao aceitou em Separados: usa "Sem passar na frente".
  { Trava c = base(TRAVA_SEPARADOS);
    c.n = 2; c.m[1].perfil = 0; c.m[1].estado = TRAVA_CONVIDADO;
    pos(&c, 0, 1, 2);
    assert(trava_frase(&c, 0, nomeDe, NULL, s, sizeof s) == TRAVA_FRASE_NAO_COMECARAM);
    assert(strstr(s, "Sem passar na frente") != NULL); }
  trava_esperando_texto(q, 1, nomeDe, NULL, s, sizeof s); assert(!strcmp(s, "Esperando Jerry"));
  trava_esperando_texto(q, 2, nomeDe, NULL, s, sizeof s); assert(!strcmp(s, "Esperando Jerry e Sandra"));
  trava_esperando_texto(q3, 3, nomeDe, NULL, s, sizeof s); assert(!strcmp(s, "Esperando Jerry e mais 2"));
  printf("frases: ok\n");
}

static void perfisCasa(int ativo) {
  TravaPerfil p[3];
  memset(p, 0, sizeof p);
  p[0].indice = 1; p[0].primario = 1; snprintf(p[0].nome, sizeof p[0].nome, "Henrique");
  p[1].indice = 2; p[1].temPin = 1;  snprintf(p[1].nome, sizeof p[1].nome, "Jerry");
  p[2].indice = 3;                   snprintf(p[2].nome, sizeof p[2].nome, "Sandra");
  trava_definir_perfis(p, 3, ativo);
}

static void estado(void) {
  int pf[2] = { 2, 3 }, i, idx[4];
  char pess[96];
  TravaOp op;
  TravaAlcance ev;
  const Trava *t;
  trava_definir_conta("abc-123");
  perfisCasa(1);
  trava_pessoa_do_perfil(1, pess, sizeof pess); assert(!strcmp(pess, "nuvio:abc-123"));
  trava_pessoa_do_perfil(3, pess, sizeof pess); assert(!strcmp(pess, "nuvio:abc-123:3"));

  i = trava_criar("tt0001:1:2", "Severance", "https://x/p.jpg", TRAVA_SEPARADOS, 1, pf, 2);
  assert(i == 0 && trava_n() == 1);
  t = trava_i(0);
  assert(t->local && t->n == 3 && t->m[0].perfil == 1 && !strcmp(t->serie, "tt0001"));
  assert(!strcmp(t->m[2].pessoa, "nuvio:abc-123:3"));
  assert(trava_fila_n() == 1 && trava_fila_ver(0, &op) && !strcmp(op.op, "criar"));
  // Uma trava so com o proprio perfil nao existe.
  assert(trava_criar("tt0002", "X", "", TRAVA_JUNTOS, 0, NULL, 0) < 0);

  assert(trava_da_serie("tt0001", 3, idx, 4) == 1 && idx[0] == 0);
  assert(trava_da_serie("tt0001", 4, idx, 4) == 0);

  // Passo: so avanca; desfazer volta ao ponto exato.
  assert(trava_passo("tt0001", 1, 1, 3, 0) == 1);
  assert(trava_passo("tt0001", 1, 1, 2, 0) == 0);
  assert(trava_i(0)->m[0].t == 1 && trava_i(0)->m[0].e == 3);
  assert(trava_passo("tt0001", 1, 1, 2, 1) == 1 && trava_i(0)->m[0].e == 2);
  assert(trava_passo("tt0001", 1, 0, 0, 0) == 0);
  assert(trava_passo("tt0001", 3, 0, 0, 1) == 0);   // ja estava em 0,0: nada muda
  assert(trava_fila_n() == 3);
  trava_fila_ver(1, &op);
  assert(!strcmp(op.op, "passo") && op.a == 1 && op.b == 3 && !strcmp(op.pessoa, "nuvio:abc-123"));

  // "Alcancou voce": Sandra (3) passa do meu ponto (E2).
  assert(!trava_alcance_proximo(&ev));
  assert(trava_posicao(trava_i(0)->id, 3, 1, 2, fixo));
  assert(trava_alcance_proximo(&ev) && ev.membro == 2 && ev.e == 2);
  assert(!trava_alcance_proximo(&ev));

  // Gestao.
  assert(trava_definir_modo(trava_i(0)->id, TRAVA_JUNTOS) && trava_i(0)->modo == TRAVA_JUNTOS);
  assert(!trava_definir_modo(trava_i(0)->id, TRAVA_JUNTOS));
  { int so[1] = { 2 };
    assert(trava_definir_membros(trava_i(0)->id, so, 1) && trava_i(0)->n == 2); }

  // O ARQUIVO volta igual.
  { Trava antes = *trava_i(0);
    int nf = trava_fila_n();
    trava_carregar();
    assert(trava_n() == 1 && trava_fila_n() == nf);
    t = trava_i(0);
    assert(!strcmp(t->id, antes.id) && t->n == antes.n && t->modo == antes.modo &&
           t->pin == 1 && !strcmp(t->titulo, "Severance") && t->m[0].e == 2); }

  // O SERVIDOR confirma e manda as posicoes.
  { char idLocal[40];
    snprintf(idLocal, sizeof idLocal, "%s", trava_i(0)->id);
    trava_confirmar(idLocal, "srv1");
    assert(!trava_i(0)->local && !strcmp(trava_i(0)->id, "srv1"));
    trava_fila_ver(0, &op);
    assert(!strcmp(op.id, "srv1"));
    trava_fila_feita(trava_fila_n());
    assert(trava_fila_n() == 0); }
  assert(trava_aplicar_servidor(
    "{\"rev\":7,\"travas\":[{\"id\":\"srv1\",\"serie\":\"tt0001\",\"titulo\":\"Severance\","
    "\"poster\":\"\",\"modo\":1,\"pin\":1,\"pausada\":0,\"criador\":\"nuvio:abc-123\","
    "\"criado\":1,\"atualizado\":2,\"membros\":["
    "{\"pessoa\":\"nuvio:abc-123\",\"estado\":1,\"t\":1,\"e\":1,\"em\":5},"
    "{\"pessoa\":\"nuvio:abc-123:2\",\"estado\":1,\"t\":1,\"e\":6,\"em\":6}]},"
    "{\"id\":\"srv2\",\"serie\":\"tt0009\",\"titulo\":\"Other\",\"modo\":0,\"membros\":["
    "{\"pessoa\":\"nuvio:abc-123:3\",\"estado\":1,\"t\":0,\"e\":0,\"em\":0},"
    "{\"pessoa\":\"trakt:amigo\",\"estado\":0,\"t\":2,\"e\":2,\"em\":0}]}]}", 1));
  assert(trava_n() == 2);
  t = trava_por_id("srv1");
  // A minha posicao local (E2) e mais adiantada que a do servidor (E1): fica.
  assert(t && t->m[0].perfil == 1 && t->m[0].e == 2 && t->m[1].perfil == 2 && t->m[1].e == 6);
  t = trava_por_id("srv2");
  assert(t && t->m[0].perfil == 3 && t->m[1].perfil == 0 && t->m[1].estado == TRAVA_CONVIDADO);
  // Jerry (2) passou de mim (E2) pelo servidor: alcance.
  assert(trava_alcance_proximo(&ev) && ev.membro == 1);

  // Apagar trava confirmada vira operacao; trava local some com a fila dela.
  assert(trava_apagar("srv2") && trava_n() == 1 && trava_fila_n() == 1);
  { int b[1] = { 3 };
    int k = trava_criar("tt0003", "Local", "", TRAVA_SEPARADOS, 0, b, 1);
    char id[40];
    snprintf(id, sizeof id, "%s", trava_i(k)->id);
    assert(trava_fila_n() == 2);
    assert(trava_apagar(id) && trava_fila_n() == 1); }

  // Outra conta nao ve nada desta.
  trava_definir_conta("outra");
  assert(trava_n() == 0);
  trava_definir_conta("abc-123");
  assert(trava_n() == 1);
  // A resposta e POR PERFIL: a lista vazia pedida pelo perfil 3 (que nao e
  // membro de srv1) nao apaga srv1; a do perfil 2 (membro) apaga.
  assert(trava_aplicar_servidor("{\"rev\":9,\"travas\":[]}", 3) && trava_n() == 1);
  assert(trava_aplicar_servidor("{\"rev\":9,\"travas\":[]}", 2) && trava_n() == 0);
  printf("estado, arquivo e servidor: ok\n");
}

static void amigos_e_contratos(void) {
  int pf[1] = { 2 }, idx[4], wt = 0, we = 0;
  const char *amigos[2] = { "nuvio:bbb", "trakt:carol" };
  const char *nomes[2] = { "Gustavo", "Carolina" };
  char s[32], tit[160], quem[96];
  const Trava *tv;

  trava_esquecer();
  trava_definir_conta("abc-123");
  perfisCasa(1);

  // Criar com amigos forca TRAVA_SEPARADOS e pin = 0, e amigos entram CONVIDADO.
  int ix = trava_criar_com_amigos("tt5000", "Severance", "https://x/s.jpg",
                                  TRAVA_JUNTOS, 1, pf, 1, amigos, nomes, 2);
  assert(ix == 0);
  tv = trava_i(ix);
  assert(trava_tem_amigo(tv) == 1);
  assert(tv->modo == TRAVA_SEPARADOS && tv->pin == 0);
  assert(tv->n == 4);
  assert(tv->m[2].perfil == 0 && tv->m[2].estado == TRAVA_CONVIDADO && !strcmp(tv->m[2].nome, "Gustavo"));
  assert(tv->m[3].perfil == 0 && tv->m[3].estado == TRAVA_CONVIDADO && !strcmp(tv->m[3].nome, "Carolina"));
  assert(!trava_definir_modo(tv->id, TRAVA_JUNTOS));
  assert(!trava_definir_pin(tv->id, 1));

  // Editar membros: remove Carolina, mantem Gustavo; depois troca para so perfis da casa.
  assert(trava_definir_membros_ext(tv->id, pf, 1, amigos, nomes, 1));
  tv = trava_i(0);
  assert(tv->n == 3 && trava_tem_amigo(tv));

  // Trava so com perfis da casa tem trava_tem_amigo == 0, depois vira 1 ao adicionar amigo.
  int ixCasa = trava_criar("tt5001", "Dark", "", TRAVA_JUNTOS, 1, pf, 1);
  assert(ixCasa == 1 && !trava_tem_amigo(trava_i(ixCasa)));
  assert(trava_definir_membros_ext(trava_i(ixCasa)->id, pf, 1, amigos, nomes, 1));
  assert(trava_tem_amigo(trava_i(ixCasa)));
  assert(trava_i(ixCasa)->modo == TRAVA_SEPARADOS && trava_i(ixCasa)->pin == 0);
  trava_confirmar(trava_i(0)->id, "srv-tt5000");
  trava_confirmar(trava_i(ixCasa)->id, "srv-tt5001");
  trava_fila_feita(trava_fila_n());

  // Servidor entrega convite (estado=0), amigo aceito (estado=1) com nome/av e licencas[].
  // Note: licencas[].criado vem antes/junto e nao deve poluir trava.criado.
  assert(trava_aplicar_servidor(
    "{\"rev\":12,\"travas\":["
    "{\"id\":\"f1\",\"serie\":\"tt5000\",\"titulo\":\"Severance\",\"modo\":1,\"pin\":0,\"pausada\":0,"
    "\"criador\":\"nuvio:bbb\",\"atualizado\":50,"
    "\"licencas\":[{\"de\":\"nuvio:abc-123\",\"ep\":\"T1E4\",\"criado\":1700000000,\"resposta\":-1}],"
    "\"membros\":["
    "{\"pessoa\":\"nuvio:bbb\",\"estado\":1,\"t\":1,\"e\":1,\"em\":10,\"nome\":\"Gustavo\",\"av\":\"https://x/g.jpg\"},"
    "{\"pessoa\":\"nuvio:abc-123\",\"estado\":0,\"t\":0,\"e\":0,\"em\":0}]},"
    "{\"id\":\"f2\",\"serie\":\"tt5002\",\"titulo\":\"Fallout\",\"modo\":1,\"pin\":0,\"pausada\":0,"
    "\"criador\":\"nuvio:bbb\",\"criado\":10,\"atualizado\":90,"
    "\"licencas\":["
    "{\"de\":\"nuvio:abc-123\",\"ep\":\"T1E5\",\"criado\":1699999800,\"resposta\":-1},"
    "{\"de\":\"nuvio:abc-123\",\"ep\":\"T1E6\",\"criado\":1699999000,\"resposta\":-1},"
    "{\"de\":\"nuvio:abc-123\",\"ep\":\"T1E7\",\"criado\":1699999900,\"resposta\":1},"
    "{\"de\":\"nuvio:abc-123\",\"ep\":\"T1E8\",\"criado\":1699999900,\"resposta\":0}],"
    "\"membros\":["
    "{\"pessoa\":\"nuvio:abc-123\",\"estado\":1,\"t\":1,\"e\":2,\"em\":10},"
    "{\"pessoa\":\"nuvio:bbb\",\"estado\":1,\"t\":1,\"e\":4,\"em\":20,\"nome\":\"Gustavo\"}]}"
    "]}", 1));

  // f1 e convite para o perfil ativo (1).
  assert(trava_convites(idx, 4) == 1 && !strcmp(trava_i(idx[0])->id, "f1"));
  assert(trava_da_serie("tt5000", 1, idx, 4) == 0);
  tv = trava_por_id("f1");
  assert(tv && tv->criado == 0 && !strcmp(tv->m[0].nome, "Gustavo") && !strcmp(tv->m[0].avatar, "https://x/g.jpg"));

  // trava_licenca_ativa: pendente <= 600s (-1), pendente > 600s (1), permitido (1), negado (0), ausente (0).
  assert(trava_licenca_ativa(tv, "nuvio:abc-123", 1, 4, 1700000100) == -1);
  assert(trava_licenca_ativa(tv, "nuvio:abc-123", 1, 4, 1700000700) == 1);
  tv = trava_por_id("f2");
  assert(trava_licenca_ativa(tv, "nuvio:abc-123", 1, 5, 1700000000) == -1);
  assert(trava_licenca_ativa(tv, "nuvio:abc-123", 1, 6, 1700000000) == 1);
  assert(trava_licenca_ativa(tv, "nuvio:abc-123", 1, 7, 1700000000) == 1);
  assert(trava_licenca_ativa(tv, "nuvio:abc-123", 1, 8, 1700000000) == 0);
  assert(trava_licenca_ativa(tv, "nuvio:abc-123", 1, 9, 1700000000) == 0);

  // trava_esperando_perfil: Gustavo (1x4) espera Henrique (1x2) em Fallout no T1E5.
  assert(trava_esperando_perfil(1, s, sizeof s, tit, sizeof tit, quem, sizeof quem, &wt, &we));
  assert(!strcmp(s, "tt5002") && !strcmp(tit, "Fallout") && !strcmp(quem, "Gustavo") && wt == 1 && we == 5);
  assert(!trava_esperando_perfil(2, s, sizeof s, tit, sizeof tit, quem, sizeof quem, &wt, &we));

  // trava_todos_prontos: em f2, Henrique (1x2) esta atras de Gustavo (1x4) -> pronto para T1E3!
  assert(trava_todos_prontos("tt5002", 1, 1, 3, eps10, NULL) == 1);
  // Avanca Henrique para T1E4 (mesmo ponto que Gustavo): pronto para T1E5, mas bloqueado em T1E6.
  assert(trava_passo("tt5002", 1, 1, 4, 0) == 1);
  assert(trava_todos_prontos("tt5002", 1, 1, 5, eps10, NULL) == 1);
  assert(trava_todos_prontos("tt5002", 1, 1, 6, eps10, NULL) == 0);
  // Se Henrique passar a frente para T1E5 ("Assistir mesmo assim"), Gustavo (1x4) fica atras -> nao todos prontos.
  assert(trava_passo("tt5002", 1, 1, 5, 0) == 1);
  assert(trava_todos_prontos("tt5002", 1, 1, 6, eps10, NULL) == 0);
  assert(trava_todos_prontos("tt5002", 1, 1, 5, eps10, NULL) == 0);
  // Nao ha trava esperando por perfil 1 quando ele ja esta na frente.
  assert(!trava_esperando_perfil(1, s, sizeof s, tit, sizeof tit, quem, sizeof quem, &wt, &we));

  // Aceitar f1 -> sai de convites e entra em trava_da_serie.
  assert(trava_aceitar("f1"));
  assert(trava_convites(idx, 4) == 0);
  assert(trava_da_serie("tt5000", 1, idx, 4) == 1);
  // Pedir e responder licenca + persistencia em disco.
  assert(trava_licenca_pedir("f1", 1, 5));
  assert(trava_licenca_responder("f2", "nuvio:bbb", "T1E6", 1));
  { Trava antes = *trava_por_id("f1");
    int nf = trava_fila_n();
    trava_carregar();
    assert(trava_fila_n() == nf);
    const Trava *dep = trava_por_id("f1");
    assert(dep && dep->nLic == antes.nLic && !strcmp(dep->m[0].nome, "Gustavo") &&
           !strcmp(dep->m[0].avatar, "https://x/g.jpg")); }

  // Sair de f1 (so tem 1 perfil local -> sai localmente e enfileira "sair").
  assert(trava_sair("f1") && !trava_por_id("f1"));

  // Recusar convite em disco com outro perfil local: se restar outro local, fica SAIU; senao remove.
  assert(trava_aplicar_servidor(
    "{\"rev\":13,\"travas\":[{\"id\":\"f3\",\"serie\":\"tt5003\",\"titulo\":\"Silo\",\"modo\":1,"
    "\"membros\":["
    "{\"pessoa\":\"nuvio:bbb\",\"estado\":1,\"t\":1,\"e\":1,\"em\":1,\"nome\":\"Gustavo\"},"
    "{\"pessoa\":\"nuvio:abc-123:2\",\"estado\":1,\"t\":1,\"e\":1,\"em\":1},"
    "{\"pessoa\":\"nuvio:abc-123\",\"estado\":0,\"t\":0,\"e\":0,\"em\":0}]}]}", 1));
  assert(trava_recusar("f3"));
  assert(trava_por_id("f3") != NULL && trava_da_serie("tt5003", 1, idx, 4) == 0);
  assert(trava_da_serie("tt5003", 2, idx, 4) == 1);

  trava_esquecer();
  printf("amigos e contratos: ok\n");
}

#ifdef TESTE_TRAVAUI
#include "travaui.h"
#include "travarede.h"
#include "perfis.h"
#include "perfilinfantil.h"
#include "vistoep.h"
#include "detail.h"
#include "player.h"
#include "gfx.h"
#include "text.h"
#include "plrui.h"
#include "ponteiro.h"
#include "recomenda.h"
#include "tex_cache.h"
#include "ajustes.h"
#include "ilha.h"
#include <stdint.h>

static int stubInfantilAtivo, stubDetailAberto, stubDetailIdx, stubPlayerAberto;
static int stubPinEsperado = 2222, ponteiroHits, recorteProf, liberaCbHits;
static int liberaCbIdx = -1, liberaCbT, liberaCbE;
static CatItem stubItens[2];

SDL_mutex *SDL_CreateMutex(void) { return (SDL_mutex *)(uintptr_t)1; }
int SDL_LockMutex(SDL_mutex *m) { (void)m; return 0; }
int SDL_UnlockMutex(SDL_mutex *m) { (void)m; return 0; }
SDL_Thread *SDL_CreateThread(SDL_ThreadFunction fn, const char *n, void *d) {
  (void)n;
  if (fn) fn(d);
  return (SDL_Thread *)(uintptr_t)1;
}
void SDL_DetachThread(SDL_Thread *t) { (void)t; }

int perfil_infantil_ativo(void) { return stubInfantilAtivo; }
int perfis_verificar_pin(int p, const char *v) { (void)p; return v && atoi(v) == stubPinEsperado; }
int detail_aberto(void) { return stubDetailAberto; }
int detail_indice(void) { return stubDetailIdx; }
unsigned detail_ciclo(void) { return 1u; }
int detail_ep_foco(int *t, int *e) { if (t) *t = 1; if (e) *e = 3; return stubDetailAberto; }
void detail_pedir_reproduzir(void) {}
int player_aberto(void) { return stubPlayerAberto; }
const CatItem *cat_item(int i) { return (i >= 0 && i < 2) ? &stubItens[i] : NULL; }
int cat_indice_por_imdb(const char *id) { (void)id; return 0; }
int cat_n_episodios(int i) { (void)i; return 0; }
const CatEp *cat_episodio(int i, int e) { (void)i; (void)e; return NULL; }
int vistoep_estado(const char *id, int t, int e) { (void)id; (void)t; (void)e; return -1; }
int vistoep_ate_aqui(const char *id, int t, int e, VistoPar *o, int m) { (void)id; (void)t; (void)e; (void)o; (void)m; return 0; }
void travarede_atualizar_ja(void) {}
void travarede_posicao_local(const char *s) { (void)s; }
void ilha_avisar(const char *c, int t, const char *i, const char *x, unsigned m, int k) { (void)c;(void)t;(void)i;(void)x;(void)m;(void)k; }
const char *ilha_forte(char *d, size_t n, const char *s) { snprintf(d, n, "%s", s ? s : ""); return d; }

float gfx_tex_aspect_atual;
void gfx_cor(GfxRect r, float ra, float cr, float cg, float cb, float ca) { (void)r;(void)ra;(void)cr;(void)cg;(void)cb;(void)ca; }
void gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float ca) { (void)r;(void)n;(void)cr;(void)cg;(void)cb;(void)ca; }
void gfx_rect(GfxRect r, GLuint t, GfxModo m, float f, float px, float py, float ra, float cr, float cg, float cb, float ca) { (void)r;(void)t;(void)m;(void)f;(void)px;(void)py;(void)ra;(void)cr;(void)cg;(void)cb;(void)ca; }
void gfx_anel(GfxRect r, float ra, float esp, float cr, float cg, float cb, float ca) { (void)r;(void)ra;(void)esp;(void)cr;(void)cg;(void)cb;(void)ca; }
void gfx_anel_fora(GfxRect r, float ra, float fo, float esp, float cr, float cg, float cb, float ca) { (void)r;(void)ra;(void)fo;(void)esp;(void)cr;(void)cg;(void)cb;(void)ca; }
void gfx_luz_canto(GfxRect r, float ra, float cx, float cy, float al, float cr, float cg, float cb, float ca) { (void)r;(void)ra;(void)cx;(void)cy;(void)al;(void)cr;(void)cg;(void)cb;(void)ca; }
void gfx_vidro_folha(GfxRect r, float ra, float a) { (void)r;(void)ra;(void)a; }
GLuint gfx_desfocado(GLuint s, const char *c) { (void)s;(void)c; return 0; }
void gfx_recorte(float x, float y, float w, float h) { (void)x;(void)y;(void)w;(void)h; recorteProf = 1; }
void gfx_sem_recorte(void) { recorteProf = 0; }   // como no gfx.c: nao e pilha
float gfx_escala(void) { return 1.0f; }
float gfx_escala_ui(void) { return 1.0f; }
void gfx_escala_sair(float ant) { (void)ant; }

void ajustes_acento(float *r, float *g, float *b) { *r = 0.2f; *g = 0.6f; *b = 1.0f; }
float ajustes_acento_tinta(float *r, float *g, float *b) { if (r) *r = 0.2f; if (g) *g = 0.6f; if (b) *b = 1.0f; return 0.0f; }
int ajustes_foco_acento(void) { return 0; }
int ajustes_foco_branco(void) { return 1; }
int ajustes_animacoes_reduzidas(void) { return 1; }
int ajustes_vidro(void) { return 1; }
GLuint tex_obter_larg(const char *c, float w) { (void)c;(void)w; return 0; }
float tex_aspecto(const char *c) { (void)c; return 1.77f; }
void rec_avatar_estilo(GfxRect a, const char *u, const char *n, const char *id, float al, int es) { (void)a;(void)u;(void)n;(void)id;(void)al;(void)es; }

int txt_largura(TxtEstilo es, const char *s) { (void)es; return s ? (int)strlen(s) * 10 : 0; }
TxtLinha txt_linha(TxtEstilo es, const char *s, int r, int g, int b, int a) { (void)es;(void)r;(void)g;(void)b;(void)a; return (TxtLinha){ .w = txt_largura(es, s), .h = 22 }; }
TxtLinha txt_linha_corta(TxtEstilo es, const char *s, int r, int g, int b, int a, float max) { (void)es;(void)s;(void)r;(void)g;(void)b;(void)a; return (TxtLinha){ .w = (int)max, .h = 22 }; }
TxtLinha txt_linha_corta_bruta(TxtEstilo es, const char *s, int r, int g, int b, int a, float max) { (void)es;(void)s;(void)r;(void)g;(void)b;(void)a; return (TxtLinha){ .w = (int)max, .h = 22 }; }
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l;(void)x;(void)y;(void)a; }
float gfx_opacidade_grupo = 1.0f;
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float a) { (void)l;(void)x;(void)y;(void)r;(void)g;(void)b;(void)a; }
float txt_bloco_corta(TxtEstilo es, const char *s, int r, int g, int b, float x, float y, float w, float ld, float a, int ml) { (void)es;(void)s;(void)r;(void)g;(void)b;(void)x;(void)y;(void)w;(void)ld;(void)a;(void)ml; return 28.0f; }

void gfx_sombra_caixa_sob(GfxRect r, float ra, float dx, float dy, float b, unsigned c, float a) { (void)r;(void)ra;(void)dx;(void)dy;(void)b;(void)c;(void)a; }
void gfx_degrade(GfxRect r, float ra, int h, int n, const float *p, const unsigned *c) { (void)r;(void)ra;(void)h;(void)n;(void)p;(void)c; }
void gfx_degrade_radial(GfxRect r, float cx, float cy, float rx, float ry, int n, const float *p, const unsigned *c) { (void)r;(void)cx;(void)cy;(void)rx;(void)ry;(void)n;(void)p;(void)c; }
TxtEstilo txt_papel_vod(int corpo, int peso) { (void)corpo;(void)peso; return 0; }
float txt_bloco_centro_bruto(TxtEstilo es, const char *s, int r, int g, int b, float x, float y, float w, float ld, float a, int ml) { (void)es;(void)s;(void)r;(void)g;(void)b;(void)x;(void)y;(void)w;(void)ld;(void)a;(void)ml; return 28.0f; }
void ponteiro_camada(void) {}
int ajustes_tinta_foco(void) { return 255; }
GLuint tex_obter_hero(const char *c) { (void)c; return 0; }
int cat_copiar_por_id(const char *id, const char *tipo, CatItem *s) { (void)id;(void)tipo;(void)s; return 0; }
Uint32 SDL_GetTicks(void) { return 1000u; }
void plrui_material(GfxRect r, float ra, int m, float a) { (void)r;(void)ra;(void)m;(void)a; }
void plrui_linha_foco(GfxRect r, float ra, float a) { (void)r;(void)ra;(void)a; }
float plrui_botao(float x, float y, const char *ro, const char *ic, float fo, float a) { (void)x;(void)y;(void)ro;(void)ic;(void)fo;(void)a; return 160.0f; }
float plrui_kicker(const char *s, float x, float y, int r, int g, int b, float a) { (void)s;(void)x;(void)y;(void)r;(void)g;(void)b;(void)a; return 20.0f; }
float plrui_dicas(const char *const *t, const char *const *r, int n, float x, float yc, int ad, float a) { (void)t;(void)r;(void)n;(void)x;(void)yc;(void)ad;(void)a; return 20.0f; }
void plrui_anel_solto(float cx, float cy, float d, Uint32 ag, float a) { (void)cx;(void)cy;(void)d;(void)ag;(void)a; }
int plrui_tinta(void) { return 0; }

void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn fo, PonteiroFn at, int a, int b) { (void)x;(void)y;(void)w;(void)h;(void)fo;(void)at;(void)a;(void)b; ponteiroHits++; }
void ponteiro_alvo_faixa(float x, float y, float w, float h, float y0, float y1, PonteiroFn fo, PonteiroFn at, int a, int b) { (void)x;(void)y;(void)w;(void)h;(void)y0;(void)y1;(void)fo;(void)at;(void)a;(void)b; ponteiroHits++; }

static void tecla(SDL_Keycode sym) {
  SDL_Event ev;
  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN;
  ev.key.keysym.sym = sym;
  travaui_evento(&ev);
}

// T-04 r3: a Pergunta so entrega teclas ao alvo depois do marco M; o teste anda o
// relogio dela (4 x 100 ms passam M=160 ms e M=60 ms do reduzido).
static void pergunta_pronta(void) {
  for (int k = 0; k < 4; k++) travaui_atualizar(0.1f, 0);
}

static void onLiberarTeste(int idxCat, int t, int e, void *ctx) {
  int *cnt = (int *)ctx;
  (*cnt)++;
  liberaCbIdx = idxCat;
  liberaCbT = t;
  liberaCbE = e;
}

static void ui_testes(void) {
  TravaPerfil tp[8] = {0};
  int p2[2] = { 1, 2 }, ix, outIdx = -1, outT = 0, outE = 0;
  char idPin[TRAVA_ID_MAX];

  memset(stubItens, 0, sizeof stubItens);
  snprintf(stubItens[0].imdb, sizeof stubItens[0].imdb, "tt0001");
  snprintf(stubItens[0].titulo, sizeof stubItens[0].titulo, "Severance");
  snprintf(stubItens[0].tipo, sizeof stubItens[0].tipo, "series");
  snprintf(stubItens[1].imdb, sizeof stubItens[1].imdb, "tt0002");
  snprintf(stubItens[1].titulo, sizeof stubItens[1].titulo, "Dark");
  snprintf(stubItens[1].tipo, sizeof stubItens[1].tipo, "series");

  trava_esquecer();
  trava_definir_conta("ui-test");
  for (int i = 0; i < 8; i++) {
    tp[i].indice = i + 1;
    snprintf(tp[i].nome, sizeof tp[i].nome, "P%d", i + 1);
  }
  tp[1].temPin = 1;

  // 1) Perfil infantil nao pode criar ou gerenciar travas, mas pode ver folha de espera.
  tp[0].infantil = 1;
  stubInfantilAtivo = 1;
  trava_definir_perfis(tp, 3, 1);
  ix = trava_criar("tt0001", "Severance", "", TRAVA_SEPARADOS, 1, p2, 2);
  assert(ix >= 0);
  trava_passo("tt0001", 1, 1, 1, 0);
  trava_passo("tt0001", 2, 1, 1, 0);
  snprintf(idPin, sizeof idPin, "%s", trava_i(ix)->id);
  assert(!travaui_disponivel());
  assert(!travaui_abrir(&stubItens[0], 0) && !travaui_aberta());
  assert(!travaui_abrir_gerenciar(idPin) && !travaui_aberta());
  assert(travaui_abrir_espera_ep(0, 1, 3) && travaui_aberta());
  pergunta_pronta();
  // Como infantil nao tem botao Gerenciar, RIGHT + RETURN fecha (Voltar) em vez de abrir TU_GERENCIAR.
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(!travaui_aberta());

  // Tambem bloqueia via TravaPerfil.infantil mesmo se perfil_infantil_ativo() estiver 0.
  stubInfantilAtivo = 0;
  assert(!travaui_disponivel());
  assert(!travaui_abrir(&stubItens[0], 0));
  assert(!travaui_abrir_gerenciar(idPin));

  // 2) Adulto: PIN fechado no botao Gerenciar da folha de espera + SDLK_SPACE no Desfazer trava.
  tp[0].infantil = 0;
  trava_definir_perfis(tp, 3, 1);
  assert(travaui_disponivel());
  assert(travaui_abrir_espera_ep(0, 1, 3) && travaui_aberta());
  pergunta_pronta();
  tecla(SDLK_RIGHT);   // Gerenciar trava
  tecla(SDLK_RETURN);  // Abre PIN_DIGITANDO (NAO TU_GERENCIAR direto)
  travaui_atualizar(0.016f, 100);
  travaui_desenhar(100);
  tecla(SDLK_ESCAPE);  // Cancela PIN, permanece na folha de espera
  assert(travaui_aberta());
  tecla(SDLK_RETURN);  // Inicia PIN novamente
  tecla('2'); tecla('2'); tecla('2'); tecla('2');
  travaui_atualizar(0.016f, 120); // Entra em TU_GERENCIAR apos PIN_ALVO_GERENCIAR ok
  assert(travaui_aberta());
  tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_DOWN); // R_ACOES
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT);                 // Desfazer trava
  tecla(SDLK_SPACE);                                    // 1o SPACE abre S-32 (foco em Manter)
  assert(travaui_aberta() && trava_n() == 1);
  tecla(SDLK_SPACE);                                    // OK em Manter nao desfaz nada
  assert(travaui_aberta() && trava_n() == 1);
  tecla(SDLK_SPACE);                                    // reabre S-32
  tecla(SDLK_RIGHT);                                    // Desfazer trava
  tecla(SDLK_SPACE);                                    // confirma apagar
  assert(!travaui_aberta() && trava_n() == 0);

  // 3) Assistir mesmo assim fora do Detalhe expoe travaui_pediu_reproduzir_fora / callback.
  trava_criar("tt0001", "Severance", "", TRAVA_SEPARADOS, 0, p2, 2);
  stubDetailAberto = 0; stubPlayerAberto = 0;
  assert(travaui_abrir_espera_ep(0, 1, 4) && travaui_aberta());
  pergunta_pronta();
  tecla(SDLK_RETURN);
  assert(!travaui_aberta());
  assert(!travaui_segura("tt0001", 0, 1, 4, NULL, NULL));
  assert(travaui_pediu_reproduzir_fora(&outIdx, &outT, &outE) && outIdx == 0 && outT == 1 && outE == 4);
  assert(!travaui_pediu_reproduzir_fora(&outIdx, &outT, &outE));
  assert(travaui_ultimo_liberado(&outIdx, &outT, &outE) && outIdx == 0 && outT == 1 && outE == 4);

  liberaCbHits = 0;
  travaui_ao_liberar(onLiberarTeste, &liberaCbHits);
  assert(travaui_abrir_espera_ep(0, 1, 5));
  pergunta_pronta();
  tecla(SDLK_RETURN);
  assert(liberaCbHits == 1 && liberaCbIdx == 0 && liberaCbT == 1 && liberaCbE == 5);
  travaui_ao_liberar(NULL, NULL);

  // 4) Grade de 8 perfis (2 linhas) + desenho + rolagem vertical da pagina 2 (> 6 travas).
  trava_definir_perfis(tp, 8, 1);
  assert(travaui_abrir(&stubItens[1], 1) && travaui_aberta());
  ponteiroHits = 0;
  for (int c = 0; c < 8; c++) {
    tecla(SDLK_RIGHT);
    travaui_atualizar(0.05f, (Uint32)(200 + c * 20));
    travaui_desenhar((Uint32)(200 + c * 20));
  }
  tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_UP); tecla(SDLK_ESCAPE);
  assert(!travaui_aberta() && ponteiroHits > 0);

  for (int s = 10; s < 17; s++) {
    char sid[24];
    snprintf(sid, sizeof sid, "tt00%d", s);
    trava_criar(sid, sid, "", TRAVA_SEPARADOS, 0, tp[0].indice ? p2 : p2, 2);
  }
  travaui_perfil_entrar();
  ponteiroHits = 0;
  for (int k = 0; k < 5; k++) {
    SDL_Event we;
    memset(&we, 0, sizeof we);
    we.type = SDL_KEYDOWN;
    we.key.keysym.sym = SDLK_DOWN;
    travaui_perfil_evento(&we);
    we.type = SDL_MOUSEWHEEL;
    we.wheel.y = -1;
    travaui_perfil_evento(&we);
    travaui_perfil_atualizar(0.05f);
    travaui_perfil_desenhar(80.0f, 180.0f, 1760.0f, 600.0f, 1.0f);
    assert(recorteProf == 0);
  }
  assert(ponteiroHits > 0);
  trava_definir_perfis(NULL, 0, 1);
  trava_esquecer();
  puts("travaui (PIN, infantil, espaco, fora do detalhe, 8 perfis, scroll): ok");
}
#endif

#ifdef TESTE_TRAVAREDE_AMIGOS
#include "travarede.h"
#include "travajuntos.h"
int layout_modo_mobile(void) { return 0; }   // TV: a folha de 640 da ilha
#include "perfis.h"
#include "perfilinfantil.h"
#include "visto.h"
#include "vistoep.h"
#include "sessao.h"
#include "rede.h"
#include "traktauth.h"
#include "trakt.h"
#include "contapend.h"
#include "ilha.h"
#include "ilhaacao.h"
#include "player.h"
#include "catalogo.h"
#include <stdint.h>

SDL_mutex *SDL_CreateMutex(void) { return (SDL_mutex *)(uintptr_t)1; }
int SDL_LockMutex(SDL_mutex *m) { (void)m; return 0; }
int SDL_UnlockMutex(SDL_mutex *m) { (void)m; return 0; }
SDL_Thread *SDL_CreateThread(SDL_ThreadFunction fn, const char *n, void *d) {
  (void)n;
  if (fn) fn(d);
  return (SDL_Thread *)(uintptr_t)1;
}
void SDL_DetachThread(SDL_Thread *t) { (void)t; }

static ContaPerfil rdPerfis[2];
static int rdPlayerAberto;
static char rdGetJson[4096];
static struct { char url[256]; char corpo[2048]; } rdPosts[16];
static int rdNPosts;
static struct { char chave[128]; int tipo; int temModal; char texto[256]; } rdAvisos[16];
static int rdNAvisos;

int perfis_n(void) { return 2; }
const ContaPerfil *perfis_item(int i) { return (i >= 0 && i < 2) ? &rdPerfis[i] : NULL; }
int perfis_ativo(void) { return 1; }
int perfil_infantil(int i) { (void)i; return 0; }
void visto_ao_marcar(VistoOuvinte fn) { (void)fn; }
int vistoep_estado(const char *id, int t, int e) { (void)id;(void)t;(void)e; return -1; }
int vistoep_ate_aqui(const char *id, int t, int e, VistoPar *o, int m) { (void)id;(void)t;(void)e;(void)o;(void)m; return 0; }
int sessao_logada(void) { return 1; }
const char *sessao_usuario(void) { return "conta-rd"; }
int sessao_token_copiar(char *dst, size_t n) { snprintf(dst, n, "tok-rd"); return 1; }
char *sessao_rpc(const char *f, const char *c, int *st) { (void)f;(void)c; if (st) *st = 200; return strdup("[]"); }
int traktauth_token_de(int p, char *tok, size_t tam) { (void)p;(void)tok;(void)tam; return 0; }
int trakt_episodios_marcar_token(const char *t, const char *i, const VistoPar *p, int n, int v) { (void)t;(void)i;(void)p;(void)n;(void)v; return 0; }
int contapend_episodios_perfil(int p, const char *i, const char *tp, const VistoPar *pa, int n, int v) { (void)p;(void)i;(void)tp;(void)pa;(void)n;(void)v; return 0; }
void contapend_chutar(void) {}
void ilhaacao_feita(const IlhaAcao *a) { (void)a; }
int player_aberto(void) { return rdPlayerAberto; }
const char *ilha_forte(char *d, size_t n, const char *s) { snprintf(d, n, "%s", s ? s : ""); return d; }
int cat_indice_titulo(const char *i, int p) { (void)i;(void)p; return -1; }
int cat_n_episodios(int i) { (void)i; return 0; }
const CatEp *cat_episodio(int i, int e) { (void)i;(void)e; return NULL; }

void ilha_avisar_ex(const IlhaAvisoEx *a) {
  if (!a || rdNAvisos >= 16) return;
  snprintf(rdAvisos[rdNAvisos].chave, sizeof rdAvisos[0].chave, "%s", a->chave ? a->chave : "");
  rdAvisos[rdNAvisos].tipo = a->tipo;
  rdAvisos[rdNAvisos].temModal = a->modal != NULL;
  snprintf(rdAvisos[rdNAvisos].texto, sizeof rdAvisos[0].texto, "%s", a->texto ? a->texto : "");
  rdNAvisos++;
}

char *rede_postar_st(const char *url, int seg, const char *const *cab, const char *corpo, int *st) {
  (void)seg; (void)cab;
  if (rdNPosts < 16) {
    snprintf(rdPosts[rdNPosts].url, sizeof rdPosts[0].url, "%s", url ? url : "");
    snprintf(rdPosts[rdNPosts].corpo, sizeof rdPosts[0].corpo, "%s", corpo ? corpo : "");
    rdNPosts++;
  }
  if (st) *st = 200;
  if (url && strstr(url, "/v1/trava") && !strstr(url, "/v1/trava/"))
    return strdup("{\"id\":\"srv_novo_1\"}");
  return strdup("{\"ok\":1}");
}

char *rede_baixar_etag(const char *url, int seg, const char *const *cab, int *st, char *et, unsigned te) {
  (void)url; (void)seg; (void)cab;
  if (et && te) snprintf(et, te, "\"etag-1\"");
  if (st) *st = rdGetJson[0] ? 200 : 304;
  return rdGetJson[0] ? strdup(rdGetJson) : NULL;
}

static void rede_amigos_testes(void) {
  int pf[1] = { 2 };
  const char *amigos[1] = { "trakt:gustavo" };
  const char *nomes[1] = { "Gustavo" };
  const char *uuidAmigo = "nuvio:12345678-1234-1234-1234-123456789012";
  char chaveTrunc[80];
  int achouConv = 0, achouLic = 0, achouOk = 0, i;

  trava_esquecer();
  memset(rdPerfis, 0, sizeof rdPerfis);
  rdPerfis[0].indice = 1; rdPerfis[0].primario = 1; snprintf(rdPerfis[0].nome, 64, "Henrique");
  rdPerfis[1].indice = 2; snprintf(rdPerfis[1].nome, 64, "Jerry");
  rdPlayerAberto = 0; rdGetJson[0] = 0; rdNPosts = 0; rdNAvisos = 0;

  travajuntos_iniciar();
  travarede_iniciar();
  // Avanca o arranque sem get inicial
  travarede_passo(100);
  travarede_passo(120);
  rdNPosts = 0; rdNAvisos = 0;

  // 1) Criar trava mista envia perfis + amigos em POST /v1/trava e depois /v1/trava/membros.
  assert(trava_criar_com_amigos("tt7001", "Severance", "", TRAVA_SEPARADOS, 0, pf, 1, amigos, nomes, 1) >= 0);
  travarede_passo(200);
  travarede_passo(220);
  assert(rdNPosts >= 1 && !strcmp(rdPosts[0].url, "https://rec.test/v1/trava"));
  assert(strstr(rdPosts[0].corpo, "nuvio:conta-rd:2") && strstr(rdPosts[0].corpo, "trakt:gustavo"));

  rdNPosts = 0;
  assert(trava_definir_membros_ext("srv_novo_1", NULL, 0, amigos, nomes, 1));
  travarede_passo(300);
  travarede_passo(320);
  assert(rdNPosts >= 1 && !strcmp(rdPosts[0].url, "https://rec.test/v1/trava/membros"));
  assert(strstr(rdPosts[0].corpo, "trakt:gustavo") && !strstr(rdPosts[0].corpo, "nuvio:conta-rd:2"));

  // 2) Receber convite, pedido de licenca (com UUID longo >79 bytes) e licenca concedida do servidor.
  //    Enquanto player_aberto() == 1 NAO emite avisos; ao sair do player, emite e deduplica.
  snprintf(rdGetJson, sizeof rdGetJson,
    "{\"rev\":20,\"travas\":["
    "{\"id\":\"0123456789abcdef0123456789abcdef\",\"serie\":\"tt7002\",\"titulo\":\"Dark\",\"modo\":1,"
    "\"criador\":\"%s\",\"membros\":["
    "{\"pessoa\":\"%s\",\"estado\":1,\"t\":1,\"e\":2,\"em\":10,\"nome\":\"Bia\",\"av\":\"https://x/b.jpg\"},"
    "{\"pessoa\":\"nuvio:conta-rd\",\"estado\":0,\"t\":0,\"e\":0,\"em\":0}]},"
    "{\"id\":\"fedcba9876543210fedcba9876543210\",\"serie\":\"tt7003\",\"titulo\":\"Silo\",\"modo\":1,"
    "\"criador\":\"nuvio:conta-rd\",\"membros\":["
    "{\"pessoa\":\"nuvio:conta-rd\",\"estado\":1,\"t\":1,\"e\":2,\"em\":10},"
    "{\"pessoa\":\"%s\",\"estado\":1,\"t\":1,\"e\":2,\"em\":10,\"nome\":\"Bia\"}],"
    "\"licencas\":["
    "{\"de\":\"%s\",\"ep\":\"T1E4\",\"criado\":1700000000,\"resposta\":-1},"
    "{\"de\":\"nuvio:conta-rd\",\"ep\":\"T1E3\",\"criado\":1700000000,\"resposta\":1}]}"
    "]}",
    uuidAmigo, uuidAmigo, uuidAmigo, uuidAmigo);

  rdPlayerAberto = 1;
  rdNAvisos = 0;
  travarede_rev(20);
  travarede_passo(400);
  travarede_passo(420);
  assert(rdNAvisos == 0);

  rdPlayerAberto = 0;
  travarede_passo(440);
  for (i = 0; i < rdNAvisos; i++) {
    if (!strncmp(rdAvisos[i].chave, "trava-conv:", 11)) { achouConv++; assert(rdAvisos[i].temModal); }
    if (!strncmp(rdAvisos[i].chave, "trava-lic:", 10)) { achouLic++; assert(rdAvisos[i].temModal); }
    if (!strncmp(rdAvisos[i].chave, "trava-lic-ok:", 13)) { achouOk++; assert(rdAvisos[i].tipo == ILHA_OK); }
  }
  assert(achouConv == 1 && achouLic == 1 && achouOk == 1);

  // Deduplicacao: novo travarede_passo nao re-emite nem depois de geracao subir.
  rdNAvisos = 0;
  travarede_passo(460);
  assert(rdNAvisos == 0);

  // 3) travarede_ilha_acao: aceitar convite + responder licenca mesmo com chave truncada aos 79 bytes.
  rdNPosts = 0;
  travarede_ilha_acao("trava-conv:0123456789abcdef0123456789abcdef", 1);
  { char bigChave[128];
    snprintf(bigChave, sizeof bigChave, "trava-lic:fedcba9876543210fedcba9876543210|%s|T1E4", uuidAmigo);
    assert(strlen(bigChave) > 79);
    memcpy(chaveTrunc, bigChave, 79);
    chaveTrunc[79] = 0; }
  assert(strlen(chaveTrunc) == 79);
  travarede_ilha_acao(chaveTrunc, 1);
  travarede_passo(500);
  travarede_passo(520);
  { int viuAceitar = 0, viuResp = 0;
    for (i = 0; i < rdNPosts; i++) {
      if (!strcmp(rdPosts[i].url, "https://rec.test/v1/trava/aceitar")) viuAceitar = 1;
      if (!strcmp(rdPosts[i].url, "https://rec.test/v1/trava/licenca/responder")) {
        assert(strstr(rdPosts[i].corpo, uuidAmigo) && strstr(rdPosts[i].corpo, "\"ep\":\"T1E4\"") &&
               strstr(rdPosts[i].corpo, "\"permitir\":1"));
        viuResp = 1;
      }
    }
    assert(viuAceitar && viuResp); }

  // 4) Pedir licenca, recusar e sair.
  rdNPosts = 0;
  travarede_pedir_licenca("fedcba9876543210fedcba9876543210", 1, 5);
  travarede_sair("0123456789abcdef0123456789abcdef");
  travarede_passo(600);
  travarede_passo(620);
  { int viuPedir = 0, viuSair = 0;
    for (i = 0; i < rdNPosts; i++) {
      if (!strcmp(rdPosts[i].url, "https://rec.test/v1/trava/licenca") &&
          strstr(rdPosts[i].corpo, "\"t\":1,\"e\":5")) viuPedir = 1;
      if (!strcmp(rdPosts[i].url, "https://rec.test/v1/trava/sair")) viuSair = 1;
    }
    assert(viuPedir && viuSair); }

  // 5) Recusar convite e negar licenca pelo botao 2 da Ilha.
  assert(trava_aplicar_servidor(
    "{\"rev\":21,\"travas\":[{\"id\":\"conv2\",\"serie\":\"tt7003\",\"titulo\":\"Severance\","
    "\"modo\":1,\"pin\":0,\"pausada\":0,\"criador\":\"nuvio:bbb\","
    "\"licencas\":[{\"de\":\"nuvio:bbb\",\"ep\":\"T2E1\",\"criado\":1700000000,\"resposta\":-1}],"
    "\"membros\":[{\"pessoa\":\"nuvio:bbb\",\"estado\":1,\"t\":1,\"e\":1,\"nome\":\"Bia\"},"
    "{\"pessoa\":\"nuvio:conta-rd\",\"estado\":0,\"t\":0,\"e\":0}]}]}", 1));
  rdNPosts = 0;
  travarede_ilha_acao("trava-lic:conv2|nuvio:bbb|T2E1", 2);
  travarede_ilha_acao("trava-conv:conv2", 2);
  travarede_passo(700);
  travarede_passo(720);
  { int viuRecusar = 0, viuNegar = 0;
    for (i = 0; i < rdNPosts; i++) {
      if (!strcmp(rdPosts[i].url, "https://rec.test/v1/trava/recusar")) viuRecusar = 1;
      if (!strcmp(rdPosts[i].url, "https://rec.test/v1/trava/licenca/responder") &&
          strstr(rdPosts[i].corpo, "\"permitir\":0")) viuNegar = 1;
    }
    assert(viuRecusar && viuNegar); }

  trava_esquecer();
  puts("travarede amigos e ilha: ok");
}
#endif

int main(void) {
  char tmpl[512];
  char *dir;
  snprintf(tmpl, sizeof tmpl, "%s/nv-trava-XXXXXX", getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp");
  dir = mkdtemp(tmpl);
  assert(dir);
  setenv("NUVIO_DADOS", dir, 1);
  dados_iniciar(dir);
  trava_relogio(relogioFixo);
  unsigned identity = trava_identidade_geracao();
  trava_definir_conta("identity-test");
  assert(trava_identidade_geracao() != identity);
  identity = trava_identidade_geracao();
  trava_definir_perfis(NULL, 0, 2);
  assert(trava_identidade_geracao() != identity);
  identity = trava_identidade_geracao();
  trava_definir_perfis(NULL, 0, 2);
  assert(trava_identidade_geracao() == identity);
  trava_invalidar_autorizacoes();
  assert(trava_identidade_geracao() != identity);
  // Perfis infantis preservam a flag no modelo sem quebrar regras de trava.
  { TravaPerfil tp[3] = {0};
    tp[0].indice = 1; snprintf(tp[0].nome, sizeof tp[0].nome, "Ana"); tp[0].temPin = 1;
    tp[1].indice = 2; snprintf(tp[1].nome, sizeof tp[1].nome, "Beto"); tp[1].temPin = 1;
    tp[2].indice = 3; snprintf(tp[2].nome, sizeof tp[2].nome, "Lia"); tp[2].infantil = 1;
    trava_definir_perfis(tp, 3, 3);
    assert(trava_perfil_indice(3) && trava_perfil_indice(3)->infantil == 1);
    assert(trava_perfil_indice(1) && trava_perfil_indice(1)->infantil == 0);
    trava_definir_perfis(NULL, 0, 1); }

  trava_esquecer();
  regra();
  frases();
  estado();
  amigos_e_contratos();
#ifdef TESTE_TRAVAUI
  ui_testes();
#endif
#ifdef TESTE_TRAVAREDE_AMIGOS
  rede_amigos_testes();
#endif
  printf("trava: tudo ok\n");
  return 0;
}

// Escala da tela (gfx.c): neste teste a interface fica em 100%.
float gfx_escala_txt(void) { return 1.0f; }
float gfx_escala_txt_entrar(void) { return 1.0f; }
