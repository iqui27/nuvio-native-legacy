// A mesma folha no hub da TV e na lista compacta. Nao concede nada ao abrir:
// a permissao do perfil e a da sessao de traducao sao escolhas independentes.
#include <limits.h>

enum { TR_PERFIL = 1, TR_FALAS, TR_ORIGINAL, TR_OCUPADA, TR_SERVICO, TR_PRONTA,
       TR_ATIVA, TR_FALHA, TR_COTA, TR_REVOGAR, TR_ERRO_SALVAR };
enum { TR_SAIR, TR_GERAL_SIM, TR_TRADUZIR, TR_PARAR, TR_CONFIRMAR, TR_GERAL_NAO,
       TR_TODAS, TR_SEGUNDA, TR_REPETIR };
typedef struct { int id; const char *nome, *icone; } TrBotao;
typedef struct {
  const char *titulo, *texto;
  int n;
  TrBotao b[4];  // voltar, acao, desativar traducao, desligar IA
} TrTela;
static struct {
  int perfil, estado, geral, falas, foco, seq, intervalo;
  uint64_t sessao, identidade;
  unsigned long long conta;
  unsigned origem;
  char faixa[sizeof legExternaId];
  FtvMola f[4];
} tr;

// Cobertura da captura atual. A embutida pode receber mais falas entre lotes.
static const char *trProgresso(int titulo) {
  static char percentual[16], rotulo[256];
  IaLegTradStats dados;
  ialegtrad_stats(&dados);
  int publicada = legenda2_estado() == LEG2_ATIVA;
  const char *estado = !publicada ? i18n("Traduzindo…") :
                       titulo ? i18n("Tradução ativada") : i18n("Ativada");
  if (dados.cuesTotal <= 0) return estado;
  int porcentagem = (int)(100LL * dados.cuesTraduzidos / dados.cuesTotal);
  snprintf(percentual, sizeof percentual, "%d%%", porcentagem);
  if (!titulo) return percentual;
  snprintf(rotulo, sizeof rotulo, "%s · %s", estado, percentual);
  return rotulo;
}


// Escolha da faixa-base (#1538): o OK na lista seleciona a faixa e agenda a
// traducao — as falas ainda nao existem (addon baixando, embutida em
// extracao) e abrir a folha na hora caia na pagina "escolha em ingles" ou a
// virada de geracao a fechava sem traduzir. Quando a base passa a valer, a
// folha abre no fluxo certo — e e sempre a folha: consentimento so nasce na
// tela "Permitir o envio das falas?", nunca num atalho por fora.
// O pedido morre junto com o gesto: fechar a folha ou sair da coluna de
// legendas, escolher outra faixa (ou Desligada) e o estouro da espera
// cancelam; enquanto espera, o resumo da linha avisa.
#define TR_BASE_ESPERA_MS 45000
static int tradBasePendente;
static Uint32 tradBasePendenteDesde;

static void trAgendarBase(void) { tradBasePendente = 1; tradBasePendenteDesde = SDL_GetTicks(); }
static void trBasePendenteCancelar(void) { tradBasePendente = 0; }
static int trBasePendenteVivo(void) { return tradBasePendente; }

static void trBasePendenteQuadro(void) {
  int disp;
  if (!tradBasePendente) return;
  // Sem a folha de legendas aberta nao ha onde mostrar o consentimento:
  // melhor cancelar do que disparar a traducao minutos depois do gesto.
  if (!aberta || !modo) { tradBasePendente = 0; return; }
  if (SDL_GetTicks() - tradBasePendenteDesde > TR_BASE_ESPERA_MS) {
    tradBasePendente = 0;
    player_toast_ex(i18n("Não deu para baixar a legenda"), 4000, "aj_triangle-alert", PLR_TOM_FALHA);
    return;
  }
  disp = ialegtrad_disponibilidade();
  if (disp == IALEGTRAD_SEM_FAIXA) return;
  // A folha ja aberta pela propria pessoa nao consome o pedido: quando ela
  // fechar, as falas chegando ainda disparam o fluxo agendado.
  if (trPagina) return;
  tradBasePendente = 0;
  trAbrir();
}

static const char *trResumo(void) {
  if (player_id_canal()[0]) return NULL;
  if (tradBasePendente && ialegtrad_disponibilidade() == IALEGTRAD_SEM_FAIXA) return i18n("Aguardando as falas…");
  switch (ialegtrad_disponibilidade()) {
    case IALEGTRAD_BLOQUEADA: return NULL;
    // Sem faixa a escolha da base esta aberta (#1538): nao e "Indisponivel".
    case IALEGTRAD_SEM_FAIXA:
    case IALEGTRAD_DISPONIVEL: return i18n("Desativada");
    case IALEGTRAD_OCUPADA: return i18n("Segunda legenda");
    case IALEGTRAD_FALHA: return i18n("Falhou");
    case IALEGTRAD_ATIVA: return trProgresso(0);
    default: return i18n("Indisponível");
  }
}

