// WATCH TOGETHER ("Assistir Juntos" em pt-BR) — a ligacao com o app.
//
// Plano: docs/plans/watch-together/assistir-juntos-plano.md. A regra do sync
// mora em juntossync/juntosmotor (puros, testados); a fonte em juntosfonte;
// as mensagens em juntosproto. Este modulo e a cola: as rotas /v1/sala* do
// nuvio-recomendacoes num fio proprio, o websocket da sala (discordws), o
// motor ligado ao player de verdade, os convites que chegam e o que a UI le.
//
// TUDO NO FIO PRINCIPAL nas funcoes abaixo; a rede roda em fio proprio e nunca
// segura um quadro. Sem NV_REC_URL no pacote, ou sem conta social, nada liga.
#ifndef NV_JUNTOS_H
#define NV_JUNTOS_H
#include <SDL2/SDL.h>
#include "juntosmotor.h"
#include "streams.h"

#define JUNTOS_CONVIDADOS_MAX 10
#define JUNTOS_FONTE_ESPERA_MS 8000u

typedef enum {
  JF_OCIOSO = 0,
  JF_PREPARADO,     // host: lobby visible while source prepares paused
  JF_CRIANDO,       // POST /v1/sala no ar
  JF_ENTRANDO,      // POST /v1/sala/entrar no ar
  JF_CONECTANDO,    // websocket abrindo
  JF_DENTRO,
  JF_RECONECTANDO,  // caiu; o video segue pelo ultimo relogio
  JF_AGUARDANDO,    // entrada por codigo esperando o anfitriao aceitar
} JuntosFase;

#ifdef NV_PLAYER_DEBUG
void juntos_teste_sala(int estado);
#endif
int  juntos_disponivel(void);   // pacote com servico social e conta ligada
int  juntos_ativo(void);        // numa sala (de PREPARADO em diante)
int  juntos_no_player(void);    // Sole playback/UI ownership gate, including source retry/switch.
                               // Back clears ownership; only explicit entry/Rejoin restores it.
JuntosFase juntos_fase(void);

// A cada quadro (ilhasinais_passo), com o player aberto ou nao.
void juntos_passo(Uint32 agora);
// Botao de um modal da ilha de chave "juntos:..." (ilhasinais.c entrega).
void juntos_acao(const char *chave, int botao);
void juntos_perfil_trocado(void);

// --- anfitriao ---------------------------------------------------------------------
// "Abrir sala" na folha: guarda o pedido; a sala e criada assim que a fonte
// escolhida estiver preparada e pausada (a impressao precisa da duracao).
void juntos_preparar(const char *imdb, int temporada, int episodio, const char *titulo, const char *poster,
                     const char *const *convidados, int nConvidados, int soAnfitriao);
// Convidar mais gente para a sala aberta (anfitriao).
// TROCAR O TITULO: a busca fecha o player e a pessoa conta como "fora"; este
// pedido lembra que o proximo Assistir e para a sala.
void juntos_trocar_titulo(void);
void juntos_desistir_titulo(void);
int  juntos_trocando_titulo(void);
int  juntos_confirmar_titulo(const char *imdb, int t, int e, const char *titulo, const char *poster);
int  juntos_convidar(const char *const *convidados, int n);   // 1 = sent or queued
int  juntos_controle_anfitriao(int soAnfitriao);   // a trava "So eu controlo"
int  juntos_definir_espera(int seg);               // anfitriao: 10 / 20 / 60 s de espera
int  juntos_pedir_pausa(void);                     // convidado sem controle pede pausa ao anfitriao
int juntos_precisa_auth(void);
const char *juntos_codigo(void);                   // "K7M2QX" da sala aberta ("" sem)

// --- convidado ------------------------------------------------------------------------
void juntos_entrar_id(const char *id);
void juntos_entrar_codigo(const char *codigo);
void juntos_recusar(const char *id);       // "Agora nao" num convite
void juntos_silenciar(const char *de);     // "Nao receber convites de X" ("*" = de ninguem)

// --- ambos --------------------------------------------------------------------------------
void juntos_sair(void);
int  juntos_precarregando(void); // paused preparation, including scheduled start
int  juntos_comecar(void);       // "Comecar" no cartao da sala
int  juntos_encerrar(void);      // anfitriao: "Encerrar sessao"
void juntos_pedir_celular(void); // pede o codigo do QR; a URL sai em juntos_url_celular
int  juntos_pedir_celular_para(const char *celId, const char *celNome); // alvo Companion (L-08/P-16)
void juntos_invalidar_qr(void);  // L-07 (N04): invalida codigo e geracao QR anterior
unsigned juntos_qr_gen(void);    // geracao atual do pedido de QR (descarta respostas velhas)
const char *juntos_bilhete_celular(void); // codigo curto de 8 chars recebido em JSV_CELULAR
const char *juntos_url_celular(void);   // "" ate a sala responder; vale 10 min
Uint32 juntos_url_celular_em(void);     // SDL_GetTicks() quando o QR chegou (validade 10 min)
unsigned juntos_sessao_gen(void);       // geracao monotonica da sessao/sala (descarta respostas velhas)
const char *juntos_alvo_celular_nome(void); // destinatario pendente da sala/geracao atual
void juntos_confirmar_envio_celular(const char *celNome, int ok); // P-16: confirma envio ao Companion
int  juntos_confirmar_envio_celular_sessao(const char *sid, unsigned sessGen,
                                           const char *celNome, int ok);
