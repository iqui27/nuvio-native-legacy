// ENCONTRAR PESSOAS — a modal de descoberta do "Entre amigos" (busca, sugestoes
// por gosto, cartao de perfil, pedidos de amizade, bloqueio e "Meu perfil").
//
// POR QUE E UMA MODAL E NAO UMA TELA: ela abre de dois lugares que nao sao a
// mesma tela — a aba Social do painel da tecla azul e a linha "Perfil
// pesquisavel" de Ajustes — e precisa devolver o foco a quem abriu. E a mesma
// razao que fez recenviar.c virar modulo (ver recenviar.h): uma camada acima,
// Voltar fecha, nada por baixo perde o lugar.
//
// TUDO O QUE ELA MOSTRA VEM DE recomenda.h; ela nao fala com a rede. As regras
// de privacidade (o que sai, para quem, o que fica desligado) estao la e em
// docs/SOCIAL-PRIVACIDADE.md — aqui so ha a tela.
//
// SEM NUVIO_REC_URL ELA NAO ABRE (pessoas_abrir devolve 0), como recenviar.
#ifndef NV_PESSOAS_H
#define NV_PESSOAS_H

#include <SDL2/SDL.h>
#include <stddef.h>
#include "text.h"
#include "layout.h"
#include "nv_tokens.h"

// Abre no menu "Encontrar pessoas". 1 quando abriu.
int  pessoas_abrir(void);
// O mesmo, ja com o teclado da busca aberto (D6-05 da Dock). `modo` = 0 para
// digitar ou TECLADO_MODO_* (teclado.h) para falar ou usar o celular.
int  pessoas_abrir_busca(int modo);
// Abre direto em "Meu perfil".
int  pessoas_abrir_perfil(void);

// O interruptor "Perfil pesquisavel" de Ajustes. Ligar SEM apelido nao liga:
// abre "Meu perfil" pedindo o apelido primeiro (devolve 0). Desligar apaga o
// perfil publico do servidor na hora. Devolve 1 quando o estado pedido vale.
int  pessoas_definir_pesquisavel(int ligado);

int  pessoas_aberto(void);
// Um único pedido com id completo suspende Pessoas. Voltar retoma a
// página e a linha de origem somente para a mesma identidade.
int  pessoas_pediu_amigo(char *pessoaId, size_t tam);
int  pessoas_voltar_amigo(void);
// Na troca de sessão, descarta também a origem, o código e o rascunho.
void pessoas_fechar_imediato(void);
// Antes das camadas em app_evento. Só retém outro KEYDOWN de um OK
// iniciado aqui. KEYUP e perda de foco também seguem para o destino.
int  pessoas_gesto(const SDL_Event *e);
void pessoas_evento(const SDL_Event *e);
void pessoas_atualizar(float dt, Uint32 agora);
void pessoas_desenhar(Uint32 agora);
// Teste do ponteiro (#99): a linha em foco; em `col` a coluna (1 = pilula).
int  pessoas_teste_foco(int *col);

// Elementos das páginas sociais S-06..14. O rótulo chega traduzido e o
// componente devolve a mesma geometria que o ponteiro precisa registrar.
#define NV_PESSOAS_CONTROLE_H 56.0f
// A Inter de texto preserva as medidas das pranchas. O próprio helper faz
// fallback para o papel padrão se uma família não fornecer aquele corte.
#define NV_PE_FONTE(papel) (layout_tv_ativo() ? txt_papel_vod(NV_TXT_##papel##_SIZE, NV_TXT_##papel##_WEIGHT) : TXT_PAPEL_##papel)
#define NV_PE_DISPLAY (layout_tv_ativo() ? TXT_VOD_40B : TXT_PAPEL_DISPLAY)
#define NV_PE_HERO (layout_tv_ativo() ? TXT_VOD_52B : TXT_PAPEL_HERO)
int pessoas_poster(GfxRect r, const char *url, float raio, float a);
void pessoas_avatar(GfxRect r, const char *url, const char *nome, unsigned cor,
                    TxtEstilo estilo, float a);
float pessoas_botao_largura(const char *rotulo, const char *icone, float f);
void pessoas_botao(GfxRect r, const char *rotulo, const char *icone, float f, float a);
float pessoas_abas_largura(const char *const *rotulos, const int *contagens, int n);
void pessoas_abas(float x, float y, float limite, const char *const *rotulos, const int *contagens,
                  int n, float atual, float f, float a, GfxRect *alvos);

#endif