static void trMostrar(int pagina) {
  tr.estado = ialegtrad_disponibilidade();
  if (tr.estado == IALEGTRAD_BLOQUEADA || player_id_canal()[0]) { trPagina = 0; return; }
  tr.geral = farolconsent_llm_ativo();
  tr.falas = ialegenda_consentimento();
  tr.intervalo = tr.estado == IALEGTRAD_COTA ? ialegenda_traducao_espera_s() : 0;
  tr.foco = 0;
  tr.seq = tr.seq < INT_MAX ? tr.seq + 1 : 1;
  memset(tr.f, 0, sizeof tr.f);
  tr.f[0].x = 1.0f;
  if (pagina) { trPagina = pagina; return; }
  switch (tr.estado) {
    case IALEGTRAD_SEM_FAIXA: trPagina = TR_ORIGINAL; break;
    case IALEGTRAD_OCUPADA: trPagina = TR_OCUPADA; break;
    case IALEGTRAD_ATIVA: trPagina = TR_ATIVA; break;
    case IALEGTRAD_FALHA: trPagina = TR_FALHA; break;
    case IALEGTRAD_COTA: trPagina = TR_COTA; break;
    case IALEGTRAD_DESLIGADA: trPagina = TR_SERVICO; break;
    case IALEGTRAD_DISPONIVEL: trPagina = !tr.geral ? TR_PERFIL : !tr.falas ? TR_FALAS : TR_PRONTA; break;
    default: trPagina = TR_SERVICO; break;
  }
}

// Uma mudanca de sessao, perfil ou faixa invalida inclusive um toque em curso.
// Se so o estado mudou (ex.: falhou em segundo plano), voltar ao foco seguro.
static int trValidar(void) {
  if (!trPagina) return 0;
  if (!aberta || !modo || tr.perfil != perfis_ativo() || tr.identidade != perfis_identidade_geracao() ||
      !tr.conta || tr.conta != farolconsent_identidade(NULL, NULL) ||
      tr.sessao != legenda2_sessao() || tr.origem != legenda_geracao() ||
      player_id_canal()[0] || strcmp(tr.faixa, legExternaId)) {
    trPagina = 0;
    return 0;
  }
  int espera = tr.estado == IALEGTRAD_COTA ? ialegenda_traducao_espera_s() : 0;
  // A contagem regressiva nao move o foco a cada segundo. Ao liberar
  // uma nova acao, invalidar toques antigos e voltar ao botao seguro.
  if (tr.estado != ialegtrad_disponibilidade() || tr.geral != farolconsent_llm_ativo() ||
      tr.falas != ialegenda_consentimento() || !!tr.intervalo != !!espera) trMostrar(0);
  else tr.intervalo = espera;
  return trPagina != 0;
}

static void trTraduzir(void) {
  int ok = ialegtrad_permitir(1);
  trMostrar(0);
  if (!ok && (trPagina == TR_FALAS || trPagina == TR_PRONTA)) trMostrar(TR_FALHA);
}

static void trAbrir(void) {
  if (!aberta || !modo || trPagina) return;
  tr.perfil = perfis_ativo();
  tr.identidade = perfis_identidade_geracao();
  tr.conta = farolconsent_identidade(NULL, NULL);
  if (!tr.conta) return;  // troca de provedor ainda em curso
  tr.sessao = legenda2_sessao();
  tr.origem = legenda_geracao();
  snprintf(tr.faixa, sizeof tr.faixa, "%s", legExternaId);
  trMostrar(0);
  if (trPagina == TR_PRONTA) trTraduzir();  // gesto explicito, sessao ja autorizada
}

