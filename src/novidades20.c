// GUIA DAS NOVIDADES DA 2.0 — ver novidades20.h.
//
// MEDIDAS: as das pranchas do Fluxo 09 (V01 a V04), em px de 1080p. Cada
// capitulo (V02) tem o titulo grande, uma frase, tres destaques e as acoes a
// esquerda; a direita, o palco de 1094x692 com a parte do app de que ele fala.
//
// CUSTO NA C9. A cena e desenhada num alvo proprio (gfx_mini_*) e CONGELA: so e
// redesenhada quando muda (capitulo, material, acento) e ate as artes e os
// textos dela chegarem. Na troca, a cena anterior fica no segundo alvo e as duas
// cruzam. Os dois alvos so existem com o guia aberto.
//
// AS CENAS moram em guiapecas.c, junto das que as dicas do controle usam: nao
// chamam home.c, detail.c nem streams.c — aqueles modulos sao estado global da
// tela.
//
// FOCO SEM CONTORNO (regra do Glass UI): o botao em foco e a pilula cheia no
// acento; o resto e neutro. Material (vidro/solido) e acento seguem Ajustes.
#include "novidades20.h"
#include "dicascontrole.h"
#include "novidadesfila.h"
#include "ajustes.h"
#include "anim.h"
#include "dados.h"
#include "gfx.h"
#include "guiapecas.h"
#include "relogiocap.h"
#include "idioma.h"
#include "idiomacod.h"
#include "ilha.h"
#include "layout.h"
#include "teclavoltar.h"
#include "perfiltv.h"
#include "ponteiro.h"
#include "tex_cache.h"
#include "text.h"
#include "telefonecartao.h"
#include "escala.h"
#include "menu.h"
#include "modal21.h"
#include "okgesto.h"
#include "papel_texto.h"
#include <time.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ------------------------------------------------------------------ dados
enum { DA = 1, DL = 2, DS = 4, DW = 8, DLIN = 16,
       DMAC = 1 << N20_DEV_MACOS, ALS = DA | DL | DS | DLIN | DMAC };
typedef struct { const char *ic, *t, *d; } Destaque;
typedef struct {
  const char *nome;
  int ess;                 // entra em "Só o que mudou"
  const char *tit, *txt;   // V02: titulo grande e frase
  Destaque i[3];
  const char *sum;         // linha do Resumo
} Cap;

// A ordem e a da prancha V03 ("Nova Home e Glass: capítulos 1 e 10", "Ilha do
// relógio e Dock: 2 e 4", "Nuvio Sense: 3", "Biblioteca, TV ao vivo e Salas: 5–9
// e 11"). A cena de cada um tem o mesmo indice em guiapecas.c.
static const Cap CAP[N20_NCAP] = {
  { "Nova Home", 1,
    "Uma Home mais calma, com luz própria.",
    "A arte ganha espaço e as fileiras aparecem aos poucos. O destaque acompanha o que você está olhando.",
    { { "aj_sparkles", "Luz adaptativa", "O fundo segue as cores do título em foco." },
      { "aj_panel-top", "Fileiras dinâmicas", "A Dinâmica mostra um pedaço da fileira de cima, pra você saber que dá pra subir." },
      { "aj_house", "Do seu jeito", "Escolha a ordem e o estilo de cada fileira." } },
    "Fileiras dinâmicas, luz adaptativa e uma tela mais calma." },
  { "A ilha do relógio", 1,
    "Um canto discreto para tudo ao vivo.",
    "Avisos, downloads e convites nascem do relógio no canto. Aperte OK na ilha para abrir — Voltar recolhe.",
    { { "aj_bell", "Avisos sem atrapalhar", "Novos episódios e convites aparecem de leve e se recolhem." },
      { "aj_download", "Progresso ao vivo de relance", "Downloads e atualizações mostram o andamento sem sair da tela." },
      { "aj_panel-right", "Expanda quando precisar", "Aperte OK em qualquer aviso — ou segure CH+ para o painel rápido." } },
    "Avisos, downloads e amigos reunidos em um canto." },
  { "Nuvio Sense", 1,
    "Peça do jeito que você fala.",
    "Diga o que quer ver em palavras comuns. O Sense procura e traz as opções para você escolher.",
    { { "aj_mic", "Peça em palavras comuns", "Digite ou fale, como diria a um amigo." },
      { "aj_sparkles", "Filtre por clima", "Leve, suspense, curto: combine até achar o certo." },
      { "aj_sliders-horizontal", "Corrija a reprodução", "Legenda, áudio ou fonte com problema? É só pedir." } },
    "Peça em palavras comuns, filtre por clima ou corrija a reprodução." },
  { "Salvos e Dock", 1,
    "O que você guarda, sempre por perto.",
    "Aperte CH+ em qualquer tela. A Dock abre à direita com Salvos, Avisos e o que você já começou.",
    { { "aj_bookmark", "Salvos organizados", "Ordene, agrupe e crie categorias ali mesmo." },
      { "aj_play", "Continue de onde parou", "O que ficou pela metade aparece no topo da lista." },
      { "aj_bell", "Avisos no mesmo lugar", "Recomendações de amigos e estreias chegam aqui." } },
    "Salvos, Avisos e o que você começou, à direita." },
  { "Biblioteca", 1,
    "Tudo o que é seu em uma tela.",
    "Filmes, séries, coleções e listas lado a lado, prontos para continuar.",
    { { "aj_layout-grid", "Filtros rápidos", "Tudo, Filmes, Séries ou Coleções em um toque." },
      { "aj_folder", "Listas e pastas", "Fixe as que você mais usa no começo." },
      { "aj_server", "Servidor da sua casa", "Jellyfin, Emby e Plex entram junto dos seus títulos." } },
    "Títulos, listas e servidores da casa em uma tela." },
  { "TV ao vivo", 1,
    "Um guia que parece TV.",
    "Canais, horários e prévia na mesma tela. Navegue sem perder o que está passando.",
    { { "aj_tv", "Grade com prévia", "Veja o canal antes de entrar em tela cheia." },
      { "aj_search", "Ache pelo programa", "Busque canais e programas pelo nome." },
      { "aj_calendar", "Jogos do dia", "As partidas aparecem juntas, com o canal de cada uma." } },
    "Grade com prévia, busca e jogos do dia." },
  { "Perfil e Diário", 1,
    "Sua história, registrada.",
    "Cada filme e episódio que você termina entra no Diário, com a data e a sua nota.",
    { { "aj_calendar", "Diário automático", "O que você assiste aparece sozinho, no dia certo." },
      { "aj_star", "Notas e listas", "Avalie, marque favoritos e monte as suas listas." },
      { "aj_users", "Um perfil para cada pessoa", "Histórico e ajustes separados, com PIN se quiser." } },
    "Diário automático, notas e perfis com PIN." },
  { "Assistir Juntos", 1,
    "Assista junto, cada um na sua casa.",
    "Abra uma sala e convide pelo código ou pelo QR. O vídeo começa ao mesmo tempo para todos.",
    { { "aj_users", "Sala privada", "Só entra quem tem o código ou o convite." },
      { "aj_message-square", "Reações e frases", "Comente na hora, sem parar o filme." },
      { "aj_smartphone", "Pelo celular também", "Quem está no celular conversa e pede uma pausa." } },
    "Sala privada, reações e celular na conversa." },
  { "Ajustes", 0,
    "Ajustes mais curtos, com prévia.",
    "Menos páginas, nomes mais claros e um exemplo ao lado de cada mudança.",
    { { "aj_eye", "Prévia antes de aplicar", "Veja o resultado sem mudar o valor salvo." },
      { "aj_search", "Busca nos ajustes", "Digite o que procura e vá direto à opção." },
      { "aj_sliders-horizontal", "Avançado à parte", "O que é técnico fica junto, fora do caminho." } },
    "Busca, prévia ao lado e o avançado à parte." },
  { "Vidro ou Sólido", 1,
    "Escolha o material da sua TV.",
    "O Vidro deixa a arte aparecer atrás dos painéis. O Sólido fecha os painéis e pesa menos.",
    { { "aj_image", "Vidro", "Painéis translúcidos, com a cor da arte por trás." },
      { "aj_square", "Sólido", "Painéis fechados, com leitura firme em qualquer cena." },
      { "aj_palette", "Cor de destaque", "Uma cor só para o foco e os botões." } },
    "Dois materiais e uma cor de destaque." },
  { "O que vem depois", 0,
    "O Nuvio continua crescendo.",
    "As próximas novidades chegam por aqui, sem você precisar procurar.",
    { { "aj_sparkles", "Atualizações na ilha", "O aviso aparece no relógio quando há versão nova." },
      { "aj_book-open", "Guia sempre à mão", "Reabra estes capítulos em Ajustes › Sobre e ajuda." },
      { "aj_message-square", "Conte o que falhou", "Envie um registro desta TV para quem mantém o app." } },
    "Avisos de versão nova e o guia sempre à mão." },
};

// O que so existe em alguns aparelhos: a terceira coluna do Resumo.
static const struct { const char *t; int so; } APARELHO[N20_NAPARELHO] = {
  { "Plugins", ALS }, { "P2P", ALS }, { "Opacidade do vidro e Vidro fosco", 0 },
  { "Zoom do trailer (Tizen .tpk)", DS }, { "AutoSync pelo áudio", DA },
  { "Cache de busca e volume até 200%", DA }
};

// ------------------------------------------------------------------ estado
static int aberto, decidido, novo, pedido, essencial, devForcado = -1;
static int lista[N20_NCAP + 3], nLista, idx;
static float capAltura[N20_NCAP];  // altura medida dos destaques; ver alturaCap
static int focoHero, focoCap, focoFim, saindo, focoSair;
static float entrada, troca = 1.0f, trocaMs = 160.0f;
static float cenaMs = MODAL21_TROCA_MS, cenaK = 1.0f;   // relogio da troca de tela e o alfa que a anterior tinha
static int cenaSai = -1;
static Modal21P5 telaP5, sairP5;
static int sairBlurCapturado;
#ifdef NV_TOUCH_UI
static TelefoneCartao n20Telefone;
#endif

