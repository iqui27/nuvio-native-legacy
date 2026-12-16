// Ver pessoas.h. Uma ilha (o material de plrui.h), sete paginas.
//
// O MODELO: a pagina diz QUE linhas existem (montar()), o desenho pinta cada
// TIPO de linha de um jeito so e o OK despacha pelo codigo da linha. Nada aqui
// guarda dado de terceiro alem do que recomenda.c entrega por copia — e nada
// aqui chega perto da rede.
//
// O REDESENHO DE 06/10/2026 (dono: "a UX ta pessima", tem de mostrar o NOME e o
// APELIDO, e o criador do app com um selo). O que mudou e por que:
//  - A PESSOA E UMA LINHA COM ACAO. Antes a lista so abria o cartao, e o
//    "Pedir amizade" morava um OK e uma pagina adiante; agora cada linha tem a
//    sua UNICA acao a direita (Adicionar / Aceitar) e o estado quando nao ha o
//    que fazer (Pedido enviado / Amigos). O cartao continua a um ← de distancia.
//  - O OK SEMPRE RESPONDE NA PROPRIA LINHA: a pilula vira "Enviando…" com o
//    anel, depois "Pedido enviado" aceso no acento; falha vira "Tentar de novo"
//    ali mesmo, com a frase do erro no rodape.
//  - A BUSCA E UM CAMPO, nao um item de menu, e os pedidos que chegaram ficam
//    no topo da primeira pagina (eram um numero entre parenteses).
//  - CARREGANDO, VAZIO E ERRO SAO ESTADOS DA PAGINA (esqueleto, ou icone +
//    frase + o que fazer), e nao uma linha de rodape que some em 4 s.
#include "pessoas.h"
#include "recomenda.h"
#include "recenviar.h"
#include "teclado.h"
#include "gfx.h"
#include "text.h"
#include "anim.h"
#include "layout.h"
#include "ajustes.h"
#include "idioma.h"
#include "tex_cache.h"
#include "botoes.h"
#include "badges.h"
#include "plrui.h"
#define NV_ESCALA_TELA_ATIVA   // mede pela tela do fator ativo (escala.h)
#include "escala.h"
#include "ponteiro.h"
#include "rolagemtoque.h"
#include "movimento.h"
#include "revela.h"
#include "telefoneui.h"
#include <stdio.h>
#include <string.h>

#define PE_W         1096.0f   // mantido para testes; coluna de resultados = 1000 em x 72
#define PE_PAD         48.0f
#define PE_INTERNO    952.0f   // texto/conteudo na coluna esquerda (x=96..1048, placa 72..1072 = 1000 px)
#define PE_RAIO        36.0f
#define PE_MARGEM      64.0f
#define PE_RODAPE      36.0f   // aviso no rodape dentro de y <= 1032
#define PE_MAXL        64      // comunidade: REC_COMUNIDADE_MAX + secoes e acoes
#define PE_RECUO       24.0f   // placa de foco 1000 px: [96-24 .. 96+952+24] = [72 .. 1072]
#define PE_H_PESSOA    96.0f
#define PE_H_NAV       80.0f
#define PE_H_BUSCA     64.0f   // campo 720x64, raio 32
#define PE_BUSCA_W    720.0f
#define PE_H_SECAO     54.0f
#define PE_H_VAZIO    236.0f
#define PE_GAP          6.0f
#define PE_AV          60.0f
#define PE_AV_CARTAO  128.0f
#define PE_SW_W        64.0f
#define PE_SW_H        34.0f
#define PE_FEITO_MS  2600u     // quanto o "acabou de dar certo" fica aceso

// Geometria full-bleed 2.1 (gQn4N, 1920x1080):
#define PE_SAFE_X      96.0f
#define PE_TIT_Y       62.0f
#define PE_ABAS_Y     136.0f
#define PE_CORPO_Y    232.0f
#define PE_LISTA_Y    328.0f   // abaixo do campo de busca (232 + 64 + 32)
#define PE_LIM_Y     1004.0f   // rodape acima de y 1032
#define PE_PREV_X    1120.0f   // cartao de previa a direita: 704 px, raio 36, pad 40
#define PE_PREV_Y     232.0f
#define PE_PREV_W     704.0f
#define PE_PREV_H     592.0f
#define PE_PREV_PAD    40.0f

enum { ABA_BUSCA = 0, ABA_CODIGO, ABA_COMUNIDADE, ABA_GOSTO, ABA_PERFIL, ABA_PEDIDOS, ABA_BLOQ, ABA_N };

static int pagina;

enum { PG_MENU = 0, PG_LISTA, PG_CARTAO, PG_PEDIDOS, PG_BLOQ, PG_PERFIL, PG_GEN };

// O que cada linha faz ao OK.
enum { A_NADA = 0,
       A_BUSCAR, A_GOSTO, A_PEDIDOS, A_PERFIL, A_BLOQUEADOS,
       A_COMUNIDADE, A_MAIS, A_CODIGO,           // a lista da comunidade e "Ver mais"
       A_PESSOA,                       // abre o cartao de quem esta na linha
       A_PEDIR, A_CANCELAR, A_ACEITAR, A_RECUSAR, A_BLOQUEAR, A_DESBLOQ,
       A_P_PESQ, A_P_APELIDO, A_P_BIO, A_P_GEN, A_P_FOTO, A_P_REC, A_P_ATIV,
       A_P_APAGAR,
       A_GEN,                          // alterna o genero de indice `n`
       A_REPETIR };                    // refaz a ultima busca/lista que falhou

// Como a linha e desenhada. So T_BUSCA, T_PESSOA e T_NAV recebem foco.
enum { T_NAV = 0, T_BUSCA, T_PESSOA, T_SECAO, T_VAZIO, T_ESQ };

typedef struct {
  int  tipo, acao, n;
  char rot[96];
  char sub[160];
  const char *icone;       // T_NAV/T_VAZIO: nome de art/icones; NULL = sem
  int  sw;                 // -1 sem interruptor; 0/1
  int  perigo;             // 1 = rotulo no tom de alerta (bloquear, apagar)
  RecPessoa p;             // T_PESSOA (e o disco de T_NAV com temPessoa)
  int  temPessoa;
  char pub[16];            // alvo de A_DESBLOQ
  char dica[8];            // T_PESSOA: "#abcd" quando outra linha tem o mesmo nome
} Linha;

static int   aberto, foco, coluna = 1;   // coluna 1 = a pilula de acao da linha
static int   abaAtiva, naBarraAbas;
static float abaPos, abaFocoAnim;
static float anim, rolagem, rolagemAlvo, rolagemV, entradaItens;
#ifdef NV_TOUCH_UI
static ToqueRolagem toque;
static void toqueRetomar(void);
static int toqueRolar(const PonteiroRolagem *e) {
  if (!aberto || teclado_aberto()) return 0;
  int r = toquerol_evento(&toque, e);
  if (r) rolagemAlvo = rolagem;
  return r;
}
#endif
static Linha linhas[PE_MAXL];
static float linhaY[PE_MAXL];            // topo de cada linha dentro da lista
static float conteudoH;
static int   nL;
static float focoAnim[PE_MAXL], colAnim[PE_MAXL];
static float formaV;
static char  aviso[220];
static int   avisoErro;
static Uint32 avisoAte;
static Uint32 quadroAgora;   // o relogio do QUADRO (pessoas_desenhar): spinners nao leem SDL_GetTicks no desenho
static int   opAtual;             // A_* em andamento na rede, ou 0
static char  acaoPub[16];         // de quem e a acao em andamento/que falhou
static int   acaoFalhou;          // 1 = a ultima acao em acaoPub falhou
static char  feitoPub[16];        // quem acabou de mudar (a pilula acende)
static Uint32 feitoAte;
static int   confirmando = -1;    // indice de linha esperando o segundo OK
static RecPerfil rasc;            // rascunho de "Meu perfil"
static int   rascVivo;
static char  cartaoPub[16];
static int   voltaPara = -1;      // pagina de onde o cartao veio
static int   tecladoPara;         // 0 nada, A_BUSCAR, A_P_APELIDO, A_P_BIO
static int   focoVolta = -1;      // linha da lista de onde o cartao foi aberto
// A LISTA TEM ESTADO PROPRIO: a origem que foi pedida (1 busca, 2 gosto, 3
// comunidade), se ainda esta vindo e se falhou — os achados de recomenda.c sao
// os da ULTIMA resposta boa, e mostrar os velhos enquanto os novos nao chegam
// leria como "a busca deu isto".
static int   listaOrigem, listaCarregando, listaErro;
static char  ultimaBusca[32];

static const char *ALFA_TEXTO = "abcdefghijklmnopqrstuvwxyz0123456789-";

static int teclaOk(SDL_Keycode k) {
  return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE;
}

int pessoas_aberto(void) { return aberto; }

static void dizer(const char *s, Uint32 agora, unsigned ms) {
  snprintf(aviso, sizeof aviso, "%s", s);
  avisoErro = 0;
  avisoAte = ms ? agora + ms : 0;
}
// O erro fica mais: e ele que diz o que fazer.
static void dizerErro(const char *s, Uint32 agora) {
  dizer(s, agora, 7000);
  avisoErro = 1;
}

static void carregarRascunho(void) {
  RecPerfil p;
  recomenda_perfil(&p);
  // Publicado: a verdade e a do aparelho. Nao publicado: o rascunho de memoria
  // (o que ela digitou e ainda nao ligou) so perde o que o aparelho ja zerou.
  if (p.publicado || !rascVivo) rasc = p;
  else rasc.ativ = p.ativ;
  rascVivo = 1;
}

static int abaSincronizada(void) {
  if (pagina == PG_LISTA) {
    if (listaOrigem == 3) return ABA_COMUNIDADE;
    if (listaOrigem == 2) return ABA_GOSTO;
    return ABA_BUSCA;
  }
  if (pagina == PG_PERFIL || pagina == PG_GEN) return ABA_PERFIL;
  if (pagina == PG_PEDIDOS) return ABA_PEDIDOS;
  if (pagina == PG_BLOQ) return ABA_BLOQ;
  if (pagina == PG_CARTAO) return abaAtiva;
  return abaAtiva == ABA_CODIGO ? ABA_CODIGO : ABA_BUSCA;
}

static void irPara(int pg) {
  pagina = pg;
  foco = 0; coluna = 1;
  rolagem = rolagemAlvo = rolagemV = entradaItens = 0.0f;
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toque);
#endif
  confirmando = -1;
  memset(focoAnim, 0, sizeof focoAnim);
  memset(colAnim, 0, sizeof colAnim);
  abaAtiva = abaSincronizada();
}

static void abrirComum(void) {
  aberto = 1;
  aviso[0] = 0; avisoAte = 0; avisoErro = 0;
  opAtual = 0; confirmando = -1; voltaPara = -1; tecladoPara = 0;
  acaoPub[0] = 0; acaoFalhou = 0; feitoPub[0] = 0;
  listaOrigem = 0; listaCarregando = 0; listaErro = 0;
  abaAtiva = ABA_BUSCA; naBarraAbas = 0; abaPos = 0.0f; abaFocoAnim = 0.0f;
  recomenda_soc_limpar();
  // O ciclo pedido aqui tambem rele os pedidos de amizade: e assim que eles
  // aparecem no topo da primeira pagina sem a pessoa entrar em "Pedidos".
  recomenda_pedir_agora();
  carregarRascunho();
}

int pessoas_abrir(void) {
  if (!recomenda_ativo()) return 0;
  abrirComum();
  irPara(PG_MENU);
  abaAtiva = ABA_BUSCA;
  abaPos = (float)ABA_BUSCA;
  return 1;
}

int pessoas_abrir_perfil(void) {
  if (!recomenda_ativo()) return 0;
  abrirComum();
  irPara(PG_PERFIL);
  abaAtiva = ABA_PERFIL;
  abaPos = (float)ABA_PERFIL;
  return 1;
}

// --- rascunho e publicacao -----------------------------------------------------

// Publicado, cada mudanca vai ao servidor na hora; nao publicado, so muda o
// rascunho. `ativ = -1` diz a recomenda_perfil_publicar "nao mexa no nivel".
static void aplicarRascunho(void) {
  if (!rasc.publicado) return;
  { RecPerfil p = rasc;
    p.ativ = -1;
    if (!recomenda_perfil_publicar(&p)) rasc.publicado = 0; }
}

