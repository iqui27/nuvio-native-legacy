// AJUSTES · FLUXO 08, RODADA 2: o Palco em colunas fixas.
// Desenho: prancha "Fluxo 08 · Ajustes · Rodada 2"; medidas em spec/SPEC.md.
//
//   nivel 0  secoes | submenus da secao | inspetor
//   nivel 1  trilho | submenus | o que o submenu em foco abre | inspetor
//   nivel 2  trilho | grupos   | funcoes do grupo em foco     | inspetor
//   nivel 3  trilho | caminho  | funcoes                      | inspetor
//
// O estado (triIlha, triPai, triSubmenu, focoItem) e os eventos moram em
// ajustes_tri.inc. Aqui a coluna da direita e sempre o proximo passo, a 74%.
// O texto e a previa do inspetor, o editor e as acoes que abrem nele sao os de
// ajustes_tri_pagina.inc e ajustes_tri_painel.inc (pgMontarR2 monta a linha).
#define R2_VAO       24.0f
#define R2_LN_PASSO  66.0f
#define R2_LN_H      64.0f
#define R2_LN_INI    94.0f
#define R2_ESPERA    0.74f
#define R2_CHEGA_W   13.0f   // abrir os Ajustes: tres colunas em sequencia, 95% em 365 ms
enum { R2_VIVA = 0, R2_CAMINHO, R2_PREVIA };

static int r2Nivel(void) {
  if (triUtil || triIlha != TRI_LISTA) return 0;   // as folhas abrem sobre a raiz
  return triSubmenu >= 0 ? 3 : triPai >= 0 ? 2 : 1;
}
// As quatro colunas de um nivel. O inspetor fica com o que sobra; se sobrar
// pouco (texto grande, rail fixa), as colunas do meio cedem.
static void r2Colunas(int nivel, GfxRect c[4]) {
  float g = ajEscalaBase(), x = triX0(), xf = triXFim(), y = TRI_P_TOPO, h = TRI_P_H, vao = triPx(R2_VAO);
  float w0 = triPx((nivel ? 88.0f : 400.0f) * g), wa = nivel ? triPx(372.0f * g) : 0.0f;
  float wb = triPx((nivel ? 604.0f : 640.0f) * g), minimo = triPx(480.0f);
  float vaos = vao * (nivel ? 3.0f : 2.0f), sobra = xf - x - vaos - w0 - wa - wb;
  if (sobra < minimo) {
    float k = (xf - x - vaos - minimo - (nivel ? w0 : 0.0f)) / (wa + wb + (nivel ? 0.0f : w0));
    if (!nivel) w0 *= k;
    wa *= k; wb *= k;
  }
  c[0] = (GfxRect){ x, y, w0, h }; x += w0 + vao;
  c[1] = (GfxRect){ x, y, wa, h }; if (nivel) x += wa + vao;
  c[2] = (GfxRect){ x, y, wb, h }; x += wb + vao;
  c[3] = (GfxRect){ x, y, xf - x, h };
}
// Onde esta a lista com foco: e o retangulo que o nucleo mede e rola.
static GfxRect r2ListaIlha(void) {
  GfxRect c[4];
  int n = r2Nivel();
  r2Colunas(n, c);
  return n == 1 || n == 2 ? c[1] : c[2];
}