// ------------------------------------------------------------------ aparelho
static int devBuild(void) {
#if defined(NV_TPK40)
  return N20_DEV_WGT;
#elif defined(NV_LINUX_DESKTOP) || (defined(__linux__) && !defined(__ANDROID__) && !defined(NV_ANDROID) && !defined(NV_WEBOS) && !defined(NV_TPK) && !defined(NV_TPK40))
  return N20_DEV_LINUX;
#elif defined(__APPLE__) && !defined(NV_IOS) && !defined(NV_WEBOS) && !defined(NV_TPK) && !defined(NV_ANDROID)
  return N20_DEV_MACOS;
#else
  switch (ptv_plataforma()) {
    case PTV_ANDROID: return N20_DEV_ANDROID;
    case PTV_TPK: return N20_DEV_TPK;
    case PTV_TIZEN: return N20_DEV_WGT;
    default: return N20_DEV_LG;
  }
#endif
}
static int dev(void) { return devForcado >= 0 && devForcado < N20_NDEV ? devForcado : devBuild(); }
static int temAqui(int so) { return !so || (so & (1 << dev())); }
static const char *devNome(void) {
  switch (dev()) {
    case N20_DEV_ANDROID: return "Android TV";
    case N20_DEV_TPK: return "Samsung Tizen 6+";
    case N20_DEV_WGT:
#if defined(NV_TPK40)
      return "Samsung Tizen 4–5";
#else
      return "Samsung .wgt";
#endif
    case N20_DEV_LINUX: return "Linux";
    case N20_DEV_MACOS: return "macOS";
    default: return "LG webOS";
  }
}

// ------------------------------------------------------------------ material
static int vid(void) { return ajustes_vidro(); }
static void icone(const char *n, GfxRect r, float a) { gfx_icone(r, n, GFX_TOK_RGB(NV_C_GLASS_FG), a); }
static void txtMeio(TxtLinha l, float x, float y, float h, float a) { txt_desenhar_alpha(l, x, y + (h - l.h) * 0.5f, a); }

// ------------------------------------------------------------------ lista de telas
static void montarLista(void) {
  int c, cur = idx >= 0 && idx < nLista ? lista[idx] : N20_HERO;
  nLista = 0;
  lista[nLista++] = N20_HERO;
  for (c = 0; c < N20_NCAP; c++) if (!essencial || CAP[c].ess) lista[nLista++] = c;
  lista[nLista++] = N20_RESUMO;
  lista[nLista++] = N20_FIM;
  for (idx = 0; idx < nLista; idx++) if (lista[idx] == cur) return;
  idx = 0;
}
static int tipo(void) { return lista[idx]; }
static int nCapsVis(void) { return nLista >= 3 ? nLista - 3 : 0; }
static int posCap(int c) { int i; for (i = 1; i < nLista - 2; i++) if (lista[i] == c) return i; return 0; }

static void irPara(int i) {
  if (i < 0) i = 0;
  if (i >= nLista) i = nLista - 1;
  if (i == idx) return;
  cenaSai = idx;
  { float s; modal21_troca(cenaMs, &s, &cenaK); }
  cenaMs = 0.0f;
  idx = i;
  if (ajustes_animacoes_reduzidas()) {
    trocaMs = 160.0f;
    troca = 1.0f;
  } else {
    if (troca >= 1.0f) trocaMs = 0.0f;
    troca = modal21_crossfade(trocaMs, 160.0f, 0);
  }
  focoFim = 0;
  focoCap = 0;
}

// ------------------------------------------------------------------ API simples
void novidades20_dir(const char *d) { gpc_dir(d); }
int  novidades20_aberto(void) { return aberto; }
int  novidades20_visivel(void) { return aberto || entrada > 0.002f || telaP5.estado != M21_FECHADO; }
int  novidades20_pedido(void) { int p = pedido; pedido = N20_PEDIU_NADA; return p; }
void novidades20_aparelho(int d) { devForcado = d; }
int  novidades20_dev(void) { return dev(); }
const char *novidades20_dev_nome(void) { return devNome(); }
int  novidades20_telas(void) { return nLista; }
int  novidades20_tela(void) { return idx; }
int  novidades20_tela_tipo(int i) { return i >= 0 && i < nLista ? lista[i] : N20_HERO; }
int  novidades20_essencial(void) { return essencial; }
int  novidades20_saindo(void) { return saindo; }
int  novidades20_sair_acoes(void) { return 2; }
int  novidades20_cap_atual(void) { return (idx >= 0 && idx < nLista && lista[idx] >= 0) ? posCap(lista[idx]) : 0; }
int  novidades20_caps_total(void) { return nCapsVis(); }
float novidades20_troca_alfa(void) { return troca; }
int  novidades20_foco(void) {
  if (saindo) return focoSair;
  int t = tipo();
  if (t == N20_HERO) return focoHero;
  if (t == N20_FIM) return focoFim;
  if (t >= 0) return focoCap;
  return 0;
}
const char *novidades20_cap_nome(int c) { return c >= 0 && c < N20_NCAP ? CAP[c].nome : ""; }
int  novidades20_disponivel(int item) {
  return item >= 0 && item < N20_NAPARELHO ? temAqui(APARELHO[item].so) : 0;
}
void novidades20_ir(int t) {
  if (t >= 0 && t < nLista) {
    idx = t;
    trocaMs = 160.0f;
    troca = 1.0f;
    focoFim = 0;
    focoCap = 0;
    if (telaP5.estado != M21_FECHADO) {
      telaP5.estado = M21_ABERTO;
      telaP5.p = 1.0f;
      telaP5.veuA = 1.0f;
      telaP5.alfaConteudo = 1.0f;
      telaP5.formaA = 1.0f;
      telaP5.curRect = telaP5.destino;
      telaP5.curRaio = telaP5.rDestino;
      entrada = 1.0f;
    }
  }
}
void novidades20_ir_animado(int t) { irPara(t); }
int novidades20_tela_estado(void) { return telaP5.estado; }
int novidades20_sair_estado(void) { return sairP5.estado; }

