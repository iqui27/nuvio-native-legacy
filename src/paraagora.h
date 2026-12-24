// EXPLORAR · PARA AGORA (docs/fluxos/fluxo04/explorar-c.md, pranchas
// explorar-jrbbs-agora). Dono 15/12/2026: a variante B ("Para agora") e a base
// do Explorar; o que so a A (climas, filtros) tem entra depois, no mesmo
// desenho.
//
// Uma tela so, com quatro listas no menu do alto (Para agora, 3 perguntas,
// Mix, Salvos), o destaque da obra em foco, a fileira de capas, a ficha (a capa
// voa da fileira) e a trilha de conexoes (direcao, genero ou ano que as duas
// obras de fato dividem). Nada aqui faz rede nem disco: os dados sao do
// catalogo em memoria, resolvidos pelo IMDb a cada quadro (o indice muda
// quando o catalogo se refaz).
#ifndef NV_PARAAGORA_H
#define NV_PARAAGORA_H
#include <SDL2/SDL.h>

void paraagora_iniciar(void);
void paraagora_encerrar(void);
// "Mais como este" da pagina do titulo: abre na ficha da obra (Ver conexoes em
// foco). Voltar nela pede a pagina de volta por paraagora_pediu_abrir.
// 0 = obra fora do catalogo; a tela nao muda.
int  paraagora_abrir_obra(const char *imdb);
int  paraagora_ativo(void);
void paraagora_evento(const SDL_Event *e);
void paraagora_atualizar(float dt, Uint32 agora);
void paraagora_desenhar(Uint32 agora);
// Pedidos consumiveis (cada leitura zera).
int  paraagora_quer_sair(void);
int  paraagora_pediu_relogio(void);
int  paraagora_pediu_salvar(int *catIdx);
// O app avisa quando um salvar terminou (para a marca na capa e a contagem).
void paraagora_salvo_mudou(void);
// Foco voltou da ilha do relogio.
void paraagora_foco_do_relogio(void);
// Borda esquerda do botao de movimento (a ilha mora a direita dele).
void paraagora_ilha_x(float xIlha);

// Botao/tecla da ilha num aviso posto pelo Para agora (chave "pa:..."):
// "N filmes Â· OK Abrir" reabre o resultado das 3 perguntas.
void paraagora_ilha_acao(const char *chave, int botao);

// "Assistir" da ficha: o indice do catalogo a abrir na pagina do titulo.
int  paraagora_pediu_abrir(int *idx);

#endif