static void psAtualizar(float dt, int red, int abrindo);   // ajustes_r2_servicos.inc
static void r2PopupAtualizar(float dt, int red);   // ajustes_r2_popup.inc
static float rpM;
static int rpOp = -1;                             // a escolha aberta na lista (fica ate a saida acabar)
// --- MOVIMENTO -------------------------------------------------------------------
// Placa: mola critica, 95% em 119 ms. Colunas: 95% em 264 ms, 24 e 38 px.
static float r2Placa, r2PlacaV, r2PlacaAlvo;   // y da placa dentro da coluna, sem a rolagem
static int r2PlacaDono = -99;
static float r2Ent = 1.0f, r2EntV;
static int r2EntNivel = -1, r2Dir = 1;
static float r2PlacaIn = 1.0f, r2PlacaInV;     // a placa numa coluna nova: entra do lado de onde o foco veio
static int r2PlacaDir = 1;
static float r2Cauda, r2CaudaV, r2ApertoV;     // a borda de tras da placa chega depois: ela estica e assenta
static AnimBorda r2Borda;                      // a seta que bate na ponta da lista
static void r2Bater(int dir) { if (!ajustes_animacoes_reduzidas() && r2Borda.alvo == 0.0f) anim_borda_bater(&r2Borda, -9.0f * (float)dir); }
// CONTINUIDADE. As colunas sao os mesmos objetos nos dois niveis: "Ajustes" encolhe
// ate virar o trilho, os cartoes viram a lista estreita, a coluna do meio desliza
// para o lugar da anterior e a nova abre no vao que sobra. r2Geo vai de 0 (o nivel
// de cima) a 1 (o de baixo); voltar inverte o alvo de onde estiver, sem salto.
typedef struct { int nivel, pai, sub, foco, sec, sf, util; } R2Est;
static R2Est r2Antes, r2Hi;              // o quadro anterior; o nivel de baixo da viagem
static float r2Geo = 1.0f, r2GeoV, r2GeoAlvo = 1.0f;
static int r2GeoRaiz;                    // 1 entre a raiz e o primeiro nivel, 0 entre menu e grupo
static float r2Viva, r2VivaV;            // a coluna da direita: 0 so mostra, 1 tem o foco
// A coluna da direita trocou de assunto (cima e baixo): as linhas entram em cascata,
// no sentido da tecla.
static float r2Casc = 1.0f, r2CascV;
static int r2CascDir = 1;
static float r2Chega = 1.0f, r2ChegaV;   // abrir os Ajustes
static unsigned char r2Tinha[AJ_N_TELA], r2Nova[AJ_N_TELA];   // "Mais N opcoes": as linhas que acabaram de aparecer
static int r2TinhaOk;
static float r2NovaT = 1.0f, r2NovaV;
static float r2ChipX, r2ChipXV, r2ChipW, r2ChipWV, r2ChipA, r2ChipTX, r2ChipTW;   // a placa dos botoes do topo
static int r2GeoViva(void) { return r2Geo != r2GeoAlvo; }
static int r2Fundura(const R2Est *e) { return !e->nivel ? 0 : e->pai >= 0 ? 2 : 1; }
static float r2Mola(float *v, float x, float alvo, float dt, float w) {
  x = anim_mola2(v, x, alvo, dt, w);
  if (fabsf(alvo - x) < 0.002f) { x = alvo; *v = 0; }
  return x;
}
static void r2Iniciar(void) {   // os Ajustes acabaram de abrir
  r2EntNivel = -1; r2Ent = r2Geo = r2GeoAlvo = r2Casc = r2NovaT = r2PlacaIn = 1.0f;
  r2Chega = r2ChegaV = r2Viva = r2ChipA = 0; r2TinhaOk = 0; r2PlacaDono = -99;
}
static float r2SecaoY(int j, GfxRect ilha, float *alt);
static int r2AlvoPlaca(float *y, int *dono) {
  if (triUtil || triIlha == TRI_CHIPS) return 0;   // as rotas utilitarias desenham o proprio foco
  if (triIlha != TRI_LISTA) {
    GfxRect c[4];
    r2Colunas(0, c);
    *y = r2SecaoY(triSecFoco, c[0], NULL); *dono = -1;
    return 1;
  }
  *y = yDoItem(focoItem); *dono = triSubmenu >= 0 ? triSubmenu : triPai >= 0 ? triPai : -2 - secAtual;
  return 1;
}
// OK vale para a selecao, nunca para onde a placa esta: ela chega no mesmo quadro.
static void r2PlacaChegar(void) {
  int d;
  float y;
  if (r2AlvoPlaca(&y, &d)) {
    if (d != r2PlacaDono && r2PlacaDono != -99) { r2PlacaIn = 0; r2PlacaInV = 0; }
    r2Placa = r2PlacaAlvo = r2Cauda = y; r2PlacaV = r2CaudaV = 0; r2PlacaDono = d;
  }
}
static void r2Atualizar(float dt, int red) {
  float y;
  int d, i, n = r2Nivel() + (pgUtilPagina() ? 10 : 0);
  R2Est e = { r2Nivel(), triPai, triSubmenu, focoItem, secAtual, triSecFoco, pgUtilPagina() };
  if (r2AlvoPlaca(&y, &d)) {
    r2PlacaAlvo = y;
    if (d != r2PlacaDono) { if (r2PlacaDono != -99) r2PlacaIn = r2PlacaInV = 0; r2Placa = r2Cauda = y; r2PlacaV = r2CaudaV = 0; }
    else if (red) { r2Placa = r2Cauda = y; r2PlacaV = r2CaudaV = 0; }
    else r2Placa = anim_mola2(&r2PlacaV, r2Placa, y, dt, NV_MOTION_AJ_FOCO_W);
    r2PlacaDono = d;
    r2Cauda = red ? r2Placa : anim_mola2(&r2CaudaV, r2Cauda, r2Placa, dt, 44.0f);
  } else r2PlacaDono = -99;
  anim_borda_passo(&r2Borda, dt, red);
  r2Aperto = red ? 0.0f : r2Mola(&r2ApertoV, r2Aperto, 0.0f, dt, NV_MOTION_AJ_POPUP_W);
  if (n != r2EntNivel) {
    int de = r2Fundura(&r2Antes), para = r2Fundura(&e);
    if (r2EntNivel >= 0) {
      r2Dir = r2PlacaDir = n > r2EntNivel ? 1 : -1;
      if (red || e.util || r2Antes.util || e.sec != r2Antes.sec) { r2Ent = 0; r2EntV = 0; r2Geo = r2GeoAlvo; r2GeoV = 0; }   // outro assunto: so a entrada simples
      else if (de != para) {
        int raiz = !de || !para;
        // A mesma viagem, ao contrario: continua de onde esta. Outra: parte da ponta.
        if (!r2GeoViva() || raiz != r2GeoRaiz) { r2Geo = para > de ? 0.0f : 1.0f; r2GeoV = 0; }
        r2GeoRaiz = raiz; r2GeoAlvo = para > de ? 1.0f : 0.0f;
        if (para < de) r2Hi = r2Antes;
      }
    }
    r2EntNivel = n;
    r2Casc = 1.0f;
  } else if (!e.util && (e.nivel ? e.nivel < 3 && e.foco != r2Antes.foco : e.sf != r2Antes.sf)) {
    r2CascDir = (e.nivel ? e.foco > r2Antes.foco : e.sf > r2Antes.sf) ? 1 : -1;
    r2Casc = r2CascV = 0;
  }
  // "Mais N opcoes" abriu: o que nao estava na lista desce para o lugar.
  if (e.nivel && TELA[r2Antes.foco].tipo == IT_MAIS && e.sec == r2Antes.sec && e.sub == r2Antes.sub && e.pai == r2Antes.pai) {
    int novas = 0;
    for (i = secIni[e.sec]; i < secFim(e.sec); i++) {
      int tem = ajAlturaItem(i) > 0.0f;
      if (r2TinhaOk && tem && !r2Tinha[i]) { if (!novas++) memset(r2Nova, 0, sizeof r2Nova); r2Nova[i] = 1; }
      r2Tinha[i] = (unsigned char)tem;
    }
    if (novas) r2NovaT = r2NovaV = 0;
    r2TinhaOk = 1;
  } else r2TinhaOk = 0;
  r2Antes = e;
  if (red) { r2Geo = r2GeoAlvo; r2Casc = r2NovaT = r2PlacaIn = r2Chega = 1.0f; r2Viva = e.nivel == 3; r2GeoV = r2VivaV = 0; }
  else {
    r2Geo = r2Mola(&r2GeoV, r2Geo, r2GeoAlvo, dt, NV_MOTION_AJ_PAINEL_W);
    r2Viva = r2Mola(&r2VivaV, r2Viva, e.nivel == 3 ? 1.0f : 0.0f, dt, NV_MOTION_AJ_POPUP_W);
    r2Casc = r2Mola(&r2CascV, r2Casc, 1.0f, dt, NV_MOTION_AJ_POPUP_W);
    r2NovaT = r2Mola(&r2NovaV, r2NovaT, 1.0f, dt, NV_MOTION_AJ_PAINEL_W);
    r2PlacaIn = r2Mola(&r2PlacaInV, r2PlacaIn, 1.0f, dt, NV_MOTION_AJ_POPUP_W);
    r2Chega = r2Mola(&r2ChegaV, r2Chega, 1.0f, dt, R2_CHEGA_W);
  }
  { int chip = triIlha == TRI_CHIPS && !triUtil;
    if (red || (chip && r2ChipA < 0.02f)) { r2ChipX = r2ChipTX; r2ChipW = r2ChipTW; r2ChipXV = r2ChipWV = 0; }
    else {
      r2ChipX = anim_mola2(&r2ChipXV, r2ChipX, r2ChipTX, dt, NV_MOTION_AJ_FOCO_W);
      r2ChipW = anim_mola2(&r2ChipWV, r2ChipW, r2ChipTW, dt, NV_MOTION_AJ_FOCO_W);
    }
    r2ChipA = red ? (float)chip : anim_mola(r2ChipA, chip ? 1.0f : 0.0f, dt, chip ? NV_MOLA_FOCO : NV_MOLA_DESFOCO); }
  if (red) r2Ent = fminf(1.0f, r2Ent + dt * 1000.0f / NV_MOTION_FADE_REDUCED_MS);
  else {
    r2Ent = anim_mola2(&r2EntV, r2Ent, 1.0f, dt, NV_MOTION_AJ_PAINEL_W);
    if (r2Ent > 0.999f) r2Ent = 1.0f;
  }
  r2PopupAtualizar(dt, red);
  // Vindo da raiz a pagina ja abre no lugar; entre menus, o inspetor recolhe e ela cresce.
  psAtualizar(dt, red, !e.nivel || (r2GeoViva() && r2GeoRaiz && r2Geo < 0.2f) || r2Chega < 0.2f);
}
static void r2PlacaDesenhar(GfxRect r, float a) {
  float raio, ent = r2PlacaIn;
  a *= triClamp(ent * 1.4f, 0, 1);
  if (a <= 0.004f) return;
  { float d = triClamp(r2Cauda - r2Placa, -26.0f, 26.0f), ap = 5.0f * r2Aperto;   // estica para tras; o OK afunda
    if (d < 0) r.y += d;
    r.h += fabsf(d);
    r.x += ap; r.w -= 2.0f * ap; r.y += ap * 0.5f; r.h -= ap; }
  raio = 16.0f / r.h;
  if (ent < 1.0f) { r.x -= 34.0f * (1.0f - ent) * (float)r2PlacaDir; }
  gfx_rect((GfxRect){ r.x - 10, r.y + 2, r.w + 20, r.h + 18 }, 0, GFX_SOMBRA, 1, 0, 0, 0.5f, 0, 0, 0, 0.28f * a);
  if (ajustes_foco_acento() && gfx_foco_placa(r, raio, 1.0f, a)) return;
  if (ajVid()) gfx_cor(r, raio, 1, 1, 1, 0.13f * a);
  else gfx_cor(r, raio, GFX_TOK_RGB(NV_C_SOLID_ROW_FOCUS), a);
  gfx_luz_canto(r, raio, r.w * 0.5f, -r.h * 0.4f, r.h * 1.5f, 1, 1, 1, 0.07f * a);
}

