// LATENCIA POR ADD-ON, POR TV (#202, "tempo de inicio do stream").
//
// Medido no D1 (07/10, 367 inicios): PenguPlay e o ultimo a chegar em quase
// toda busca (mediana 6,3 s, p90 15,8 s), WebStreamr nao responde em 41 de 43
// e ha centenas de "segunda tentativa (30 s)" de add-on mudo. Quem espera por
// eles paga na hora do Play. Aqui fica a memoria do que cada um fez NESTA TV
// (a rede, o provedor e a regiao mudam de casa para casa): uma janela curta
// por identidade de configuracao e perfil, num arquivo pequeno.
//
// O QUE SE FAZ COM ISSO, e so isto:
//   - um add-on MUDO (sem resposta nas ultimas ADDONSTATS_MUDO_IGNORA buscas
//     seguidas) ou CONSISTENTEMENTE MAIS LENTO que a espera da pessoa deixa de
//     segurar a decisao automatica. Ele continua sendo consultado e, quando
//     responde, entra na lista manual como sempre;
//   - a segunda tentativa de quem ja foi mudo cai de 30 s para 10 s, e some
//     quando foi mudo as ultimas ADDONSTATS_MUDO_PULA vezes.
// Nada aqui mexe na ordem nem na qualidade: so em QUANTO se espera.
//
// Puro (sem SDL/rede). O arquivo entra por addonstats_carregar /
// addonstats_serializar; addonstats_ler/salvar ligam isso a dados.h e ficam de
// fora quando NV_ADDONSTATS_PURO esta definido (o teste do Mac).
#ifndef NV_ADDONSTATS_H
#define NV_ADDONSTATS_H

#include "aiostreams.h"
#include <stdint.h>
#include <time.h>
#define ADDONSTATS_AIO_HISTORY 10
typedef enum { AIO_REQUEST_UNKNOWN, AIO_REQUEST_OK, AIO_REQUEST_EMPTY, AIO_REQUEST_SOURCE_ERROR, AIO_REQUEST_CONFIG_LOCKED, AIO_REQUEST_RATE_LIMITED, AIO_REQUEST_HTTP_ERROR, AIO_REQUEST_TRANSPORT_ERROR, AIO_REQUEST_INVALID } AioRequestState;
typedef struct AddonAioRequest {
  AioRequestState state;
  time_t completed;
  int http, transport, valid, playable, statistics, errors, omitted, evidenceCount;
  unsigned long clientMs;
  AioEvidencia evidence[AIO_EVIDENCE_MAX];
} AddonAioRequest;
// Key already includes account/profile/installation/variant; content type is separate.
void addonstats_aio_complete(const char *key,const char *type,const char *json,int http,int transport,unsigned long ms,int retryAfter);
int addonstats_aio_history(const char *key,const char *type,AddonAioRequest *out,int max);
int addonstats_aio_wait(const char *key,const char *type);
void addonstats_aio_reset(void);

#define ADDONSTATS_JANELA 8          // amostras guardadas por identidade
#define ADDONSTATS_MAX 288           // nomes (128 addons + 160 scrapers de plugin)
#define ADDONSTATS_MUDO_IGNORA 2     // seguidas sem resposta: sai da espera
#define ADDONSTATS_MUDO_PULA 3       // seguidas: sem segunda tentativa
#define ADDONSTATS_SEGUNDA_MUDO_S 10 // segunda tentativa de quem ja foi mudo

// Uma busca real terminou para este add-on. `ms` = tempo desde o disparo
// ate a resposta (ou ate desistir); `respondeu` 0 = mudo (timeout/erro de
// transporte; lista vazia CONTA como resposta).
void addonstats_registrar(const char *nome, unsigned ms, int respondeu);
// Quantas buscas seguidas, da mais recente para tras, ficaram sem resposta.
int  addonstats_mudo_seguidas(const char *nome);
// 1 quando, em pelo menos 3 amostras, 2 de cada 3 passaram de `limiteMs`
// (mudo conta como passou).
int  addonstats_lento(const char *nome, unsigned limiteMs);
// 1 quando deixa de segurar a decisao automatica: mudo seguido ou lento.
// `limiteMs` = a espera de Ajustes; 0 = nao ignora ninguem (sem espera, ou
// "Todos os add-ons").
int  addonstats_ignoravel(const char *nome, unsigned limiteMs);
// Prazo da segunda tentativa deste add-on, em segundos: `padraoS` para quem
// nunca falhou, ADDONSTATS_SEGUNDA_MUDO_S para quem foi mudo na ultima busca,
// 0 = nao tentar de novo (mudo as ultimas ADDONSTATS_MUDO_PULA).
int  addonstats_segunda_s(const char *nome, int padraoS);
// Mediana (ms) das amostras que responderam; 0 sem amostra.
unsigned addonstats_mediana(const char *nome);

