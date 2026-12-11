// GUIA DAS NOVIDADES DA 2.0 — ver novidades20.h.
//
// MEDIDAS: as do mockup aprovado (05-whatsnew-20.html), em px de 1080p. O
// palco do mockup tem 1920x1080; a cena da esquerda e uma tela virtual de
// 1280x720 mostrada a 78,125% (1000x562), como o .peek .scn do mockup.
//
// CUSTO NA C9. O fundo e o "Borrada" de fundo.c (a luz assada de 320x180, ja
// em cache por paleta — nenhum desfoque por quadro) com um veu so
// (gfx_veu_css_base: uma camada de tela cheia). A cena e desenhada num alvo
// proprio (gfx_mini_*) e CONGELA: so e redesenhada quando muda (capitulo,
// estado, material, acento) e ate as artes e os textos dela chegarem. Na
// troca, a cena anterior fica no segundo alvo e as duas cruzam por 0,35 s.
// Os dois alvos (2 x 2,2 MB) so existem com o guia aberto.
//
// AS CENAS sao desenhadas com pecas simples (ilha, chip, linha, cartaz, barra)
// e a arte que o pacote ja traz (art/NN.jpg, art/poster/NN.jpg): nao chamam
// home.c, detail.c nem streams.c — aqueles modulos sao estado global da tela.
//
// FOCO SEM CONTORNO (regra do Glass UI): o botao em foco e a pilula cheia no
// acento; o resto e neutro. Material (vidro/solido) e acento seguem Ajustes.
#include "novidades20.h"
#include "dicascontrole.h"
#include "novidadesfila.h"
#include "ajustes.h"
#include "anim.h"
#include "corviva.h"
#include "dados.h"
#include "fundo.h"
#include "gfx.h"
#include "idioma.h"
#include "idiomacod.h"
#include "ilha.h"
#include "layout.h"
#include "teclavoltar.h"
#include "logoapp.h"
#include "perfiltv.h"
#include "ponteiro.h"
#include "tex_cache.h"
#include "text.h"
#include "telefonecartao.h"
#include "escala.h"
#include "menu.h"
#include "modal21.h"
#include "okgesto.h"
#include <time.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ------------------------------------------------------------------ dados
enum { DA = 1, DL = 2, DS = 4, DW = 8, DLIN = 16, TODOS = 31, ALS = DA | DL | DS | DLIN };
enum { TG_NADA = 0, TG_ACENTO, TG_AMARELO, TG_CINZA };
typedef struct { const char *t, *tag; int tipo, so; } Linha;
typedef struct {
  int g;
  const char *ic, *nome;
  int ess, exp;
  const char *arte;
  Linha l[3];
  Linha e[6];
  const char *st[3];
  const char *sum;
} Cap;

#ifdef NV_TOUCH_UI
static const char *const GRUPO[6] = { "Visual", "Navegação", "Reprodução", "Conta e conteúdo", "Experimental", "Sistema" };
#endif

static const Cap CAP[N20_NCAP] = {
  { 0, "aj_panel-top", "Visual novo", 1, 0, "00.jpg",
    { { "Todo painel virou uma ilha, igual ao relógio. Vidro ou sólido, você escolhe em <b>Ajustes › Aparência</b>.", 0, 0, 0 },
      { "18 cores de destaque, e o fundo pode ser arte, arte borrada ou Frost.", 0, 0, 0 },
      { "Logo novo (o Clássico continua lá) e três jeitos de abrir o app: Padrão, Só esmaece e Direto.", 0, 0, 0 } },
    { { "Cartão de atualização que cresce da ilha", 0, 0, 0 }, { "Registro do app em painel, com código de envio", 0, 0, 0 },
      { "Textura", 0, 0, 0 }, { "Opacidade do vidro", "Em teste", TG_AMARELO, 0 }, { "Vidro fosco", "Em teste", TG_AMARELO, 0 } },
    { "Vidro · ciano", "Sólido · âmbar", "Vidro · lilás" },
    "Painéis em ilhas, 18 cores, logo novo." },
  { 0, "aj_moon", "Tela de descanso", 1, 0, "05.jpg",
    { { "Com a TV parada, a tela escurece e entra o <b>descanso</b>: Vitrine, Relógio ou Só escurecer.", 0, 0, 0 },
      { "A Vitrine passa títulos do seu catálogo em tela cheia; <b>OK</b> abre o que está na tela.", 0, 0, 0 },
      { "Nada fica parado no mesmo lugar, e o descanso nunca entra com o filme tocando.", 0, 0, 0 } },
    { { "Relógio com a próxima estreia da Agenda", 0, 0, 0 }, { "Vitrine do catálogo ou da sua lista", 0, 0, 0 },
      { "Padrão de 2 min, dá pra desligar", 0, 0, 0 }, { "Brilho dos controles do player", 0, 0, 0 } },
    { "Vitrine", "Relógio", "Só escurecer" },
    "Vitrine e relógio quando a TV fica parada." },
  { 1, "aj_house", "Home e menu", 1, 0, "03.jpg",
    { { "Na Moderna o menu é um trilho flutuante; na Padrão a barra vai de cima a baixo da tela.", 0, 0, 0 },
      { "A Dinâmica mostra um pedaço da fileira de cima, pra você saber que dá pra subir.", 0, 0, 0 },
      { "Biblioteca com setas laterais, Busca com fileira de Pessoas e Agenda em calendário do mês.", 0, 0, 0 } },
    { { "Editor de fileiras com a arte de verdade", 0, 0, 0 }, { "Salvar voa para a ilha e tem Desfazer", 0, 0, 0 },
      { "Esquerda na borda abre o menu", 0, 0, 0 }, { "Menu do cartão (segurar OK)", 0, 0, 0 },
      { "Canais ficam no Guia, não na Home", 0, 0, 0 }, { "Carregamento da Home num painel compacto", 0, 0, 0 } },
    { "Moderna · trilho", "Padrão · barra", NULL },
    "Menu em trilho, Dinâmica, Biblioteca e Agenda novas." },
  { 1, "aj_film", "Página do título", 1, 0, "13.jpg",
    { { "Filme e série no Glass UI: logo, botões, informações e Notas num cartão só.", 0, 0, 0 },
      { "Botão <b>Assistir trailer</b> e uma ilha com os amigos que já viram ou curtiram.", 0, 0, 0 },
      { "Abre na hora com o que o clique já sabia, sem esperar a ficha inteira chegar.", 0, 0, 0 } },
    { { "← → troca de temporada na fileira de episódios", 0, 0, 0 }, { "Logos das produtoras de volta", 0, 0, 0 },
      { "Gráficos de temporada nas séries", 0, 0, 0 }, { "Guia parental sai da ilha do relógio", 0, 0, 0 },
      { "Zoom do trailer", "Em teste · Samsung .tpk", TG_AMARELO, DS }, { "Explorar: climas e títulos parecidos", 0, 0, 0 } },
    { "Filme", "Série · episódios", NULL },
    "Página nova, trailer, amigos e Notas." },
  { 2, "aj_captions", "Player e legendas", 1, 0, "08.jpg",
    { { "Áudio e Legendas abrem da ilha do canto, sem cobrir o filme.", 0, 0, 0 },
      { "Segunda legenda independente e <b>AutoSync</b>: Rápido, Minucioso ou Desfazer.", 0, 0, 0 },
      { "Avançar ficou previsível: segurar acelera aos poucos, toque rápido é sempre 10 s.", 0, 0, 0 } },
    { { "AutoSync pelo áudio", "Só Android", TG_CINZA, DA }, { "Legendas em árabe com RTL", 0, 0, 0 },
      { "Próximo episódio acha os créditos pelo capítulo do MKV", 0, 0, 0 }, { "Cápsula do Seekr ao arrastar", 0, 0, 0 },
      { "Legenda automática corrigida", 0, 0, 0 }, { "TV ao vivo com folhas que saem do relógio", 0, 0, 0 } },
    { "Seletor de legendas", "AutoSync", "Arrastando a barra" },
    "Legendas pela ilha, AutoSync, seek melhor." },
  { 2, "aj_zap", "Fontes e desempenho", 1, 0, "05.jpg",
    { { "Folha de Fontes com <b>Melhor para esta TV</b> primeiro, grupos por qualidade e filtros Só MP4, Em cache e Dublado.", 0, 0, 0 },
      { "A escolha automática pesa HDR e Dolby Vision, e não prefere mais MP4 de plugin a cache de debrid.", 0, 0, 0 },
      { "O StreamFit mede a rede da TV e só rebaixa a qualidade quando tem certeza.", 0, 0, 0 } },
    { { "Prioridade e HDR em Ajustes", 0, 0, 0 }, { "Pacotes de selos", 0, 0, 0 }, { "Home abre mais rápido", 0, 0, 0 },
      { "Catálogo em disco: 26,9 → 1,9 MB", 0, 0, 0 }, { "Cache de busca 256/512/1024 MB", "Só Android", TG_CINZA, DA },
      { "Volume até 200%", "Só Android", TG_CINZA, DA } },
    { "Folha de Fontes", "Memória de imagens", NULL },
    "Fontes por TV, StreamFit, Home e catálogo mais leves." },
  { 3, "aj_users", "Social e amigos", 1, 0, "21.jpg",
    { { "Você vira uma pessoa só: Trakt, Simkl e Letterboxd ligados à mesma pessoa, sem amigo nem atividade em dobro.", 0, 0, 0 },
      { "Quem já viu um título aparece no pôster, no hero e na página do título.", 0, 0, 0 },
      { "Recomende, responda <b>Já assisti</b>, e receba enquete no relógio (dá pra desligar).", 0, 0, 0 } },
    { { "Pedido de amizade avisa no relógio", 0, 0, 0 }, { "Recusar não avisa a pessoa", 0, 0, 0 },
      { "Assistidas sincronizam sozinhas", 0, 0, 0 }, { "Lista com capa maior", 0, 0, 0 },
      { "Painel Social abre com o CH+", 0, 0, 0 }, { "Enquetes", "Depende do servidor", TG_CINZA, 0 } },
    { "Painel Social", "Amigos no pôster · enquete", NULL },
    "Pessoa única, amigos nos pôsteres, enquetes." },
  { 3, "aj_user-round", "Perfis 2.0", 1, 0, "00.jpg",
    { { "Fundo novo: <b>Filmes</b>, uma parede com os cartazes do que cada perfil assistiu.", 0, 0, 0 },
      { "Mostra o <b>Continuar assistindo</b> de quem está em foco. Perfil com PIN não mostra.", 0, 0, 0 },
      { "Plugins, enquetes e servidor pessoal acompanham o perfil que você escolheu.", 0, 0, 0 } },
    { { "Troca de perfil sem tela em branco", 0, 0, 0 }, { "Preferências de desempenho ficam por aparelho", 0, 0, 0 },
      { "Fundos Luz e Projetor", 0, 0, 0 } },
    { "Perfil 1", "Perfil 2", "Perfil com PIN" },
    "Parede de filmes e Continuar de cada perfil." },
  { 3, "aj_server", "Servidores pessoais", 0, 0, "13.jpg",
    { { "<b>Jellyfin</b> (login ou Quick Connect), <b>Emby</b> e <b>Plex</b> (login por PIN) como fontes da sua casa.", 0, 0, 0 },
      { "Suas bibliotecas viram fileiras na Home, com detalhes e retomar de onde parou.", 0, 0, 0 },
      { "O que você assiste volta pro servidor: o visto e o ponto onde parou.", 0, 0, 0 } },
    { { "Quick Connect no Jellyfin", 0, 0, 0 }, { "Emby usa o mesmo protocolo do Jellyfin", 0, 0, 0 },
      { "Plex: lista de servidores da conta", 0, 0, 0 } },
    { "Jellyfin · Quick Connect", "Emby", "Plex · PIN" },
    "Jellyfin, Emby e Plex na Home." },
  { 4, "aj_puzzle", "Plugins e P2P", 0, 1, "08.jpg",
    { { "<b>Plugins</b>: repositórios de scrapers do Nuvio rodam como mais uma fonte, ao lado dos addons.", "Experimental", TG_AMARELO, ALS },
      { "<b>P2P</b>: o motor embutido toca o torrent que você escolher à mão. Nunca entra na escolha automática.", "Experimental", TG_AMARELO, ALS },
      { "Os dois vêm <b>desligados</b>. Liga em Ajustes, com limite de disco e de memória.", "Desligado", TG_AMARELO, 0 } },
    { { "Repositórios CloudStream ficam na conta, mas não rodam aqui", 0, 0, 0 },
      { "P2P some no .wgt / Tizen 4–5", "Indisponível", TG_CINZA, 0 },
      { "Para quando falta disco: o app avisa o motivo", 0, 0, 0 } },
    { "Plugins", "P2P", NULL },
    "Plugins e P2P, desligados por padrão." },
  { 5, "aj_sliders-horizontal", "Ajustes", 1, 0, "03.jpg",
    { { "Menu compacto, categorias agrupadas, busca e <b>prévia de verdade</b> em cada opção.", 0, 0, 0 },
      { "Um único <b>Mostrar opções avançadas</b> no lugar de um em cada seção.", 0, 0, 0 },
      { "Opção inativa explica por quê. E o <b>Guia de uso</b> mora aqui dentro.", 0, 0, 0 } },
    { { "Gráfico de memória das imagens", 0, 0, 0 }, { "Fileiras da Home", 0, 0, 0 }, { "Tamanho padrão 80%", 0, 0, 0 },
      { "Textos faltantes traduzidos nos 28 idiomas", 0, 0, 0 }, { "Registro com consentimento", 0, 0, 0 },
      { "Teclado novo, com QR para digitar no celular", 0, 0, 0 } },
    { "Índice com prévia", "Memória e avançado", NULL },
    "Ajustes mais curtos, com prévia e Guia de uso." },
};

// ------------------------------------------------------------------ estado
static int aberto, decidido, novo, pedido, essencial, devForcado = -1;
static int lista[N20_NCAP + 3], nLista, idx, prevIdx = -1;
static int est[N20_NCAP];
static int focoHero, focoCap, focoFim, saindo, focoSair;
static float entrada, troca = 1.0f, trocaMs = 160.0f;
static Modal21P5 telaP5, sairP5;
static int sairBlurCapturado;
static char dirArte[512] = "deploy/app/art";
#ifdef NV_TOUCH_UI
static TelefoneCartao n20Telefone;
#endif

// ------------------------------------------------------------------ aparelho
static int devBuild(void) {
#if defined(NV_TPK40)
  return N20_DEV_WGT;
#elif defined(NV_LINUX_DESKTOP) || (defined(__linux__) && !defined(__ANDROID__) && !defined(NV_ANDROID) && !defined(NV_WEBOS) && !defined(NV_TPK) && !defined(NV_TPK40))
  return N20_DEV_LINUX;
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
    default: return "LG webOS";
  }
}

