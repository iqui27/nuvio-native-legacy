// AJUSTES POR PERFIL (2.1): a folha do perfil, o administrador e o bloqueio.
//
// Incluido por ajustes.c ANTES da interacao (logica e teclas); o desenho mora em
// ajustes_ux_perfil_desenho.inc, depois de ajustes_ux_desenho.inc.
//
// QUEM E QUEM. O administrador e o perfil principal da conta (perfis_principal).
// Qualquer perfil nao infantil pode pedir uma acao de admin, mas ela so roda
// depois do PIN de administrador: o PIN do perfil principal na conta quando ele
// tem um; senao o PIN LOCAL desta TV (admin.c), que so o proprio principal pode
// criar. Perfil infantil nunca abre a folha de admin. O PIN vale ate sair dos
// Ajustes ou trocar de perfil (pfAdminOk guarda para QUAL perfil foi dado).
//
// BLOQUEIO. Perfil infantil com "travar ajustes" nao abre o menu: a tela inteira
// vira a folha de PIN. A conferencia roda a CADA QUADRO (pfTravado), nao so na
// entrada, e o desbloqueio vale para um perfil so: trocar de perfil de dentro dos
// Ajustes para um travado volta a travar na hora.
#include "admin.h"
#include "perfilregras.h"

enum { PF_FECHADA = 0, PF_MENU, PF_EDITAR, PF_COPIAR, PF_INFANTIL, PF_CONFIRMA, PF_BLOQUEIO, PF_LIMITES };
enum { PA_NADA = 0, PA_EDITAR, PA_COPIAR, PA_INFANTIL, PA_DESBLOQ, PA_LIMITES, PA_REMOVER_PIN, PA_TRAVAR };
enum { PL_SAIR_AJUSTES = 1, PL_EDITAR_OUTRO, PL_COPIAR, PL_RESTAURAR, PL_INFANTIL, PL_TERMINAR, PL_RESTAURAR_ED,
       PL_PERFIL, PL_COPIAR_AGORA, PL_SIM, PL_NAO, PL_DESBLOQ, PL_INFO, PL_REGRA };
#define PF_CAMPO (AJ_N + 7)     // stCampo da modal de PIN de administrador
#define PF_MAX 14

// Uma linha da folha. `icone` Lucide (NULL = sem), `valor` o texto a direita,
// `ligado` o interruptor (-1 = sem). PL_INFO e so leitura: o foco pula por ela.
typedef struct { char rot[96], apoio[120], valor[64]; const char *icone; int id, arg, marca, ativa, ligado; } PfLinha;

static int pfTela, pfFoco;
// O indice serve apenas para posicionar a linha. A chave sobrevive a reordenacao.
static struct { int tela, id, perfil, regra; } pfChave;
static int pfEditorRegra;
static int pfAlvoAnterior;
static int ajPenParentEditor;  // definido em ajustes_parental.inc
static void ajPenParentOpen(int rule);
static int ajPenParentEvent(SDL_Keycode key);
static int pfOrigem;                        // a linha do menu que abriu a lista (Back volta nela)
static int pfConfirmaAlvo;
static int pfConfirmaDe;                    // de que lista a confirmacao veio (PF_MENU ou PF_COPIAR)
static int pfConfirmaTipo;                  // PL_COPIAR ou PL_RESTAURAR ou PL_RESTAURAR_ED
static int pfMarca[CONTA_PERFIL_MAX + 1];   // checklist da copia, pelo profile_index real (1..MAX)
static char pfMarcaNome[CONTA_PERFIL_MAX + 1][sizeof ((ContaPerfil *)0)->nome];
static int pfRegrasAlvo;                    // o perfil infantil cujas regras a lista mostra (indice real)
static int pfPend, pfPendAlvo;              // acao esperando o PIN
static int pfPendDono, pfPendRegra;
static NvPerfilSessao pfPendSessao;
static char pfPendNome[sizeof ((ContaPerfil *)0)->nome];
static int pfAdminOk;                       // profile_index para o qual o PIN ja foi dado (0 = nenhum)
static int pfParentalTarget;
static int pfDesbloq;                       // perfil travado aberto nesta visita
static int pfFase;                          // 1 conta, 2 local, 3 criar, 4 repetir
static char pfPinNovo[ADMIN_PIN_MAX + 2];
static pthread_t admFio;
static atomic_int admEstado;                // 0 livre, 1 verificando, 2 aceito, 3 recusado, 4 sem rede
static int admFioVivo, admIdx, admPerfil;
static char admPin[24];