// --- TEXTO -----------------------------------------------------------------------
// Uma linha, ou duas quando nao cabe. Alinhada pelo centro da linha da lista.
static void r2Rotulo(const char *s, int forte, float x, float yc, float w, float a) {
  TxtEstilo e = forte ? TXT_G23B : TXT_AJ_ITEM;
  if (w < 20.0f) return;
  if ((float)txt_largura(AJ_TEXTO(e), s) <= w) {
    TxtLinha t = ajTxtC(e, s, w);
    txt_desenhar_alpha(t, x, yc - t.h * 0.5f, a);
  } else {
    TxtLinha t = ajTxt(e, "0");
    txt_bloco_corta(AJ_TEXTO(e), s, 243, 242, 239, x, yc - (25.0f + t.h) * 0.5f, w, 25.0f, a, 2);
  }
}
static void r2Titulo(GfxRect c, const char *s, float a) {
  const char *t = i18n(s);
  TxtEstilo e = (float)txt_largura(AJ_TEXTO(TXT_AJ_INSP), t) > c.w - 64.0f || SDL_utf8strlen(t) > 16 ? TXT_ILHA_NOME_L : TXT_AJ_INSP;
  TxtLinha l = ajTxtC(e, t, c.w - 64.0f);
  txt_desenhar_alpha(l, c.x + 32.0f, c.y + 48.0f - l.h * 0.5f, a);
}
static void r2Descricao(GfxRect c, const char *s, float a) {
  TxtLinha l;
  if (!s || !s[0]) return;
  l = ajTxtC(TXT_AJ_18, s, c.w - 64.0f);
  txt_desenhar_alpha(l, c.x + 32.0f, c.y + 72.0f, 0.66f * a);
}

// --- NIVEL 0: SECOES (e o trilho dos outros niveis) --------------------------------
static float r2SecaoY(int j, GfxRect ilha, float *alt) {
  float vaos = 2.0f * 30.0f, livre = ilha.h - 114.0f - 14.0f - vaos;
  float passo = fminf(56.0f, livre / (float)(nSecoes + 1));
  if (alt) *alt = passo - 2.0f;
  return 114.0f + passo * (float)j + 30.0f * (float)(triParental(j) ? 2 : triGrupo(j));
}
// `nomes` e `larg`: durante a viagem os nomes apagam enquanto a coluna encolhe, e a
// largura do texto fica a da raiz (o corte e do recorte, nada re-rasteriza).
static void r2SecoesEm(GfxRect c, int trilho, float nomes, float larg) {
  int j, g = -1;
  if (!trilho && triIlha == TRI_SECOES && r2PlacaDono == -1) {
    float h;
    r2SecaoY(0, c, &h);
    r2PlacaDesenhar((GfxRect){ c.x + 12.0f, c.y + r2Placa, c.w - 24.0f, h }, 1);
  }
  if (!trilho) r2Titulo((GfxRect){ c.x, c.y, larg, c.h }, "Ajustes", nomes);
  for (j = 0; j <= nSecoes; j++) {
    int gj = triParental(j) ? 2 : triGrupo(j);
    int foco = !trilho && triIlha == TRI_SECOES && j == triSecFoco;
    int aberta = trilho ? (triUtil == TRI_U_PARENTAL ? triParental(j) : j == secAtual) : triIlha != TRI_SECOES && j == triSecFoco;
    const char *nome = triParental(j) ? "Controle parental" : TELA[secIni[j]].titulo;
    const char *ic = triParental(j) ? "aj_shield" : TELA[secIni[j]].icone;
    float h, y = c.y + r2SecaoY(j, c, &h), yc = y + h * 0.5f, a = foco || aberta ? 1.0f : trilho ? 0.66f : 0.88f;
    GfxRect r = { c.x + 12.0f, y, c.w - 24.0f, h };
    if (gj != g) {
      g = gj;
      if (!trilho) {
        TxtLinha t = ajTxt(TXT_AJ_16B, triGrupoNome(g));
        txt_desenhar_alpha(t, c.x + 32.0f, y - 14.0f - t.h * 0.5f, 0.55f * nomes);
      }
    }
    if (triNavPonteiroLivre()) ponteiro_alvo(r.x, r.y, r.w, r.h, trilho ? NULL : triPontSecao, trilho ? triPontSecao : NULL, j, 0);
    if (trilho) {
      if (aberta) ajNeutro(r, 16.0f, 0.12f, AJ_CHIP_SOL, 1);
      ajIcone(ic, c.x + (c.w - 26.0f) * 0.5f, yc - 13.0f, 26.0f, a);
      continue;
    }
    if (aberta) ajNeutro(r, 16.0f, 0.06f, AJ_CHIP_SOL, 1);
    ajIcone(ic, r.x + 20.0f, yc - 13.0f, 26.0f, a);
    r2Rotulo(i18n(nome), foco, r.x + 62.0f, yc, larg - 24.0f - 62.0f - (foco ? 48.0f : 16.0f), a * nomes);
    if (foco) ajIcone("aj_chevron-right", r.x + r.w - 40.0f, yc - 11.0f, 22.0f, 0.7f * nomes);
  }
}
static void r2Secoes(GfxRect c, int trilho) { r2SecoesEm(c, trilho, 1, c.w); }

#include "ajustes_r2_icones.inc"