void novidades20_abrir(int n) {
  GfxRect orig = { 0 };
  if (!ilha_rect(&orig.x, &orig.y, &orig.w, &orig.h) || orig.w < 10.0f)
    orig = modal21_p5_origem_padrao();
  else { const float e = gfx_escala_ui(); orig.x *= e; orig.y *= e; orig.w *= e; orig.h *= e; }   // da camada da ilha para px reais
  if (!modal21_p5_abrir(&telaP5, MODAL21_FORMA_TELA, orig, orig.h * 0.5f,
                        (GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f,
                        1, 0, ajustes_animacoes_reduzidas()))
    return;
  aberto = 1;
  memset(capAltura, 0, sizeof capAltura);
  decidido = 1;
  novo = n ? 1 : 0;
  essencial = 0;
  idx = 0;
  montarLista();
  idx = 0;
  focoHero = 0; focoCap = 0; focoFim = 0; saindo = 0; focoSair = 0;
  sairBlurCapturado = 0;
  trocaMs = 160.0f;
  troca = 1.0f;
  cenaMs = MODAL21_TROCA_MS;
  memset(&sairP5, 0, sizeof sairP5);
  entrada = telaP5.alfaConteudo;
#ifdef NV_TOUCH_UI
  telefonecartao_limpar(&n20Telefone);
#endif
}

void novidades20_primeira_vez(void) {
  char *s;
  int f;
  if (decidido) return;
  decidido = 1;
  s = dados_ler(N20_ARQ);
  if (s) { free(s); return; }
  // A fila antiga ve tudo como visto; a marca da 1.8.0 tambem, para o cartao
  // dela nao aparecer depois deste guia.
  f = novidadesfila_preparar();
  dados_gravar(NF_ARQ_180, "1\n");
  dados_gravar(N20_ARQ, "1\n");
  novidades20_abrir(f == NF_NOVA);
}

void novidades20_suprimir(void) {
  char *s;
  if (decidido) return;
  decidido = 1;
  s = dados_ler(N20_ARQ);
  if (s) { free(s); return; }
  // O COMECAR da 2.1 (comecar.h) tomou o primeiro uso: a fila antiga fica
  // vista do mesmo jeito, mas o guia NAO abre sozinho — quem oferece o tour
  // e o Comecar, e o guia inteiro continua em Ajustes > Sobre e ajuda.
  novidadesfila_preparar();
  dados_gravar(NF_ARQ_180, "1\n");
  dados_gravar(N20_ARQ, "1\n");
}

static void fechar(const char *aviso, int oQue) {
  aberto = 0;
  saindo = 0;
  pedido = oQue;
  dados_gravar(N20_ARQ, "1\n");
  dicascontrole_depois_novidades();
  modal21_p5_fechar(&sairP5);
  modal21_p5_fechar(&telaP5);
  if (aviso) ilha_avisar("novidades20", ILHA_OK, "aj_book-open", i18n(aviso), 4500, 0);
}
#define AV_GUARDADO "Guardado em Ajustes › Sobre e ajuda › Novidades 2.0"
#define V04_CORPO   "Você pode terminar depois. O guia fica em Ajustes › Sobre e ajuda › Novidades da 2.0 e não abre mais sozinho."

static float medirPerguntaSairH(void) {
  float bodyH = txt_bloco_corta(TXT_PAPEL_BODY, V04_CORPO, GFX_TOK_BYTES(NV_C_GLASS_FG),
                                0.0f, 0.0f, MODAL21_PERGUNTA_W - 96.0f, 29.0f, 0.0f, 3);
  // HTzqN: cabeçalho de 40, corpo variável e 16 px acima das duas ações.
  return 48.0f + 40.0f + 24.0f + bodyH + 24.0f + 16.0f + MODAL21_BOTAO_H + 48.0f;
}

static void abrirSair(void) {
  GfxRect orig = { 0 };
  if (!ilha_rect(&orig.x, &orig.y, &orig.w, &orig.h) || orig.w < 10.0f)
    orig = modal21_p5_origem_padrao();
  else { const float e = gfx_escala_ui(); orig.x *= e; orig.y *= e; orig.w *= e; orig.h *= e; }   // da camada da ilha para px reais
  GfxRect dest = modal21_p5_destino_pergunta(medirPerguntaSairH());
  if (!modal21_p5_abrir(&sairP5, MODAL21_FORMA_PERGUNTA, orig, orig.h * 0.5f,
                        dest, (float)NV_R_ISLAND, 1, 0, ajustes_animacoes_reduzidas()))
    return;
  saindo = 1;
  focoSair = 0;
  sairBlurCapturado = 0;
}

static void fecharSair(void) {
  saindo = 0;
  modal21_p5_fechar(&sairP5);
}

// ------------------------------------------------------------------ teclas
static int nBotoesFim(void) { return 3; }
// Botoes da tela final (V03 / V01-C8): Pronto, Abrir guia de uso, Recomeçar.
// Em instalacao nova (`novo == 1`), "Abrir guia de uso" vem primeiro.
enum { BF_CONCLUIR = 0, BF_GUIA, BF_REVER };
static int botaoFim(int i) {
  if (novo) {
    if (i == 0) return BF_GUIA;
    if (i == 1) return BF_CONCLUIR;
    return BF_REVER;
  }
  if (i == 0) return BF_CONCLUIR;
  if (i == 1) return BF_GUIA;
  return BF_REVER;
}
static const char *rotuloFim(int b) {
  if (b == BF_GUIA) return "Abrir guia de uso";
  if (b == BF_CONCLUIR) return "Pronto";
  return "Recomeçar";
}
static void okFim(int b) {
  if (b == BF_GUIA) fechar(NULL, N20_PEDIU_GUIA);
  else if (b == BF_CONCLUIR) fechar("Pronto. O guia ficou em Sobre e ajuda.", N20_PEDIU_NADA);
  else irPara(0);
}
static void ativarAtalhoFim(int row) {
  if (row == 0) okFim(BF_GUIA);
  else if (row == 1) okFim(BF_REVER);
  else {
    fechar(NULL, N20_PEDIU_NADA);
    dicascontrole_abrir();
  }
}
static void okHero(int b) {
  if (b == 0) { essencial = 0; montarLista(); irPara(1); }
  else if (b == 1) { essencial = 1; montarLista(); irPara(1); }
  else fechar(AV_GUARDADO, N20_PEDIU_NADA);
}
static void okSair(int b) {
  // V04-C1: apenas 2 acoes — Continuar / Sair assim mesmo.
  if (b == 0) fecharSair();
  else fechar(AV_GUARDADO, N20_PEDIU_NADA);
}
static int ehAzul(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  int sc = e->key.keysym.scancode;
  return k == SDLK_s || sc == NV_SCANCODE_BLUE || sc == NV_SCANCODE_CH_UP || k == SDLK_PAGEUP;
}
void novidades20_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int t, ok;
  if (!e) return;
  if (e->type == SDL_KEYUP || okgesto_perdeu_foco(e)) {
    if (sairP5.estado != M21_FECHADO) modal21_p5_evento(&sairP5, e, NULL, NULL);
    if (telaP5.estado != M21_FECHADO) modal21_p5_evento(&telaP5, e, NULL, NULL);
    return;
  }
  if (!aberto || e->type != SDL_KEYDOWN || e->key.repeat) return;
  k = e->key.keysym.sym;
  ok = okgesto_tecla_ok(k);
  t = tipo();
  if (saindo) {
    if (sairP5.estado == M21_FECHADO) { saindo = 0; return; }
    if (sairP5.estado == M21_FECHANDO) return;
    if (nv_tecla_voltar(e)) { fecharSair(); return; }
    if (sairP5.alfaConteudo < 1.0f) {
      if (ok) modal21_p5_evento(&sairP5, e, NULL, NULL);
      return;
    }
    if (k == SDLK_LEFT && focoSair > 0) focoSair--;
    else if (k == SDLK_RIGHT && focoSair < 1) focoSair++;
    else if (ok && modal21_p5_pode_ativar(&sairP5)) okSair(focoSair);
    return;
  }
  if (telaP5.estado == M21_FECHANDO) return;
  if (nv_tecla_voltar(e)) {
    if (telaP5.estado != M21_ABERTO || telaP5.alfaConteudo < 1.0f) fechar(NULL, N20_PEDIU_NADA);
    else abrirSair();
    return;
  }
  if (telaP5.alfaConteudo < 1.0f) {
    if (ok) modal21_p5_evento(&telaP5, e, NULL, NULL);
    return;
  }
  if (ehAzul(e)) {
    if (idx >= nLista - 2) irPara(0); else irPara(nLista - 2);
    return;
  }
  if (t == N20_HERO) {
    if (k == SDLK_LEFT && focoHero > 0) focoHero--;
    else if (k == SDLK_RIGHT && focoHero < 2) focoHero++;
    else if (k == SDLK_DOWN) focoHero = (focoHero + 1) % 3;
    else if (k == SDLK_UP) focoHero = (focoHero + 2) % 3;
    else if (ok && modal21_p5_pode_ativar(&telaP5)) okHero(focoHero);
    return;
  }
  if (t == N20_FIM) {
    if (k == SDLK_LEFT) {
      if (focoFim >= 3) focoFim = 2;
      else if (focoFim > 0) focoFim--;
      else irPara(idx - 1);
    } else if (k == SDLK_RIGHT) {
      if (focoFim < 2) focoFim++;
      else if (focoFim == 2) focoFim = 3;
    } else if (k == SDLK_DOWN) {
      if (focoFim < 3) focoFim = 3;
      else if (focoFim < 5) focoFim++;
    } else if (k == SDLK_UP) {
      if (focoFim > 3) focoFim--;
      else if (focoFim == 3) focoFim = 2;
    } else if (ok && modal21_p5_pode_ativar(&telaP5)) {
      if (focoFim < 3) okFim(botaoFim(focoFim));
      else ativarAtalhoFim(focoFim - 3);
    }
    return;
  }
  if (t == N20_RESUMO) {
    if (k == SDLK_LEFT) irPara(idx - 1);
    else if (k == SDLK_RIGHT || (ok && modal21_p5_pode_ativar(&telaP5))) irPara(idx + 1);
    return;
  }
  if (k == SDLK_LEFT) {
    if (focoCap > 0) focoCap--; else irPara(idx - 1);
  } else if (k == SDLK_RIGHT) {
    if (focoCap < 2) focoCap++; else irPara(idx + 1);
  } else if (ok && modal21_p5_pode_ativar(&telaP5)) {
    if (focoCap == 0) irPara(idx + 1);
    else if (focoCap == 1) irPara(idx - 1);
    else irPara(nLista - 2);
  }
}

// ------------------------------------------------------------------ a cena (alvos)
static GfxMini mini[2];
static int miniCur, miniKey[2] = { -1, -1 }, miniPronto[2], miniVoltas[2], miniRenderCount;
static float miniCruza = 1.0f;
#define PEEK_W GPC_PALCO_W
#define PEEK_H GPC_PALCO_H
int novidades20_mini_renders(void) { return miniRenderCount; }
void novidades20_mini_renders_zerar(void) { miniRenderCount = 0; }
static int chaveCena(int c) {
  float r, g, b;
  ajustes_acento(&r, &g, &b);
  return (c * 2 + ajustes_vidro()) * 4096 + (int)(r * 15) * 256 + (int)(g * 15) * 16 + (int)(b * 15);
}
static void renderCena(int m, int c) {
  int pend0 = txt_pendentes;
  if (!gfx_mini_alvo(&mini[m], (int)PEEK_W, (int)PEEK_H)) { miniPronto[m] = 0; return; }
  miniRenderCount++;
  gpc_faltas = 0;
  gfx_mini_comecar(&mini[m], 0, 0, 1.0f);
  gfx_cor((GfxRect){ 0, 0, PEEK_W, PEEK_H }, 0, GFX_TOK_RGB(NV_C_GLASS_BG), 1);
  gpc_cena(c);
  gfx_mini_terminar();
  miniVoltas[m]++;
  miniPronto[m] = gpc_faltas == 0 && txt_pendentes == pend0 && miniVoltas[m] >= 2;
  if (miniVoltas[m] > 240) miniPronto[m] = 1;
}
static void peekEm(int c, GfxRect r, float raioPx, float a, int congelado) {
  int k = chaveCena(c);
  if (congelado) {
    int s = (miniKey[0] == k) ? 0 : (miniKey[1] == k ? 1 : (miniCur ^ 1));
    if (miniKey[s] != k) {
      miniKey[s] = k;
      miniPronto[s] = 0;
      miniVoltas[s] = 0;
    }
    if (!miniPronto[s]) renderCena(s, c);
    if (!mini[s].tex) {
      gfx_cor(r, raioPx / r.h, GFX_TOK_RGB(NV_C_SOLID_INFO), a);
      return;
    }
    gfx_mini_desenhar(&mini[s], r, raioPx, a);
    return;
  }
  if (miniKey[miniCur] != k) {
    if (miniKey[miniCur ^ 1] == k) {
      miniCur ^= 1;
      miniCruza = (troca < 1.0f || ajustes_animacoes_reduzidas()) ? 1.0f : 0.0f;
    } else {
      if (miniKey[miniCur] >= 0) {
        miniCur ^= 1;
        miniCruza = (troca < 1.0f || ajustes_animacoes_reduzidas()) ? 1.0f : 0.0f;
      }
      miniKey[miniCur] = k;
      miniPronto[miniCur] = 0;
      miniVoltas[miniCur] = 0;
    }
  }
  if (!miniPronto[miniCur]) renderCena(miniCur, c);
  if (!mini[miniCur].tex) {
    gfx_cor(r, raioPx / r.h, GFX_TOK_RGB(NV_C_SOLID_INFO), a);
    return;
  }
  if (troca >= 1.0f && miniCruza < 1.0f && mini[miniCur ^ 1].tex && miniKey[miniCur ^ 1] >= 0) {
    gfx_mini_desenhar(&mini[miniCur ^ 1], r, raioPx, a);
    gfx_mini_desenhar(&mini[miniCur], r, raioPx, a * anim_suave(miniCruza));
  } else {
    gfx_mini_desenhar(&mini[miniCur], r, raioPx, a);
  }
}
static void liberarMinis(void) {
  int i;
  for (i = 0; i < 2; i++) { if (mini[i].fbo) gfx_mini_liberar(&mini[i]); miniKey[i] = -1; miniPronto[i] = 0; }
}

void novidades20_atualizar(float dt, Uint32 agora) {
  int red = ajustes_animacoes_reduzidas();
  int sairAntes = (sairP5.estado != M21_FECHADO);
  (void)agora;
  modal21_p5_atualizar(&telaP5, dt);
  modal21_p5_atualizar(&sairP5, dt);
  if (sairP5.estado == M21_FECHADO) {
    saindo = 0;
    if (sairAntes) {
      sairBlurCapturado = 0;
      gfx_modal_blur_invalidar();
    }
  }
  if (telaP5.estado == M21_ABERTO) entrada = 1.0f;
  else if (telaP5.estado == M21_FECHADO) entrada = 0.0f;
  else entrada = telaP5.alfaConteudo;
  if (!aberto && telaP5.estado == M21_FECHADO) {
    if (mini[0].fbo || mini[1].fbo) liberarMinis();
    return;
  }
  if (red) {
    troca = 1.0f;
    trocaMs = 160.0f;
    if (cenaMs < MODAL21_TROCA_MS) cenaMs += modal21_troca_passo(dt, 1);
    miniCruza = 1.0f;
    return;
  }
  if (cenaMs < MODAL21_TROCA_MS) cenaMs += modal21_troca_passo(dt, 0);
  if (troca < 1.0f) {
    trocaMs += (dt > 0.0f ? dt * 1000.0f : 0.0f);
    troca = modal21_crossfade(trocaMs, 160.0f, 0);
  }
  if (miniCruza < 1.0f) {
    miniCruza += dt / 0.16f;
    if (miniCruza > 1.0f) miniCruza = 1.0f;
  }
}