int pessoas_definir_pesquisavel(int ligado) {
  if (!recomenda_ativo()) return 0;
  carregarRascunho();
  if (!ligado) {
    recomenda_perfil_despublicar();
    rasc.publicado = 0;
    return 1;
  }
  if (strlen(rasc.apelido) < 2) {
    // SEM APELIDO NAO LIGA: e o unico nome que estranhos veem, e a pessoa tem de
    // escolhe-lo. O caminho e abrir "Meu perfil" e pedir.
    pessoas_abrir_perfil();
    tecladoPara = A_P_APELIDO;
    teclado_abrir_com("Apelido",
                      "Como as pessoas vão te achar. Use - entre as palavras.",
                      REC_APELIDO_MAX, ALFA_TEXTO, NULL);
    return 0;
  }
  rasc.publicado = 1;
  { RecPerfil p = rasc; p.ativ = -1;
    if (!recomenda_perfil_publicar(&p)) { rasc.publicado = 0; return 0; } }
  return 1;
}

// --- linhas de cada pagina --------------------------------------------------------

static Linha *nova(int tipo, int acao, const char *rot) {
  Linha *l;
  if (nL >= PE_MAXL) return NULL;
  l = &linhas[nL++];
  memset(l, 0, sizeof *l);
  l->tipo = tipo; l->acao = acao; l->sw = -1;
  snprintf(l->rot, sizeof l->rot, "%s", rot ? rot : "");
  return l;
}
static Linha *navL(int acao, const char *icone, const char *rot, const char *sub) {
  Linha *l = nova(T_NAV, acao, rot);
  if (l) { l->icone = icone; snprintf(l->sub, sizeof l->sub, "%s", sub ? i18n(sub) : ""); }
  return l;
}
static void secao(const char *rot, int n) {
  Linha *l = nova(T_SECAO, A_NADA, rot);
  if (l) l->n = n;
}
static void vazio(const char *icone, const char *titulo, const char *texto) {
  Linha *l = nova(T_VAZIO, A_NADA, titulo);
  if (l) { l->icone = icone; snprintf(l->sub, sizeof l->sub, "%s", i18n(texto)); }
}

// A frase de CONTEXTO da pessoa, depois do @apelido: o que ajuda a reconhecer
// alguem que nao se conhece pelo nome. A relacao NAO entra aqui — ela e a
// pilula da direita, e dize-la duas vezes era o que deixava a linha confusa.
static void contexto(char *dst, size_t tam, const RecPessoa *p) {
  // "Gosto parecido": o servidor diz POR QUE sugeriu (p->motivo). Servidor
  // antigo nao manda o campo e cai nas regras de baixo, como sempre.
  if (p->motivo == REC_MOTIVO_GENEROS && p->motivoGeneros) {
    char gs[96] = "";
    int i, k = 0, n = 0;
    for (i = 0; i < REC_GENEROS_N && n < 3; i++) {
      if (!(p->motivoGeneros & (1u << i))) continue;
      k += snprintf(gs + k, sizeof gs - (size_t)k, "%s%s", n ? ", " : "", i18n(rec_genero_rotulo(i)));
      n++;
    }
    snprintf(dst, tam, i18n("Também gosta de %s"), gs);
    return;
  }
  if (p->motivo == REC_MOTIVO_ATIVOS && !p->emComum) {
    snprintf(dst, tam, "%s", i18n("Perfil ativo na comunidade"));
    return;
  }
  if (p->emComum > 0) snprintf(dst, tam, i18n("%d títulos em comum"), p->emComum);
  else if (p->vendo[0]) snprintf(dst, tam, i18n("Assistiu recentemente: %s"), p->vendo);
  else snprintf(dst, tam, "%s", p->bio);
}

static void pessoaL(const RecPessoa *p) {
  Linha *l = nova(T_PESSOA, A_PESSOA, "");
  if (!l) return;
  l->temPessoa = 1; l->p = *p;
}

static const char *rotuloAtiv(int n) {
  return n == 2 ? "O que assisti e o que estou assistindo"
       : n == 1 ? "O que assisti" : "Desligada";
}

static const char *tituloLista(int origem) {
  return origem == 3 ? "Comunidade Nuvio Native" : origem == 2 ? "Gosto parecido" : "Resultados da busca";
}

static void marcarHomonimos(void);
static void montar(void) {
  int i, np = recomenda_n_pedidos();
  char b[160];
  nL = 0;
  if (pagina == PG_MENU) {
    if (abaAtiva == ABA_CODIGO) {
      const char *cod = recomenda_meu_codigo();
      Linha *l = navL(A_CODIGO, "aj_user-plus", "Adicionar por código", NULL);
      if (l) {
        if (cod[0]) snprintf(l->sub, sizeof l->sub, i18n("O seu código é %s"), cod);
        else snprintf(l->sub, sizeof l->sub, "%s", i18n("Digite o código de um amigo"));
      }
    } else {
      int nAch = recomenda_n_achados();
      int nSug = recomenda_n_sugestoes();
      nova(T_BUSCA, A_BUSCAR, ultimaBusca);
      if (nAch > 0) {
        for (i = 0; i < nAch; i++) { RecPessoa p; if (recomenda_achado(i, &p)) pessoaL(&p); }
      } else if (np > 0) {
        for (i = 0; i < np && i < 6; i++) { RecPessoa p; if (recomenda_pedido(i, &p)) pessoaL(&p); }
      } else if (nSug > 0) {
        for (i = 0; i < nSug && i < 8; i++) {
          RecSugestao s;
          if (recomenda_sugestao(i, &s)) {
            RecPessoa p;
            memset(&p, 0, sizeof p);
            snprintf(p.pub, sizeof p.pub, "%s", s.id);
            snprintf(p.nome, sizeof p.nome, "%s", s.nome);
            snprintf(p.avatar, sizeof p.avatar, "%s", s.avatar);
            snprintf(p.selo, sizeof p.selo, "%s", s.selo);
            rec_sugestao_origem(p.bio, sizeof p.bio, &s);
            pessoaL(&p);
          }
        }
      } else {
        RecContato cts[8];
        int nc = recomenda_contatos(cts, 8);
        if (nc > 0) {
          for (i = 0; i < nc; i++) {
            RecPessoa p;
            memset(&p, 0, sizeof p);
            snprintf(p.pub, sizeof p.pub, "%s", cts[i].id);
            snprintf(p.nome, sizeof p.nome, "%s", cts[i].nome);
            snprintf(p.apelido, sizeof p.apelido, "%s", cts[i].apelido);
            snprintf(p.avatar, sizeof p.avatar, "%s", cts[i].avatar);
            snprintf(p.selo, sizeof p.selo, "%s", cts[i].selo);
            snprintf(p.relacao, sizeof p.relacao, "amigo");
            pessoaL(&p);
          }
        } else {
          vazio("aj_search", "Adicionar pessoas",
                "Busque pelo nome ou @apelido, ou digite o código de 6 letras de um amigo.");
        }
      }
    }
  } else if (pagina == PG_LISTA) {
    int n = recomenda_n_achados();
    if (listaOrigem == 1) nova(T_BUSCA, A_BUSCAR, ultimaBusca);
    if (listaCarregando) {
      for (i = 0; i < 4; i++) nova(T_ESQ, A_NADA, "");
    } else if (listaErro) {
      vazio("aj_wifi-off", "Não deu para carregar", "Confira a internet da TV e tente de novo.");
      navL(A_REPETIR, "aj_rotate-cw", "Tentar de novo", NULL);
    } else if (n == 0) {
      if (listaOrigem == 1) {
        snprintf(b, sizeof b, i18n("Ninguém encontrado para \xe2\x80\x9c%s\xe2\x80\x9d"), ultimaBusca);
        vazio("aj_search", b, "Confira o apelido ou peça o código de 6 letras. Só aparece quem ligou o Perfil pesquisável.");
      } else if (listaOrigem == 3 && recomenda_comunidade_fechada()) {
        vazio("aj_eye-off", "Ligue seu perfil para ver a comunidade",
              "Quem não aparece não vê os outros. Ligue em Meu perfil.");
        navL(A_PERFIL, "aj_user-round", "Abrir Meu perfil", NULL);
      } else if (listaOrigem == 2) {
        if (!recomenda_pesquisavel()) {
          vazio("aj_eye-off", "Ligue seu perfil para ver quem tem gosto parecido",
                "Quem não aparece não vê os outros. Ligue em Meu perfil.");
        } else {
          vazio("aj_sparkles", "Ninguém com gosto parecido por enquanto",
                "Assista e marque títulos, ou escolha gêneros em Meu perfil.");
        }
        navL(A_PERFIL, "aj_user-round", "Abrir Meu perfil", NULL);
      } else vazio("aj_users", "Ninguém na comunidade por enquanto", "Volte mais tarde.");
    } else {
      for (i = 0; i < n; i++) { RecPessoa p; if (recomenda_achado(i, &p)) pessoaL(&p); }
      if (listaOrigem == 3 && recomenda_comunidade_mais())
        navL(A_MAIS, opAtual == A_MAIS ? NULL : "aj_chevrons-down",
             opAtual == A_MAIS ? "Carregando…" : "Ver mais pessoas", NULL);
    }
  } else if (pagina == PG_PEDIDOS) {
    if (np == 0 && opAtual == A_PEDIDOS) for (i = 0; i < 2; i++) nova(T_ESQ, A_NADA, "");
    else if (np == 0) vazio("aj_inbox", "Nenhum pedido por enquanto",
                            "Quando alguém pedir sua amizade, aparece aqui e no topo de Encontrar pessoas.");
    for (i = 0; i < np; i++) { RecPessoa p; if (recomenda_pedido(i, &p)) pessoaL(&p); }
  } else if (pagina == PG_BLOQ) {
    int n = recomenda_n_bloqueados();
    if (n == 0 && opAtual == A_BLOQUEADOS) for (i = 0; i < 2; i++) nova(T_ESQ, A_NADA, "");
    else if (n == 0) vazio("aj_shield", "Você não bloqueou ninguém",
                           "Quem você bloquear não te acha, não vê seu perfil e não te pede amizade.");
    for (i = 0; i < n; i++) {
      char pub[16], nome[64];
      if (!recomenda_bloqueado(i, pub, sizeof pub, nome, sizeof nome)) continue;
      { Linha *l = nova(T_NAV, A_DESBLOQ, !nome[0] || rec_nome_reserva(nome) ? i18n("Sem nome") : nome);
        if (!l) break;
        snprintf(l->pub, sizeof l->pub, "%s", pub);
        l->temPessoa = 1;
        snprintf(l->sub, sizeof l->sub, "%s", confirmando == nL - 1 ? i18n("OK de novo para desbloquear")
                                                                   : i18n("OK desbloqueia")); }
    }
  } else if (pagina == PG_CARTAO) {
    RecPessoa c;
    if (recomenda_cartao(&c)) {
      if (!strcmp(c.relacao, "recebido")) {
        navL(A_ACEITAR, "aj_check", "Aceitar pedido", NULL);
        navL(A_RECUSAR, "aj_x", "Recusar pedido", "A pessoa não é avisada.");
      } else if (!strcmp(c.relacao, "enviado"))
        navL(A_CANCELAR, "aj_x", "Cancelar pedido", "Esperando a pessoa aceitar.");
      else if (strcmp(c.relacao, "amigo")) navL(A_PEDIR, "aj_user-plus", "Pedir amizade", NULL);
      { Linha *l = navL(A_BLOQUEAR, "aj_shield", confirmando >= 0 ? "Bloquear? OK confirma" : "Bloquear",
                        confirmando >= 0 ? NULL : "Desfaz a amizade e some da lista dela.");
        if (l) l->perigo = 1; }
    }
  } else if (pagina == PG_PERFIL) {
    Linha *l;
    l = navL(A_P_PESQ, "aj_search", "Perfil pesquisável",
             rasc.publicado ? "Pessoas te acham pelo apelido." : "Ninguém te acha pelo apelido.");
    if (l) l->sw = rasc.publicado ? 1 : 0;
    l = navL(A_P_APELIDO, "aj_type", "Apelido", NULL);
    if (l) { if (rasc.apelido[0]) snprintf(l->sub, sizeof l->sub, "@%s", rasc.apelido);
             else snprintf(l->sub, sizeof l->sub, "%s", i18n("Escolha como te acharão")); }
    l = navL(A_P_BIO, "aj_quote", "Bio curta", NULL);
    if (l) snprintf(l->sub, sizeof l->sub, "%s", rasc.bio[0] ? rasc.bio : i18n("Opcional"));
    l = navL(A_P_GEN, "aj_clapperboard", "Gêneros favoritos", NULL);
    if (l) {
      int k, n = 0;
      for (k = 0; k < REC_GENEROS_N; k++) if (rasc.generos & (1u << k)) n++;
      if (n) snprintf(l->sub, sizeof l->sub, i18n("%d escolhidos"), n);
      else snprintf(l->sub, sizeof l->sub, "%s", i18n("Opcional"));
    }
    l = navL(A_P_FOTO, "aj_image", "Mostrar minha foto", NULL); if (l) l->sw = rasc.foto ? 1 : 0;
    l = navL(A_P_REC, "aj_eye", "Mostrar o que assisti recentemente", NULL); if (l) l->sw = rasc.recentes ? 1 : 0;
    navL(A_P_ATIV, "aj_activity", "Atividade para amigos", rotuloAtiv(rasc.ativ));
    l = navL(A_P_APAGAR, "aj_delete", confirmando >= 0 ? "Apagar tudo? OK confirma" : "Apagar meus dados sociais", NULL);
    if (l) l->perigo = 1;
  } else if (pagina == PG_GEN) {
    for (i = 0; i < REC_GENEROS_N; i++) {
      Linha *l = navL(A_GEN, NULL, rec_genero_rotulo(i), NULL);
      if (l) { l->n = i; l->sw = (rasc.generos & (1u << i)) ? 1 : 0; }
    }
  }
  marcarHomonimos();
}