// ------------------------------------------------------------------ material
#define TX 243, 242, 239
static int sol;   // forca o solido (a cena "Sólido" do capitulo Visual)
static float acR = -1, acG, acB;   // acento da cena (-1 = o de Ajustes)
static int vid(void) { return ajustes_vidro() && !sol; }
static void acento(float *r, float *g, float *b) {
  if (acR >= 0) { *r = acR; *g = acG; *b = acB; return; }
  ajustes_acento(r, g, b);
}
static int tintaAc(void) {
  float r, g, b;
  if (acR < 0) return ajustes_tinta_foco();
  acento(&r, &g, &b);
  return 0.2126f * r + 0.7152f * g + 0.0722f * b > 0.55f ? 16 : 250;
}
static void acento8(int *r, int *g, int *b) {
  float ar, ag, ab;
  if (acR >= 0) acento(&ar, &ag, &ab);
  else ajustes_acento_marca(&ar, &ag, &ab);
  *r = (int)(ar * 255.0f + 0.5f); *g = (int)(ag * 255.0f + 0.5f); *b = (int)(ab * 255.0f + 0.5f);
}
static TxtLinha txt(TxtEstilo e, const char *s) { return txt_linha(e, s, TX, 255); }
static TxtLinha txtT(TxtEstilo e, const char *s) { int t = tintaAc(); return txt_linha(e, s, t, t, t, 255); }
static TxtLinha txtA(TxtEstilo e, const char *s) { int r, g, b; acento8(&r, &g, &b); return txt_linha(e, s, r, g, b, 255); }
static float caps(TxtEstilo e, const char *s, float track, float x, float y, int r, int g, int b, float a) {
  char up[300];
  idioma_maiusc_em(ajustes_idioma(), up, sizeof up, i18n(s));
  return txt_tracking(e, up, r, g, b, x, y, a, track);
}
static float capsA(TxtEstilo e, const char *s, float track, float x, float y, float a) {
  int r, g, b;
  acento8(&r, &g, &b);
  return caps(e, s, track, x, y, r, g, b, a);
}
static float capsLarg(TxtEstilo e, const char *s, float track) { return caps(e, s, track, -1, 0, TX, 0); }
static void icone(const char *n, GfxRect r, float a) { gfx_icone(r, n, GFX_TOK_RGB(NV_C_GLASS_FG), a); }
static void iconeA(const char *n, GfxRect r, float a) { float ar, ag, ab; acento(&ar, &ag, &ab); gfx_icone(r, n, ar, ag, ab, a); }
static void iconeT(const char *n, GfxRect r, float a) { float k = tintaAc() / 255.0f; gfx_icone(r, n, k, k, k, a); }
static void txtMeio(TxtLinha l, float x, float y, float h, float a) { txt_desenhar_alpha(l, x, y + (h - l.h) * 0.5f, a); }

// ------------------------------------------------------------------ arte
static int faltas;   // texturas pedidas e ainda nao prontas (a cena nao congela)
static char caminho[10][600];
static int nCaminho;
static const char *arte(const char *rel) {
  char *b = caminho[nCaminho++ % 10];
  snprintf(b, sizeof caminho[0], "%s/%s", dirArte, rel);
  return b;
}
static void img(const char *rel, GfxRect r, float raioPx, float a) {
  const char *c = arte(rel);
  GLuint t = tex_obter_larg(c, r.w > r.h * 1.78f ? r.w : r.h * 1.78f);
  if (!t) {
    gfx_cor(r, raioPx / r.h, GFX_TOK_RGB(NV_C_GLASS_BG), a);
    if (!tex_falhou(c)) faltas++;
    return;
  }
  gfx_tex_aspect_atual = tex_aspecto(c);
  gfx_card_forcar_cover_atual = 1.0f;
  gfx_rect(r, t, GFX_CARD, 1.0f, 0, 0, raioPx / r.h, 0, 0, 0, a);
  gfx_card_forcar_cover_atual = 0.0f;
  gfx_tex_aspect_atual = 0.0f;
}
// Imagem de marca (logo do app) inteira em maxW x maxH; devolve a largura.
static float marca(const char *c, float x, float y, float maxW, float maxH, int centro, float a) {
  GLuint t = tex_obter_larg(c, maxW);
  float asp, w, h;
  if (!t) { if (!tex_falhou(c)) faltas++; return 0; }
  asp = tex_aspecto(c);
  if (asp <= 0.0f) asp = 1.0f;
  w = maxW; h = w / asp;
  if (h > maxH) { h = maxH; w = h * asp; }
  if (centro) x -= w * 0.5f;
  gfx_tex_aspect_atual = asp;
  gfx_rect((GfxRect){ x, y, w, h }, t, GFX_ARTE, 0, 0, 0, 0, 1, 1, 1, a);
  gfx_tex_aspect_atual = 0.0f;
  return w;
}
// O "Borrada" de fundo.c precisa da PALETA da arte, e a paleta so e anotada
// quando a arte e decodificada como heroi (tex_cache.c).
static void fundoArte(const char *rel, GfxRect r, float raioPx, float a) {
  const char *c = arte(rel);
  CorvivaPaleta p;
  int tela = r.w >= NV_TELA_W - 1.0f, tem = corviva_paleta(c, &p);
  if (!(tela ? tex_obter_hero(c) : tex_obter_larg(c, 640.0f)) && !tex_falhou(c)) faltas++;
  if (tem && p.ok) fundo_desenhar_modo(FUNDO_BORRADA, r, raioPx, c, a);
  else if (tem || tex_falhou(c)) fundo_desenhar_modo(FUNDO_FROST, r, raioPx, NULL, a);
  else { faltas++; gfx_cor(r, raioPx / r.h, GFX_TOK_RGB(NV_C_GLASS_BG), a); }
}
static void pedirArtes(void) {
  static const char *const A[] = { "00.jpg", "03.jpg", "05.jpg", "08.jpg", "13.jpg", "21.jpg" };
  int i;
  for (i = 0; i < 6; i++) tex_obter_larg(arte(A[i]), 640.0f);
}

// ------------------------------------------------------------------ texto rico
typedef struct { char s[260]; int neg; float w, gap; } Trecho;
static float espacoW(TxtEstilo e) { return (float)(txt_largura(e, "a a") - txt_largura(e, "aa")); }
static float rico(const char *s, TxtEstilo reg, TxtEstilo neg, float x, float y, float w, float lead,
                  float aReg, float aNeg, float *fimX, int maxL) {
  Trecho tr[8];
  int nt = 0, b = 0, linhas = 0, espaco = 0;
  float usado = 0;
  const char *p = s;
  if (fimX) *fimX = x;
  memset(tr, 0, sizeof tr);
#define FECHA_LINHA() do { int k; float xx = x; \
    if (aReg >= 0 && (maxL <= 0 || linhas < maxL)) for (k = 0; k < nt; k++) { \
      TxtLinha l = tr[k].neg ? txt_linha_bruta(neg, tr[k].s, GFX_TOK_BYTES(NV_C_GLASS_FG), 255) \
                             : txt_linha_bruta(reg, tr[k].s, GFX_TOK_BYTES(NV_C_GLASS_FG), 255); \
      xx += tr[k].gap; \
      txt_desenhar_alpha(l, xx, y + linhas * lead + (lead - l.h) * 0.5f, tr[k].neg ? aNeg : aReg); xx += tr[k].w; } \
    if (fimX) *fimX = x + usado; \
    linhas++; nt = 0; usado = 0; } while (0)
  while (*p) {
    size_t n;
    if (*p == ' ' || *p == '\n') { espaco = 1; p++; continue; }
    if (!strncmp(p, "<b>", 3)) { b = 1; p += 3; continue; }
    if (!strncmp(p, "</b>", 4)) { b = 0; p += 4; continue; }
    n = txt_token_tam(p);
    if (!n) n = 1;
    { const char *lt = memchr(p, '<', n);
      if (lt && lt > p) n = (size_t)(lt - p);
      else if (lt == p) n = 1; }
    {
      char cand[260];
      float wc;
      int novoIt = !nt || tr[nt - 1].neg != b;
      const char *base = novoIt ? "" : tr[nt - 1].s;
      float gap = novoIt && nt && espaco ? espacoW(b ? neg : reg) : 0.0f;
      snprintf(cand, sizeof cand, "%s%s%.*s", base, (!novoIt && espaco) ? " " : "", (int)n, p);
      wc = (float)txt_largura(b ? neg : reg, cand);
      if (nt && usado - (novoIt ? 0 : tr[nt - 1].w) + gap + wc > w) {
        FECHA_LINHA();
        snprintf(cand, sizeof cand, "%.*s", (int)n, p);
        wc = (float)txt_largura(b ? neg : reg, cand);
        novoIt = 1;
        gap = 0;
      }
      if (novoIt) {
        if (nt < 8) { snprintf(tr[nt].s, sizeof tr[nt].s, "%s", cand); tr[nt].neg = b; tr[nt].w = wc; tr[nt].gap = gap; nt++; usado += wc + gap; }
      } else {
        usado += wc - tr[nt - 1].w;
        snprintf(tr[nt - 1].s, sizeof tr[nt - 1].s, "%s", cand);
        tr[nt - 1].w = wc;
      }
    }
    espaco = 0;
    p += n;
  }
  if (nt) FECHA_LINHA();
#undef FECHA_LINHA
  if (maxL > 0 && linhas > maxL) linhas = maxL;
  return linhas * lead;
}

// ------------------------------------------------------------------ pecas das cenas
// Tudo em unidades da tela virtual 1280x720 da cena.
static void sIlha(GfxRect r, float raio) {
  if (vid()) {
    gfx_cor(r, raio / r.h, 0.06f, 0.065f, 0.08f, 0.42f);
    gfx_cor(r, raio / r.h, 1, 1, 1, 0.08f);
    gfx_luz_canto(r, raio / r.h, r.w * 0.22f, -r.h * 0.4f, r.h * 0.6f, 1, 1, 1, 0.08f);
  } else gfx_cor(r, raio / r.h, 0.118f, 0.125f, 0.149f, 1);
}
static float sCaps(const char *s, float x, float y, float a) { return caps(TXT_AJ_CAPS13, s, 2.2f, x, y, TX, 0.5f * a); }
// Chip: 0 neutro, 1 no acento, 2 contornado (vazado).
static float sChip(const char *s, float x, float y, float h, int modo, TxtEstilo e) {
  TxtLinha t = modo == 1 ? txtT(e, s) : txt(e, s);
  float w = t.w + h * 0.86f;
  float ar, ag, ab;
  acento(&ar, &ag, &ab);
  if (modo == 1) gfx_cor((GfxRect){ x, y, w, h }, 0.5f, ar, ag, ab, 1);
  else if (modo == 2) {
    gfx_cor((GfxRect){ x, y, w, h }, 0.5f, 1, 1, 1, 0.22f);
    gfx_cor((GfxRect){ x + 1.5f, y + 1.5f, w - 3, h - 3 }, 0.5f, 0.07f, 0.075f, 0.09f, vid() ? 0.55f : 1.0f);
  } else gfx_cor((GfxRect){ x, y, w, h }, 0.5f, 1, 1, 1, 0.10f);
  txtMeio(t, x + h * 0.43f, y, h, 1);
  return w;
}
static void sRowFoco(GfxRect r, float raio) { gfx_cor(r, raio / r.h, 1, 1, 1, vid() ? 0.14f : 0.10f); }
static void sTog(float x, float y, int on) {
  float ar, ag, ab;
  acento(&ar, &ag, &ab);
  if (on) gfx_cor((GfxRect){ x, y, 64, 36 }, 0.5f, ar, ag, ab, 1);
  else gfx_cor((GfxRect){ x, y, 64, 36 }, 0.5f, 1, 1, 1, 0.2f);
  if (on) { float k = tintaAc() / 255.0f; gfx_cor((GfxRect){ x + 32, y + 4, 28, 28 }, 0.5f, k, k, k, 1); }
  else gfx_cor((GfxRect){ x + 4, y + 4, 28, 28 }, 0.5f, 1, 1, 1, 1);
}
static void sBar(GfxRect r, float f, float aBar) {
  float ar, ag, ab;
  acento(&ar, &ag, &ab);
  gfx_cor(r, 0.5f, 1, 1, 1, 0.2f);
  if (f > 0) gfx_cor((GfxRect){ r.x, r.y, r.w * f, r.h }, 0.5f, ar, ag, ab, aBar);
}
static void sPoster(const char *n, float x, float y, float w) {
  char rel[40];
  snprintf(rel, sizeof rel, "poster/%s.jpg", n);
  img(rel, (GfxRect){ x, y, w, w * 1.5f }, 14, 1);
}
static void sLand(const char *n, GfxRect r, int foco) {
  char rel[40];
  float ar, ag, ab;
  acento(&ar, &ag, &ab);
  if (foco) gfx_cor((GfxRect){ r.x - 6, r.y - 6, r.w + 12, r.h + 12 }, 22.0f / (r.h + 12), ar, ag, ab, 1);
  snprintf(rel, sizeof rel, "%s.jpg", n);
  img(rel, r, 16, 1);
}
static void sAv(float r, float g, float b, const char *l, float x, float y, float d, int presenca) {
  TxtLinha t = txt_linha(TXT_ILHA_INICIAL, l, 16, 18, 22, 255);
  gfx_cor((GfxRect){ x, y, d, d }, 0.5f, r, g, b, 1);
  txt_desenhar(t, x + (d - t.w) * 0.5f, y + (d - t.h) * 0.5f);
  if (presenca) {
    gfx_cor((GfxRect){ x + d - 15, y + d - 15, 16, 16 }, 0.5f, 0.106f, 0.114f, 0.133f, 1);
    gfx_cor((GfxRect){ x + d - 12, y + d - 12, 10, 10 }, 0.5f, 0.325f, 0.878f, 0.545f, 1);
  }
}
static void sRelogio(void) {
  TxtLinha t = txt(TXT_ILHA_ITEM, "21:40");
  float w = 24 + 10 + 12 + t.w + 24, ar, ag, ab;
  GfxRect r = { 1280 - 34 - w, 28, w, 54 };
  acento(&ar, &ag, &ab);
  sIlha(r, 27);
  gfx_cor((GfxRect){ r.x + 24, r.y + 22, 10, 10 }, 0.5f, ar, ag, ab, 1);
  txtMeio(t, r.x + 46, r.y, 54, 1);
}
static void sTag(const char *s, float x, float y, int modo) {   // 0 cinza, 1 acento, 2 amarelo
  TxtLinha t = modo == 1 ? txtT(TXT_AJ_CAPS13, s) : modo == 2 ? txt_linha(TXT_AJ_CAPS13, s, 36, 26, 2, 255) : txt(TXT_AJ_CAPS13, s);
  float ar, ag, ab;
  acento(&ar, &ag, &ab);
  if (modo == 1) gfx_cor((GfxRect){ x, y, t.w + 16, 24 }, 7.0f / 24, ar, ag, ab, 1);
  else if (modo == 2) gfx_cor((GfxRect){ x, y, t.w + 16, 24 }, 7.0f / 24, 0.949f, 0.804f, 0.392f, 1);
  else gfx_cor((GfxRect){ x, y, t.w + 16, 24 }, 7.0f / 24, 1, 1, 1, 0.16f);
  txtMeio(t, x + 8, y, 24, 1);
}
static void sVeu(GfxRect r, int borda, float a) { gfx_veu_css(r, borda, 1.0f, 1.0f, a); }
static void sTxt(TxtEstilo e, const char *s, float x, float y, float a) { txt_desenhar_alpha(txt(e, s), x, y, a); }

