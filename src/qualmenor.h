// QUALIDADE ADAPTAVEL, O TRANSPORTE: acha no provedor uma versao de menor taxa
// do MESMO arquivo (prototipo, compilado so com NV_QUALIDADE_ADAPTAVEL).
//
//   TorBox:      stream/createstream com chosen_resolution_index (plano Pro).
//   Real-Debrid: streaming/transcode/<id>, o id do historico de downloads. Ele
//     converte em ordem, a uns 2x: um trecho distante demoraria minutos. Com
//     ?t=<s> no endereco a conversao comeca ali e a playlist cobre so o resto,
//     do zero. Isso NAO esta na documentacao: a duracao da resposta confere.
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
  int servico;            // DEBRID_TB ou DEBRID_RD; -1 = o destino final do link diz
  char url[8192];         // do original, so para achar o arquivo
  char hash[48], arquivo[1024];
  uint64_t bytes;
  int altura, kbps;       // do original
  int vazaoKbps;          // o que a rede da agora; 0 = nao sabe
  double dur;             // s
  int audio, nAudio;      // faixa escolhida, na ordem do arquivo
  int canais;             // dela; 0 = nao sabe
  char idioma[8];
  int manter;             // ja ha uma versao pronta: ela vale ate qm_outra_usar(1)
} QmPedido;

typedef struct {
  char url[4096];         // a playlist HLS; nao leva cabecalho
  int kbps, altura;
  int canais;             // do audio que chega; 0 = nao deu para ler
  double dur;             // do arquivo inteiro
  int deslocavel;         // comeca em qualquer segundo (?t=): ver qm_endereco
} QmVersao;

enum { QM_RECUSADA = -1, QM_NADA = 0, QM_PROCURANDO = 1, QM_PRONTA = 2 };

// Link de add-on que nao diz o servico: segue o redirecionamento cedo, com a
// rede ainda boa (na TCL, com ela cheia, 20 s nao bastaram). Num fio proprio;
// 0 = ja ha um em curso. qm_destino_pronto: 1 com o endereco final e o servico
// (-1 = nenhum dos dois), 0 esperando, -1 falhou.
int  qm_destino(const char *url);
int  qm_destino_pronto(char *final, unsigned n, int *servico);

// Pergunta num fio proprio. 0 = ja ha uma pergunta em curso.
int  qm_pedir(const QmPedido *p);
int  qm_estado(QmVersao *v);
// A pergunta com `manter` nao mexe na versao pronta: a resposta fica a parte ate
// quem chama dizer que pode (1), ou que nao quer mais (0). Trocar por conta
// propria mudaria a versao no meio de um aquecimento.
int  qm_outra_procurando(void);
void qm_outra_usar(int usar);
// Fonte nova: a resposta em voo e descartada.
void qm_cancelar(void);

// O RELOGIO. A playlist diz 5,000 s por trecho e os trechos reais variam: o
// tempo do player pode ficar mais de 1 s longo do arquivo, e muda conforme o
// trecho em que ele abre. Le o PTS do trecho de `alvo` (tempo do arquivo).
// qm_relogio pergunta; qm_relogio_pronto devolve 1 com o tempo a abrir no
// player e quanto somar ao relogio dele, 0 esperando, -1 falhou.
// Na versao deslocavel o relogio e exato: a correcao e o proprio ?t=.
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
// Canais do primeiro quadro AAC (ADTS) num trecho TS; 0 = nao achou.
int  qm_ts_canais(const unsigned char *b, size_t n);
// O id em GET /downloads: pelo link que toca, senao por nome e tamanho exatos.
int  qm_rd_id(const char *corpo, const char *url, const char *arquivo, uint64_t bytes, char *id, unsigned n);
// DEBRID_* pelo dominio do link final; -1 = nenhum dos dois.
int  qm_servico_do_link(const char *final);
// Altura e taxa NOMINAL (kbps) no nome da playlist ("1080p_4mbps.m3u8").
int  qm_rd_opcao(const char *link, int *altura, int *kbps);
// O nome que o Real-Debrid da a faixa `indice` de `nAudio` ("eng1"), no objeto
// details.audio. 0 = a contagem ou o idioma nao conferem.
int  qm_rd_faixa(const char *audio, int indice, int nAudio, const char *idioma, char *nome, unsigned n);
// Poe a faixa no caminho .../<faixa>/<legenda>/<codec>/<qualidade>.m3u8. Um nome
// errado toca outra faixa SEM erro: so troca se a atual e uma de `audio`.
int  qm_rd_por_faixa(char *link, unsigned tam, const char *audio, const char *nome);
// Segundo inteiro em que a conversao comeca para tocar `alvo`. Nunca 0: dali o
// primeiro trecho do Real-Debrid pode nao chegar (medido em 02/01/2027).
int  qm_ponto(double alvo, double dur);
// O endereco a abrir com a correcao `corr` (s). 0 = nao coube.
int  qm_endereco(const QmVersao *v, double corr, char *url, unsigned n);
#endif
#endif