// HOMONIMOS (#202). O servidor ja junta as copias da MESMA pessoa; o que sobra
// com o mesmo nome na lista sao pessoas diferentes (dois perfis da casa que
// escolheram o mesmo apelido, ou alguem no Trakt e outra na conta Nuvio). Sem
// pista as duas linhas eram identicas. A pista e o comeco do handle publico:
// ele ja e o que estranhos recebem, nao diz conta, nome nem e-mail, e e
// sorteado de novo quando a pessoa despublica. So aparece quando ha colisao.
static void marcarHomonimos(void) {
  int i, j;
  char a[80], b[80];
  for (i = 0; i < nL; i++) linhas[i].dica[0] = 0;
  for (i = 0; i < nL; i++) {
    if (linhas[i].tipo != T_PESSOA || !linhas[i].p.pub[0]) continue;
    rec_identidade(linhas[i].p.nome, linhas[i].p.apelido, a, sizeof a, NULL, 0);
    for (j = 0; j < nL; j++) {
      if (j == i || linhas[j].tipo != T_PESSOA || !strcmp(linhas[i].p.pub, linhas[j].p.pub)) continue;
      rec_identidade(linhas[j].p.nome, linhas[j].p.apelido, b, sizeof b, NULL, 0);
      if (!SDL_strcasecmp(a, b)) {
        snprintf(linhas[i].dica, sizeof linhas[i].dica, "#%.4s", linhas[i].p.pub);
        break;
      }
    }
  }
}

static int focavel(int i) {
  return i >= 0 && i < nL && (linhas[i].tipo == T_NAV || linhas[i].tipo == T_BUSCA ||
                              linhas[i].tipo == T_PESSOA);
}
// Primeira linha focavel a partir de `i` andando `passo`; -1 se nao ha.
static int proxFocavel(int i, int passo) {
  for (; i >= 0 && i < nL; i += passo) if (focavel(i)) return i;
  return -1;
}
static void acertarFoco(void) {
  if (focavel(foco)) return;
  { int f = proxFocavel(foco < nL ? foco : nL - 1, -1);
    if (f < 0) f = proxFocavel(0, 1);
    foco = f < 0 ? 0 : f; }
}

// --- a acao da linha de uma pessoa ---------------------------------------------------

// A UNICA ACAO que a linha oferece, pela relacao: Adicionar (sem relacao) ou
// Aceitar (ela me pediu). "Pedido enviado" e "Amigos" sao estado, nao acao: o
// OK nessas linhas abre o cartao, que e onde cancelar e bloquear moram.
static int acaoDaPessoa(const RecPessoa *p) {
  if (!strcmp(p->relacao, "recebido")) return A_ACEITAR;
  if (!p->relacao[0]) return A_PEDIR;
  return A_NADA;
}
static int temColunaAcao(int i) {
  return i >= 0 && i < nL && linhas[i].tipo == T_PESSOA && acaoDaPessoa(&linhas[i].p) != A_NADA;
}

// PONTEIRO (#99): foco pelas MESMAS variaveis das setas — `foco` (a linha) e,
// numa pessoa com acao, `coluna` (b: 1 = a pilula, 0 = a pessoa). O OK do
// clique segue por pessoas_evento (aplicar). Idempotente; com o teclado
// aberto nao mexe em nada (ele e camada propria).
static int   pnRegistrar;          // a ilha assentada: vale registrar alvos
static float pnTopo, pnBase;       // a janela da lista (recorte vertical)
static void pedirLista(int origem, Uint32 agora);

static void trocarAba(int novaAba, Uint32 agora) {
  if (novaAba < 0) novaAba = 0;
  if (novaAba >= ABA_N) novaAba = ABA_N - 1;
  abaAtiva = novaAba;
  confirmando = -1;
  aviso[0] = 0;
  if (novaAba == ABA_BUSCA) {
    if (ultimaBusca[0]) {
      // Os achados sao compartilhados pelas abas. Reusar a lista so quando ela
      // ainda e a resposta desta busca; depois de Comunidade/Gosto, pedir de
      // novo em vez de rotular outra lista com o termo salvo.
      if (listaOrigem == 1 && !listaErro &&
          (listaCarregando || recomenda_achados_origem() == 1)) {
        listaOrigem = 1;
        irPara(PG_LISTA);
      } else pedirLista(1, agora);
    }
    else { irPara(PG_MENU); abaAtiva = ABA_BUSCA; }
  } else if (novaAba == ABA_CODIGO) {
    abaAtiva = ABA_CODIGO;
    irPara(PG_MENU);
    abaAtiva = ABA_CODIGO;
  } else if (novaAba == ABA_COMUNIDADE) {
    if (!recomenda_pesquisavel()) {
      irPara(PG_LISTA); listaOrigem = 3; listaCarregando = 0; listaErro = 0;
      abaAtiva = ABA_COMUNIDADE;
    } else {
      pedirLista(3, agora);
      abaAtiva = ABA_COMUNIDADE;
    }
  } else if (novaAba == ABA_GOSTO) {
    if (!recomenda_pesquisavel()) {
      irPara(PG_LISTA); listaOrigem = 2; listaCarregando = 0; listaErro = 0;
      abaAtiva = ABA_GOSTO;
    } else {
      pedirLista(2, agora);
      abaAtiva = ABA_GOSTO;
    }
  } else if (novaAba == ABA_PERFIL) {
    carregarRascunho();
    irPara(PG_PERFIL);
    abaAtiva = ABA_PERFIL;
  } else if (novaAba == ABA_PEDIDOS) {
    irPara(PG_PEDIDOS);
    abaAtiva = ABA_PEDIDOS;
    if (recomenda_listar_pedidos()) opAtual = A_PEDIDOS;
  } else if (novaAba == ABA_BLOQ) {
    irPara(PG_BLOQ);
    abaAtiva = ABA_BLOQ;
    if (recomenda_listar_bloqueados()) opAtual = A_BLOQUEADOS;
  }
}

static void ponteiroAbaFoco(int aba, int b) {
  (void)b;
  if (!aberto || teclado_aberto() || aba < 0 || aba >= ABA_N) return;
  naBarraAbas = 1;
  if (aba != abaAtiva) trocarAba(aba, SDL_GetTicks());
}

static void ponteiroAbaAtivar(int aba, int b) {
  (void)b;
  if (!aberto || teclado_aberto() || aba < 0 || aba >= ABA_N) return;
  if (aba != abaAtiva) trocarAba(aba, SDL_GetTicks());
  naBarraAbas = 0;
  montar();
  acertarFoco();
}

static void ponteiroLinha(int i, int col) {
  int temCol;
  if (!aberto || teclado_aberto() || !focavel(i)) return;
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toque);
#endif
  naBarraAbas = 0;
  temCol = temColunaAcao(i);
  if (foco == i && (!temCol || coluna == col)) return;
  foco = i; confirmando = -1;
  if (temCol) coluna = col;
}
int pessoas_teste_foco(int *col) { if (col) *col = coluna; return foco; }

// --- acao ---------------------------------------------------------------------------

static void abrirTeclado(int alvo) {
  tecladoPara = alvo;
  if (alvo == A_BUSCAR)
    teclado_abrir_com("Buscar pessoas",
                      "Apelido (3 letras ou mais) ou o código de 6 letras.",
                      24, ALFA_TEXTO, NULL);
  else if (alvo == A_P_APELIDO)
    teclado_abrir_com("Apelido", "Como as pessoas vão te achar. Use - entre as palavras.",
                      REC_APELIDO_MAX, ALFA_TEXTO, rasc.apelido[0] ? rasc.apelido : NULL);
  else
    teclado_abrir_com("Bio curta", "Uma frase sobre você. Sem e-mail nem link.",
                      REC_BIO_MAX, ALFA_TEXTO, rasc.bio[0] ? rasc.bio : NULL);
}

// Pede uma lista e ja vai para ela, com o esqueleto: a resposta chega na
// pagina certa, e o OK nunca fica parecendo sem efeito.
static void pedirLista(int origem, Uint32 agora) {
  int ok = origem == 1 ? recomenda_buscar(ultimaBusca)
         : origem == 2 ? recomenda_sugeridos_gosto() : recomenda_comunidade(0);
  if (!ok) {
    if (origem == 1 && recomenda_soc_estado() == REC_SOC_CURTA) {
      recomenda_soc_limpar();
      dizerErro(i18n("Digite pelo menos 3 letras."), agora);
    } else dizer(i18n("Aguarde..."), agora, 2500);
    return;
  }
  opAtual = origem == 1 ? A_BUSCAR : origem == 2 ? A_GOSTO : A_COMUNIDADE;
  irPara(PG_LISTA);
  listaOrigem = origem; listaCarregando = 1; listaErro = 0;
  aviso[0] = 0;
}

static void acaoPessoa(const RecPessoa *p, int acao, Uint32 agora) {
  int ok = 0;
  if (opAtual) { dizer(i18n("Aguarde..."), agora, 2000); return; }
  if (acao == A_PEDIR) ok = recomenda_pedir_amizade(p->pub);
  else if (acao == A_ACEITAR) ok = recomenda_aceitar(p->pub);
  if (!ok) return;
  opAtual = acao;
  snprintf(acaoPub, sizeof acaoPub, "%s", p->pub);
  acaoFalhou = 0;
  aviso[0] = 0;
}

