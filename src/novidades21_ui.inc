// Componentes do guia de TV. O mesmo mapa de transformações rege desenho e
// toque, inclusive durante a entrada e em janelas que não são 16:9.
#define BRANCO NV_C_TEXT_PRIMARY
#define TINTA NV_C_AJ_FOCO_TINTA
#define SUAVE NV_C_PN_FOCO_APERTO
#define MUTED NV_C_P8_NAME_REST
#define MENTA NV_C_HOME21_C_8FEBC0
#define OURO NV_C_P8_CINEMA_KICKER
#define PALCO ((GfxRect){0, 0, 1920, 1080})
#define RECURSO "estreia21/novidades/"
#define FOTO_SALA "guia20/past-lives-hero.jpg"
#define LOGO_SALA "guia20/past-lives-logo.png"
#define FOTO_ESPACO "guia20/interstellar-hero.jpg"
#define FOTO_CHEGADA "guia20/arrival-hero.jpg"

static const char *const canais[] = {"esportes/soccer-high.jpg", "esportes/racing-high.jpg",
  "esportes/basketball-high.jpg", "esportes/tennis-high.jpg"};
static const char *const post[] = {
  "guia20/dune-part-two-poster.jpg", "guia20/interstellar-poster.jpg", "guia20/past-lives-poster.jpg",
  "guia20/arrival-poster.jpg", "guia20/the-batman-poster.jpg", "guia20/the-bear-poster.jpg",
  "guia20/severance-poster.jpg", "guia20/blade-runner-2049-poster.jpg", "guia20/andor-poster.jpg",
  "estreia21/novidades/lotr-fellowship-poster.jpg", "estreia21/novidades/lotr-two-towers-poster.jpg",
  "estreia21/novidades/lotr-return-of-the-king-poster.jpg"
};
static const char *const pessoas[] = {RECURSO "memo_23.png", RECURSO "memo_27.png", RECURSO "memo_30.png"};
static const char *const versao[] = {
  "estreia21/novidades/dois.png", "estreia21/novidades/ponto.png", "estreia21/novidades/um.png"
};
static const unsigned tons[] = {
  NV_C_AC_OURO_ROSE, NV_C_AJ_PECA_8FB8FF, NV_C_P8_MANAGE_FG,
  OURO, NV_C_P8_HALO_CYAN, NV_C_P8_HALO_VIOLET
};

static float fase(float t, float atraso, float d) {
  float u = 1 - anim_clamp((t - atraso) / d, 0, 1);
  return 1 - u * u * u;
}
static float entrada(float atraso) { return guia.manual ? 1 : fase(guia.tempoTela, atraso, .40f); }

typedef struct { GfxTransforma ant; float alfa; } Grupo;
static Grupo grupo(float x, float y, float escala, float alfa) {
  Grupo g = {gfx_transforma_ler(), gfx_opacidade_grupo};
  gfx_transformar_sobre(0, 0, escala, x, y);
  gfx_opacidade_grupo *= alfa;
  return g;
}
static Grupo subir(float k, float altura) { return grupo(0, (1 - k) * altura, 1, k); }
static void restaurar(Grupo g) {
  gfx_transforma_por(g.ant);
  gfx_opacidade_grupo = g.alfa;
}
static GfxRect lugar(GfxRect r) {
  GfxTransforma t = gfx_transforma_ler();
  if (t.on) {
    r.x = t.ox + (r.x - t.ox) * t.s + t.dx;
    r.y = t.oy + (r.y - t.oy) * t.s + t.dy;
    r.w *= t.s; r.h *= t.s;
  }
  return r;
}

static void apontar(int f, int pagina) {
  if (pagina != geracao || !novidades21_aberto()) return;
  if (guia.local.tela == FILME) {
    if (!controle(f) || !guia.painel) return;
    guia.tempoPainel = 0;
  }
  focar(f);
}
static void clicar(int f, int pagina) {
  if (pagina != geracao || !novidades21_aberto()) return;
  if (guia.local.tela == FILME) {
    if (f < 0) { comandoFilme(PAUSA); return; }
    if (!guia.painel || !controle(f)) return;
  }
  apontar(f, pagina);
  if (guia.local.foco == f) confirmar();
}
static void alvo(GfxRect r, int f) {
  if (!ponteiro_ativo()) return;
  r = lugar(r);
  ponteiro_alvo(r.x, r.y, r.w, r.h, f >= 0 ? apontar : NULL, clicar, f, geracao);
}

