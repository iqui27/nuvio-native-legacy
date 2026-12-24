// Trilha 1B (Fluxo 05): verificacao integrada sem janela/GL de:
//  - src/guialembrete.c + src/lembrete.c (E-04 / T10-PAAPc, 6 s, foco seguro,
//    adiamento durante PIN/confirmacao e revalidacao ao liberar e no vencimento);
//  - src/aovivoui.c (D-06 aviso de USB ausente, rotulos OSD, T9 cursor e salto);
//  - src/f05_mov.h (T9, T10 barra/segundos, F05Ilha: molas da folha e 120 ms reduzido).
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "guialembrete.h"
#include "lembrete.h"
#include "aovivo.h"
#include "f05_mov.h"
#include "gfx.h"
#include "text.h"
#include "esportes.h"

// ---- Estado simulado para os dubles de runtime ----------------------------
static int  stAutosintonia = 1;
static int  stReduzido = 0;
static int  stPerfil = 1;
static int  stPlayerAberto = 1;
static int  stPlayerMini = 0;
static char stCanalAtual[80] = "ch-atual";
static int  stJogoDisponivel = 1;
static int  stJogoChamadas = 0;
static char stJogoCanalId[80] = "ch-espn";
static char stJogoCanalNome[120] = "ESPN HD";

// Dubles de persistencia em memoria (lembrete.c)
static char arqNome[4][64], *arqCorpo[4];
static int acharArq(const char *nome, int criar) {
  int i;
  for (i = 0; i < 4; i++) if (arqCorpo[i] && !strcmp(arqNome[i], nome)) return i;
  if (!criar) return -1;
  for (i = 0; i < 4; i++) if (!arqCorpo[i]) { snprintf(arqNome[i], 64, "%s", nome); return i; }
  return -1;
}
int dados_gravar(const char *nome, const char *c) {
  int i = acharArq(nome, 1);
  if (i < 0) return 0;
  free(arqCorpo[i]);
  arqCorpo[i] = strdup(c);
  return 1;
}
char *dados_ler(const char *nome) {
  int i = acharArq(nome, 0);
  return i < 0 ? NULL : strdup(arqCorpo[i]);
}
int dados_apagar(const char *nome) {
  int i = acharArq(nome, 0);
  if (i < 0) return 0;
  free(arqCorpo[i]);
  arqCorpo[i] = NULL;
  return 1;
}

// Dubles minimos de runtime (ajustes, perfis, guia, player, idioma)
const char *i18n(const char *s) { return s ? s : ""; }
int   ajustes_esportes_autosintonia(void) { return stAutosintonia; }
void  ajustes_definir_esportes_autosintonia(int v) { stAutosintonia = v ? 1 : 0; }
int   ajustes_animacoes_reduzidas(void) { return stReduzido; }
int   ajustes_vidro(void) { return 1; }
int   ajustes_relogio_12h(void) { return 0; }
void  ajustes_acento(float *r, float *g, float *b) { *r = 0.85f; *g = 0.25f; *b = 0.71f; }
int   perfis_ativo(void) { return stPerfil; }
const char *guia_canal_grupo_id(const char *id) { return id ? id : ""; }
const char *player_id_canal(void) { return stCanalAtual; }
int   player_aberto(void) { return stPlayerAberto; }
int   player_mini_ativo(void) { return stPlayerMini; }
int   player_visivel(void) { return stPlayerAberto; }
int   plrilha_relogio_no_ar(void) { return 0; }
int   gfx_vidro_sem_aro = 0;

static int resolverCanalJogo(const Lembrete *l, char *id, size_t nId,
                             char *nome, size_t nNome, char *base, size_t nBase) {
  (void)l;
  stJogoChamadas++;
  if (!stJogoDisponivel) return 0;
  snprintf(id, nId, "%s", stJogoCanalId);
  snprintf(nome, nNome, "%s", stJogoCanalNome);
  snprintf(base, nBase, "http://iptv.local/espn");
  return 1;
}