static void aplicar(void) {
  Linha *l;
  Uint32 agora = SDL_GetTicks();
  RecPessoa c;
  if (foco < 0 || foco >= nL || !focavel(foco)) return;
  l = &linhas[foco];
  if (l->tipo == T_PESSOA && coluna == 1 && temColunaAcao(foco)) {
    acaoPessoa(&l->p, acaoDaPessoa(&l->p), agora);
    return;
  }
  switch (l->acao) {
    case A_BUSCAR: abrirTeclado(A_BUSCAR); return;
    case A_REPETIR: pedirLista(listaOrigem ? listaOrigem : 1, agora); return;
    case A_COMUNIDADE:
    case A_GOSTO:
      // RECIPROCO (e o servidor confere de novo): quem nao se mostra nao ganha
      // uma janela para ver os outros. O OK leva a quem resolve: Meu perfil.
      if (!recomenda_pesquisavel()) {
        carregarRascunho(); irPara(PG_PERFIL);
        dizer(i18n("Ligue o Perfil pesquisável em Meu perfil para ver a comunidade."), agora, 5000);
        return;
      }
      pedirLista(l->acao == A_GOSTO ? 2 : 3, agora);
      return;
    case A_MAIS:
      if (opAtual) return;
      if (recomenda_comunidade(recomenda_comunidade_pagina() + 1)) opAtual = A_MAIS;
      return;
    case A_PEDIDOS:
      irPara(PG_PEDIDOS);
      if (recomenda_listar_pedidos()) opAtual = A_PEDIDOS;
      return;
    case A_PERFIL: carregarRascunho(); irPara(PG_PERFIL); return;
    case A_CODIGO:
      // A folha do codigo e outra modal: esta se fecha antes de abri-la.
      aberto = 0;
      recenviar_abrir_amigos();
      return;
    case A_BLOQUEADOS:
      irPara(PG_BLOQ);
      if (recomenda_listar_bloqueados()) opAtual = A_BLOQUEADOS;
      return;
    case A_PESSOA:
      if (!l->temPessoa || opAtual) return;
      voltaPara = pagina;
      focoVolta = foco;
      snprintf(cartaoPub, sizeof cartaoPub, "%s", l->p.pub);
      if (recomenda_ver_perfil(cartaoPub)) { opAtual = A_PESSOA; dizer(i18n("Abrindo..."), agora, 0); }
      return;
    case A_PEDIR:
      if (recomenda_pedir_amizade(cartaoPub)) { opAtual = A_PEDIR; snprintf(acaoPub, sizeof acaoPub, "%s", cartaoPub);
                                               dizer(i18n("Enviando pedido..."), agora, 0); }
      return;
    case A_CANCELAR:
      if (recomenda_cancelar_pedido(cartaoPub)) opAtual = A_CANCELAR;
      return;
    case A_ACEITAR:
      if (recomenda_aceitar(cartaoPub)) { opAtual = A_ACEITAR; snprintf(acaoPub, sizeof acaoPub, "%s", cartaoPub); }
      return;
    case A_RECUSAR:
      if (recomenda_recusar(cartaoPub)) opAtual = A_RECUSAR;
      return;
    case A_BLOQUEAR:
      // DOIS OK: bloquear derruba a amizade nos dois lados, e um OK distraido
      // nao pode fazer isso.
      if (confirmando != foco) { confirmando = foco; return; }
      confirmando = -1;
      if (recomenda_cartao(&c) && recomenda_bloquear(c.pub)) opAtual = A_BLOQUEAR;
      return;
    case A_DESBLOQ:
      if (confirmando != foco) { confirmando = foco; return; }
      confirmando = -1;
      if (recomenda_desbloquear(l->pub)) opAtual = A_DESBLOQ;
      return;
    case A_P_PESQ:
      if (rasc.publicado) { pessoas_definir_pesquisavel(0); rasc.publicado = 0; }
      else pessoas_definir_pesquisavel(1);
      return;
    case A_P_APELIDO: abrirTeclado(A_P_APELIDO); return;
    case A_P_BIO: abrirTeclado(A_P_BIO); return;
    case A_P_GEN: irPara(PG_GEN); return;
    case A_P_FOTO: rasc.foto = !rasc.foto; aplicarRascunho(); return;
    case A_P_REC: rasc.recentes = !rasc.recentes; aplicarRascunho(); return;
    case A_P_ATIV:
      rasc.ativ = (rasc.ativ + 1) % 3;
      recomenda_atividade_nivel(rasc.ativ);
      return;
    case A_P_APAGAR:
      if (confirmando != foco) { confirmando = foco; return; }
      confirmando = -1;
      recomenda_apagar_dados_sociais();
      memset(&rasc, 0, sizeof rasc);
      dizer(i18n("Seus dados sociais foram apagados."), agora, 3500);
      return;
    case A_GEN:
      if (!(rasc.generos & (1u << l->n))) {
        int k, n = 0;
        for (k = 0; k < REC_GENEROS_N; k++) if (rasc.generos & (1u << k)) n++;
        // O servidor guarda no maximo 5: aceitar um sexto aqui deixaria a tela
        // dizendo uma coisa e o perfil outra.
        if (n >= 5) { dizerErro(i18n("Máximo de 5 gêneros."), agora); return; }
      }
      rasc.generos ^= 1u << l->n;
      aplicarRascunho();
      return;
    default: return;
  }
}

// A coluna ESCOLHIDA vale para as linhas seguintes: quem foi ao perfil de uma
// pessoa (←) e desce a lista continua no perfil, nao volta para a pilula.
static void moverFoco(int passo) {
  int f = proxFocavel(foco + passo, passo);
  if (f >= 0) foco = f;
  confirmando = -1;
}

void pessoas_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!aberto) return;
  if (teclado_aberto()) { teclado_evento(e); return; }
  if (e->type != SDL_KEYDOWN) return;
#ifdef NV_TOUCH_UI
  if (toquerol_navegacao(e)) toqueRetomar();
#endif
  k = e->key.keysym.sym;
  if (e->key.repeat && teclaOk(k)) return;
  if (naBarraAbas && pagina != PG_CARTAO && pagina != PG_GEN) {
    if (k == SDLK_LEFT) {
      if (abaAtiva > 0) trocarAba(abaAtiva - 1, SDL_GetTicks());
      return;
    }
    if (k == SDLK_RIGHT) {
      if (abaAtiva + 1 < ABA_N) trocarAba(abaAtiva + 1, SDL_GetTicks());
      return;
    }
    if (k == SDLK_DOWN || teclaOk(k)) {
      naBarraAbas = 0;
      montar();
      acertarFoco();
      return;
    }
    if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
        k == SDLK_DELETE || e->key.keysym.scancode == NV_SCANCODE_BACK) {
      aberto = 0;
      return;
    }
    return;
  }
  // ← NA PILULA VAI A PESSOA (OK abre o perfil); → volta a pilula.
  if (k == SDLK_LEFT && coluna == 1 && temColunaAcao(foco)) { coluna = 0; return; }
  if (k == SDLK_RIGHT) { if (temColunaAcao(foco)) coluna = 1; return; }
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
      k == SDLK_DELETE || e->key.keysym.scancode == NV_SCANCODE_BACK ||
      (k == SDLK_LEFT && (pagina == PG_CARTAO || pagina == PG_GEN))) {
    if (confirmando >= 0) { confirmando = -1; return; }
    if (pagina == PG_GEN) { irPara(PG_PERFIL); return; }
    if (pagina == PG_CARTAO) {
      int volta = voltaPara;
      irPara(volta >= 0 ? volta : PG_MENU);
      if (volta >= 0 && focoVolta >= 0) { montar(); foco = focoVolta; coluna = 0; acertarFoco(); }
      focoVolta = -1;
      return;
    }
    aberto = 0;
    return;
  }
  if (k == SDLK_UP) {
    int ant = proxFocavel(foco - 1, -1);
    if (ant >= 0) { foco = ant; confirmando = -1; }
    else if (pagina != PG_CARTAO && pagina != PG_GEN) { naBarraAbas = 1; confirmando = -1; }
    return;
  }
  if (k == SDLK_DOWN) { moverFoco(1); return; }
  if (teclaOk(k)) { aplicar(); return; }
}

// --- atualizar ---------------------------------------------------------------------------

static const char *textoEstado(int est) {
  switch (est) {
    case REC_SOC_LIMITE:      return "Muitas tentativas. Tente de novo mais tarde.";
    case REC_SOC_NAO_ACHOU:   return "Perfil indisponível.";
    case REC_SOC_SEM_APELIDO: return "Escolha um apelido em Meu perfil para pedir amizade.";
    case REC_SOC_CURTA:       return "Digite pelo menos 3 letras.";
    default:                  return "Não foi possível agora. Tente novamente.";
  }
}

// O nome de quem esta em `pub`, para a frase do rodape.
static void nomeDe(const char *pub, char *dst, size_t tam) {
  int i;
  dst[0] = 0;
  for (i = 0; i < nL; i++)
    if (linhas[i].tipo == T_PESSOA && !strcmp(linhas[i].p.pub, pub)) {
      char l2[64];
      rec_identidade(linhas[i].p.nome, linhas[i].p.apelido, dst, tam, l2, sizeof l2);
      return;
    }
  { RecPessoa c;
    if (recomenda_cartao(&c) && !strcmp(c.pub, pub)) {
      char l2[64];
      rec_identidade(c.nome, c.apelido, dst, tam, l2, sizeof l2);
    } }
}

// O fim de cada operacao de rede: para onde a tela vai e o que ela diz.
static void concluiu(int est, Uint32 agora) {
  int op = opAtual;
  char quem[80], b[200];
  opAtual = 0;
  if (op == A_BUSCAR || op == A_GOSTO || op == A_COMUNIDADE) {
    listaCarregando = 0;
    listaErro = est != REC_SOC_OK;
    if (listaErro && est != REC_SOC_FALHA) dizerErro(i18n(textoEstado(est)), agora);
    if (!listaErro) listaOrigem = recomenda_achados_origem();
    montar();
    // Na busca o foco ja cai na primeira PESSOA, nao no campo: e ela que a
    // pessoa veio procurar.
    foco = (!listaErro && listaOrigem == 1 && recomenda_n_achados() > 0) ? 1 : 0;
    acertarFoco();
    return;
  }
  if (est != REC_SOC_OK) {
    if (op == A_PEDIR || op == A_ACEITAR) acaoFalhou = 1;
    dizerErro(i18n(textoEstado(est)), agora);
    return;
  }
  switch (op) {
    case A_MAIS:
      // Fica onde esta: o foco ja estava em "Ver mais", que agora e a primeira
      // pessoa nova (ou a ultima, se nao veio ninguem).
      aviso[0] = 0;
      break;
    case A_PESSOA:
      irPara(PG_CARTAO); aviso[0] = 0;
      break;
    case A_PEDIR:
      nomeDe(acaoPub, quem, sizeof quem);
      if (quem[0]) snprintf(b, sizeof b, i18n("Pedido enviado para %s."), quem);
      else snprintf(b, sizeof b, "%s", i18n("Pedido enviado. Quando a pessoa aceitar, vocês viram amigos."));
      dizer(b, agora, 4200);
      snprintf(feitoPub, sizeof feitoPub, "%s", acaoPub); feitoAte = agora + PE_FEITO_MS;
      if (pagina == PG_CARTAO) { recomenda_ver_perfil(cartaoPub); opAtual = A_PESSOA + 1000; }
      break;
    case A_PESSOA + 1000:
      irPara(PG_CARTAO); confirmando = -1;
      break;
    case A_CANCELAR:
      dizer(i18n("Pedido cancelado."), agora, 3000);
      recomenda_ver_perfil(cartaoPub); opAtual = A_PESSOA + 1000;
      break;
    case A_ACEITAR:
      nomeDe(acaoPub, quem, sizeof quem);
      if (quem[0]) snprintf(b, sizeof b, i18n("Você e %s agora são amigos."), quem);
      else snprintf(b, sizeof b, "%s", i18n("Agora vocês são amigos."));
      dizer(b, agora, 4200);
      snprintf(feitoPub, sizeof feitoPub, "%s", acaoPub); feitoAte = agora + PE_FEITO_MS;
      if (pagina == PG_CARTAO) { recomenda_ver_perfil(cartaoPub); opAtual = A_PESSOA + 1000; }
      break;
    case A_RECUSAR:
      dizer(i18n("Pedido recusado. A pessoa não é avisada."), agora, 3800);
      irPara(voltaPara >= 0 ? voltaPara : PG_MENU);
      break;
    case A_BLOQUEAR:
      dizer(i18n("Pessoa bloqueada."), agora, 3500);
      irPara(PG_MENU);
      break;
    case A_DESBLOQ:
      dizer(i18n("Pessoa desbloqueada."), agora, 3000);
      if (recomenda_listar_bloqueados()) opAtual = A_BLOQUEADOS;
      break;
    default: break;
  }
  if (op == A_PEDIR || op == A_ACEITAR) { acaoPub[0] = 0; acaoFalhou = 0; }
}