// ================================================================== CENAS
static void cenaVisual(int s) {
  static const float AC[3][3] = { { 0.533f, 0.878f, 0.965f }, { 0.949f, 0.804f, 0.392f }, { 0.780f, 0.733f, 0.941f } };
  static const unsigned SW[18] = { 0x88e0f6, 0x7ab8ff, 0x9aa6ff, 0xc7bbf0, 0xe3a8f0, 0xfeb5b1, 0xff9c8f, 0xf6a870, 0xf2cd64,
                                   0xd8e66b, 0xa8e66b, 0x83e5bc, 0x6fe0d0, 0x6bc8e8, 0xb0b6bf, 0xe8e2d4, 0xffd3a6, 0xffb0d0 };
  static const int SEL[3] = { 0, 8, 3 };
  GfxRect il = { 46, 116, 690, 560 };
  float y, x;
  int i;
  sol = s == 1;
  acR = AC[s][0]; acG = AC[s][1]; acB = AC[s][2];
  fundoArte("00.jpg", (GfxRect){ 0, 0, 1280, 720 }, 0, 1);
  marca(logoapp_caminho(logoapp_atual(), LOGO_F_HORIZONTAL), 46, 34, 260, 50, 0, 1);
  sRelogio();
  sIlha(il, 40);
  sCaps("Ajustes › Aparência", il.x + 34, il.y + 30, 1);
  y = il.y + 76; x = il.x + 34;
#define ROT(s_) sTxt(TXT_ILHA_ITEM, s_, x, y + 8, 1)
  ROT("Material");
  { float cx = x + 210; cx += sChip("Vidro", cx, y, 42, s == 1 ? 2 : 1, TXT_G18M) + 12; sChip("Sólido", cx, y, 42, s == 1 ? 1 : 2, TXT_G18M); }
  y += 72;
  ROT("Cor de destaque");
  for (i = 0; i < 18; i++) {
    float sx = x + 210 + (i % 9) * 44, sy = y - 4 + (i / 9) * 44;
    float r = ((SW[i] >> 16) & 255) / 255.0f, g = ((SW[i] >> 8) & 255) / 255.0f, b = (SW[i] & 255) / 255.0f;
    if (i == SEL[s]) gfx_cor((GfxRect){ sx - 3, sy - 3, 42, 42 }, 0.5f, 1, 1, 1, 1);
    gfx_cor((GfxRect){ sx, sy, 36, 36 }, 0.5f, r, g, b, 1);
  }
  y += 110;
  ROT("Fundo");
  { float cx = x + 210; cx += sChip("Arte", cx, y, 42, 2, TXT_G18M) + 12; cx += sChip("Borrada", cx, y, 42, 1, TXT_G18M) + 12; sChip("Frost", cx, y, 42, 2, TXT_G18M); }
  y += 72;
  ROT("Logo");
  { float cx = x + 210; cx += sChip("Novo", cx, y, 42, 1, TXT_G18M) + 12; sChip("Clássico", cx, y, 42, 2, TXT_G18M); }
  y += 72;
  ROT("Abertura");
  { float cx = x + 210; cx += sChip("Padrão", cx, y, 42, 1, TXT_G18M) + 12; cx += sChip("Só esmaece", cx, y, 42, 2, TXT_G18M) + 12; sChip("Direto", cx, y, 42, 2, TXT_G18M); }
#undef ROT
  { GfxRect a = { 1280 - 34 - 420, 100, 420, 176 };
    sIlha(a, 34);
    sCaps("Atualização", a.x + 26, a.y + 22, 1);
    sTxt(TXT_G26B, "Nuvio 2.0 pronta", a.x + 26, a.y + 44, 1);
    sTxt(TXT_G18R, "Cresce da ilha do relógio", a.x + 26, a.y + 82, 0.55f);
    sChip("Instalar agora", a.x + 26, a.y + 116, 42, 1, TXT_G18M); }
  { GfxRect p = { 1280 - 34 - 420, 300, 420, 376 };
    sIlha(p, 34);
    sCaps("Prévia", p.x + 26, p.y + 24, 1);
    sPoster("02", p.x + 26, p.y + 56, 104); sPoster("12", p.x + 144, p.y + 56, 104); sPoster("15", p.x + 262, p.y + 56, 104);
    sBar((GfxRect){ p.x + 26, p.y + 236, 368, 8 }, 0.58f, 1);
    sTxt(TXT_G18R, "Continuar assistindo · 58%", p.x + 26, p.y + 258, 0.55f); }
}

static void cenaDescanso(int s) {
  if (s == 0) {   // Vitrine: arte inteira, logo/titulo e meta a esquerda
    img("05.jpg", (GfxRect){ 0, 0, 1280, 720 }, 0, 1);
    sVeu((GfxRect){ 0, 300, 1280, 420 }, 0, 0.75f);
    gfx_cor((GfxRect){ 0, 0, 1280, 720 }, 0, 0, 0, 0, 0.18f);
    sCaps("No seu catálogo", 70, 410, 1);
    sTxt(TXT_W20_HERO, "Título", 66, 440, 1);
    sTxt(TXT_G18R, "Filme", 70, 590, 0.6f);
    { TxtLinha ok = txt(TXT_ILHA_APOIO, "OK para abrir");
      GfxRect r = { 1280 - 70 - ok.w - 52, 620, ok.w + 52, 44 };
      sIlha(r, 22); txtMeio(ok, r.x + 26, r.y, 44, 1); }
  } else {
    gfx_cor((GfxRect){ 0, 0, 1280, 720 }, 0, 0, 0, 0, 1);
    if (s == 1) {   // Relogio: numeral fino, data e a proxima estreia
      TxtLinha h = txt(TXT_DESC_HORA, "21:47"), d = txt(TXT_V2_26, "domingo"), p = txt(TXT_G18R, "Série · T1 E3");
      txt_desenhar_alpha(h, 640 - h.w * 0.5f, 170, 0.62f);
      txt_desenhar_alpha(d, 640 - d.w * 0.5f, 180 + h.h, 0.45f);
      sCaps("Próxima estreia", 640 - capsLarg(TXT_AJ_CAPS13, "Próxima estreia", 2.2f) * 0.5f, 250 + h.h, 0.6f);
      txt_desenhar_alpha(p, 640 - p.w * 0.5f, 280 + h.h, 0.45f);
    } else {        // So escurecer: quase tudo apagado
      TxtLinha h = txt(TXT_G26B, "21:47");
      txt_desenhar_alpha(h, 880, 560, 0.35f);
    }
  }
}

static void cenaHome(int s) {
  int mod = s == 0, i;
  float L = mod ? 0 : 96, X = L + (mod ? 150 : 50), H = mod ? 520 : 400;
  static const char *const LS[4] = { "21", "13", "05", "08" };
  static const char *const IC[5] = { "aj_house", "aj_search", "aj_film", "aj_bookmark", "aj_calendar" };
  gfx_cor((GfxRect){ 0, 0, 1280, 720 }, 0, 0.039f, 0.043f, 0.055f, 1);
  img("03.jpg", (GfxRect){ L, 0, 1280 - L, H }, 0, 1);
  sVeu((GfxRect){ L, 0, (1280 - L) * 0.6f, H }, 2, 0.85f);
  sVeu((GfxRect){ L, H * 0.4f, 1280 - L, H * 0.6f + 1 }, 0, 1.0f);
  sRelogio();
  { float y = mod ? 200 : 140;
    sCaps("Série · 2 temporadas", X, y, 1.4f);
    sTxt(TXT_AJ_NUM64, "Série em destaque", X, y + 22, 1);
    sTxt(TXT_G20M, "2024 · 8 episódios · 4K HDR", X, y + 104, 0.6f);
    { float cx = X;
      cx += sChip("Assistir", cx, y + 140, 54, 1, TXT_G21B) + 12;
      sChip("Mais informações", cx, y + 140, 54, 0, TXT_G21B); } }
  { float y = mod ? 536 : 420;
    sCaps(mod ? "Continuar assistindo" : "Em alta agora", X, y, 1);
    for (i = 0; i < 4; i++) sLand(LS[i], (GfxRect){ X + i * 292, y + 26, 276, 155 }, i == 0); }
  if (!mod) {
    gfx_recorte(146, 372, 1280 - 146, 26);
    for (i = 0; i < 6; i++) { static const char *const P[6] = { "02", "12", "15", "19", "05", "08" }; sPoster(P[i], 146 + i * 134, 372 - 150, 120); }
    gfx_sem_recorte();
    { TxtLinha t = txt(TXT_G18R, "Um pedaço da fileira de cima aparece aqui");
      GfxRect r = { 520, 300, t.w + 44, 44 };
      sIlha(r, 22); txtMeio(t, r.x + 22, r.y, 44, 1); }
    gfx_vidro_ou_solido((GfxRect){ 0, 0, 96, 720 }, 0, GFX_VIDRO_DENS, 1.0f, 0.039f, 0.043f, 0.055f, 0.86f);
    gfx_cor((GfxRect){ 95, 0, 1, 720 }, 0, 1, 1, 1, 0.10f);
    for (i = 0; i < 5; i++) {
      GfxRect r = { 33, 360 - 2.5f * 56 + i * 56 - 15, 30, 30 };
      if (i == 0) iconeA(IC[i], r, 1); else icone(IC[i], r, 0.65f);
    }
  } else {
    GfxRect rail = { 26, 150, 84, 420 };
    sIlha(rail, 42);
    for (i = 0; i < 5; i++) {
      GfxRect b = { rail.x + 16, rail.y + 22 + i * 78, 52, 52 };
      if (i == 0) { float ar, ag, ab; acento(&ar, &ag, &ab); gfx_cor(b, 0.5f, ar, ag, ab, 1); iconeT(IC[i], (GfxRect){ b.x + 13, b.y + 13, 26, 26 }, 1); }
      else icone(IC[i], (GfxRect){ b.x + 13, b.y + 13, 26, 26 }, 0.7f);
    }
  }
}

static void cenaTitulo(int s) {
  int ser = s == 1, i;
  img("13.jpg", (GfxRect){ 0, 0, 1280, 720 }, 0, 1);
  sVeu((GfxRect){ 0, 0, 1280 * 0.7f, 720 }, 2, 0.94f);
  sVeu((GfxRect){ 0, 720 * 0.45f, 1280, 720 * 0.55f + 1 }, 0, 0.95f);
  sRelogio();
  sTxt(TXT_AJ_NUM64, "TÍTULO", 58, 72, 1);
  sTxt(TXT_G20M, ser ? "2 temporadas · 2024 · TV-MA" : "2h 14min · 2023 · 14 anos", 60, 156, 0.6f);
  { float cx = 60;
    cx += sChip(ser ? "Continuar T1 E3" : "Assistir", cx, 196, 54, 1, TXT_G21B) + 12;
    cx += sChip("Assistir trailer", cx, 196, 54, 0, TXT_G21B) + 12;
    gfx_cor((GfxRect){ cx, 196, 54, 54 }, 0.5f, 1, 1, 1, 0.10f);
    icone("aj_bookmark", (GfxRect){ cx + 16, 212, 22, 22 }, 1); }
  { GfxRect n = { 60, 274, 520, 112 };
    static const char *const V[3] = { "8,6", "93%", "84" }, *const K[3] = { "IMDb", "Tomatoes", "TMDB" };
    sIlha(n, 30);
    sCaps("Notas", n.x + 26, n.y + 18, 1);
    for (i = 0; i < 3; i++) { sTxt(TXT_LOG_N44, V[i], n.x + 26 + i * 150, n.y + 34, 1); sTxt(TXT_ILHA_APOIO, K[i], n.x + 28 + i * 150, n.y + 84, 0.55f); } }
  { GfxRect f = { 1280 - 34 - 360, 100, 360, 82 };
    static const float C[3][3] = { { 0.996f, 0.710f, 0.694f }, { 0.533f, 0.878f, 0.965f }, { 0.949f, 0.804f, 0.392f } };
    sIlha(f, 30);
    for (i = 0; i < 3; i++) sAv(C[i][0], C[i][1], C[i][2], i == 0 ? "A" : i == 1 ? "B" : "C", f.x + 22 + i * 32, f.y + 18, 46, 0);
    sTxt(TXT_ILHA_ITEM, "3 amigos", f.x + 150, f.y + 14, 1);
    sTxt(TXT_G18R, "já viram esse", f.x + 150, f.y + 42, 0.55f); }
  if (ser) {
    static const char *const E[4] = { "21", "00", "05", "03" };
    float cx = 60;
    cx += sChip("←", cx, 410, 34, 0, TXT_ILHA_APOIO) + 10;
    cx += sChip("Temporada 1", cx, 410, 34, 1, TXT_ILHA_APOIO) + 10;
    sChip("→", cx, 410, 34, 0, TXT_ILHA_APOIO);
    for (i = 0; i < 4; i++) {
      char t[48];
      sLand(E[i], (GfxRect){ 60 + i * 296, 458, 280, 158 }, i == 2);
      snprintf(t, sizeof t, "%d. %s", i + 1, i18n("Episódio"));
      sTxt(TXT_ILHA_ITEM, t, 60 + i * 296, 626, 1);
    }
  } else {
    static const char *const ES[3] = { "Estúdio A", "Estúdio B", "Estúdio C" };
    float cx = 60;
    sCaps("Estúdios e elenco", 60, 470, 1);
    for (i = 0; i < 3; i++) {
      TxtLinha t = txt(TXT_G20B, ES[i]);
      GfxRect r = { cx, 500, t.w + 52, 60 };
      sIlha(r, 20); txtMeio(t, r.x + 26, r.y, 60, 1);
      cx += r.w + 14;
    }
    sPoster("08", cx, 500, 96); sPoster("10", cx + 110, 500, 96); sPoster("17", cx + 220, 500, 96);
  }
}

