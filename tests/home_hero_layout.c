// Reuse the headless Home fixture and its stubs; test the actual copy layout
// and identity policy called by desenhaCopiaHero, without a GL window/network.
#define main hero_identity_fixture_main
#include "heroidentidade_home.c"
#undef main

float gfx_escala_tela_txt(void) { return 1.0f; }

// Implementações mínimas do caminho real de salvar usado pelo hero na TV.
// A fixture não linka biblioteca/salvos/ilha; os contadores provam que o OK da
// segunda ação executa a mesma sequência da tela de título.
static int chamouSalvos, chamouAtividade, chamouRemoto, chamouBiblioteca, chamouAviso;
int biblioteca_na_lista(int i) {
  const CatItem *c = cat_item(i);
  return c ? c->naLista : 0;
}
void biblioteca_alternar_lista(int i) { (void)i; chamouBiblioteca++; }
int salvos_definir(const CatItem *ci, int salvo) { (void)ci; (void)salvo; chamouSalvos++; return 1; }
void atividade_salvo(const CatItem *ci, int salvar) { (void)ci; (void)salvar; chamouAtividade++; }
int ilhasalvar_perguntar(const CatItem *ci, int entrar) { (void)ci; (void)entrar; return 0; }
void ilhasalvar_executar(const CatItem *ci, int entrar) {
  chamouSalvos++; chamouAtividade++; chamouRemoto++; chamouAviso++;
  cat_definir_na_lista_imdb(ci->imdb, entrar);
}

// Dependências laterais do dispatcher real home_evento_. O teste quer as
// teclas/OK do hero, não Farol, conta, Home vazia ou recomendação por gesto.
const char *addons_base_por_id(const char *id) { (void)id; return ""; }
int cf_pin_id_pasta(const ColFolder *pasta, char *dst, size_t tam) {
  (void)pasta; if (dst && tam) dst[0] = 0; return 0;
}
int contalib_tem_conta(void) { return 0; }
int trakt_ativo(void) { return 0; }
int simkl_ativo(void) { return 0; }
int farol_fileira(const char *chave) { (void)chave; return 0; }
void farol_registrar_vista(const char *chaveFil) { (void)chaveFil; }
void farol_registrar_aberta(const char *chaveFil, int coluna, const CatItem *ci) {
  (void)chaveFil; (void)coluna; (void)ci;
}
void farolsinal_origem(const CatItem *ci, int origem) { (void)ci; (void)origem; }
void farolsinal_uso_limpar_alvo(const CatItem *ci) { (void)ci; }
unsigned faroldica_geracao(void) { return 0; }
int faroldica_dia_atual(void) { return 0; }
int faroldica_atual(FarolDica *out) { if (out) memset(out, 0, sizeof *out); return 0; }
int faroldica_dispensar(void) { return 0; }
FarolDicaExec faroldica_executar(const FarolDica *d) {
  (void)d; return (FarolDicaExec){ .tipo = FD_EXEC_NADA, .ok = 0, .catIdx = -1 };
}
int homevazio_ativo(int fileiras) { (void)fileiras; return 0; }
int homevazio_evento(const SDL_Event *e) { (void)e; return 0; }
int layout_modo_mobile(void) { return 0; }
void marco(const char *nome) { (void)nome; }
int prox_seguinte(const CatItem *ci, const CatEp *eps, int n, int limiarPct,
                  long long agoraMs, ProxSugestao *saida) {
  (void)ci; (void)eps; (void)n; (void)limiarPct; (void)agoraMs; (void)saida; return 0;
}
int sensesofa_ativo(void) { return 0; }