static const ContaPerfil *pfPerfil(int idx) {
  int i;
  for (i = 0; i < perfis_n(); i++) { const ContaPerfil *p = perfis_item(i); if (p && p->indice == idx) return p; }
  return NULL;
}
static const char *pfNome(int idx) {
  const ContaPerfil *p = pfPerfil(idx);
  return p ? p->nome : "";
}
static int pfEhAdmin(void) { return perfis_ativo() == perfis_principal(); }
static int pfTravado(void) {
  return perfil_ajustes_travados(perfis_ativo()) && pfDesbloq != perfis_ativo();
}
static int pfBloqueado(void) { return pfTravado() || pfTela == PF_BLOQUEIO; }
// 0 sem trava, 1 infantil, 2 infantil com ajustes travados (rotulo da lista).
static int pfEstadoInfantil(int idx) {
  return perfil_infantil(idx) ? (perfil_ajustes_travados(idx) ? 2 : 1) : 0;
}

static void pfWipePin(void) {
  // O fio apaga a propria copia depois da consulta.
  if (!admFioVivo) memset(admPin, 0, sizeof admPin);
  memset(pfPinNovo, 0, sizeof pfPinNovo);
  teclado_esquecer();
}

static int pfMarcado(const ContaPerfil *p) {
  int idx = p->indice;
  return idx >= 1 && idx <= CONTA_PERFIL_MAX && pfMarca[idx] && !strcmp(pfMarcaNome[idx], p->nome);
}

// A lista pode ser republicada durante o PIN. Nunca aplicar o pedido a outro slot.
static int pfPedidoAtual(void) {
  if ((!pfPend && !pfEditorRegra) || pfPendDono != perfis_ativo() || !nv_perfil_sessao_atual(pfPendSessao)) return 0;
  if (pfPend == PA_DESBLOQ) return 1;
  if (perfil_infantil_ativo()) return 0;
  if (!pfPendAlvo || pfPendAlvo == pfPendDono) return 1;
  const ContaPerfil *p = pfPerfil(pfPendAlvo);
  return p && !strcmp(p->nome, pfPendNome);
}

static int pfSemTeclado;   // quem pergunta tem o proprio teclado (ajustes_r2_pin.inc)
static void pfAbrirPin(const char *titulo, const char *dica) {
  if (pfSemTeclado) return;
  teclado_abrir_com(titulo, dica, ADMIN_PIN_MAX, "0123456789", NULL);
  teclado_tipo(TECLADO_TIPO_SENHA);
  teclado_mascarar(1);teclado_ocultar_contador(1);
  ajPinDono(pfFase==1?admIdx:perfis_ativo());
  stCampo = PF_CAMPO;
}

static int pfRegraAtual(void) {
  return pfEditorRegra && pfChave.tela == PF_INFANTIL && pfChave.id == PL_REGRA &&
         pfChave.perfil == pfParentalTarget && pfChave.regra == ajPenParentEditor &&
         perfil_infantil(pfParentalTarget) && pfPedidoAtual();
}

static void pfFimRegra(void) {
  if (!pfEditorRegra) return;
  ajPenParentEditor = -1;
  pfParentalTarget = pfAlvoAnterior;
  pfEditorRegra = 0;
}

static void pfFechar(void) {
  pfFimRegra();
  pfChave.tela = 0;
  pfTela = PF_FECHADA;
  pfFoco = 0;
}