static void cenaPlayer(int s) {
  img("08.jpg", (GfxRect){ 0, 0, 1280, 720 }, 0, 1);
  sVeu((GfxRect){ 0, 720 * 0.6f, 1280, 720 * 0.4f + 1 }, 0, 0.85f);
  sVeu((GfxRect){ 0, 0, 1280, 180 }, 1, 0.55f);
  sRelogio();
  if (s == 0) {
    GfxRect r = { 1280 - 34 - 520, 96, 520, 330 };
    float y;
    sIlha(r, 36);
    { float cx = r.x + 26; cx += sChip("Áudio", cx, r.y + 24, 42, 2, TXT_G18M) + 10; sChip("Legendas", cx, r.y + 24, 42, 1, TXT_G18M); }
    y = r.y + 82;
    sRowFoco((GfxRect){ r.x + 16, y, r.w - 32, 64 }, 20);
    sTxt(TXT_AJ_TEXTO, "Português (BR)", r.x + 36, y + 20, 1);
    sTag("em uso", r.x + r.w - 130, y + 20, 1);
    y += 68;
    sTxt(TXT_AJ_TEXTO, "English", r.x + 36, y + 20, 1); sTag("SRT", r.x + r.w - 90, y + 20, 0);
    y += 68;
    sTxt(TXT_AJ_TEXTO, "Segunda legenda", r.x + 36, y + 20, 0.55f);
    { TxtLinha t = txt(TXT_AJ_TEXTO, "English"); txt_desenhar_alpha(t, r.x + r.w - 36 - t.w, y + 20, 0.55f); }
    y += 72;
    sCaps("AutoSync", r.x + 36, y + 14, 1);
    { TxtLinha a = txt(TXT_G18M, "Minucioso");
      float w2 = a.w + 36, xx = r.x + r.w - 26 - w2;
      sChip("Minucioso", xx, y, 40, 2, TXT_G18M);
      { TxtLinha b = txt(TXT_G18M, "Rápido"); sChip("Rápido", xx - 10 - (b.w + 34.4f), y, 40, 1, TXT_G18M); } }
  } else if (s == 1) {
    GfxRect r = { 1280 - 34 - 520, 96, 520, 236 };
    sIlha(r, 36);
    sCaps("AutoSync · Minucioso", r.x + 26, r.y + 24, 1);
    sTxt(TXT_G26B, "Alinhando com o áudio…", r.x + 26, r.y + 46, 1);
    sBar((GfxRect){ r.x + 26, r.y + 94, r.w - 52, 8 }, 0.64f, 1);
    sTxt(TXT_G18R, "Lendo a referência do arquivo por HTTP Range", r.x + 26, r.y + 116, 0.55f);
    { float cx = r.x + 26; cx += sChip("Cancelar", cx, r.y + 166, 42, 2, TXT_G18M) + 10; sChip("Desfazer", cx, r.y + 166, 42, 0, TXT_G18M); }
    { TxtLinha t = txt(TXT_G18R, "sincronizada +0,40 s");
      GfxRect p = { 640 - (t.w + 70) * 0.5f, 30, t.w + 70, 48 };
      float ar, ag, ab; acento(&ar, &ag, &ab);
      sIlha(p, 24); gfx_cor((GfxRect){ p.x + 24, p.y + 19, 10, 10 }, 0.5f, ar, ag, ab, 1); txtMeio(t, p.x + 46, p.y, 48, 1); }
  } else {
    TxtLinha t = txt(TXT_G18R, "Seekr · prévia pronta"), m = txt(TXT_G18R, "+ 2:40");
    GfxRect p = { 640 - (t.w + m.w + 92) * 0.5f, 720 - 150 - 52, t.w + m.w + 92, 52 };
    float ar, ag, ab; acento(&ar, &ag, &ab);
    sIlha(p, 26); gfx_cor((GfxRect){ p.x + 24, p.y + 21, 10, 10 }, 0.5f, ar, ag, ab, 1);
    txtMeio(t, p.x + 46, p.y, 52, 1); txtMeio(m, p.x + 58 + t.w, p.y, 52, 0.55f);
  }
  { const char *f = s == 1 ? "Ela já sabia disso." : "Você não precisava vir.";
    TxtLinha t = txt(TXT_G30M, f);
    gfx_cor((GfxRect){ 50, 720 - 140 - t.h - 12, t.w + 32, t.h + 12 }, 12.0f / (t.h + 12), 0, 0, 0, 0.35f);
    txt_desenhar(t, 66, 720 - 140 - t.h - 6); }
  { TxtLinha a = txt(TXT_G18R, "Título · T1 E3"), b = txt(TXT_G18R, s == 2 ? "44:10 / 1:12:00" : "38:20 / 1:12:00");
    float y = 720 - 36 - 50 - 30;
    txt_desenhar_alpha(a, 50, y, 1); txt_desenhar_alpha(b, 1280 - 50 - b.w, y, 0.55f);
    sBar((GfxRect){ 50, y + 30, 1180, s == 2 ? 14.0f : 8.0f }, s == 2 ? 0.61f : 0.53f, 1);
    icone("aj_captions", (GfxRect){ 50, y + 56, 28, 28 }, 0.8f);
    icone("aj_play", (GfxRect){ 98, y + 56, 28, 28 }, 0.8f);
    icone("aj_list-video", (GfxRect){ 146, y + 56, 28, 28 }, 0.8f); }
}

static void cenaFontes(int s) {
  sol = 1;
  acR = 0.514f; acG = 0.898f; acB = 0.737f;
  fundoArte("05.jpg", (GfxRect){ 0, 0, 1280, 720 }, 0, 1);
  sRelogio();
  if (s == 0) {
    GfxRect r = { 300, 36, 680, 648 };
    static const char *const F[4] = { "Todas", "Só MP4", "Em cache", "Dublado" };
    float y = r.y + 26, cx = r.x + 24;
    int i;
    sIlha(r, 40);
    sCaps("Fontes", r.x + 30, y, 1);
    y += 26;
    for (i = 0; i < 4; i++) cx += sChip(F[i], cx, y, 36, i == 0 ? 1 : 2, TXT_ILHA_APOIO) + 8;
    y += 52;
    { static const struct { const char *gb, *t[3], *badge, *grupo; } L[4] = {
        { "7,8 GB", { "4K", "HDR", "Dolby Vision" }, "Melhor para esta TV", NULL },
        { "12,1 GB", { "4K", "HDR10", NULL }, NULL, "4K" },
        { "3,2 GB", { "1080p", "Dublado", NULL }, NULL, "1080p" },
        { "2,4 GB", { "1080p", "MP4", NULL }, NULL, NULL } };
      for (i = 0; i < 4; i++) {
        float ry, tx;
        int k;
        if (L[i].grupo) { sCaps(L[i].grupo, r.x + 30, y + 12, 1); y += 34; }
        if (i == 0) sRowFoco((GfxRect){ r.x + 16, y, r.w - 32, 108 }, 22);
        ry = y + 14;
        if (L[i].badge) { capsA(TXT_AJ_MINI12, L[i].badge, 2.0f, r.x + 40, ry, 1); ry += 22; }
        sTxt(TXT_ILHA_ITEM, "Série", r.x + 40, ry, 1);
        sTxt(TXT_ILHA_APOIO, "T1 E3", r.x + 40 + txt_largura(TXT_ILHA_ITEM, "Série") + 12, ry + 4, 0.55f);
        { TxtLinha g = txt(TXT_G18R, L[i].gb); txt_desenhar_alpha(g, r.x + r.w - 40 - g.w, ry + 2, 0.6f); }
        tx = r.x + 40;
        for (k = 0; k < 3 && L[i].t[k]; k++) { sTag(L[i].t[k], tx, ry + 36, k == 0 ? 1 : 0); tx += txt_largura(TXT_AJ_CAPS13, i18n(L[i].t[k])) + 24; }
        y += i == 0 ? 116 : 92;
      } }
  } else {
    GfxRect r = { 300, 36, 680, 648 };
    float x = r.x + 34, y = r.y + 30;
    sIlha(r, 40);
    sCaps("Memória para imagens agora", x, y, 1);
    sTxt(TXT_AJ_NUM64, ajustes_idioma_ingles() ? "151.4" : "151,4", x, y + 22, 1);
    { char d[48]; snprintf(d, sizeof d, i18n("de %d MB"), 240);
      sTxt(TXT_AJ_TEXTO, d, x + txt_largura(TXT_AJ_NUM64, "151,4") + 14, y + 60, 0.55f); }
    { char p[48]; TxtLinha t; snprintf(p, sizeof p, i18n("%d%% do teto"), 63); t = txtA(TXT_G18R, p); txt_desenhar(t, r.x + r.w - 34 - t.w, y + 62); }
    y += 110;
    sBar((GfxRect){ x, y, r.w - 68, 10 }, 0.63f, 1);
    y += 30;
    ajustes_ui_grafico_exemplo(x, y, r.w - 68, 170);
    y += 200;
    { static const char *const K[3] = { "Na tela agora", "StreamFit · rede da TV", "Teto" };
      char v[3][64];
      int i;
      snprintf(v[0], sizeof v[0], i18n("%d imagens · %s MB"), 38, ajustes_idioma_ingles() ? "96.2" : "96,2");
      snprintf(v[1], sizeof v[1], i18n("%d Mbps medido"), 38);
      snprintf(v[2], sizeof v[2], "240 MB · %s", i18n("pela RAM da TV"));
      for (i = 0; i < 3; i++) {
        TxtLinha k = txt(TXT_G18R, K[i]), l = txt(TXT_G18R, v[i]);
        gfx_cor((GfxRect){ x, y, r.w - 68, 1 }, 0, 1, 1, 1, 0.08f);
        txtMeio(k, x, y, 56, 0.55f); txtMeio(l, r.x + r.w - 34 - l.w, y, 56, 0.9f);
        y += 56;
      } }
  }
}

static void cenaSocial(int s) {
  static const float C[4][3] = { { 0.533f, 0.878f, 0.965f }, { 0.996f, 0.710f, 0.694f }, { 0.949f, 0.804f, 0.392f }, { 0.780f, 0.733f, 0.941f } };
  fundoArte("21.jpg", (GfxRect){ 0, 0, 1280, 720 }, 0, 1);
  if (s == 0) {
    GfxRect r = { 110, 36, 960, 648 };
    float y = r.y + 28, cx = r.x + 34;
    sRelogio();
    sIlha(r, 44);
    cx += sChip("Amigos", cx, y, 42, 1, TXT_G18M) + 10;
    cx += sChip("Atividade", cx, y, 42, 2, TXT_G18M) + 10;
    sChip("Salvos", cx, y, 42, 2, TXT_G18M);
    y += 62;
    gfx_cor((GfxRect){ r.x + 34, y, r.w - 68, 92 }, 22.0f / 92, 1, 1, 1, 0.07f);
    sAv(C[0][0], C[0][1], C[0][2], "V", r.x + 54, y + 23, 46, 0);
    sTxt(TXT_ILHA_NOME, "Você", r.x + 116, y + 18, 1);
    sTxt(TXT_ILHA_APOIO, "Uma pessoa, contas ligadas", r.x + 116, y + 52, 0.55f);
    { float tx = r.x + r.w - 54;
      static const char *const S[3] = { "Letterboxd", "Simkl", "Trakt" };
      int i;
      for (i = 0; i < 3; i++) { tx -= txt_largura(TXT_AJ_CAPS13, S[i]) + 16 + 8; sTag(S[i], tx + 8, y + 34, 1); } }
    y += 104;
    { static const char *const N[3] = { "Ana", "Bruno", "Carla" }, *const T[3] = { "assistiu agora", "visto há 2 h", "recomendou um filme" };
      int i;
      for (i = 0; i < 3; i++) {
        if (i == 0) sRowFoco((GfxRect){ r.x + 34, y, r.w - 68, 80 }, 22);
        sAv(C[i + 1][0], C[i + 1][1], C[i + 1][2], i == 0 ? "A" : i == 1 ? "B" : "C", r.x + 54, y + 17, 46, i < 2);
        sTxt(TXT_ILHA_NOME, N[i], r.x + 116, y + 26, 1);
        { TxtLinha t = txt(TXT_G18R, T[i]); float xr = r.x + r.w - 54 - (i == 2 ? 150 : 0);
          txt_desenhar_alpha(t, xr - t.w, y + 28, 0.55f); }
        if (i == 2) { TxtLinha j = txtT(TXT_ILHA_APOIO, "Já assisti"); sChip("Já assisti", r.x + r.w - 54 - j.w - 31, y + 22, 36, 1, TXT_ILHA_APOIO); }
        y += 84;
      } }
    sTxt(TXT_ILHA_APOIO, "Pedido de amizade: Recusar não avisa a pessoa.", r.x + 34, y + 14, 0.55f);
  } else {
    static const char *const P[3] = { "12", "15", "19" };
    int i;
    for (i = 0; i < 3; i++) {
      float x = 60 + i * 240;
      sPoster(P[i], x, 120, 214);
      gfx_cor((GfxRect){ x + 214 - 34 - 3, 120 + 321 - 34 - 3, 50, 50 }, 0.5f, 0.09f, 0.094f, 0.114f, 1);
      sAv(C[i + 1][0], C[i + 1][1], C[i + 1][2], i == 0 ? "A" : i == 1 ? "B" : "C", x + 214 - 34, 120 + 321 - 34, 44, 1);
    }
    sTxt(TXT_AJ_TEXTO, "Ana e Bruno viram · no pôster e na linha do hero", 60, 470, 0.8f);
    { GfxRect r = { 1280 - 34 - 470, 28, 470, 300 };
      float ar, ag, ab, y = r.y + 22;
      acento(&ar, &ag, &ab);
      sIlha(r, 36);
      gfx_cor((GfxRect){ r.x + 26, y + 8, 10, 10 }, 0.5f, ar, ag, ab, 1);
      sTxt(TXT_ILHA_ITEM, "21:40", r.x + 46, y, 1);
      sTxt(TXT_ILHA_APOIO, "Tem uma enquete para você", r.x + 46 + txt_largura(TXT_ILHA_ITEM, "21:40") + 12, y + 4, 0.55f);
      y += 42;
      sTxt(TXT_G23B, "Qual vai ser a sessão de hoje?", r.x + 26, y, 1);
      y += 44;
      sTxt(TXT_G18R, "Filme", r.x + 26, y, 1); { TxtLinha t = txt(TXT_G18R, "58%"); txt_desenhar_alpha(t, r.x + r.w - 26 - t.w, y, 0.55f); }
      sBar((GfxRect){ r.x + 26, y + 28, r.w - 52, 6 }, 0.58f, 1);
      y += 46;
      sTxt(TXT_G18R, "Série", r.x + 26, y, 1); { TxtLinha t = txt(TXT_G18R, "42%"); txt_desenhar_alpha(t, r.x + r.w - 26 - t.w, y, 0.55f); }
      sBar((GfxRect){ r.x + 26, y + 28, r.w - 52, 6 }, 0.42f, 0.5f);
      y += 50;
      txt_bloco(TXT_ILHA_APOIO, "Não quer? Ajustes › Notificações › Receber enquetes", TX, r.x + 26, y, r.w - 52, 22, 0.55f, 2); }
  }
}