// A posicao de cada linha e a rolagem que deixa a focada inteira na janela.
static float alturaLinha(const Linha *l) {
  switch (l->tipo) {
    case T_PESSOA: case T_ESQ: return PE_H_PESSOA;
    case T_BUSCA:  return PE_H_BUSCA;
    case T_SECAO:  return PE_H_SECAO;
    case T_VAZIO:  return PE_H_VAZIO;
    default:       return PE_H_NAV;
  }
}
static void medir(void) {
  int i;
  float y = 0.0f;
  for (i = 0; i < nL; i++) {
    linhaY[i] = y;
    // Na aba Busca, o campo de busca (64 px em y=232) tem 32 px ate a lista (y=328).
    y += alturaLinha(&linhas[i]) + (linhas[i].tipo == T_BUSCA ? 32.0f : PE_GAP);
  }
  conteudoH = nL ? y - (linhas[nL - 1].tipo == T_BUSCA ? 32.0f : PE_GAP) : 0.0f;
}

static float janelaH(float cab);
#ifdef NV_TOUCH_UI
static float alturaIlha(void);
#endif
static float janelaFoco(void) {
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) {
    /* Choose the same scale from the same unscaled geometry as drawing,
     * including on the first frame or after a rotation. */
    ESCALA_SE_COUBER_INI(PE_W, alturaIlha());
    float h = janelaH(0);
    ESCALA_SE_COUBER_FIM();
    return h;
  }
#endif
  return janelaH(0);
}

