// Pessoas (S-06..12 e S-34). A lista, a prévia e as ações leem as mesmas
// cópias de recomenda.h. As respostas de rede chegam em pessoas_atualizar.
#include "pessoas.h"
#include "f07_social.h"
#include "f07_motion.h"
#include "okgesto.h"
#include "perfis.h"
#include <math.h>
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
#include "detail_troca.inc"
#include "revela.h"
#include "telefoneui.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

#define PE_W         1096.0f   // mantido para testes; coluna de resultados = 1000 em x 72
#define PE_PAD         48.0f
#define PE_INTERNO    952.0f   // texto/conteudo na coluna esquerda (x=96..1048, placa 72..1072 = 1000 px)
#define PE_RAIO        36.0f
#define PE_MARGEM      64.0f
#define PE_RODAPE      36.0f   // aviso no rodape dentro de y <= 1032
#define PE_MAXL        64      // comunidade: REC_COMUNIDADE_MAX + secoes e acoes
#define PE_RECUO       24.0f   // placa de foco 1000 px: [96-24 .. 96+952+24] = [72 .. 1072]
#define PE_H_PESSOA   104.0f
#define PE_H_NAV       72.0f
#define PE_H_BUSCA     64.0f   // campo 720x64, raio 32
#define PE_BUSCA_W    720.0f
#define PE_H_SECAO     54.0f
#define PE_H_VAZIO    236.0f
#define PE_GAP          NV_SP_ICON_LABEL
#define PE_AV          NV_SP_FLOW00_IME
#define PE_AV_CARTAO  128.0f
#define PE_SW_W        52.0f
#define PE_SW_H        NV_SP_FLOW00_INSET
#define PE_FEITO_MS  2600u     // quanto o "acabou de dar certo" fica aceso
#define PE_CONFIRMAR_MS 7000u  // um bloqueio precisa de dois OK próximos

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

#define PE_PREV_PAD    40.0f

enum { ABA_BUSCA = 0, ABA_CODIGO, ABA_COMUNIDADE, ABA_GOSTO, ABA_PERFIL, ABA_PEDIDOS, ABA_BLOQ, ABA_N };

// S-06..S-14: mesma composição nas duas páginas sociais.
static unsigned peMaterial(unsigned vidro, unsigned solido) {
  return ajustes_vidro() ? vidro : solido;
}

void pessoas_avatar(GfxRect r, const char *url, const char *nome, unsigned cor,
                    TxtEstilo estilo, float a) {
  GLuint t = url && url[0] ? tex_obter_larg(url, r.w) : 0;
  if (t) {
    gfx_tex_aspect_atual = tex_aspecto(url);
    gfx_rect(r, t, GFX_AVATAR, 0, 0, 0, 0, 1, 1, 1, a);
    gfx_tex_aspect_atual = 0;
    return;
  }
  if (gfx_efeitos_minimos()) gfx_cor(r, .5f, GFX_TOK_RGB(cor), a);
  else {
    // O disco do Pencil tem o mesmo RGB nas duas paradas. Sua transparência
    // deixa passar a placa ou a própria página sob o avatar.
    static const float pos[] = {0, 1};
    const unsigned rgb = cor & ~255u;
    const unsigned cores[] = {
      rgb | (unsigned)(a * GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_95) * 255 + .5f),
      rgb | (unsigned)(a * GFX_TOK_A(NV_C_GLASS_FG_55) * 255 + .5f)
    };
    // O eixo vertical de gfx_degrade equivale a 180° no Pencil. O giro
    // ocorre após a translação de grupo, que não desloca o pivô do giro: o
    // pivô vai para onde o grupo deixa o disco, senão o degradê mudava de
    // lado cada vez que a linha afundava ou a página cedia.
    GfxTransforma g = gfx_transforma_ler();
    gfx_girar(-(float)M_PI / 9, g.ox + (r.x + r.w * .5f - g.ox) * g.s + g.dx,
              g.oy + (r.y + r.h * .5f - g.oy) * g.s + g.dy);
    gfx_degrade(r, r.h * .5f, 0, 2, pos, cores);
    gfx_sem_girar();
    GfxRecorteAnt ant = gfx_recorte_dentro(r.x, r.y, r.w, NV_BORDER_FLOW00_FIELD);
    gfx_anel(r, .5f, NV_BORDER_FLOW00_HAIRLINE, GFX_TOK_RGB(NV_C_STROKE_SOFT),
             GFX_TOK_A(NV_C_STROKE_SOFT) * a);
    gfx_recorte_voltar(ant);
  }
  if (nome && *nome) {
    char ini[8];
    size_t n = 1;
    while (n < sizeof ini - 1 && ((unsigned char)nome[n] & 192) == 128) ++n;
    memcpy(ini, nome, n);
    ini[n] = 0;
    if (ini[0] >= 'a' && ini[0] <= 'z') ini[0] -= 'a' - 'A';
    TxtLinha l = txt_linha_bruta(estilo, ini, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
    txt_desenhar_alpha(l, r.x + (r.w - l.w) * .5f, r.y + (r.h - l.h) * .5f, a);
  }
}

static unsigned peCor(const char *id) {
  static const unsigned paleta[] = {
    NV_C_BLUE, NV_C_ROSE, NV_C_ADDON_GREEN, NV_C_ADDON_TEAL, NV_C_ADDON_PURPLE,
    NV_C_ADDON_OCHRE, NV_C_ADDON_INDIGO, NV_C_ADDON_CYAN, NV_C_CORAL
  };
  unsigned h = 2166136261u;
  for (const char *s = id; s && *s; ++s) h = (h ^ (unsigned char)*s) * 16777619u;
  return paleta[h % (sizeof paleta / sizeof paleta[0])];
}

static TxtEstilo pePapelBotao(float f) {
  return f > .5f ? NV_PE_FONTE(BODY_L_STRONG) : NV_PE_FONTE(BODY_L);
}

#define NV_PE_BOTAO_ICONE (NV_SP_BLOCKS + NV_SP_FLOW00_CAPTION)

float pessoas_botao_largura(const char *rotulo, const char *icone, float f) {
  float w = f < 1.f ? (float)txt_largura(pePapelBotao(0), rotulo) : 0;
  if (f > 0.f) w += ((float)txt_largura(pePapelBotao(1), rotulo) - w) * fminf(f, 1.f);
  return NV_SP_FLOW00_ROW * 2 + (icone ? NV_PE_BOTAO_ICONE : 0) + w;
}

void pessoas_botao(GfxRect r, const char *rotulo, const char *icone, float f, float a) {
  float cr, cg, cb;
  float tinta = ajustes_acento_tinta(&cr, &cg, &cb);
  int ink = (int)(tinta * 255.f + .5f);
  unsigned tok = peMaterial(NV_C_GLASS_CHIP, NV_C_SOLID_CHIP);
  float ic = icone ? NV_PE_BOTAO_ICONE : 0;
  float cy = r.y + r.h * .5f;
  float ax = a;
  if (f < 1.f) gfx_cor(r, .5f, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * (1.f - f) * a);
  if (f > 0.f) gfx_cor(r, .5f, cr, cg, cb, f * a);
  // As duas tintas (e os dois pesos) ja prontas cruzam; nada troca no meio.
  FOCO_PASSOS(p, f) {
    TxtLinha t = txt_linha_corta_bruta(pePapelBotao((float)p), rotulo,
                 p ? ink : (int)(GFX_TOK_R(NV_C_GLASS_FG) * 255.f),
                 p ? ink : (int)(GFX_TOK_G(NV_C_GLASS_FG) * 255.f),
                 p ? ink : (int)(GFX_TOK_B(NV_C_GLASS_FG) * 255.f), 255,
                 r.w - ic - NV_SP_ITEMS * 2);
    float x = r.x + (r.w - ic - t.w) * .5f, k = p ? tinta : 1.f;
    a = ax * focoPassoA(p, f);
    if (icone) gfx_icone((GfxRect){x, cy - NV_SP_BLOCKS * .5f, NV_SP_BLOCKS, NV_SP_BLOCKS}, icone, k, k, k, a);
    txt_desenhar_alpha(t, x + ic, cy - t.h * .5f, a);
  }
}

void pessoas_abas(float x, float y, float limite, const char *const *rotulos, const int *contagens,
                  int n, float atual, float f, float a, GfxRect *alvos) {
  const float pad = NV_SP_ICON_LABEL, h = NV_PESSOAS_CONTROLE_H, gap = NV_SP_FLOW00_CAPTION;
  const float margem = contagens ? NV_TXT_BODY_L_SIZE : NV_SP_BLOCKS;
  const TxtEstilo texto = NV_PE_FONTE(BODY_L);
  const TxtEstilo cap = NV_PE_FONTE(CAPTION);
  char cnt[ABA_N][12] = {{0}};
  float cw[ABA_N] = {0}, soma = pad;
  if (n < 1 || n > ABA_N) return;
  for (int i = 0; i < n; ++i) {
    if (contagens && contagens[i] > 0) {
      snprintf(cnt[i], sizeof cnt[i], "%d", contagens[i]);
      cw[i] = gap + txt_largura(cap, cnt[i]);
    }
    alvos[i].w = margem * 2 + txt_largura(texto, rotulos[i]) + cw[i];
    soma += alvos[i].w + pad;
  }
  float escala = fminf(1.f, limite / soma);
  float cursor = x + pad;
  for (int i = 0; i < n; ++i) {
    alvos[i] = (GfxRect){cursor, y + pad, (alvos[i].w + pad) * escala - pad, h - pad * 2};
    cursor += alvos[i].w + pad;
  }
  unsigned base = peMaterial(NV_C_GLASS_SEG, NV_C_SOLID_SEG);
  unsigned ativa = peMaterial(NV_C_GLASS_SEG_ON, NV_C_SOLID_SEG_ON);
  GfxRect barra = {x, y, cursor - x, h};
  gfx_cor(barra, .5f, GFX_TOK_RGB(base), GFX_TOK_A(base) * a);
  if (!contagens && !gfx_efeitos_minimos())
    gfx_anel(barra, .5f, NV_BORDER_FLOW00_HAIRLINE, GFX_TOK_RGB(NV_C_STROKE_SOFT),
             GFX_TOK_A(NV_C_STROKE_SOFT) * .5f * a);
  atual = anim_clamp(atual, 0.f, (float)(n - 1));
  float cr, cg, cb;
  int ink = (int)(ajustes_acento_tinta(&cr, &cg, &cb) * 255.f + .5f);
  for (int i = 0; i < n; ++i) {
    // A aba que sai apaga e a que entra acende, cada uma no seu lugar. Com o
    // foco na barra a aba aberta enche no acento; o aro so com o contorno ligado.
    float k = fmaxf(0.f, 1.f - fabsf(i - atual)), fk = anim_clamp(f, 0.f, 1.f) * k;
    if (k > .001f) {
      if (fk < 1.f) gfx_cor(alvos[i], .5f, GFX_TOK_RGB(ativa), GFX_TOK_A(ativa) * k * a);
      if (fk > .001f) gfx_cor(alvos[i], .5f, cr, cg, cb, fk * a);
      if (fk > .001f && ajustes_vidro_contorno())
        gfx_anel(alvos[i], .5f, NV_FOCUS_RING_W, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), fk * a);
    }
    FOCO_PASSOS(p, fk) {
      float ap = a * focoPassoA(p, fk);
      TxtLinha t = p ? txt_linha_corta_bruta(texto, rotulos[i], ink, ink, ink, 255,
                         alvos[i].w - cw[i] - NV_SP_IN_BADGE * 2)
                     : txt_linha_corta_bruta(texto, rotulos[i], GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                         alvos[i].w - cw[i] - NV_SP_IN_BADGE * 2);
      float xx = alvos[i].x + (alvos[i].w - cw[i] - t.w) * .5f;
      txt_desenhar_alpha(t, xx, y + (h - t.h) * .5f, ap * (.66f + .34f * k));
      if (cnt[i][0]) {
        TxtLinha c = p ? txt_linha_bruta(cap, cnt[i], ink, ink, ink, 255)
                       : txt_linha_bruta(cap, cnt[i], GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        txt_desenhar_alpha(c, xx + t.w + gap, y + (h - c.h) * .5f, ap * GFX_TOK_A(NV_C_GLASS_FG_66));
      }
    }
  }
}

static int pagina;

enum { PG_MENU = 0, PG_LISTA, PG_CARTAO, PG_PEDIDOS, PG_BLOQ, PG_PERFIL, PG_GEN, PG_PRIVACIDADE, PG_ALCANCE };

// O que cada linha faz ao OK.
enum { A_NADA = 0,
       A_BUSCAR, A_GOSTO, A_PEDIDOS, A_PERFIL, A_BLOQUEADOS,
       A_COMUNIDADE, A_MAIS, A_CODIGO,           // a lista da comunidade e "Ver mais"
       A_PESSOA,                       // abre o cartao de quem esta na linha
       A_PEDIR, A_CANCELAR, A_ACEITAR, A_RECUSAR, A_BLOQUEAR, A_DESBLOQ,
       A_P_PESQ, A_P_APELIDO, A_P_BIO, A_P_GEN, A_P_FOTO, A_P_REC, A_P_ATIV,
       A_P_APAGAR, A_P_PRIVACIDADE, A_P_ALCANCE, A_ALCANCE,
       A_CONTATO, A_SUGESTAO, A_VOLTAR,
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
  char id[96];             // id de serviço de um contato ou sugestão, nunca o pub
  char dica[8];            // T_PESSOA: "#abcd" quando outra linha tem o mesmo nome
} Linha;

