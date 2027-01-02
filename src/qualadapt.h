// QUALIDADE ADAPTAVEL, A LIGACAO entre a decisao (qualpolitica.c), o provedor
// (qualmenor.c) e o player. PROTOTIPO, DESLIGADO: sem NV_QUALIDADE_ADAPTAVEL
// nada disto e compilado e nenhum pedido sai.
//
//   NV_QUALIDADE_ADAPTAVEL=1   so depois de falha real (a regra de hoje);
//   NV_QUALIDADE_ADAPTAVEL=2   tambem a troca preventiva (muda a regra).
//
// Como no burn-in do TorBox (tbqueima.h), video_url_atual() segue sendo o
// arquivo ORIGINAL: legendas, retomada, capitulos e menus leem ele. So muda o
// endereco que o player abre, e o relogio dele e corrigido para o tempo do
// arquivo. A troca NAO passa por escolha de fonte (stream_atual nao muda).
#ifndef NV_QUALADAPT_H
#define NV_QUALADAPT_H
#if NV_QUALIDADE_ADAPTAVEL
#include <stdint.h>
#include "streams.h"

typedef struct {
  uint64_t agoraMs;
  int permitido;         // filme comum: nem canal, trailer, sala, outro audio ou velocidade
  int tocando, pronto;   // tocando: sem pausa da pessoa
  int esperando;         // a imagem parou esperando a rede
  double pos, dur;       // tempo do arquivo, s
  int vazaoKbps, reservaMs, internet;   // como em QpAmostra
  int altura, hdr, atmos;
  int audio, nAudio, canais, legenda;   // legenda embutida ligada; -1 = nenhuma
  char idioma[8];
} QaVista;

typedef struct {
  // Aquece `url` em `ms` (tempo do player). O endereco vazio e o original.
  int  (*preparar)(const char *url, int ms, int kbps);
  int  (*estado)(void);          // 0 nada, 1 aquecendo, 2 pronto, -1 falhou
  void (*cancelar)(void);
  void (*segurar)(int sim);      // para a carga do video atual, para sobrar conexao
  // Reabre com qa_url_player(). `ms` no tempo do player, `alvo` no do arquivo.
  void (*abrir)(int ms, double alvo, int preparado, int audio, int legenda);
} QaHost;

void qa_ligar(const QaHost *h, int modo);
// Fonte nova (NULL = nenhuma).
void qa_abrir(const Stream *s, const char *url, const char *cabecalhos);
void qa_bombear(const QaVista *v);

// A versao menor esta em cena (ou abrindo).
int  qa_ativa(void);
const char *qa_url_player(void);         // NULL = o original
int  qa_kbps(void);
// Quantas vezes o player ja foi reaberto por uma troca. app.c renova o prazo de
// abertura quando muda: a fonte ja tocava e nao pode vencer pelo relogio antigo.
unsigned qa_trocas(void);
int  qa_correcao_ms(void);               // somar ao relogio do player; 0 no original
// A busca muda de trecho: o relogio tambem. 1 = o player ja foi reaberto em
// `alvo` (a conversao teve de recomecar ali) e nao ha mais o que buscar.
int  qa_buscou(double alvo);
// A reconexao vai reabrir a menor em `alvo`. Chamar antes de qa_url_player.
void qa_reconectar(double alvo);

// CASO (a), chamado por tentarProximaFonteVOD (app.c) no ponto em que ela
// trocaria de fonte. 1 = esperando ou trocando; 0 = segue a troca de sempre.
int  qa_falha_real(int travadoMs, int mesmaQualidade);
// Rede lenta com o filme ainda andando (motivo 4 de app.c): a preventiva, com as
// regras dela (nao perde o 5.1). 1 = esperando ou trocando; 0 = segue a troca de sempre.
int  qa_rede_lenta(void);
// Sem versao menor que sirva (o provedor nao converte, ou o 5.1 viraria estereo):
// app.c procura na lista outra FONTE que caiba na rede. Vale em qualquer servico.
int  qa_quer_fonte_leve(void);           // a preventiva pede agora; some ao ler
// O teto de taxa para ela e se precisa de 5.1. 0 = nao da para dizer, ou nao e a rede.
int  qa_fonte_leve(int falha, int *tetoKbps, int *surround);
// Erro do player na versao menor, ou ela nao abriu no prazo. 1 = tratado aqui; 0 = segue a reconexao.
int  qa_erro_menor(int semInternet);
// A pessoa escolheu outro audio ou uma legenda embutida: so o original tem.
void qa_voltar(int audio, int legenda);
#endif
#endif