static void placa(GfxRect r, float raio, unsigned cor, float a) {
  gfx_cor(r, fminf(.5f, raio / r.h), GFX_TOK_RGB(cor), a * GFX_TOK_A(cor));
}
static void borda(GfxRect r, float raio, float esp, float a) {
  gfx_anel(r, fminf(.5f, raio / r.h), esp, GFX_TOK_RGB(BRANCO), a);
}
static void icone(const char *nome, float x, float y, float lado, unsigned cor) {
  gfx_icone((GfxRect){x,y,lado,lado}, nome, GFX_TOK_RGBA(cor));
}
static void luz(GfxRect r, unsigned cor, float a) {
  if (a <= .002f || gfx_efeitos_minimos()) return;
  const float pos[] = {0, .5f, 1};
  unsigned cores[] = {fluxo00_alfa(cor, a), fluxo00_alfa(cor, .44f * a), fluxo00_alfa(cor, 0)};
  gfx_degrade_radial(r, .5f, .5f, .5f, .5f, 3, pos, cores);
}
static void painelEscuro(GfxRect r, float raio) {
  fluxo00_sombra(r, raio, 12, 30, NV_C_FLOW00_SHADOW, .85f);
  if (ajustes_vidro()) {
    const float p[] = {0, 1};
    const unsigned c[] = {fluxo00_alfa(NV_C_AJ_PECA_FUNDO_1,0.945f), fluxo00_alfa(NV_C_AJ_PECA_FUNDO_2,0.929f)};
    gfx_degrade(r, raio, 0, 2, p, c);
  } else placa(r, raio, NV_C_GLASS_SOLID, 1);
  borda(r, raio, 1.25f, .16f);
}
static void sombraLeitura(GfxRect r, float raio, float altura, float forca) {
  const float p[] = {altura, .86f, 1};
  const unsigned c[] = {NV_C_FLOW00_HERO_SCRIM_OPEN, fluxo00_alfa(NV_C_FLOW00_HERO_SCRIM_95, .74f * forca),
                        fluxo00_alfa(NV_C_FLOW00_HERO_SCRIM_95, forca)};
  gfx_degrade(r, raio, 0, 3, p, c);
}
static GLuint recurso(const char *nome, float largura, float *aspecto) {
  char caminho[672];
  snprintf(caminho, sizeof caminho, "%s/%s", dirArte, nome);
  // As peças da apresentação podem sair na primeira pressão de memória.
  // Não há textura própria a destruir se o app fechar sem contexto GL.
  int exclusiva = !strncmp(nome,RECURSO,sizeof(RECURSO)-1);
  GLuint t = exclusiva ? tex_obter_passageira(caminho,largura) :
             largura > 960 ? tex_obter_hero(caminho) : tex_obter_larg_qualquer(caminho,largura);
  // Na atualização do núcleo Samsung, a pasta de arte pode continuar sendo
  // a da instalação anterior. O cache decide se a imagem realmente faltou.
  if (!t && exclusiva && tex_falhou(caminho)) {
    const char *reserva = !strcmp(nome,RECURSO "saga.png") ? "conquistas/saga-gold.png" :
                          !strcmp(nome,RECURSO "nope-hero.jpg") ? FOTO_ESPACO : NULL;
    if (reserva) {
      snprintf(caminho,sizeof caminho,"%s/%s",dirArte,reserva);
      t = tex_obter_larg_qualquer(caminho,largura);
    }
  }
  if (t && aspecto) *aspecto = tex_aspecto(caminho);
  return t;
}
static int foto(const char *nome, GfxRect r, float raio, float a) {
  float asp = 0;
  GLuint t = recurso(nome, r.w, &asp);
  if (t && asp > 0) gfx_arte_cover(r, t, asp, raio, 0, a);
  else placa(r, raio, NV_C_FLOW00_PHOTO_FIXTURE_DARK, a);
  return t != 0;
}
static int figura(const char *nome, GfxRect r, float a) {
  float asp = 0;
  GLuint t = recurso(nome, r.w, &asp);
  if (!t || asp <= 0) return 0;
  float w = fminf(r.w, r.h * asp), h = w / asp;
  r.x += (r.w - w) / 2; r.y += (r.h - h) / 2; r.w = w; r.h = h;
  gfx_rect(r, t, GFX_ARTE, 0, 0, 0, 0, 1, 1, 1, a);
  return 1;
}
static void pessoa(int i, float x, float y, float d) {
  GfxRect r = {x,y,d,d};
  placa(r, d / 2, NV_C_FLOW00_FOCUS_B, 1);
  // O perfil real nunca usa um dos rostos de exemplo. Sem o PNG local,
  // o cabeçalho mantém o glifo até que a sessão tenha um retrato.
  GLuint t = i < 0 ? avatar_store_textura(perfis_ativo()) : 0;
  if (t) gfx_rect(r, t, GFX_AVATAR, 0, 0, 0, .5f, 1, 1, 1, 1);
  else if (i < 0 || !figura(pessoas[i], (GfxRect){x + 1, y + 1, d - 2, d - 2}, 1))
    icone("aj_user-round", x + d * .21f, y + d * .2f, d * .58f, BRANCO);
  borda(r, d / 2, 1.4f, .33f);
}