static void cenaPerfis(int s) {
  static const char *const A[3] = { "00.jpg", "13.jpg", "05.jpg" }, *const N[3] = { "Perfil 1", "Perfil 2", "Perfil 3" };
  static const float C[3][3] = { { 0.533f, 0.878f, 0.965f }, { 0.949f, 0.804f, 0.392f }, { 0.780f, 0.733f, 0.941f } };
  int i;
  acR = C[s][0]; acG = C[s][1]; acB = C[s][2];
  (void)A;
  // Fundo Filmes (psestilos.c): a parede de cartazes de quem esta em foco,
  // girada como na tela de verdade, colunas alternadas. O de PIN nao tem parede.
  gfx_cor((GfxRect){ 0, 0, 1280, 720 }, 0, 0.035f, 0.04f, 0.05f, 1);
  if (s != 2) {
    int col, lin;
    gfx_girar(-0.16f, 640, 360);
    for (col = 0; col < 9; col++)
      for (lin = 0; lin < 4; lin++) {
        char n[4];
        snprintf(n, sizeof n, "%02d", (col * 4 + lin + s * 13) % 30);
        sPoster(n, -170 + col * 186.0f, -230 + lin * 268.0f + (col & 1 ? 120.0f : 0.0f), 170);
      }
    gfx_sem_girar();
  }
  gfx_cor((GfxRect){ 0, 0, 1280, 720 }, 0, 0.02f, 0.024f, 0.03f, 0.62f);
  sVeu((GfxRect){ 0, 360, 1280, 360 }, 0, 0.6f);
  { float w = capsLarg(TXT_AJ_CAPS13, "Quem está assistindo?", 2.2f); sCaps("Quem está assistindo?", 640 - w * 0.5f, 90, 1.6f); }
  for (i = 0; i < 3; i++) {
    float d = i == s ? 168 : 150, cx = 640 + (i - 1) * 206.0f, y = 150 - (d - 150) * 0.5f;
    float al = i == s ? 1.0f : 0.55f;
    char n[4];
    TxtLinha t;
    if (i == s) gfx_cor((GfxRect){ cx - d * 0.5f - 10, y - 10, d + 20, d + 20 }, 0.5f, 1, 1, 1, 1);
    if (i == s) gfx_cor((GfxRect){ cx - d * 0.5f - 6, y - 6, d + 12, d + 12 }, 0.5f, 0.05f, 0.05f, 0.06f, 1);
    gfx_cor((GfxRect){ cx - d * 0.5f, y, d, d }, 0.5f, C[i][0], C[i][1], C[i][2], al);
    snprintf(n, sizeof n, "%d", i + 1);
    t = txt_linha(TXT_AJ_NUM64, n, 16, 18, 22, 255);
    txt_desenhar_alpha(t, cx - t.w * 0.5f, y + (d - t.h) * 0.5f, al);
    t = txt(TXT_ILHA_ITEM, N[i]);
    txt_desenhar_alpha(t, cx - t.w * 0.5f, 150 + 150 + 22, al);
    if (i == 2) { TxtLinha p = txt(TXT_ILHA_APOIO, "PIN"); icone("aj_shield", (GfxRect){ cx - (p.w + 20) * 0.5f, 354, 14, 14 }, 0.55f);
      txt_desenhar_alpha(p, cx - (p.w + 20) * 0.5f + 20, 350, 0.55f); }
  }
  { GfxRect r = { 640 - 320, 430, 640, s == 2 ? 104 : 178 };
    sIlha(r, 34);
    if (s == 2) {
      icone("aj_shield", (GfxRect){ r.x + 28, r.y + 34, 34, 34 }, 1);
      sTxt(TXT_ILHA_NOME, "Continuar assistindo", r.x + 84, r.y + 22, 1);
      sTxt(TXT_G18R, "Protegido por PIN. Digite o PIN para ver.", r.x + 84, r.y + 56, 0.55f);
    } else {
      char t[64];
      snprintf(t, sizeof t, i18n("Continuar de %s"), i18n(N[s]));
      sCaps(t, r.x + 26, r.y + 22, 1);
      img(s ? "08.jpg" : "21.jpg", (GfxRect){ r.x + 26, r.y + 44, 220, 124 }, 16, 1);
      sTxt(TXT_ILHA_NOME, "Série · T1 E3", r.x + 264, r.y + 56, 1);
      sBar((GfxRect){ r.x + 264, r.y + 98, r.w - 290, 8 }, s ? 0.36f : 0.64f, 1);
      sTxt(TXT_ILHA_APOIO, "só deste dispositivo, nada sai da TV", r.x + 264, r.y + 118, 0.55f);
    } }
  { TxtLinha a = txt(TXT_ILHA_APOIO, "← → perfil"), b = txt(TXT_ILHA_APOIO, "OK entra"), c = txt(TXT_ILHA_APOIO, "Voltar sai");
    float w = a.w + b.w + c.w + 40 + 52;
    GfxRect r = { 640 - w * 0.5f, 720 - 34 - 44, w, 44 };
    sIlha(r, 22);
    txtMeio(a, r.x + 26, r.y, 44, 1); txtMeio(b, r.x + 46 + a.w, r.y, 44, 1); txtMeio(c, r.x + 66 + a.w + b.w, r.y, 44, 0.55f); }
}

static void cenaServidores(int s) {
  static const char *const N[3] = { "Jellyfin", "Emby", "Plex" };
  static const char *const MODO[3] = { "Quick Connect", "Usuário e senha", "Login por PIN" };
  static const char *const DICA[3] = { "Abra Painel › Quick Connect e digite", "Mesmo protocolo do Jellyfin", "Abra plex.tv/link e digite" };
  static const char *const COD[3] = { "482 910", "Conectado", "K7QX" };
  static const float C[3][3] = { { 0.545f, 0.486f, 1.0f }, { 0.322f, 0.761f, 0.420f }, { 0.949f, 0.694f, 0.204f } };
  int i;
  acR = C[s][0]; acG = C[s][1]; acB = C[s][2];
  fundoArte("13.jpg", (GfxRect){ 0, 0, 1280, 720 }, 0, 1);
  sRelogio();
  for (i = 0; i < 3; i++) {
    GfxRect r = { 46, 110 + i * 98, 260, 84 };
    char l[2] = { N[i][0], 0 };
    TxtLinha t = txt_linha(TXT_G23B, l, 16, 18, 22, 255);
    sIlha(r, 26);
    if (i == s) sRowFoco(r, 26);
    gfx_cor((GfxRect){ r.x + 20, r.y + 20, 44, 44 }, 14.0f / 44, C[i][0], C[i][1], C[i][2], 1);
    txt_desenhar(t, r.x + 42 - t.w * 0.5f, r.y + 42 - t.h * 0.5f);
    sTxt(TXT_ILHA_NOME, N[i], r.x + 80, r.y + 28, 1);
  }
  { GfxRect r = { 340, 110, 520, 300 };
    char t[64];
    TxtLinha c;
    sIlha(r, 38);
    sCaps(MODO[s], r.x + 30, r.y + 28, 1);
    snprintf(t, sizeof t, i18n("%s da sua casa"), N[s]);
    sTxt(TXT_G26B, t, r.x + 30, r.y + 52, 1);
    sTxt(TXT_G18R, DICA[s], r.x + 30, r.y + 94, 0.55f);
    c = txtA(s == 1 ? TXT_G30B : TXT_AJ_NUM64, COD[s]);
    txt_desenhar(c, r.x + 30, r.y + 136); }
  { GfxRect r = { 890, 110, 350, 300 };
    static const char *const L[4] = { "Fileiras na Home", "Detalhes e episódios", "Retomar de onde parou", "Visto volta pro servidor" };
    sIlha(r, 38);
    sCaps("Depois de entrar", r.x + 26, r.y + 26, 1);
    for (i = 0; i < 4; i++) {
      iconeA("aj_check", (GfxRect){ r.x + 26, r.y + 62 + i * 54 + 4, 22, 22 }, 1);
      sTxt(TXT_G18R, L[i], r.x + 58, r.y + 62 + i * 54 + 4, 1);
    } }
  { char t[64];
    static const char *const P[6] = { "08", "10", "17", "19", "05", "02" };
    snprintf(t, sizeof t, "%s · %s", i18n("Na sua Home"), N[s]);
    sCaps(t, 340, 450, 1);
    for (i = 0; i < 6; i++) sPoster(P[i], 340 + i * 164, 476, 150); }
}

static void cenaPlugins(int s) {
  GfxRect r = { 230, 40, 820, 640 };
  float y = r.y + 28, x = r.x + 32, w = r.w - 64;
  sol = 1;
  acR = 0.949f; acG = 0.804f; acB = 0.392f;
  fundoArte("08.jpg", (GfxRect){ 0, 0, 1280, 720 }, 0, 1);
  sRelogio();
  sIlha(r, 44);
  sCaps(s == 0 ? "Ajustes › Plugins" : "Ajustes › Reprodução", x, y, 1);
  y += 36;
  sRowFoco((GfxRect){ x, y, w, 72 }, 22);
  { const char *n = s == 0 ? "Plugins" : "Servidor P2P";
    sTxt(TXT_ILHA_NOME, n, x + 20, y + 22, 1);
    sTag("EXPERIMENTAL", x + 32 + txt_largura(TXT_ILHA_NOME, n), y + 24, 2);
    { TxtLinha d = txt(TXT_G18R, "Desligado"); txt_desenhar_alpha(d, x + w - 20 - 64 - 16 - d.w, y + 26, 0.55f); }
    sTog(x + w - 20 - 64, y + 18, 0); }
  y += 80;
  if (s == 0) {
    sTxt(TXT_AJ_TEXTO, "Repositório", x + 20, y + 24, 0.55f);
    { TxtLinha t = txt(TXT_G18R, "Adicionar por URL…"); txt_desenhar_alpha(t, x + w - 20 - t.w, y + 26, 0.55f); }
    y += 76;
    sTxt(TXT_AJ_TEXTO, "Meu repositório", x + 20, y + 24, 1);
    { TxtLinha t = txt(TXT_G18R, "3 scrapers"); txt_desenhar_alpha(t, x + w - 20 - 64 - 16 - t.w, y + 26, 0.55f); }
    sTog(x + w - 20 - 64, y + 18, 1);
    y += 76;
    sTxt(TXT_AJ_TEXTO, "Remover repositório", x + 20, y + 24, 1);
    { TxtLinha t = txt(TXT_G18R, "OK duas vezes"); txt_desenhar_alpha(t, x + w - 20 - t.w, y + 26, 0.55f); }
    y += 96;
    txt_bloco(TXT_G18R, "Cada scraper vira mais uma origem na folha de Fontes, rodando junto com os addons. Limites globais de memória e de pedidos.",
              TX, x, y, w, 27, 0.55f, 4);
  } else {
    sCaps("Na folha de Fontes", x, y + 12, 1);
    y += 40;
    gfx_cor((GfxRect){ x, y, w, 84 }, 22.0f / 84, 1, 1, 1, 0.05f);
    sTxt(TXT_ILHA_NOME, "Torrent · 1080p", x + 20, y + 14, 1);
    sTxt(TXT_ILHA_APOIO, "escolhido por você", x + 20, y + 48, 0.55f);
    sTag("P2P", x + w - 70, y + 30, 2);
    y += 110;
    txt_bloco(TXT_G18R, "Motor embutido, sem servidor na rede. A escolha automática nunca usa P2P. Limite de disco até 1,5 GB, memória 32 MB, para se faltar espaço e diz por quê.",
              TX, x, y, w, 27, 0.55f, 5);
  }
}

static void cenaAjustes(int s) {
  static const char *const CI[6] = { "aj_panel-top", "aj_captions", "aj_house", "aj_zap", "aj_users", "aj_book-open" };
  static const char *const CN[6] = { "Aparência", "Reprodução", "Home", "Desempenho", "Contas e serviços", "Sobre e ajuda" };
  int i;
  sol = 1;
  gfx_cor((GfxRect){ 0, 0, 1280, 720 }, 0, 0.051f, 0.055f, 0.071f, 1);
  img("00.jpg", (GfxRect){ 0, 0, 520, 720 }, 0, 1);
  sVeu((GfxRect){ 0, 0, 520, 720 }, 3, 0.9f);
  { GfxRect r = { 40, 150, 400, 250 };
    sIlha(r, 30);
    sCaps("Prévia da opção", r.x + 22, r.y + 22, 1);
    sPoster("02", r.x + 22, r.y + 50, 90); sPoster("12", r.x + 122, r.y + 50, 90); sPoster("15", r.x + 222, r.y + 50, 90);
    sTxt(TXT_ILHA_APOIO, s == 0 ? "Cada opção mostra como vai ficar" : "Memória e opções avançadas", r.x + 22, r.y + 200, 0.55f); }
  if (s == 0) {
    float x = 560, w = 1280 - 34 - 560, y = 100;
    GfxRect b = { x, y, w, 64 };
    sIlha(b, 32);
    icone("aj_search", (GfxRect){ x + 22, y + 21, 22, 22 }, 1);
    sTxt(TXT_AJ_TEXTO, "Buscar nos Ajustes", x + 58, y + 20, 0.55f);
    y += 80;
    for (i = 0; i < 6; i++) {
      if (i == 5) sRowFoco((GfxRect){ x, y, w, 64 }, 22);
      icone(CI[i], (GfxRect){ x + 20, y + 19, 26, 26 }, 1);
      sTxt(TXT_ILHA_ITEM, CN[i], x + 62, y + 20, 1);
      if (i == 5) { char t[96]; TxtLinha l; snprintf(t, sizeof t, "%s · %s", i18n("Guia de uso"), i18n("Novidades 2.0"));
        l = txt(TXT_ILHA_APOIO, t); txt_desenhar_alpha(l, x + w - 20 - l.w, y + 24, 0.55f); }
      y += 68;
    }
  } else {
    float x = 560, w = 1280 - 34 - 560, y = 100;
    sCaps("Desempenho desta TV", x, y, 1);
    y += 28;
    sRowFoco((GfxRect){ x, y, w, 72 }, 22);
    icone("aj_sliders-horizontal", (GfxRect){ x + 20, y + 23, 26, 26 }, 1);
    sTxt(TXT_AJ_TEXTO, "Mostrar opções avançadas", x + 62, y + 24, 1);
    sTog(x + w - 20 - 64, y + 18, 1);
    y += 76;
    icone("aj_zap", (GfxRect){ x + 20, y + 23, 26, 26 }, 1);
    sTxt(TXT_AJ_TEXTO, "Memória para imagens", x + 62, y + 24, 1);
    { TxtLinha t = txt(TXT_G18R, "Automático"); txt_desenhar_alpha(t, x + w - 20 - t.w, y + 26, 0.55f); }
    y += 76;
    icone("aj_captions", (GfxRect){ x + 20, y + 23, 26, 26 }, 0.55f);
    sTxt(TXT_AJ_TEXTO, "AutoSync pelo áudio", x + 62, y + 24, 0.55f);
    { TxtLinha t = txt(TXT_ILHA_APOIO, "Só no Android"); txt_desenhar_alpha(t, x + w - 20 - t.w, y + 28, 0.55f); }
    y += 92;
    { GfxRect m = { x, y, w, 150 };
      sIlha(m, 28);
      sCaps("Memória agora", m.x + 24, m.y + 22, 1);
      sTxt(TXT_LOG_N44, ajustes_idioma_ingles() ? "151.4" : "151,4", m.x + 24, m.y + 42, 1);
      { char d[48]; snprintf(d, sizeof d, i18n("de %d MB"), 240); sTxt(TXT_G18R, d, m.x + 34 + txt_largura(TXT_LOG_N44, "151,4"), m.y + 62, 0.55f); }
      sBar((GfxRect){ m.x + 24, m.y + 112, m.w - 48, 8 }, 0.63f, 1); }
  }
}

typedef void (*CenaFn)(int s);
static const CenaFn CENA[N20_NCAP] = { cenaVisual, cenaDescanso, cenaHome, cenaTitulo, cenaPlayer, cenaFontes,
                                      cenaSocial, cenaPerfis, cenaServidores, cenaPlugins, cenaAjustes };
static int nEst(int c) { return CAP[c].st[2] ? 3 : 2; }

// ------------------------------------------------------------------ a lista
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
  if (ajustes_animacoes_reduzidas()) {
    prevIdx = -1;
    idx = i;
    trocaMs = 160.0f;
    troca = 1.0f;
  } else {
    prevIdx = idx;
    idx = i;
    trocaMs = (troca < 1.0f) ? (troca * 160.0f) : 0.0f;
    troca = modal21_crossfade(trocaMs, 160.0f, 0);
  }
  focoFim = 0;
  focoCap = 0;
}