// ================================================================== DESENHO
static void ponteiroNada(int a, int b) { (void)a; (void)b; }
static void ptHeroFoco(int b, int z) { (void)z; focoHero = b; }
static void ptHeroOk(int b, int z) { (void)z; focoHero = b; okHero(b); }
static void ptCapFoco(int b, int z) { (void)z; focoCap = b; }
static void ptCapOk(int b, int z) {
  (void)z;
  focoCap = b;
  if (b == 0) irPara(idx + 1);
  else if (b == 1) irPara(idx - 1);
  else irPara(nLista - 2);
}
static void ptFimFoco(int b, int z) { (void)z; focoFim = b; }
static void ptFimOk(int b, int z) { (void)z; focoFim = b; okFim(botaoFim(b)); }
static void ptFimAtalhoFoco(int b, int z) { (void)z; focoFim = 3 + b; }
static void ptFimAtalhoOk(int b, int z) { (void)z; focoFim = 3 + b; ativarAtalhoFim(b); }
static void ptSairFoco(int b, int z) { (void)z; focoSair = b; }
static void ptSairOk(int b, int z) { (void)z; focoSair = b; okSair(b); }
static void ptIr(int i, int z) { (void)z; irPara(i); }
static void ptResumoAvancar(int a, int z) { (void)a; (void)z; irPara(idx + 1); }
#ifdef NV_TOUCH_UI
static void ptLater(int a, int z) { (void)a; (void)z; fechar(AV_GUARDADO, N20_PEDIU_NADA); }
static void ptAcao(int a, int z) {
  (void)z;
  if (a == 0) irPara(idx - 1);
  else if (a == 1) irPara(idx + 1);
  else if (a == 2) irPara(idx + 1);
  else if (a == 3) abrirSair();
  else if (a == 4) { if (idx >= nLista - 2) irPara(0); else irPara(nLista - 2); }
}
#endif

static void cartaoSuperficie(GfxRect r, float raioPx, float a) {
  unsigned fill = vid() ? NV_C_GLASS_INFO : NV_C_SOLID_INFO;
  unsigned rim = vid() ? NV_C_GLASS_HIGHLIGHT : NV_C_ISLAND_SOLID_STROKE;
  float raio = r.h > 0.0f ? raioPx / r.h : 0.0f;
  if (raio > 0.5f) raio = 0.5f;
  gfx_cor(r, raio, GFX_TOK_RGB(fill), GFX_TOK_A(fill) * a);
  gfx_anel(r, raio, 1.0f, GFX_TOK_RGB(rim), GFX_TOK_A(rim) * a);
}


static void desenhaTopoTela(const char *tituloBruto, const char *metaBruta, int ocultarRelogio, float a) {
  TxtLinha tit = txt_linha_corta_bruta(TXT_PAPEL_DISPLAY, tituloBruto,
                                       GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 1080.0f);
  txtMeio(tit, 120.0f, 39.0f, 48.0f, a);
  if (metaBruta && metaBruta[0]) {
    TxtLinha meta = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, metaBruta,
                                          GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 480.0f);
    txtMeio(meta, 120.0f + (float)tit.w + 24.0f, 39.0f, 48.0f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
  }
  if (!ocultarRelogio) gpc_relogio(REL_DIR, REL_YC, a);
}

static void desenhaTrilhoInferior(int ativoCap, int concluido, const char *dirBruto, float a) {
  int total = nCapsVis();
  float dx = 120.0f, y = 1020.0f;
  for (int i = 0; i < total; i++) {
    float dw = (!concluido && i == ativoCap) ? 48.0f : 22.0f;
    unsigned cor = concluido
      ? NV_C_PRESSURE_OK
      : (i == ativoCap ? NV_C_GLASS_FG : (i < ativoCap ? NV_C_GLASS_FG_45 : NV_C_GLASS_HIGHLIGHT));
    float al = concluido ? a : a * (i == ativoCap ? 1.0f : GFX_TOK_A(cor));
    gfx_cor((GfxRect){ dx, y, dw, 5.0f }, 0.5f, GFX_TOK_RGB(cor), al);
    if (aberto && !saindo) ponteiro_alvo(dx - 2.0f, y - 14.0f, dw + 4.0f, 32.0f, ponteiroNada, ptIr, i + 1, 0);
    dx += dw + 8.0f;
  }
  if (dirBruto && dirBruto[0]) {
    TxtLinha dir = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, dirBruto,
                                         GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 520.0f);
    txt_desenhar_alpha(dir, 1850.0f - (float)dir.w, 1022.5f - (float)dir.h * 0.5f,
                       a * GFX_TOK_A(NV_C_GLASS_FG_66));
  }
}

// --- HERO (V01-C1..V01-C7)
static unsigned previaCor(unsigned cor, unsigned alfa, float a) {
  return (cor & ~255u) | (unsigned)(alfa * fminf(1, fmaxf(0, a)) + 0.5f);
}

// Pmu0Q / WpLqh. As miniaturas usam os cartazes da prancha, sem uma cópia
// rasterizada das telas. As legendas e as ações acompanham o idioma do app.
static void previaLegenda(GfxRect r, float raio, int cena,
                          const char *titulo, const char *subtitulo, float a) {
  static const float pos[3][3] = { {0.48f, 0.82f, 1}, {0, 0.72f, 1}, {0.32f, 0.72f, 1} };
  static const unsigned op[3][3] = { {0, 204, 242}, {38, 191, 245}, {0, 200, 247} };
  unsigned cores[3];
  for (int i = 0; i < 3; i++) cores[i] = previaCor(NV_C_GLASS_BG, op[cena][i], a);
  // Os véus precisam respeitar o raio da arte, inclusive durante a abertura.
  gfx_degrade(r, raio, 0, 3, pos[cena], cores);
  unsigned borda = vid() ? NV_C_GLASS_CHIP : NV_C_ISLAND_SOLID_STROKE;
  gfx_anel(r, raio / r.h, 1.0f, GFX_TOK_RGB(borda), GFX_TOK_A(borda) * a);
  float pad = cena ? 22.0f : 26.0f, largura = r.w - 2 * pad;
  float y = r.y + r.h - (cena ? 68.0f : 70.0f);
  TxtLinha t = txt_linha_corta(TXT_PAPEL_LABEL_S, titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, largura);
  TxtLinha s = txt_linha_corta(TXT_VOD_14M, subtitulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, largura);
  txt_desenhar_alpha(t, r.x + pad, y, a);
  txt_desenhar_alpha(s, r.x + pad, y + (cena ? 25.0f : 26.0f), a * GFX_TOK_A(NV_C_GLASS_FG_66));
}

static void previaHome(GfxRect r, float a) {
  static const char *const capas[] = {
    "guia20/oppenheimer-poster.jpg", "guia20/pulp-fiction-poster.jpg",
    "guia20/the-batman-poster.jpg", "guia20/dune-part-two-poster.jpg",
    "guia20/interstellar-poster.jpg", "guia20/past-lives-poster.jpg"
  };
  gfx_sombra_caixa(r, NV_R_PANEL, 0, 24, 56, previaCor(NV_C_FLOW00_SHADOW, 128, a));
  gpc_img("guia20/past-lives-hero.jpg", r, NV_R_PANEL, a);
  const float pos[] = { 0, 0.35f, 0.75f };
  const unsigned cores[] = { previaCor(NV_C_GLASS_BG, 247, a), previaCor(NV_C_GLASS_BG, 165, a),
                             previaCor(NV_C_GLASS_BG, 0, a) };
  gfx_degrade(r, NV_R_PANEL, 1, 3, pos, cores);
  const float base[] = { 0.25f, 0.67f };
  const unsigned sombra[] = { previaCor(NV_C_GLASS_BG, 0, a), previaCor(NV_C_GLASS_BG, 210, a) };
  gfx_degrade(r, NV_R_PANEL, 0, 2, base, sombra);
  float x = r.x + 68.0f;
  gpc_marca("guia20/past-lives-logo.png", x + 34, r.y + 30, 220, 70, a);
  char duracao[48], meta[256];
  snprintf(duracao, sizeof duracao, i18n("%d h %02d"), 1, 46);
  snprintf(meta, sizeof meta, "%s · %s · %s · 2023 · %s", i18n("Filme"), i18n("Drama"), i18n("Romance"), duracao);
  TxtLinha info = txt_linha_corta_bruta(TXT_VOD_14M, meta, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 430);
  txt_desenhar_alpha(info, x, r.y + 108, a);
  TxtLinha cta = txt_linha_corta(TXT_PAPEL_MIN, "Ver título", GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 216);
  GfxRect botao = { x, r.y + 196.0f, fmaxf(154, cta.w + 28.0f), 32 };
  unsigned bg = vid() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
  gfx_cor(botao, 0.5f, GFX_TOK_RGB(bg), GFX_TOK_A(bg) * a);
  txtMeio(cta, x + (botao.w - cta.w) * 0.5f, botao.y, botao.h, a);
  TxtLinha fila = txt_linha_corta(TXT_PAPEL_CAPTION_STRONG, "Mais bem avaliados",
                                  GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 620);
  txt_desenhar_alpha(fila, x, r.y + 315, a);
  for (int i = 0; i < 6; i++) {
    float margem = i == 1 ? 4.0f : 0.0f;
    GfxRect capa = { x + i * 140.0f - margem, r.y + 345.0f - margem,
                     121.0f + 2.0f * margem, 182.0f + margem };
    gpc_img(capas[i], capa, NV_R_COMPACT, a);
  }
  previaLegenda(r, NV_R_PANEL, 0, "01 · Nova Home", "Fileiras dinâmicas · Luz adaptativa", a);
}