static void pfExecutar(void) {
  int acao = pfPend, alvo = pfPendAlvo;
  pfPend = PA_NADA;
  if(acao==PA_DESBLOQ && admin_perfil_pin_definido(perfis_ativo())) { pfDesbloq=perfis_ativo();pfFechar();return; }
  if(acao==PA_TRAVAR) {
    int locked=perfil_ajustes_travados(alvo);
    if(!perfil_infantil(alvo)) { perfil_infantil_definir(alvo,1);ajustes_padroes_infantis(alvo); }
    perfil_ajustes_travar(alvo,!locked);pfFechar();
  }
  else if (acao == PA_LIMITES) {
    if (pfPendRegra >= 0) {
      if (pfTela != PF_INFANTIL || !perfil_infantil(alvo) || alvo == perfis_ativo()) return;
      pfAlvoAnterior = pfParentalTarget;
      pfParentalTarget = alvo;
      pfEditorRegra = 1;
      ajPenParentOpen(pfPendRegra);
      if (ajPenParentEditor < 0) pfFimRegra();
    } else {
      pfParentalTarget = alvo;
      pfFechar();
    }
  }
  else if (acao == PA_REMOVER_PIN) { admin_perfil_pin_remover(alvo);pfFechar();uxNotificar("PIN removido."); }
  else if (acao == PA_EDITAR) {
    if (ajustes_edicao_iniciar(alvo)) { pfFechar(); uxNotificar("Editando os ajustes de outro perfil. As mudanças valem só para ele."); }
    else uxNotificar("Não foi possível abrir os ajustes desse perfil.");
  } else if (acao == PA_COPIAR) {
    int i, ok = 0, falha = 0;
    for (i = 0; i < perfis_n(); i++) {
      const ContaPerfil *p = perfis_item(i);
      if (!p || p->indice == perfis_ativo() || p->indice < 1 || p->indice > CONTA_PERFIL_MAX) continue;
      if (pfMarcado(p)) {
        if (ajustes_copiar_perfil(perfis_ativo(), p->indice) >= 0) ok++;
        else falha++;
      }
    }
    memset(pfMarca, 0, sizeof pfMarca);
    pfFechar();
    uxNotificar(falha || !ok ? "Alguns ajustes não puderam ser copiados." : "Ajustes copiados. Quem recebeu pode mudar o que quiser.");
  } else if (acao == PA_INFANTIL) {
    int s = pfEstadoInfantil(alvo), prox = (s + 1) % 3;
    if (prox == 0) { perfil_ajustes_travar(alvo, 0); perfil_infantil_definir(alvo, 0); }
    else {
      perfil_infantil_definir(alvo, 1);
      if (prox == 1) perfil_ajustes_travar(alvo, 0);
      else perfil_ajustes_travar(alvo, 1);
      if (s == 0) ajustes_padroes_infantis(alvo);   // padroes seguros so ao MARCAR como infantil
    }
    // Se mexeu no proprio perfil e travou, o bloqueio entra na hora (ate o PIN).
  } else if (acao == PA_DESBLOQ) {
    pfDesbloq = perfis_ativo();
    pfFechar();
  }
}

// Pede a acao de admin: roda ja se o PIN desta visita vale, senao abre o PIN.
static void pfExigirAdmin(int acao, int alvo) {
  const ContaPerfil *pp = NULL;
  int i;
  if (perfil_infantil_ativo() && acao != PA_DESBLOQ) { uxNotificar("Indisponível em perfil infantil."); return; }
  if (atomic_load(&admEstado)) return;
  pfPend = acao;
  pfPendAlvo = alvo;
  pfPendDono = perfis_ativo();
  pfPendSessao = nv_perfil_sessao_ler();
  pfPendRegra = acao == PA_LIMITES && pfTela == PF_INFANTIL ? pfChave.regra : -1;
  snprintf(pfPendNome, sizeof pfPendNome, "%s", pfNome(alvo));
  if (!pfPedidoAtual()) { pfPend = PA_NADA; return; }
  if (pfAdminOk == perfis_ativo() && acao != PA_DESBLOQ) { pfExecutar(); return; }
  for (i = 0; i < perfis_n(); i++) { const ContaPerfil *p = perfis_item(i); if (p && p->indice == perfis_principal()) pp = p; }
  if(acao==PA_DESBLOQ && admin_perfil_pin_definido(perfis_ativo())) { pfFase=1;admIdx=perfis_ativo();pfAbrirPin("PIN do perfil","Digite o PIN para abrir os ajustes.");return; }
  if (pp && perfis_acesso_protegido(pp)) { pfFase = 1; admIdx = pp->indice; pfAbrirPin("PIN de administrador", "O PIN do perfil principal da conta."); return; }
  if (admin_pin_definido()) { pfFase = 2; pfAbrirPin("PIN de administrador", "O PIN de administrador desta TV."); return; }
  if (pfEhAdmin() && !perfil_infantil_ativo()) {
    pfFase = 3;
    pfAbrirPin("Crie o PIN de administrador", "De 4 a 8 números. Vale só nesta TV e protege os ajustes dos outros perfis.");
    return;
  }
  pfPend = PA_NADA;
  uxNotificar("Peça ao administrador (perfil principal) para criar o PIN de administrador.");
}

static int pfMudarInfantil(int ligado) {
  if (ligado == perfil_infantil_ativo()) return 1;
  pfExigirAdmin(PA_INFANTIL, perfis_ativo());
  return 1;
}

static void *admTrabalho(void *u) {
  int v = perfis_verificar_pin(admIdx, admPin);
  (void)u;
  memset(admPin, 0, sizeof admPin);
  atomic_store(&admEstado, v > 0 ? 2 : (v == 0 ? 3 : 4));
  return NULL;
}