// --- LINHAS ------------------------------------------------------------------------
static int r2Menu(int i) { return TELA[i].tipo == IT_ROT || TELA[i].tipo == IT_SUB; }
static int r2Editando(int op) { return uxEditor == 1 && uxOp == op; }
// O foco esta no inspetor (editor ou acoes): a linha fica marcada, sem placa.
static int r2FocoFora(void) { return (uxEditor && uxOp >= 0) || pgPnFocado(); }
static float r2EscolhaM(void);                                  // ajustes_r2_popup.inc: 0 fechada, 1 aberta
static float r2EscolhaAltura(void);                             // quanto a linha cresceu
static float r2EscolhaSobe(float alturaVista);                  // quanto a lista sobe para o bloco caber
static void r2EscolhaDesenhar(GfxRect r, float a);
static float r2Perto = -1;   // 0..1, quanto a placa ja esta sobre a linha; -1 = use o foco
// O que vai a direita de uma funcao. Devolve a largura usada.
static float r2Valor(int op, float xd, float yc, float larg, int foco, float a) {
  int tipo = ajTipo(op), fv, ed = r2Editando(op);
  char vb[160];
  const char *v;
  float x = xd;
  if (tipo == AJL_TOG) {
    float on = anim_clamp(aj2PilulaOn(op, lig(op)), 0.0f, 1.0f);
    GfxRect r = { xd - 52.0f, yc - 15.0f, 52.0f, 30.0f };
    gfx_cor(r, 0.5f, 1, 1, 1, ((foco ? 0.24f : 0.14f) * (1.0f - on) + 0.38f * on) * a);
    gfx_cor((GfxRect){ r.x + 4.0f + 22.0f * on, yc - 11.0f, 22.0f, 22.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), (0.45f + 0.55f * on) * a);
    return 52.0f;
  }
  if (tipo == AJL_ACAO) {
    v = ajEstadoAcao(op);
    ajIcone("aj_arrow-up-right", x - 20.0f, yc - 10.0f, 20.0f, (foco ? 0.8f : 0.5f) * a);
    x -= 20.0f + 12.0f;
  } else {
    if (tipo == AJL_ESC) {
      ajIcone(ed ? "aj_chevron-up" : "aj_chevron-down", x - 20.0f, yc - 10.0f, 20.0f, (foco ? 0.8f : 0.5f) * a);
      x -= 20.0f + 12.0f;
    }
    if (ed) { uxValorTexto(op, uxPendente, vb, sizeof vb); v = vb; } else v = textoValor(op);
  }
  if (!v || !v[0]) return xd - x;
  if (ajSenseMarcaValor(op) == 1) { pgSenseIc(x - 9.0f, yc, 18.0f, a); x -= 26.0f; larg -= 26.0f; }   // valor posto pelo Sense
  if (op == AJ_TEMA) {
    float r, g, b;
    ajustes_acento(&r, &g, &b);
    gfx_cor((GfxRect){ x - 20.0f, yc - 10.0f, 20.0f, 20.0f }, 0.5f, r, g, b, a);
    x -= 30.0f;
  }
  fv = marcaDoValor(op, v);
  if (fv >= 0) {
    float mw = marca_formato_largura((FormatoMarca)fv, 28.0f);
    marca_formato((FormatoMarca)fv, x - mw, yc - 14.0f, 28.0f, 1, 1, 1, (foco ? 1.0f : 0.66f) * a);
    return xd - x + mw;
  }
  { TxtLinha t = ajTxtC(TXT_AJ_ITEM, v, larg);
    txt_desenhar_alpha(t, x - t.w, yc - t.h * 0.5f, (foco ? 1.0f : 0.66f) * a);
    return xd - x + t.w; }
}
static float r2MorfX;      // e o nome espera ao lado dele
static int r2SemEmblema;   // na viagem o emblema e desenhado a parte, encolhendo do cartao para a linha
static void r2Linha(int i, GfxRect r, int foco, int aberta, float a) {
  float yc = r.y + r.h * 0.5f, xd = r.x + r.w - 20.0f, tx = r.x + 62.0f, ar, ag, ab, w;
  const Item *it = &TELA[i];
  // O destaque acompanha a placa, nao a tecla: o nome desloca 5 px quando ela chega.
  float perto = r2Perto >= 0 ? r2Perto : foco ? 1.0f : 0.0f, desl = 5.0f * perto;
  tx += desl;
  if (r2Menu(i)) {
    float forte = foco || aberta ? 1.0f : 0.88f;
    if (!r2SemEmblema) emDesenhar(emDoItem(i), (GfxRect){ r.x + 20.0f, yc - 13.75f, 44.0f, 27.5f }, 7.0f, a);
    tx = r.x + 80.0f + desl + r2MorfX;
    if (aberta) {
      ajustes_acento_marca(&ar, &ag, &ab);
      gfx_icone((GfxRect){ xd - 20.0f, yc - 10.0f, 20.0f, 20.0f }, "aj_chevron-right", ar, ag, ab, a);
    } else if (perto > 0.01f) ajIcone("aj_chevron-right", xd - 20.0f - 8.0f * (1.0f - perto), yc - 10.0f, 20.0f, 0.8f * perto * a);
    r2Rotulo(i18n(it->titulo), foco || aberta, tx, yc, xd - (foco || aberta ? 30.0f : 4.0f) - tx, forte * a);
    return;
  }
  if (it->tipo == IT_MAIS) {
    char t[96];
    int n = maisContar(secDoItem[i], NULL, 0);
    if (n == 1) snprintf(t, sizeof t, "%s", i18n("Mais 1 opção"));
    else snprintf(t, sizeof t, i18n("Mais %d opções"), n);
    int menus = triSubmenu < 0;   // numa lista de menus, alinha com os emblemas
    if (menus) tx = r.x + 80.0f + desl + r2MorfX;
    ajIcone("aj_sliders-horizontal", r.x + (menus ? 29.0f : 20.0f), yc - 13.0f, 26.0f, (foco ? 1.0f : 0.72f) * a);
    ajIcone("aj_chevron-down", xd - 20.0f, yc - 10.0f, 20.0f, (foco ? 0.8f : 0.5f) * a);
    r2Rotulo(t, foco, tx, yc, xd - 32.0f - tx, (foco ? 1.0f : 0.8f) * a);
    return;
  }
  if (inativa(it->op) || ajLinhaAviso(i)) a *= 0.5f;
  { // O valor tem ate 216. Se o nome nao cabe ao lado, ele quebra em duas linhas
    // (uns 60% da largura) e o valor fica com o resto, nunca menos de 120.
    float nome = (float)txt_largura(AJ_TEXTO(TXT_G23B), i18n(rotuloOpcao(it->op))), larg = xd - 32.0f - 16.0f - tx - nome;
    if (larg < 216.0f && larg < (float)txt_largura(AJ_TEXTO(TXT_AJ_ITEM), textoValor(it->op))) larg += nome * 0.4f;
    if (larg < 120.0f) larg = 120.0f;
    if (larg > 216.0f && ajTipo(it->op) != AJL_LER) larg = 216.0f;
    w = r2Valor(it->op, xd, yc, larg, foco, a); }
  ajIcone(r2Icone(it->op), r.x + 20.0f, yc - 13.0f, 26.0f, (foco ? 1.0f : 0.88f) * a);
  r2Rotulo(i18n(rotuloOpcao(it->op)), foco, tx, yc, xd - w - 16.0f - tx, (foco ? 1.0f : 0.88f) * a);
}

// --- COLUNAS DE LISTA ---------------------------------------------------------------
// Um menu que nao e o do foco: o estado troca so durante o desenho.
typedef struct { int pai, sub; } R2Menu;
static R2Menu r2Abrir(int pai, int sub) { R2Menu m = { triPai, triSubmenu }; triPai = pai; triSubmenu = sub; return m; }
static void r2Fechar(R2Menu m) { triPai = m.pai; triSubmenu = m.sub; }

