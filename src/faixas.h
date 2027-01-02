// Folha de AUDIO E LEGENDA, aberta pelos icones do player.
//
// Duas colunas num painel so, como no aparelho: a esquerda o audio, a direita
// a legenda. Separar em duas telas obrigaria a sair e voltar para conferir o
// par escolhido, que e justamente o que se quer comparar.
//
// A lista de legendas junta as EMBUTIDAS no arquivo (o pipeline as enxerga) com
// as do OpenSubtitles (baixadas pelo addon). Sao coisas diferentes na origem e
// a mesma coisa para quem assiste, entao aparecem juntas, marcadas.
#ifndef NV_FAIXAS_H
#define NV_FAIXAS_H
#include <SDL2/SDL.h>
#include "addons.h"

// Zera o que e da SESSAO e nao do aparelho — hoje, qual legenda externa esta
// valendo. Chamada pelo player quando uma reproducao nova comeca.
void faixas_reiniciar(void);
#ifdef NV_ANDROID
void faixas_reiniciar_preparada(void);
#endif

void faixas_abrir(void);
// The main subtitle chosen again (TorBox burn-in switched On/Off in the
// Subtitles menu): it burns in, or goes back to Nuvio's renderer.
void faixas_legenda_reaplicar(void);
// Abre com o foco JA na coluna pedida: 0 = audio, 1 = legenda. O player tem um
// icone para cada, e abrir sempre no audio fazia os dois parecerem o mesmo
// botao.
void faixas_abrir_em(int col);
int  faixas_aberta(void);
// 1 quando a linha de sincronia do audio externo esta focada e CH+/- sao o
// passo dela; fora dela (e sem esse controle, Android/Tizen nativos), CH+
// segurado continua sendo Central.
int  faixas_ch_sincronia(void);
// A folha de legenda esta como BARRA DE ESTILO no topo (foco na coluna
// Estilo): o player desenha a legenda onde ela vai tocar, com uma linha de
// previa quando nao ha fala naquele momento.
int  faixas_estilo_topo(void);
int  faixas_previa_estilo(void);   // 1 = mostrar a frase de exemplo no video
// Abertura animada da folha (0..1): o player apaga o OSD por baixo dela.
float faixas_anim(void);
void faixas_evento(const SDL_Event *e);
void faixas_atualizar(float dt, Uint32 agora);
// OK na pilula "Nenhuma legenda em ...": abre a lista de legendas. 1 = tratou a tecla.
int  faixas_pilula_tecla(const SDL_Event *e);
void faixas_desenhar(Uint32 agora);
// PONTEIRO (#99): as abas "Faixas | Estilo" da folha de legenda (o mesmo que
// ESQUERDA/DIREITA entre a lista e a barra de estilo). 0 = lista, 1 = estilo.
void faixas_aba_estilo(int estilo);
// Testes: o foco da folha. Devolve a linha focada da coluna atual (-1 = folha
// fechada); `col` 0 = audio, 1 = lista de legendas, 2 = barra de estilo;
// `vol`/`vel` = foco nas linhas de volume/velocidade da folha de audio.
int  faixas_teste_foco(int *col, int *vol, int *vel);
// Testes: o item da aba Estilo cujo controle (slider, paleta, fontes) esta aberto; -1 = a grade.
int  faixas_estilo_controle(void);

// F04: what the subtitle selector (legendasui.c) needs from the primary.
// Combined index of the active primary (embedded first, then addons; -1 none).
int  faixas_legenda_ativa(void);
// 1 se a legenda principal ativa e em imagem (PGS/VobSub/DVB).
int  faixas_legenda_eh_pgs(void);
// Legenda temporaria (legtemp.h): liga uma legenda completa quando nao ha
// nenhuma (1 ligou, 0 tente de novo, -1 nada a fazer) ou desliga a que ela
// mesma ligou. Nao mexe na memoria de escolhas. `idiomaApp` = ISO da interface.
int  faixas_legenda_temporaria(int ligar, const char *idiomaApp);
// 1 se uma legenda temporaria do recuo (#855) esta ligada agora.
int  faixas_legenda_temporaria_ativa(void);
// Promove a legenda temporaria a escolha manual normal do perfil.
void faixas_legenda_temporaria_manter(void);
// Primary collector rendering waits until native fallback hands over ownership.
int  faixas_legenda_overlay(void);
// Opaque identity of the active external primary ("" = none).
const char *faixas_legenda_externa_id(void);
// Choose the primary: embedded track `i` (-1 = off) / an addon entry COPY.
void faixas_escolher_embutida(int i);
// Farol #16: "ha outra faixa de audio que esta TV toca?" Indice da faixa que
// o player oferece e a TV toca (se a atual e DTS, uma nao-DTS), ou -1.
int  faixas_audio_compativel(void);
// Troca para ela do mesmo jeito que a folha de faixas (memoria do perfil
// inclusa). 1 = trocou; 0 = sem faixa ou canal ao vivo.
int  faixas_audio_trocar_compativel(void);
void faixas_escolher_externa(const Legenda *copia);
// The ASS/collector state label of embedded track `i` (NULL = nothing to say).
const char *faixas_legenda_marca(int i);

// Notes the playing file's own audio language (audioext_idioma_principal),
// not while another version plays.
void faixas_idioma_principal_atualizar(void);
#ifdef NV_PLAYER_DEBUG
void faixas_teste_lista(int qual);   // capturas: 2 = faixas de audio, 3 = sincronia fina
#endif
// Short label of the active audio track for the Subtitles sheet ("Mais -> Audio >").
const char *faixas_audio_resumo(void);
#endif