// Texto digitado na modal de PIN. 1 quando reabriu a modal (segunda digitacao).
static int pfDigitado(const char *pin) {
  size_t n = strlen(pin), i;
  int digitos = 1;
  if (!pfPedidoAtual()) { pfWipePin(); pfPend = PA_NADA; return 0; }
  for (i = 0; i < n; i++) if (pin[i] < '0' || pin[i] > '9') digitos = 0;
  if (pfFase == 3) {
    if (!digitos || n < ADMIN_PIN_MIN || n > ADMIN_PIN_MAX) { pfWipePin(); pfPend = PA_NADA; uxNotificar("O PIN precisa ter de 4 a 8 números."); return 0; }
    snprintf(pfPinNovo, sizeof pfPinNovo, "%s", pin);
    teclado_esquecer();
    pfFase = 4;
    pfAbrirPin("Repita o PIN de administrador", "Digite o mesmo PIN de novo.");
    return 1;
  }
  if (pfFase == 4) {
    int igual = !strcmp(pin, pfPinNovo), gravou = igual && admin_pin_definir(pfPinNovo);
    pfWipePin();
    if (!igual) { pfPend = PA_NADA; uxNotificar("Os PINs não conferem."); return 0; }
    if (!gravou) { pfPend = PA_NADA; uxNotificar("Não foi possível guardar o PIN."); return 0; }
    pfAdminOk = perfis_ativo();
    uxNotificar("PIN de administrador criado.");
    pfExecutar();
    return 0;
  }
  if (pfFase == 2) {
    int ok = digitos && admin_pin_conferir(pin);
    pfWipePin();
    if (!ok) { pfPend = PA_NADA; uxNotificar("PIN incorreto"); return 0; }
    pfAdminOk = perfis_ativo();
    pfExecutar();
    return 0;
  }
  if (pfFase == 1) {
    admPerfil = perfis_ativo();
    if (!digitos || atomic_load(&admEstado) == 1) { pfWipePin(); pfPend = PA_NADA; return 0; }
    snprintf(admPin, sizeof admPin, "%s", pin);
    teclado_esquecer();
    if (admFioVivo) { pthread_join(admFio, NULL); admFioVivo = 0; }
    atomic_store(&admEstado, 1);
    if (pthread_create(&admFio, NULL, admTrabalho, NULL) != 0) { memset(admPin, 0, sizeof admPin); atomic_store(&admEstado, 4); }
    else admFioVivo = 1;
    return 0;
  }
  pfWipePin();
  return 0;
}

static void pfPinCancelado(void) { pfWipePin(); pfPend = PA_NADA; }

static void pfRecolher(void) {
  int e = atomic_load(&admEstado);
  if (e < 2) return;
  if (admFioVivo) { pthread_join(admFio, NULL); admFioVivo = 0; }
  atomic_store(&admEstado, 0);
  if (!pfPedidoAtual() || admPerfil != perfis_ativo()) { pfPend = PA_NADA; return; }
  if (e == 2) { pfAdminOk = perfis_ativo(); pfExecutar(); }
  else { pfPend = PA_NADA; uxNotificar(e == 3 ? "PIN incorreto" : "Sem conexão para conferir o PIN."); }
}

// Chamado a cada quadro dos Ajustes: o bloqueio de perfil infantil nunca depende
// de ter sido conferido na entrada.
static void pfVigiar(void) {
  pfRecolher();
  if (pfTravado() && pfTela != PF_BLOQUEIO) {
    ajustes_edicao_encerrar();
    uxCancelar();
    if (guiaAberto) guiaFechar();
    tourDescartar();
    triBuscaAuthOp = -1; triBuscaAuthSub = 0; triSheetModo = 0;
    pfFechar();
    pfTela = PF_BLOQUEIO;
  } else if (!pfTravado() && pfTela == PF_BLOQUEIO) pfFechar();
}

// A entrada nos Ajustes: o PIN e o desbloqueio valem por uma visita.
static void pfEntrada(void) {
  pfFechar();
  pfParentalTarget=0;
  pfAdminOk = 0; pfDesbloq = 0; pfPend = PA_NADA;
  memset(pfMarca, 0, sizeof pfMarca);
  if (pfTravado()) { tourDescartar(); pfTela = PF_BLOQUEIO; }
}
// A saida dos Ajustes encerra a edicao de outro perfil e o PIN.
static void pfSaida(void) {
  pfFechar();
  ajustes_edicao_encerrar();
  pfWipePin();
  pfAdminOk = 0; pfDesbloq = 0; pfPend = PA_NADA;
}