// Clique numa linha que ainda nao tem o foco: leva o foco ao menu dela.
static void r2PontIr(int i, int b) {
  (void)b;
  if (uxEditor || i < 0 || i >= AJ_N_TELA) return;
  triUtil = TRI_U_NADA; triIlha = TRI_LISTA; focoIndice = 0;
  triSubmenu = TELA[i].tipo == IT_OPC ? triDono(i) : TELA[i].tipo == IT_MAIS && r2Menu(focoItem) && TELA[focoItem].tipo == IT_ROT ? focoItem : -1;
  triPai = paiDoItem[i];
  focar(i); scrollY = velY = 0;
}
// A linha `k` de uma coluna que esta chegando: quanto ja chegou, e de onde vem.
static float r2CascE = 1.0f, r2CascDx, r2CascDy;   // ligados so durante o desenho da coluna
static float r2MorfK;                              // cartoes <-> lista: 1 = ainda na altura dos cartoes
static float r2CascLinha(int k, float *dx, float *dy) {
  float e = r2CascE >= 1.0f ? 1.0f : triClamp(r2CascE * 1.45f - 0.05f * (float)(k < 9 ? k : 9), 0, 1);
  *dx = r2CascDx * (1.0f - e); *dy = r2CascDy * (1.0f - e);
  return 0.15f + 0.85f * e;
}
static void r2Lista(GfxRect c, int pai, int sub, int papel, int aberto, float a) {
  int k = 0;
  int i, sec = secAtual, cab = sub >= 0 ? sub : pai >= 0 ? pai : secIni[sec];
  float topo = c.y + R2_LN_INI, base = c.y + c.h - 12.0f, y, rol = 0.0f, g0 = gfx_opacidade_grupo;
  R2Menu m = r2Abrir(pai, sub);
  int toca = triNavPonteiroLivre() && r2Ent > 0.9f, dona = papel == R2_VIVA && sub >= 0 && rpOp >= 0;
  float em = papel == R2_PREVIA ? 0 : r2EscolhaM(), quieto = 1.0f - 0.5f * em;   // com uma escolha aberta, o resto recua
  gfx_opacidade_grupo = g0 * a * (papel == R2_PREVIA || (papel == R2_VIVA && sub >= 0) ? anim_mistura(R2_ESPERA, 1.0f, r2Viva) : 1.0f);
  r2Titulo(c, TELA[cab].titulo, triClamp(0.15f + r2CascE * 1.45f, 0, 1) * (1.0f - 0.4f * em));
  if (papel == R2_VIVA) rol = scrollY - r2Borda.x + (dona ? r2EscolhaSobe(base - topo) : 0);
  else if (papel == R2_CAMINHO) rol = triRolSalva[pai >= 0];
#ifdef NV_TOUCH_UI
  if (papel == R2_VIVA && ajRolagemLivre() && ajPontLista) {
    float total = 0.0f;
    for (i = secIni[sec]; i < secFim(sec); i++) total += alturaItem(i);
    ajToqueRegistrar(AJT_LISTA, (GfxRect){ c.x, topo, c.w, base - topo }, &scrollY, total - (base - topo), scrollY, sec);
  }
#endif
  { GfxRecorteAnt ra = gfx_recorte_dentro(c.x, topo - 4.0f, c.w, base - topo + 8.0f);
    if (papel == R2_VIVA && triIlha == TRI_LISTA && r2PlacaDono != -99 && !r2FocoFora())
      r2PlacaDesenhar((GfxRect){ c.x + 12.0f, topo - rol + r2Placa, c.w - 24.0f, R2_LN_H }, 1);
    y = topo - rol;
    for (i = secIni[sec] + 1; i < secFim(sec); i++) {
      float h = ajAlturaItem(i);
      GfxRect r = { c.x + 12.0f, y, c.w - 24.0f, R2_LN_H };
      float dx, dy, la;
      if (h <= 0.0f) continue;
      la = r2CascLinha(k, &dx, &dy);
      if (dona && TELA[i].tipo == IT_OPC && TELA[i].op == rpOp) {
        r2EscolhaDesenhar(r, la);
        y += h + r2EscolhaAltura(); k++;
        continue;
      }
      la *= quieto;
      if (papel == R2_VIVA && r2NovaT < 1.0f && r2Nova[i]) { dy -= 26.0f * (1.0f - r2NovaT); la *= r2NovaT; }
      r.x += dx; r.y += dy + r2MorfK * (28.0f + 16.0f * (float)k);
      k++;
      if (y + h >= topo && y <= base) {
        if ((papel == R2_CAMINHO && i == aberto) || (papel == R2_VIVA && i == focoItem && r2FocoFora())) ajNeutro(r, 16.0f, 0.07f, AJ_CHIP_SOL, 1);
        if (papel == R2_VIVA && r2PlacaDono != -99 && !r2FocoFora()) r2Perto = triClamp(1.0f - fabsf(r2Placa - (y - topo + rol)) / R2_LN_PASSO, 0, 1) * triClamp(r2PlacaIn * 1.4f, 0, 1);
        r2Linha(i, r, papel == R2_VIVA && i == focoItem, papel == R2_CAMINHO && i == aberto, la);
        r2Perto = -1;
        if ((papel == R2_VIVA ? ajPontLista : toca) && rpOp < 0)
          ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, topo, base, papel == R2_VIVA ? ajPonteiroItem : NULL,
                              papel == R2_VIVA ? NULL : r2PontIr, i, 0);
      }
      y += h;
    }
    gfx_recorte_voltar(ra); }
  gfx_opacidade_grupo = g0;
  r2Fechar(m);
}
// Com o foco em "Mais N opções": os menus (ou as funcoes) que ela revela.
static void r2Revela(GfxRect c, float a) {
  float g0 = gfx_opacidade_grupo, y = c.y + R2_LN_INI;
  int i, j;
  int k = 0;
  gfx_opacidade_grupo = g0 * a * R2_ESPERA;
  r2Titulo(c, "Mais opções", triClamp(0.15f + r2CascE * 1.45f, 0, 1));
  for (i = secIni[secAtual] + 1; i < secFim(secAtual) && y + R2_LN_H < c.y + c.h; i++) {
    int novo = 0;
    if (!r2Menu(i) || (triPai >= 0 ? TELA[i].tipo != IT_ROT || paiDoItem[i] != triPai : paiDoItem[i] >= 0) || visivel(i)) continue;
    for (j = i + 1; j < secFim(secAtual) && !novo && (TELA[j].tipo == IT_OPC || (TELA[i].tipo == IT_SUB && paiDoItem[j] == i)); j++)
      novo = TELA[j].tipo == IT_OPC && visivelSemMais(j);
    if (!novo) continue;
    { float dx, dy, la = r2CascLinha(k++, &dx, &dy);
      r2Linha(i, (GfxRect){ c.x + 12.0f + dx, y + dy, c.w - 24.0f, R2_LN_H }, 0, 0, la); }
    y += R2_LN_PASSO;
  }
  gfx_opacidade_grupo = g0;
}
static int pcEmbNome(const char *n) { int k; for (k = 0; k < (int)(sizeof EMBLEMAS / sizeof *EMBLEMAS); k++) if (!strcmp(EMBLEMAS[k].nome, n)) return k + 1; return 0; }
// Nivel 0: os submenus da secao, com miniatura e uma frase.
static void r2Miniatura(GfxRect r, int emb, const char *ic, const char *tit, const char *frase, float a) {
  float yc = r.y + r.h * 0.5f, xd = r.x + r.w - 20.0f, mh = fminf(60.0f, r.h - 4.0f), tx = r.x + 20.0f + 96.0f + 16.0f;
  GfxRect q = { r.x + 20.0f, yc - mh * 0.5f, 96.0f, mh };
  TxtLinha t = ajTxtC(TXT_G23B, tit, xd - 36.0f - tx), s = ajTxtC(TXT_AJ_18, frase, xd - 36.0f - tx);
  if (emb && !r2SemEmblema) emDesenhar(emb, q, 13.0f, a);
  else if (!emb) { ajNeutro(q, 13.0f, 0.07f, AJ_CHIP_SOL, a); ajIcone(ic, q.x + 34.0f, yc - 14.0f, 28.0f, 0.88f * a); }
  txt_desenhar_alpha(t, tx, yc - 1.0f - t.h, a);
  txt_desenhar_alpha(s, tx, yc + 3.0f, 0.62f * a);
  ajIcone("aj_chevron-right", xd - 20.0f, yc - 10.0f, 20.0f, 0.5f * a);
}
// "Mais N opcoes" e o que ela guarda.
static void r2MaisTexto(int i, char *t, size_t nt, char *f, size_t nf) {
  int k, j, n = maisContar(secDoItem[i], NULL, 0), sec = secDoItem[i], q = 0;
  if (n == 1) snprintf(t, nt, "%s", i18n("Mais 1 opção")); else snprintf(t, nt, i18n("Mais %d opções"), n);
  f[0] = 0;
  for (k = secIni[sec] + 1; k < secFim(sec) && q < 3; k++) {
    int novo = 0;
    if (!r2Menu(k) || paiDoItem[k] >= 0 || visivel(k)) continue;
    for (j = k + 1; j < secFim(sec) && !novo && (TELA[j].tipo == IT_OPC || (TELA[k].tipo == IT_SUB && paiDoItem[j] == k)); j++) novo = TELA[j].tipo == IT_OPC && visivelSemMais(j);
    if (!novo) continue;
    snprintf(f + strlen(f), nf - strlen(f), "%s%s", q++ ? ", " : "", i18n(TELA[k].titulo));
  }
}
static void r2PontParental(int i, int b) {
  (void)b;
  if (uxEditor || triUtil) return;
  triEntrar(nSecoes);
  pgParVolta = i;
}
static void r2Submenus(GfxRect c, float a) {
  float g0 = gfx_opacidade_grupo, y = c.y + 122.0f, passo = 82.0f;
  int i, n = 0, k = 0, toca = triNavPonteiroLivre() && r2Ent > 0.9f;
  float dx, dy, la, cab = triClamp(0.15f + r2CascE * 1.45f, 0, 1);
  gfx_opacidade_grupo = g0 * a * (triIlha == TRI_CHIPS ? R2_ESPERA : 1.0f);
  if (triParental(triSecFoco)) {
    r2Titulo(c, "Controle parental", cab);
    r2Descricao(c, "O que este perfil pode ver, e por quanto tempo.", cab);
    for (i = 0; i < 2; i++, y += passo) {
      GfxRect r = { c.x + 12.0f, y, c.w - 24.0f, passo - 8.0f };
      la = r2CascLinha(i, &dx, &dy); r.x += dx; r.y += dy;
      r2Miniatura(r, pcEmbNome(i ? "limites" : "pin"), i ? "aj_timer" : "aj_shield", i ? i18n("Limites") : pgTexto("Perfil infantil e PIN", "Perfil infantil"),
                  i ? pgTexto("Tempo de tela, idade, busca e compras.", "PIN e limites por perfil")
                    : pgTexto("Perfil infantil, ajustes travados e PIN.", "PIN e limites por perfil"), la);
      if (toca) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, r2PontParental, i, 0);
    }
    gfx_opacidade_grupo = g0;
    return;
  }
  r2Titulo(c, TELA[secIni[secAtual]].titulo, cab);
  r2Descricao(c, SECAO_AJUDA[secAtual], cab);
  for (i = secIni[secAtual] + 1; i < secFim(secAtual); i++) if (triMostrar(i) && visivel(i)) n++;
  if (n * passo > c.h - 122.0f - 10.0f) passo = (c.h - 122.0f - 10.0f) / (float)n;
  for (i = secIni[secAtual] + 1; i < secFim(secAtual); i++) {
    GfxRect r = { c.x + 12.0f, y, c.w - 24.0f, passo - 8.0f };
    if (!triMostrar(i) || !visivel(i)) continue;
    if (toca) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, r2PontIr, i, 0);
    la = r2CascLinha(k, &dx, &dy); r.x += dx; r.y += dy - (r2MorfK > 0 ? (1.0f - r2MorfK) * (28.0f + 16.0f * (float)k) : 0);
    k++;
    if (TELA[i].tipo == IT_MAIS) {
      char t[96], f[200];
      r2MaisTexto(i, t, sizeof t, f, sizeof f);
      r2Miniatura(r, 0, "aj_sliders-horizontal", t, f, la);
    } else r2Miniatura(r, emDoItem(i), TELA[i].icone, TELA[i].titulo, TELA[i].sub, la);
    y += passo;
  }
  gfx_opacidade_grupo = g0;
}