int  juntos_entregar_bilhete_celular(const char *sid, unsigned sessGen, const char *cod,
                                     const char *destFallback,
                                     int (*enviarFn)(const char *salaId, const char *codigoCel, const char *celId));
int  juntos_celular_enviado_confirmado(char *celNomeDst, size_t cap);
void juntos_limpar_envio_celular(void);
int  juntos_conexao_caiu(void);         // 1 no lobby ou player congelado sem conexao (T28b / P-10..P-11)
int  juntos_reconectando(void);         // 1 enquanto tenta reconectar no lobby/sessao (T28a / P-08)
int  juntos_reconectar_em_voo(void);    // 1 enquanto requisicao de reconexao esta ativa (anti-repeticao)
int  juntos_consumir_reconectado(void); // 1 uma vez ao concluir reconexao (P-09)
void juntos_tentar_reconectar(void);    // tenta reconectar agora a partir de T28b / P-11 (ignora se em voo)
// Moderacao N13/N14 (P-03) e sucessor confirmado (P-07/P-14)
int  juntos_remover_membro(const char *quem);
int  juntos_passar_controle(const char *quem);
int  juntos_sucessor_confirmado(char *nomeDst, size_t nomeCap);
// Prazos monotonicos N05 (P-12/P-13) e N02 (P-14/P-15) separados de toasts comuns
int  juntos_n05_estado(uint64_t agoraMs, uint64_t *restanteSeg, char *quemId, size_t idCap,
                       char *nome, size_t nomeCap);
int  juntos_n02_estado(uint64_t agoraMs, uint64_t *restanteSeg, char *antigoHost, size_t hostCap,
                       int *paraMim);
int  juntos_n02_posse_confirmada(void);
int  juntos_comecar_sem_esperar(void);  // P-13: "Comecar sem <Nome>"
int  juntos_perfil_infantil(void);      // P-20/P-21: perfil infantil efetivo
// Trava de serie T41 (P-22/P-23): sai da sala e guarda bloqueio ate resposta de licenca
void juntos_sair_por_trava(const char *imdb, int t, int e, const char *donoNome);
int  juntos_trava_bloqueado(char *imdb, size_t ni, int *t, int *e, char *donoNome, size_t nd);
void juntos_trava_pedir_licenca(void);
void juntos_trava_resposta_licenca(int aprovada);
int  juntos_trava_pode_reproduzir(void);
void juntos_trava_limpar(void);

// --- app.c: abrir o titulo da sala e escolher a fonte pela impressao ---------------------
// 1 uma vez quando a sala pede que o app abra um titulo (o convidado entrou,
// ou a sala trocou de episodio). `alvo` = "tt..." ou "tt...:T:E".
int  juntos_pediu_abrir(char *imdb, size_t ni, int *temporada, int *episodio, char *titulo, size_t nt,
                        char *poster, size_t np);
// 1 enquanto a fonte deste titulo deve sair da impressao da sala.
int  juntos_escolhendo_fonte(void);
// Com a lista do alvo: o indice a tocar, ou -1 para esperar mais addons.
// `desdeMs` = quando a lista comecou a chegar.
int  juntos_escolher_fonte(const Stream *lista, int n, Uint32 agora, Uint32 desdeMs);
// Reuse the room fingerprint when the existing VOD watchdog retries.
void juntos_preferir_reserva(void);
int  juntos_pediu_trocar_fonte(void);

// --- player.c ---------------------------------------------------------------------------
// A pessoa pausou/continuou (OK, PAUSE). 1 = a sala cuidou (o player nao mexe
// no estado local; quem pausa e o motor, pelo relogio da sala).
int  juntos_ao_alternar(int tocandoAgora);
// A pessoa buscou (fim do avanco, pular abertura). 1 = a sala cuidou.
int  juntos_ao_buscar(double seg);
// O player pediu o proximo episodio. 1 = a sala cuidou (todos vao juntos).
int  juntos_ao_proximo(const char *alvo);
// Zero = rejeitado. Positivo = pedido enviado, confirmado apenas por JSV_EPISODIO.
int juntos_titulo_confirmado(void);
int juntos_escolher_titulo(const char *imdb, int t, int e, const char *titulo, const char *poster);
// Back leaves playback while preserving membership; explicit Leave ends it.
int  juntos_ao_voltar(void);
// Reacquire only after an explicitly selected in-session replacement opens.
void juntos_retomar_player(int escolherFonte);

// --- leitura para a UI (juntosui.c) -----------------------------------------------------
const JsMotor *juntos_motor(void);     // NULL fora de sala
const char *juntos_titulo(void);
const char *juntos_id(void);
int juntos_reentrar(void);
int juntos_banner(void);
void juntos_banner_dispensar(void);
// Source choice is distinct from transport/buffering progress.
int juntos_aguarda_fonte(void);
void juntos_fonte_escolhida(void);
// Marca que nenhuma fonte casou/carregou para o titulo ou episodio atual.
void juntos_marcar_sem_fonte(void);
// Anfitriao cancelou a folha inicial de fontes em JF_PREPARADO; sai do preparo sem iniciar sala.
void juntos_cancelar_preparo(void);
// Marca o titulo atual da sala com DIARIO_F_JUNTOS no diario do perfil local (sem alterar comPerfis).
void juntos_registrar_diario(void);
int  juntos_sou_anfitriao(void);
int  juntos_pode_controlar(void);

#endif
