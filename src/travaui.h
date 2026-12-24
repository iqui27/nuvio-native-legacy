// TRAVA DE SERIE — as telas (Glass UI, controle remoto). Plano, secao 5.2.
//
//   T1/T7  "Travar série com…" / "Gerenciar trava": um modal so. Pessoas da
//          conta (rosto, onde estao, selo SEM PIN), Modo (Juntos | Separados,
//          com a explicacao), "Pedir PIN para Assistir mesmo assim", a linha de
//          estado viva e os botoes. Abre do cadeado na linha de acoes da pagina
//          da serie e do cartao da trava no Perfil.
//   ESPERA o episodio alem do limite: miniatura borrada, rostos de quem falta,
//          "Esperando Jerry e Sandra", "Assistir mesmo assim" (com o PIN de
//          QUALQUER outro membro que tenha PIN, quando a trava pede).
//   T6     Perfil, pagina 2: "Travas de série", um cartao por trava com
//          rostos, posicoes e a frase; OK gerencia.
//
// O modelo e trava.h; a rede, travarede.h. FIO PRINCIPAL em tudo.
#ifndef NV_TRAVAUI_H
#define NV_TRAVAUI_H
#include <SDL2/SDL.h>
#include "catalogo.h"

// 1 quando ha perfis bastantes na conta (dois ou mais) para travar algo
// e o perfil ativo nao e infantil.
int  travaui_disponivel(void);
// 1 quando o perfil ativo esta numa trava desta serie.
int  travaui_tem_trava(const char *imdb);

// O GATE. (t, e) da serie esta segurado para o perfil ativo? `idxCat` (o
// indice do catalogo, -1 = nao se sabe) da a contagem de episodios por
// temporada. `perfis` (opcional) recebe os profile_index de quem falta; devolve
// 1 segurado, 0 liberado. Ja visto pelo proprio perfil (vistoep) = liberado.
int  travaui_segura(const char *imdb, int idxCat, int t, int e, int *perfis, int *n);
// "Esperando Jerry e Sandra" para a linha do cartao do episodio.
void travaui_esperando(const int *perfis, int n, char *dst, size_t tam);
// Os rostos de `perfis` em fila, discos de `d` com sobreposicao (cartao do
// episodio, cartao do Perfil).
void travaui_rostos(float x, float y, float d, const int *perfis, int n, float a);

// Abre o modal. Com trava desta serie para o perfil ativo, abre em Gerenciar.
int  travaui_abrir(const CatItem *ci, int idxCat);
int  travaui_abrir_gerenciar(const char *id);
// O episodio alem do limite: a folha de espera.
int  travaui_abrir_espera(int idxCat, int t, int e);
// Entrada limpa para episodio explicito (t > 0 && e > 0).
int  travaui_abrir_espera_ep(int idxCat, int t, int e);
// app.c, ANTES de tocar o que a pagina do titulo pediu: se o episodio alvo
// esta segurado, abre a folha de espera e devolve 1 (nao toca).
int  travaui_segurar_detalhe(void);
// Variante para um fluxo que ja tem o episodio T/E alvo (ex.: cena compartilhada).
int  travaui_segurar_detalhe_em(int temporada, int episodio);
// Authorized episode change requested by the player waiting sheet, consumed once.
int  travaui_pediu_reproduzir(int *idxCat, int *t, int *e);
// Authorized episode playback requested from outside the player/detail, consumed once.
int  travaui_pediu_reproduzir_fora(int *idxCat, int *t, int *e);
// "Assistir juntos agora" pedido na folha de espera com amigos online, consumido uma vez.
int  travaui_pediu_juntos(char *imdb, size_t ni, int *t, int *e,
                          char amigos[][96], int *nAmigos);
// Chip do Hero para detail.c: 1 quando o perfil ativo participa de trava nesta serie.
// Monta "Travada · Sem passar na frente" ou "Travada · Assistir Juntos", e
// opcionalmente preenche `perfis` / `*nPerfis` (amigos vem com token negativo).
int  travaui_chip_texto(const char *imdb, char *dst, size_t tam,
                        int *perfis, int *nPerfis);
// Peso da trava para ordenacao estavel em home.c (-1 todos prontos, 0 normal, +1 esperando).
int  continuar_trava_peso(const CatItem *ci, int idx);
// Last episode unlocked via "Assistir mesmo assim", consumed once.
int  travaui_ultimo_liberado(int *idxCat, int *t, int *e);
// Optional callback invoked when "Assistir mesmo assim" unlocks outside the player.
typedef void (*TravaLiberarFn)(int idxCat, int t, int e, void *ctx);
void travaui_ao_liberar(TravaLiberarFn fn, void *ctx);
// "Assistir mesmo assim" na espera aberta pela pagina do titulo: o id, T/E e o
// ciclo da pagina da espera liberada. 1 uma vez (o roteador casa com o pedido
// que a trava segurou); 0 sem liberacao.
int  travaui_pediu_liberacao(char *imdb, size_t n, int *t, int *e, unsigned *ciclo);
// posplay.c: o proximo episodio esta segurado? Se sim, guarda o aviso "Voce
// alcancou Jerry" para a volta do player e devolve 1 (o cartao nao oferece).
int  travaui_proximo_segura(const char *imdb, int idxCat, int t, int e);

int  travaui_aberta(void);
// 1 enquanto a Pergunta S-05 fecha (180 ms x g0): o input deve ser descartado,
// nao repassado a tela de baixo (ligar em app.c junto de travaui_aberta()).
int  travaui_transicao_ativa(void);
// 1 enquanto a Pergunta S-05 vive (abre/aberta/fecha): app.c cobre a Ilha-relogio (relogio unico).
int  travaui_cobre_ilha(void);
// Foco opaco da Pergunta entre os marcos de entrada e de saída de T-04.
// O host preserva a chave e omite seu próprio destaque nesse intervalo.
int  travaui_foco_espera(void);
// A origem pinta só o foco sobre o véu antes de M e na volta, a partir de M.
int  travaui_foco_origem(void);
// Fração visual do véu de T-04. A origem a usa para alinhar as ações.
float travaui_progresso_espera(void);
// "Adicionar pessoas" do estado vazio sem par (S-01), consumido uma vez.
int  travaui_pediu_pessoas(void);
int  travaui_pin_ativo(void);
void travaui_evento(const SDL_Event *e);
void travaui_atualizar(float dt, Uint32 agora);
void travaui_desenhar(Uint32 agora);

// PERFIL, PAGINA 2 ("Travas de série"). perfil.c entra com BAIXO no fim da
// primeira pagina e desenha isto no lugar dela. `evento` devolve 0 quando a
// tecla e para o perfil (CIMA no topo = voltar a pagina 1; Voltar).
void travaui_perfil_entrar(void);
int  travaui_perfil_evento(const SDL_Event *e);
void travaui_perfil_atualizar(float dt);
void travaui_perfil_desenhar(float x, float y, float w, float h, float a);
// P5 compartilha o título com a porta. Em movimento reduzido, a página
// traz o próprio título. Sem foco nem alvos durante a volta.
void travaui_perfil_desenhar_p5(float x, float y, float w, float h, float a, int ativa, int titulo);
void travaui_perfil_desenhar_saida(float x, float y, float w, float h, float a);
// Botao "+ Nova trava" em T6, consumido uma vez.
int  travaui_pediu_nova_trava(void);

#ifdef NV_SHOT_HOOKS
// Captura: foco direto numa linha/coluna do modal, PIN digitado.
void travaui_shot_foco(int linha, int coluna);
void travaui_shot_pin(const char *digitos, int estado);
#endif

#endif