// --- INSPETOR ------------------------------------------------------------------------
static float r2Fato(GfxRect c, float y, const char *rot, const char *val, float a) {
  // A mesma linha de "Como esta agora": nome a esquerda, valor a direita, um fio entre elas.
  float x = c.x + 28.0f, w = c.w - 56.0f;
  TxtLinha l = ajTxtC(TXT_AJ_TEXTO, rot, w * 0.4f), v = txt_linha_corta_bruta(AJ_TEXTO(TXT_G21B), val, AJ_TX, w - l.w - 24.0f);
  gfx_cor((GfxRect){ x, y - 1.0f, w, 1.0f }, 0, 1, 1, 1, 0.08f * a);
  txt_desenhar_alpha(l, x, y + 23.0f - l.h * 0.5f, 0.62f * a);
  txt_desenhar_alpha(v, x + w - v.w, y + 23.0f - v.h * 0.5f, a);
  return y + 46.0f;
}
// "Como esta agora": ate cinco valores do primeiro menu.
static void r2ComoEsta(GfxRect c, float y, int menu) {
  int i = menu, n = 0;
  float x = c.x + 28.0f, w = c.w - 56.0f;
  while (i < secFim(secAtual) && !(TELA[i].tipo == IT_ROT && visivel(i))) i++;
  for (i++; i < secFim(secAtual) && TELA[i].tipo == IT_OPC && n < 5 && y + 80.0f < c.y + c.h; i++) {
    int op = TELA[i].op;
    TxtLinha l, v;
    if (!visivel(i) || OPCOES[op].tipo == OP_ACAO || inativa(op)) continue;
    if (!n) { l = ajTxt(TXT_AJ_16B, "Como está agora"); txt_desenhar_alpha(l, x, y, 0.55f); y += 32.0f; }
    else gfx_cor((GfxRect){ x, y - 1.0f, w, 1.0f }, 0, 1, 1, 1, 0.08f);
    v = ajTxtC(TXT_G21B, textoValor(op), w * 0.45f);
    l = ajTxtC(TXT_AJ_TEXTO, rotuloOpcao(op), w - v.w - 20.0f);
    txt_desenhar_alpha(l, x, y + 21.0f - l.h * 0.5f, 0.88f);
    txt_desenhar_alpha(v, x + w - v.w, y + 21.0f - v.h * 0.5f, 1);
    y += 42.0f; n++;
  }
}
// Com a escolha aberta, "Agora" mostra de onde sai e para onde vai.
static int rpPend, rpGrav;   // ajustes_r2_popup.inc
static const char *r2AntesDepois(int op, const char *agora) {
  static char b[360];
  char de[160], para[160];
  if (rpOp != op || rpPend == rpGrav || rpM < 0.5f) return agora;
  uxValorTexto(op, rpGrav, de, sizeof de); uxValorTexto(op, rpPend, para, sizeof para);
  snprintf(b, sizeof b, "%s  →  %s", de, para);
  return b;
}
// O texto de uma cena do inspetor (pgI, ou a que esta saindo).
static float r2InspTexto(const PgInsp *q, GfxRect c, float y, float a) {
  float x = c.x + 28.0f, w = c.w - 56.0f;
  int i, item = q->chave > 0 ? q->chave - 1 : -1, op = item >= 0 && item < AJ_N_TELA && TELA[item].tipo == IT_OPC ? TELA[item].op : -1;
  if (a <= 0.004f) return y;
  y += txt_bloco_corta_bruto(AJ_TEXTO(TXT_G30B), q->tit, 243, 242, 239, x, y, w, 36.0f, a, 2) + 8.0f;
  for (i = 0; i < q->nDesc; i++) { pgTx(AJ_TEXTO(TXT_AJ_SUB), q->desc[i], x, y + 14.0f, PG_FG, w, 0.72f * a); y += 28.0f; }
  y += 22.0f;
  if (q->aviso[0]) { pgAviso(q, x, y + 11.0f, w, a); y += 39.0f; }
  if (op >= 0) {
    int tipo = ajTipo(op);
    if (tipo != AJL_TOG && tipo != AJL_NUM && !strcmp(q->r1, i18n("Agora")) && q->v1[0] && strcmp(q->v1, i18n("Abrir"))) y = r2Fato(c, y, i18n("Agora"), r2AntesDepois(op, q->v1), a);
    else if (tipo != AJL_ACAO && q->vp[0]) y = r2Fato(c, y, i18n("Padrão"), q->vp, a);
    if (q->v2[0]) y = r2Fato(c, y, q->r2, q->v2, a);
    else if (q->v1[0] && !strcmp(q->r1, i18n("Vale para"))) y = r2Fato(c, y, q->r1, q->v1, a);
    if (q->nNota) {
      GfxRect f = { x, y + 6.0f, w, q->nNota > 1 ? 80.0f : 56.0f };
      float yf = f.y + f.h * 0.5f;
      ajNeutro(f, 16.0f, 0.06f, AJ_CHIP_SOL, a);
      if (q->nota == 1) pgSenseIc(x + 26.0f, yf, 22.0f, a); else pgIcCor("aj_user-round", x + 26.0f, yf, 22.0f, PG_FG, 0.88f * a);
      for (i = 0; i < q->nNota; i++) pgTx(TXT_VOD_20M, q->notaTx[i], x + 50.0f, yf + 29.0f * ((float)i - (float)(q->nNota - 1) * 0.5f), PG_FG, w - 60.0f, 0.88f * a);
      y = f.y + f.h + 10.0f;
    }
    if (q->dica2[0]) { pgTx(TXT_VOD_18M, q->dica2, x, y + 16.0f, PG_MUDO, w, a); y += 32.0f; }
  }
  return y;
}
static float r2ComoK = -1;   // na viagem da raiz, "Como está agora" apaga junto com os cartoes
static void r2Inspetor(GfxRect c, int nivel, float g0, float a) {
  GfxRect m = pgInspBase();
  float dx = c.x - (m.x + triU(8.0f)), y = c.y + triU(28.0f) + pgQuadroH * pgPvEsc() + 26.0f;
  float sai = pgInT < 1 && pgIAnt.tit[0] ? pgSaiT(pgInT) * pgIAntA : 0, entra = pgInT >= 1 ? 1 : pgEntraT(pgInT), fim;
  int i = nivel ? focoItem : pgI.chave - 1;
  m.x += dx;
  pgPreviaDes(m, g0, a);
  if (pgInA > 0.01f && pgI.chave) {
    gfx_opacidade_grupo = g0 * a * pgInA;
    r2InspTexto(&pgIAnt, c, y, sai);
    fim = r2InspTexto(&pgI, c, y, entra * pgDim);
    if (i >= 0 && i < AJ_N_TELA && r2Menu(i) && secDoItem[i] == secAtual && (!nivel || TELA[i].tipo == IT_SUB || r2ComoK > 0.004f)) {
      gfx_opacidade_grupo *= entra * pgDim * (r2ComoK >= 0 && !(nivel && TELA[i].tipo == IT_SUB) ? r2ComoK : 1);
      r2ComoEsta(c, fim, i);
    }
  }
  if (pgEdOp >= 0) pgEditor(m, g0 * a, pgEdA);
  else if (pgPn.tipo) pgPnDesenhar(m, g0, a * pgEdA);
  gfx_opacidade_grupo = g0;
}

