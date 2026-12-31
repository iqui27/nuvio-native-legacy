// Perfis da conta.
//
// Tudo que o sync pede leva `p_profile_id`. Sem escolher um perfil o app
// sincronizaria o perfil 1 sempre — e numa conta de familia isso significa
// mostrar a lista de outra pessoa e, pior, ESCREVER o progresso dela. Por isso
// os perfis vem antes de qualquer outra superficie.
//
// O DONO DA CONTA nao e necessariamente quem logou: `get_sync_owner` devolve o
// id de quem realmente possui os dados (conta compartilhada). MEDIDO: a RPC
// existe e responde uma string JSON crua com o uuid. A leitura da tabela de
// addons filtra por ESSE id, nao pelo `sub` do token.
#ifndef NV_PERFIS_H
#define NV_PERFIS_H
#include <stdint.h>

#include <stddef.h>

#define CONTA_PERFIL_MAX 8

typedef struct {
  int  indice;          // profile_index (1..n) — e o que vai em p_profile_id
  char nome[64];
  char corHex[10];      // avatar_color_hex, "#1E88E5"
  // MEDIDO nesta conta: `avatar_url` vem NULO e o `avatar_id` ("avatar_lalo")
  // so vira imagem pela tabela `avatars`, que NAO existe neste servidor
  // (PGRST205). Ou seja: quando nao ha url, nao ha foto para buscar — o
  // circulo com a inicial e a representacao, nao um remendo.
  char avatarUrl[300];
  // profile_background_url: a arte de FUNDO deste perfil, do mesmo
  // `mapProfileRow` (secao 1.5 do PLANO-CONTA-SYNC). E o que da a cada perfil
  // uma tela propria em vez de uma grade de circulos coloridos. Como o avatar,
  // e uma URL baixada pelo tex_cache — nenhuma arte de pessoa entra no pacote,
  // que e o que a checagem de tools/arm.sh existe para impedir.
  char fundoUrl[300];
  int  primario;        // is_primary
  int  temPin;          // veio de sync_pull_profile_locks
  int  travaConfirmada; // 1 somente quando este slot pertence ao snapshot completo
  // uses_primary_addons: source for perfis_ativo_addons().
  int  usaAddonsDoPrimario;
  int  usaPluginsDoPrimario; // Independent uses_primary_plugins server column.
} ContaPerfil;

// Busca os perfis e o dono. BLOQUEIA — chamar do fio de sync.
// Devolve quantos achou. Zero NAO e erro: conta nova pode nao ter perfil
// nenhum criado, e nesse caso o app opera com o perfil 1 implicito.
int perfis_puxar(void);
// Dispatch-time identity: responses from an older visit are discarded.
int perfis_puxar_sessao(uint64_t sessao, const char *usuario, const char *jwt);

int           perfis_n(void);
const ContaPerfil *perfis_item(int i);
// O perfil em vigor, ou NULL quando a lista ainda nao chegou.
const ContaPerfil *perfis_item_ativo(void);
const char   *perfis_dono(void);        // uuid de get_sync_owner; "" se nao veio

// ContaPerfil ativo. Persistido em disco: reescolher a cada arranque seria uma
// pergunta que o app ja sabe responder.
int  perfis_ativo(void);                // profile_index; 1 quando nada escolhido
// O ADMINISTRADOR (2.1): o perfil principal da conta (is_primary), ou o 1 quando
// a conta nao traz nenhum. Nao e escolhivel.
int  perfis_principal(void);
// O perfil de onde SAEM OS ADDONS: igual a perfis_ativo(), exceto quando o
// perfil herda os do primario (uses_primary_plugins), e ai e 1.
int  perfis_ativo_addons(void);
void perfis_definir_ativo(int indice);
// A confirmed opening starts a new live session, including reopening the same
// profile. Saved data belongs to the profile; asynchronous results also belong
// to this particular visit. Publication guards never cover network requests.
uint64_t perfis_sessao_geracao(void);
// Account boundaries invalidate workers without confirming or bypassing a PIN.
void perfis_invalidar_sessao(void);
// Token refresh (HTTP 401 on same account) advances sessaoGeracao for screen
// recovery without invalidating an active edit on the same account identity.
void perfis_invalidar_token(void);
uint64_t perfis_identidade_geracao(void);
int perfis_identidade_atual(uint64_t geracao);
int perfis_sessao_atual(uint64_t geracao);
// FONTES: valem para a conta e o perfil, nao para um token. A sessao capturada
// continua valida depois de um 401 renovado; trocar de conta, de perfil ou sair
// a invalida. Destravar com perfis_sessao_destravar. A base identifica o dono e
// nao muda na renovacao: serve para comparar, nunca para pedir a rede da conta.
int perfis_fonte_atual(uint64_t geracao);
int perfis_fonte_travar(uint64_t geracao);
uint64_t perfis_fonte_base(void);
int perfis_sessao_travar(uint64_t geracao);
// Para o fio da UI: 1 = travou, 0 = sessao vencida, -1 = tentar no proximo quadro.
int perfis_sessao_tentar(uint64_t geracao);
void perfis_sessao_destravar(void);
// Called on the UI thread before changing the active identity. Playback can
// finish and save progress under the profile that is leaving.
void perfis_ao_abrir_sessao(void (*antes)(void));
// Le do disco o perfil ativo E A LISTA DE PERFIS DA ULTIMA SESSAO. Chamar uma
// vez no arranque, antes de app_iniciar.
//
// A LISTA TAMBEM E CACHEADA, e nao so o indice ativo. Sem ela a tela de escolha
// nao tem o que desenhar antes de o sync responder: so poderia aparecer
// segundos depois, POR CIMA de uma home ja visivel — que e como ela se
// comportava. Com o cache ela abre no PRIMEIRO quadro, com os nomes e as cores
// certos, e o sync so confirma. O arquivo e do usuario, mora na pasta de dados
// e some em perfis_esquecer() junto com o resto.
void perfis_carregar_ativo(void);