static void teclaHero(SDL_EventType tipo, SDL_Keycode tecla) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = tipo;
  e.key.keysym.sym = tecla;
  home_evento_(&e);
}
static void okHero(void) {
  teclaHero(SDL_KEYDOWN, SDLK_RETURN);
  teclaHero(SDL_KEYUP, SDLK_RETURN);
}
static void prepararCatalogoHero(CatItem *itens, CatFileira *linha) {
  memset(itens, 0, sizeof(CatItem) * 3);
  memset(linha, 0, sizeof *linha);
  for (int i = 0; i < 3; i++) {
    snprintf(itens[i].imdb, sizeof itens[i].imdb, "tt7900%d", i + 1);
    snprintf(itens[i].titulo, sizeof itens[i].titulo, "Hero %d", i + 1);
  }
  snprintf(itens[0].tipo, sizeof itens[0].tipo, "movie");
  snprintf(itens[1].tipo, sizeof itens[1].tipo, "series");
  snprintf(itens[1].imdb, sizeof itens[1].imdb, "tt79002:2:4");
  itens[1].temporada = 2; itens[1].episodio = 4; itens[1].progresso = 50;
  snprintf(itens[2].tipo, sizeof itens[2].tipo, "series");
  snprintf(linha->chave, sizeof linha->chave, "catalogo_teste");
  snprintf(linha->titulo, sizeof linha->titulo, "Catálogo");
  linha->ini = 0; linha->n = 3;
  cat_definir_tudo(itens, 3, linha, 1);
  nFileiras = 1;
  fileiras[0] = (Fileira){ .tipo = FILEIRA_NORMAL, .n = 3, .ini = 0, .escala = 1.0f };
  focoHero = 1; heroAtual = heroAnterior = heroPendente = 0; heroDesejado = -1;
  heroAcao = HERO_ACAO_PLAY; heroCinema.oculta = 0;
  okDesde = okPressionando = okLongDisparado = okConsumirSoltura = 0;
}
static void testarAcoesHeroTv(void) {
  static CatItem itens[3];
  static CatFileira linha;
  char rot[96];
  prepararCatalogoHero(itens, &linha);

  heroRotuloPlay(cat_item_exato(0), rot, sizeof rot);
  assert(!strcmp(rot, "Assistir"));
  heroRotuloPlay(cat_item_exato(1), rot, sizeof rot);
  assert(!strcmp(rot, "Continuar T2:E4"));
  heroRotuloPlay(cat_item_exato(2), rot, sizeof rot);
  assert(!strcmp(rot, "Ver título"));

  assert(heroAcoesTv());
  assert(ajustes_shot_valor("heroSectionEnabled", 1));
  assert(!heroAcoesTv());
  heroAcao = HERO_ACAO_LISTA;
  chamouSalvos = chamouAtividade = chamouRemoto = chamouBiblioteca = chamouAviso = 0;
  okHero();
  assert(home_pediu_abrir() == 1 && chamouSalvos == 0 && chamouBiblioteca == 0);
  assert(ajustes_shot_valor("heroSectionEnabled", 0));
  assert(heroAcoesTv());
  heroAcao = HERO_ACAO_PLAY;
  ponteiroHeroAcao(HERO_ACAO_LISTA, 0);
  assert(heroAcao == HERO_ACAO_LISTA && focoHero);
  ponteiroHeroAcao(HERO_ACAO_PLAY, 0);
  assert(heroAcao == HERO_ACAO_PLAY);
  ponteiroHeroAcao(HERO_ACAO_LISTA, 0);
  ponteiroHero(0, 0);
  assert(heroAcao == HERO_ACAO_PLAY);
  teclaHero(SDL_KEYDOWN, SDLK_RIGHT);
  assert(heroAcao == HERO_ACAO_LISTA);
  teclaHero(SDL_KEYDOWN, SDLK_LEFT);
  assert(heroAcao == HERO_ACAO_PLAY);

  heroAtual = heroPendente = 0; heroDesejado = -1;
  okHero();
  assert(home_pediu_tocar() == 1 && home_pediu_abrir() == 0);
  heroAtual = heroPendente = 1; heroDesejado = -1;
  okHero();
  assert(home_pediu_tocar() == 1 && home_pediu_abrir() == 0);
  heroAtual = heroPendente = 2; heroDesejado = -1;
  okHero();
  assert(home_pediu_abrir() == 1 && home_pediu_tocar() == 0);

  heroAtual = heroPendente = 0; heroDesejado = -1; heroAcao = HERO_ACAO_LISTA;
  chamouSalvos = chamouAtividade = chamouRemoto = chamouBiblioteca = chamouAviso = 0;
  okHero();
  assert(cat_item_exato(0)->naLista == 1);
  assert(chamouSalvos == 1 && chamouAtividade == 1 && chamouRemoto == 1 &&
         chamouBiblioteca == 1 && chamouAviso == 1);
  heroRotuloLista(cat_item_exato(0), rot, sizeof rot);
  assert(!strcmp(rot, "Salvo"));
  okHero();
  assert(cat_item_exato(0)->naLista == 0);
  heroRotuloLista(cat_item_exato(0), rot, sizeof rot);
  assert(!strcmp(rot, "Salvar"));
  assert(chamouSalvos == 2 && chamouBiblioteca == 2);

  // A copia de Continuar assistindo carrega o episodio no id. A serie salva
  // pelo id base tem de valer para ela: o primeiro OK remove, nao salva de novo.
  heroAtual = heroPendente = 1; heroDesejado = -1; heroAcao = HERO_ACAO_LISTA;
  assert(cat_definir_na_lista_imdb("tt79002", 1) == 1);
  assert(cat_imdb_na_lista_fonte("tt79002:2:4"));
  heroRotuloLista(cat_item_exato(1), rot, sizeof rot);
  assert(!strcmp(rot, "Salvo"));
  okHero();
  assert(!cat_imdb_na_lista_fonte("tt79002"));
  assert(!cat_imdb_na_lista_fonte("tt79002:2:4"));
  puts("ok hero TV: play/resume/abrir, foco das ações e alternar biblioteca");
}

static void ordered(HeroCopyLayout p, float btnH, float btnGap,
                    float captionH, float sinH, float base) {
  // Logo, information, then the action at the bottom (owner 06/10).
  assert(p.logo + p.logoHeight + btnGap <= p.caption + 0.01f);
  if (captionH > 0) assert(p.caption + captionH < p.meta);
  assert(p.meta + NV_LD_HERO_META < p.secondary);
  assert(p.secondary + NV_LD_HERO_SEC < p.synopsis);
  assert(p.synopsis + sinH + btnGap <= p.action + 0.01f);
  assert(fabsf(p.action + btnH - base) < 0.01f);
}