static void pfRotulo(PfLinha *l, int id, const char *rot, const char *apoio) {
  memset(l, 0, sizeof *l);
  l->id = id;
  l->ligado = -1;
  snprintf(l->rot, sizeof l->rot, "%s", rot);
  snprintf(l->apoio, sizeof l->apoio, "%s", apoio ? apoio : "");
}

// O estado de um perfil em palavras (apoio das linhas e do cartao).
static const char *pfEstadoTexto(int idx) {
  int s = pfEstadoInfantil(idx);
  return s == 2 ? "Infantil, ajustes travados" : s == 1 ? "Infantil" : "Comum";
}

// O perfil infantil cujas regras a lista de Perfil infantil mostra, pelo indice
// real: o da linha de perfil em foco quando e infantil; com o foco numa regra ou
// num perfil comum, fica o ultimo escolhido (pfRegrasAlvo), enquanto ainda for
// infantil e estiver na lista; senao o primeiro infantil. 0 = nenhum.
static int pfAlvoRegras(void) {
  int i, primeiro = 0, guardado = 0;
  for (i = 0; i < perfis_n(); i++) {
    const ContaPerfil *p = perfis_item(i);
    if (!p || p->indice == perfis_ativo() || p->indice < 1 || p->indice > CONTA_PERFIL_MAX) continue;
    if (perfil_infantil(p->indice)) {
      if (pfChave.id == PL_PERFIL && pfChave.tela == PF_INFANTIL && pfChave.perfil == p->indice) {
        pfRegrasAlvo = p->indice;
        return pfRegrasAlvo;
      }
      if (p->indice == pfRegrasAlvo) guardado = 1;
      if (!primeiro) primeiro = p->indice;
    }
  }
  if (!guardado) pfRegrasAlvo = primeiro;
  return pfRegrasAlvo;
}

// O valor de uma regra (perfilregras.h) como a linha mostra.
static void pfRegraValor(int regra, int v, char *dst, size_t n) {
  switch (regra) {
    case PR_TEMPO:
      if (!v) snprintf(dst, n, "%s", i18n("Sem limite"));
      else if (v % 60 == 0) snprintf(dst, n, i18n("%d h"), v / 60);
      else snprintf(dst, n, i18n("%d min"), v);
      break;
    case PR_IDADE:
      if (!v) snprintf(dst, n, "%s", i18n("Livre"));
      else snprintf(dst, n, i18n("Livre e %d anos"), v);
      break;
    case PR_BUSCA_LIVRE: snprintf(dst, n, "%s", i18n(v ? "Ligada" : "Desligada")); break;
    case PR_COMPRAS: snprintf(dst, n, "%s", i18n(v ? "Bloqueadas" : "Sim")); break;
    default:   // PR_FILMES: 0 = so a lista aprovada (perfil_regra_classif)
      if (!v) snprintf(dst, n, "%s", i18n("Só da lista aprovada"));
      else snprintf(dst, n, i18n("%d anos"), v);
      break;
  }
}