static SDL_Event tecla(Uint32 type, SDL_Keycode sym, int repeat) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = type;
  e.key.keysym.sym = sym;
  e.key.repeat = (Uint8)repeat;
  return e;
}

static int falhas;
#define CONFERE(cond, msg) do { \
  if (cond) printf("  ok  %s\n", msg); \
  else { printf("  FALHOU %s:%d: %s\n", __FILE__, __LINE__, msg); falhas++; } \
} while (0)

static void testar_aovivoui_e_t9(void) {
  AoVivoOsd o;
  char dur[32];
  puts("== D-05 / D-06 / T9 (aovivoui.c + f05_mov.h)");
  memset(&o, 0, sizeof o);
  o.tsUsbEstado = 0;
  CONFERE(!aovivo_usb_aviso(&o)[0], "USB desligado: sem aviso");
  o.tsUsbEstado = 1;
  CONFERE(!aovivo_usb_aviso(&o)[0], "USB pronto: sem aviso");
  o.tsUsbEstado = 2;
  CONFERE(!strcmp(aovivo_usb_aviso(&o), "Conecte um pendrive para pausar."),
          "D-06: USB ausente usa mensagem padronizada");
  o.tsUsbEstado = 3;
  CONFERE(aovivo_usb_aviso(&o)[0] != 0, "USB somente leitura possui aviso");
  o.tsUsbEstado = 4;
  CONFERE(aovivo_usb_aviso(&o)[0] != 0, "USB sem espaco possui aviso");
  o.pausado = 0;
  CONFERE(!strcmp(aovivo_rotulo_osd(&o, AV_B_PAUSA), "Pausar"),
          "OSD tocando: rotulo Pausar");
  o.pausado = 1;
  CONFERE(!strcmp(aovivo_rotulo_osd(&o, AV_B_PAUSA), "Retomar"),
          "OSD pausado: rotulo Retomar");
  CONFERE(!strcmp(aovivo_rotulo_osd(&o, AV_B_VOLTAR30), "Voltar 30 s") &&
          !strcmp(aovivo_rotulo_osd(&o, AV_B_AOVIVO), "Voltar ao vivo") &&
          !strcmp(aovivo_rotulo_osd(&o, AV_B_GUIA), "Guia"),
          "OSD: rotulos T9 e Guia");
  aovivo_formatar_atraso(134, dur, sizeof dur);
  CONFERE(dur[0] != 0, "aovivo_formatar_atraso formata 134 s");
  CONFERE(f05_t9_salto_30s(0, 29) == 0 && f05_t9_salto_30s(0, 30) == 30 &&
          f05_t9_salto_30s(30, 65) == 60 && f05_t9_salto_30s(60, 65) == 60,
          "T9: salto 30 s respeita multiplos dentro do buffer");
  CONFERE(fabs(f05_t9_cursor(1980.0 / 3900.0, 134.0, 3900.0) - (1846.0 / 3900.0)) < 1e-6 &&
          f05_t9_cursor(0.5, 30.0, 0.0) < 0.0 &&
          f05_t9_cursor(0.05, 600.0, 3600.0) == 0.0,
          "T9: cursor real, oculto em duracao invalida e sem atraso negativo");
}

