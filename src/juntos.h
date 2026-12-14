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
int  juntos_pode_convidar_amigos(void);
int  juntos_convidar(const char *const *convidados, int n);   // 1 = enfileirado
int  juntos_convite_confirmado(const char *id);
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
void juntos_pedir_celular_para(const char *celId); // convite individual do player
const char *juntos_bilhete_celular(const char **celId); // URL e destinatário do mesmo pedido
const char *juntos_url_celular(void);   // "" ate a sala responder; vale 10 min
Uint32 juntos_url_celular_em(void);     // SDL_GetTicks() quando o QR chegou (validade 10 min)
int  juntos_conexao_caiu(void);         // 1 no lobby congelado sem conexao (T28b)
int  juntos_reconectando(void);         // 1 enquanto tenta reconectar no lobby/sessao (T28a)
void juntos_tentar_reconectar(void);    // tenta reconectar agora a partir de T28b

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
void juntos_escolher_titulo(const char *imdb, int t, int e, const char *titulo, const char *poster);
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