// As linhas da lista atual. Devolve quantas.
static int pfMontarLinhas(PfLinha *L) {
  int n = 0, i, outros = perfis_n() > 1;
  char b[160];
  if (pfTela == PF_MENU) {
    if (ajustes_edicao_perfil()) {
      snprintf(b, sizeof b, i18n("Terminar a edição de %s"), pfNome(ajustes_edicao_perfil()));
      pfRotulo(&L[n], PL_TERMINAR, b, "Volta para os seus ajustes"); L[n++].icone = "aj_log-out";
      snprintf(b, sizeof b, i18n("Restaurar o padrão de %s"), pfNome(ajustes_edicao_perfil()));
      pfRotulo(&L[n], PL_RESTAURAR_ED, b, "Só as opções do perfil, não as da TV"); L[n++].icone = "aj_rotate-ccw";
    } else if (perfil_infantil_ativo()) {
      pfRotulo(&L[n], PL_RESTAURAR, "Restaurar o padrão deste perfil", "Só as opções deste perfil"); L[n++].icone = "aj_rotate-ccw";
    } else {
      // O perfil em uso, so leitura: trocar de perfil e no seletor.
      pfRotulo(&L[n], PL_INFO, pfNome(perfis_ativo()), pfEhAdmin() ? "Administrador" : pfEstadoTexto(perfis_ativo()));
      L[n].icone = "aj_user"; L[n].arg = perfis_ativo();
      snprintf(L[n].valor, sizeof L[n].valor, "%s", i18n("Trocar no seletor"));
      n++;
      if (outros) { pfRotulo(&L[n], PL_EDITAR_OUTRO, "Editar ajustes de outro perfil", "Pede o PIN de administrador"); L[n++].icone = "aj_users"; }
      if (outros) { pfRotulo(&L[n], PL_COPIAR, "Copiar meus ajustes para…", "Aparência, player, home e legendas"); L[n++].icone = "aj_copy"; }
      pfRotulo(&L[n], PL_RESTAURAR, "Restaurar o padrão deste perfil", "Só as opções deste perfil"); L[n++].icone = "aj_rotate-ccw";
      if (outros) { pfRotulo(&L[n], PL_INFANTIL, "Perfil infantil e trava de ajustes…", "Pede o PIN de administrador"); L[n++].icone = "aj_baby"; }
    }
    return n;
  }
  if (pfTela == PF_EDITAR || pfTela == PF_COPIAR || pfTela == PF_INFANTIL || pfTela == PF_LIMITES) {
    int alvo = 0;
    for (i = 0; i < perfis_n() && n < PF_MAX - 3; i++) {
      const ContaPerfil *p = perfis_item(i);
      if (!p || p->indice < 1 || p->indice > CONTA_PERFIL_MAX) continue;
      if (pfTela != PF_LIMITES && p->indice == perfis_ativo()) continue;
      pfRotulo(&L[n], PL_PERFIL, p->nome, "");
      L[n].arg = p->indice;
      L[n].icone = "aj_user";
      if (pfTela == PF_COPIAR) L[n].marca = pfMarcado(p);
      if (pfTela == PF_INFANTIL) {
        snprintf(L[n].apoio, sizeof L[n].apoio, "%s", i18n(pfEstadoTexto(p->indice)));
        L[n].ligado = perfil_infantil(p->indice) ? 1 : 0;
        if (L[n].ligado) L[n].icone = "aj_baby";
      } else if (p->indice == perfis_principal()) snprintf(L[n].apoio, sizeof L[n].apoio, "%s", i18n("Administrador"));
      else if (perfil_infantil(p->indice)) snprintf(L[n].apoio, sizeof L[n].apoio, "%s", i18n("Infantil"));
      n++;
    }
    if (pfTela == PF_COPIAR) {
      int algum = 0;
      for (i = 0; i < n; i++) algum |= L[i].marca;
      pfRotulo(&L[n], PL_COPIAR_AGORA, "Copiar", algum ? NULL : i18n("Marque ao menos um perfil"));
      L[n].ativa = algum; n++;
    }
    // As regras do perfil infantil (perfilregras.h), com o nome de quem elas valem.
    if (pfTela == PF_INFANTIL && (alvo = pfAlvoRegras()) != 0) {
      static const char *const ROT[PR_N] = { "Tempo de tela por dia", "Classificação máxima", "Busca livre", "Compras e aluguéis", "Filmes" };
      static const char *const ICO[PR_N] = { "aj_timer", "aj_shield", "aj_search", "aj_shopping-bag", "aj_film" };
      for (i = 0; i < PR_N && n < PF_MAX; i++) {
        pfRotulo(&L[n], PL_REGRA, ROT[i], "");
        pfRegraValor(i, perfil_regra(alvo, i), L[n].apoio, sizeof L[n].apoio);
        snprintf(L[n].valor, sizeof L[n].valor, "%s", pfNome(alvo));
        L[n].icone = ICO[i]; L[n].arg = alvo; L[n].marca = i;
        n++;
      }
    }
    return n;
  }
  if (pfTela == PF_CONFIRMA) {
    pfRotulo(&L[n++], PL_SIM, pfConfirmaTipo == PL_COPIAR ? "Copiar" : "Restaurar", NULL);
    pfRotulo(&L[n++], PL_NAO, "Cancelar", NULL);
    return n;
  }
  if (pfTela == PF_BLOQUEIO) {
    pfRotulo(&L[n++], PL_DESBLOQ, "Digitar o PIN de administrador", NULL);
    pfRotulo(&L[n++], PL_SAIR_AJUSTES, "Sair dos ajustes", NULL);
    return n;
  }
  return 0;
}

