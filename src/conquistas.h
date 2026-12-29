// Jornadas e Conquistas do perfil. A busca de elenco pertence a esta tela.
#ifndef NV_CONQUISTAS_H
#define NV_CONQUISTAS_H
#include <SDL2/SDL.h>
#include <stddef.h>
#include "caca.h"
#include "layout.h"
#include "gfx.h"

// ---- A tela.
void conquistas_abrir(void);       // Perfil: retoma a ultima aba.
void conquistas_abrir_do_perfil(void); // Hub Perfil: 1a vez Jornadas, depois preserva segmento.
void conquistas_abrir_grade(void); // Destino explicito Conquistas.
void conquistas_abrir_jornadas(int focoCaca);
void conquistas_abrir_emblema(const char *chave);
int  conquistas_segmento(void);    // 0 = Jornadas, 1 = Conquistas (para testes).
// Os 18 cristais: quantos ja foram ganhos e os tres mais altos (familia e nivel; 0 = sem).
int  conquistas_cristais(int fam[3], int nivel[3]);
void conquistas_abrir_pessoas(void);      // Perfil: "Encontrar uma pessoa".
void conquistas_ocultar(void);
// O cristal de uma familia (CQ_FAM_*) num nivel, para outras telas.
void conquistas_desenhar_cristal(float x, float y, float lado, int fam, int nivel, float a);
int  conquistas_aberto(void);
int  conquistas_editando_pessoa(void);
void conquistas_evento(const SDL_Event *e);
// Tambem anda o relogio do aviso, aberta a tela ou nao.
// 1 na jornada: ela mesma espera o cartaz afundar (e o segurar) antes de agir.
int  conquistas_toque_proprio(void);
void conquistas_atualizar(float dt, Uint32 agora);
// Tela inteira, ou o fim do esmaecer de saida por cima do app.
void conquistas_desenhar(Uint32 agora);

// Consumidos uma vez pelo app ao escolher "Proximo a ver" / cartaz.
int  conquistas_pediu_titulo(char *imdb, size_t tam, CacaFilme *filmeOut);

// Ligacao com a pagina da trilha (trilhas.h). Devolve 1 se a trilha existe
// no catalogo local e a pagina abriu; 0 deixa o botao apagado com "Em breve".
int  conquistas_abrir_trilha(const char *chave);
// Pasta de arte do pacote (main.c passa o dirArte): onde ficam os objetos 3D em art/conquistas.
void conquistas_arte_dir(const char *d);

// ---- O aviso depois dos creditos nao recebe foco.
// Chamar quando o player fecha depois de um titulo visto. Le o estado do
// perfil; sem emblema novo, ou com o aviso desligado em Ajustes, nao faz nada.
void conquistas_aviso_armar(void);
// Encerra o som e restaura o ganho da sessão antes de armar o aviso de saída.
void conquistas_aviso_player_saiu(void);
// Igual, mas SEM a releitura pesada: o gatilho de 95% (app.c) ja a fez numa thread.
void conquistas_aviso_armar_pronto(void);
// Na entrada de Home/Perfil, apresente o que ainda não chegou ao ápice.
void conquistas_aviso_recuperar(void);
void conquistas_aviso_suspender(int oculto);
int  conquistas_aviso_ok_retido(const SDL_Event *e);
int  conquistas_aviso_aberto(void);
int  conquistas_aviso_recente(const char *chave, unsigned janelaMs);
// A-13: so Platina consome o primeiro Back ou OK. As demais teclas
// continuam no player ou na tela de destino.
int  conquistas_aviso_evento(const SDL_Event *e);
void conquistas_aviso_fechar(void);
void conquistas_aviso_desenhar(void);

// ---- Para a captura e os testes.
enum {
  CONQUISTAS_VISTA_HUB = 0,
  CONQUISTAS_VISTA_FAMILIAS,
  CONQUISTAS_VISTA_DETALHE,
  CONQUISTAS_VISTA_JORNADA_DETALHE,
  CONQUISTAS_VISTA_BUSCA
};
enum {
  A_TODAS = 0,
  A_GANHAS,
  A_ANDAMENTO,
  A_PREMIOS,
  A_EXPLORACAO
};
int  conquistas_vista(void);
int  conquistas_foco(void);
const char *conquistas_foco_chave(void);
// Os alvos focaveis do quadro atual (coordenadas de tela). Devolve quantos.
int  conquistas_teste_itens(int *ids, GfxRect *rs, int max);
void conquistas_teste_esquecer(void);

#endif