// 1 quando a tela de escolha tem uma pergunta DE VERDADE a fazer nesta sessao.
//
// A regra, e o porque de cada linha:
//   - nenhum perfil      -> 0. Conta nova opera com o perfil 1 implicito;
//                           perguntar seria uma tela sem resposta possivel.
//                           Vale tambem para quem NAO tem conta: sem sessao
//                           nao ha lista, entao nada aparece.
//   - um perfil, sem PIN -> 0. Uma pergunta com uma resposta so nao e pergunta,
//                           e numa TV ela custa um clique a cada abertura.
//   - um perfil COM PIN  -> 1. A trava existe justamente para o aparelho nao
//                           abrir o perfil sozinho; pular aqui seria desliga-la.
//   - dois ou mais       -> 1 por padrao, UMA VEZ POR SESSAO. A opcao local
//                           Remember last profile pode manter um perfil salvo,
//                           ainda existente e sem PIN, sem confirmar a sessao.
//                           Numa TV de sala quem liga o
//                           aparelho hoje nao e necessariamente quem o desligou
//                           ontem, e herdar a escolha de ontem em silencio e
//                           exatamente o que faz o app gravar o progresso no
//                           perfil errado.
//
// "Uma vez por sessao" e o que separa isto de um obstaculo: depois de escolher
// — ou de dispensar com o Voltar — ela devolve 0 pelo resto da execucao, entao
// voltar para a home nunca reabre a pergunta.
int  perfis_precisa_escolher(void);

// A MESMA condicao, SEM a bandeira de sessao: 1 quando a lista de agora nao
// oferece escolha nenhuma (zero perfis, ou um so e destravado).
//
// Existe porque a tela tambem e aberta DE PROPOSITO pelo "trocar de perfil" do
// menu. Ali a bandeira de sessao ja esta ligada, entao perguntar
// perfis_precisa_escolher() faria a tela se dispensar sozinha no quadro
// seguinte. Duas funcoes e nao duas copias da regra: esta e a regra, e
// perfis_precisa_escolher() e ela mais a bandeira.
int  perfis_sem_escolha(void);
// A tela se dispensou por perfis_sem_escolha(): nao perguntar de novo enquanto
// uma revalidacao da mesma identidade ainda nao respondeu.
void perfis_sem_escolha_manter(void);
// Device-local opt-in (Matis94, Nuvio_webOS_2.0.8.6): reuse an existing
// unlocked saved profile at startup. Never confirms a PIN or suppresses an
// explicit Switch profile request.
void perfis_lembrar_ultimo_configurar(int ligado);
// 1 apenas enquanto a abertura automática do arranque é elegível: nenhuma
// escolha foi feita nesta sessão, o opt-in está ligado e o perfil gravado
// existe e está destravado no snapshot de PIN confirmado. O "trocar de perfil"
// explícito nunca satisfaz isto.
int perfis_arranque_automatico_pronto(void);
// Marca a dispensa automática já confirmada sem transformá-la em escolha
// explícita: ela atravessa apenas a janela de revalidação do sync e volta a
// exigir escolha se a lista confirmada remover ou proteger o perfil lembrado.
void perfis_arranque_automatico_manter(void);

// 1 quando o Voltar pode dispensar a tela sem escolha explicita: ha um perfil
// gravado da sessao anterior E ele nao esta atras de um PIN. Sem esta segunda
// condicao o Voltar contornaria a trava.
int  perfis_pode_dispensar(void);

// Confirma o perfil que ja estava gravado, sem reescrever o arquivo. E o que o
// Voltar faz: encerra a pergunta desta sessao mantendo a resposta de ontem.
void perfis_manter_ativo(void);
// Return to the picker when the selected profile no longer exists.
void perfis_exigir_escolha(void);

// Qual SLOT (0..n-1 da lista, nao o profile_index) a tela comeca focando: o do
// perfil ativo, ou 0 quando ele nao esta mais na lista. Abrir a tela com o
// cursor no primeiro perfil sugeriria que a escolha se perdeu.
int  perfis_indice_sugerido(void);