static void testar_e04_foco_e_prazo(void) {
  char id[80], nome[120], base[600];
  SDL_Event ev;
  puts("== E-04 / T10: foco seguro, sem wrap, cancelamento 5999 ms vs 6000 ms");
  stPerfil = 1; stAutosintonia = 1; stPlayerAberto = 1;
  snprintf(stCanalAtual, sizeof stCanalAtual, "ch-atual");
  glem_abrir_sessao();
  glem_definir_autosintonia(1);

  // Abre modo 3 em t=1000: foco inicial seguro = 1 (Ficar neste canal, esquerda).
  glem_teste_autosintonia("Everton x Sevilla FC", "BBC One HD", "ch-bbc", 1000);
  CONFERE(glem_cartao_aberto() && glem_autosintonia_contagem() && glem_teste_foco() == 1,
          "modo 3 inicia com foco seguro 1 (Ficar neste canal)");

  // Esquerda em Ficar (1) nao faz wrap; Direita vai para Assistir agora (0) e nao faz wrap.
  ev = tecla(SDL_KEYDOWN, SDLK_LEFT, 0);
  CONFERE(glem_evento(&ev) == 1 && glem_teste_foco() == 1, "LEFT no extremo esquerdo mantem Ficar (1)");
  ev = tecla(SDL_KEYDOWN, SDLK_RIGHT, 0);
  CONFERE(glem_evento(&ev) == 1 && glem_teste_foco() == 0, "RIGHT move para Assistir agora (0)");
  ev = tecla(SDL_KEYDOWN, SDLK_RIGHT, 0);
  CONFERE(glem_evento(&ev) == 1 && glem_teste_foco() == 0, "RIGHT no extremo direito nao faz wrap");
  ev = tecla(SDL_KEYDOWN, SDLK_LEFT, 0);
  CONFERE(glem_evento(&ev) == 1 && glem_teste_foco() == 1, "LEFT volta para Ficar (1)");

  // Repeticao de tecla em OK ou Back e ignorada e consumida sem fechar.
  ev = tecla(SDL_KEYDOWN, SDLK_RETURN, 1);
  CONFERE(glem_evento(&ev) == 1 && glem_cartao_aberto(), "repeat de OK nao fecha o cartao");
  ev = tecla(SDL_KEYDOWN, SDLK_ESCAPE, 1);
  CONFERE(glem_evento(&ev) == 1 && glem_cartao_aberto(), "repeat de ESC nao fecha o cartao");

  // Em t=1000+5999 ainda nao expirou; cancelar com OK em Ficar zera sintonia e engole KEYUP.
  glem_passo(0.016f, 1000u + 5999u);
  CONFERE(glem_autosintonia_contagem() && !glem_pediu_assistir(id, sizeof id, nome, sizeof nome, base, sizeof base),
          "5999 ms ainda nao dispara sintonia");
  ev = tecla(SDL_KEYDOWN, SDLK_RETURN, 0);
  CONFERE(glem_evento(&ev) == 1 && !glem_cartao_aberto() && !glem_autosintonia_contagem(),
          "OK em Ficar cancela antes dos 6000 ms");
  CONFERE(!glem_pediu_assistir(id, sizeof id, nome, sizeof nome, base, sizeof base),
          "cancelamento produz 0 sintonias");
  ev = tecla(SDL_KEYUP, SDLK_RETURN, 0);
  CONFERE(glem_evento(&ev) == 1, "KEYUP do OK de fechamento e consumido");
  CONFERE(glem_evento(&ev) == 0, "KEYUP seguinte nao e mais engolido");

  // Back tambem cancela e consome KEYUP inteiro.
  glem_teste_autosintonia("Jogo Back", "ESPN", "ch-espn", 20000);
  ev = tecla(SDL_KEYDOWN, SDLK_ESCAPE, 0);
  CONFERE(glem_evento(&ev) == 1 && !glem_cartao_aberto(), "ESC cancela cartao");
  ev = tecla(SDL_KEYUP, SDLK_ESCAPE, 0);
  CONFERE(glem_evento(&ev) == 1 && glem_evento(&ev) == 0, "KEYUP do Back consumido uma unica vez");

  // Expiracao exata em 6000 ms (navegacao nao reinicia prazo): uma unica sintonia.
  glem_teste_autosintonia("Jogo 6s", "BBC One HD", "ch-bbc", 30000);
  ev = tecla(SDL_KEYDOWN, SDLK_RIGHT, 0); glem_evento(&ev);
  ev = tecla(SDL_KEYDOWN, SDLK_LEFT, 0);  glem_evento(&ev);
  glem_passo(0.016f, 30000u + 6000u);
  CONFERE(!glem_cartao_aberto() && !glem_autosintonia_contagem(), "6000 ms encerra contagem");
  CONFERE(glem_pediu_assistir(id, sizeof id, nome, sizeof nome, base, sizeof base) == 1 &&
          !strcmp(id, "ch-bbc") &&
          glem_pediu_assistir(id, sizeof id, nome, sizeof nome, base, sizeof base) == 0,
          "6000 ms dispara exatamente uma sintonia");

  // Assistir agora (RIGHT + OK) antecipa uma unica sintonia.
  glem_teste_autosintonia("Jogo Agora", "TNT", "ch-tnt", 40000);
  ev = tecla(SDL_KEYDOWN, SDLK_RIGHT, 0); glem_evento(&ev);
  ev = tecla(SDL_KEYDOWN, SDLK_RETURN, 0); glem_evento(&ev);
  CONFERE(!glem_cartao_aberto() &&
          glem_pediu_assistir(id, sizeof id, nome, sizeof nome, base, sizeof base) == 1 &&
          !strcmp(id, "ch-tnt") &&
          glem_pediu_assistir(id, sizeof id, nome, sizeof nome, base, sizeof base) == 0,
          "OK em Assistir agora antecipa uma unica sintonia");
  ev = tecla(SDL_KEYUP, SDLK_RETURN, 0); glem_evento(&ev);

  // Aviso informativo curto nao toma o controle.
  glem_aviso_curto("Indisponivel agora");
  CONFERE(!glem_cartao_aberto(), "aviso curto nao abre cartao interativo");
  ev = tecla(SDL_KEYDOWN, SDLK_RETURN, 0);
  CONFERE(glem_evento(&ev) == 0, "aviso curto nao consome OK");
  ev = tecla(SDL_KEYDOWN, SDLK_ESCAPE, 0);
  CONFERE(glem_evento(&ev) == 0, "aviso curto nao consome Back");

  // Modo 1 manual preserva foco 0=Assistir / 1=Dispensar sem wrap.
  glem_teste_cartao("Jornal", "Canal 5", 0);
  CONFERE(glem_cartao_aberto() && glem_teste_foco() == 0, "modo 1 comeca em Assistir (0)");
  ev = tecla(SDL_KEYDOWN, SDLK_LEFT, 0);  glem_evento(&ev);
  CONFERE(glem_teste_foco() == 0, "modo 1 LEFT nao faz wrap");
  ev = tecla(SDL_KEYDOWN, SDLK_RIGHT, 0); glem_evento(&ev);
  CONFERE(glem_teste_foco() == 1, "modo 1 RIGHT vai para Dispensar (1)");
  ev = tecla(SDL_KEYDOWN, SDLK_RIGHT, 0); glem_evento(&ev);
  CONFERE(glem_teste_foco() == 1, "modo 1 RIGHT nao faz wrap");
}