// A Inter do Fluxo 00 tem pares exatos de peso e corpo. Nos corpos maiores
// usamos o par vizinho e escalamos o glifo, sem rasterizar a cada quadro.
static float escalaTexto(int corpo);
static TxtEstilo rtEstilo(float z, int peso, float *esc);
static int rtBloqueado;
// As telas de temas abertas pelo passeio da TV usam a letra, o fundo e os
// botões dele. A versão compacta mantém o desenho do guia anterior.
static int noPasseio(void) {
  int t = guia.local.tela;
  return rt.q.tela && (t == INDICE || t == EXEMPLO) && !estreita();
}
static unsigned corPasseio(unsigned cor) {
  return noPasseio() && rt.q.contraste && (cor == MUTED || cor == SUAVE) ? BRANCO : cor;
}
static TxtEstilo estilo(int corpo, int peso, float *fator) {
  if (noPasseio()) {
    TxtEstilo e = rtEstilo(corpo, peso, fator);
    *fator /= escalaTexto(corpo);
    return e;
  }
  if (peso == 700 && corpo > 66) {
    *fator = corpo / 88.0f;
    return fluxo00_txt(88, 700);
  }
  int real = corpo;
  if (peso == 700 && corpo == 44) real = 40;
  if (peso == 600 && corpo == 56) real = 51;
  if (peso == 600 && corpo == 23) real = 24;
  if (peso == 600 && corpo == 29) real = 30;
  if (peso == 500 && (corpo == 24 || corpo == 27)) real = 26;
  if (peso == 500 && corpo > 32) real = 32;
  *fator = (float)corpo / real;
  return fluxo00_txt(real, peso);
}
static float escalaTexto(int corpo) {
  float k = gfx_escala_txt();
  return k > 0 ? anim_clamp(k,.85f,corpo > 36 ? 1.10f : 1.17f) : 1;
}
static float linhaBruta(const char *s, float x, float y, float w, int px, int peso,
                        unsigned cor, float align) {
  if (!s || !*s || w <= 0) return 0;
  cor = corPasseio(cor);
  float k;
  TxtEstilo e = estilo(px, peso, &k);
  TxtLinha l = txt_linha_bruta(e, s, 255, 255, 255, 255);
  if (l.w <= 0 || l.h <= 0) return 0;
  float f = fminf(k*escalaTexto(px), w / l.w);
  GfxRect r = {x + (w - l.w * f) * align, y + (px * 1.2f - l.h * f) * .5f, l.w * f, l.h * f};
  txt_desenhar_rect(l, r, GFX_TOK_RGBA(cor));
  return r.w;
}
static float texto(const char *s, float x, float y, float w, int px, int peso, unsigned cor) {
  return linhaBruta(i18n(s), x, y, w, px, peso, cor, 0);
}
static void meio(const char *s, float x, float y, float w, int px, int peso, unsigned cor) {
  linhaBruta(i18n(s), x, y, w, px, peso, cor, .5f);
}
static void direita(const char *s, float x, float y, float w, int px, int peso, unsigned cor) {
  linhaBruta(i18n(s), x, y, w, px, peso, cor, 1);
}
static void bloco(const char *s, float x, float y, float w, int px, int peso,
                  unsigned cor, int linhas, float passo) {
  cor = corPasseio(cor);
  float k;
  TxtEstilo e = estilo(px, peso, &k);
  const char *trad = i18n(s);
  // A largura útil dos idiomas mais extensos cresce antes do corte de linhas.
  k *= fminf(escalaTexto(px),passo/(px*1.03f));
  float teto = linhas * passo;
  for (int n = 0; n < 10; ++n) {
    float h = txt_bloco_bruto(e, trad, 255, 255, 255, 0, 0, w / k, passo, 0, 0);
    if (h <= teto + .1f) break;
    k *= .90f;
  }
  // A reserva árabe traz mais espaço de ascendente no raster. Compensar
  // também em blocos, como já acontece na linha centralizada do botão.
  if (ajustes_idioma()==IDIOMA_AR) y -= px*k*.45f;
  Grupo g = grupo(x, y, k, 1);
  txt_bloco_corta_bruto(e, trad, GFX_TOK_BYTES(cor), 0, 0, w / k, passo / k, GFX_TOK_A(cor), linhas);
  restaurar(g);
}
// A tradução recebe a frase inteira. As duas frases da capa ganham uma
// linha cada. Nos outros títulos, o corte editorial só vale em português.
static void manchete(const char *s, int palavras, float x, float y, float w, int px, float passo) {
  const char *trad = i18n(s), *p = strstr(trad,". ");
  if (p) p++;
  else if (ajustes_idioma() == IDIOMA_PT && palavras > 0) {
    p = trad;
    while (*p && (*p != ' ' || --palavras > 0)) p++;
  }
  char parte[224];
  float k;
  TxtEstilo e = estilo(px,700,&k);
  k *= escalaTexto(px);
  if (!p && txt_largura_visual_bruta(e,trad)*k>w && !idioma_data_asiatica(ajustes_idioma())) {
    // Em idiomas com palavras extensas, escolher uma quebra equilibrada
    // evita títulos cortados e mantém as duas linhas com o mesmo corpo.
    float melhor = INFINITY;
    for (const char *q=trad; *q && q-trad<(int)sizeof parte; q++) {
      if (*q!=' ' || q==trad || !q[1]) continue;
      snprintf(parte,sizeof parte,"%.*s",(int)(q-trad),trad);
      float maior = fmaxf(txt_largura_visual_bruta(e,parte),txt_largura_visual_bruta(e,q+1));
      if (maior < melhor) { p=q; melhor=maior; }
    }
  }
  if (p && *p && p-trad<(int)sizeof parte) {
    snprintf(parte,sizeof parte,"%.*s",(int)(p-trad),trad);
    float maior = fmaxf(txt_largura_visual_bruta(e,parte),txt_largura_visual_bruta(e,p+1));
    float a = fminf(1,w/fmaxf(1,maior*k));
    Grupo linhas = grupo(x,y+passo*(1-a),a,1);
    linhaBruta(parte,0,0,w/a,px,700,BRANCO,0);
    linhaBruta(p+1,0,passo,w/a,px,700,BRANCO,0);
    restaurar(linhas);
  } else bloco(s,x,y,w,px,700,BRANCO,2,passo);
}

