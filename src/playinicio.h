// Uma intenção pode abrir várias fontes. Os relógios são monotônicos,
// locais e sem identificador de mídia, perfil, conta ou origem de rede.
#ifndef NV_PLAYINICIO_H
#define NV_PLAYINICIO_H
#include <stdint.h>
#include <stdio.h>
#include "playmotivo.h"

typedef struct {
  uint32_t id, inicio, carga, sinalEm;
  unsigned tentativa;
  int ativo, troca, primeiro, quadro, falha, interrompido, estavel;
  int conferindo, sinal;
  int saida, sala, fundo;   // PlaySaida (vale a primeira); marcas unicas por carga
  // Para quem decide pelo inicio (historico, pergunta de retomada): um erro
  // desmentido continua valendo ate a proxima carga, como antes da medicao.
  int desmentido, visto;
  double tocado;
} PlayInicio;

static inline void playinicio_evento(const PlayInicio *p, uint32_t agora, const char *evento) {
  if (!p->ativo) return;
  printf("[play-qoe] id=%u tentativa=%u evento=%s ms=%u carga_ms=%u\n",
         (unsigned)p->id, p->tentativa, evento, (unsigned)(agora - p->inicio),
         p->tentativa ? (unsigned)(agora - p->carga) : 0u);
}

static inline void playinicio_fechar(PlayInicio *p, uint32_t agora, int troca) {
  if (!p->ativo) return;
  if (troca) {
    p->troca = 1;
    p->saida = PS_NENHUMA;
    return;
  }
  playinicio_evento(p, agora, playsaida_evento(p->saida));
  playinicio_evento(p, agora, p->estavel ? "fim" : p->falha ? "fim_erro" :
                    p->primeiro ? "fim_curto" : "fim_sem_quadro");
  p->ativo = 0;
}

// Uma entrada explícita (inclusive outro episódio) nunca herda uma tentativa.
static inline void playinicio_abrir(PlayInicio *p, uint32_t agora, int novo, int vod) {
  if (p->ativo && p->troca && !novo && vod) {
    p->troca = 0;
    return;
  }
  playinicio_fechar(p, agora, 0);
  if (!vod) return;
  *p = (PlayInicio){ .id = p->id + 1u, .inicio = agora, .ativo = 1 };
  playinicio_evento(p, agora, "pedido");
  // Capturas anteriores só registravam a pergunta de retomada. A ausência
  // de um evento de duração nelas não demonstra que o Play foi direto.
  playinicio_evento(p, agora, "dialogos_ativos");
  // Idem para as esperas da pessoa (folha) e da sala.
  playinicio_evento(p, agora, "esperas_ativas");
}

static inline void playinicio_carga(PlayInicio *p, uint32_t agora) {
  if (!p->ativo || p->estavel) return;
  p->carga = agora;
  p->tentativa++;
  p->quadro = p->falha = p->interrompido = 0;
  p->conferindo = p->sinal = 0;
  p->sala = p->fundo = p->desmentido = 0;
  p->tocado = 0;
  playinicio_evento(p, agora, "carga");
}

// A janela de início termina aos 30 s estáveis. Se o verificador ainda
// retinha um quadro, não publicá-lo com data anterior à pergunta. Um
// quadro já confirmado continua valendo no relógio original do pedido.
static inline void playinicio_dialogo(PlayInicio *p, uint32_t agora, const char *evento) {
  if (!p->ativo || p->estavel) return;
  if (!p->quadro) p->sinal = p->sinalEm = 0;
  playinicio_evento(p, agora, evento);
}

static inline int playinicio_quadro(PlayInicio *p, uint32_t agora) {
  if (!p->ativo || p->estavel || !p->tentativa || p->quadro || p->falha) return 0;
  if (p->conferindo) return 0;
  p->quadro = 1;
  if (p->sinal)
    playinicio_evento(p, agora, p->sinal == 2 ? "confirmado" : "estimado");
  playinicio_evento(p, agora, p->primeiro ? "novo_quadro" : "quadro");
  p->primeiro = 1;
  if (!p->desmentido) p->visto = 1;
  return 1;
}

// Uma fonte antecipada ainda pode ser um aviso do provedor. Guardar o
// instante original, mas só publicá-lo quando esta mesma carga for aprovada.
static inline int playinicio_imagem(PlayInicio *p, uint32_t agora, int sinal) {
  if (!p->ativo || !p->tentativa || p->quadro || p->falha || p->estavel) return 0;
  if (!p->sinal && sinal > 0) {
    p->sinal = sinal;
    p->sinalEm = agora;
  }
  return p->sinal && playinicio_quadro(p, p->sinalEm);
}

// 0 = nada novo; 1 = falha de uma tentativa; -1 = falha antes de haver fonte.
static inline int playinicio_falha(PlayInicio *p, uint32_t agora) {
  if (!p->ativo || p->estavel || p->falha) return 0;
  p->falha = 1;
  playinicio_evento(p, agora, "erro");
  return p->tentativa != 0 ? 1 : -1;
}

// A fonte voltou a entregar e o cartao saiu: o erro deixa de valer.
static inline void playinicio_desmentir(PlayInicio *p, uint32_t agora) {
  if (!p->ativo || p->estavel || !p->falha) return;
  p->falha = 0;
  p->desmentido = 1;
  playinicio_evento(p, agora, "erro_desfeito");
}

static inline void playinicio_fundo(PlayInicio *p, uint32_t agora) {
  if (!p->ativo || p->estavel || p->fundo) return;
  p->fundo = 1;
  playinicio_evento(p, agora, "fundo");
}

static inline void playinicio_sala(PlayInicio *p, uint32_t agora) {
  if (!p->ativo || p->estavel || p->sala) return;
  p->sala = 1;
  playinicio_evento(p, agora, "sala");
}

// Folha aberta e motivo de nova tentativa: so a linha, sem mexer no sinal.
static inline void playinicio_marca(PlayInicio *p, uint32_t agora, const char *evento) {
  if (p->ativo && !p->estavel) playinicio_evento(p, agora, evento);
}

static inline void playinicio_parada(PlayInicio *p, uint32_t agora) {
  if (!p->ativo || !p->quadro || p->falha || p->estavel || p->interrompido) return;
  p->interrompido = 1;
  playinicio_evento(p, agora, "parada");
}

// Somente intervalos de avanço confirmado pelo player. Pausa e salto não
// acrescentam segundos. Uma fonte que travou nunca vira amostra positiva.
static inline int playinicio_avanco(PlayInicio *p, uint32_t agora, double segundos) {
  if (!p->ativo || !p->quadro || p->falha || p->estavel || p->interrompido ||
      !(segundos > 0 && segundos <= 2.0)) return 0;
  p->tocado += segundos;
  if (p->tocado < 30.0) return 0;
  p->estavel = 1;
  playinicio_evento(p, agora, "estavel");
  return 1;
}
#endif