void pessoas_atualizar(float dt, Uint32 agora) {
  int i, est;
  if (!aberto && anim < 0.002f) { anim = 0.0f; return; }
  anim = ajustes_animacoes_reduzidas()
           ? (aberto ? 1.0f : 0.0f)
           : mov_mola_assenta(&formaV, anim, aberto ? 1.0f : 0.0f, dt, MOV_MODAL_W, MOV_MODAL_Z);
  entradaItens += dt;
  teclado_atualizar(dt, agora);
  for (i = 0; i < PE_MAXL; i++) {
    float alvo = aberto && !naBarraAbas && foco == i ? 1.0f : 0.0f;
    float alvoC = alvo > 0.5f && coluna == 1 && temColunaAcao(i) ? 1.0f : 0.0f;
    focoAnim[i] = ajustes_animacoes_reduzidas() ? alvo : anim_mola(focoAnim[i], alvo, dt, NV_MOLA_FOCO);
    colAnim[i] = ajustes_animacoes_reduzidas() ? alvoC : anim_mola(colAnim[i], alvoC, dt, NV_MOLA_FOCO);
  }
  abaAtiva = abaSincronizada();
  abaPos = ajustes_animacoes_reduzidas() ? (float)abaAtiva : anim_mola(abaPos, (float)abaAtiva, dt, NV_MOLA_FOCO);
  abaFocoAnim = ajustes_animacoes_reduzidas()
                  ? (aberto && naBarraAbas ? 1.0f : 0.0f)
                  : anim_mola(abaFocoAnim, aberto && naBarraAbas ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  if (!aberto) return;

  // O TECLADO: o resultado e CONSUMIDO NA LEITURA, entao isto roda uma vez por
  // confirmacao. So o alvo que abriu o teclado pode ler.
  if (tecladoPara && !teclado_aberto()) {
    int r = teclado_resultado();
    int alvo = tecladoPara;
    tecladoPara = 0;
    if (r == TECLADO_PRONTO) {
      const char *t = teclado_texto();
      if (alvo == A_BUSCAR) {
        snprintf(ultimaBusca, sizeof ultimaBusca, "%s", t);
        { char *w = ultimaBusca; for (; *w; w++) if (*w == '-') *w = ' '; }
        pedirLista(1, agora);
      } else if (alvo == A_P_APELIDO) {
        snprintf(rasc.apelido, sizeof rasc.apelido, "%s", t);
        { char *w = rasc.apelido; for (; *w; w++) if (*w == '-') *w = ' '; }
        if (strlen(rasc.apelido) < 2) {
          rasc.apelido[0] = 0;
          dizerErro(i18n("O apelido precisa de 2 letras ou mais."), agora);
        } else {
          // Escolheu o apelido para ligar o perfil? Liga: era isso que o
          // interruptor de Ajustes tinha pedido.
          if (!rasc.publicado && !recomenda_pesquisavel()) pessoas_definir_pesquisavel(1);
          else aplicarRascunho();
        }
      } else if (alvo == A_P_BIO) {
        snprintf(rasc.bio, sizeof rasc.bio, "%s", t);
        { char *w = rasc.bio; for (; *w; w++) if (*w == '-') *w = ' '; }
        aplicarRascunho();
      }
    }
  }

  est = recomenda_soc_estado();
  if (est != REC_SOC_NADA && est != REC_SOC_INDO) {
    if (opAtual) concluiu(est, agora);
    else if (est == REC_SOC_CURTA) dizerErro(i18n(textoEstado(est)), agora);
    recomenda_soc_limpar();
  }
  if (avisoAte && (Sint32)(agora - avisoAte) >= 0) { aviso[0] = 0; avisoAte = 0; avisoErro = 0; }
  if (feitoPub[0] && (Sint32)(agora - feitoAte) >= 0) feitoPub[0] = 0;
  montar();
  acertarFoco();
  medir();
  // ROLAGEM: a linha focada inteira na janela, com meia linha de folga quando
  // da (quem desce ve que ha mais embaixo). A secao logo acima da linha focada
  // entra junto: um cabecalho sozinho no pe da janela nao diz nada.
#ifdef NV_TOUCH_UI
  if (toquerol_livre(&toque)) {
    float jh = telefoneui_ativo() ? janelaFoco() : toque.regiao.h;
    rolagem = rolagemAlvo = toquerol_clamp(rolagem, 0.0f, fmaxf(0.0f, conteudoH - jh));
    return;
  }
#endif
  { float jh = janelaFoco(), topoF, baseF;
    if (foco >= 0 && foco < nL) {
      topoF = linhaY[foco];
      if (foco > 0 && linhas[foco - 1].tipo == T_SECAO) topoF = linhaY[foco - 1];
      if (proxFocavel(0, 1) == foco) topoF = 0.0f;
      baseF = linhaY[foco] + alturaLinha(&linhas[foco]);
      if (foco + 1 < nL) baseF += PE_GAP + alturaLinha(&linhas[foco + 1]) * 0.45f;
      if (topoF < rolagemAlvo) rolagemAlvo = topoF;
      if (baseF > rolagemAlvo + jh) rolagemAlvo = baseF - jh;
    }
    // A JANELA COMECA NO TOPO DE UMA LINHA: rolada no meio, a primeira linha
    // aparecia so com metade do texto colada no subtitulo. Arredonda para a
    // proxima linha inteira (a focada continua inteira: ela esta mais abaixo).
    if (rolagemAlvo > 0.0f) {
      for (i = 0; i < nL; i++)
        if (linhaY[i] >= rolagemAlvo - 0.5f) { rolagemAlvo = linhaY[i]; break; }
    }
    if (rolagemAlvo > conteudoH - jh) rolagemAlvo = conteudoH - jh;
    if (rolagemAlvo < 0.0f) rolagemAlvo = 0.0f;
    rolagem = anim_mola2_reduzida(&rolagemV, rolagem, rolagemAlvo, dt, NV_MOLA2_SCROLL, ajustes_animacoes_reduzidas()); }
}

// --- desenho -------------------------------------------------------------------------------

// O INTERRUPTOR no acento quando ligado (o "chip ligado" da folha de Fontes),
// trilho branco a 18 % desligado. A bola ligada vai na TINTA do acento: no
// acento claro (o branco do padrao) uma bola branca sumia no trilho.
static void desenhaInterruptor(float x, float y, int lig, float a) {
  GfxRect t = { x, y, PE_SW_W, PE_SW_H };
  float bola = PE_SW_H - 8.0f, bx = lig ? x + PE_SW_W - bola - 4.0f : x + 4.0f, ar, ag, ab, k = 0.97f;
  if (lig) { k = ajustes_acento_tinta(&ar, &ag, &ab); gfx_cor(t, 0.5f, ar, ag, ab, a); }
  else gfx_cor(t, 0.5f, 1, 1, 1, 0.18f * a);
  gfx_rect((GfxRect){ bx, y + 4.0f, bola, bola }, 0, GFX_DISCO, 0, 0, 0, 0, k, k, k, a);
}

// Linha de texto da ilha (#f3f2ef); a hierarquia vem do alfa de quem desenha.
static TxtLinha txtI(TxtEstilo e, const char *s, float maxW) {
  return txt_linha_corta(e, s, 243, 242, 239, 255, maxW);
}

// O acento clareado: texto e icone "no tom do acento" sobre o escuro.
static void tomAcento(float *r, float *g, float *b) {
  ajustes_acento(r, g, b);
  *r += (1.0f - *r) * 0.35f; *g += (1.0f - *g) * 0.35f; *b += (1.0f - *b) * 0.35f;
}

// A superficie do foco de LINHA (plrui_linha_foco: branco 12 % no vidro, o
// degrau cinza com sombra no solido), 18 px para fora da coluna do texto.
static GfxRect retLinha(float x, float y, float h) {
  return (GfxRect){ x - PE_RECUO, y, PE_INTERNO + PE_RECUO * 2.0f, h };
}

// A PILULA DA ACAO de uma pessoa, ancorada pela DIREITA em `xd`. Devolve a
// largura ocupada. As caras:
//   Adicionar / Aceitar        botao de ilha (plrui_botao): o foco da coluna o
//                              enche no acento
//   Enviando... / Aceitando... a mesma pilula em repouso, com o anel girando
//   Tentar de novo             botao, com o icone de repetir
//   Pedido enviado             estado: icone + texto a 62 %, sem fundo
//   Amigos                     estado no tom do acento, fundo a 20 %
// Acabou de dar certo: a pilula de estado acende no acento cheio e apaga
// devagar ate o repouso — e o "visto" que responde ao OK.
static float pilulaPessoa(float xd, float yc, const RecPessoa *p, float fCol, Uint32 agora, float a) {
  int acao = acaoDaPessoa(p);
  int minha = acaoPub[0] && !strcmp(acaoPub, p->pub);
  int feito = feitoPub[0] && !strcmp(feitoPub, p->pub);
  if (minha && (opAtual == A_PEDIR || opAtual == A_ACEITAR)) {
    const char *rot = opAtual == A_ACEITAR ? "Aceitando…" : "Enviando…";
    float w = plrui_botao_largura(rot, "aj_loader");
    GfxRect r = { xd - w, yc - 30.0f, w, 60.0f };
    TxtLinha l = txtI(TXT_ILHA_ITEM, rot, 400.0f);
    plrui_botao_repouso(r, a);
    plrui_anel(r.x + 28.0f + 11.0f, yc, 30.0f, 1, agora, a);
    txt_desenhar_alpha(l, r.x + 28.0f + 22.0f + 12.0f, yc - (float)l.h * 0.5f, a * 0.85f);
    return w;
  }
  if (acao != A_NADA) {
    const char *rot = minha && acaoFalhou ? "Tentar de novo" : acao == A_ACEITAR ? "Aceitar" : "Adicionar";
    const char *ic = minha && acaoFalhou ? "aj_rotate-cw" : acao == A_ACEITAR ? "aj_check" : "aj_user-plus";
    float w = plrui_botao_largura(rot, ic);
    plrui_botao(xd - w, yc - 30.0f, rot, ic, fCol, a);
    return w;
  }
  { int amigo = !strcmp(p->relacao, "amigo");
    const char *rot = amigo ? "Amigos" : "Pedido enviado";
    const char *ic = amigo || feito ? "aj_circle-check" : "aj_clock";
    float ar, ag, ab, tr = 0.953f, tg = 0.949f, tb = 0.937f, ta = 0.62f;
    TxtLinha l = txt_linha(TXT_ILHA_ITEM, rot, 255, 255, 255, 255);
    float w = 20.0f + 22.0f + 10.0f + (float)l.w + 22.0f;
    GfxRect r = { xd - w, yc - 24.0f, w, 48.0f };
    ajustes_acento(&ar, &ag, &ab);
    if (feito) {
      float k = anim_clamp((float)(Sint32)(feitoAte - agora) / (float)PE_FEITO_MS, 0.0f, 1.0f);
      gfx_cor(r, 0.5f, ar, ag, ab, (0.20f + 0.80f * k) * a);
      if (k > 0.5f) { float t = ajustes_acento_tinta(NULL, NULL, NULL); tr = tg = tb = t; }
      else tomAcento(&tr, &tg, &tb);
      ta = 1.0f;
    } else if (amigo) {
      gfx_cor(r, 0.5f, ar, ag, ab, 0.20f * a);
      tomAcento(&tr, &tg, &tb); ta = 1.0f;
    }
    gfx_icone((GfxRect){ r.x + 20.0f, yc - 11.0f, 22.0f, 22.0f }, ic, tr, tg, tb, ta * a);
    { TxtLinha c = txt_linha(TXT_ILHA_ITEM, rot, (int)(tr * 255.0f), (int)(tg * 255.0f), (int)(tb * 255.0f), 255);
      txt_desenhar_alpha(c, r.x + 52.0f, yc - (float)c.h * 0.5f, ta * a); }
    return w;
  }
}

// O NOME E O SELO na mesma linha. O selo nunca empurra o nome para fora: o
// nome e cortado para caber com ele.
static void nomeComSelo(TxtEstilo es, const char *nome, const char *selo, float x, float y,
                        float larg, float alfaNome, float a) {
  float sw = rec_selo_pessoa_largura(selo);
  TxtLinha n = txtI(es, nome, sw > 0.0f ? larg - sw - 12.0f : larg);
  txt_desenhar_alpha(n, x, y, a * alfaNome);
  if (sw > 0.0f) rec_selo_pessoa(x + (float)n.w + 12.0f, y + ((float)n.h - BADGE_H) * 0.5f + 1.0f, selo, a);
}

static void desenhaPessoa(float x, float y, int i, Uint32 agora, float a) {
  const Linha *l = &linhas[i];
  const RecPessoa *p = &l->p;
  float f = focoAnim[i], h = PE_H_PESSOA, yc = y + h * 0.5f, tx, xd;
  int naPessoa = f > 0.5f && coluna == 0 && temColunaAcao(i);
  int acao = acaoDaPessoa(p);
  int minha = acaoPub[0] && !strcmp(acaoPub, p->pub);
  int feito = feitoPub[0] && !strcmp(feitoPub, p->pub);
  int mostraPilula = f > 0.05f || acao == A_NADA || minha || feito;
  char l1[80], l2[64], ctx[160], baixo[240];
  if (f > 0.01f) {
    GfxRect rr = retLinha(x, y, h);
    plrui_linha_foco(rr, 24.0f, f * a);
    if (ajustes_vidro())
      gfx_anel(rr, 24.0f / rr.h, 1.0f, 1.0f, 1.0f, 1.0f, 0.14f * f * a);
  }
  rec_identidade(p->nome, p->apelido, l1, sizeof l1, l2, sizeof l2);
  if (l->dica[0]) {
    size_t k = strlen(l2);
    snprintf(l2 + k, sizeof l2 - k, "%s%s", k ? " " : "", l->dica);
  }
  rec_avatar_estilo((GfxRect){ x, yc - PE_AV * 0.5f, PE_AV, PE_AV }, p->avatar, l1, p->pub, a, TXT_ILHA_INICIAL);
  tx = x + PE_AV + 20.0f;
  xd = x + PE_INTERNO;
  if (mostraPilula) {
    float pw = pilulaPessoa(xd, yc, p, colAnim[i], agora, a);
    if (pnRegistrar && temColunaAcao(i))
      ponteiro_alvo_faixa(xd - pw, yc - 30.0f, pw, 60.0f, pnTopo, pnBase, ponteiroLinha, NULL, i, 1);
    xd -= pw + 24.0f;
  }
  if (naPessoa) {
    gfx_icone((GfxRect){ xd - 24.0f, yc - 12.0f, 24.0f, 24.0f }, "aj_chevron-right", 1, 1, 1, 0.7f * a);
    xd -= 24.0f + 16.0f;
  }
  contexto(ctx, sizeof ctx, p);
  if (l2[0] && ctx[0]) snprintf(baixo, sizeof baixo, "%s  \xc2\xb7  %s", l2, ctx);
  else snprintf(baixo, sizeof baixo, "%s", l2[0] ? l2 : ctx);
  { float alto = 30.0f + (baixo[0] ? 32.0f : 0.0f), ty = yc - alto * 0.5f;
    nomeComSelo(TXT_ILHA_NOME, l1, p->selo, tx, ty, xd - tx, 0.88f + 0.12f * f, a);
    if (baixo[0]) txt_desenhar_alpha(txtI(TXT_ILHA_SUB, baixo, xd - tx), tx, ty + 36.0f, a * 0.62f); }
}

static void desenhaNav(float x, float y, int i, float a) {
  const Linha *l = &linhas[i];
  float f = focoAnim[i], h = PE_H_NAV, yc = y + h * 0.5f, tx = x, fim = x + PE_INTERNO;
  int alerta = confirmando == i || l->perigo;
  if (f > 0.01f) plrui_linha_foco(retLinha(x, y, h), 22.0f, f * a);
  if (l->temPessoa) {
    rec_avatar_estilo((GfxRect){ x, yc - 26.0f, 52.0f, 52.0f }, "", l->rot, l->pub, a, TXT_ILHA_INICIAL);
    tx += 52.0f + 20.0f;
  } else if (l->icone) {
    // O icone num disco de 52 a 8 % (o ladrilho das linhas de Ajustes).
    GfxRect d = { x, yc - 26.0f, 52.0f, 52.0f };
    float ir = 0.95f, ig = 0.95f, ib = 0.94f;
    if (alerta) { ir = 1.0f; ig = 0.55f; ib = 0.50f; }
    gfx_cor(d, 0.5f, 1, 1, 1, 0.08f * a);
    gfx_icone((GfxRect){ d.x + 14.0f, d.y + 14.0f, 24.0f, 24.0f }, l->icone, ir, ig, ib, 0.9f * a);
    tx += 52.0f + 20.0f;
  } else if (l->acao == A_MAIS) {
    plrui_anel(x + 26.0f, yc, 34.0f, 1, quadroAgora, a);
    tx += 52.0f + 20.0f;
  }
  if (l->sw >= 0) {
    desenhaInterruptor(fim - PE_SW_W, yc - PE_SW_H * 0.5f, l->sw, a);
    fim -= PE_SW_W + 24.0f;
  } else if (l->acao != A_P_ATIV && l->acao != A_DESBLOQ && l->acao != A_BLOQUEAR &&
             l->acao != A_P_APAGAR && l->acao != A_REPETIR && l->acao != A_ACEITAR &&
             l->acao != A_RECUSAR && l->acao != A_CANCELAR && l->acao != A_PEDIR) {
    gfx_icone((GfxRect){ fim - 24.0f, yc - 12.0f, 24.0f, 24.0f }, "aj_chevron-right", 1, 1, 1,
              (0.35f + 0.4f * f) * a);
    fim -= 24.0f + 20.0f;
  }
  { int r = alerta ? 255 : 243, g = alerta ? 150 : 242, b = alerta ? 140 : 239;
    TxtLinha t = txt_linha_corta(TXT_ILHA_NOME, l->rot, r, g, b, 255, fim - tx);
    if (l->sub[0]) {
      float alto = 30.0f + 32.0f, ty = yc - alto * 0.5f;
      txt_desenhar_alpha(t, tx, ty, a * (0.88f + 0.12f * f));
      txt_desenhar_alpha(txtI(TXT_ILHA_SUB, l->sub, fim - tx), tx, ty + 36.0f, a * 0.62f);
    } else txt_desenhar_alpha(t, tx, yc - (float)t.h * 0.5f, a * (0.88f + 0.12f * f)); }
}

// O CAMPO DE BUSCA: parece campo (fundo a 6 %, lupa, o texto de exemplo
// apagado), e o OK abre o mesmo teclado de sempre.
static void desenhaBusca(float x, float y, int i, float a) {
  const Linha *l = &linhas[i];
  float f = focoAnim[i], h = PE_H_BUSCA, yc = y + h * 0.5f, dw = 0.0f;
  GfxRect r = { x, y, PE_BUSCA_W, h };   // campo 720x64, raio 32 em (96, 232)
  unsigned base = ajustes_vidro() ? NV_C_GLASS_SEG : NV_C_SOLID_SEG;
  gfx_cor(r, 32.0f / h, GFX_TOK_RGB(base), GFX_TOK_A(base) * a);
  if (f > 0.01f) {
    plrui_linha_foco(r, 32.0f, f * a);
    if (ajustes_vidro())
      gfx_anel(r, 32.0f / h, 1.0f, 1.0f, 1.0f, 1.0f, 0.16f * f * a);
  }
  if (l->rot[0] && f > 0.5f) {
    TxtLinha t = txtI(TXT_ILHA_SUB, "OK para buscar de novo", 280.0f);
    dw = (float)t.w + 24.0f;
    txt_desenhar_alpha(t, r.x + r.w - 24.0f - (float)t.w, yc - (float)t.h * 0.5f, a * 0.5f);
  }
  gfx_icone((GfxRect){ r.x + 22.0f, yc - 13.0f, 26.0f, 26.0f }, "aj_search", 1, 1, 1, (0.55f + 0.4f * f) * a);
  { const char *s = l->rot[0] ? l->rot : "Buscar por apelido ou código de 6 letras";
    TxtLinha t = txtI(l->rot[0] ? TXT_ILHA_NOME : TXT_ILHA_CORPO, s, PE_BUSCA_W - 86.0f - dw);
    txt_desenhar_alpha(t, r.x + 62.0f, yc - (float)t.h * 0.5f, a * (l->rot[0] ? 1.0f : 0.48f + 0.14f * f)); }
}

static void desenhaSecao(float x, float y, const Linha *l, float a) {
  float by = y + PE_H_SECAO - 30.0f;
  TxtLinha rt = txt_linha_corta(TXT_CAPTION, i18n(l->rot), GFX_TOK_BYTES(NV_C_GLASS_FG), 255, PE_INTERNO - 80.0f);
  float w = (float)rt.w;
  txt_desenhar_alpha(rt, x, by, a * GFX_TOK_A(NV_C_GLASS_FG_66));
  // O NUMERO DE PEDIDOS numa pilula no acento: e o que chama o olho para o topo.
  if (l->n > 0) {
    char n[12];
    snprintf(n, sizeof n, "%d", l->n);
    badge_desenhar(x + w + 12.0f, by + 8.0f - BADGE_H * 0.5f, n, BADGE_REALCE_CHEIO, a);
  }
}

static void desenhaVazio(float x, float y, const Linha *l, float a) {
  float cx = x + PE_INTERNO * 0.5f, yy = y + 30.0f;
  GfxRect d = { cx - 40.0f, yy, 80.0f, 80.0f };
  gfx_cor(d, 0.5f, 1, 1, 1, 0.07f * a);
  gfx_icone((GfxRect){ d.x + 22.0f, d.y + 22.0f, 36.0f, 36.0f }, l->icone ? l->icone : "aj_info",
            0.95f, 0.95f, 0.94f, 0.85f * a);
  yy += 80.0f + 22.0f;
  { TxtLinha t = txtI(TXT_ILHA_NOME, l->rot, PE_INTERNO);
    txt_desenhar_alpha(t, cx - (float)t.w * 0.5f, yy, a); yy += (float)t.h + 10.0f; }
  // O texto centrado em ate duas linhas, numa coluna mais estreita: frase
  // larga e centrada cansa a leitura. txt_bloco nao centra; cada linha e
  // medida e posta no meio aqui.
  { float cw = PE_INTERNO * 0.8f;
    const char *s = l->sub;
    char ln[2][160];
    int nl = 0;
    // DUAS FRASES QUE CABEM CADA UMA NUMA LINHA quebram entre elas: a quebra
    // por largura deixava uma palavra sozinha na segunda linha.
    { const char *pt = strstr(s, ". ");
      if (pt && !strstr(pt + 2, ". ")) {
        size_t k1 = (size_t)(pt - s) + 1;
        if (k1 < sizeof ln[0] && strlen(pt + 2) < sizeof ln[1]) {
          memcpy(ln[0], s, k1); ln[0][k1] = 0;
          snprintf(ln[1], sizeof ln[1], "%s", pt + 2);
          if ((float)txt_largura(TXT_ILHA_SUB, ln[0]) <= cw && (float)txt_largura(TXT_ILHA_SUB, ln[1]) <= cw) {
            nl = 2; s = "";
          }
        }
      } }
    while (*s && nl < 2) {
      const char *corte = s, *p = s;
      while (*p) {
        const char *q = p;
        char tmp[160];
        size_t k;
        while (*q == ' ') q++;
        while (*q && *q != ' ') q++;
        k = (size_t)(q - s) < sizeof tmp - 1 ? (size_t)(q - s) : sizeof tmp - 1;
        memcpy(tmp, s, k); tmp[k] = 0;
        if ((float)txt_largura(TXT_ILHA_SUB, tmp) > cw && corte != s) break;
        corte = q; p = q;
        if (!*q) break;
      }
      { size_t k = (size_t)(corte - s) < sizeof ln[0] - 1 ? (size_t)(corte - s) : sizeof ln[0] - 1;
        memcpy(ln[nl], s, k); ln[nl][k] = 0; }
      s = corte; while (*s == ' ') s++;
      nl++;
    }
    { int q;
      for (q = 0; q < nl; q++) {
        TxtLinha t = txtI(TXT_ILHA_SUB, ln[q], cw);
        txt_desenhar_alpha(t, cx - (float)t.w * 0.5f, yy + 28.0f * (float)q, a * 0.62f);
      } } }
}

// Esqueleto de uma linha de pessoa: disco, duas barras e a pilula.
static void desenhaEsq(float x, float y, float a) {
  float yc = y + PE_H_PESSOA * 0.5f;
  gfx_esqueleto((GfxRect){ x, yc - PE_AV * 0.5f, PE_AV, PE_AV }, 0.5f, 1, 1, 1, 0.07f * a);
  gfx_esqueleto((GfxRect){ x + PE_AV + 20.0f, yc - 22.0f, 260.0f, 20.0f }, 0.5f, 1, 1, 1, 0.07f * a);
  gfx_esqueleto((GfxRect){ x + PE_AV + 20.0f, yc + 10.0f, 180.0f, 16.0f }, 0.5f, 1, 1, 1, 0.05f * a);
  gfx_esqueleto((GfxRect){ x + PE_INTERNO - 170.0f, yc - 30.0f, 170.0f, 60.0f }, 0.5f, 1, 1, 1, 0.05f * a);
}

// Generos escolhidos, como selos (os que cabem numa linha).
static float selosGeneros(float x, float y, float larg, unsigned m, float a) {
  int i;
  float xx = x;
  for (i = 0; i < REC_GENEROS_N; i++)
    if (m & (1u << i)) {
      const char *g = i18n(rec_genero_rotulo(i));
      float w = badge_largura(g);
      if (xx + w > x + larg) break;
      xx += badge_desenhar(xx, y, g, BADGE_NEUTRO, a) + BADGE_GAP;
    }
  return xx > x ? BADGE_H : 0.0f;
}

// --- cabecalho por pagina ---------------------------------------------------------

static const char *tituloDe(void) {
  switch (pagina) {
    case PG_MENU:    return "Adicionar pessoas";
    case PG_LISTA:   return tituloLista(listaOrigem);
    case PG_PEDIDOS: return "Pedidos de amizade";
    case PG_BLOQ:    return "Pessoas bloqueadas";
    case PG_PERFIL:  return "Meu perfil";
    case PG_GEN:     return "Gêneros favoritos";
    default:         return "";
  }
}
static const char *subDe(void) {
  switch (pagina) {
    case PG_MENU:    return "Busque pelo nome ou @apelido, ou digite o código de 6 letras de um amigo.";
    case PG_LISTA:   return listaOrigem == 3 ? "Quem ligou o Perfil pesquisável, com atividade mais recente primeiro."
                          : listaOrigem == 2 ? "Quem tem títulos ou gêneros em comum com você."
                          : "";
    case PG_PEDIDOS: return recomenda_n_pedidos() ? "Só vira amizade se você aceitar. Recusar não avisa a pessoa." : "";
    case PG_PERFIL:  return "Estranhos veem só o apelido e o que você ligar aqui. Desligar apaga do servidor na hora.";
    case PG_GEN:     return "Até 5 aparecem no seu perfil.";
    default:         return "";
  }
}
// Linhas que o subtitulo ocupa (0, 1 ou 2), pela largura medida.
static int linhasSub(const char *s) {
  if (!s || !s[0]) return 0;
  return (float)txt_largura(TXT_ILHA_CORPO, i18n(s)) > PE_INTERNO ? 2 : 1;
}

static int linhasBio(const char *s) {
  return (float)txt_largura(TXT_ILHA_CORPO, s) > PE_INTERNO ? 2 : 1;
}

static float alturaCab(const RecPessoa *c, int temC) {
  if (pagina == PG_CARTAO) {
    float h = 14.0f + PE_AV_CARTAO + 26.0f;
    if (temC && c->bio[0]) h += 38.0f + (linhasBio(c->bio) > 1 ? 32.0f : 0.0f);
    if (temC && c->generos) h += BADGE_H + 18.0f;
    if (temC && recomenda_cartao_n_recentes()) h += 34.0f;
    return h + 8.0f;
  }
  { int n = linhasSub(subDe());
    return 14.0f + 50.0f + (n ? 8.0f + 32.0f * (float)n : 0.0f) + 24.0f; }
}

// A janela da lista full-bleed: abaixo das 7 abas (y=232) ate y=1004 (nada > 1032).
static float janelaH(float cab) {
  float topo = PE_CORPO_Y;
  float max;
  if (pagina == PG_CARTAO) topo = PE_CORPO_Y + (cab > 0.0f ? cab : 160.0f);
  max = PE_LIM_Y - PE_RODAPE - topo;
  if (max < PE_H_PESSOA) max = PE_H_PESSOA;
  return max;
}

static void desenhaCabCartao(float hx, float hy, const RecPessoa *c, float a) {
  char l1[80], l2[64], rel[96];
  float tx = hx + PE_AV_CARTAO + 32.0f, tw = PE_INTERNO - PE_AV_CARTAO - 32.0f, y;
  rec_identidade(c->nome, c->apelido, l1, sizeof l1, l2, sizeof l2);
  rec_avatar_estilo((GfxRect){ hx, hy, PE_AV_CARTAO, PE_AV_CARTAO }, c->avatar, l1, c->pub, a, TXT_ILHA_TITULO);
  rel[0] = 0;
  if (!strcmp(c->relacao, "amigo")) snprintf(rel, sizeof rel, "%s", i18n("Amigos"));
  else if (!strcmp(c->relacao, "enviado")) snprintf(rel, sizeof rel, "%s", i18n("Pedido enviado"));
  else if (!strcmp(c->relacao, "recebido")) snprintf(rel, sizeof rel, "%s", i18n("Quer ser seu amigo"));
  { float bloco = 48.0f + (l2[0] ? 34.0f : 0.0f) + (rel[0] ? 12.0f + BADGE_H : 0.0f);
    y = hy + (PE_AV_CARTAO - bloco) * 0.5f;
    nomeComSelo(TXT_ILHA_TITULO, l1, c->selo, tx, y, tw, 1.0f, a);
    y += 48.0f;
    if (l2[0]) { txt_desenhar_alpha(txtI(TXT_ILHA_CORPO, l2, tw), tx, y + 2.0f, a * 0.62f); y += 34.0f; }
    if (rel[0])
      badge_desenhar(tx, y + 12.0f, rel, !strcmp(c->relacao, "recebido") ? BADGE_REALCE_CHEIO
                                       : !strcmp(c->relacao, "amigo") ? BADGE_REALCE : BADGE_NEUTRO, a); }
  y = hy + PE_AV_CARTAO + 26.0f;
  if (c->bio[0]) {
    txt_bloco_corta(TXT_ILHA_CORPO, c->bio, 243, 242, 239, hx, y, PE_INTERNO, 32.0f, a * 0.88f, 2);
    y += 38.0f + (linhasBio(c->bio) > 1 ? 32.0f : 0.0f);
  }
  if (c->generos) y += selosGeneros(hx, y, PE_INTERNO, c->generos, a) + 18.0f;
  if (recomenda_cartao_n_recentes()) {
    char rec[300], tit[80];
    size_t k = (size_t)snprintf(rec, sizeof rec, "%s: ", i18n("Assistiu recentemente"));
    int q;
    for (q = 0; q < recomenda_cartao_n_recentes() && k + 90 < sizeof rec; q++)
      if (recomenda_cartao_recente(q, tit, sizeof tit))
        k += (size_t)snprintf(rec + k, sizeof rec - k, "%s%s", q ? "  \xc2\xb7  " : "", tit);
    txt_desenhar_alpha(txtI(TXT_ILHA_SUB, rec, PE_INTERNO), hx, y, a * 0.62f);
  }
}

// O RODAPE: a frase da ultima acao (visto no tom do acento, alerta em
// vermelho, anel enquanto vai) e as dicas de tecla DA LINHA FOCADA — "OK
// Adicionar · ← Ver perfil" numa pessoa, "OK Selecionar" num item. As teclas
// mudam com o foco porque respondem a "o que este OK faz agora?".
static void desenhaRodape(float x, float y, float a) {
  if (aviso[0]) {
    float ar, ag, ab;
    const char *ic = avisoErro ? "aj_triangle-alert" : "aj_circle-check";
    tomAcento(&ar, &ag, &ab);
    if (avisoErro) { ar = 1.0f; ag = 0.50f; ab = 0.44f; }
    if (opAtual && !avisoErro) { plrui_anel(x + 11.0f, y + 14.0f, 28.0f, 1, quadroAgora, a); ic = NULL; }
    if (ic) gfx_icone((GfxRect){ x, y + 3.0f, 22.0f, 22.0f }, ic, ar, ag, ab, a);
    txt_desenhar_alpha(txtI(TXT_ILHA_SUB, aviso, PE_INTERNO - 34.0f), x + 34.0f, y + 2.0f, a * 0.9f);
  }
}

static const RecPessoa *pessoaPrevia(RecPessoa *buf) {
  int i;
  if (pagina == PG_CARTAO && recomenda_cartao(buf)) return buf;
  if (foco >= 0 && foco < nL && linhas[foco].tipo == T_PESSOA) return &linhas[foco].p;
  for (i = 0; i < nL; i++)
    if (linhas[i].tipo == T_PESSOA) return &linhas[i].p;
  return NULL;
}

static int coletarPosteresPrevia(const RecPessoa *p, char urls[][NV_ARTE_URL_MAX], int max) {
  int n = 0, i, nf = recomenda_feed_n(), nr = recomenda_n();
  for (i = 0; i < nf && n < max; i++) {
    RecEvento ev;
    int j, dup = 0;
    if (!recomenda_feed_item(i, &ev) || !ev.poster[0]) continue;
    if (p && p->pub[0] && strstr(ev.pessoa, p->pub) == NULL &&
        (!p->nome[0] || SDL_strcasecmp(ev.pessoaNome, p->nome) != 0))
      continue;
    for (j = 0; j < n; j++) if (!strcmp(urls[j], ev.poster)) dup = 1;
    if (!dup) snprintf(urls[n++], NV_ARTE_URL_MAX, "%s", ev.poster);
  }
  for (i = 0; i < nr && n < max; i++) {
    RecItem it;
    int j, dup = 0;
    if (!recomenda_item(i, &it) || !it.poster[0]) continue;
    if (p && p->pub[0] && strstr(it.de, p->pub) == NULL &&
        (!p->nome[0] || SDL_strcasecmp(it.deNome, p->nome) != 0))
      continue;
    for (j = 0; j < n; j++) if (!strcmp(urls[j], it.poster)) dup = 1;
    if (!dup) snprintf(urls[n++], NV_ARTE_URL_MAX, "%s", it.poster);
  }
  for (i = 0; i < nf && n < max; i++) {
    RecEvento ev;
    int j, dup = 0;
    if (!recomenda_feed_item(i, &ev) || !ev.poster[0]) continue;
    for (j = 0; j < n; j++) if (!strcmp(urls[j], ev.poster)) dup = 1;
    if (!dup) snprintf(urls[n++], NV_ARTE_URL_MAX, "%s", ev.poster);
  }
  for (i = 0; i < nr && n < max; i++) {
    RecItem it;
    int j, dup = 0;
    if (!recomenda_item(i, &it) || !it.poster[0]) continue;
    for (j = 0; j < n; j++) if (!strcmp(urls[j], it.poster)) dup = 1;
    if (!dup) snprintf(urls[n++], NV_ARTE_URL_MAX, "%s", it.poster);
  }
  return n;
}

// Cartao de previa a direita (gQn4N): 704 px em (1120,232), raio 36, padding 40.
static void desenhaPrevia(float a) {
  GfxRect card = { PE_PREV_X, PE_PREV_Y, PE_PREV_W, PE_PREV_H };
  float px = card.x + PE_PREV_PAD, py = card.y + PE_PREV_PAD, pw = card.w - PE_PREV_PAD * 2.0f;
  int vidro = ajustes_vidro();
  RecPessoa cbuf;
  const RecPessoa *p = pessoaPrevia(&cbuf);
  if (vidro) {
    gfx_cor(card, PE_RAIO / card.h, GFX_TOK_RGB(NV_C_GLASS_SOLID), 0.86f * a);
    gfx_anel(card, PE_RAIO / card.h, 1.0f, 1.0f, 1.0f, 1.0f, 0.06f * a);
  } else {
    gfx_cor(card, PE_RAIO / card.h, GFX_TOK_RGB(NV_C_SOLID_INFO), a);
    gfx_anel(card, PE_RAIO / card.h, 1.0f, 1.0f, 1.0f, 1.0f, 0.06f * a);
  }
  if (p) {
    char l1[80], l2[64], sub[200], ctx[160], posters[3][NV_ARTE_URL_MAX];
    int np, k;
    float avD = 148.0f, yy = py;
    rec_identidade(p->nome, p->apelido, l1, sizeof l1, l2, sizeof l2);
    rec_avatar_estilo((GfxRect){ px, yy, avD, avD }, p->avatar, l1, p->pub, a, TXT_ILHA_TITULO);
    yy += avD + 24.0f;
    nomeComSelo(TXT_G28B, l1, p->selo, px, yy, pw, 1.0f, a);
    yy += 42.0f;
    sub[0] = 0;
    if (l2[0] && p->emComum > 0) {
      char cm[64];
      snprintf(cm, sizeof cm, i18n("%d títulos em comum"), p->emComum);
      snprintf(sub, sizeof sub, "%s  \xc2\xb7  %s", l2, cm);
    } else if (l2[0]) {
      snprintf(sub, sizeof sub, "%s", l2);
    } else if (p->emComum > 0) {
      snprintf(sub, sizeof sub, i18n("%d títulos em comum"), p->emComum);
    }
    if (sub[0]) {
      txt_desenhar_alpha(txtI(TXT_ILHA_CORPO, sub, pw), px, yy, a * 0.68f);
      yy += 36.0f;
    }
    contexto(ctx, sizeof ctx, p);
    if (ctx[0] && strcmp(ctx, sub) != 0) {
      txt_desenhar_alpha(txtI(TXT_ILHA_SUB, ctx, pw), px, yy, a * 0.62f);
      yy += 34.0f;
    } else if (p->generos) {
      yy += selosGeneros(px, yy + 2.0f, pw, p->generos, a) + 16.0f;
    }
    np = coletarPosteresPrevia(p, posters, 3);
    if (np > 0 && yy + 180.0f <= card.y + card.h - PE_PREV_PAD + 16.0f) {
      float pwCard = 144.0f, phCard = 216.0f, pgap = 16.0f;
      if (yy + phCard > card.y + card.h - PE_PREV_PAD) phCard = card.y + card.h - PE_PREV_PAD - yy;
      pwCard = phCard * (2.0f / 3.0f);
      for (k = 0; k < np; k++) {
        GfxRect pr = { px + (float)k * (pwCard + pgap), yy + 8.0f, pwCard, phCard };
        GLuint tex = tex_obter_larg(posters[k], pwCard);
        if (tex) {
          gfx_tex_aspect_atual = tex_aspecto(posters[k]);
          gfx_rect(pr, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, 14.0f / phCard, 1.0f, 1.0f, 1.0f, a);
          gfx_tex_aspect_atual = 0.0f;
        } else {
          gfx_cor(pr, 14.0f / phCard, GFX_TOK_RGB(vidro ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP),
                  GFX_TOK_A(vidro ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP) * a);
        }
      }
    } else if (p->generos && ctx[0]) {
      selosGeneros(px, yy + 8.0f, pw, p->generos, a);
    }
  } else {
    const char *meuNome = recomenda_meu_nome();
    const char *cod = recomenda_meu_codigo();
    const char *nm = (meuNome && meuNome[0]) ? meuNome : (rasc.apelido[0] ? rasc.apelido : i18n("Meu perfil"));
    char sub[128] = "";
    float avD = 148.0f, yy = py;
    rec_avatar_estilo((GfxRect){ px, yy, avD, avD }, "", nm, (cod && cod[0]) ? cod : "#self", a, TXT_ILHA_TITULO);
    yy += avD + 24.0f;
    txt_desenhar_alpha(txtI(TXT_G28B, nm, pw), px, yy, a);
    yy += 42.0f;
    if (rasc.publicado && rasc.apelido[0])
      snprintf(sub, sizeof sub, "@%s  \xc2\xb7  %s", rasc.apelido, i18n("Pesquisável"));
    else
      snprintf(sub, sizeof sub, "%s", i18n("Ninguém te acha ainda. Abra para ligar."));
    txt_desenhar_alpha(txtI(TXT_ILHA_CORPO, sub, pw), px, yy, a * 0.68f);
    yy += 42.0f;
    if (cod && cod[0]) {
      char cbuf2[96];
      snprintf(cbuf2, sizeof cbuf2, i18n("O seu código é %s"), cod);
      txt_desenhar_alpha(txtI(TXT_ILHA_SUB, cbuf2, pw), px, yy, a * 0.72f);
      yy += 38.0f;
    }
    if (rasc.generos) selosGeneros(px, yy + 6.0f, pw, rasc.generos, a);
  }
}

static void desenhaBarraAbas(float a) {
  static const char *const rots[ABA_N] = {
    "Buscar", "Adicionar por código", "Comunidade", "Gosto parecido",
    "Meu perfil", "Pedidos de amizade", "Bloqueadas"
  };
  int cnt[ABA_N];
  int i;
  float x = PE_SAFE_X, y = PE_ABAS_Y;
  for (i = 0; i < ABA_N; i++) cnt[i] = -1;
  { int np = recomenda_n_pedidos(), nb = recomenda_n_bloqueados();
    if (np > 0) cnt[ABA_PEDIDOS] = np;
    if (nb > 0) cnt[ABA_BLOQ] = nb; }
  plrui_seg_ex(rots, cnt, ABA_N, abaAtiva, abaPos, abaFocoAnim, x, y, a, 1);
  if (pnRegistrar) {
    float cx = x;
    for (i = 0; i < ABA_N; i++) {
      float wTot = plrui_seg_ex(rots, cnt, i + 1, abaAtiva, abaPos, 0.0f, -1.0f, 0.0f, 1.0f, 1);
      float wAnt = i > 0 ? plrui_seg_ex(rots, cnt, i, abaAtiva, abaPos, 0.0f, -1.0f, 0.0f, 1.0f, 1) : 0.0f;
      float segW = wTot - wAnt;
      if (segW < 40.0f) segW = 40.0f;
      ponteiro_alvo(cx, y, segW, 56.0f, ponteiroAbaFoco, ponteiroAbaAtivar, i, 0);
      cx += segW;
    }
  }
}

static void pessoas_desenharCorpo_(Uint32 agora);
#ifdef NV_TOUCH_UI
static float alturaIlha(void) {
  return NV_TELA_H;
}
#endif
#ifdef NV_TOUCH_UI
static void toqueRetomar(void) {
  if (toquerol_livre(&toque) && nL > 0) {
    float ponto = rolagem + toque.regiao.h * 0.35f;
    int i = 0;
    while (i + 1 < nL && linhaY[i + 1] <= ponto) i++;
    foco = i; acertarFoco();
  }
  toquerol_limpar(&toque);
}
#endif
// Pagina full-bleed 2.1 (gQn4N, 1920x1080).
void pessoas_desenhar(Uint32 agora) {
  quadroAgora = agora;
  ESCALA_SE_COUBER_INI(NV_TELA_W, NV_TELA_H);
  pessoas_desenharCorpo_(agora);
  ESCALA_SE_COUBER_FIM();
}
static void pessoas_desenharCorpo_(Uint32 agora) {
  float a = anim_suave(anim), cab = 0.0f, jh, hx = PE_SAFE_X, ly;
  int i;
  RecPessoa c;
  int temC = 0;
  if (anim < 0.01f) return;

  if (pagina == PG_CARTAO) { temC = recomenda_cartao(&c); cab = alturaCab(&c, temC); }
  jh = janelaH(cab);

  // Fundo ambiente full-bleed (sem caixa estreita central).
  gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f,
          GFX_TOK_RGB(NV_C_BG), (ajustes_vidro() ? 0.94f : 1.0f) * anim);
  if (ajustes_vidro()) {
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    gfx_luz_canto((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f,
                  260.0f, 120.0f, 920.0f, ar, ag, ab, 0.08f * a);
  }
  gfx_vidro_cobrir();

  pnRegistrar = aberto && anim > 0.99f && anim < 1.01f && !teclado_aberto();

  // Titulo em (96, 62) + barra segmentada horizontal de 7 abas em (96, 136).
  { const char *tit = (pagina == PG_CARTAO || pagina == PG_GEN) ? tituloDe() : "Adicionar pessoas";
    if (!tit[0]) tit = "Adicionar pessoas";
    txt_desenhar_alpha(txtI(TXT_ILHA_TITULO, tit, 900.0f), hx, PE_TIT_Y, a); }

  if (pagina != PG_CARTAO && pagina != PG_GEN) {
    desenhaBarraAbas(a);
  }

  // Cabecalho do cartao (quando aberto em detalhe)
  ly = PE_CORPO_Y;
  if (pagina == PG_CARTAO && temC) {
    desenhaCabCartao(hx, ly, &c, a);
    ly += cab;
  }

  // Coluna esquerda: busca + lista de resultados (1000 px em x=72..1072, nada abaixo de 1032).
  gfx_recorte(0.0f, ly - 8.0f, PE_PREV_X - 16.0f, jh + 16.0f);
  pnTopo = ly - 8.0f; pnBase = ly + jh + 8.0f;
#ifdef NV_TOUCH_UI
  if (pnRegistrar) {
    toquerol_vincular(&toque, (GfxRect){ PE_SAFE_X - PE_RECUO, ly, PE_INTERNO + PE_RECUO * 2.0f, jh },
                      gfx_escala(), 0.0f, fmaxf(0.0f, conteudoH - jh), 1, &rolagem);
    ponteiro_rolagem(toqueRolar);
  }
#endif
  for (i = 0; i < nL; i++) {
    float ry = ly + linhaY[i] - rolagem, h = alturaLinha(&linhas[i]);
    if (ry + h < ly - 8.0f || ry > ly + jh + 8.0f) continue;
    if (pnRegistrar && focavel(i)) {
      GfxRect r = linhas[i].tipo == T_BUSCA
                    ? (GfxRect){ hx, ry, PE_BUSCA_W, h }
                    : retLinha(hx, ry, h);
      ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, pnTopo, pnBase, ponteiroLinha, NULL, i, 0);
    }
    float itemA = ajustes_animacoes_reduzidas() ? 1 : revela_entra(1,
      revela_onda_atraso(0, i), 1 + (Uint32)(entradaItens * 1000));
    ry += (1 - itemA) * 18;
    float salvoA = a; a *= itemA;
    switch (linhas[i].tipo) {
      case T_PESSOA: desenhaPessoa(hx, ry, i, agora, a); break;
      case T_BUSCA:  desenhaBusca(hx, ry, i, a); break;
      case T_SECAO:  desenhaSecao(hx, ry, &linhas[i], a); break;
      case T_VAZIO:  desenhaVazio(hx, ry, &linhas[i], a); break;
      case T_ESQ:    desenhaEsq(hx, ry, a); break;
      default:       desenhaNav(hx, ry, i, a); break;
    }
    a = salvoA;
  }
  gfx_sem_recorte();

  // Coluna direita: cartao de previa do perfil (704 px em (1120, 232), raio 36, pad 40).
  desenhaPrevia(a);

  pnRegistrar = 0;
  desenhaRodape(hx, PE_LIM_Y - PE_RODAPE + 8.0f, a);
  teclado_desenhar(agora);
}