static void barra(GfxRect r, unsigned cor, float parte) {
  placa(r, r.h / 2, NV_C_FLOW00_PROGRESS_TRACK, .86f);
  r.w *= anim_clamp(parte, 0, 1);
  if (r.w >= 1) placa(r, r.h / 2, cor, 1);
}
static void etiqueta(GfxRect r, const char *nome, const char *ic, int px, unsigned cor) {
  float k;
  TxtEstilo e = estilo(px, 600, &k);
  float tam = ic ? px + 1 : 0, espaco = ic ? tam + 10 : 0;
  float w = fminf(r.w - espaco - 26, k * escalaTexto(px) * txt_largura(e, nome));
  float x = r.x + (r.w - w - espaco) * .5f;
  if (ic) icone(ic, x, r.y + (r.h - tam) * .5f, tam, cor);
  texto(nome, x + espaco, r.y + (r.h - px * 1.2f) * .5f, w + 1, px, 600, cor);
}
static float realce(int f) {
  float k = guia.manual ? 1 : fase(guia.tempoFoco, 0, .15f);
  return guia.local.foco == f ? k : guia.focoAnterior == f ? 1 - k : 0;
}
static unsigned tintaPasseio(void) {
  return ajustes_foco_branco() || rt.q.contraste ? RT_TINTA : BRANCO;
}
static void palcoPasseio(const char *detalhe, unsigned cor) {
  rtCaixa(0,0,1920,1080,0,rt.q.contraste ? RT_PRETO : RT_RGB(6,7,9));
  if (!rt.q.contraste && !rt.q.opaco) rtLuz(1376,470,1734,1488,rtAlfa(cor,.12f));
  rtMarca(64,51,64,1);
  direita(detalhe,1157,63,650,25,500,SUAVE);
}
// Mesmo botão do passeio. O foco e o toque seguem o controle desta tela.
static void botaoPasseio(int f, GfxRect r, const char *nome, const char *ic) {
  static const char *const pares[][2] = {
    {"aj_gamepad-2","sparkles"}, {"aj_images","list-video"}, {"aj_arrow-left","corner-up-left"}
  };
  const char *desenho = ic ? ic + 3 : NULL;
  for (size_t i = 0; ic && i < sizeof pares / sizeof *pares; ++i)
    if (!strcmp(ic,pares[i][0])) desenho = pares[i][1];
  R21Quadro q = rt.q;
  q.foco = guia.local.foco; q.anterior = guia.focoAnterior;
  q.tempoFoco = guia.tempoFoco; q.reduzido |= guia.manual;
  int antes = rtBloqueado;
  alvo(r,f);
  rtBloqueado = 1;
  rtBotao(&q,f,r.x,r.y,r.w,r.h,desenho,i18n(nome),tons[guia.itens[guia.local.indice] % 6]);
  rtBloqueado = antes;
}
static void botao(int f, GfxRect r, const char *nome, const char *ic) {
  if (noPasseio()) { botaoPasseio(f,r,nome,ic); return; }
  float k = realce(f);
  int grande = r.h >= 78;
  int px = grande ? 29 : r.h < 52 ? 19 : 21;
  alvo(r, f);
  r.y -= 2 * k; r.h += 4 * k; r.x -= 2 * k; r.w += 4 * k;
  fluxo00_luz(r, k);
  if (k < 1 || !ajustes_foco_branco()) {
    unsigned fundo = ajustes_vidro() ? NV_C_GLASS_HIGHLIGHT : NV_C_AJ_PECA_FUNDO_1;
    placa(r, r.h / 2, fundo, 1);
    borda(r, r.h / 2, 1, .12f);
  }
  if (k > 0) foco_papel(r, r.h / 2, k);
  etiqueta(r, nome, ic, px, k > .52f ? foco_tinta() : BRANCO);
}
static void controleFalso(GfxRect r, const char *s, const char *ic, int ligado) {
  placa(r, r.h / 2, ligado ? BRANCO : NV_C_GLASS_ROW_FOCUS, 1);
  etiqueta(r, s, ic, 20, ligado ? TINTA : BRANCO);
}
static void topo(const char *titulo, const char *detalhe) {
  float w = texto(titulo, 119, 39, 568, 40, 700, BRANCO);
  texto(detalhe, 145 + w, 55, 820, 19, 500, MUTED);
  char hora[32];
  hora_tela_t(hora, sizeof hora, time(NULL));
  direita(hora, 1510, 48, 255, 29, 600, BRANCO);
  placa((GfxRect){1785,55,1,25}, 0, BRANCO, .2f);
  pessoa(-1, 1803, 44, 45);
}
static void topoGuia(void) {
  char n[80], t[48], textoTopo[176];
  snprintf(n, sizeof n, i18n("%d capítulos"), guia.nCaps);
  snprintf(t, sizeof t, i18n(guia.vivo ? "%d min" : "%d s"), guia.vivo ? 1 : 52);
  snprintf(textoTopo, sizeof textoTopo, "%s   ·   %s", n, t);
  topo(guia.nova ? N21_ESTREIA : N21_TITULO, textoTopo);
}

#include "novidades21_cenas.inc"
#include "novidades21_exemplos.inc"
#include "novidades21_telas.inc"
