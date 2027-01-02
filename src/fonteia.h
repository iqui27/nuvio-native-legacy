// FONTEIA — ordenacao de fontes pelo worker de IA (POST /v1/ia/fontes),
// ASSINCRONA e sem custo para o play. Plano "IA via worker" (15/12/2026):
//
//   - A TV nunca espera a API: a consulta sai em fio proprio quando a fila do
//     automatico e montada; cada decisao usa a ordem valida JA RECEBIDA ou as
//     regras de sempre. API lenta, fora do ar, sem cota ou resposta invalida
//     deixam tudo exatamente como antes.
//   - A escolha manual prevalece: a preferida entra na frente da fila por
//     fonteauto.c e a permutacao nunca a derruba; no modo PRIMEIRA a ordem
//     do addon e a escolha da pessoa no AIOStreams e nem se consulta.
//   - A TV valida a resposta: conjunto exato, ids conhecidos, sem repeticao;
//     qualquer desvio descarta a resposta inteira. O worker nunca recebe
//     url, credencial, cabecalho, posicao ou historico — so metadados.
//   - Uma chamada por conjunto de candidatas: o conjunto muda com a geracao
//     da lista, e a consulta velha nao vale para a lista nova.
//   - Sem consentimento LLM do perfil (farolconsent), nenhum byte sai.
//
// Modulo em duas partes: a PURA (montar pedido, validar resposta, permutar
// fila — sem rede, sem SDL, sem disco) e a assincrona (fio, POST, estado).
// streams.c liga as duas: extrai os metadados das candidatas, dispara a
// consulta e restringe a ordem pronta a pares de mesma qualidade, edição e
// idiomas que continuaram empatados após as regras e o histórico locais.
#ifndef NV_FONTEIA_H
#define NV_FONTEIA_H

#include <stddef.h>

#define FONTEIA_MAX 24   // teto de candidatas por consulta (o worker recusa acima)

enum { FONTEIA_FILME = 0, FONTEIA_EPISODIO = 1 };
enum { FONTEIA_MODO_AUTO = 0 };   // o assistido e a folha, fora desta unidade

// Uma candidata no conjunto consultado. O id no JSON e a POSICAO no vetor
// ("f0".."f23") — nada de identidade de lista vaza para a API.
typedef struct {
  char nome[240];        // rotulo/release; URLs e emails sao limpos antes
  int  resolucao;        // altura (1080, 2160...), 0 = desconhecida
  char codec[24];        // "hevc", "av1", "h264"... vazio = desconhecido
  int  hdr;              // 0/1
  int  dolbyVision;      // 0/1
  double bitrateMbps;    // 0 = desconhecido
  double tamanhoMb;      // 0 = desconhecido
  int  tipoFonte;        // FONTEIA_TF_*
  int  seeders;          // -1 = desconhecido
  char audioIdiomas[128];// CSV "pt-BR,en" declarado pelo addon, vazio = nao informado
  int  multipartes;      // 0/1
  char provedor[40];     // provedor curto, sem chave nem instancia
} FonteiaCand;

enum { FONTEIA_TF_DEBRID = 0, FONTEIA_TF_DIRETO = 1, FONTEIA_TF_P2P = 2, FONTEIA_TF_DESCONH = 3 };

typedef struct {
  char conjunto[24];     // id opaco do conjunto (hash), estavel por geracao
  const char *titulo;    // pode ser "" — nunca obrigatorio
  int  tipo;             // FONTEIA_FILME/EPISODIO
  int  temporada, episodio;   // episodio: validos quando tipo = FONTEIA_EPISODIO
  const char *idiomasPreferidos;  // CSV ou NULL
  int  resolucaoMax;     // 0 = desconhecida
  int  hdrCap, dvCap, hlgCap;
  const char *codecsHw;  // CSV "hevc,h264" ou NULL
  double vazaoMbps;      // medida real conservadora; <= 0 = sem medida, NAO consulta
  int  redeEstavel;
  int  consentiu;        // espelho do farolconsent no momento do disparo
} FonteiaPedido;

// ---------------- parte pura (sem rede, sem SDL, sem disco) ----------------

// Monta o JSON do pedido em `dst` (sempre terminado em NUL quando devolve
// > 0). Devolve o comprimento ou 0 se o pedido nao e consultavel (sem
// candidatas, sem vazao medida, capacidade insuficiente). Nunca inclui
// campos proibidos pelo worker; nomes sao limpos de URL/email aqui mesmo.
size_t fonteia_pedido_json(char *dst, size_t cap, const FonteiaPedido *p,
                           const FonteiaCand *c, int n);

// Valida a resposta do worker contra o conjunto enviado: conjunto exato,
// ids no universo 0..nCands-1, sem repeticao, ordem nao vazia. Devolve 1 e
// preenche rank[] com a posicao de cada candidata na ordem (-1 = ausente)
// ou 0 — e ai a resposta inteira nao vale. So ordem/conjunto sao lidos;
// confianca e motivos ficam para a telemetria futura.
int fonteia_resposta_validar(const char *json, const char *conjunto, int nCands,
                             int *rank, int nRank);

// A ordem do worker na fila do play: as ranqueadas vem antes, na ordem do
// worker; as demais ficam depois, na ordem relativa de sempre (estavel).
// pinPrimeiro: a primeira da fila original NAO sai do lugar — e a escolha
// lembrada da pessoa neste titulo, que vale mais que qualquer sugestao.
void fonteia_permutar(int *fila, int nf, const int *rank, int pinPrimeiro);

// ---------------- parte assincrona (fio proprio, POST, estado) -------------

// Dispara a consulta se for um conjunto novo (copia tudo; nao retem nada do
// chamador). Sem consentimento, sem vazao medida, offline ou sem auth: nao
// dispara e fica sem ordem — o play segue as regras de sempre. No maximo
// uma consulta em voo; conjunto repetido nao repete chamada.
void fonteia_consultar(const FonteiaPedido *p, const FonteiaCand *c, int n);

// Aplica a ordem pronta a uma fila já considerada intercambiável pelo chamador:
// mapa[f] = indice na lista de cada candidata enviada no disparo; pin prega
// fila[0] (a preferida lembrada). Devolve 1 se permutou. Nunca espera: sem
// ordem pronta e validada, a fila sai intocada. Na fila heterogênea de Play
// usar a matriz de pares de streams.c e fonteia_ordem_pronta.
int fonteia_aplicar(const char *conjunto, const int *mapa, int mapaN,
                    int *fila, int nf, int pin, int total);

// 1 e preenche rank[] (ver fonteia_resposta_validar) quando a ordem valida
// para ESTE conjunto ja chegou; 0 em qualquer outro caso — nunca bloqueia.
int fonteia_ordem_pronta(const char *conjunto, int nCands, int *rank, int nRank);

// Estado para diagnostico/teste: 0 = nunca consultado, 1 = em voo,
// 2 = pronta, 3 = falha/invalida/sem condicoes.
int fonteia_estado(const char *conjunto);

// Ganchos de teste: substituem POST/relogio; NULL volta ao padrao.
void fonteia_teste_postar(char *(*fn)(const char *url, int segundos,
                                      const char *const *cabecalhos, const char *corpo,
                                      int *status));
void fonteia_teste_zera(void);

#endif