// O que a tela deve fazer ao apertar OK sobre o slot `i`. Existe como funcao
// separada — em vez de um `if (p->temPin)` dentro da tela — porque e a regra
// que um teste sem SDL consegue provar.
typedef enum {
  PERFIL_ACAO_NADA = 0,   // slot que nao existe
  PERFIL_ACAO_ENTRAR,     // pode entrar direto
  PERFIL_ACAO_PIN,        // travado: pedir o PIN antes
  PERFIL_ACAO_BLOQUEADA   // o estado do PIN ainda nao foi confirmado
} PerfilAcao;
PerfilAcao perfis_acao(int i);
int perfis_pin_snapshot_confirmado(void);
// O cache so deixa de ser tratado como protegido depois de um snapshot completo.
int perfis_acesso_protegido(const ContaPerfil *p);
// pinConfirmado so e verdadeiro apos uma verificacao de PIN bem-sucedida.
int perfis_entrada_autorizada(int i, int pinConfirmado);

// 1 quando sync_pull_profile_locks confirmou o snapshot com o slot `indice`.
int  perfis_trava_confirmada(int indice);
// 1 apenas para slot existente, adulto, autorizado a personalizar, com trava
// confirmada pela conta e sem PIN local/remoto.
int  perfis_sofa_elegivel(int indice);

// Valida o PIN de um perfil travado. BLOQUEIA.
//
// TRES respostas, e a terceira e o motivo de isto nao ser um booleano:
//    1  o servidor aceitou
//    0  o servidor recusou — o PIN esta errado
//   -1  nao deu para perguntar (sem rede, ou o servidor respondeu erro)
//
// Juntar -1 com 0 faz a TV sem rede dizer "PIN incorreto" a quem digitou o PIN
// certo, e manda essa pessoa tentar de novo para sempre.
int  perfis_verificar_pin(int indice, const char *pin);

// --- CRIAR, EDITAR E REMOVER (2.1) -----------------------------------------
//
// O contrato e o do app oficial, lido no app mobile que ja faz tudo isso
// (ProfileRepository.kt):
//
//   criar/editar: RPC sync_push_profiles, corpo
//     { "p_client_max_profiles": <teto do cliente>, "p_profiles": [ ... ] }
//   com a lista INTEIRA (os que existem + o novo/renomeado), cada um como
//     { profile_index, name, avatar_color_hex, uses_primary_addons,
//       uses_primary_plugins, avatar_id, avatar_url }.
//   remover: RPC sync_delete_profile_data, corpo { "p_profile_id": N }.
//
// A TV nao guarda avatar_id (a leitura resolve o id em URL na hora, ver
// avatarOficial em perfis.c), entao o push manda avatar_id null e a URL ja
// resolvida em avatar_url: a foto e a mesma em qualquer aparelho.
// Preserve add-on and plugin inheritance independently.
typedef struct {
  int  indice;          // profile_index (1..CONTA_PERFIL_MAX)
  char nome[64];
  char corHex[10];
  char avatarUrl[300];  // vazio -> null (sem foto, o circulo com a inicial)
  int  usaAddons;       // uses_primary_addons
  int  usaPlugins;      // uses_primary_plugins
} PerfisPush;

// O MENOR indice 1..CONTA_PERFIL_MAX fora da lista, ou 0 quando nao ha: o
// buraco e preenchido antes de crescer, a mesma conta do app oficial.
int  perfis_indice_livre(void);

// Copia a lista atual para o formato do push (a base de um criar/renomear).
// Devolve n; 0 quando nao ha lista.
int  perfis_push_atuais(PerfisPush *dst, int max);

// Monta o corpo de sync_push_profiles com a lista inteira. Separado do envio
// para o teste sem rede provar o corpo; devolve 1 quando coube.
int  perfis_push_corpo(const PerfisPush *l, int n, char *dst, size_t tam);

// Envia a lista (BLOQUEIA — chamar de um fio, como o PIN). 1 aceito,
// -1 sem rede. Depois de aceito, quem chamou re-puxa (perfis_puxar).
int  perfis_push_lista(const PerfisPush *l, int n);

// Apaga o perfil da conta (BLOQUEIA — fio). 1 aceito, -1 sem rede.
int  perfis_remover(int indice);
#ifndef __cplusplus
#include <pthread.h>
#include <stdatomic.h>
// A edição usa a identidade capturada ao enviar e só publica enquanto o modal estiver ativo.
int perfis_editar_sessao(uint64_t identidade, const char *usuario, const char *jwt,
                         const PerfisPush *l, int n, int apagar, const atomic_uint *geracao,
                         unsigned esperada, pthread_mutex_t *trava);
// Repete apenas a leitura de uma edição aceita, com a mesma guarda de publicação.
int perfis_reler_edicao(uint64_t sessao, const char *usuario, const char *jwt,
                        const atomic_uint *geracao, unsigned esperada, pthread_mutex_t *trava);
#endif

// Esquece os perfis, o dono e a escolha gravada. Chamado ao SAIR: manter a
// escolha faria a conta seguinte comecar sincronizando o `p_profile_id` da
// conta anterior — ou seja, ESCREVENDO progresso no perfil errado.
void perfis_esquecer(void);

#endif