static TrTela trTela(void) {
  TrTela t = {0};
#define BOTAO(ID, NOME, ICONE) t.b[t.n++] = (TrBotao){ID, i18n(NOME), ICONE}
  BOTAO(TR_SAIR, "Voltar", "pl_chevron-left");
  switch (trPagina) {
    case TR_PERFIL:
      t.titulo = i18n("Permitir IA neste perfil?");
      t.texto = i18n("O Nuvio pode enviar preferências e dados das faixas ao servidor para sugerir títulos e legendas. O envio das falas é uma escolha separada.");
      t.n = 0;
      BOTAO(TR_SAIR, "Agora não", "aj_x");
      BOTAO(TR_GERAL_SIM, "Permitir IA no perfil", "pl_check");
      return t;
    case TR_FALAS:
      t.titulo = i18n("Permitir o envio das falas?");
      t.texto = i18n("O Nuvio envia trechos da legenda em inglês para tradução. Áudio e vídeo ficam na TV. A permissão vale nesta sessão do perfil.");
      t.n = 0;
      BOTAO(TR_SAIR, "Só a original", "aj_captions");
      BOTAO(TR_TRADUZIR, "Permitir tradução", "aj_sparkles");
      break;
    case TR_REVOGAR:
      t.titulo = i18n("Desligar a IA neste perfil?");
      t.texto = i18n("Isso também desativa a tradução e as recomendações com IA. Suas legendas manuais continuam disponíveis.");
      t.n = 0;
      BOTAO(TR_SAIR, "Cancelar", "pl_chevron-left");
      BOTAO(TR_GERAL_NAO, "Desligar IA do perfil", "aj_shield-off");
      return t;
    case TR_ORIGINAL:
      t.titulo = i18n("Escolha uma legenda em inglês");
      t.texto = i18n("Para traduzir, selecione uma legenda externa em inglês no formato SRT ou VTT.");
      BOTAO(TR_TODAS, "Todas as legendas", "aj_list");
      break;
    case TR_OCUPADA:
      t.titulo = i18n("Segunda legenda em uso");
      t.texto = i18n("Para traduzir, desligue a segunda legenda. O Nuvio mantém sua escolha até você trocar.");
      BOTAO(TR_SEGUNDA, "Segunda legenda", "pl_layers-2");
      break;
    case TR_ATIVA:
    case TR_PRONTA:
      t.titulo = trPagina == TR_PRONTA ? i18n("Traduzir para português") : trProgresso(1);
      t.texto = i18n("A tradução usa a segunda legenda. Desativar a tradução interrompe o envio das falas e mantém a legenda original.");
      if (trPagina == TR_PRONTA) BOTAO(TR_TRADUZIR, "Traduzir para português", "aj_sparkles");
      break;
    case TR_COTA:
      t.titulo = i18n("Limite de tradução atingido");
      t.texto = i18n("As falas já traduzidas continuam disponíveis. A legenda original segue na tela.");
      if (!tr.intervalo) BOTAO(TR_REPETIR, "Tentar novamente", "aj_refresh-cw");
      break;
    case TR_FALHA:
      t.titulo = i18n("Não foi possível traduzir");
      t.texto = i18n("A legenda original continua na tela. Tente de novo ou desative a tradução.");
      BOTAO(TR_REPETIR, "Tentar novamente", "aj_refresh-cw");
      break;
    case TR_ERRO_SALVAR:
      t.titulo = i18n("Falhou");
      t.texto = i18n("Não foi possível salvar a escolha. Tente novamente.");
      BOTAO(TR_REPETIR, "Tentar novamente", "pl_chevron-right");
      return t;
    default:
      t.titulo = i18n("Indisponível");
      t.texto = i18n("A tradução está indisponível agora. Tente de novo mais tarde.");
      break;
  }
  if (tr.falas) BOTAO(TR_PARAR, "Desativar tradução", "aj_power");
  if (tr.geral) BOTAO(TR_CONFIRMAR, "Desligar IA do perfil", "aj_shield-off");
#undef BOTAO
  return t;
}

static void trAgir(int id) {
  switch (id) {
    case TR_SAIR:
      if (trPagina == TR_REVOGAR) trMostrar(0);
      else trPagina = 0;
      break;
    case TR_GERAL_SIM:
      if (!farolconsent_definir(FAROL_CONSENT_SIM)) trMostrar(TR_ERRO_SALVAR);
      else trMostrar(farolconsent_llm_ativo() ? 0 : TR_SERVICO);
      break;
    case TR_TRADUZIR:
      trTraduzir();
      break;
    case TR_REPETIR:
      if ((trPagina == TR_FALHA || trPagina == TR_COTA) && tr.geral && tr.falas && !tr.intervalo) trTraduzir();
      else trMostrar(0);
      break;
    case TR_PARAR:
      tradBasePendente = 0;
      if (ialegtrad_permitir(0)) trPagina = 0;
      else trMostrar(TR_ERRO_SALVAR);
      break;
    case TR_CONFIRMAR:
      trMostrar(TR_REVOGAR);
      break;
    case TR_GERAL_NAO:
      tradBasePendente = 0;
      // O Farol revoga as falas junto com o consentimento do perfil.
      if (farolconsent_definir(FAROL_CONSENT_SO_TV)) trPagina = 0;
      else trMostrar(TR_ERRO_SALVAR);
      break;
    case TR_TODAS:
    case TR_SEGUNDA:
      trPagina = 0;
      if (hub.pag) hubSair();
      if (id == TR_TODAS) legendasui_abrir_todas();
      else legendasui_abrir_segunda();
      break;
  }
}

