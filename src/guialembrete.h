// O AVISO DO LEMBRETE DE PROGRAMA, em qualquer tela (home, detalhe, player,
// guia). A lista mora em lembrete.h; aqui ficam o relogio, o cartao e as
// teclas dele.
//
// CARTAO: "<Programa> comeca agora no <Canal>" com Assistir e Dispensar, no
// canto de cima, por cima de tudo. Some sozinho em GLEM_CARTAO_MS. Enquanto
// esta de pe, ESQUERDA/DIREITA/OK/Voltar sao dele — o resto passa.
// JA VENDO O CANAL (tela cheia, faixa ou preview do guia): so um aviso curto,
// sem botoes e sem pegar tecla nenhuma.
//
// RELOGIO: glem_passo confere a lista no maximo uma vez por segundo, sem
// alocar nada.
#ifndef NV_GUIALEMBRETE_H
#define NV_GUIALEMBRETE_H
#include <SDL2/SDL.h>
#include "lembrete.h"

#define GLEM_CARTAO_MS   15000u
#define GLEM_CURTO_MS     4500u
#define GLEM_AUTOTUNE_MS  6000u

void glem_passo(float dt, Uint32 agora);
void glem_abrir_sessao(void);  // descarta avisos e pedidos do perfil anterior
int  glem_evento(const SDL_Event *e);   // 1 = consumiu
void glem_desenhar(Uint32 agora);
int  glem_cartao_aberto(void);
// Aviso curto de uma linha (marcar/cancelar lembrete no guia usa este).
void glem_aviso_curto(const char *texto);
// "Assistir" no cartao: o app consome e toca o canal (id em `id`).
// Lembrete de JOGO (esportes): quem sabe em que canal ele passa. Devolvendo 1
// e o canal, o aviso curto vira o cartao com Assistir. NULL = como sempre foi.
void glem_canal_do_jogo(int (*acha)(const Lembrete *l, char *id, size_t nId, char *nome,
                                    size_t nNome, char *base, size_t nBase));
int  glem_pediu_assistir(char *id, size_t tam, char *nome, size_t tamNome,
                         char *base, size_t tamBase);
// Para a captura (tests/guia_shot): monta o cartao como se o lembrete venceu.
void glem_teste_cartao(const char *titulo, const char *canal, int curto);
// Teste do ponteiro (#99): 0 = Assistir, 1 = Dispensar/Cancelar.
int  glem_teste_foco(void);
// Opcional: troca automatica de canal no inicio do jogo (banner cancelavel).
int  glem_autosintonia_ativa(void);
void glem_definir_autosintonia(int v);
int  glem_autosintonia_contagem(void);
void glem_teste_autosintonia(const char *titulo, const char *canal, const char *canalId, Uint32 agora);

#endif
