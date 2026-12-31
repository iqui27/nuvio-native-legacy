// QUALIDADE ADAPTAVEL, O TRANSPORTE: acha no provedor uma versao de menor taxa
// do MESMO arquivo (prototipo, compilado so com NV_QUALIDADE_ADAPTAVEL).
//
//   TorBox:      stream/createstream com chosen_resolution_index (plano Pro).
//   Real-Debrid: streaming/transcode/<id>, o id do historico de downloads.
//
// So le: nunca cria torrent, link nem download. O arquivo tem de casar exato
// (hash, nome ou tamanho); o que nao da para afirmar vira recusa com motivo no
// registro: HDR, faixa de audio, duracao, taxa e relogio.
//
// Nunca vai para log: link, token, chave.
#ifndef NV_QUALMENOR_H
#define NV_QUALMENOR_H
#if NV_QUALIDADE_ADAPTAVEL
#include <stddef.h>
#include <stdint.h>

// Motivo que so vai para o log [qualidade], nunca para a tela: fica sem traducao.
#define QUAL_LOG(s) s

typedef struct {
  int servico;            // DEBRID_TB ou DEBRID_RD
  char url[8192];         // do original, so para achar o arquivo
  char hash[48], arquivo[1024];
  uint64_t bytes;
  int altura, kbps;       // do original
  int vazaoKbps;          // o que a rede da agora; 0 = nao sabe
  double dur;             // s
  int audio, nAudio;      // faixa escolhida, na ordem do arquivo
  int canais;             // dela; 0 = nao sabe
  char idioma[8];
} QmPedido;

typedef struct {
  char url[4096];         // a playlist HLS; nao leva cabecalho
  int kbps, altura;
  int canais;             // do audio que chega; 0 = nao deu para ler
  double dur;
} QmVersao;

enum { QM_RECUSADA = -1, QM_NADA = 0, QM_PROCURANDO = 1, QM_PRONTA = 2 };

// Pergunta num fio proprio. 0 = ja ha uma pergunta em curso.
int  qm_pedir(const QmPedido *p);
int  qm_estado(QmVersao *v);
// Fonte nova: a resposta em voo e descartada.
void qm_cancelar(void);

// O RELOGIO. A playlist diz 5,000 s por trecho e os trechos reais variam: o
// tempo do player pode ficar mais de 1 s longo do arquivo, e muda conforme o
// trecho em que ele abre. Le o PTS do trecho de `alvo` (tempo do arquivo).
// qm_relogio pergunta; qm_relogio_pronto devolve 1 com o tempo a abrir no
// player e quanto somar ao relogio dele, 0 esperando, -1 falhou.
int  qm_relogio(double alvo);
int  qm_relogio_pronto(double *player, double *corr);

// Mede o original com uma leitura curta, tocando a menor. `ponto` 0..1 no
// arquivo. qm_sondas = quantas terminaram; *kbps da ultima (<= 0 falhou).
int  qm_sondar(const char *url, const char *cabecalhos, uint64_t bytes, double ponto);
int  qm_sondas(int *kbps);

// ---- puro (tests/qualmenor.sh) ---------------------------------------------
// chosen_resolution_index do TorBox: o maior abaixo do original que cabe em
// `teto` kbps (0 = metade da taxa do original); o menor dos tres se nenhum. -1 = nenhum abaixo.
int  qm_tb_indice(int altura, int kbps, int teto);
// O id em GET /downloads: pelo link que toca, senao por nome e tamanho exatos.
// Canais do primeiro quadro AAC (ADTS) num trecho TS; 0 = nao achou.
int  qm_ts_canais(const unsigned char *b, size_t n);
int  qm_rd_id(const char *corpo, const char *url, const char *arquivo, uint64_t bytes, char *id, unsigned n);
#endif
#endif