// ------------------------------------------------------------------ API simples
void novidades20_dir(const char *d) { if (d && d[0]) snprintf(dirArte, sizeof dirArte, "%s", d); }
int  novidades20_aberto(void) { return aberto; }
int  novidades20_visivel(void) { return aberto || entrada > 0.002f || telaP5.estado != M21_FECHADO; }
int  novidades20_pedido(void) { int p = pedido; pedido = N20_PEDIU_NADA; return p; }
void novidades20_aparelho(int d) { devForcado = d; }
int  novidades20_dev(void) { return dev(); }
const char *novidades20_dev_nome(void) { return devNome(); }
int  novidades20_telas(void) { return nLista; }
int  novidades20_tela(void) { return idx; }
int  novidades20_tela_tipo(int i) { return i >= 0 && i < nLista ? lista[i] : N20_HERO; }
int  novidades20_estado(int c) { return c >= 0 && c < N20_NCAP ? est[c] : 0; }
int  novidades20_estados(int c) { return c >= 0 && c < N20_NCAP ? nEst(c) : 0; }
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
int  novidades20_disponivel(int c, int item) {
  if (c < 0 || c >= N20_NCAP || item < 0 || item >= 9) return 0;
  if (item < 3) return temAqui(CAP[c].l[item].so);
  return CAP[c].e[item - 3].t ? temAqui(CAP[c].e[item - 3].so) : 0;
}
void novidades20_ir(int t) {
  if (t >= 0 && t < nLista) {
    idx = t;
    prevIdx = -1;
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
  if (!modal21_p5_abrir(&telaP5, MODAL21_FORMA_TELA, orig, orig.h * 0.5f,
                        (GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f,
                        1, 0, ajustes_animacoes_reduzidas()))
    return;
  aberto = 1;
  decidido = 1;
  novo = n ? 1 : 0;
  essencial = 0;
  idx = 0;
  prevIdx = -1;
  montarLista();
  idx = 0;
  memset(est, 0, sizeof est);
  focoHero = 0; focoCap = 0; focoFim = 0; saindo = 0; focoSair = 0;
  sairBlurCapturado = 0;
  trocaMs = 160.0f;
  troca = 1.0f;
  memset(&sairP5, 0, sizeof sairP5);
  if (ajustes_animacoes_reduzidas()) {
    telaP5.estado = M21_ABERTO;
    telaP5.p = 1.0f;
    telaP5.veuA = 1.0f;
    telaP5.alfaConteudo = 1.0f;
    telaP5.formaA = 1.0f;
    telaP5.curRect = telaP5.destino;
    telaP5.curRaio = 0.0f;
    entrada = 1.0f;
  } else {
    entrada = 0.0f;
  }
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
                                0.0f, 0.0f, MODAL21_PERGUNTA_W - 96.0f, 30.0f, 0.0f, 3);
  return 44.0f + 44.0f + 16.0f + bodyH + 36.0f + MODAL21_BOTAO_H + 44.0f;
}

static void abrirSair(void) {
  GfxRect orig = { 0 };
  if (!ilha_rect(&orig.x, &orig.y, &orig.w, &orig.h) || orig.w < 10.0f)
    orig = modal21_p5_origem_padrao();
  GfxRect dest = modal21_p5_destino_pergunta(medirPerguntaSairH());
  if (!modal21_p5_abrir(&sairP5, MODAL21_FORMA_PERGUNTA, orig, orig.h * 0.5f,
                        dest, (float)NV_R_ISLAND, 1, 0, ajustes_animacoes_reduzidas()))
    return;
  saindo = 1;
  focoSair = 0;
  sairBlurCapturado = 0;
  if (ajustes_animacoes_reduzidas()) {
    sairP5.estado = M21_ABERTO;
    sairP5.p = 1.0f;
    sairP5.veuA = 1.0f;
    sairP5.alfaConteudo = 1.0f;
    sairP5.formaA = 1.0f;
    sairP5.curRect = dest;
    sairP5.curRaio = (float)NV_R_ISLAND;
  }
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
  } else if (k == SDLK_UP || k == SDLK_DOWN) {
    est[t] = (est[t] + 1) % nEst(t);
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
#define PEEK_W 1000.0f
#define PEEK_H 562.0f
int novidades20_mini_renders(void) { return miniRenderCount; }
void novidades20_mini_renders_zerar(void) { miniRenderCount = 0; }
static int chaveCena(int c) {
  float r, g, b;
  ajustes_acento(&r, &g, &b);
  return ((c * 4 + est[c]) * 2 + ajustes_vidro()) * 4096 + (int)(r * 15) * 256 + (int)(g * 15) * 16 + (int)(b * 15);
}
static void renderCena(int m, int c) {
  int pend0 = txt_pendentes;
  if (!gfx_mini_alvo(&mini[m], (int)PEEK_W, (int)PEEK_H)) { miniPronto[m] = 0; return; }
  miniRenderCount++;
  faltas = 0;
  gfx_mini_comecar(&mini[m], 0, 0, PEEK_W / 1280.0f);
  gfx_cor((GfxRect){ 0, 0, 1280, 720 }, 0, GFX_TOK_RGB(NV_C_GLASS_BG), 1);
  sol = 0; acR = -1;
  CENA[c](est[c]);
  sol = 0; acR = -1;
  gfx_mini_terminar();
  miniVoltas[m]++;
  miniPronto[m] = faltas == 0 && txt_pendentes == pend0 && miniVoltas[m] >= 2;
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
  if (aberto) pedirArtes();
  if (red) {
    troca = 1.0f;
    trocaMs = 160.0f;
    prevIdx = -1;
    miniCruza = 1.0f;
    return;
  }
  if (troca < 1.0f) {
    trocaMs += (dt > 0.0f ? dt * 1000.0f : 0.0f);
    troca = modal21_crossfade(trocaMs, 160.0f, 0);
    if (troca >= 1.0f) prevIdx = -1;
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
static void ptCapEstado(int c, int z) { (void)z; if (c >= 0 && c < N20_NCAP) est[c] = (est[c] + 1) % nEst(c); }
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
  else if (a == 2) { int t = tipo(); if (t >= 0) est[t] = (est[t] + 1) % nEst(t); else irPara(idx + 1); }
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

static void desenhaRelogioAvatarEm(float xRight, float yCenter, float a) {
  char horaBuf[16] = "21:33";
  time_t ag = time(NULL);
  struct tm tmBuf, *tmPtr = localtime_r(&ag, &tmBuf);
  if (tmPtr) snprintf(horaBuf, sizeof horaBuf, "%02d:%02d", tmPtr->tm_hour, tmPtr->tm_min);
  float ax = xRight - 36.0f, ay = yCenter - 18.0f;
  menu_avatar(ax, ay, 36.0f, a);
  gfx_cor((GfxRect){ ax - 16.0f, yCenter - 12.0f, 1.0f, 24.0f }, 0.0f,
          GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * a);
  TxtLinha l = txt_linha_bruta(TXT_PAPEL_BODY_L, horaBuf, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  txt_desenhar_alpha(l, ax - 32.0f - (float)l.w, yCenter - (float)l.h * 0.5f, a);
}

static void desenhaTopoTela(const char *tituloBruto, const char *metaBruta, int ocultarRelogio, float a) {
  TxtLinha tit = txt_linha_corta_bruta(TXT_PAPEL_DISPLAY, tituloBruto,
                                       GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 1080.0f);
  txt_desenhar_alpha(tit, 120.0f, 44.0f, a);
  if (metaBruta && metaBruta[0]) {
    TxtLinha meta = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, metaBruta,
                                          GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 480.0f);
    float my = 44.0f + ((float)tit.h - (float)meta.h) * 0.5f + 4.0f;
    txt_desenhar_alpha(meta, 120.0f + (float)tit.w + 24.0f, my, a * GFX_TOK_A(NV_C_GLASS_FG_66));
  }
  if (!ocultarRelogio) desenhaRelogioAvatarEm(1850.0f, 66.0f, a);
}

static void desenhaTrilhoInferior(int ativoCap, int concluido, const char *dirBruto, float a) {
  int total = nCapsVis();
  float dx = 120.0f, y = 1020.0f;
  for (int i = 0; i < total; i++) {
    float dw = (!concluido && i == ativoCap) ? 44.0f : 20.0f;
    unsigned cor = concluido
      ? NV_C_PRESSURE_OK
      : (i == ativoCap ? NV_C_GLASS_FG : (i < ativoCap ? NV_C_GLASS_FG_45 : NV_C_GLASS_HIGHLIGHT));
    float al = concluido ? a : a * (i == ativoCap ? 1.0f : GFX_TOK_A(cor));
    gfx_cor((GfxRect){ dx, y, dw, 4.0f }, 0.5f, GFX_TOK_RGB(cor), al);
    if (aberto && !saindo) ponteiro_alvo(dx - 2.0f, y - 14.0f, dw + 4.0f, 32.0f, ponteiroNada, ptIr, i + 1, 0);
    dx += dw + 8.0f;
  }
  if (dirBruto && dirBruto[0]) {
    TxtLinha dir = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, dirBruto,
                                         GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 520.0f);
    txt_desenhar_alpha(dir, 1850.0f - (float)dir.w, 1022.0f - (float)dir.h * 0.5f,
                       a * GFX_TOK_A(NV_C_GLASS_FG_66));
  }
}

static float capTag(const char *s, int amarelo, float x, float y, float a) {
  char up[120];
  idioma_maiusc_em(ajustes_idioma(), up, sizeof up, i18n(s));
  unsigned bg = amarelo ? NV_C_PRESSURE_WARN : (vid() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP);
  unsigned fg = amarelo ? NV_C_GLASS_TINTA : NV_C_GLASS_FG;
  TxtLinha t = txt_linha_bruta(TXT_PAPEL_MIN, up, GFX_TOK_BYTES(fg), 255);
  float w = (float)t.w + 20.0f, h = 26.0f;
  if (a > 0.002f) {
    gfx_cor((GfxRect){ x, y, w, h }, 0.5f, GFX_TOK_RGB(bg), (amarelo ? 1.0f : GFX_TOK_A(bg)) * a);
    txtMeio(t, x + 10.0f, y, h, a);
  }
  return w;
}

// --- HERO (V01-C1..V01-C7)
static void desenhaPreviaV01(float a) {
  static const char *const POSTERS[6] = { "02", "05", "08", "12", "15", "19" };
  GfxRect c1 = { 870.0f, 200.0f, 980.0f, 548.0f };
  GfxRecorteAnt rec = gfx_recorte_dentro(c1.x, c1.y, c1.w, c1.h);
  img("00.jpg", c1, (float)NV_R_PANEL, a);
  gfx_cor(c1, (float)NV_R_PANEL / c1.h, GFX_TOK_RGB(NV_C_GLASS_BG), 0.34f * a);
  gfx_veu_css((GfxRect){ c1.x, c1.y, c1.w * 0.68f, c1.h }, 2, 1.0f, 1.0f, 0.80f * a);
  gfx_veu_css((GfxRect){ c1.x, c1.y + 180.0f, c1.w, c1.h - 180.0f }, 0, 1.0f, 1.0f, 0.94f * a);
  {
    TxtLinha ht = txt_linha_corta(TXT_PAPEL_TITLE, "Série em destaque",
                                  GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 520.0f);
    TxtLinha hm = txt_linha_corta(TXT_PAPEL_MIN, "2024 · 8 episódios · 4K HDR",
                                  GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 520.0f);
    TxtLinha cta = txt_linha_corta(TXT_PAPEL_MIN, "Ver título",
                                   GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 180.0f);
    TxtLinha rk = txt_linha_corta(TXT_PAPEL_MIN, "Em alta",
                                  GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 320.0f);
    txt_desenhar_alpha(ht, c1.x + 32.0f, c1.y + 28.0f, a);
    txt_desenhar_alpha(hm, c1.x + 32.0f, c1.y + 66.0f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
    GfxRect ctaR = { c1.x + 32.0f, c1.y + 96.0f, (float)cta.w + 28.0f, 30.0f };
    unsigned ctaBg = vid() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
    unsigned ctaRim = vid() ? NV_C_GLASS_HIGHLIGHT : NV_C_ISLAND_SOLID_STROKE;
    gfx_cor(ctaR, 0.5f, GFX_TOK_RGB(ctaBg), GFX_TOK_A(ctaBg) * a);
    gfx_anel(ctaR, 0.5f, 1.0f, GFX_TOK_RGB(ctaRim), GFX_TOK_A(ctaRim) * a);
    txtMeio(cta, ctaR.x + 14.0f, ctaR.y, ctaR.h, a);
    txt_desenhar_alpha(rk, c1.x + 32.0f, c1.y + 148.0f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
  }
  for (int i = 0; i < 6; i++) {
    char rel[40];
    snprintf(rel, sizeof rel, "poster/%s.jpg", POSTERS[i]);
    img(rel, (GfxRect){ c1.x + 32.0f + (float)i * 130.0f, c1.y + 178.0f, 114.0f, 171.0f },
        (float)NV_R_COMPACT, a * 0.94f);
  }
  gfx_recorte_voltar(rec);
  {
    unsigned rim = vid() ? NV_C_GLASS_HIGHLIGHT : NV_C_ISLAND_SOLID_STROKE;
    gfx_anel(c1, (float)NV_R_PANEL / c1.h, 1.0f, GFX_TOK_RGB(rim), GFX_TOK_A(rim) * a);
    TxtLinha t1 = txt_linha_corta(TXT_PAPEL_BODY_L_STRONG, "01 · Uma nova Home",
                                  GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 620.0f);
    TxtLinha s1 = txt_linha_corta(TXT_PAPEL_CAPTION, "Fileiras dinâmicas · Luz adaptativa",
                                  GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 620.0f);
    txt_desenhar_alpha(t1, c1.x + 32.0f, c1.y + c1.h - 80.0f, a);
    txt_desenhar_alpha(s1, c1.x + 32.0f, c1.y + c1.h - 46.0f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
  }

  GfxRect c2 = { 870.0f, 772.0f, 480.0f, 196.0f };
  GfxRecorteAnt rec2 = gfx_recorte_dentro(c2.x, c2.y, c2.w, c2.h);
  img("21.jpg", c2, (float)NV_R_CONTAINER, a);
  gfx_cor(c2, (float)NV_R_CONTAINER / c2.h, GFX_TOK_RGB(NV_C_GLASS_BG), 0.36f * a);
  gfx_veu_css((GfxRect){ c2.x, c2.y + 36.0f, c2.w, c2.h - 36.0f }, 0, 1.0f, 1.0f, 0.92f * a);
  {
    TxtLinha p = txt_linha_corta(TXT_PAPEL_MIN, "3 títulos curtos",
                                 GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 160.0f);
    TxtLinha clk = txt_linha_bruta(TXT_PAPEL_MIN, "21:40", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    TxtLinha ini = txt_linha_bruta(TXT_PAPEL_MIN, "A", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    float islW = 14.0f + 8.0f + 8.0f + (float)p.w + 10.0f + 1.0f + 10.0f + (float)clk.w + 8.0f + 22.0f + 10.0f;
    if (islW > c2.w - 36.0f) islW = c2.w - 36.0f;
    GfxRect isl = { c2.x + c2.w - 18.0f - islW, c2.y + 16.0f, islW, 38.0f };
    float ar, ag, ab;
    acento(&ar, &ag, &ab);
    unsigned bgIsl = vid() ? NV_C_GLASS_ISLAND : NV_C_ISLAND_SOLID_FILL;
    unsigned rimIsl = vid() ? NV_C_GLASS_HIGHLIGHT : NV_C_ISLAND_SOLID_STROKE;
    gfx_cor(isl, 0.5f, GFX_TOK_RGB(bgIsl), GFX_TOK_A(bgIsl) * a);
    gfx_anel(isl, 0.5f, 1.0f, GFX_TOK_RGB(rimIsl), GFX_TOK_A(rimIsl) * a);
    gfx_cor((GfxRect){ isl.x + 14.0f, isl.y + 15.0f, 8.0f, 8.0f }, 0.5f, ar, ag, ab, a);
    txtMeio(p, isl.x + 30.0f, isl.y, isl.h, a);
    float dx = isl.x + 30.0f + (float)p.w + 10.0f;
    gfx_cor((GfxRect){ dx, isl.y + 11.0f, 1.0f, 16.0f }, 0.0f,
            GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * a);
    txtMeio(clk, dx + 11.0f, isl.y, isl.h, a);
    GfxRect av = { isl.x + isl.w - 30.0f, isl.y + 8.0f, 22.0f, 22.0f };
    gfx_cor(av, 0.5f, GFX_TOK_RGB(NV_C_PROFILE_1), a);
    txtMeio(ini, av.x + (av.w - (float)ini.w) * 0.5f, av.y, av.h, a);
  }
  gfx_recorte_voltar(rec2);
  {
    unsigned rim = vid() ? NV_C_GLASS_HIGHLIGHT : NV_C_ISLAND_SOLID_STROKE;
    gfx_anel(c2, (float)NV_R_CONTAINER / c2.h, 1.0f, GFX_TOK_RGB(rim), GFX_TOK_A(rim) * a);
    TxtLinha t2 = txt_linha_corta(TXT_PAPEL_BODY_L_STRONG, "02 · A ilha do relógio",
                                  GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 420.0f);
    TxtLinha s2 = txt_linha_corta(TXT_PAPEL_CAPTION, "Status ao vivo em um canto",
                                  GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 420.0f);
    txt_desenhar_alpha(t2, c2.x + 26.0f, c2.y + c2.h - 74.0f, a);
    txt_desenhar_alpha(s2, c2.x + 26.0f, c2.y + c2.h - 42.0f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
  }

  GfxRect c3 = { 1370.0f, 772.0f, 480.0f, 196.0f };
  GfxRecorteAnt rec3 = gfx_recorte_dentro(c3.x, c3.y, c3.w, c3.h);
  img("08.jpg", c3, (float)NV_R_CONTAINER, a);
  gfx_veu_css((GfxRect){ c3.x, c3.y + 36.0f, c3.w, c3.h - 36.0f }, 0, 1.0f, 1.0f, 0.92f * a);
  {
    GfxRect miniS = { c3.x + c3.w - 224.0f, c3.y + 18.0f, 206.0f, 134.0f };
    gfx_cor(miniS, (float)NV_R_CARD / miniS.h, GFX_TOK_RGB(NV_C_GLASS_MODAL), GFX_TOK_A(NV_C_GLASS_MODAL) * a);
    gfx_anel(miniS, (float)NV_R_CARD / miniS.h, 1.0f, GFX_TOK_RGB(NV_C_GLASS_HIGHLIGHT),
             GFX_TOK_A(NV_C_GLASS_HIGHLIGHT) * a);
    gfx_icone((GfxRect){ miniS.x + 14.0f, miniS.y + 14.0f, 18.0f, 18.0f }, "aj_wand-sparkles",
              GFX_TOK_RGB(NV_C_GLASS_FG), a);
    TxtLinha sn = txt_linha_corta(TXT_PAPEL_MIN, "Nuvio Sense",
                                  GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 148.0f);
    txt_desenhar_alpha(sn, miniS.x + 38.0f, miniS.y + 14.0f, a);
    for (int k = 0; k < 3; k++) {
      char rel[40];
      snprintf(rel, sizeof rel, "poster/%s.jpg", POSTERS[k + 1]);
      img(rel, (GfxRect){ miniS.x + 14.0f + (float)k * 62.0f, miniS.y + 46.0f, 52.0f, 76.0f },
          (float)NV_R_BADGE, a * 0.88f);
    }
  }
  gfx_recorte_voltar(rec3);
  {
    unsigned rim = vid() ? NV_C_GLASS_HIGHLIGHT : NV_C_ISLAND_SOLID_STROKE;
    gfx_anel(c3, (float)NV_R_CONTAINER / c3.h, 1.0f, GFX_TOK_RGB(rim), GFX_TOK_A(rim) * a);
    TxtLinha t3 = txt_linha_corta(TXT_PAPEL_BODY_L_STRONG, "03 · Nuvio Sense",
                                  GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 420.0f);
    TxtLinha s3 = txt_linha_corta(TXT_PAPEL_CAPTION, "Descoberta e ajustes guiados",
                                  GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 420.0f);
    txt_desenhar_alpha(t3, c3.x + 26.0f, c3.y + c3.h - 74.0f, a);
    txt_desenhar_alpha(s3, c3.x + 26.0f, c3.y + c3.h - 42.0f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
  }
}

static void telaHero(float a, int ocultarRelogio) {
  static const char *const HIL[3] = { "Nova Home e Glass", "A ilha do relógio", "Nuvio Sense" };
  static const char *const HID[3] = {
    "Fileiras dinâmicas, luz adaptativa e uma tela mais calma.",
    "Avisos, downloads e amigos reunidos em um só canto.",
    "Peça com suas palavras, filtre por clima ou resolva a reprodução."
  };
  static const char *const HIC[3] = { "aj_sparkles", "aj_bell", "aj_wand-sparkles" };
  static const char *const R[3] = { "Começar o guia", "Só o que muda", "Ver depois" };
  char meta[96];
  snprintf(meta, sizeof meta, i18n("%d capítulos · ~4 min"), nCapsVis());
  desenhaTopoTela(i18n("Novidades do Nuvio 2.0"), meta, ocultarRelogio, a);

  float x = 120.0f, wCol = 690.0f, y = 304.0f;
  y += txt_bloco_corta(TXT_PAPEL_HERO, "Uma nova Home, a ilha do relógio e o Sense.",
                       GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, wCol, 58.0f, a, 3) + 14.0f;
  y += txt_bloco_corta(TXT_PAPEL_BODY,
                       novo ? "Boas-vindas ao Nuvio 2.0. Pare quando quiser — o guia fica em Ajustes › Sobre e ajuda."
                            : "Pare quando quiser — o guia fica em Ajustes › Sobre e ajuda.",
                       GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, wCol, 30.0f,
                       a * GFX_TOK_A(NV_C_GLASS_FG_66), 2) + 28.0f;

  for (int i = 0; i < 3; i++) {
    cartaoSuperficie((GfxRect){ x, y, 40.0f, 40.0f }, 20.0f, a);
    icone(HIC[i], (GfxRect){ x + 10.0f, y + 10.0f, 20.0f, 20.0f }, a);
    TxtLinha lt = txt_linha_corta(TXT_PAPEL_CAPTION_STRONG, HIL[i],
                                  GFX_TOK_BYTES(NV_C_GLASS_FG), 255, wCol - 56.0f);
    TxtLinha ld = txt_linha_corta(TXT_PAPEL_CAPTION, HID[i],
                                  GFX_TOK_BYTES(NV_C_GLASS_FG), 255, wCol - 56.0f);
    txt_desenhar_alpha(lt, x + 56.0f, y - 1.0f, a);
    txt_desenhar_alpha(ld, x + 56.0f, y + 21.0f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
    y += 68.0f;
  }

  float by = y + 20.0f > 776.0f ? y + 20.0f : 776.0f;
  float bx = x;
  for (int i = 0; i < 3; i++) {
    float bw = modal21_botao_largura(R[i], NULL);
    modal21_botao((GfxRect){ bx, by, bw, MODAL21_BOTAO_H },
                  R[i], NULL, focoHero == i && !saindo, MODAL21_BTN_NORMAL, a);
    if (aberto && !saindo) ponteiro_alvo(bx, by, bw, MODAL21_BOTAO_H, ptHeroFoco, ptHeroOk, i, 0);
    bx += bw + 16.0f;
  }

  desenhaPreviaV01(a);
}

// --- CAPITULO (V02 + B5)
static void telaCap(int c, float a, int ocultarRelogio, int congelado) {
  static const char *const B[3] = { "Próximo", "Anterior", "Ir ao resumo" };
  const Cap *C = &CAP[c];
  int st = est[c] % nEst(c), pos = posCap(c), total = nCapsVis();
  char meta[96], segBuf[160];
  snprintf(meta, sizeof meta, i18n("Capítulo %d de %d"), pos, total);
  desenhaTopoTela(i18n(C->nome), meta, ocultarRelogio, a);

  float x = 120.0f, wCol = 590.0f, y = 216.0f;
  if (C->exp) {
    capTag("Experimental", 1, x, y, a);
    y += 38.0f;
  }
  y += txt_bloco_corta(TXT_PAPEL_DISPLAY, C->sum, GFX_TOK_BYTES(NV_C_GLASS_FG),
                       x, y, wCol, 48.0f, a, 2) + 20.0f;

  for (int i = 0; i < 3; i++) {
    const Linha *l = &C->l[i];
    int tem = temAqui(l->so);
    float la = tem ? 1.0f : 0.42f;
    const char *ic = i == 0 ? C->ic : (i == 1 ? "aj_sparkles" : "aj_check");
    cartaoSuperficie((GfxRect){ x, y + 2.0f, 40.0f, 40.0f }, 20.0f, la * a);
    icone(ic, (GfxRect){ x + 10.0f, y + 12.0f, 20.0f, 20.0f }, la * a);
    float fimX = x + 56.0f;
    float h = rico(i18n(l->t), TXT_PAPEL_BODY, TXT_G21B,
                   x + 56.0f, y, wCol - 56.0f, 28.0f,
                   0.92f * la * a, la * a, &fimX, 3);
    const char *tg = tem ? l->tag : "Não neste aparelho";
    if (tg) {
      int am = tem && l->tipo == TG_AMARELO;
      float ew = capTag(tg, am, 0.0f, 0.0f, 0.0f);
      if (fimX + 10.0f + ew <= x + wCol)
        capTag(tg, am, fimX + 10.0f, y + h - 28.0f + 1.0f, la * a);
      else {
        capTag(tg, am, x + 56.0f, y + h + 4.0f, la * a);
        h += 32.0f;
      }
    }
    y += (h < 42.0f ? 42.0f : h) + 14.0f;
  }

  if (C->e[0].t) {
    y += 4.0f;
    TxtLinha tb = txt_linha_corta(TXT_PAPEL_MIN, "Também", GFX_TOK_BYTES(NV_C_GLASS_FG), 255, wCol);
    txt_desenhar_alpha(tb, x, y, a * GFX_TOK_A(NV_C_GLASS_FG_66));
    y += 24.0f;
    float colW = (wCol - 16.0f) * 0.5f;
    int ne = 0;
    while (ne < 6 && C->e[ne].t) ne++;
    int nRows = (ne + 1) / 2;
    for (int row = 0; row < nRows && y + 24.0f <= 764.0f; row++) {
      for (int col = 0; col < 2; col++) {
        int k = row * 2 + col;
        if (k >= ne) break;
        const Linha *el = &C->e[k];
        int tem = temAqui(el->so);
        float ea = (tem ? 0.78f : 0.36f) * a;
        float ex = x + (float)col * (colW + 16.0f);
        unsigned dotC = (tem && el->tipo == TG_AMARELO) ? NV_C_PRESSURE_WARN : NV_C_GLASS_FG_66;
        gfx_cor((GfxRect){ ex, y + 8.0f, 6.0f, 6.0f }, 0.5f, GFX_TOK_RGB(dotC), ea);
        TxtLinha et = txt_linha_corta(TXT_PAPEL_CAPTION, el->t,
                                      GFX_TOK_BYTES(NV_C_GLASS_FG), 255, colW - 14.0f);
        txt_desenhar_alpha(et, ex + 14.0f, y, ea);
      }
      y += 26.0f;
    }
  }

  float by = y + 14.0f > 776.0f ? y + 14.0f : 776.0f;
  if (by > 836.0f) by = 836.0f;
  float bx = x;
  for (int i = 0; i < 3; i++) {
    float bw = modal21_botao_largura(B[i], NULL);
    modal21_botao((GfxRect){ bx, by, bw, MODAL21_BOTAO_H },
                  B[i], NULL, focoCap == i && !saindo, MODAL21_BTN_NORMAL, a);
    if (aberto && !saindo) ponteiro_alvo(bx, by, bw, MODAL21_BOTAO_H, ptCapFoco, ptCapOk, i, 0);
    bx += bw + 16.0f;
  }

  GfxRect palco = { 756.0f, 216.0f, 1094.0f, 692.0f };
  cartaoSuperficie(palco, (float)NV_R_PANEL, a);
  GfxRect cenaR = { palco.x + 16.0f, palco.y + 16.0f, palco.w - 32.0f, 598.0f };
  peekEm(c, cenaR, (float)NV_R_CARD, a, congelado);
  if (aberto && !saindo) ponteiro_alvo(cenaR.x, cenaR.y, cenaR.w, cenaR.h, ponteiroNada, ptCapEstado, c, 0);

  {
    float fy = palco.y + palco.h - 62.0f;
    gfx_cor((GfxRect){ palco.x + 24.0f, fy, palco.w - 48.0f, 1.0f }, 0.0f,
            GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * a);
    gfx_icone((GfxRect){ palco.x + 26.0f, fy + 21.0f, 18.0f, 18.0f }, "aj_layers",
              GFX_TOK_RGB(NV_C_GLASS_FG_66), a * GFX_TOK_A(NV_C_GLASS_FG_66));
    TxtLinha stTxt = txt_linha_corta(TXT_PAPEL_CAPTION, C->st[st],
                                     GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 680.0f);
    txtMeio(stTxt, palco.x + 54.0f, fy + 14.0f, 32.0f, a * GFX_TOK_A(NV_C_GLASS_FG_66));

    int nS = nEst(c);
    float sx = palco.x + palco.w - 24.0f - (float)nS * 18.0f + 8.0f;
    for (int i = 0; i < nS; i++) {
      unsigned dcor = (i == st) ? NV_C_GLASS_FG : NV_C_GLASS_HIGHLIGHT;
      float da = (i == st) ? a : a * GFX_TOK_A(NV_C_GLASS_HIGHLIGHT);
      gfx_cor((GfxRect){ sx + (float)i * 18.0f, fy + 25.0f, 10.0f, 10.0f }, 0.5f,
              GFX_TOK_RGB(dcor), da);
    }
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
  acento(&ar, &ag, &ab);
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
      int n = 0;
      for (int c = 0; c < N20_NCAP; c++) if (!CAP[c].exp) n++;
      float passo = n > 0 ? (626.0f / (float)n) : 56.0f;
      if (passo > 64.0f) passo = 64.0f;
      for (int c = 0; c < N20_NCAP; c++) if (!CAP[c].exp) {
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
      static const char *const B[6] = { "Plugins", "P2P", "Opacidade do vidro e Vidro fosco", "Zoom do trailer (Tizen .tpk)", "AutoSync pelo áudio", "Cache de busca e volume até 200%" };
      static const int SO[6] = { ALS, ALS, 0, DS, DA, DA };
      char h[96];
      snprintf(h, sizeof h, i18n("No seu aparelho · %s"), i18n(devNome()));
      TxtLinha hk = txt_linha_corta_bruta(TXT_PAPEL_LABEL_S, h, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, iw);
      txt_desenhar_alpha(hk, ix, iy, a);
      iy += 42.0f;
      for (int k = 0; k < 6; k++) {
        int ok = temAqui(SO[k]);
        item3(B[k], ok ? "Disponível" : "Não neste aparelho", ok ? 0 : 2, ix, iy, iw, (ok ? 1.0f : 0.55f) * a);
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
    "Nova Home e Glass", "Player e legendas",
    "Social e amigos", "Ajustes"
  };
  static const struct { const char *ic, *tit, *sub, *dir; } AT[3] = {
    { "aj_book-open", "Guia de uso", "12 capítulos sobre Home, Orbit, Sense e TV ao vivo", "105 recursos" },
    { "aj_sparkles", "Novidades da 2.0", "Reveja os 11 capítulos ou vá direto ao que mudou", "Este guia" },
    { "aj_gamepad-2", "Dicas do controle", "Atalhos rápidos para o seu controle ou tela sensível", "4 atalhos" }
  };
  char fimMeta[64], qs[4][64];
  int total = nCapsVis();
  snprintf(qs[0], sizeof qs[0], "%s %d–%d", i18n("Capítulos"), posCap(0), posCap(3));
  snprintf(qs[1], sizeof qs[1], "%s %d–%d", i18n("Capítulos"), posCap(4), posCap(5));
  snprintf(qs[2], sizeof qs[2], "%s %d–%d", i18n("Capítulos"), posCap(6), posCap(7));
  if (essencial) snprintf(qs[3], sizeof qs[3], i18n("Capítulo %d"), posCap(10));
  else snprintf(qs[3], sizeof qs[3], "%s %d–%d", i18n("Capítulos"), posCap(8), posCap(10));

  desenhaTopoTela(i18n("Tudo pronto"), i18n("Guia concluído"), ocultarRelogio, a);

  float x = 120.0f, wCol = 660.0f;
  {
    GfxRect badge = { x, 290.0f, 54.0f, 54.0f };
    cartaoSuperficie(badge, 27.0f, a);
    gfx_anel(badge, 0.5f, 1.5f, GFX_TOK_RGB(NV_C_PRESSURE_OK), a);
    gfx_icone((GfxRect){ badge.x + 15.0f, badge.y + 15.0f, 24.0f, 24.0f }, "aj_check",
              GFX_TOK_RGB(NV_C_PRESSURE_OK), a);
  }
  {
    float y = 372.0f;
    y += txt_bloco_corta(TXT_PAPEL_HERO, "Você está pronto para o Nuvio 2.0.",
                         GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, wCol, 58.0f, a, 2) + 14.0f;
    txt_bloco_corta(TXT_PAPEL_BODY,
                    "Reabra este guia ou explore cada recurso em Ajustes › Sobre e ajuda.",
                    GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, wCol, 30.0f,
                    a * GFX_TOK_A(NV_C_GLASS_FG_66), 2);
  }

  for (int i = 0; i < 4; i++) {
    int col = i % 2, lin = i / 2;
    GfxRect card = { x + (float)col * 338.0f, 588.0f + (float)lin * 84.0f, 322.0f, 72.0f };
    cartaoSuperficie(card, (float)NV_R_CARD, a);
    gfx_icone((GfxRect){ card.x + 16.0f, card.y + 27.0f, 18.0f, 18.0f }, "aj_check",
              GFX_TOK_RGB(NV_C_PRESSURE_OK), a);
    TxtLinha lt = txt_linha_corta(TXT_PAPEL_CAPTION_STRONG, QT[i],
                                  GFX_TOK_BYTES(NV_C_GLASS_FG), 255, card.w - 58.0f);
    TxtLinha ls = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, qs[i],
                                        GFX_TOK_BYTES(NV_C_GLASS_FG), 255, card.w - 58.0f);
    txt_desenhar_alpha(lt, card.x + 44.0f, card.y + 14.0f, a);
    txt_desenhar_alpha(ls, card.x + 44.0f, card.y + 38.0f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
  }

  {
    float bx = x, by = 776.0f;
    for (int i = 0; i < nBotoesFim(); i++) {
      const char *rot = rotuloFim(botaoFim(i));
      float bw = modal21_botao_largura(rot, NULL);
      modal21_botao((GfxRect){ bx, by, bw, MODAL21_BOTAO_H },
                    rot, NULL, focoFim == i && !saindo, MODAL21_BTN_NORMAL, a);
      if (aberto && !saindo) ponteiro_alvo(bx, by, bw, MODAL21_BOTAO_H, ptFimFoco, ptFimOk, i, 0);
      bx += bw + 16.0f;
    }
  }

  {
    GfxRect dir = { 842.0f, 216.0f, 1008.0f, 692.0f };
    cartaoSuperficie(dir, (float)NV_R_PANEL, a);
    GfxRect ban = { dir.x + 28.0f, dir.y + 28.0f, dir.w - 56.0f, 296.0f };
    GfxRecorteAnt rec = gfx_recorte_dentro(ban.x, ban.y, ban.w, ban.h);
    img("13.jpg", ban, (float)NV_R_TILE, a);
    gfx_veu_css((GfxRect){ ban.x, ban.y + 60.0f, ban.w, ban.h - 60.0f }, 0, 1.0f, 1.0f, 0.94f * a);
    gfx_recorte_voltar(rec);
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
      txt_desenhar_alpha(bt, ban.x + 24.0f, ban.y + ban.h - 116.0f, a);
      txt_bloco_corta(TXT_PAPEL_BODY,
                      "Explore 105 recursos com busca ao vivo, reveja este guia ou confira os atalhos do seu controle.",
                      GFX_TOK_BYTES(NV_C_GLASS_FG), ban.x + 24.0f, ban.y + ban.h - 72.0f,
                      ban.w - 48.0f, 26.0f, a * GFX_TOK_A(NV_C_GLASS_FG_66), 2);
    }

    for (int i = 0; i < 3; i++) {
      GfxRect row = { dir.x + 28.0f, ban.y + ban.h + 20.0f + (float)i * 112.0f, dir.w - 56.0f, 96.0f };
      int focado = (focoFim == 3 + i && !saindo);
      if (focado) {
        float ar, ag, ab;
        acento(&ar, &ag, &ab);
        gfx_cor(row, (float)NV_R_CARD / row.h, GFX_TOK_RGB(vid() ? NV_C_GLASS_CHIP : NV_C_SOLID_ROW_FOCUS), a);
        gfx_anel(row, (float)NV_R_CARD / row.h, 2.0f, ar, ag, ab, a);
      } else {
        cartaoSuperficie(row, (float)NV_R_CARD, a);
      }
      if (aberto && !saindo) ponteiro_alvo(row.x, row.y, row.w, row.h, ptFimAtalhoFoco, ptFimAtalhoOk, i, 0);
      GfxRect icBox = { row.x + 20.0f, row.y + 26.0f, 44.0f, 44.0f };
      cartaoSuperficie(icBox, 22.0f, a);
      icone(AT[i].ic, (GfxRect){ icBox.x + 11.0f, icBox.y + 11.0f, 22.0f, 22.0f }, a);
      TxtLinha dt = txt_linha_corta(TXT_PAPEL_CAPTION_STRONG, AT[i].tit,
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
      txt_desenhar_alpha(dt, row.x + 82.0f, row.y + 23.0f, a);
      txt_desenhar_alpha(ds, row.x + 82.0f, row.y + 50.0f, a * GFX_TOK_A(NV_C_GLASS_FG_66));

      TxtLinha dr = txt_linha_corta(TXT_PAPEL_CAPTION, AT[i].dir,
                                    GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 180.0f);
      txtMeio(dr, row.x + row.w - 46.0f - (float)dr.w, row.y, row.h, a * GFX_TOK_A(NV_C_GLASS_FG_66));
      icone("aj_chevron-right", (GfxRect){ row.x + row.w - 34.0f, row.y + (row.h - 18.0f) * 0.5f, 18.0f, 18.0f },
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
    txt_desenhar_alpha(tit, px, d.y + 44.0f, ac);
    desenhaRelogioAvatarEm(d.x + d.w - 48.0f, d.y + 44.0f + (float)tit.h * 0.5f, ac);
    txt_bloco_corta(TXT_PAPEL_BODY, V04_CORPO, GFX_TOK_BYTES(NV_C_GLASS_FG),
                    px, d.y + 44.0f + (float)tit.h + 16.0f, pw, 30.0f,
                    ac * GFX_TOK_A(NV_C_GLASS_FG_66), 3);

    float bw = (pw - MODAL21_BOTAO_GAP) * 0.5f;
    float by = d.y + d.h - 44.0f - MODAL21_BOTAO_H;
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
static void n20TelefoneEstado(int s, int c) {
  if (!aberto || saindo || tipo() != c || c < 0 || c >= N20_NCAP || s < 0 || s >= nEst(c)) return;
  est[c] = s;
}
static float n20TelefoneRico(const char *s, float x, float y, float w, float a) {
  char texto[2048]; size_t n = 0;
  const char *p = i18n(s);
  while (*p && n + 1 < sizeof texto) {
    if (!strncmp(p, "<b>", 3)) p += 3;
    else if (!strncmp(p, "</b>", 4)) p += 4;
    else texto[n++] = *p++;
  }
  texto[n] = 0;
  return telefonecartao_texto(TXT_V2_24, texto, x, y, w, 33, a);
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
    y += n20TelefoneRico(V04_CORPO, x, y, w, .7f * a);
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
    y += telefonecartao_texto(TXT_AJ_SEG, GRUPO[C->g], x, y, w, 30, .6f * a) + 12;
    y += telefonecartao_titulo(C->nome, x, y, w, a);
    if (C->exp) y += telefonecartao_texto(TXT_AJ_SEG, "Experimental", x, y, w, 30, .7f * a) + 12;
    float ph = fminf(320, n20Telefone.corpo.h * .5f), pw = ph * PEEK_W / PEEK_H;
    if (pw > w) { ph *= w / pw; pw = w; }
    if (a > 0) n20TelefonePrevia(t, (GfxRect){x + (w - pw) * .5f, y, pw, ph}, a);
    y += ph + 16;
    for (int s = 0; s < nEst(t); s++) y += n20TelefoneControle(C->st[s], x, y, w, est[t] == s, n20TelefoneEstado, s, t, a);
    y += 12;
    for (int i = 0; i < 3; i++) {
      const Linha *l = &C->l[i]; int tem = temAqui(l->so);
      y += n20TelefoneRico(l->t, x, y, w, (tem ? .9f : .42f) * a) + 12;
      const char *tag = tem ? l->tag : "Não neste aparelho";
      if (tag) y += telefonecartao_texto(TXT_AJ_SEG, tag, x, y, w, 30, .6f * a) + 12;
      y += 12;
    }
    if (C->e[0].t) {
      y += telefonecartao_texto(TXT_AJ_SEG, "Também", x, y, w, 30, .6f * a) + 8;
      for (int i = 0; i < 6 && C->e[i].t; i++) {
        int tem = temAqui(C->e[i].so);
        y += telefonecartao_item(NULL, C->e[i].t, tem ? (C->e[i].tag ? C->e[i].tag : "") : "Não neste aparelho",
                                 x, y, w, (tem ? .85f : .42f) * a);
      }
      y += 8;
    }
    y += n20TelefoneControle("Ir ao resumo", x, y, w, 0, ptAcao, 4, 0, a);
    y += n20TelefoneControle("Ver depois", x, y, w, 0, ptLater, 0, 0, a);
  } else if (t == N20_RESUMO) {
    static const char *const B[4] = { "Plugins", "Servidor P2P", "Opacidade do vidro / Vidro fosco", "Receber enquetes" };
    static const char *const S[4] = { "Desligado, experimental", "Desligado, experimental", "Opções de teste", "Ligado, dá pra desligar" };
    static const char *const AP[6] = { "Plugins", "P2P", "Opacidade do vidro e Vidro fosco", "Zoom do trailer (Tizen .tpk)", "AutoSync pelo áudio", "Cache de busca e volume até 200%" };
    static const int SO[6] = { ALS, ALS, 0, DS, DA, DA };
    y += telefonecartao_titulo("O que muda pra você", x, y, w, a);
    if (essencial) y += telefonecartao_texto(TXT_V2_26, "Só o essencial.", x, y, w, 36, .6f * a) + 8;
    y += telefonecartao_texto(TXT_V2_26, "Tudo isso já vem na 2.0. O que for experimental fica desligado até você ligar.", x, y, w, 36, .6f * a) + 24;
    y += telefonecartao_texto(TXT_AJ_SEG, "Você vai notar logo", x, y, w, 30, .7f * a) + 16;
    for (int c = 0; c < N20_NCAP; c++) if (!CAP[c].exp) y += telefonecartao_item("aj_check", CAP[c].nome, CAP[c].sum, x, y, w, a);
    y += telefonecartao_texto(TXT_AJ_SEG, "Vem desligado ou em teste", x, y, w, 30, .7f * a) + 16;
    for (int i = 0; i < 4; i++) y += telefonecartao_item(NULL, B[i], S[i], x, y, w, a);
    char aparelho[96]; snprintf(aparelho, sizeof aparelho, i18n("No seu aparelho · %s"), i18n(devNome()));
    y += telefonecartao_texto(TXT_AJ_SEG, aparelho, x, y, w, 30, .7f * a) + 16;
    for (int i = 0; i < 6; i++) {
      int tem = temAqui(SO[i]);
      y += telefonecartao_item(NULL, AP[i], tem ? "Disponível" : "Não neste aparelho", x, y, w, (tem ? 1 : .5f) * a);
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
    static const char *const R[2] = { "Continuar", "Sair assim mesmo" };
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
  }
  float a = telaP5.alfaConteudo;
  if (a > 0.002f) {
    int recortado = (telaP5.estado != M21_ABERTO);
    GfxRecorteAnt rec = { 0 };
    if (recortado) rec = modal21_p5_recorte_iniciar(&telaP5);
    if (prevIdx >= 0 && prevIdx < nLista && troca < 1.0f) {
      float aA = a * anim_clamp(2.0f * (1.0f - troca), 0.0f, 1.0f);
      float aB = a * troca;
      desenharTelaIdx(prevIdx, aA, 1, 1);
      desenharTelaIdx(idx, aB, 1, 0);
      if (!sairVis) desenhaRelogioAvatarEm(1850.0f, 66.0f, a);
    } else {
      desenharTelaIdx(idx, a, sairVis, 0);
    }
    if (recortado) modal21_p5_recorte_encerrar(rec);
  }
  if (sairVis) dialogo();
}