static void testar_adiamento_pin_e_revalidacao(void) {
  char id[80], nome[120], base[600];
  SDL_Event ev;
  time_t agora;
  puts("== E-04 / T10: adiamento durante PIN/confirmacao e revalidacao");
  lembrete_esquecer_todos();
  stPerfil = 1; stAutosintonia = 1; stPlayerAberto = 1; stJogoDisponivel = 1; stJogoChamadas = 0;
  snprintf(stCanalAtual, sizeof stCanalAtual, "ch-atual");
  glem_abrir_sessao();
  glem_canal_do_jogo(resolverCanalJogo);

  // 1) Lembrete que vence ENQUANTO PIN esta ativo: adiado e aberto ao liberar.
  agora = time(NULL);
  lembrete_alternar("sport:ev-pin", "ESPN", "Flamengo x Palmeiras", "sports|soccer",
                    agora - 10, agora + 1800);
  glem_passo(-1.0f, 1000u);   // PIN ativo (dt < 0)
  CONFERE(!glem_cartao_aberto() && !glem_autosintonia_contagem(),
          "lembrete vencido durante PIN fica adiado");
  CONFERE(lembrete_item(0) && !lembrete_item(0)->avisado,
          "lembrete adiado nao e marcado como avisado durante PIN");
  // Libera PIN: deve abrir imediatamente como modo 3 (E-04).
  glem_passo(0.016f, 2000u);
  CONFERE(glem_cartao_aberto() && glem_autosintonia_contagem() && glem_teste_foco() == 1,
          "ao liberar PIN, lembrete valido abre E-04 em foco Ficar");

  // 2) PIN abre no meio da contagem (t = 2000 + 2000 = 4000 ms, restam 4000 ms).
  glem_passo(0.016f, 4000u);
  glem_passo(-1.0f, 4000u);
  CONFERE(!glem_cartao_aberto() && !glem_autosintonia_contagem(),
          "cartao E-04 ativo e suspenso enquanto PIN esta aberto");
  ev = tecla(SDL_KEYDOWN, SDLK_RETURN, 0);
  CONFERE(glem_evento(&ev) == 0, "cartao suspenso por PIN nao rouba teclas");
  // Mesmo passando +12 s sob PIN, nao dispara sintonia.
  glem_passo(-1.0f, 16000u);
  CONFERE(!glem_pediu_assistir(id, sizeof id, nome, sizeof nome, base, sizeof base),
          "nao dispara sintonia enquanto PIN permanece aberto");

  // Libera PIN em t=16000 com evento e canal ainda validos: retoma com ~4000 ms restantes.
  glem_passo(0.016f, 16000u);
  CONFERE(glem_cartao_aberto() && glem_autosintonia_contagem(),
          "ao liberar PIN ainda valido, E-04 retoma contagem");
  glem_passo(0.016f, 16000u + 3900u);
  CONFERE(glem_autosintonia_contagem() &&
          !glem_pediu_assistir(id, sizeof id, nome, sizeof nome, base, sizeof base),
          "antes de esgotar o saldo retomado (~4 s) ainda nao sintoniza");
  glem_passo(0.016f, 16000u + 4000u);
  CONFERE(!glem_cartao_aberto() &&
          glem_pediu_assistir(id, sizeof id, nome, sizeof nome, base, sizeof base) == 1 &&
          !strcmp(id, "ch-espn"),
          "ao completar saldo apos PIN, revalida e sintoniza uma vez");

  // 3) Revalidacao falha se preferencia de autosintonia desligar antes do vencimento.
  glem_teste_autosintonia("Jogo Pref Off", "ESPN", "ch-espn", 50000u);
  glem_definir_autosintonia(0);
  glem_passo(0.016f, 50000u + GLEM_AUTOTUNE_MS);
  CONFERE(!glem_cartao_aberto() &&
          !glem_pediu_assistir(id, sizeof id, nome, sizeof nome, base, sizeof base),
          "desligar autosintonia antes dos 6 s cancela sintonia no vencimento");
  glem_definir_autosintonia(1);

  // 4) Revalidacao falha se o perfil mudar durante adiamento por PIN.
  lembrete_esquecer_todos();
  stPerfil = 1; glem_abrir_sessao();
  lembrete_alternar("sport:ev-perf", "ESPN", "Jogo Perfil", "sports|soccer",
                    agora - 5, agora + 1800);
  glem_passo(0.016f, 60000u);
  CONFERE(glem_autosintonia_contagem(), "E-04 aberto para perfil 1");
  glem_passo(-1.0f, 61000u);
  stPerfil = 2;   // perfil trocou durante PIN/confirmacao
  glem_passo(0.016f, 62000u);
  CONFERE(!glem_cartao_aberto() &&
          !glem_pediu_assistir(id, sizeof id, nome, sizeof nome, base, sizeof base),
          "troca de perfil durante adiamento invalida e cancela E-04");

  // 5) Fonte perdida no vencimento: informa (aviso curto), mantem canal e 0 sintonias.
  lembrete_esquecer_todos();
  stPerfil = 1; stJogoDisponivel = 1; glem_abrir_sessao();
  lembrete_alternar("sport:ev-lost", "ESPN", "Jogo Perdido", "sports|soccer",
                    agora - 5, agora + 1800);
  glem_passo(0.016f, 70000u);
  CONFERE(glem_autosintonia_contagem(), "E-04 aberto com fonte disponivel");
  stJogoDisponivel = 0;   // fonte some antes dos 6 s
  glem_passo(0.016f, 70000u + GLEM_AUTOTUNE_MS);
  CONFERE(!glem_cartao_aberto() &&
          !glem_pediu_assistir(id, sizeof id, nome, sizeof nome, base, sizeof base),
          "fonte perdida no vencimento cancela sintonia sem abrir novo canal");

  // 6) Lembrete que expira (fim <= agora) durante PIN e podado ao liberar e nunca dispara.
  lembrete_esquecer_todos();
  stPerfil = 1; stJogoDisponivel = 1; glem_abrir_sessao();
  lembrete_alternar("sport:ev-exp", "ESPN", "Jogo Acabou", "sports|soccer",
                    agora - 3600, agora - 10);
  glem_passo(-1.0f, 80000u);
  glem_passo(0.016f, 81000u);
  CONFERE(!glem_cartao_aberto() && !glem_autosintonia_contagem() &&
          !glem_pediu_assistir(id, sizeof id, nome, sizeof nome, base, sizeof base),
          "lembrete expirado durante PIN e podado na liberacao sem disparar");
}