static int pfFocavel(const PfLinha *l) { return l->id != PL_INFO; }
// O primeiro foco possivel a partir de `i` no sentido `d` (+1/-1); -1 se nenhum.
static int pfProximo(const PfLinha *L, int n, int i, int d) {
  for (; i >= 0 && i < n; i += d) if (pfFocavel(&L[i])) return i;
  return -1;
}
static void pfFocar(const PfLinha *linhas, int pos) {
  const PfLinha *l = &linhas[pos];
  pfFoco = pos;
  pfChave.tela = pfTela;
  pfChave.id = l->id;
  pfChave.perfil = l->arg;
  pfChave.regra = l->id == PL_REGRA ? l->marca : -1;
  if (pfTela == PF_INFANTIL && l->id == PL_PERFIL && l->ligado) pfRegrasAlvo = l->arg;
}

// Quando o alvo sumiu, o vizinho pode receber foco, mas nunca o OK destinado ao anterior.
static int pfLinhas(PfLinha *L) {
  int n = pfMontarLinhas(L), i;
  if (pfChave.tela == pfTela) {
    for (i = 0; i < n; i++) {
      if (L[i].id != pfChave.id || L[i].arg != pfChave.perfil) continue;
      if (L[i].id == PL_REGRA && L[i].marca != pfChave.regra) continue;
      pfFoco = i;
      return n;
    }
  }
  i = pfProximo(L, n, pfFoco, 1);
  if (i < 0) i = pfProximo(L, n, n - 1, -1);
  if (i >= 0) pfFocar(L, i);
  else pfChave.tela = 0;
  return n;
}

static void pfIr(int tela, int idFoco) {
  PfLinha L[PF_MAX];
  int n, i;
  pfTela = tela;
  pfChave.tela = 0;
  pfFoco = 0;
  n = pfLinhas(L);
  for (i = 0; i < n; i++) {
    if (L[i].id == idFoco && pfFocavel(&L[i])) { pfFocar(L, i); break; }
  }
}

static void pfAbrir(void) { pfOrigem = 0; pfIr(PF_MENU, 0); }

#ifdef AJUSTES_TESTE
static char pfHoraTeste[16];
void ajustes_teste_perfil_hora(const char *hhmm) {
  snprintf(pfHoraTeste, sizeof pfHoraTeste, "%s", hhmm ? hhmm : "");
}
void ajustes_teste_perfil_origem(void) { focarOpcao(AJ_PERFIL_ATIVO); }
int ajustes_teste_perfil_na_origem(void) { return !pfTela && focoOp == AJ_PERFIL_ATIVO; }
int ajustes_teste_perfil_foco(int *tela, int *arg, int *regra, int *total) {
  PfLinha L[PF_MAX];
  int n = pfLinhas(L);
  if (tela) *tela = pfTela;
  if (arg) *arg = n ? pfChave.perfil : 0;
  if (regra) *regra = n ? pfChave.regra : -1;
  if (total) *total = n;
  return n ? pfChave.id : 0;
}
#endif