static int   aberto, foco, coluna = 1;   // coluna 1 = a pilula de acao da linha
static OkGesto peOk;
static int   abaAtiva, naBarraAbas;
static float abaPos, abaFocoAnim;
static F07Seg peAbas;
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
static RecPessoa peAceito;
static int peIndiceAceito = -1;
enum { PE_DIGITOS = 6, PE_TECLA_CAMPO = -1, PE_TECLA_OK = 9, PE_TECLA_ZERO,
       PE_TECLA_APAGAR, PE_TECLA_PROPRIO };
static int peTecla, peVinculando;
static char peCodigo[PE_DIGITOS + 1];
static int   confirmando = -1;    // indice de linha esperando o segundo OK
static char  peAlvoConfirmacao[sizeof linhas[0].id];
static Uint32 peConfirmacaoAte;
static RecPerfil rasc;            // rascunho de "Meu perfil"
static int   rascVivo;
static uint64_t rascIdentidade;
static int rascOrdem[REC_GENEROS_N];
static char  cartaoPub[16];
static int   voltaPara = -1;      // pagina de onde o cartao veio
static int   tecladoPara;         // A_P_PESQ pede consentimento. A_P_APELIDO apenas edita.
static int   focoVolta = -1;      // linha da lista de onde o cartao foi aberto
// A LISTA TEM ESTADO PROPRIO: a origem que foi pedida (1 busca, 2 gosto, 3
// comunidade), se ainda esta vindo e se falhou — os achados de recomenda.c sao
// os da ULTIMA resposta boa, e mostrar os velhos enquanto os novos nao chegam
// leria como "a busca deu isto".
static int   listaOrigem, listaCarregando, listaErro;
static char  ultimaBusca[32];
static struct {
  char id[96], origem[96];
  int suspenso;
  uint64_t identidade;
} peAmigo;


// T2 conserva os dados da página em saída. O renderizador lê o mesmo modelo
// nos dois sentidos e só registra alvos da página de destino.
typedef struct {
  const Linha *it;
  const float *y, *f, *c;
  int n, pg, aba, linha, coluna, tecla, confirmacao;
  float scroll;
  char codigo[PE_DIGITOS + 1];
} PeVista;

static struct {
  PeVista vista;
  Linha it[PE_MAXL];
  float y[PE_MAXL], f[PE_MAXL], c[PE_MAXL];
} peSaida;
static int peDescer, peAdiada = -1;
static float peIdade;
// Donos do foco vivo desta tela: a linha (so afunda no OK), os botoes dela e o interruptor.
static const char peDonoLinha, peDonoAcao, peDonoSw[PG_ALCANCE + 1];
static AnimBorda peBordaX, peBordaY, peBordaAba;   // a seta que nao tinha para onde ir

static PeVista peVistaAtual(void) {
  PeVista v = {linhas, linhaY, focoAnim, colAnim, nL, pagina, abaAtiva, foco,
               coluna, peTecla, confirmando, rolagem, {0}};
  memcpy(v.codigo, peCodigo, sizeof v.codigo);
  return v;
}

// Foco vivo so na pagina do momento; a que sai fica com o foco com que saiu.
static float peVivo(const PeVista *v, const void *dono, int i, int focado) {
  return v->it == linhas ? foco_vivo(dono, i, focado) : (float)(focado != 0);
}
static float peEscala(const PeVista *v, const void *dono, int i, int focado, float max) {
  return v->it == linhas ? foco_vivo_escala(dono, i, focado && !naBarraAbas, max) : 1.f;
}

static void peTroca(int destino) {
  if (destino == abaAtiva) return;
  if (!peAbas.ativo || f07_seg_u(&peAbas) >= .5f) {
    PeVista *v = &peSaida.vista;
    *v = peVistaAtual();
    memcpy(peSaida.it, linhas, nL * sizeof *linhas);
    memcpy(peSaida.y, linhaY, nL * sizeof *linhaY);
    memcpy(peSaida.f, focoAnim, nL * sizeof *focoAnim);
    memcpy(peSaida.c, colAnim, nL * sizeof *colAnim);
    v->it = peSaida.it;
    v->y = peSaida.y;
    v->f = peSaida.f;
    v->c = peSaida.c;
  }
  peDescer = 0;
  peIdade = 0;
  peAdiada = -1;
  f07_seg_ir(&peAbas, (float)destino, ajustes_animacoes_reduzidas());
  if (peAbas.red) peAbas.atual = (float)destino;
  if (peSaida.vista.aba == destino) peSaida.vista.it = NULL;
}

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
  uint64_t identidade = perfis_identidade_geracao();
  int novo = !rascVivo || identidade != rascIdentidade;
  if (novo || (p.publicado && p.generos != rasc.generos))
    for (int i = 0; i < REC_GENEROS_N; ++i) rascOrdem[i] = i;
  if (p.publicado || novo) rasc = p;
  else { rasc.publicado = 0; rasc.ativ = p.ativ; }
  rascIdentidade = identidade;
  rascVivo = 1;
}

static int abaSincronizada(void) {
  if (pagina == PG_LISTA) {
    if (listaOrigem == 3) return ABA_COMUNIDADE;
    if (listaOrigem == 2) return ABA_GOSTO;
    return ABA_BUSCA;
  }
  if (pagina == PG_PERFIL || pagina == PG_GEN || pagina == PG_PRIVACIDADE || pagina == PG_ALCANCE)
    return ABA_PERFIL;
  if (pagina == PG_PEDIDOS) return ABA_PEDIDOS;
  if (pagina == PG_BLOQ) return ABA_BLOQ;
  if (pagina == PG_CARTAO) return abaAtiva;
  return abaAtiva == ABA_CODIGO ? ABA_CODIGO : ABA_BUSCA;
}

static void irPara(int pg) {
  if (pg != PG_PEDIDOS) peIndiceAceito = -1;
  pagina = pg;
  foco = 0;
  coluna = pg == PG_PEDIDOS;
  rolagem = rolagemAlvo = rolagemV = entradaItens = 0.0f;
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toque);
#endif
  confirmando = -1;
  memset(focoAnim, 0, sizeof focoAnim);
  memset(colAnim, 0, sizeof colAnim);
  abaAtiva = abaSincronizada();
}

void pessoas_fechar_imediato(void) {
  if (tecladoPara) teclado_fechar_imediato();
  aberto = nL = foco = coluna = naBarraAbas = 0;
  pagina = PG_MENU;
  abaAtiva = ABA_BUSCA;
  abaPos = abaFocoAnim = anim = formaV = rolagem = rolagemAlvo = rolagemV = entradaItens = 0.f;
  peAbas = (F07Seg){0};
  peDescer = peVinculando = 0;
  peTecla = 4;
  peAdiada = confirmando = voltaPara = focoVolta = peIndiceAceito = -1;
  opAtual = tecladoPara = acaoFalhou = listaOrigem = listaCarregando = listaErro = 0;
  avisoErro = rascVivo = 0;
  avisoAte = feitoAte = peConfirmacaoAte = rascIdentidade = 0;
  peOk = (OkGesto){0};
  memset(&peAmigo, 0, sizeof peAmigo);
  memset(&rasc, 0, sizeof rasc);
  memset(&peAceito, 0, sizeof peAceito);
  memset(&peSaida, 0, sizeof peSaida);
  memset(linhas, 0, sizeof linhas);
  memset(focoAnim, 0, sizeof focoAnim);
  memset(colAnim, 0, sizeof colAnim);
  memset(ultimaBusca, 0, sizeof ultimaBusca);
  memset(peCodigo, 0, sizeof peCodigo);
  memset(cartaoPub, 0, sizeof cartaoPub);
  memset(acaoPub, 0, sizeof acaoPub);
  memset(peAlvoConfirmacao, 0, sizeof peAlvoConfirmacao);
  memset(feitoPub, 0, sizeof feitoPub);
  memset(aviso, 0, sizeof aviso);
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toque);
#endif
}

static void abrirComum(void) {
  memset(&peAmigo, 0, sizeof peAmigo);
  aberto = 1;
  aviso[0] = 0; avisoAte = 0; avisoErro = 0;
  opAtual = 0; confirmando = -1; voltaPara = -1; tecladoPara = 0;
  acaoPub[0] = 0; acaoFalhou = 0; feitoPub[0] = 0;
  peIndiceAceito = -1;
  peSaida.vista.it = NULL;
  peDescer = 0;
  peAdiada = -1;
  peCodigo[0] = 0; peTecla = 4; peVinculando = 0;
  ultimaBusca[0] = 0;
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
  peAbas = (F07Seg){.atual = abaPos, .para = abaPos};
  return 1;
}

int pessoas_abrir_perfil(void) {
  if (!recomenda_ativo()) return 0;
  abrirComum();
  irPara(PG_PERFIL);
  abaAtiva = ABA_PERFIL;
  abaPos = (float)ABA_PERFIL;
  peAbas = (F07Seg){.atual = abaPos, .para = abaPos};
  return 1;
}

static void abrirTeclado(int alvo);
int pessoas_abrir_busca(int modo) {
  if (!pessoas_abrir()) return 0;
  abrirTeclado(A_BUSCAR);
  if (modo) teclado_iniciar_modo(modo);
  return 1;
}

// --- rascunho e publicacao -----------------------------------------------------

// Publicado, cada mudanca vai ao servidor na hora; nao publicado, so muda o
// rascunho. `ativ = -1` diz a recomenda_perfil_publicar "nao mexa no nivel".
static void aplicarRascunho(void) {
  if (!rasc.publicado) return;
  // A visibilidade pode ter sido revogada durante uma edição.
  if (!recomenda_pesquisavel()) { rasc.publicado = 0; return; }
  { RecPerfil p = rasc;
    p.ativ = -1;
    if (!recomenda_perfil_publicar(&p)) rasc.publicado = 0; }
}

static void abrirTeclado(int alvo);