static void trTecla(const SDL_Event *e) {
  int seq = tr.seq;
  if (e->type != SDL_KEYDOWN || !trValidar() || seq != tr.seq) return;
  SDL_Keycode k = e->key.keysym.sym;
  TrTela t = trTela();
  if (k == SDLK_UP && tr.foco > 0) tr.foco--;
  else if (k == SDLK_DOWN && tr.foco + 1 < t.n) tr.foco++;
  else if (!e->key.repeat && (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE)) trAgir(TR_SAIR);
  else if (!e->key.repeat && (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE)) trAgir(t.b[tr.foco].id);
}
static void trFocoPt(int i, int seq) {
  if (trValidar() && seq == tr.seq && i >= 0 && i < trTela().n) tr.foco = i;
}
static void trAtivarPt(int i, int seq) {
  if (!trValidar() || seq != tr.seq) return;
  TrTela t = trTela();
  if (i >= 0 && i < t.n) trAgir(t.b[i].id);
}

// O mesmo bloco mede e desenha cada traducao. Uma permissao nunca perde
// informacao para caber em uma linha ou depende de um texto ao passar o mouse.
static int trBaixa(void) { return NV_TELA_H < 760.0f; }
static float trLargura(void) {
  float w = trBaixa() ? 900.0f : telefoneui_ativo() ? IL_W : HB_W;
  return fminf(w, NV_TELA_W - 96.0f);
}
static float trBloco(TrTela t, GfxRect c, float a) {
  int baixa = trBaixa();
  TxtEstilo corpo = baixa ? TXT_G20M : TXT_G22M;
  float linha = baixa ? 26 : 31, topo = baixa ? 12 : 20;
  float x = c.x + 36, w = c.w - 72;
  float h = topo + txt_bloco_corta_bruto(baixa ? TXT_V2_LN_B : TXT_PAPEL_TITLE, t.titulo,
                                          GFX_TOK_BYTES(NV_C_GLASS_FG), x, c.y + topo, w, baixa ? 31 : 38, a, 3);
  h += baixa ? 6 : 10;
  h += txt_bloco_corta_bruto(corpo, t.texto, GFX_TOK_BYTES(NV_C_GLASS_FG),
                             x, c.y + h, w, linha, .80f * a, 9);
  if (trPagina == TR_COTA && tr.intervalo) {
    int s = tr.intervalo;
    char tempo[32];
    if (s >= 3600) snprintf(tempo, sizeof tempo, "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60);
    else snprintf(tempo, sizeof tempo, "%02d:%02d", s / 60, s % 60);
    float y = c.y + h + 8 + linha * .5f;
    if (a > 0) {
      ftv_icone("aj_clock", x, y, 24, 0, .88f, a);
      ftv_texto(corpo, i18n("Tempo restante"), x + 36, y, w - 168, 0, 0, .88f, a);
      ftv_texto(corpo, tempo, x + w, y, 128, 1, 0, 1, a);
    }
    h += linha + 8;
  }
  if (trPagina == TR_FALAS) {
    h += 8;
    h += txt_bloco_corta_bruto(corpo, i18n("O servidor pode reutilizar as traduções na sua conta por até 30 dias."),
                               GFX_TOK_BYTES(NV_C_GLASS_FG), x, c.y + h, w, linha, .80f * a, 5);
  }
  return h + (baixa ? 14 : 24);
}
static float trPasso(void) { return trBaixa() ? 64.0f : telefoneui_ativo() ? 92.0f : 80.0f; }
static float trAltura(float w) {
  TrTela t = trTela();
  return trBloco(t, (GfxRect){0, 0, w, 0}, 0) + t.n * trPasso() + 16;
}
static void trCorpo(GfxRect c, float a) {
  TrTela t = trTela();
  float passo = trPasso(), y = c.y + trBloco(t, c, a);
  for (int i = 0; i < t.n; i++) {
    GfxRect r = { c.x + 28, y + i * passo, c.w - 56, passo - 12 };
    ftv_foco(&tr.f[i], tr.foco == i, anim_dt_quadro);
    float f = tr.f[i].x, cy = r.y + r.h * .5f;
    if (a > .99f && ponteiro_ativo()) ponteiro_alvo(r.x, r.y, r.w, r.h, trFocoPt, trAtivarPt, i, tr.seq);
    ftv_item_ini(r, f);
    ftv_cartao(r, r.h * .5f, f, 4, a);
    ftv_icone(t.b[i].icone, r.x + 26, cy, 28, f, 1, a);
    ftv_texto(TXT_V2_LN, t.b[i].nome, r.x + 72, cy, r.w - 98, 0, f, 1, a);
    ftv_item_fim();
  }
}