static void pfEvento(SDL_Keycode k) {
  PfLinha L[PF_MAX];
  int anterior = pfChave.id, perfil = pfChave.perfil, regra = pfChave.regra;
  int tinhaFoco = pfChave.tela == pfTela;
  int n = pfLinhas(L), voltar = uxVoltar(k);
  if (pfPend && atomic_load(&admEstado)) {
    if (!voltar) return;
    pfPend = PA_NADA;
  }
  if (pfEditorRegra) {
    if (pfRegraAtual()) {
      ajPenParentEvent(k);
      if (ajPenParentEditor >= 0) return;
    }
    pfFimRegra();
    return;
  }
  if (tinhaFoco && uxOk(k) && (anterior != pfChave.id || perfil != pfChave.perfil || regra != pfChave.regra)) return;
  if (pfTela == PF_BLOQUEIO) {
    if (voltar) { sair = 1; return; }   // nunca fecha a folha sem PIN: sai dos Ajustes
  } else if (voltar) {
    // Back sobe um degrau e devolve o foco a linha que abriu o degrau de baixo.
    if (pfTela == PF_CONFIRMA) pfIr(pfConfirmaDe, pfConfirmaDe == PF_COPIAR ? PL_COPIAR_AGORA : pfConfirmaTipo);
    else if (pfTela == PF_MENU || pfTela == PF_LIMITES) pfFechar();
    else pfIr(PF_MENU, pfOrigem);
    return;
  }
  if (!n) return;
  // Na folha da TV a pergunta tem os botoes lado a lado.
  if (triBladeLayout() && (pfTela == PF_CONFIRMA || pfTela == PF_BLOQUEIO)) k = k == SDLK_LEFT ? SDLK_UP : k == SDLK_RIGHT ? SDLK_DOWN : k;
  if (k == SDLK_UP || k == SDLK_DOWN) {
    int d = k == SDLK_UP ? -1 : 1;
    int p = pfProximo(L, n, pfFoco + d, d);
    if (p >= 0) pfFocar(L, p);
  }
  else if (uxOk(k)) {
    const PfLinha *l = &L[pfFoco];
    switch (l->id) {
      case PL_SAIR_AJUSTES:
        sair = 1;
        break;
      case PL_EDITAR_OUTRO: pfOrigem = l->id; pfIr(PF_EDITAR, 0); break;
      case PL_COPIAR: memset(pfMarca, 0, sizeof pfMarca); pfOrigem = l->id; pfIr(PF_COPIAR, 0); break;
      case PL_INFANTIL: pfOrigem = l->id; pfRegrasAlvo = 0; pfIr(PF_INFANTIL, 0); break;
      case PL_RESTAURAR: case PL_RESTAURAR_ED:
        pfConfirmaAlvo = l->id == PL_RESTAURAR_ED ? ajustes_edicao_perfil() : perfis_ativo();
        pfConfirmaTipo = l->id; pfConfirmaDe = PF_MENU; pfIr(PF_CONFIRMA, PL_NAO); break;
      case PL_REGRA: pfExigirAdmin(PA_LIMITES, l->arg); break;
      case PL_TERMINAR: ajustes_edicao_encerrar(); pfFechar(); uxNotificar("Edição encerrada. Voltaram os seus ajustes."); break;
      case PL_PERFIL:
        if (pfTela == PF_LIMITES) pfExigirAdmin(PA_LIMITES, l->arg);
        else if (pfTela == PF_EDITAR) pfExigirAdmin(PA_EDITAR, l->arg);
        else if (pfTela == PF_INFANTIL) pfExigirAdmin(PA_INFANTIL, l->arg);
        else if (pfTela == PF_COPIAR) {
          pfMarca[l->arg] = !l->marca;
          snprintf(pfMarcaNome[l->arg], sizeof pfMarcaNome[l->arg], "%s", pfNome(l->arg));
        }
        break;
      case PL_COPIAR_AGORA:
        if (l->ativa) { pfConfirmaTipo = PL_COPIAR; pfConfirmaDe = PF_COPIAR; pfIr(PF_CONFIRMA, PL_NAO); }
        break;
      case PL_SIM:
        if (pfConfirmaTipo == PL_COPIAR) { pfIr(PF_COPIAR, PL_COPIAR_AGORA); pfExigirAdmin(PA_COPIAR, 0); }
        else {
          int alvo = pfConfirmaTipo == PL_RESTAURAR_ED ? ajustes_edicao_perfil() : perfis_ativo();
          int mudou;
          if (alvo != pfConfirmaAlvo || (pfConfirmaTipo == PL_RESTAURAR_ED && !pfPerfil(alvo))) {
            pfIr(PF_MENU, pfConfirmaTipo);
            uxNotificar("Não foi possível restaurar.");
            break;
          }
          // Restaurar o perfil que esta em edicao acontece DENTRO da edicao: valor[] e dele.
          if (alvo == ajustes_edicao_perfil() && alvo) {
            int i;
            mudou = 0;
            for (i = 0; i < AJ_N; i++) if (dePerfil(i) && valor[i] != valorPadrao[i]) { valor[i] = valorPadrao[i]; mudou++; }
            gravar(); reaplicarEfeitosPerfil();
          } else mudou = ajustes_restaurar_padrao_perfil(alvo);
          pfFechar();
          uxNotificar(mudou >= 0 ? "Padrão restaurado para este perfil." : "Não foi possível restaurar.");
        }
        break;
      case PL_NAO: pfIr(pfConfirmaDe, pfConfirmaDe == PF_COPIAR ? PL_COPIAR_AGORA : pfConfirmaTipo); break;
      case PL_DESBLOQ: pfExigirAdmin(PA_DESBLOQ, 0); break;
    }
  }
}

// O rotulo do chip do alto do indice: "Perfil: <nome>", ou "Editando: <nome>".
static void pfRotuloChip(char *dst, size_t n) {
  int ed = ajustes_edicao_perfil();
  const char *nome = pfNome(ed ? ed : perfis_ativo());
  if (!nome[0]) nome = i18n("Perfil");
  snprintf(dst, n, ed ? i18n("Editando: %s") : i18n("Perfil: %s"), nome);
}