// --- TOPO ----------------------------------------------------------------------------
static void r2Botoes(float a) {
  static const char *const ic[] = { "aj_search", "aj_sliders-horizontal", "aj_wand-sparkles", "aj_rotate-ccw", "aj_sparkles" };
  static const char *const rot[] = { "Buscar ajuste", "Avançado", "Predefinições", "Diferentes do padrão", "O que o Nuvio faz?" };
  GfxRect c[4];
  float x, y = triPx(32.0f), h = triPx(52.0f), fim = pgAltoFim(), total = 0.0f, w[TRI_C_N];
  char t[TRI_C_N][200];
  static int difs;
  int i, curto;
  if (pgQuadros % 30 == 1 || pgSujo) difs = uxContarDiferencas();
  r2Colunas(0, c);
  x = c[2].x - 10.0f;
  for (i = 0; i < TRI_C_N; i++) {
    if (i == TRI_C_AV && lig(AJ_AVANCADAS)) snprintf(t[i], sizeof t[i], "%s · %s", i18n(rot[i]), i18n("Ligado"));
    else if (i == TRI_C_DIF && difs) snprintf(t[i], sizeof t[i], "%s · %d", i18n(rot[i]), difs);
    else snprintf(t[i], sizeof t[i], "%s", i18n(rot[i]));
    w[i] = 14.0f + 22.0f + 10.0f + (float)txt_largura(AJ_TEXTO(TXT_AJ_VALOR), t[i]) + 14.0f;
    total += w[i];
  }
  // Nao cabe (idioma longo, texto grande): so o botao em foco mostra o nome.
  curto = x + total > fim;
  if (r2ChipA > 0.01f) {   // uma placa so, que viaja entre os botoes
    GfxRect r = { r2ChipX, y, r2ChipW, h };
    ajNeutro(r, h * 0.5f, 0.16f, AJ_CHIP_SOL, r2ChipA * a);
    gfx_luz_canto(r, 0.5f, r.w * 0.5f, -r.h * 0.4f, r.h * 1.5f, 1, 1, 1, 0.07f * r2ChipA * a);
  }
  for (i = 0; i < TRI_C_N; i++) {
    float f = triChipF[i], ar, ag, ab;
    int nome = !curto || f > 0.5f;
    GfxRect r = { x, y, nome ? w[i] : 50.0f, h };
    if (triNavPonteiroLivre()) ponteiro_alvo(r.x, r.y, r.w, r.h, triPontChip, NULL, i, 0);
    if (i == triChip) { r2ChipTX = r.x; r2ChipTW = r.w; }
    if (i == TRI_C_AV && lig(AJ_AVANCADAS)) {
      ajustes_acento_marca(&ar, &ag, &ab);
      gfx_icone((GfxRect){ x + 14.0f, y + h * 0.5f - 11.0f, 22.0f, 22.0f }, ic[i], ar, ag, ab, a);
    } else ajIcone(ic[i], x + 14.0f, y + h * 0.5f - 11.0f, 22.0f, (0.8f + 0.2f * f) * a);
    if (nome) {
      TxtLinha l = txt_linha_corta_bruta(AJ_TEXTO(TXT_AJ_VALOR), t[i], AJ_TX, fmaxf(40.0f, fim - x - 46.0f));
      txt_desenhar_alpha(l, x + 46.0f, y + (h - l.h) * 0.5f, (0.88f + 0.12f * f) * a);
    }
    x += r.w;
  }
}
static void r2Caminho(float a) {
  const char *p[5];
  GfxRect c[4];
  float x, x0, yc = triPx(58.0f), fim = pgAltoFim();
  int n = 0, i;
  r2Colunas(1, c);
  x = x0 = c[1].x;
  p[n++] = "Ajustes";
  p[n++] = TELA[secIni[secAtual]].titulo;
  if (triPai >= 0) p[n++] = TELA[triPai].titulo;
  if (triSubmenu >= 0) p[n++] = TELA[triSubmenu].titulo;
  for (i = 0; i < n && x < fim - 40.0f; i++) {
    int ult = i == n - 1;
    TxtLinha t = ajTxtC(ult ? TXT_G23B : TXT_AJ_ITEM, p[i], fim - x);
    txt_desenhar_alpha(t, x, yc - t.h * 0.5f, (ult ? 1.0f : 0.66f) * a);
    x += t.w;
    if (!ult) { ajIcone("aj_chevron-right", x + 12.0f, yc - 9.0f, 18.0f, 0.5f * a); x += 42.0f; }
  }
  if (triNavPonteiroLivre()) ponteiro_alvo(x0, yc - 26.0f, x - x0, 52.0f, NULL, triPontSubVoltar, 0, 0);
}