static void previaIlha(GfxRect r, float a) {
  gpc_img("guia20/andor-hero.jpg", r, NV_R_TILE, a);
  previaLegenda(r, NV_R_TILE, 1, "02 · A ilha do relógio", "Status ao vivo em um canto", a);
  TxtLinha aviso = txt_linha_corta(TXT_VOD_14S, "Novo episódio de Andor",
                                    GFX_TOK_BYTES(NV_C_GLASS_FG), 255, r.w - 92.0f);
  float w = fmaxf(224.0f, aviso.w + 61.0f);
  GfxRect ilha = { r.x + r.w - w, r.y + 18, w, 38 };
  unsigned bg = vid() ? NV_C_GLASS_ISLAND : NV_C_ISLAND_SOLID_FILL_MODAL;
  unsigned borda = vid() ? NV_C_STROKE_SOFT : NV_C_ISLAND_SOLID_STROKE;
  gfx_sombra_caixa(ilha, 19, 0, 8, 20, previaCor(NV_C_FLOW00_SHADOW, 128, a));
  gfx_cor(ilha, 0.5f, GFX_TOK_RGB(bg), GFX_TOK_A(bg) * a);
  gfx_anel(ilha, 0.5f, 1, GFX_TOK_RGB(borda), GFX_TOK_A(borda) * a);
  gfx_cor((GfxRect){ ilha.x + 14, ilha.y + 15.5f, 7, 7 }, 0.5f, GFX_TOK_RGB(NV_C_SKY), a);
  txtMeio(aviso, ilha.x + 29, ilha.y, ilha.h, a);
  GfxRect av = { ilha.x + w - 24, ilha.y + 7, 24, 24 };
  gfx_cor(av, 0.5f, GFX_TOK_RGB(NV_C_PROFILE_1), a);
  TxtLinha ini = txt_linha_bruta(TXT_PAPEL_MIN, "A", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  txtMeio(ini, av.x + (av.w - ini.w) * 0.5f, av.y, av.h, a);
}

static void previaSense(GfxRect r, float a) {
  static const char *const capas[] = {
    "guia20/arrival-poster.jpg", "guia20/past-lives-poster.jpg",
    "guia20/reservoir-dogs-poster.jpg", "guia20/talk-to-me-poster.jpg",
    "guia20/smile-poster.jpg"
  };
  const float pos[] = {0, 0.6f};
  const unsigned cores[] = { previaCor(NV_C_PROFILE_1, 170, a), previaCor(NV_C_GLASS_BG, 255, a) };
  gfx_cor(r, NV_R_TILE / r.h, GFX_TOK_RGB(NV_C_GLASS_BG), a);
  gfx_degrade(r, NV_R_TILE, 0, 2, pos, cores);
  char msg[96];
  snprintf(msg, sizeof msg, i18n("%d títulos curtos"), 5);
  TxtLinha t = txt_linha_corta_bruta(TXT_PAPEL_MIN, msg, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, r.w - 36);
  txt_desenhar_alpha(t, r.x + 16, r.y + 6, a);
  for (int i = 0; i < 5; i++) {
    gpc_img(capas[i], (GfxRect){ r.x + 8 + 78.0f * i, r.y + 28, 68, 102 }, NV_R_COMPACT * 0.5f, a);
  }
  previaLegenda(r, NV_R_TILE, 2, "03 · Nuvio Sense", "Descoberta e correções guiadas", a);
}

static void desenhaPreviaV01(float a) {
  previaHome((GfxRect){870, 203.5f, 980, 528}, a);
  previaIlha((GfxRect){870, 749.5f, 481, 214}, a);
  previaSense((GfxRect){1369, 749.5f, 481, 214}, a);
}

static void acoesGuia(float bx, float by, float wCol, const char *const R[3],
                      const float base[3], int foco, PonteiroFn focar, PonteiroFn ativar, float a) {
  // Reserve o tamanho do botão focado também em repouso. O ponteiro e o
  // controle usam a mesma fileira, limitada à largura da coluna em cada idioma.
  float extra[3], soma = 0, livre = wCol - 2 * 14.0f;
  for (int i = 0; i < 3; i++) {
    float texto = modal21_botao_largura(R[i], NULL) - 2 * MODAL21_BOTAO_PAD_X;
    extra[i] = fmaxf(0, texto + 24.0f - base[i]);
    soma += extra[i];
    livre -= base[i];
  }
  for (int i = 0; i < 3; i++) {
    float bw = base[i] + extra[i] * (soma > livre ? livre / soma : 1.0f);
    modal21_botao((GfxRect){ bx, by, bw, MODAL21_BOTAO_H },
                  R[i], NULL, foco == i && !saindo, MODAL21_BTN_NORMAL, a);
    if (aberto && !saindo) ponteiro_alvo(bx, by, bw, MODAL21_BOTAO_H, focar, ativar, i, 0);
    bx += bw + 14.0f;
  }
}

static void telaHero(float a, int ocultarRelogio) {
  static const char *const HIL[3] = { "Nova Home e Glass", "A ilha do relógio", "Nuvio Sense" };
  static const char *const HID[3] = {
    "Fileiras dinâmicas, luz adaptativa e uma tela mais calma.",
    "Avisos, downloads e amigos reunidos em um canto.",
    "Peça em palavras comuns, filtre por clima ou corrija a reprodução."
  };
  static const char *const HIC[3] = { "aj_sparkles", "aj_timer", "aj_wand-sparkles" };
  static const char *const R[3] = { "Iniciar guia", "Só o que mudou", "Ver depois" };
  char meta[96];
  snprintf(meta, sizeof meta, i18n("%d capítulos · ~4 min"), nCapsVis());
  desenhaTopoTela(i18n("Novidades do Nuvio 2.0"), meta, ocultarRelogio, a);

  float x = 120.0f, wCol = 678.0f, y = 326.5f;
  y += txt_bloco_corta(TXT_PAPEL_HERO, "Nova Home, ilha do relógio e Sense.",
                       GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, wCol, 57.0f, a, 3) + 16.0f;
  y += txt_bloco_corta(TXT_PAPEL_BODY_L,
                       novo ? "Boas-vindas ao Nuvio 2.0. Pare quando quiser — o guia fica em Ajustes › Sobre e ajuda."
                            : "Explore o que mudou no seu ritmo. Pare quando quiser — este guia fica em Ajustes › Sobre e ajuda.",
                       GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, wCol, 32.0f,
                       a * GFX_TOK_A(NV_C_GLASS_FG_66), 3) + 36.0f;

  // V01: ancore os destaques na mesma altura nos dois materiais. Traduções
  // com mais linhas empurram o bloco e os alvos dos botões em conjunto.
  y = fmaxf(y, 556.5f);
  for (int i = 0; i < 3; i++) {
    GfxRect disco = {x, y + 1, 46, 46};
    unsigned cor = vid() ? NV_C_GLASS_SEG : NV_C_SOLID_CHIP;
    gfx_cor(disco, 0.5f, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
    gfx_anel(disco, 0.5f, 1, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * a);
    icone(HIC[i], (GfxRect){ x + 13.0f, y + 14.0f, 20.0f, 20.0f }, a);
    TxtLinha lt = txt_linha_corta(TXT_PAPEL_LABEL_S, HIL[i],
                                  GFX_TOK_BYTES(NV_C_GLASS_FG), 255, wCol - 64.0f);
    TxtLinha ld = txt_linha_corta(TXT_PAPEL_CAPTION, HID[i],
                                  GFX_TOK_BYTES(NV_C_GLASS_FG), 255, wCol - 64.0f);
    txtMeio(lt, x + 64, y, 22, a);
    txtMeio(ld, x + 64, y + 26, 22, a * GFX_TOK_A(NV_C_GLASS_FG_66));
    y += 70.0f;
  }

  static const float base[3] = {214, 244, 138};
  acoesGuia(x, y + 18.0f, wCol, R, base, focoHero, ptHeroFoco, ptHeroOk, a);
  desenhaPreviaV01(a);
}

// --- CAPITULO (V02)
// Tres destaques: disco de 46 com o icone, titulo e uma ou duas linhas.
static float destaque(const Destaque *d, float x, float y, float w, float a) {
  unsigned cor = vid() ? NV_C_GLASS_SEG : NV_C_SOLID_CHIP;
  float h = 26.0f + txt_bloco_corta(TXT_PAPEL_CAPTION, d->d, GFX_TOK_BYTES(NV_C_GLASS_FG),
                                    x + 64.0f, y + 26.0f, w - 64.0f, 22.0f, a * GFX_TOK_A(NV_C_GLASS_FG_66), 2);
  if (h < 48.0f) h = 48.0f;
  if (a > 0.0f) {
    GfxRect disco = { x, y + (h - 46.0f) * 0.5f, 46.0f, 46.0f };
    gfx_cor(disco, 0.5f, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
    gfx_anel(disco, 0.5f, 1.0f, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * a);
    icone(d->ic, (GfxRect){ x + 13.0f, disco.y + 13.0f, 20.0f, 20.0f }, a);
    txtMeio(txt_linha_corta(TXT_PAPEL_LABEL_S, d->t, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 64.0f),
            x + 64.0f, y - 1.0f, 22.0f, a);
  }
  return h;
}
// A coluna inteira, medida (a = 0) ou desenhada. Devolve a altura ate as acoes.
static float colunaCap(const Cap *C, float x, float y, float w, float a) {
  float y0 = y;
  y += txt_bloco_corta(TXT_PAPEL_HERO, C->tit, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, w + 14.0f, 57.0f, a, 3) + 19.0f;
  y += txt_bloco_corta(TXT_PAPEL_BODY_L, C->txt, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, w, 32.0f,
                       a * GFX_TOK_A(NV_C_GLASS_FG_88), 4) + 33.0f;
  for (int i = 0; i < 3; i++) y += destaque(&C->i[i], x, y, w, a) + 20.0f;
  return y + 16.0f - y0;
}
// A quebra de linha depende do idioma e da fonte da interface; a fonte importada
// guarda a mesma familia ao trocar de arquivo, e por isso novidades20_abrir zera.
static float alturaCap(int c) {
  static int idioma = -1, familia = -1;
  float *h = capAltura;
  if (idioma != ajustes_idioma() || familia != (int)txt_fonte_interface()) {
    idioma = ajustes_idioma(); familia = (int)txt_fonte_interface();
    memset(capAltura, 0, sizeof capAltura);
  }
  if (h[c] <= 0.0f) h[c] = colunaCap(&CAP[c], 0.0f, 0.0f, 576.0f, 0.0f);
  return h[c];
}
static void telaCap(int c, float a, int ocultarRelogio, int congelado) {
  static const char *const B[3] = { "Próximo", "Anterior", "Ir ao resumo" };
  static const float base[3] = {122, 148, 214};
  const Cap *C = &CAP[c];
  int pos = posCap(c), total = nCapsVis();
  char meta[96], segBuf[160];
  float x = 120.0f, wCol = 576.0f, h = alturaCap(c), y;
  GfxRect palco = { 756.0f, 216.0f, PEEK_W, PEEK_H };
  snprintf(meta, sizeof meta, i18n("Capítulo %d de %d"), pos, total);
  desenhaTopoTela(i18n(C->nome), meta, ocultarRelogio, a);

  // A coluna fica centrada no palco; textos longos crescem para os dois lados.
  y = palco.y + (palco.h - h - MODAL21_BOTAO_H) * 0.5f - 2.0f;
  if (y < 132.0f) y = 132.0f;
  colunaCap(C, x, y, wCol, a);
  acoesGuia(x, y + h, wCol, B, base, focoCap, ptCapFoco, ptCapOk, a);

  peekEm(c, palco, (float)NV_R_PANEL, a, congelado);
  {
    unsigned rim = vid() ? NV_C_GLASS_HIGHLIGHT : NV_C_ISLAND_SOLID_STROKE;
    gfx_anel(palco, (float)NV_R_PANEL / palco.h, 1.0f, GFX_TOK_RGB(rim), GFX_TOK_A(rim) * a);
  }

  {
    int nxt = (pos < total) ? lista[pos + 1] : N20_RESUMO;
    if (nxt >= 0) snprintf(segBuf, sizeof segBuf, i18n("A seguir: %02d · %s"), pos + 1, i18n(CAP[nxt].nome));
    else snprintf(segBuf, sizeof segBuf, "%s", i18n("A seguir: Resumo"));
    desenhaTrilhoInferior(pos - 1, 0, segBuf, a);
  }
}

// --- RESUMO (inclui prova B4 "Linux")
static void item3(const char *b, const char *s, int marcaT, float x, float y, float w, float a) {
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  if (marcaT == 0) {
    unsigned ink = (ajustes_tinta_sobre_acento() << 8) | 255u;
    gfx_cor((GfxRect){ x, y + 3.0f, 28.0f, 28.0f }, 0.5f, ar, ag, ab, a);
    gfx_icone((GfxRect){ x + 6.0f, y + 9.0f, 16.0f, 16.0f }, "aj_check", GFX_TOK_RGB(ink), a);
  } else if (marcaT == 1) {
    TxtLinha t = txt_linha_bruta(TXT_PAPEL_MIN, "!", GFX_TOK_BYTES(NV_C_GLASS_TINTA), 255);
    gfx_cor((GfxRect){ x, y + 3.0f, 28.0f, 28.0f }, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_WARN), a);
    txtMeio(t, x + 14.0f - (float)t.w * 0.5f, y + 3.0f, 28.0f, a);
  } else {
    unsigned bg = vid() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
    TxtLinha t = txt_linha_bruta(TXT_PAPEL_MIN, "–", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    gfx_cor((GfxRect){ x, y + 3.0f, 28.0f, 28.0f }, 0.5f, GFX_TOK_RGB(bg), GFX_TOK_A(bg) * a);
    txtMeio(t, x + 14.0f - (float)t.w * 0.5f, y + 3.0f, 28.0f, a);
  }
  TxtLinha t1 = txt_linha_corta(TXT_PAPEL_CAPTION_STRONG, b, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 42.0f);
  TxtLinha t2 = txt_linha_corta(TXT_PAPEL_CAPTION, s, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 42.0f);
  txt_desenhar_alpha(t1, x + 42.0f, y + 2.0f, a);
  txt_desenhar_alpha(t2, x + 42.0f, y + 25.0f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
}

static void telaResumo(float a, int ocultarRelogio) {
  char meta[64];
  snprintf(meta, sizeof meta, i18n("%d capítulos"), nCapsVis());
  desenhaTopoTela(i18n("O que muda pra você"), meta, ocultarRelogio, a);

  float x = 120.0f, y = 114.0f;
  {
    char l[300];
    snprintf(l, sizeof l, "%s%s%s", essencial ? i18n("Só o essencial.") : "", essencial ? " " : "",
             i18n("Tudo isso já vem na 2.0. O que for experimental fica desligado até você ligar."));
    TxtLinha t = txt_linha_corta_bruta(TXT_PAPEL_BODY, l, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 1730.0f);
    txt_desenhar_alpha(t, x, y, a * GFX_TOK_A(NV_C_GLASS_FG_66));
    y = 164.0f;
  }

  float cw[3];
  cw[0] = (1730.0f - 52.0f) * 1.15f / 3.15f;
  cw[1] = cw[2] = (1730.0f - 52.0f) / 3.15f;
  float cx = x;
  for (int i = 0; i < 3; i++) {
    GfxRect r = { cx, y, cw[i], 708.0f };
    float iy = y + 28.0f, ix = cx + 28.0f, iw = cw[i] - 56.0f;
    cartaoSuperficie(r, (float)NV_R_PANEL, a);
    if (i == 0) {
      TxtLinha hk = txt_linha_corta(TXT_PAPEL_LABEL_S, "Você vai notar logo",
                                    GFX_TOK_BYTES(NV_C_GLASS_FG), 255, iw);
      txt_desenhar_alpha(hk, ix, iy, a);
      iy += 42.0f;
      float passo = fminf(64.0f, 626.0f / (float)N20_NCAP);
      for (int c = 0; c < N20_NCAP; c++) {
        item3(CAP[c].nome, CAP[c].sum, 0, ix, iy, iw, a);
        iy += passo;
      }
    } else if (i == 1) {
      static const char *const B[4] = { "Plugins", "Servidor P2P", "Opacidade do vidro / Vidro fosco", "Receber enquetes" };
      static const char *const S[4] = { "Desligado, experimental", "Desligado, experimental", "Opções de teste", "Ligado, dá pra desligar" };
      TxtLinha hk = txt_linha_corta(TXT_PAPEL_LABEL_S, "Vem desligado ou em teste",
                                    GFX_TOK_BYTES(NV_C_GLASS_FG), 255, iw);
      txt_desenhar_alpha(hk, ix, iy, a);
      iy += 42.0f;
      for (int k = 0; k < 4; k++) {
        item3(B[k], S[k], 1, ix, iy, iw, a);
        iy += 64.0f;
      }
    } else {
      char h[96];
      snprintf(h, sizeof h, i18n("No seu aparelho · %s"), i18n(devNome()));
      TxtLinha hk = txt_linha_corta_bruta(TXT_PAPEL_LABEL_S, h, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, iw);
      txt_desenhar_alpha(hk, ix, iy, a);
      iy += 42.0f;
      for (int k = 0; k < N20_NAPARELHO; k++) {
        int ok = temAqui(APARELHO[k].so);
        item3(APARELHO[k].t, ok ? "Disponível" : "Não neste aparelho", ok ? 0 : 2, ix, iy, iw, (ok ? 1.0f : 0.55f) * a);
        iy += 64.0f;
      }
    }
    cx += cw[i] + 26.0f;
  }

  float bw = modal21_botao_largura("Continuar", NULL);
  modal21_botao((GfxRect){ x, 908.0f, bw, MODAL21_BOTAO_H },
                "Continuar", NULL, !saindo, MODAL21_BTN_NORMAL, a);
  if (aberto && !saindo) ponteiro_alvo(x, 908.0f, bw, MODAL21_BOTAO_H, ponteiroNada, ptResumoAvancar, 0, 0);
  desenhaTrilhoInferior(nCapsVis() - 1, 0, i18n("A seguir: Tudo pronto"), a);
}

// --- FIM (V03 / V01-C8)
static void telaFim(float a, int ocultarRelogio) {
  static const char *const QT[4] = {
    "Nova Home e Glass", "Ilha do relógio e Dock",
    "Nuvio Sense", "Biblioteca, TV ao vivo e Salas"
  };
  static const struct { const char *ic, *tit, *sub, *dir; } AT[3] = {
    { "aj_book-open", "Guia de uso", "12 capítulos sobre Home, Orbit, Sense e TV ao vivo", "105 recursos" },
    { "aj_sparkles", "Novidades da 2.0", "Reveja os 11 capítulos ou vá direto ao que mudou", "Este guia" },
    { "aj_gamepad-2", "Dicas do controle", "Atalhos rápidos para o seu controle ou tela sensível", "4 atalhos" }
  };
  char fimMeta[64], qs[4][64];
  int total = nCapsVis();
  if (total == N20_NCAP) {
    snprintf(qs[0], sizeof qs[0], "%s", i18n("Capítulos 1 e 10"));
    snprintf(qs[1], sizeof qs[1], "%s", i18n("Capítulos 2 e 4"));
    snprintf(qs[3], sizeof qs[3], "%s", i18n("Capítulos 5–9 e 11"));
  } else {
    // "Só o que mudou" pula capitulos: os numeros seguem a lista mostrada.
    snprintf(qs[0], sizeof qs[0], "%s %d · %d", i18n("Capítulos"), posCap(0), posCap(9));
    snprintf(qs[1], sizeof qs[1], "%s %d · %d", i18n("Capítulos"), posCap(1), posCap(3));
    snprintf(qs[3], sizeof qs[3], "%s %d–%d", i18n("Capítulos"), posCap(4), posCap(7));
  }
  snprintf(qs[2], sizeof qs[2], i18n("Capítulo %d"), posCap(2));

  desenhaTopoTela(i18n("Tudo pronto"), i18n("Guia concluído"), ocultarRelogio, a);

  float x = 120.0f, wCol = 660.0f;
  {
    GfxRect badge = { x, 291.0f, 54.0f, 54.0f };
    cartaoSuperficie(badge, 27.0f, a);
    gfx_anel(badge, 0.5f, 1.0f, GFX_TOK_RGB(NV_C_PRESSURE_OK), 0.9f * a);
    gfx_icone((GfxRect){ badge.x + 14.0f, badge.y + 14.0f, 26.0f, 26.0f }, "aj_check",
              GFX_TOK_RGB(NV_C_PRESSURE_OK), a);
  }
  float y = 373.0f;
  y += txt_bloco_corta(TXT_PAPEL_HERO, "Você está pronto para o Nuvio 2.0.",
                       GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, wCol, 57.0f, a, 3) + 14.0f;
  y += txt_bloco_corta(TXT_PAPEL_BODY_L,
                       "Reabra este guia ou explore cada recurso em Ajustes › Sobre e ajuda.",
                       GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, wCol + 14.0f, 32.0f,
                       a * GFX_TOK_A(NV_C_GLASS_FG_66), 3);
  float gradeY = fmaxf(y + 28.0f, 593.0f);
  for (int i = 0; i < 4; i++) {
    int col = i % 2, lin = i / 2;
    GfxRect card = { x + col * 336.0f, gradeY + lin * 82.0f, 324.0f, 70.0f };
    cartaoSuperficie(card, (float)NV_R_CARD, a);
    gfx_icone((GfxRect){ card.x + 18.0f, card.y + 26.0f, 18.0f, 18.0f }, "aj_check",
              GFX_TOK_RGB(NV_C_PRESSURE_OK), a);
    TxtLinha lt = txt_linha_corta(TXT_PAPEL_CAPTION_STRONG, QT[i],
                                  GFX_TOK_BYTES(NV_C_GLASS_FG), 255, card.w - 68.0f);
    TxtLinha ls = txt_linha_corta_bruta(TXT_VOD_14M, qs[i],
                                        GFX_TOK_BYTES(NV_C_GLASS_FG), 255, card.w - 68.0f);
    txtMeio(lt, card.x + 50.0f, card.y + 16.0f, 19.0f, a);
    txtMeio(ls, card.x + 50.0f, card.y + 37.0f, 17.0f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
  }

  {
    // Em instalações novas a ordem muda. A largura acompanha a ação.
    static const float porAcao[3] = {120, 248, 148};
    const char *rot[3];
    float base[3];
    for (int i = 0; i < 3; i++) {
      rot[i] = rotuloFim(botaoFim(i));
      base[i] = porAcao[botaoFim(i)];
    }
    acoesGuia(x, gradeY + 184.0f, wCol, rot, base, focoFim, ptFimFoco, ptFimOk, a);
  }

  {
    GfxRect dir = { 844.0f, 216.0f, 1006.0f, 692.0f };
    cartaoSuperficie(dir, (float)NV_R_PANEL, a);
    GfxRect ban = { dir.x + 28.0f, dir.y + 28.0f, dir.w - 56.0f, 298.0f };
    gpc_img("guia20/interstellar-hero.jpg", ban, NV_R_TILE, a);
    const float posX[] = {0, 0.5f, 1}, posY[] = {0.25f, 1};
    const unsigned vx[] = { previaCor(NV_C_GLASS_BG, 230, a), previaCor(NV_C_GLASS_BG, 166, a),
                            previaCor(NV_C_GLASS_BG, 38, a) };
    const unsigned vy[] = { previaCor(NV_C_GLASS_BG, 0, a), previaCor(NV_C_GLASS_BG, 239, a) };
    gfx_degrade(ban, NV_R_TILE, 1, 3, posX, vx);
    gfx_degrade(ban, NV_R_TILE, 0, 2, posY, vy);
    {
      unsigned rim = vid() ? NV_C_GLASS_HIGHLIGHT : NV_C_ISLAND_SOLID_STROKE;
      gfx_anel(ban, (float)NV_R_TILE / ban.h, 1.0f, GFX_TOK_RGB(rim), GFX_TOK_A(rim) * a);
      TxtLinha chipT = txt_linha_corta(TXT_PAPEL_MIN, "Ajustes › Sobre e ajuda",
                                       GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 340.0f);
      GfxRect chip = { ban.x + 24.0f, ban.y + 24.0f, 16.0f + 16.0f + 8.0f + (float)chipT.w + 16.0f, 34.0f };
      cartaoSuperficie(chip, 17.0f, a);
      icone("aj_info", (GfxRect){ chip.x + 14.0f, chip.y + 9.0f, 16.0f, 16.0f }, a);
      txtMeio(chipT, chip.x + 38.0f, chip.y, chip.h, a);

      TxtLinha bt = txt_linha_corta(TXT_PAPEL_TITLE, "Sempre a um clique",
                                    GFX_TOK_BYTES(NV_C_GLASS_FG), 255, ban.w - 48.0f);
      txt_desenhar_alpha(bt, ban.x + 24.0f, ban.y + 174.0f, a);
      txt_bloco_corta(TXT_PAPEL_CAPTION,
                      "Explore 105 recursos com busca ao vivo, reveja este guia ou confira os atalhos do seu controle.",
                      GFX_TOK_BYTES(NV_C_GLASS_FG), ban.x + 24.0f, ban.y + 216.0f,
                      660.0f, 22.0f, a * GFX_TOK_A(NV_C_GLASS_FG_88), 2);
    }

    for (int i = 0; i < 3; i++) {
      GfxRect row = { dir.x + 28.0f, ban.y + ban.h + 20.0f + (float)i * 110.0f, dir.w - 56.0f, 98.0f };
      int focado = (focoFim == 3 + i && !saindo);
      if (focado) {
        float ar, ag, ab;
        ajustes_acento(&ar, &ag, &ab);
        gfx_cor(row, (float)NV_R_CARD / row.h, GFX_TOK_RGB(vid() ? NV_C_GLASS_CHIP : NV_C_SOLID_ROW_FOCUS), a);
        gfx_anel(row, (float)NV_R_CARD / row.h, 2.0f, ar, ag, ab, a);
      } else {
        cartaoSuperficie(row, (float)NV_R_CARD, a);
      }
      if (aberto && !saindo) ponteiro_alvo(row.x, row.y, row.w, row.h, ptFimAtalhoFoco, ptFimAtalhoOk, i, 0);
      GfxRect icBox = { row.x + 22.0f, row.y + 27.0f, 44.0f, 44.0f };
      cartaoSuperficie(icBox, 22.0f, a);
      icone(AT[i].ic, (GfxRect){ icBox.x + 11.0f, icBox.y + 11.0f, 22.0f, 22.0f }, a);
      TxtLinha dt = txt_linha_corta(TXT_PAPEL_LABEL_S, AT[i].tit,
                                    GFX_TOK_BYTES(NV_C_GLASS_FG), 255, row.w - 280.0f);
      char subBuf[160];
      if (i == 1 && total != 11) {
        char capBuf[48];
        snprintf(capBuf, sizeof capBuf, i18n("%d capítulos"), total);
        snprintf(subBuf, sizeof subBuf, "%s · %s", capBuf, i18n("Só o que muda"));
      } else {
        snprintf(subBuf, sizeof subBuf, "%s", i18n(AT[i].sub));
      }
      TxtLinha ds = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, subBuf,
                                          GFX_TOK_BYTES(NV_C_GLASS_FG), 255, row.w - 280.0f);
      txtMeio(dt, row.x + 84.0f, row.y + 27.0f, 22.0f, a);
      txtMeio(ds, row.x + 84.0f, row.y + 52.0f, 19.0f, a * GFX_TOK_A(NV_C_GLASS_FG_66));

      TxtLinha dr = txt_linha_corta(TXT_VOD_14S, AT[i].dir,
                                    GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 180.0f);
      txtMeio(dr, row.x + row.w - 58.0f - (float)dr.w, row.y, row.h, a * GFX_TOK_A(NV_C_GLASS_FG_66));
      icone("aj_chevron-right", (GfxRect){ row.x + row.w - 40.0f, row.y + (row.h - 18.0f) * 0.5f, 18.0f, 18.0f },
            a * GFX_TOK_A(NV_C_GLASS_FG_66));
    }
  }

  snprintf(fimMeta, sizeof fimMeta, i18n("%d de %d capítulos"), total, total);
  desenhaTrilhoInferior(total - 1, 1, fimMeta, a);
}

// --- "SAIR DO GUIA?" (V04 / V04-C1: apenas 2 acoes, P5 Pergunta)
static void dialogo(void) {
  if (sairP5.estado == M21_FECHADO) return;
  if (!sairBlurCapturado && ajustes_vidro()) {
    gfx_modal_blur_invalidar();
    sairBlurCapturado = 1;
  }
  modal21_p5_desenhar_fundo(&sairP5, 1.0f);
  GfxRecorteAnt rec = modal21_p5_recorte_iniciar(&sairP5);
  float ac = sairP5.alfaConteudo;
  if (ac > 0.002f) {
    GfxRect d = sairP5.curRect;
    float px = d.x + 48.0f, pw = d.w - 96.0f;
    TxtLinha tit = txt_linha_corta(TXT_PAPEL_TITLE, "Sair do guia?",
                                   GFX_TOK_BYTES(NV_C_GLASS_FG), 255, pw - 220.0f);
    txt_desenhar_alpha(tit, px, d.y + 48.0f, ac);
    gpc_relogio(d.x + d.w - 48.0f, d.y + 68.0f, ac);
    txt_bloco_corta(TXT_PAPEL_BODY, V04_CORPO, GFX_TOK_BYTES(NV_C_GLASS_FG),
                    px, d.y + 112.0f, pw, 29.0f,
                    ac * GFX_TOK_A(NV_C_GLASS_FG_66), 3);

    float bw = (pw - MODAL21_BOTAO_GAP) * 0.5f;
    float by = d.y + d.h - 48.0f - MODAL21_BOTAO_H;
    static const char *const R[2] = { "Continuar", "Sair assim mesmo" };
    for (int i = 0; i < 2; i++) {
      float bx = px + (float)i * (bw + MODAL21_BOTAO_GAP);
      modal21_botao((GfxRect){ bx, by, bw, MODAL21_BOTAO_H },
                    R[i], NULL, focoSair == i, MODAL21_BTN_NORMAL, ac);
      if (saindo) ponteiro_alvo(bx, by, bw, MODAL21_BOTAO_H, ptSairFoco, ptSairOk, i, 0);
    }
  }
  modal21_p5_recorte_encerrar(rec);
}

#ifdef NV_TOUCH_UI
static int n20TelefoneRolar(const PonteiroRolagem *e) { return aberto && toquerol_evento(&n20Telefone.rolagem, e); }
static void n20TelefoneAcao(int i, int acao) {
  (void)i;
  if (aberto && !saindo && acao >= 0 && acao <= 4) ptAcao(acao, 0);
}
static float n20TelefoneControle(const char *rot, float x, float y, float w, int f,
                                 PonteiroFn ativar, int i, int b, float a) {
  if (a > 0) telefonecartao_botao_em(&n20Telefone, (GfxRect){x, y, w, 76}, rot, f,
                                      NULL, ativar, i, b, a, 1);
  return 88;
}
static void n20TelefonePrevia(int c, GfxRect r, float a) {
  int k = chaveCena(c);
  if (miniKey[miniCur] != k) {
    miniKey[miniCur] = k; miniPronto[miniCur] = 0; miniVoltas[miniCur] = 0;
  }
  if (!miniPronto[miniCur]) renderCena(miniCur, c);
  if (mini[miniCur].tex) gfx_mini_desenhar(&mini[miniCur], r, 20, a);
}
static float n20TelefoneCapitulos(float x, float y, float w, float a) {
  float inicio = y;
  y += telefonecartao_texto(TXT_AJ_SEG, "Capítulos", x, y, w, 30, .6f * a) + 16;
  for (int i = 0; i < nLista; i++) {
    int c = lista[i];
    const char *rot = c == N20_HERO ? "Recomeçar" : c == N20_RESUMO ? "O que muda pra você" :
                      c == N20_FIM ? "Tudo pronto" : CAP[c].nome;
    y += n20TelefoneControle(rot, x, y, w, i == idx, ptIr, i, 0, a);
  }
  return y - inicio;
}
static float n20TelefoneConteudo(float x, float y, float w, float a) {
  float inicio = y; int t = tipo();
  if (saindo) {
    y += telefonecartao_titulo("Sair do guia?", x, y, w, a);
    y += telefonecartao_texto(TXT_V2_24, V04_CORPO, x, y, w, 33, .7f * a);
    return y - inicio + 24;
  }
  if (t == N20_HERO) {
    y += telefonecartao_titulo("Novidades do Nuvio 2.0", x, y, w, a);
    y += telefonecartao_texto(TXT_G28R,
       novo ? "Boas-vindas ao Nuvio 2.0. Pare quando quiser — o guia fica em Ajustes › Sobre e ajuda."
            : "Pare quando quiser — o guia fica em Ajustes › Sobre e ajuda.",
       x, y, w, 42, .82f * a) + 24;
  } else if (t >= 0) {
    const Cap *C = &CAP[t]; char capitulo[96];
    snprintf(capitulo, sizeof capitulo, i18n("Capítulo %d de %d"), posCap(t), nCapsVis());
    y += telefonecartao_texto(TXT_AJ_16B, capitulo, x, y, w, 28, .6f * a) + 8;
    y += telefonecartao_titulo(C->nome, x, y, w, a);
    y += telefonecartao_texto(TXT_V2_24, C->txt, x, y, w, 33, .85f * a) + 16;
    float ph = fminf(320, n20Telefone.corpo.h * .5f), pw = ph * PEEK_W / PEEK_H;
    if (pw > w) { ph *= w / pw; pw = w; }
    if (a > 0) n20TelefonePrevia(t, (GfxRect){x + (w - pw) * .5f, y, pw, ph}, a);
    y += ph + 16;
    for (int i = 0; i < 3; i++)
      y += telefonecartao_item(C->i[i].ic, C->i[i].t, C->i[i].d, x, y, w, a);
    y += n20TelefoneControle("Ir ao resumo", x, y, w, 0, ptAcao, 4, 0, a);
    y += n20TelefoneControle("Ver depois", x, y, w, 0, ptLater, 0, 0, a);
  } else if (t == N20_RESUMO) {
    static const char *const B[4] = { "Plugins", "Servidor P2P", "Opacidade do vidro / Vidro fosco", "Receber enquetes" };
    static const char *const S[4] = { "Desligado, experimental", "Desligado, experimental", "Opções de teste", "Ligado, dá pra desligar" };
    y += telefonecartao_titulo("O que muda pra você", x, y, w, a);
    if (essencial) y += telefonecartao_texto(TXT_V2_26, "Só o essencial.", x, y, w, 36, .6f * a) + 8;
    y += telefonecartao_texto(TXT_V2_26, "Tudo isso já vem na 2.0. O que for experimental fica desligado até você ligar.", x, y, w, 36, .6f * a) + 24;
    y += telefonecartao_texto(TXT_AJ_SEG, "Você vai notar logo", x, y, w, 30, .7f * a) + 16;
    for (int c = 0; c < N20_NCAP; c++) y += telefonecartao_item("aj_check", CAP[c].nome, CAP[c].sum, x, y, w, a);
    y += telefonecartao_texto(TXT_AJ_SEG, "Vem desligado ou em teste", x, y, w, 30, .7f * a) + 16;
    for (int i = 0; i < 4; i++) y += telefonecartao_item(NULL, B[i], S[i], x, y, w, a);
    char aparelho[96]; snprintf(aparelho, sizeof aparelho, i18n("No seu aparelho · %s"), i18n(devNome()));
    y += telefonecartao_texto(TXT_AJ_SEG, aparelho, x, y, w, 30, .7f * a) + 16;
    for (int i = 0; i < N20_NAPARELHO; i++) {
      int tem = temAqui(APARELHO[i].so);
      y += telefonecartao_item(NULL, APARELHO[i].t, tem ? "Disponível" : "Não neste aparelho", x, y, w, (tem ? 1 : .5f) * a);
    }
    y += n20TelefoneControle("Recomeçar", x, y, w, 0, ptAcao, 4, 0, a);
  } else {
    y += telefonecartao_texto(TXT_AJ_SEG, "Guia concluído", x, y, w, 30, .7f * a) + 16;
    y += telefonecartao_titulo("Você está pronto para o Nuvio 2.0.", x, y, w, a);
    y += telefonecartao_texto(TXT_V2_24, "Reabra este guia ou explore cada recurso em Ajustes › Sobre e ajuda.", x, y, w, 33, .85f * a) + 24;
    y += n20TelefoneControle("Anterior", x, y, w, 0, ptAcao, 0, 0, a);
  }
  y += 24 + n20TelefoneCapitulos(x, y + 24, w, a);
  return y - inicio + 24;
}
static void n20DesenharTelefone(void) {
  int t = tipo(), n = saindo ? 2 : (t == N20_HERO ? 3 : t == N20_FIM ? nBotoesFim() : 3);
  float a = anim_suave(entrada);
  telefonecartao_medir(&n20Telefone, NV_TELA_W / gfx_escala(), NV_TELA_H / gfx_escala(), n);
  float total = n20TelefoneConteudo(0, 0, n20Telefone.corpo.w, 0);
  telefonecartao_comecar(&n20Telefone, total, idx + (saindo ? 100 : 0), aberto, n20TelefoneRolar, a);
  n20TelefoneConteudo(n20Telefone.corpo.x, n20Telefone.corpo.y - n20Telefone.offset, n20Telefone.corpo.w, a);
  gfx_sem_recorte();
  if (saindo) {
    static const char *const R[2] = { "Ficar", "Sair assim mesmo" };
    for (int i = 0; i < 2; i++) telefonecartao_botao(&n20Telefone, i, R[i], focoSair == i, ptSairFoco, ptSairOk, 0, a);
  } else if (t == N20_HERO) {
    static const char *const R[3] = { "Começar o guia", "Só o que muda", "Ver depois" };
    for (int i = 0; i < 3; i++) telefonecartao_botao(&n20Telefone, i, R[i], focoHero == i, ptHeroFoco, ptHeroOk, 0, a);
  } else if (t == N20_FIM) {
    for (int i = 0; i < n; i++) telefonecartao_botao(&n20Telefone, i, rotuloFim(botaoFim(i)), focoFim == i, ptFimFoco, ptFimOk, 0, a);
  } else {
    telefonecartao_botao(&n20Telefone, 0, "Anterior", 0, NULL, n20TelefoneAcao, 0, a);
    telefonecartao_botao(&n20Telefone, 1, t == N20_RESUMO ? "Continuar" : "Próximo", 1, NULL, n20TelefoneAcao, 1, a);
    telefonecartao_botao(&n20Telefone, 2, "Sair", 0, NULL, n20TelefoneAcao, 3, a);
  }
}
#endif

static void desenharTelaIdx(int i, float a, int ocultarRelogio, int congelado) {
  if (a <= 0.002f || i < 0 || i >= nLista) return;
  int t = lista[i];
  if (t == N20_HERO) telaHero(a, ocultarRelogio);
  else if (t == N20_RESUMO) telaResumo(a, ocultarRelogio);
  else if (t == N20_FIM) telaFim(a, ocultarRelogio);
  else telaCap(t, a, ocultarRelogio, congelado);
}

void novidades20_desenhar(Uint32 agora) {
  (void)agora;
  if (!novidades20_visivel()) return;
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) { ESCALA_INI(); n20DesenharTelefone(); ESCALA_FIM(); return; }
#endif
  if (aberto) ponteiro_camada();
  int sairVis = (sairP5.estado != M21_FECHADO);
  if (sairVis) {
    /* V04 Glass deve borrar V02, nao a Home: evita que telaP5 capture/trave vidModalCapturadoQuadro. */
    int modoVidro = ajustes_vidro();
    /* O guia e opaco: sem esta base a Home vazava por tras do capitulo
       enquanto a pergunta estava na tela. */
    gfx_cor(telaP5.curRect, 0.0f, GFX_TOK_RGB(NV_C_GLASS_BG), telaP5.formaA);
    unsigned veuTok = modoVidro ? NV_C_VEU_TELA_VIDRO : NV_C_VEU_TELA_SOLIDO;
    gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f,
            GFX_TOK_RGB(veuTok), GFX_TOK_A(veuTok) * telaP5.veuA);
    if (modoVidro) gfx_vidro_cobrir();
    if (telaP5.curRect.w > 0.0f && telaP5.curRect.h > 0.0f && telaP5.formaA > 0.002f) {
      if (modoVidro) {
        gfx_cor(telaP5.curRect, 0.0f, GFX_TOK_RGB(NV_C_GLASS_MODAL),
                GFX_TOK_A(NV_C_GLASS_MODAL) * telaP5.formaA);
      } else {
        int semAroAnt = gfx_vidro_sem_aro;
        gfx_vidro_sem_aro = 1;
        gfx_material_tv(telaP5.curRect, 0.0f, GFX_MAT_MODAL, telaP5.formaA);
        gfx_vidro_sem_aro = semAroAnt;
      }
    }
  } else {
    int semAroAnt = gfx_vidro_sem_aro;
    gfx_vidro_sem_aro = 1;
    modal21_p5_desenhar_fundo(&telaP5, 1.0f);
    gfx_vidro_sem_aro = semAroAnt;
    if (telaP5.estado == M21_ABERTO || telaP5.estado == M21_ABRINDO) gpc_fundo_tela(telaP5.alfaConteudo);
  }
  float a = telaP5.alfaConteudo;
  if (a > 0.002f) {
    int recortado = (telaP5.estado != M21_ABERTO);
    GfxRecorteAnt rec = { 0 };
    if (recortado) rec = modal21_p5_recorte_iniciar(&telaP5);
    if (cenaMs < MODAL21_TROCA_MS) {
      float sai, entra;
      modal21_troca(cenaMs, &sai, &entra);
      desenharTelaIdx(cenaSai, a * sai * cenaK, 1, 1);
      desenharTelaIdx(idx, a * entra, 1, 0);
      if (!sairVis) gpc_relogio(REL_DIR, REL_YC, a);
    } else {
      desenharTelaIdx(idx, a, sairVis, 0);
    }
    if (recortado) modal21_p5_recorte_encerrar(rec);
  }
  if (sairVis) dialogo();
}