int pessoas_definir_pesquisavel(int ligado) {
  if (!recomenda_ativo()) return 0;
  carregarRascunho();
  if (!ligado) {
    if (tecladoPara == A_P_PESQ) tecladoPara = A_P_APELIDO;
    recomenda_perfil_despublicar();
    rasc.publicado = 0;
    return 1;
  }
  if (strlen(rasc.apelido) < 2) {
    // SEM APELIDO NAO LIGA: e o unico nome que estranhos veem, e a pessoa tem de
    // escolhe-lo. O caminho e abrir "Meu perfil" e pedir.
    if (pessoas_abrir_perfil()) abrirTeclado(A_P_PESQ);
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
static void peAnexar(char *dst, size_t tam, const char *s) {
  size_t k = strlen(dst);
  if (k < tam && s && *s) snprintf(dst + k, tam - k, "%s%s", k ? " · " : "", s);
}

// A ordem da lista de gêneros é estável. A máscara do serviço usa os índices de recomenda.h.
static int peGeneros(char *dst, size_t tam, unsigned mascara, const int *ordem) {
  int n = 0;
  dst[0] = 0;
  for (int j = 0; j < REC_GENEROS_N; ++j) {
    int i = ordem ? ordem[j] : j;
    if (!(mascara & (1u << i))) continue;
    size_t k = strlen(dst);
    if (k < tam) snprintf(dst + k, tam - k, "%s%s", n ? ", " : "", i18n(rec_genero_rotulo(i)));
    ++n;
  }
  return n;
}

static int peFeito(const RecPessoa *p) {
  return pagina == PG_PEDIDOS && peIndiceAceito >= 0 && feitoPub[0] && !strcmp(p->pub, feitoPub);
}

static void contexto(char *dst, size_t tam, const RecPessoa *p) {
  char texto[384], generos[256];
  dst[0] = 0;
  if (peFeito(p)) peAnexar(dst, tam, i18n("Agora vocês são amigos"));
  else if (!strcmp(p->relacao, "recebido")) peAnexar(dst, tam, i18n("Quer ser seu amigo"));
  else if (p->motivo == REC_MOTIVO_ATIVOS) peAnexar(dst, tam, i18n("Perfil ativo na comunidade"));
  if (p->emComum > 0) {
    snprintf(texto, sizeof texto, i18n("%d títulos em comum"), p->emComum);
    peAnexar(dst, tam, texto);
  }
  if (!dst[0] && p->motivo == REC_MOTIVO_GENEROS && p->motivoGeneros) {
    peGeneros(generos, sizeof generos, p->motivoGeneros, NULL);
    snprintf(dst, tam, i18n("Também gosta de %s"), generos);
  } else if (!dst[0] && p->vendo[0]) snprintf(dst, tam, "%s: %s", i18n("Assistiu recentemente"), p->vendo);
  else if (!dst[0]) snprintf(dst, tam, "%s", p->bio);
}

static Linha *pessoaL(const RecPessoa *p) {
  Linha *l = nova(T_PESSOA, A_PESSOA, "");
  if (l) { l->temPessoa = 1; l->p = *p; }
  return l;
}

static void peLinhaComId(const RecPessoa *p, const char *id, int acao) {
  if (!id || !*id) return;
  Linha *l = pessoaL(p);
  if (!l) return;
  l->acao = acao;
  snprintf(l->id, sizeof l->id, "%s", id);
}

static const char *rotuloAtiv(int n) {
  return n == 2 ? "O que assisti e o que estou assistindo"
       : n == 1 ? "O que assisti" : "Desligada";
}

static const char *tituloLista(int origem) {
  return origem == 3 ? "Comunidade Nuvio Native" : origem == 2 ? "Gosto parecido" : "Resultados da busca";
}

// Amigos da busca têm handle público. Contatos podem ter apenas o id
// privado e precisam continuar na lista, inclusive no segundo OK.
static const char *peAlvoBloquear(const Linha *l, char *id, size_t tam) {
  if (!l || l->tipo != T_PESSOA || strcmp(l->p.relacao, "amigo")) return NULL;
  if (l->acao == A_PESSOA) return l->p.pub[0] ? l->p.pub : NULL;
  if (l->acao != A_CONTATO || !recomenda_e_contato(l->id)) return NULL;
  return recomenda_pessoa_canonica(l->id, id, tam) ? id : l->id;
}

static void marcarHomonimos(void);
static void montar(void) {
  int i, np = recomenda_n_pedidos();
  char b[160], contatoFocado[sizeof linhas[0].id] = "";
  if (pagina == PG_MENU && foco > 0 && foco < nL && linhas[foco].acao == A_CONTATO)
    snprintf(contatoFocado, sizeof contatoFocado, "%s", linhas[foco].id);
  nL = 0;
  if (pagina == PG_MENU) {
    if (abaAtiva != ABA_CODIGO) {
      int nAch = ultimaBusca[0] && recomenda_achados_origem() == 1 ? recomenda_n_achados() : 0;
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
            if (!ultimaBusca[0] && (recomenda_e_contato(s.id) || recomenda_pessoa_canonica(s.id, NULL, 0)))
              continue;
            RecPessoa p;
            memset(&p, 0, sizeof p);
            snprintf(p.nome, sizeof p.nome, "%s", s.nome);
            snprintf(p.avatar, sizeof p.avatar, "%s", s.avatar);
            snprintf(p.selo, sizeof p.selo, "%s", s.selo);
            rec_sugestao_origem(p.bio, sizeof p.bio, &s);
            peLinhaComId(&p, s.id, A_SUGESTAO);
          }
        }
      }
      // A lista de contatos também é o caminho de bloqueio para quem não
      // tem handle público. Pedidos e sugestões não podem escondê-la.
      if (!ultimaBusca[0] || nL == 1) {
        RecContato cts[REC_CONTATOS_MAX];
        int nc = recomenda_contatos(cts, REC_CONTATOS_MAX);
        if (nc > 0) {
          for (i = 0; i < nc; i++) {
            // IDs ligados são uma pessoa. Nomes coincidentes não provam vínculo.
            if (rec_contatos_canonica(cts, nc, cts[i].id, NULL, 0)) continue;
            RecPessoa p;
            memset(&p, 0, sizeof p);
            snprintf(p.nome, sizeof p.nome, "%s", cts[i].nome);
            snprintf(p.apelido, sizeof p.apelido, "%s", cts[i].apelido);
            snprintf(p.avatar, sizeof p.avatar, "%s", cts[i].avatar);
            snprintf(p.selo, sizeof p.selo, "%s", cts[i].selo);
            snprintf(p.relacao, sizeof p.relacao, "amigo");
            peLinhaComId(&p, cts[i].id, A_CONTATO);
          }
        } else if (nL == 1) {
          vazio("aj_search", "Adicionar pessoas",
                "Busque pelo nome ou @apelido, ou digite o código de 6 letras de um amigo.");
        }
      }
    }
  } else if (pagina == PG_LISTA) {
    // A busca, a comunidade e o gosto compartilham um cache. Não exibir
    // resultados de outra origem nem reaproveitá-los após sair da comunidade.
    int permitida = listaOrigem == 1 || recomenda_pesquisavel();
    int n = permitida && recomenda_achados_origem() == listaOrigem ? recomenda_n_achados() : 0;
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
      } else if (listaOrigem == 3 && (!permitida || recomenda_comunidade_fechada())) {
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
    int pos = peIndiceAceito < np ? peIndiceAceito : np;
    if (np == 0 && pos < 0) {
      if (opAtual == A_PEDIDOS) for (i = 0; i < 2; i++) nova(T_ESQ, A_NADA, "");
      else vazio("aj_inbox", "Nenhum pedido por enquanto",
                 "Quando alguém pedir sua amizade, aparece aqui e no topo de Encontrar pessoas.");
    }
    // O serviço já removeu o pedido aceito. Conservar só a linha da
    // confirmação enquanto durar a resposta visual, sem inflar a contagem.
    for (i = 0; i <= np; ++i) {
      RecPessoa p;
      if (i == pos) pessoaL(&peAceito);
      if (i < np && recomenda_pedido(i, &p) && (pos < 0 || strcmp(peAceito.pub, p.pub))) pessoaL(&p);
    }
  } else if (pagina == PG_BLOQ) {
    int n = recomenda_n_bloqueados();
    if (n == 0 && opAtual == A_BLOQUEADOS) for (i = 0; i < 2; i++) nova(T_ESQ, A_NADA, "");
    else if (n == 0) vazio("aj_shield", "Você não bloqueou ninguém",
                           "Quem você bloquear não te acha, não vê seu perfil e não te pede amizade.");
    for (i = 0; i < n; i++) {
      char pub[16], nome[64];
      long long criado = 0;
      if (!recomenda_bloqueado_data(i, pub, sizeof pub, nome, sizeof nome, &criado)) continue;
      { Linha *l = nova(T_NAV, A_DESBLOQ, !nome[0] || rec_nome_reserva(nome) ? i18n("Pessoa bloqueada") : nome);
        if (!l) break;
        snprintf(l->pub, sizeof l->pub, "%s", pub);
        l->temPessoa = 1;
        time_t ts = (time_t)criado;
        struct tm *dt = criado > 0 && (long long)ts == criado ? localtime(&ts) : NULL;
        if (confirmando == nL - 1 && strcmp(pub, peAlvoConfirmacao)) confirmando = -1;
        if (confirmando == nL - 1)
          snprintf(l->sub, sizeof l->sub, "%s", i18n("OK de novo para desbloquear"));
        else if (dt) {
          char data[96];
          int idioma = ajustes_idioma();
          idioma_data_curta(idioma, dt->tm_mday, idioma_mes_curto(idioma, dt->tm_mon), 0, data, sizeof data);
          snprintf(l->sub, sizeof l->sub, i18n("Bloqueio em %s · não pode te ver nem te encontrar"), data);
        } else snprintf(l->sub, sizeof l->sub, "%s", i18n("Não pode te ver nem te encontrar na busca")); }
    }
  } else if (pagina == PG_CARTAO) {
    RecPessoa c;
    if (recomenda_cartao(&c)) {
      if (confirmando >= 0 && strcmp(c.pub, peAlvoConfirmacao)) confirmando = -1;
      if (!strcmp(c.relacao, "recebido")) {
        navL(A_ACEITAR, "aj_check", "Aceitar pedido", NULL);
        navL(A_RECUSAR, "aj_x", "Recusar pedido", "A pessoa não é avisada.");
      } else if (!strcmp(c.relacao, "enviado"))
        navL(A_CANCELAR, "aj_x", "Cancelar pedido", "Esperando a pessoa aceitar.");
      else if (strcmp(c.relacao, "amigo")) navL(A_PEDIR, "aj_user-plus", "Pedir amizade", NULL);
      else {
        char id[96];
        if (recomenda_cartao_amigo(c.pub, id, sizeof id)) {
          Linha *l = navL(A_CONTATO, "aj_user-round", "Ver perfil", NULL);
          if (l) snprintf(l->id, sizeof l->id, "%s", id);
        } else navL(A_VOLTAR, NULL, "Voltar", NULL);
      }
      { Linha *l = navL(A_BLOQUEAR, "aj_shield", confirmando >= 0 ? "Bloquear? OK confirma" : "Bloquear",
                        confirmando >= 0 ? NULL : "Desfaz a amizade e some da lista dela.");
        if (l) l->perigo = 1; }
    }
  } else if (pagina == PG_PERFIL) {
    Linha *l;
    l = navL(A_P_PESQ, "aj_search", "Perfil pesquisável",
             rasc.publicado ? "Pessoas acham você pelo apelido" : "Ninguém te acha pelo apelido.");
    if (l) l->sw = rasc.publicado ? 1 : 0;
    l = navL(A_P_APELIDO, NULL, "Apelido", NULL);
    if (l) { if (rasc.apelido[0]) snprintf(l->sub, sizeof l->sub, "@%s", rasc.apelido);
             else snprintf(l->sub, sizeof l->sub, "%s", i18n("Escolha como te acharão")); }
    l = navL(A_P_GEN, "aj_tags", "Gêneros", NULL);
    if (l) {
      l->n = peGeneros(l->sub, sizeof l->sub, rasc.generos, rascOrdem);
      peAnexar(l->sub, sizeof l->sub, i18n("até 5"));
    }
    int alcance = recomenda_alcance();
    navL(A_P_PRIVACIDADE, "aj_eye", "Quem vê sua atividade no feed?",
         alcance == REC_ALCANCE_AMIGOS2 ? "Amigos de amigos" :
         alcance == REC_ALCANCE_AMIGOS ? "Amigos" : "Ninguém");
  } else if (pagina == PG_ALCANCE) {
    const char *opcoes[] = {"Ninguém", "Amigos", "Amigos de amigos"};
    int alcance = recomenda_alcance();
    for (int j = REC_ALCANCE_NINGUEM; j <= REC_ALCANCE_AMIGOS2; ++j) {
      Linha *l = navL(A_ALCANCE, alcance == j ? "aj_check" : NULL, opcoes[j], NULL);
      if (l) l->n = j;
    }
  } else if (pagina == PG_PRIVACIDADE) {
    int alcance = recomenda_alcance();
    navL(A_P_ALCANCE, "aj_eye", "Quem vê sua atividade no feed?",
         alcance == REC_ALCANCE_AMIGOS2 ? "Amigos de amigos" :
         alcance == REC_ALCANCE_AMIGOS ? "Amigos" : "Ninguém");
    Linha *l = navL(A_P_BIO, "aj_quote", "Bio curta", NULL);
    if (l) snprintf(l->sub, sizeof l->sub, "%s", rasc.bio[0] ? rasc.bio : i18n("Opcional"));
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
  if (contatoFocado[0] && (foco >= nL || strcmp(linhas[foco].id, contatoFocado))) {
    for (i = 0; i < nL; ++i) {
      if (linhas[i].acao == A_CONTATO && !strcmp(linhas[i].id, contatoFocado)) { foco = i; break; }
    }
    confirmando = -1;
    coluna = 0;
  }
  if (confirmando >= 0 && coluna && (pagina == PG_MENU || pagina == PG_LISTA || pagina == PG_PEDIDOS)) {
    char id[sizeof linhas[0].id];
    const char *alvo = foco >= 0 && foco < nL ? peAlvoBloquear(&linhas[foco], id, sizeof id) : NULL;
    if (confirmando != foco || !alvo || strcmp(alvo, peAlvoConfirmacao)) {
      confirmando = -1;
      coluna = 0;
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

// Um id de sugestão ou um handle público nunca é a identidade de um amigo.
// O cartão precisa trazer o vínculo confirmado. A linha de contatos já tem
// o id, mas pode ter saído da lista entre o desenho e o OK.
static int peAbrirAmigo(const char *id, const char *origem) {
  if (!recomenda_e_contato(id) || rascIdentidade != perfis_identidade_geracao()) return 0;
  snprintf(peAmigo.origem, sizeof peAmigo.origem, "%s", origem);
  if (!recomenda_pessoa_canonica(id, peAmigo.id, sizeof peAmigo.id))
    snprintf(peAmigo.id, sizeof peAmigo.id, "%s", id);
  peAmigo.identidade = rascIdentidade;
  return 1;
}

int pessoas_pediu_amigo(char *pessoaId, size_t tam) {
  if (!aberto || peAmigo.suspenso || !peAmigo.id[0] || !pessoaId || strlen(peAmigo.id) >= tam) return 0;
  if (!recomenda_ativo() || peAmigo.identidade != perfis_identidade_geracao()) {
    pessoas_fechar_imediato();
    return 0;
  }
  snprintf(pessoaId, tam, "%s", peAmigo.id);
  peAmigo.suspenso = 1;
  aberto = 0;
  anim = formaV = 0.f;
  return 1;
}

int pessoas_voltar_amigo(void) {
  if (!peAmigo.suspenso) return 0;
  if (!recomenda_ativo() || peAmigo.identidade != perfis_identidade_geracao()) {
    pessoas_fechar_imediato();
    return 0;
  }
  aberto = 1;
  anim = 1.f;
  montar();
  for (int i = 0; i < nL; ++i) {
    const Linha *l = &linhas[i];
    if (!strcmp(l->id[0] ? l->id : l->p.pub, peAmigo.origem)) {
      foco = i;
      break;
    }
  }
  acertarFoco();
  coluna = naBarraAbas = 0;
  for (int i = 0; i < nL; ++i) {
    focoAnim[i] = i == foco;
    colAnim[i] = 0.f;
  }
  memset(&peAmigo, 0, sizeof peAmigo);
  return 1;
}

// --- a acao da linha de uma pessoa ---------------------------------------------------

// A ação lateral preserva o OK principal que abre o perfil do amigo.
static int acaoDaPessoa(const RecPessoa *p) {
  if (!strcmp(p->relacao, "amigo")) return A_BLOQUEAR;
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
  if (abaAtiva != novaAba) {
    peTroca(novaAba);
    if (opAtual == A_PESSOA) voltaPara = -1;
    peCodigo[0] = 0;
    peTecla = 4;
  }
  abaAtiva = novaAba;
  confirmando = -1;
  aviso[0] = 0;
  avisoErro = 0;
  // A fila de rede tem um slot. Uma resposta antiga não pode trocar a
  // origem ou o foco de uma aba aberta enquanto o pedido estava em curso.
  if (opAtual && (((novaAba == ABA_COMUNIDADE || novaAba == ABA_GOSTO) && recomenda_pesquisavel()) ||
                  (novaAba == ABA_BUSCA && ultimaBusca[0]))) {
    peAdiada = novaAba;
    listaOrigem = novaAba == ABA_COMUNIDADE ? 3 : novaAba == ABA_GOSTO ? 2 : 1;
    listaCarregando = 1;
    listaErro = 0;
    irPara(PG_LISTA);
  } else if (novaAba == ABA_BUSCA) {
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
      listaOrigem = 3; irPara(PG_LISTA); listaCarregando = 0; listaErro = 0;
      abaAtiva = ABA_COMUNIDADE;
    } else {
      pedirLista(3, agora);
      abaAtiva = ABA_COMUNIDADE;
    }
  } else if (novaAba == ABA_GOSTO) {
    if (!recomenda_pesquisavel()) {
      listaOrigem = 2; irPara(PG_LISTA); listaCarregando = 0; listaErro = 0;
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
    if (opAtual) peAdiada = novaAba;
    else if (recomenda_listar_pedidos()) opAtual = A_PEDIDOS;
  } else if (novaAba == ABA_BLOQ) {
    irPara(PG_BLOQ);
    abaAtiva = ABA_BLOQ;
    if (opAtual) peAdiada = novaAba;
    else if (recomenda_listar_bloqueados()) opAtual = A_BLOQUEADOS;
  }
  // T-02 troca todo o conteúdo de uma vez. Ao assentar, a onda da abertura
  // já terminou para que as últimas linhas não voltem a ficar translúcidas.
  entradaItens = (NV_ENTRA_MS + revela_onda_atraso(0, NV_ONDA_MAX_FIL)) * .001f;
}

static void ponteiroAbaFoco(int aba, int b) {
  (void)b;
  if (!aberto || teclado_aberto() || aba < 0 || aba >= ABA_N) return;
  confirmando = -1;
  naBarraAbas = 1;
  if (aba != abaAtiva) trocarAba(aba, SDL_GetTicks());
}

static void ponteiroAbaAtivar(int aba, int b) {
  (void)b;
  if (!aberto || teclado_aberto() || aba < 0 || aba >= ABA_N) return;
  confirmando = -1;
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
  else if (alvo == A_P_APELIDO || alvo == A_P_PESQ)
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
  listaOrigem = origem;
  irPara(PG_LISTA);
  listaCarregando = 1; listaErro = 0;
  aviso[0] = 0;
}

static void acaoPessoa(const RecPessoa *p, int acao, Uint32 agora) {
  int ok = 0;
  if (opAtual) { dizer(i18n("Aguarde..."), agora, 2000); return; }
  if (acao == A_PEDIR) ok = recomenda_pedir_amizade(p->pub);
  else if (acao == A_ACEITAR) ok = recomenda_aceitar(p->pub);
  else if (acao == A_RECUSAR) ok = recomenda_recusar(p->pub);
  if (!ok) return;
  opAtual = acao;
  snprintf(acaoPub, sizeof acaoPub, "%s", p->pub);
  acaoFalhou = 0;
  aviso[0] = 0;
}

static void peVoltarCartao(void) {
  int volta = voltaPara;
  irPara(volta >= 0 ? volta : PG_MENU);
  if (volta >= 0 && focoVolta >= 0) { montar(); foco = focoVolta; coluna = 0; acertarFoco(); }
  focoVolta = -1;
}

// Uma atualização da lista pode colocar outra pessoa na mesma linha.
static int peConfirmarPessoa(const char *alvo) {
  if (!alvo || !*alvo) { confirmando = -1; return 0; }
  if (confirmando != foco || strcmp(alvo, peAlvoConfirmacao)) {
    confirmando = foco;
    peConfirmacaoAte = quadroAgora + PE_CONFIRMAR_MS;
    snprintf(peAlvoConfirmacao, sizeof peAlvoConfirmacao, "%s", alvo);
    return 0;
  }
  confirmando = -1;
  peAlvoConfirmacao[0] = 0;
  return 1;
}

static void peBloquear(const char *alvo) {
  if (!opAtual && peConfirmarPessoa(alvo) && recomenda_bloquear(alvo)) opAtual = A_BLOQUEAR;
}

static void aplicar(void) {
  Linha *l;
  Uint32 agora = SDL_GetTicks();
  RecPessoa c;
  if (foco < 0 || foco >= nL || !focavel(foco)) return;
  l = &linhas[foco];
  if (l->acao == A_SUGESTAO) {
    if (!coluna) { coluna = 1; return; }
    if (!opAtual && !recomenda_adicionar_sugerido(l->id))
      dizerErro(i18n("Não foi possível agora. Tente novamente."), agora);
    return;
  }
  if (l->tipo == T_PESSOA && coluna && temColunaAcao(foco)) {
    int acao = acaoDaPessoa(&l->p);
    if (acao == A_BLOQUEAR) {
      char id[sizeof l->id];
      const char *alvo = peAlvoBloquear(l, id, sizeof id);
      if (!alvo) { confirmando = -1; dizerErro(i18n("Perfil indisponível."), agora); return; }
      peBloquear(alvo);
      return;
    }
    acaoPessoa(&l->p, coluna == 2 && acao == A_ACEITAR ? A_RECUSAR : acao, agora);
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
    case A_BLOQUEADOS:
      irPara(PG_BLOQ);
      if (recomenda_listar_bloqueados()) opAtual = A_BLOQUEADOS;
      return;
    case A_CONTATO:
      if (!opAtual && !peAbrirAmigo(l->id, l->id)) dizerErro(i18n("Perfil indisponível."), agora);
      return;
    case A_VOLTAR:
      peVoltarCartao();
      return;
    case A_PESSOA:
      if (!l->temPessoa || !l->p.pub[0] || opAtual) return;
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
      if (!recomenda_cartao(&c) || strcmp(c.pub, cartaoPub)) { confirmando = -1; return; }
      peBloquear(c.pub);
      return;
    case A_DESBLOQ:
      if (peConfirmarPessoa(l->pub) && recomenda_desbloquear(l->pub)) opAtual = A_DESBLOQ;
      return;
    case A_P_PESQ:
      if (rasc.publicado) { pessoas_definir_pesquisavel(0); rasc.publicado = 0; }
      else pessoas_definir_pesquisavel(1);
      return;
    case A_P_APELIDO: abrirTeclado(A_P_APELIDO); return;
    case A_P_BIO: abrirTeclado(A_P_BIO); return;
    case A_P_GEN: irPara(PG_GEN); return;
    case A_P_PRIVACIDADE: irPara(PG_PRIVACIDADE); return;
    case A_P_ALCANCE:
      irPara(PG_ALCANCE);
      montar();
      foco = recomenda_alcance();
      if (foco < REC_ALCANCE_NINGUEM) foco = REC_ALCANCE_NINGUEM;
      return;
    case A_ALCANCE:
      recomenda_responder_alcance(l->n);
      irPara(PG_PRIVACIDADE);
      montar();
      return;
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
        // O servidor usa uma máscara. Durante a edição, anexar cada nova
        // escolha ao fim da prévia evita mudar a ordem das anteriores.
        for (k = 0; k < REC_GENEROS_N && rascOrdem[k] != l->n; ++k) {}
        for (; k + 1 < REC_GENEROS_N; ++k) rascOrdem[k] = rascOrdem[k + 1];
        rascOrdem[REC_GENEROS_N - 1] = l->n;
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
  if (!temColunaAcao(foco)) coluna = 0;
  else if (coluna == 2 && acaoDaPessoa(&linhas[foco].p) != A_ACEITAR) coluna = 1;
  confirmando = -1;
}

static int peEmCodigo(void) {
  return pagina == PG_MENU && abaAtiva == ABA_CODIGO;
}

static void peDigitar(char c) {
  size_t n = strlen(peCodigo);
  if (peVinculando || n >= PE_DIGITOS) return;
  peCodigo[n] = c;
  peCodigo[n + 1] = 0;
  aviso[0] = 0;
  if (n + 1 == PE_DIGITOS) peTecla = PE_TECLA_OK;
}

static void peFocarCodigo(int tecla, int b) {
  (void)b;
  if (!aberto || teclado_aberto() || !peEmCodigo()) return;
  naBarraAbas = 0;
  peTecla = tecla;
}

static void peAtivarCodigo(int tecla, int b) {
  if (!aberto || teclado_aberto() || !peEmCodigo() || peVinculando) return;
  peFocarCodigo(tecla, b);
  size_t n = strlen(peCodigo);
  if (tecla == PE_TECLA_CAMPO) {
    // O serviço também usa códigos alfanuméricos. O campo abre o teclado
    // completo da TV, conservando os números já digitados.
    tecladoPara = A_CODIGO;
    teclado_abrir_com("Código do amigo", "O código tem 6 letras ou números.", PE_DIGITOS,
                      "abcdefghijklmnopqrstuvwxyz0123456789", peCodigo);
  } else if (tecla == PE_TECLA_PROPRIO) {
    aberto = 0;
    recenviar_abrir_amigos();
  } else if (tecla == PE_TECLA_APAGAR) {
    if (n) peCodigo[n - 1] = 0;
    aviso[0] = 0;
  } else if (tecla == PE_TECLA_OK) {
    Uint32 agora = SDL_GetTicks();
    if (n != PE_DIGITOS) return;
    if (recomenda_vincular(peCodigo)) {
      peVinculando = 1;
      dizer(i18n("Procurando esse código..."), agora, 0);
    } else dizerErro(i18n("Não foi possível adicionar. Tente novamente."), agora);
  } else peDigitar(tecla == PE_TECLA_ZERO ? '0' : (char)('1' + tecla));
}

static int peEventoCodigo(SDL_Keycode k) {
  if (teclaOk(k)) peAtivarCodigo(peTecla, 0);
  else if (k >= SDLK_0 && k <= SDLK_9) peDigitar((char)k);
  else if (k >= SDLK_a && k <= SDLK_z) peDigitar((char)k);
  else if (k == SDLK_KP_0) peDigitar('0');
  else if (k >= SDLK_KP_1 && k <= SDLK_KP_9) peDigitar((char)('1' + k - SDLK_KP_1));
  else if (k == SDLK_UP) {
    if (peTecla < 0 || peTecla == PE_TECLA_PROPRIO) naBarraAbas = 1;
    else peTecla = peTecla < 3 ? PE_TECLA_CAMPO : peTecla - 3;
  } else if (k == SDLK_DOWN) {
    if (peTecla == PE_TECLA_CAMPO) peTecla = 1;
    else if (peTecla < PE_TECLA_OK) {
      peTecla += 3;
      if (peTecla == PE_TECLA_OK && strlen(peCodigo) != PE_DIGITOS) peTecla = PE_TECLA_ZERO;
    }
  } else if (k == SDLK_LEFT) {
    if (peTecla == PE_TECLA_PROPRIO) peTecla = PE_TECLA_CAMPO;
    else if (peTecla > 0 && peTecla % 3 && (peTecla != PE_TECLA_ZERO || strlen(peCodigo) == PE_DIGITOS))
      --peTecla;
  } else if (k == SDLK_RIGHT) {
    if (peTecla != PE_TECLA_PROPRIO)
      peTecla = peTecla < 0 || peTecla % 3 == 2 ? PE_TECLA_PROPRIO : peTecla + 1;
  } else return 0;
  return 1;
}

static void peResultadoCodigo(Uint32 agora) {
  if (!peVinculando) return;
  int est = recomenda_vinculo_estado();
  if (est == REC_VINC_INDO) return;
  peVinculando = 0;
  if (!peEmCodigo()) { recomenda_vinculo_limpar(); return; }
  if (est == REC_VINC_OK) {
    char texto[160];
    const char *nome = recomenda_vinculo_nome();
    snprintf(texto, sizeof texto, i18n("%s agora é seu amigo"),
             nome[0] && !rec_nome_reserva(nome) ? nome : i18n("Seu amigo"));
    dizer(texto, agora, PE_FEITO_MS);
    peCodigo[0] = 0;
    peTecla = 4;
  } else {
    dizerErro(est == REC_VINC_EU_MESMO ? i18n("Esse código é o seu.") :
              est == REC_VINC_NAO_ACHOU ? i18n("Ninguém tem esse código. Confira as 6 letras.") :
              i18n("Não foi possível adicionar. Tente novamente."), agora);
  }
  recomenda_vinculo_limpar();
}

static int peSubpagina(void) {
  return pagina == PG_CARTAO || pagina == PG_GEN || pagina == PG_PRIVACIDADE || pagina == PG_ALCANCE;
}

int pessoas_gesto(const SDL_Event *e) {
  if (!e) return 0;
  if (okgesto_perdeu_foco(e)) confirmando = -1;
  return okgesto_filtrar(&peOk, e, -1, 0);
}

static void peEvento(const SDL_Event *e);
// A seta que nao mudou nada bateu na ponta: a barra (ou a lista) cede e volta,
// uma vez por aperto.
void pessoas_evento(const SDL_Event *e) {
  const int seta = e && e->type == SDL_KEYDOWN && !e->key.repeat && aberto && !teclado_aberto() && !peAmigo.id[0];
  const int antes[] = {naBarraAbas, foco, coluna, peTecla, abaAtiva, pagina, confirmando, peDescer};
  const int barra = naBarraAbas && !peSubpagina();
  peEvento(e);
  if (!seta || !aberto) return;
  const int depois[] = {naBarraAbas, foco, coluna, peTecla, abaAtiva, pagina, confirmando, peDescer};
  if (memcmp(antes, depois, sizeof antes)) return;
  SDL_Keycode k = e->key.keysym.sym;
  if (k == SDLK_LEFT || k == SDLK_RIGHT)
    anim_borda_bater(barra ? &peBordaAba : &peBordaX, k == SDLK_RIGHT ? 1.f : -1.f);
  else if (!barra && (k == SDLK_UP || k == SDLK_DOWN))
    anim_borda_bater(&peBordaY, k == SDLK_DOWN ? 1.f : -1.f);
}

static void peEvento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!e || pessoas_gesto(e) || !aberto || peAmigo.id[0]) return;
  if (rascVivo && rascIdentidade != perfis_identidade_geracao()) { pessoas_fechar_imediato(); return; }
  if (teclado_aberto()) { teclado_evento(e); return; }
  if (okgesto_filtrar(&peOk, e, 0, 0)) return;
  if (e->type != SDL_KEYDOWN) return;
#ifdef NV_TOUCH_UI
  if (toquerol_navegacao(e)) toqueRetomar();
#endif
  k = e->key.keysym.sym;
  if (e->key.repeat && teclaOk(k)) return;
  if (naBarraAbas && !peSubpagina()) {
    if (k == SDLK_LEFT) {
      if (abaAtiva > 0) trocarAba(abaAtiva - 1, SDL_GetTicks());
      return;
    }
    if (k == SDLK_RIGHT) {
      if (abaAtiva + 1 < ABA_N) trocarAba(abaAtiva + 1, SDL_GetTicks());
      return;
    }
    if (k == SDLK_DOWN || teclaOk(k)) {
      if (peAbas.ativo && !peAbas.red && peIdade < F07_T1_ABRE_MS * .5f) {
        peDescer = 1;
        return;
      }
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
  if (peEmCodigo() && peEventoCodigo(k)) return;
  if (k == SDLK_LEFT && coluna && temColunaAcao(foco)) { --coluna; confirmando = -1; return; }
  if (k == SDLK_RIGHT) {
    if (temColunaAcao(foco)) {
      int max = acaoDaPessoa(&linhas[foco].p) == A_ACEITAR ? 2 : 1;
      if (coluna < max) ++coluna;
    }
    return;
  }
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
      k == SDLK_DELETE || e->key.keysym.scancode == NV_SCANCODE_BACK ||
      (k == SDLK_LEFT && peSubpagina())) {
    if (confirmando >= 0) { confirmando = -1; return; }
    if (pagina == PG_ALCANCE) { irPara(PG_PRIVACIDADE); montar(); return; }
    if (pagina == PG_GEN || pagina == PG_PRIVACIDADE) {
      int acao = pagina == PG_GEN ? A_P_GEN : A_P_PRIVACIDADE;
      irPara(PG_PERFIL);
      montar();
      for (int i = 0; i < nL; ++i) if (linhas[i].acao == acao) foco = i;
      return;
    }
    if (pagina == PG_CARTAO) {
      peVoltarCartao();
      return;
    }
    aberto = 0;
    return;
  }
  if (k == SDLK_UP) {
    int ant = proxFocavel(foco - 1, -1);
    if (ant >= 0) moverFoco(-1);
    else if (!peSubpagina()) { naBarraAbas = 1; confirmando = -1; }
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
  if ((op == A_PESSOA && voltaPara < 0) || (op == A_PESSOA + 1000 && pagina != PG_CARTAO)) return;
  if (op == A_BUSCAR || op == A_GOSTO || op == A_COMUNIDADE) {
    int origem = op == A_BUSCAR ? 1 : op == A_GOSTO ? 2 : 3;
    if (peAdiada >= 0 || listaOrigem != origem) return;
    // A resposta pode chegar com o teclado ou outra aba em primeiro plano.
    // Fechar a espera sem roubar o foco é o que permite voltar à busca.
    listaCarregando = 0;
    listaErro = est != REC_SOC_OK;
    if (pagina != PG_LISTA) return;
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
    if (op == A_PEDIR || op == A_ACEITAR || op == A_RECUSAR) acaoFalhou = 1;
    dizerErro(i18n(textoEstado(est)), agora);
    return;
  }
  switch (op) {
    case A_MAIS:
      // Fica onde esta: o foco ja estava em "Ver mais", que agora e a primeira
      // pessoa nova (ou a ultima, se nao veio ninguem).
      aviso[0] = 0;
      break;
    case A_PESSOA: {
      char id[96];
      aviso[0] = 0;
      if (pagina == voltaPara && foco == focoVolta && focavel(foco) &&
          !strcmp(linhas[foco].p.pub, cartaoPub) && recomenda_cartao_amigo(cartaoPub, id, sizeof id) &&
          peAbrirAmigo(id, cartaoPub)) break;
      irPara(PG_CARTAO);
      break;
    }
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
      if (pagina == PG_PEDIDOS) {
        for (int i = 0; i < nL; ++i) {
          if (linhas[i].tipo != T_PESSOA || strcmp(linhas[i].p.pub, acaoPub)) continue;
          peAceito = linhas[i].p;
          snprintf(peAceito.relacao, sizeof peAceito.relacao, "amigo");
          peIndiceAceito = i;
          snprintf(feitoPub, sizeof feitoPub, "%s", acaoPub);
          feitoAte = agora + PE_FEITO_MS;
          if (i == foco) coluna = 0;
          aviso[0] = 0;
          break;
        }
        if (peIndiceAceito >= 0) break;
      }
      nomeDe(acaoPub, quem, sizeof quem);
      if (quem[0]) snprintf(b, sizeof b, i18n("Você e %s agora são amigos."), quem);
      else snprintf(b, sizeof b, "%s", i18n("Agora vocês são amigos."));
      dizer(b, agora, 4200);
      snprintf(feitoPub, sizeof feitoPub, "%s", acaoPub); feitoAte = agora + PE_FEITO_MS;
      if (pagina == PG_CARTAO) { recomenda_ver_perfil(cartaoPub); opAtual = A_PESSOA + 1000; }
      break;
    case A_RECUSAR:
      dizer(i18n("Pedido recusado. A pessoa não é avisada."), agora, 3800);
      if (pagina == PG_CARTAO) irPara(voltaPara >= 0 ? voltaPara : PG_MENU);
      else coluna = 1;
      break;
    case A_BLOQUEAR:
      dizer(i18n("Pessoa bloqueada."), agora, 3500);
      ultimaBusca[0] = 0;
      irPara(PG_MENU);
      break;
    case A_DESBLOQ:
      dizer(i18n("Pessoa desbloqueada."), agora, 3000);
      if (recomenda_listar_bloqueados()) opAtual = A_BLOQUEADOS;
      break;
    default: break;
  }
  if (op == A_PEDIR || op == A_ACEITAR || op == A_RECUSAR) { acaoPub[0] = 0; acaoFalhou = 0; }
}

// A posicao de cada linha e a rolagem que deixa a focada inteira na janela.
static float alturaLinha(const Linha *l) {
  if (l->acao == A_DESBLOQ) return PE_H_PESSOA;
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
    y += alturaLinha(&linhas[i]) + (linhas[i].tipo == T_BUSCA ? NV_SP_FLOW00_INSET : PE_GAP);
  }
  conteudoH = nL ? y - (linhas[nL - 1].tipo == T_BUSCA ? NV_SP_FLOW00_INSET : PE_GAP) : 0.0f;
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
  if (aberto && rascVivo && rascIdentidade != perfis_identidade_geracao()) pessoas_fechar_imediato();
  quadroAgora = agora;
  if (confirmando >= 0 && pagina != PG_PRIVACIDADE && (Sint32)(agora - peConfirmacaoAte) >= 0)
    confirmando = -1;
  if (!aberto && anim < 0.002f) { anim = 0.0f; return; }
  anim = ajustes_animacoes_reduzidas()
           ? (aberto ? 1.0f : 0.0f)
           : mov_mola_assenta(&formaV, anim, aberto ? 1.0f : 0.0f, dt, MOV_MODAL_W, MOV_MODAL_Z);
  entradaItens += dt;
  anim_borda_passo(&peBordaX, dt, ajustes_animacoes_reduzidas());
  anim_borda_passo(&peBordaY, dt, ajustes_animacoes_reduzidas());
  anim_borda_passo(&peBordaAba, dt, ajustes_animacoes_reduzidas());
  teclado_atualizar(dt, agora);
  for (i = 0; i < PE_MAXL; i++) {
    float alvo = aberto && !naBarraAbas && foco == i ? 1.0f : 0.0f;
    float alvoC = alvo > 0.5f && coluna == 1 && temColunaAcao(i) ? 1.0f : 0.0f;
    focoAnim[i] = ajustes_animacoes_reduzidas() ? alvo : anim_mola(focoAnim[i], alvo, dt, NV_MOLA_FOCO);
    colAnim[i] = ajustes_animacoes_reduzidas() ? alvoC : anim_mola(colAnim[i], alvoC, dt, NV_MOLA_FOCO);
  }
  abaAtiva = abaSincronizada();
  if (peAbas.para != (float)abaAtiva)
    f07_seg_ir(&peAbas, (float)abaAtiva, ajustes_animacoes_reduzidas());
  peIdade += f07_dt(dt) * 1000;
  f07_seg_passo(&peAbas, dt);
  if (peAbas.red) peAbas.atual = peAbas.para;
  if (!peAbas.ativo) peSaida.vista.it = NULL;
  if (peDescer && (!peAbas.ativo || peIdade >= F07_T1_ABRE_MS * .5f)) {
    peDescer = 0;
    naBarraAbas = 0;
  }
  abaPos = peAbas.atual;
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
      } else if (alvo == A_CODIGO) {
        peCodigo[0] = 0;
        while (*t) peDigitar(*t++);
      } else if (alvo == A_P_APELIDO || alvo == A_P_PESQ) {
        char apelido[sizeof rasc.apelido];
        snprintf(apelido, sizeof apelido, "%s", t);
        for (char *w = apelido; *w; w++) if (*w == '-') *w = ' ';
        if (strlen(apelido) < 2) {
          dizerErro(i18n("O apelido precisa de 2 letras ou mais."), agora);
        } else {
          snprintf(rasc.apelido, sizeof rasc.apelido, "%s", apelido);
          // Só o interruptor autorizou publicar um perfil que estava privado.
          if (alvo == A_P_PESQ) pessoas_definir_pesquisavel(1);
          else aplicarRascunho();
        }
      } else if (alvo == A_P_BIO) {
        snprintf(rasc.bio, sizeof rasc.bio, "%s", t);
        { char *w = rasc.bio; for (; *w; w++) if (*w == '-') *w = ' '; }
        aplicarRascunho();
      }
    }
  }

  peResultadoCodigo(agora);
  est = recomenda_soc_estado();
  if (est != REC_SOC_NADA && est != REC_SOC_INDO) {
    if (opAtual) concluiu(est, agora);
    else if (est == REC_SOC_CURTA) dizerErro(i18n(textoEstado(est)), agora);
    recomenda_soc_limpar();
    if (!opAtual && peAdiada >= 0) {
      int nova = peAdiada;
      peAdiada = -1;
      if (abaAtiva == nova) {
        if (nova == ABA_PEDIDOS || nova == ABA_BLOQ) trocarAba(nova, agora);
        else pedirLista(listaOrigem, agora);
      }
    }
  }
  if (avisoAte && (Sint32)(agora - avisoAte) >= 0) { aviso[0] = 0; avisoAte = 0; avisoErro = 0; }
  // S-34 não pode trocar Bloquear pelo pedido seguinte sob o foco.
  if (coluna && !naBarraAbas && focavel(foco) && peFeito(&linhas[foco].p))
    feitoAte = agora + PE_FEITO_MS;
  if (feitoPub[0] && (Sint32)(agora - feitoAte) >= 0) {
    if (peIndiceAceito >= 0 && foco > peIndiceAceito) --foco;
    peIndiceAceito = -1;
    feitoPub[0] = 0;
  }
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
static void desenhaInterruptor(float x, float y, float lig, float a) {
  GfxRect t = { x, y, PE_SW_W, PE_SW_H };
  // `lig` anda de 0 a 1 quando o ajuste vira: a bola corre no trilho e a cor funde.
  float bola = PE_SW_H - 8.0f, bx = x + 4.0f + (PE_SW_W - bola - 8.0f) * lig, ar, ag, ab, k = 0.97f;
  if (lig < 1.0f) gfx_cor(t, 0.5f, 1, 1, 1, 0.18f * (1.0f - lig) * a);
  if (lig > 0.0f) { k += (ajustes_acento_tinta(&ar, &ag, &ab) - k) * lig; gfx_cor(t, 0.5f, ar, ag, ab, lig * a); }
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

// S-06, S-08..12 e S-34. O mesmo recuo determina desenho, recorte e clique.
#define NV_PE_INICIAL_D      160.f
#define NV_PE_PREV_TIT       465.f
#define NV_PE_PREV_SUB       513.f
#define NV_PE_PREV_LINHA      45.f
#define NV_PE_PREV_FIM       335.f
#define NV_PE_PREV_POSTER_W  120.f
#define NV_PE_PREV_POSTER_H  180.f
#define NV_PE_ICON_TX         42.f
#define NV_PE_LINHA_TIT       11.f
#define NV_PE_LINHA_SUB       15.f
#define NV_PE_BUSCA_TX        62.f
#define NV_PE_COD_LEGENDA_Y  250.f
#define NV_PE_COD_Y          276.f
#define NV_PE_COD_W           88.f
#define NV_PE_COD_TECLAS_Y   420.f
#define NV_PE_COD_TECLA_D     96.f
#define NV_PE_COD_PROPRIO_X 1100.f

static int coletarPosteresPrevia(const RecPessoa *p, char urls[][NV_ARTE_URL_MAX], int max);

static void pePlaca(GfxRect r, float raio, unsigned vidro, unsigned solido, float a) {
  unsigned cor = peMaterial(vidro, solido);
  gfx_cor(r, raio, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}

static float peRotulo(TxtEstilo estilo, const char *s, float x, float cy, float largura, unsigned cor, float a) {
  if (!s || !*s || largura <= 0) return 0;
  TxtLinha t = txt_linha_corta_bruta(estilo, s, GFX_TOK_BYTES(cor), 255, largura);
  txt_desenhar_alpha(t, x, cy - t.h * .5f, GFX_TOK_A(cor) * a);
  return t.w;
}

static void peFundoLinha(float x, float y, float h, float a) {
  if (a <= .001f) return;
  GfxRect r = retLinha(x, y, h);
  pePlaca(r, NV_R_TILE / h, NV_C_GLASS_ROW_FOCUS, NV_C_SOLID_ROW_FOCUS, a);
  if (ajustes_vidro()) {
    GfxRecorteAnt ant = gfx_recorte_dentro(r.x, r.y, r.w, NV_BORDER_FLOW00_FIELD);
    gfx_anel(r, NV_R_TILE / h, NV_BORDER_FLOW00_HAIRLINE, GFX_TOK_RGB(NV_C_STROKE_SOFT),
             GFX_TOK_A(NV_C_STROKE_SOFT) * a);
    gfx_recorte_voltar(ant);
  }
}

int pessoas_poster(GfxRect r, const char *url, float raio, float a) {
  GLuint t = url && *url ? tex_obter_larg(url, r.w) : 0;
  if (!t) {
    pePlaca(r, raio / r.h, NV_C_GLASS_CHIP, NV_C_SOLID_CHIP, a);
    return 0;
  }
  gfx_tex_aspect_atual = tex_aspecto(url);
  gfx_rect(r, t, GFX_ARTE_M6, 0, 0, 0, raio / r.h, 1, 1, 1, a);
  gfx_tex_aspect_atual = 0;
  return 1;
}

static float peAcao(const PeVista *v, int i, int c, const char *s, const char *ic, float direita, float cy, float f, float a) {
  float h = NV_PESSOAS_CONTROLE_H;
  float w = fminf(PE_INTERNO * .4f, pessoas_botao_largura(s, ic, f));
  GfxRect r = {direita - w, cy - h * .5f, w, h};
  if (pnRegistrar) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, pnTopo, pnBase, ponteiroLinha, NULL, i, c);
  // Botao de linha de lista: cresce no lugar, sem chegar de lado.
  GfxTransforma t = gfx_item_ini(r, peEscala(v, &peDonoAcao, i * 3 + c,
    v->linha == i && (c ? v->coluna == c : v->confirmacao == i), NV_FOCUS_SCALE));
  pessoas_botao(r, s, ic, f, a);
  gfx_transforma_por(t);
  return r.x - NV_SP_BUTTONS;
}

static float peAcoes(const PeVista *v, int i, float direita, float cy, Uint32 agora, float a) {
  const RecPessoa *p = &v->it[i].p;
  int acao = acaoDaPessoa(p);
  int minha = acaoPub[0] && !strcmp(acaoPub, p->pub);
  int feito = feitoPub[0] && !strcmp(feitoPub, p->pub);
  if (minha && (opAtual == A_ACEITAR || opAtual == A_PEDIR || opAtual == A_RECUSAR)) {
    const char *rot = opAtual == A_ACEITAR ? i18n("Aceitando…") :
                      opAtual == A_RECUSAR ? i18n("Aguarde…") : i18n("Enviando…");
    float w = pessoas_botao_largura(rot, "aj_loader", 0);
    GfxRect r = {direita - w, cy - NV_PESSOAS_CONTROLE_H * .5f, w, NV_PESSOAS_CONTROLE_H};
    pePlaca(r, .5f, NV_C_GLASS_CHIP, NV_C_SOLID_CHIP, a);
    plrui_anel(r.x + NV_SP_COLUMNS, cy, NV_SP_BLOCKS, 1, agora, a);
    peRotulo(NV_PE_FONTE(BODY_L), rot, r.x + r.h, cy, w - r.h, NV_C_GLASS_FG_88, a);
    return r.x - NV_SP_BUTTONS;
  }
  int recente = acao == A_BLOQUEAR && v->pg == PG_PEDIDOS && feito;
  if (acao == A_BLOQUEAR && (!recente || (v->linha == i && v->coluna))) {
    int confirmar = v->confirmacao == i;
    const char *rot = confirmar ? i18n("Bloquear? OK confirma") : i18n("Bloquear");
    direita = peAcao(v, i, 1, rot, confirmar ? NULL : "aj_shield", direita, cy, v->c[i], a);
    if (recente || confirmar) return direita;
  }
  if (acao == A_NADA || acao == A_BLOQUEAR) {
    int amigo = !strcmp(p->relacao, "amigo");
    const char *rot = amigo ? i18n("Amigos") : i18n("Pedido enviado");
    float x = direita - txt_largura(NV_PE_FONTE(BODY_L), rot), d = NV_TXT_BODY_L_SIZE;
    unsigned tok = amigo || feito ? NV_C_GREEN : NV_C_GLASS_FG_66;
    peRotulo(NV_PE_FONTE(BODY_L), rot, x, cy, direita - x, NV_C_GLASS_FG, a);
    x -= NV_SP_FLOW00_INSET;
    gfx_icone((GfxRect){x, cy - d * .5f, d, d}, amigo || feito ? "aj_circle-check" : "aj_clock",
              GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
    // O primeiro toque no estado verde só revela o botão de bloqueio.
    if (pnRegistrar && recente) {
      float h = NV_PESSOAS_CONTROLE_H;
      ponteiro_alvo_faixa(x, cy - h * .5f, direita - x, h, pnTopo, pnBase,
                          ponteiroLinha, ponteiroLinha, i, 1);
    }
    return x - NV_SP_BUTTONS;
  }
  if (acao == A_ACEITAR) {
    direita = peAcao(v, i, 2, i18n("Recusar"), NULL, direita, cy, peVivo(v, &confirmando, i, v->coluna == 2 && v->linha == i), a);
  } else {
    if (v->aba == ABA_GOSTO && v->c[i] < 1.f) {
      char urls[3][NV_ARTE_URL_MAX];
      int n = coletarPosteresPrevia(p, urls, 3);
      if (n) {
        float x = direita - NV_SP_TV_SAFE - (n - 1) * NV_SP_FLOW00_INSET;
        for (int j = 0; j < n; ++j)
          pessoas_poster((GfxRect){x + j * NV_SP_FLOW00_INSET, cy - PE_H_NAV * .5f,
                             NV_SP_TV_SAFE, PE_H_NAV}, urls[j], NV_R_COMPACT, a * (1 - v->c[i]));
        // Um toque na pilha só revela Adicionar. Registrar a ativação
        // explícita impede que o ponteiro sintetize um OK no botão oculto.
        if (pnRegistrar) ponteiro_alvo_faixa(x, cy - PE_H_NAV * .5f, direita - x, PE_H_NAV,
                                           pnTopo, pnBase, ponteiroLinha, ponteiroLinha, i, 1);
        if (v->c[i] < .01f) return x - NV_SP_BUTTONS;
        a *= v->c[i];
      }
    }
    if (!minha && !feito) {
      if (v->f[i] < .01f) return direita;
      a *= v->f[i];   // o botao acende com a linha
    }
  }
  int repetir = minha && acaoFalhou && acao != A_ACEITAR;
  const char *s = repetir ? i18n("Tentar de novo") : acao == A_ACEITAR ? i18n("Aceitar") : i18n("Adicionar");
  const char *ic = repetir ? "aj_rotate-cw" : acao == A_ACEITAR ? "aj_check" : "aj_user-plus";
  return peAcao(v, i, 1, s, ic, direita, cy, v->c[i], a);
}

static void peIdentidade(const PeVista *v, const RecPessoa *p, char *nome, size_t nt, char *sub, size_t st) {
  char linha2[96], ctx[384];
  rec_identidade(p->nome, p->apelido, nome, nt, linha2, sizeof linha2);
  contexto(ctx, sizeof ctx, p);
  if (v->aba == ABA_GOSTO && p->emComum > 0 && p->motivoGeneros) {
    char generos[256];
    peGeneros(generos, sizeof generos, p->motivoGeneros, NULL);
    peAnexar(ctx, sizeof ctx, generos);
  }
  sub[0] = 0;
  if (v->aba == ABA_BUSCA && p->apelido[0] && p->nome[0])
    snprintf(sub, st, "@%s", p->apelido);
  else if (!ctx[0] || v->aba == ABA_BUSCA) snprintf(sub, st, "%s", linha2);
  peAnexar(sub, st, ctx);
}

static void desenhaPessoa(const PeVista *v, float x, float y, int i, Uint32 agora, float a) {
  const Linha *l = &v->it[i];
  const RecPessoa *p = &l->p;
  float f = v->f[i], cy = y + PE_H_PESSOA * .5f;
  peFundoLinha(x, y, PE_H_PESSOA, f * a * (1 - peVivo(v, &coluna, i, v->coluna && v->linha == i && acaoDaPessoa(p) != A_NADA)));
  char nome[96], sub[512];
  peIdentidade(v, p, nome, sizeof nome, sub, sizeof sub);
  if (l->dica[0]) peAnexar(sub, sizeof sub, l->dica);
  if (peFeito(p)) snprintf(sub, sizeof sub, i18n("Você e %s agora são amigos."), nome);
  pessoas_avatar((GfxRect){x, cy - PE_AV * .5f, PE_AV, PE_AV}, p->avatar, nome,
                  peCor(p->pub), NV_PE_FONTE(BODY_L), a);
  float tx = x + PE_AV + NV_SP_ITEMS;
  float fim = peAcoes(v, i, x + PE_INTERNO, cy, agora, a) - NV_SP_BUTTONS;
  float sw = rec_selo_pessoa_largura(p->selo);
  float ty = cy - (sub[0] ? NV_PE_LINHA_TIT : 0);
  float nw = peRotulo(NV_PE_FONTE(BODY_L), nome, tx, ty, fim - tx - sw - NV_SP_BUTTONS,
                      NV_C_GLASS_FG, a * (.88f + (peFeito(p) ? 0.f : .12f * f)));
  if (sw > 0) rec_selo_pessoa(tx + nw + NV_SP_BUTTONS, ty - BADGE_H * .5f, p->selo, a);
  peRotulo(NV_PE_FONTE(CAPTION), sub, tx, cy + NV_PE_LINHA_SUB, fim - tx, NV_C_GLASS_FG_66, a);
}

static void desenhaNav(const PeVista *v, float x, float y, int i, float a) {
  const Linha *l = &v->it[i];
  int bloqueio = l->acao == A_DESBLOQ;
  float f = v->f[i], h = bloqueio ? PE_H_PESSOA : PE_H_NAV;
  float cy = y + h * .5f, tx = x, fim = x + PE_INTERNO;
  peFundoLinha(x, y, h, f * a);
  if (bloqueio) {
    pessoas_avatar((GfxRect){x, cy - PE_AV * .5f, PE_AV, PE_AV}, NULL, "X",
                    NV_C_ADDON_SLATE, NV_PE_FONTE(BODY_L), a);
    tx += PE_AV + NV_SP_ITEMS;
    fim = peAcao(v, i, 0, i18n("Desbloquear"), NULL, fim, cy, peVivo(v, &confirmando, i, v->confirmacao == i && v->linha == i), a);
  } else if (l->icone || l->acao == A_P_APELIDO) {
    float d = NV_SP_BLOCKS;
    if (l->acao == A_P_APELIDO) peRotulo(TXT_PAPEL_SECTION, "@", x, cy, NV_PE_ICON_TX, NV_C_GLASS_FG, a);
    else gfx_icone((GfxRect){x, cy - d * .5f, d, d}, l->icone, GFX_TOK_RGB(NV_C_GLASS_FG), a);
    tx += NV_PE_ICON_TX;
  }
  if (l->sw >= 0) {
    desenhaInterruptor(fim - PE_SW_W, cy - PE_SW_H * .5f, peVivo(v, &peDonoSw[v->pg], i, l->sw), a);
    fim -= PE_SW_W + NV_SP_ITEMS;
  } else if (l->acao == A_P_APELIDO || l->acao == A_P_GEN) {
    char texto[72];
    if (l->acao == A_P_GEN) snprintf(texto, sizeof texto, i18n("%d selecionados"), l->n);
    else snprintf(texto, sizeof texto, "%s", i18n("Editar"));
    float w = txt_largura(NV_PE_FONTE(CAPTION), texto);
    fim -= w;
    peRotulo(NV_PE_FONTE(CAPTION), texto, fim, cy, w, NV_C_GLASS_FG_66, a);
    fim -= NV_SP_ITEMS;
  }
  peRotulo(NV_PE_FONTE(BODY_L), bloqueio ? l->rot : i18n(l->rot), tx,
           cy - (l->sub[0] ? NV_PE_LINHA_TIT : 0), fim - tx, l->perigo ? NV_C_CORAL : NV_C_GLASS_FG,
           a * (.88f + .12f * f));
  peRotulo(NV_PE_FONTE(CAPTION), l->sub, tx, cy + NV_PE_LINHA_SUB, fim - tx, NV_C_GLASS_FG_66, a);
}

static void desenhaBusca(const PeVista *v, float x, float y, int i, float a) {
  const char *term = v->it[i].rot;
  float f = v->f[i], cy = y + PE_H_BUSCA * .5f;
  GfxRect r = {x, y, PE_BUSCA_W, PE_H_BUSCA};
  pePlaca(r, .5f, NV_C_GLASS_CHIP, NV_C_SOLID_CHIP, a);
  // O campo em foco acende a placa e o texto; o aro so com o contorno ligado.
  if (f > .001f) {
    pePlaca(r, .5f, NV_C_GLASS_ROW_FOCUS, NV_C_SOLID_ROW_FOCUS, f * a);
    if (ajustes_vidro_contorno()) gfx_anel(r, .5f, NV_FOCUS_RING_W, GFX_TOK_RGB(NV_C_GLASS_FG), f * a);
  }
  float claro = 1.f + f * (1.f / GFX_TOK_A(NV_C_GLASS_FG_66) - 1.f);
  gfx_icone((GfxRect){x + NV_SP_BLOCKS, cy - NV_SP_BUTTONS, NV_SP_BLOCKS, NV_SP_BLOCKS},
            "aj_search", GFX_TOK_RGB(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG_66) * claro * a);
  float tx = x + NV_PE_BUSCA_TX;
  float w = peRotulo(NV_PE_FONTE(BODY_L), *term ? term : i18n("Buscar por apelido ou código de 6 letras"),
                     tx, cy, PE_BUSCA_W - NV_PE_BUSCA_TX - NV_SP_COLUMNS,
                     *term ? NV_C_GLASS_FG : NV_C_GLASS_FG_66, *term ? a : a * claro);
  if (*term) {
    float cr, cg, cb;
    ajustes_acento(&cr, &cg, &cb);
    gfx_cor((GfxRect){tx + w + NV_SP_ITEMS, cy - NV_SP_FLOW00_HINT, NV_BORDER_FLOW00_FIELD,
                       NV_SP_FLOW00_ROW}, NV_BORDER_FLOW00_FIELD * .5f / NV_SP_FLOW00_ROW, cr, cg, cb, a);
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
    case PG_PRIVACIDADE: return "Privacidade";
    case PG_ALCANCE: return "Quem vê sua atividade no feed?";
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
    if ((opAtual || peVinculando) && !avisoErro) { plrui_anel(x + 11.0f, y + 14.0f, 28.0f, 1, quadroAgora, a); ic = NULL; }
    if (ic) gfx_icone((GfxRect){ x, y + 3.0f, 22.0f, 22.0f }, ic, ar, ag, ab, a);
    txt_desenhar_alpha(txtI(TXT_ILHA_SUB, aviso, PE_INTERNO - 34.0f), x + 34.0f, y + 2.0f, a * 0.9f);
  }
}

static const RecPessoa *pessoaPrevia(const PeVista *v, RecPessoa *buf) {
  int i;
  if (v->pg == PG_CARTAO && recomenda_cartao(buf)) return buf;
  if (v->linha >= 0 && v->linha < v->n && v->it[v->linha].tipo == T_PESSOA) return &v->it[v->linha].p;
  for (i = 0; i < v->n; i++)
    if (v->it[i].tipo == T_PESSOA) return &v->it[i].p;
  return NULL;
}

// Só IDs inteiros e explícitos. Um nome igual, um prefixo de handle ou o
// próximo item do feed não provam que o cartaz pertence à pessoa na linha.
static int peMesmoPerfil(const char *id, const char *pub) {
  return id && pub && *pub && (!strcmp(id, pub) || (!strncmp(id, "pub:", 4) && !strcmp(id + 4, pub)));
}

static int coletarPosteresPrevia(const RecPessoa *p, char urls[][NV_ARTE_URL_MAX], int max) {
  if (!p || !p->pub[0]) return 0;
  int n = 0, nf = recomenda_feed_n(), nr = recomenda_n();
  for (int i = 0; i < nf + nr && n < max; ++i) {
    RecEvento ev;
    RecItem it;
    const char *poster;
    if (i < nf) {
      if (!recomenda_feed_item(i, &ev) || !peMesmoPerfil(ev.pessoa, p->pub)) continue;
      poster = ev.poster;
    } else {
      if (!recomenda_item(i - nf, &it) || !peMesmoPerfil(it.de, p->pub)) continue;
      poster = it.poster;
    }
    if (!*poster) continue;
    int j = 0;
    while (j < n && strcmp(urls[j], poster)) ++j;
    if (j == n) snprintf(urls[n++], NV_ARTE_URL_MAX, "%s", poster);
  }
  return n;
}

// A prévia mede as linhas efetivamente disponíveis. A ausência de
// compartilhamento não abre espaço para conteúdo de outras pessoas.
static void desenhaPrevia(const PeVista *vista, float a) {
  // A ficha espera o foco parar: a antiga sai em 80 ms, a nova chega subindo na
  // mola do texto e a placa cresce ou encolhe em um movimento so, na mola da
  // folha. Correndo a lista ela fica fora.
  static struct { int pg, aba, linha, alvo; float ent, entV, dy, parado, alt, altV; unsigned q; } pv;
  PeVista copia = *vista, *v = &copia;
  int viva = v->it == linhas;
  if (viva && (anim_politica_reduzida || anim_dt_quadro <= 0 || anim_quadro_id - pv.q > FOCO_VIVO_VAO ||
               pv.pg != v->pg || pv.aba != v->aba)) {
    pv.pg = v->pg; pv.aba = v->aba; pv.linha = pv.alvo = v->linha; pv.ent = 1; pv.alt = pv.dy = pv.entV = pv.altV = 0;
  } else if (viva && pv.q != anim_quadro_id) {
    float ms = anim_dt_quadro * 1000;
    if (v->linha != pv.alvo) { pv.alvo = v->linha; pv.parado = 0; }
    pv.parado += ms;
    if (pv.linha == pv.alvo) {
      pv.ent = mov_mola_assenta(&pv.entV, pv.ent, 1, anim_dt_quadro, MOV_TEXTO);
      pv.dy = fminf(pv.dy, cbTrocaDy(pv.ent));
    } else { pv.ent = fmaxf(0, pv.ent - ms / CB_TROCA_SAI_MS); pv.entV = 0; }
    if (pv.ent <= 0 && pv.parado >= 90) { pv.linha = pv.alvo; pv.dy = NV_MOTION_TEXT_DY; }
  }
  if (viva) { pv.q = anim_quadro_id; v->linha = pv.linha; }
  RecPessoa buf;
  char nome[160], sub[512], extra[384] = "", urls[3][NV_ARTE_URL_MAX];
  int n = 0;
  const char *avatar = NULL, *inicial = nome;
  unsigned cor;
  if (v->pg == PG_PERFIL || v->pg == PG_PRIVACIDADE || v->pg == PG_GEN || v->pg == PG_ALCANCE) {
    const ContaPerfil *eu = perfis_item_ativo();
    inicial = eu && eu->nome[0] ? eu->nome : rasc.apelido;
    avatar = eu && rasc.foto ? eu->avatarUrl : NULL;
    cor = NV_C_PROFILE_1;
    if (rasc.publicado && rasc.apelido[0])
      snprintf(nome, sizeof nome, i18n("Como te encontram: @%s"), rasc.apelido);
    else snprintf(nome, sizeof nome, "%s", i18n("Meu perfil"));
    snprintf(sub, sizeof sub, "%s", rasc.publicado ? i18n("Pessoas acham você pelo apelido") :
             i18n("Ninguém te acha pelo apelido."));
    peGeneros(extra, sizeof extra, rasc.generos, rascOrdem);
  } else if (v->pg == PG_BLOQ) {
    if (v->linha < 0 || v->linha >= v->n || v->it[v->linha].acao != A_DESBLOQ) return;
    inicial = "X";
    cor = NV_C_ADDON_SLATE;
    snprintf(nome, sizeof nome, "%s", v->it[v->linha].rot);
    snprintf(sub, sizeof sub, "%s", i18n("Não pode te ver nem te encontrar na busca"));
  } else {
    const RecPessoa *p = pessoaPrevia(v, &buf);
    if (!p) return;
    peIdentidade(v, p, nome, sizeof nome, sub, sizeof sub);
    avatar = p->avatar;
    cor = peCor(p->pub);
    if (v->aba == ABA_BUSCA && p->motivoGeneros) {
      char gs[256];
      peGeneros(gs, sizeof gs, p->motivoGeneros, NULL);
      snprintf(extra, sizeof extra, i18n("Também gosta de %s"), gs);
    } else if (p->bio[0] && !strstr(sub, p->bio)) snprintf(extra, sizeof extra, "%s", p->bio);
    n = coletarPosteresPrevia(p, urls, 3);
  }
  float x = PE_PREV_X + PE_PREV_PAD, w = PE_PREV_W - PE_PREV_PAD * 2;
  float h = NV_PE_PREV_FIM + (*extra ? NV_PE_PREV_LINHA : 0);
  if (n) h += NV_PE_PREV_POSTER_H + NV_SP_ITEMS;
  float hp = h;
  if (viva) {
    if (pv.alt <= 0) pv.alt = h;
    else pv.alt = mov_mola_assenta(&pv.altV, pv.alt, h, anim_dt_quadro, MOV_FOLHA);
    hp = pv.alt;
  }
  pePlaca((GfxRect){PE_PREV_X, PE_PREV_Y, PE_PREV_W, hp}, NV_R_ISLAND / hp,
          NV_C_GLASS_INFO, NV_C_SOLID_INFO, a);
  float dy = viva ? pv.dy : 0;
  if (viva) a *= anim_clamp(pv.ent, 0, 1);
  GfxRect r = {x, PE_PREV_Y + PE_PREV_PAD + dy, NV_PE_INICIAL_D, NV_PE_INICIAL_D};
  pessoas_avatar(r, avatar, inicial, cor, TXT_PAPEL_FLOW00_INITIAL, a);
  peRotulo(NV_PE_FONTE(TITLE), nome, x, NV_PE_PREV_TIT + dy, w, NV_C_GLASS_FG, a);
  peRotulo(NV_PE_FONTE(BODY), sub, x, NV_PE_PREV_SUB + dy, w, NV_C_GLASS_FG_66, a);
  peRotulo(NV_PE_FONTE(BODY), extra, x, NV_PE_PREV_SUB + NV_PE_PREV_LINHA + dy, w, NV_C_GLASS_FG_66, a);
  for (int i = 0; i < n; ++i) {
    GfxRect p = {x + i * (NV_PE_PREV_POSTER_W + NV_SP_BUTTONS),
                 PE_PREV_Y + h - PE_PREV_PAD - NV_PE_PREV_POSTER_H + dy, NV_PE_PREV_POSTER_W, NV_PE_PREV_POSTER_H};
    pessoas_poster(p, urls[i], NV_R_COMPACT, a);
  }
}

static void desenhaBarraAbas(float a) {
  const char *rotulos[ABA_N] = {
    i18n("Buscar"), i18n("Por código"), i18n("Comunidade"), i18n("Gosto parecido"),
    i18n("Meu perfil"), i18n("Pedidos"), i18n("Bloqueadas")
  };
  int cnt[ABA_N] = {0};
  GfxRect alvos[ABA_N];
  cnt[ABA_PEDIDOS] = recomenda_n_pedidos();
  cnt[ABA_BLOQ] = recomenda_n_bloqueados();
  pessoas_abas(PE_SAFE_X, PE_ABAS_Y, NV_TELA_W - 2 * PE_SAFE_X, rotulos, cnt,
                ABA_N, abaPos, abaFocoAnim, a, alvos);
  if (pnRegistrar) {
    for (int i = 0; i < ABA_N; ++i)
      ponteiro_alvo(alvos[i].x, PE_ABAS_Y, alvos[i].w, NV_PESSOAS_CONTROLE_H,
                    ponteiroAbaFoco, ponteiroAbaAtivar, i, 0);
  }
}

// Registra o toque no retangulo de repouso e abre a escala do foco (fechar com
// gfx_transforma_por). O campo e o codigo proprio acendem uma placa por baixo do
// conteudo; o aro so com o contorno ligado. As teclas crescem no lugar.
static GfxTransforma peAlvoCodigo(GfxRect r, int tecla, int focado, float max, float a) {
  if (pnRegistrar) ponteiro_alvo(r.x, r.y, r.w, r.h, peFocarCodigo, peAtivarCodigo, tecla, 0);
  float f = foco_vivo(&peTecla, tecla, focado);
  GfxTransforma t = gfx_item_ini(r, foco_vivo_escala(&peTecla, tecla, focado, max));
  if (f > 0 && (tecla == PE_TECLA_CAMPO || tecla == PE_TECLA_PROPRIO)) {
    pePlaca(r, NV_R_TILE / r.h, NV_C_GLASS_ROW_FOCUS, NV_C_SOLID_ROW_FOCUS, f * a);
    if (ajustes_vidro_contorno())
      gfx_anel(r, NV_R_TILE / r.h, NV_FOCUS_RING_W, GFX_TOK_RGB(NV_C_GLASS_FG), f * a);
  }
  return t;
}

static void peDigito(GfxRect r, char c, float tinta, float a) {
  char digito[2] = {c, 0};
  int ink = (int)(255.f * tinta + .5f);
  TxtLinha t = tinta == 1 ? txt_linha_bruta(NV_PE_FONTE(TITLE), digito, GFX_TOK_BYTES(NV_C_GLASS_FG), 255)
                           : txt_linha_bruta(NV_PE_FONTE(TITLE), digito, ink, ink, ink, 255);
  txt_desenhar_alpha(t, r.x + (r.w - t.w) * .5f, r.y + (r.h - t.h) * .5f, a);
}

static void peDesenharCodigo(const PeVista *v, float a) {
  int n = (int)strlen(v->codigo);
  peRotulo(NV_PE_FONTE(CAPTION), i18n("Código de um amigo"), PE_SAFE_X, NV_PE_COD_LEGENDA_Y,
           PE_INTERNO, NV_C_GLASS_FG_66, a);
  float passo = NV_PE_COD_W + NV_SP_BUTTONS;
  GfxRect campo = {PE_SAFE_X, NV_PE_COD_Y, passo * PE_DIGITOS - NV_SP_BUTTONS, PE_H_PESSOA};
  GfxTransforma tr = peAlvoCodigo(campo, PE_TECLA_CAMPO, !naBarraAbas && v->tecla == PE_TECLA_CAMPO, 1, a);
  for (int i = 0; i < PE_DIGITOS; ++i) {
    GfxRect r = {PE_SAFE_X + i * passo, NV_PE_COD_Y, NV_PE_COD_W, PE_H_PESSOA};
    pePlaca(r, NV_R_TILE / r.h, NV_C_GLASS_INFO, NV_C_SOLID_INFO, a);
    if (i < n) peDigito(r, v->codigo[i], 1, a);
  }
  gfx_transforma_por(tr);
  float cr, cg, cb, tinta = ajustes_acento_tinta(&cr, &cg, &cb);
  float d = NV_PE_COD_TECLA_D;
  passo = d + NV_SP_FLOW00_HINT;
  for (int i = 0; i <= PE_TECLA_APAGAR; ++i) {
    if (i == PE_TECLA_OK && n < PE_DIGITOS) continue;
    int focado = !naBarraAbas && v->tecla == i;
    float f = foco_vivo(&peTecla, i, focado);
    GfxRect r = {PE_SAFE_X + (i % 3) * passo, NV_PE_COD_TECLAS_Y + (i / 3) * passo, d, d};
    tr = peAlvoCodigo(r, i, focado, NV_MOTION_FOCUS_CIRCLE, a);
    if (f < 1) pePlaca(r, .5f, NV_C_GLASS_CHIP, NV_C_SOLID_CHIP, a * (1 - f * f));
    if (f > 0) gfx_cor(r, .5f, cr, cg, cb, a * f);
    if (i == PE_TECLA_APAGAR || i == PE_TECLA_OK) {
      float k = 1 + (tinta - 1) * f, l = NV_TXT_TITLE_SIZE;
      GfxRect ic = {r.x + (r.w - l) * .5f, r.y + (r.h - l) * .5f, l, l};
      gfx_icone(ic, i == PE_TECLA_APAGAR ? "aj_delete" : "aj_check", k, k, k, a);
    } else FOCO_PASSOS(p, f)
      peDigito(r, i == PE_TECLA_ZERO ? '0' : (char)('1' + i), p ? tinta : 1, a * focoPassoA(p, f));
    gfx_transforma_por(tr);
  }
  const char *cod = recomenda_meu_codigo();
  char exibido[32];
  if (strlen(cod) == PE_DIGITOS) snprintf(exibido, sizeof exibido, "%.3s %.3s", cod, cod + 3);
  else snprintf(exibido, sizeof exibido, "%s", cod[0] ? cod : i18n("Adicionar por código"));
  peRotulo(NV_PE_FONTE(CAPTION), i18n("Seu código"), NV_PE_COD_PROPRIO_X, NV_PE_COD_Y + NV_SP_FLOW00_CAPTION,
           PE_PREV_W, NV_C_GLASS_FG_66, a);
  float w = fminf((float)txt_largura(NV_PE_HERO, exibido), PE_PREV_W);
  GfxRect proprio = {NV_PE_COD_PROPRIO_X - NV_SP_ITEMS, NV_PE_COD_Y - NV_SP_BUTTONS,
                     w + NV_SP_ITEMS * 2, PE_H_PESSOA};
  tr = peAlvoCodigo(proprio, PE_TECLA_PROPRIO, !naBarraAbas && v->tecla == PE_TECLA_PROPRIO, NV_FOCUS_SCALE, a);
  peRotulo(NV_PE_HERO, exibido, NV_PE_COD_PROPRIO_X, NV_PE_COD_Y + NV_PESSOAS_CONTROLE_H,
           PE_PREV_W, NV_C_GLASS_FG, a);
  gfx_transforma_por(tr);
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
  if (rascVivo && rascIdentidade != perfis_identidade_geracao()) { pessoas_fechar_imediato(); return; }
  quadroAgora = agora;
  ESCALA_SE_COUBER_INI(NV_TELA_W, NV_TELA_H);
  pessoas_desenharCorpo_(agora);
  ESCALA_SE_COUBER_FIM();
}
static void peDesenharVista(const PeVista *v, Uint32 agora, float a, float hx, float ly, float jh) {
  if (a <= .001f) return;
  if (v->pg == PG_MENU && v->aba == ABA_CODIGO) {
    peDesenharCodigo(v, a);
    return;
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
  for (int i = 0; i < v->n; i++) {
    float ry = ly + v->y[i] - v->scroll, h = alturaLinha(&v->it[i]);
    if (ry + h < ly - 8.0f || ry > ly + jh + 8.0f) continue;
    if (pnRegistrar && focavel(i)) {
      GfxRect r = v->it[i].tipo == T_BUSCA
                    ? (GfxRect){ hx, ry, PE_BUSCA_W, h }
                    : retLinha(hx, ry, h);
      ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, pnTopo, pnBase, ponteiroLinha, NULL, i, 0);
    }
    float itemA = peAbas.ativo || ajustes_animacoes_reduzidas() ? 1 : revela_entra(1,
      revela_onda_atraso(0, i), 1 + (Uint32)(entradaItens * 1000));
    ry += (1 - itemA) * 18;
    float salvoA = a; a *= itemA;
    // Linha larga: a luz e dela (peFundoLinha) e ela so afunda no OK. Com o foco
    // num botao da linha, quem afunda e o botao.
    GfxTransforma tr = gfx_item_ini(retLinha(hx, ry, h), v->it[i].acao == A_NADA ? 1.f :
      peEscala(v, &peDonoLinha, i, v->linha == i && !v->coluna, 1.f));
    switch (v->it[i].tipo) {
      case T_PESSOA: desenhaPessoa(v, hx, ry, i, agora, a); break;
      case T_BUSCA:  desenhaBusca(v, hx, ry, i, a); break;
      case T_SECAO:  desenhaSecao(hx, ry, &v->it[i], a); break;
      case T_VAZIO:  desenhaVazio(hx, ry, &v->it[i], a); break;
      case T_ESQ:    desenhaEsq(hx, ry, a); break;
      default:       desenhaNav(v, hx, ry, i, a); break;
    }
    gfx_transforma_por(tr);
    a = salvoA;
  }
  gfx_sem_recorte();

  // Coluna direita: cartao de previa do perfil (704 px em (1120, 232), raio 36, pad 40).
  desenhaPrevia(v, a);

}

static void pessoas_desenharCorpo_(Uint32 agora) {
  float a = anim_suave(anim), cab = 0.0f, jh, hx = PE_SAFE_X, ly;
  RecPessoa c;
  int temC = 0;
  if (anim < 0.01f) return;

  if (pagina == PG_CARTAO) { temC = recomenda_cartao(&c); cab = alturaCab(&c, temC); }
  jh = janelaH(cab);

  f07_social_fundo(a);
  gfx_vidro_cobrir();

  pnRegistrar = aberto && anim > 0.99f && anim < 1.01f && !teclado_aberto();

  // Titulo em (96, 62) + barra segmentada horizontal de 7 abas em (96, 136).
  { const char *tit = peSubpagina() ? tituloDe() : "Adicionar pessoas";
    if (!tit[0]) tit = "Adicionar pessoas";
    txt_desenhar_alpha(txtI(NV_PE_DISPLAY, tit, PE_INTERNO), hx, PE_TIT_Y, a); }

  if (!peSubpagina()) {
    GfxTransforma fora = gfx_transforma_ler();
    if (peBordaAba.x != 0) gfx_transformar_sobre(0, 0, 1, peBordaAba.x, 0);
    desenhaBarraAbas(a);
    gfx_transforma_por(fora);
  } else if (pagina == PG_PRIVACIDADE || pagina == PG_ALCANCE) {
    peRotulo(NV_PE_FONTE(BODY_L), i18n("Atividade para amigos e Recentes têm ajustes próprios."),
             hx, PE_ABAS_Y + NV_PESSOAS_CONTROLE_H * .5f, NV_TELA_W - 2 * PE_SAFE_X, NV_C_GLASS_FG_66, a);
  }

  // Cabecalho do cartao (quando aberto em detalhe)
  ly = PE_CORPO_Y;
  if (pagina == PG_CARTAO && temC) {
    desenhaCabCartao(hx, ly, &c, a);
    ly += cab;
  }

  PeVista atual = peVistaAtual();
  if (peAbas.ativo && peSaida.vista.it && !peSubpagina()) {
    float u = f07_seg_u(&peAbas);
    float dir = atual.aba > peSaida.vista.aba ? 1.f : -1.f;
    float dx = peAbas.red ? 0 : dir * NV_MOTION_SIDE_DX;
    float p = f07_curva_expo(f07_c01(peAbas.ms / F07_T1_ABRE_MS));
    pnRegistrar = 0;
    int origemPrivada = peSaida.vista.aba == ABA_COMUNIDADE || peSaida.vista.aba == ABA_GOSTO;
    if (u < 1 && (!origemPrivada || recomenda_pesquisavel())) {
      gfx_transformar(0, 0, 1, -p * dx, 0);
      peDesenharVista(&peSaida.vista, agora, a * (1 - u), hx, ly, jh);
      gfx_sem_transformar();
    }
    gfx_transformar(0, 0, 1, (1 - p) * dx, 0);
    peDesenharVista(&atual, agora, a * u, hx, ly, jh);
    gfx_sem_transformar();
  } else {
    GfxTransforma fora = gfx_transforma_ler();
    if (peBordaX.x != 0 || peBordaY.x != 0) gfx_transformar_sobre(0, 0, 1, peBordaX.x, peBordaY.x);
    peDesenharVista(&atual, agora, a, hx, ly, jh);
    gfx_transforma_por(fora);
  }
  pnRegistrar = 0;
  desenhaRodape(hx, PE_LIM_Y - PE_RODAPE + 8.0f, a);
  teclado_desenhar(agora);
}
