// Barra da Busca da TV para o leitor de tela (piloto Android TV, #850).
// O fio da interface assina e pede; so o fio SDL consulta a Busca e publica.
// Sem assinatura nada e consultado.
#ifndef NV_LEITOR_BUSCA_H
#define NV_LEITOR_BUSCA_H

// Um registro por botao, terminado em '\n', campos separados por '\t':
// id, focado, esquerda, topo, direita, base (0..LEITOR_BUSCA_ESCALA da tela),
// rotulo e valor (UTF-8, sem separadores). Vazio = nada a expor.
#define LEITOR_BUSCA_ESCALA 100000
typedef void (*LeitorBuscaPublicar)(const char *dados);

// Qualquer fio.
void leitor_busca_assinar(int ligado);
int  leitor_busca_assinado(void);
// Foco (ativar = 0) ou OK sobre um botao publicado. 1 = aceito para o proximo
// quadro; um pedido de foco nao substitui um OK ainda pendente.
int  leitor_busca_pedir(int id, int ativar);

// Fio SDL, uma vez por quadro. `frente` = a Busca e a camada que recebe teclas.
// Publica so quando algo muda. Devolve 1 se executou um pedido do leitor.
int  leitor_busca_quadro(int frente, LeitorBuscaPublicar publicar);
#endif