static void testar_ilha_t10_curvas(void) {
  F05Ilha il;
  puts("== T10-PAAPc: curvas F05Ilha (molas de abrir e recolher, 120 ms reduzido)");
  memset(&il, 0, sizeof il);
  f05_ilha_iniciar_abrir(&il, 0);
  CONFERE(il.ativa && f05_ilha_caixa_frac(&il) == 0.0 && f05_ilha_conteudo_alfa_atual(&il) == 0.0,
          "abertura normal parte de frac=0 e conteudo=0");
  f05_ilha_avancar(&il, 40.0);
  CONFERE(f05_ilha_caixa_frac(&il) > 0.1 && f05_ilha_conteudo_alfa_atual(&il) == 0.0,
          "ate 40 ms so a caixa expande");
  f05_ilha_avancar(&il, 120.0);   // t = 160 ms
  CONFERE(fabs(f05_ilha_conteudo_alfa_atual(&il) - 0.75) < 1e-6,
          "em 160 ms conteudo tem alfa 0.75 (janela 40-200 ms)");
  { double antes = f05_ilha_caixa_frac(&il);
    f05_ilha_iniciar_fechar(&il, 0);
    CONFERE(fabs(f05_ilha_caixa_frac(&il) - antes) < 1e-9,
            "interromper no meio recolhe do tamanho em que estava"); }
  f05_ilha_avancar(&il, F05_DUR_ILHA_SAIR_MS);
  CONFERE(!il.ativa && f05_ilha_caixa_frac(&il) == 0.0,
          "ao fim do fechamento a ilha desativa");

  // Movimento reduzido: caixa imediata e fade linear de 120 ms.
  f05_ilha_iniciar_abrir(&il, 1);
  CONFERE(f05_ilha_caixa_frac(&il) == 1.0 && f05_ilha_forma_alfa(&il) == 0.0,
          "reduzido posiciona caixa imediatamente com alfa inicial 0");
  f05_ilha_avancar(&il, 60.0);
  CONFERE(fabs(f05_ilha_forma_alfa(&il) - 0.5) < 1e-6 &&
          fabs(f05_ilha_conteudo_alfa_atual(&il) - 0.5) < 1e-6,
          "reduzido atinge alfa 0.5 em 60 ms");
  f05_ilha_avancar(&il, 60.0);
  CONFERE(f05_ilha_forma_alfa(&il) == 1.0 && f05_ilha_conteudo_alfa_atual(&il) == 1.0,
          "reduzido assenta em 120 ms");
}

int main(void) {
  testar_aovivoui_e_t9();
  testar_e04_foco_e_prazo();
  testar_adiamento_pin_e_revalidacao();
  testar_ilha_t10_curvas();
  if (falhas) { printf("f05_1b_liveplayer: %d FALHA(S)\n", falhas); return 1; }
  puts("PASS: f05_1b_liveplayer (T9, D-06 USB, E-04 6s, adiamento PIN e revalidacao).");
  return 0;
}