typedef struct {
  int      amostras;
  int      respostas;
  int      mudasSeguidas;
  int      lento;
  unsigned medianaMs;
} AddonStatsResumo;

// Copia resumo da janela de 8 amostras sob trava. Devolve 1 se ha amostras, 0 se vazio.
int addonstats_resumo(const char *chave, unsigned limiteMs, AddonStatsResumo *out);

// Arquivo de texto: uma linha por chave opaca, "chave\tms:ok ms:ok ...".
int  addonstats_serializar(char *dst, unsigned tam);
void addonstats_carregar(const char *texto);
void addonstats_zerar(void);

// QUARENTENA DE 24 h (Farol #17, FAROL_A_ISOLAR_ADDON). O add-on lento ou mudo
// que o Farol pos "de lado" deixa de ser esperado e de ser consultado nas
// buscas de FONTES ate o prazo vencer (ou ate a pessoa desfazer). Vale por
// identidade de configuracao (a mesma chave opaca de addonstats_registrar) e
// fica num arquivo pequeno ao lado da latencia. O relogio e injetavel: os
// testes trocam addonstats_agora() sem esperar 24 h de verdade.
// A POLITICA (teto de 3, nunca o unico de fontes) vive em farolacao_addon.c;
// aqui so mora o prazo.
#define ADDONSTATS_ISOLA_S 86400      // 24 h
#define ADDONSTATS_ISOLA_CAP 16       // linhas do arquivo (o teto da politica e menor)
void   addonstats_relogio(time_t (*agora)(void));   // NULL = time(NULL)
time_t addonstats_agora(void);
// Poe a chave de lado por `segundos` a partir de agora. 1 = gravado; 0 = chave
// invalida ou tabela cheia de quarentenas vivas. Reisolar renova o prazo.
int  addonstats_isolar(const char *chave, int segundos);
// Como addonstats_isolar, mas recusa de forma ATOMICA (sem janela entre contar e
// gravar) quando ja ha `teto` quarentenas vivas e a chave e nova.
// 1 = isolado; 0 = invalido/tabela cheia; -1 = ja estava de lado (prazo mantido);
// -2 = teto atingido.
int  addonstats_isolar_teto(const char *chave, int segundos, int teto);
// Como addonstats_isolar_teto e, na MESMA trava, a guarda do ultimo add-on de
// fontes: `fontes` sao as chaves dos add-ons ligados que fornecem fontes (com ou
// sem quarentena; repetidas contam uma vez). Recusa com -3 quando, fora `chave`,
// nenhuma delas seguiria fora da quarentena. `nFontes` < 0 = sem essa guarda.
#define ADDONSTATS_CHAVE_N 32
int  addonstats_isolar_guarda(const char *chave, int segundos, int teto,
                              const char (*fontes)[ADDONSTATS_CHAVE_N], int nFontes);
// 1 = havia quarentena viva e foi desfeita.
int  addonstats_desisolar(const char *chave);
// Segundos que faltam; 0 = livre (nunca isolado, desfeito ou vencido).
int  addonstats_isolado_s(const char *chave);
int  addonstats_isolados_n(void);                    // quarentenas vivas
// Arquivo de texto: "chave\tate_epoch" por linha. Carregar descarta o vencido.
int  addonstats_isolar_serializar(char *dst, unsigned tam);
void addonstats_isolar_carregar(const char *texto);
void addonstats_isolar_zerar(void);

#ifndef NV_ADDONSTATS_PURO
// Le/grava dados_dir()/fonte-latencia.txt. Ler uma vez no arranque; salvar e
// barato e so escreve quando algo mudou desde a ultima.
void addonstats_ler(void);
void addonstats_salvar(void);
// Quarentena: dados_dir()/fonte-quarentena.txt. addonstats_ler() ja le os dois;
// isolar_salvar grava na hora quando algo mudou.
void addonstats_isolar_salvar(void);
#endif
#endif