int main(void) {
  assert(NV_FT_HERO_SIN == 22 && NV_LD_HERO_SIN == 30);
  assert(heroSinEstilo() == TXT_HERO_SIN && heroSinEntrelinha() == 30);
  static CatItem c;
  snprintf(c.logoIdiomaUrl, sizeof c.logoIdiomaUrl,
           "https://image.tmdb.org/t/p/original/title.png");
  const char *variant = "https://image.tmdb.org/t/p/w500/title.png";
  assert(heroNomeLogo(&c, NULL, 0, "pt") == 1);
  assert(heroNomeLogo(&c, variant, 0, "pt") == 0);
  snprintf(c.logoIdioma, sizeof c.logoIdioma, "und");
  assert(heroNomeLogo(&c, variant, 1, "pt") == 0);
  snprintf(c.logoIdioma, sizeof c.logoIdioma, "pt");
  assert(heroNomeLogo(&c, variant, 0, "pt-BR") == 0);
  assert(heroNomeLogo(&c, variant, 1, "pt-BR") == 0);
  snprintf(c.logoIdioma, sizeof c.logoIdioma, "en");
  assert(heroNomeLogo(&c, variant, 0, "pt") == 1);
  assert(heroNomeLogo(&c, variant, 1, "pt") == 1);
  assert(heroNomeLogo(&c, "https://other.invalid/title.png", 1, "pt") == 0);
  assert(heroNomeLogo(&c, "https://image.tmdb.org/t/p/w500/another.png", 1, "pt") == 0);
  puts("ok identity: missing, pending, matching, unknown and confirmed foreign logos");
  testarAcoesHeroTv();

  const float bases[] = {NV_SHELF_TOP - NV_HERO_COPY_GAP - 24,
                        NV_PAD_BANNER_H - NV_PAD_TEXTO_BASE,
                        NV_DIN_HERO_H - NV_DIN_TEXTO_BASE};
  const float logos[] = {NV_LOGO_HERO_H, NV_PAD_LOGO_H, NV_DIN_LOGO_H};
  for (int lay = 0; lay < 3; lay++) {
    float bh = NV_HERO_BOTAO_COMPACTO_H;
    float gap = lay == 0 ? NV_HOME_HERO_BOTAO_GAP : 22;
    float sinH = 3 * NV_LD_HERO_SIN;
    float minTop = lay == 2 ? 54 : 24;
    for (int caption = 0; caption < 2; caption++) {
      float hc = caption ? NV_LD_HERO_META : 0;
      HeroCopyLayout p = heroCopyLayout(bases[lay], sinH, 1, 1, hc, logos[lay], bh, gap, minTop, 1.0f, 0);
      ordered(p, bh, gap, hc, sinH, bases[lay]);
      assert(p.logo >= minTop - 0.01f);
      assert(p.logoHeight <= logos[lay]);
      // Real synopsis arrival keeps the bottom boundary and ordered actions.
      HeroCopyLayout empty = heroCopyLayout(bases[lay], 0, 0, 0, 0, logos[lay], bh, gap, minTop, 1.0f, 0);
      assert(fabsf(empty.action + bh - bases[lay]) < 0.01f);
      assert(empty.logo + empty.logoHeight + gap <= empty.action + 0.01f);
    }
  }
  // Moderna without the button: the slot collapses and the block settles on
  // the base; the logo keeps its size and moves down with the text.
  for (int syn = 0; syn < 2; syn++)
    for (int hl = 0; hl < 2; hl++) {
      float lh = hl ? NV_LOGO_HERO_H : 90.0f, sh = syn ? 3 * NV_LD_HERO_SIN : 0;
      float b = NV_SHELF_TOP - NV_HERO_COPY_GAP - 24, bh = NV_HERO_BOTAO_COMPACTO_H;
      HeroCopyLayout on = heroCopyLayout(b, sh, 1, 1, 0, lh, bh, NV_HOME_HERO_BOTAO_GAP, 24, 1.0f, 0);
      HeroCopyLayout off = heroCopyLayout(b, sh, 1, 1, 0, lh, bh, NV_HOME_HERO_BOTAO_GAP, 24, 0.0f, 0);
      assert(off.logoHeight == on.logoHeight);
      assert(fabsf(off.synopsis + sh - b) < 0.01f);
      assert(fabsf(on.synopsis + sh + NV_HOME_HERO_BOTAO_GAP + bh - b) < 0.01f);
      assert(off.logo > on.logo);
      HeroCopyLayout mid = heroCopyLayout(b, sh, 1, 1, 0, lh, bh, NV_HOME_HERO_BOTAO_GAP, 24, 0.5f, 0);
      assert(mid.logo > on.logo && mid.logo < off.logo);
      assert(mid.action >= mid.synopsis + sh);   // the fading button never covers the text
    }
  puts("ok layout: Moderna block settles on the base when the button slot collapses");
  puts("ok layout: Moderna, Padrão, Dinâmica; captions, compact synopsis, empty information");
  return 0;
}