#include "ajustes_r2_popup.inc"

// --- A TELA --------------------------------------------------------------------------
// As ilhas vao num passo so, antes do conteudo: paradas, elas e o Frost viram a
// base assada (pgBaseUsar), que era quase todo o preenchimento da tela.
static void r2Ilhas(const GfxRect c[4], int nivel, GfxRect b, GfxRect in, float ac, float ab, float ai) {
  ajIlha(c[0], NV_R_ISLAND, ac, 0);
  if (nivel) ajIlha(c[1], NV_R_ISLAND, ac, 0);
  if (b.w > 84.0f) ajIlha(b, NV_R_ISLAND, ab, 0);
  if (in.w > 84.0f) ajIlha(in, NV_R_ISLAND, ai * triClamp((in.w - 84.0f) / 120.0f, 0, 1), 0);
}
#include "ajustes_r2_servicos.inc"
#include "ajustes_r2_viagem.inc"
static void r2Desenhar(void) {
  int n = r2Nivel(), red = ajustes_animacoes_reduzidas(), ultimo = ajPalcoSemFundo;
  int largo = uxEditor == 1 && uxOp >= 0 && triEditorLargo(uxOp), assa;
  float gt = gfx_opacidade_grupo, g0 = gt * (1 - pgSuave(fmaxf(guiaVis, tourVis) / 0.6f));   // o guia e o tour cobrem a tela
  float e = r2Ent, a = 0.25f + 0.75f * e, d = red ? 0.0f : (1.0f - e) * (float)r2Dir, ac = 1, ab, ai;
  GfxRect c[4], b, in;
  if (r2GeoViva() && !largo && !pgUtilPagina()) { r2Viagem(n, g0); gfx_opacidade_grupo = gt; return; }
  r2Colunas(n, c);
  b = c[2]; in = largo ? triInspR() : c[3];
  if (n && !largo) psEspalhar(&b, &in);
  b.x += 24.0f * d; in.x += 38.0f * d; ab = ai = a;
  if (r2Chega < 1.0f) {   // abrir: as colunas chegam uma depois da outra
    float q[3];
    int k;
    for (k = 0; k < 3; k++) q[k] = triClamp(r2Chega * 1.36f - 0.18f * (float)k, 0, 1);
    c[0].x -= 60.0f * (1.0f - q[0]); b.x += 70.0f * (1.0f - q[1]); in.x += 120.0f * (1.0f - q[2]);
    ac = q[0]; ab *= q[1]; ai *= q[2];
  }
  assa = e >= 1.0f && !largo && r2Chega >= 1.0f && (!n || psL <= 0 || psL >= 1);
  if (n) ab *= 1.0f - triClamp(psL / 0.45f, 0, 1);
  pgBaseQuem = 3 + n + (n && psL >= 1 ? 10 : 0);
  if (!assa || !pgBaseUsar()) { ajFundo(); r2Ilhas(c, n, b, in, ac, a, ai); if (assa) pgBaseGuardar(); }
  ajPalcoSemFundo = 1;
  gfx_opacidade_grupo = g0;
  if (!n) r2Botoes(ac); else r2Caminho(ac);
  gfx_opacidade_grupo = g0 * ac;
  r2Secoes(c[0], n > 0);
  gfx_opacidade_grupo = g0;
  if (n < 3) { r2CascE = r2Casc; r2CascDy = 22.0f * (float)r2CascDir; }
  if (!n) r2Submenus(b, ab);
  else if (n == 3) {
    r2Lista(c[1], triPai, -1, R2_CAMINHO, triSubmenu, 1);
    r2Lista(b, triPai, triSubmenu, R2_VIVA, -1, ab);
  } else {
    r2CascE = 1.0f;
    r2Lista(c[1], triPai, -1, R2_VIVA, -1, ac);
    r2CascE = r2Casc;
    if (TELA[focoItem].tipo == IT_SUB) r2Lista(b, focoItem, -1, R2_PREVIA, -1, ab);
    else if (TELA[focoItem].tipo == IT_ROT) r2Lista(b, triPai, focoItem, R2_PREVIA, -1, ab);
    else r2Revela(b, ab);
  }
  r2CascE = 1.0f; r2CascDy = 0;
  if (n && psL > 0) {
    psDesenhar(b, r2Viva, triClamp((psL - 0.3f) / 0.6f, 0, 1) * a);
    ai *= 1.0f - triClamp(psL / 0.5f, 0, 1);
    if (ai > 0.004f) {
      GfxRecorteAnt ra = gfx_recorte_dentro(in.x, in.y, in.w, in.h);
      in.w = c[3].w; r2Inspetor(in, n, g0, ai);
      gfx_recorte_voltar(ra);
    }
  } else r2Inspetor(in, n, g0, ai);
  ajPalcoSemFundo = ultimo;
  gfx_opacidade_grupo = gt;
}
