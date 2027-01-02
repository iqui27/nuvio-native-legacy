// Progresso de reproducao: o registro local, com identidade e tempo.
//
// Ate agora o progresso vivia em progresso.txt como "imdb pos dur [temp ep]",
// escrito por catalogo.c. Faltavam tres coisas, e cada uma custava dado
// (PLANO-PROGRESSO.md, Parte 1):
//
//   1. A CHAVE. O web e o tvOS identificam a linha no servidor por
//      `progress_key` = "tt123_s4e9"; este app mandava "tt123:4:9". O servidor
//      faz upsert por essa chave, entao a mesma cena virava DUAS linhas.
//   2. O TEMPO. Sem `last_watched` nao ha como saber se o que veio do servidor
//      e mais novo que o que esta no disco. O ciclo de sync puxa antes de
//      empurrar (certo) e aplicava o remoto ANTIGO por cima do local recem-
//      assistido — a posicao voltava ate o ciclo seguinte.
//   3. O PENDENTE. Uma linha que ESTE aparelho escreveu e ainda nao empurrou
//      vence qualquer coisa que o servidor devolva. E a regra do tvOS
//      (`isPendingPush`), e e o que fecha o item 2 sem relogio sincronizado.
//
// O arquivo continua sendo UM (progresso.txt em dados_dir()), agora com coluna
// de perfil: puxar o perfil 2 nao pode escrever por cima do que o perfil 1
// gravou, e o logout apaga tudo de uma vez sem precisar enumerar perfis.
//
// O formato antigo e lido e migrado na primeira gravacao. Linhas antigas
// entram como pendentes locais; series V2 recebem um marcador separado para
// corrigir o video_id sem bloquear um pull cloud mais novo.
//
// Este modulo nao conhece catalogo nem rede. catalogo.c so recebe o resultado
// para atualizar itens[]; syncprog.c so le pendentes e aplica remotos.
// Seguro entre fios: toda chamada publica toma um mutex.
#ifndef NV_PROGRESSO_H
#define NV_PROGRESSO_H

#define PROG_MAX 480   // todas as linhas, todos os perfis

typedef struct {
  int  perfil;
  char chave[48];       // progress_key, igual ao web: "tt123_s4e9" ou "tt123"
  char contentId[48];   // titulo puro, sem ":temp:ep" ("tt...", "kitsu:41370", "tmdb:t1399")
  char videoId[64];     // id exato do episodio publicado pelo metadata; vazio em filmes/legado
  int  videoIdPendente;  // migracao de ID; nao representa escrita local mais nova
  char tipo[8];         // "movie" | "series"
  int  temporada, episodio;   // 0 quando filme
  double posSeg, durSeg;
  long long lastWatchedMs;    // 0 = desconhecido (linha migrada)
  int  pendente;              // 1 = escrito aqui, ainda nao empurrado (vence pull remoto)
  // COMO ESTA POSICAO FOI ALCANCADA (#205), so deste aparelho e nao
  // sincronizado: 1 tocando, 0 por seek, -1 desconhecido (linha antiga ou vinda
  // do servidor) — vale como 1, como antes da #205. Descreve ESTA posSeg.
  int  tocou;
} ProgRegistro;

// A confirmed local checkpoint remains resumable even early in a long movie.
static inline int prog_inicio_continuar(const ProgRegistro *r, int pctMinimo) {
  return r->posSeg * 100.0 >= r->durSeg * pctMinimo ||
         (pctMinimo == 1 && r->tocou == 1 && r->posSeg >= 30.0);
}

// Chave no formato do web (toProgressKey): "%s_s%de%d" quando temporada >= 0 e
// episodio > 0; senao so o contentId. `contentId` pode vir com ":temp:ep" no
// fim (id composto do Trakt) — e cortado.
void prog_chave(char *dst, unsigned n, const char *contentId, int temporada, int episodio);

// Corta um id composto ("tt123:4:9") no primeiro ':'. Se `temporada`/`episodio`
// nao forem NULL e o id trouxer os dois numeros, preenche-os.
void prog_content_id(char *dst, unsigned n, const char *imdb, int *temporada, int *episodio);

// Registros do PERFIL ATIVO, do mais recente para o mais antigo. Devolve quantos.
int  prog_ler(ProgRegistro *saida, int max);

// O item mais recente AINDA NAO TERMINADO de um perfil qualquer (ativo ou nao),
// pelos mesmos limites de "Continuar assistindo": duracao >= 60 s, entre 1% e
// `pctConcluido` (ajustes_cw_concluido), e fora do que a pessoa tirou da fileira
// (prog_marcar_removido). Le so o disco/cache local. 1 se achou.
int  prog_continuar_de_perfil(int perfil, int pctConcluido, ProgRegistro *saida);
// Idem, com o piso do Continuar (ajustes_cw_minimo, #326); o de cima e este com piso 1.
int  prog_continuar_de_perfil_min(int perfil, int pctMinimo, int pctConcluido, ProgRegistro *saida);

// Copia para `saida` o registro do perfil ativo com essa chave. 1 se havia.
// Copia, e nao ponteiro: dois fios leem aqui, e um ponteiro para o cache
// interno valeria so ate a proxima escrita do outro.
int  prog_por_chave(const char *chave, ProgRegistro *saida);

// Escrita LOCAL (player ao fechar, botao do olho, pos-play). `imdb` pode ser
// composto; temporada/episodio explicitos ganham dos que vierem no id.
// Marca pendente e lastWatched = agora. Recusa durSeg <= 1 (ruido do player),
// tempos nao finitos ou que nao caibam em milissegundos inteiros para o sync.
// `tocou` e o de ProgRegistro, sempre informado por quem grava a posicao.
// Devolve 1 quando gravou.
// Em serie, um `imdb` composto pode ser o video_id exato publicado pelo metadata.
int  prog_gravar_local(const char *imdb, int temporada, int episodio,
                       double posSeg, double durSeg, int tocou);

// Mesma chave da obra, com o video_id exato do episodio separado.
int  prog_gravar_local_video(const char *imdb, int temporada, int episodio,
                             double posSeg, double durSeg, int tocou,
                             const char *videoId);

// `tocou` do registro local do FILME (perfil ativo); -1 sem registro. 0 segura
// o selo de progresso >= 90% (cat_visto).
int  prog_tocou(const char *imdb);

// Aplicacao de uma linha REMOTA (pull). Regra: local pendente vence; senao o
// mais novo vence; empate mantem o local. `r->perfil` e ignorado — vale o
// perfil ativo. Devolve 1 quando aplicou (o chamador entao atualiza o catalogo).
int  prog_aplicar_remoto(const ProgRegistro *r);

// Pendentes do perfil ativo, para o push. Devolve quantos.
int  prog_pendentes(ProgRegistro *saida, int max);

// Depois de um push com sucesso: somente os registros enviados que ainda
// tem o mesmo instante, posicao e duracao deixam de ser pendentes. O perfil
// vem da copia enviada, pois pode ter mudado durante a viagem.
void prog_confirmar_empurrados(const ProgRegistro *enviados, int n);

// Confirmacao imediata por chave, mantida para compatibilidade. Pedidos de
// rede devem usar prog_confirmar_empurrados com sua copia anterior ao envio.
void prog_marcar_empurrados(const char *const *chaves, int n);

void prog_remover(const char *chave);

// Enquanto ligado, prog_gravar_local* devolve logo que o registro entra na
// memoria (toda leitura ja o ve) e o fsync corre noutro fio. So para o ponto do
// MEIO da reproducao: a saida, o fundo e o encerramento gravam antes de voltar.
void prog_disco_adiado(int ligar);

// Sobe a cada mudanca do que prog_ler, prog_removido_vence e prog_oculto_vence
// respondem. Barata: quem deriva algo do progresso so refaz quando ela muda.
unsigned prog_revisao(void);

// "TIRADO DE CONTINUAR ASSISTINDO EM <instante>". prog_remover so APAGA a linha
// local, e o Trakt/Simkl/conta so esquecem o item quando o DELETE deles chega:
// uma refacao da fileira que le o remoto antes disso (fio de
// desc_refazer_continuar em voo, ou o ciclo seguinte com o servidor atrasado)
// trazia o card de volta. Este registro, carimbado com prog_agora_ms(), e o
// "registro local mais novo vence" para a remocao: um item remoto com instante
// MAIS VELHO que ele fica fora; um MAIS NOVO (assistiu de novo em outro
// aparelho) volta. `imdb` pode ser composto; vale a OBRA (id antes do ':').
void prog_marcar_removido(const char *imdb);

// 1 quando a remocao de `imdb` (obra, perfil ativo) vence um item cujo instante
// conhecido e `instanteMs` (0 = desconhecido, e perde). Um registro LOCAL da
// mesma obra gravado depois da remocao (assistiu de novo aqui) tambem derruba
// a remocao. 0 quando nunca foi removido.
int  prog_removido_vence(const char *imdb, long long instanteMs);

// "OCULTO DE CONTINUAR ASSISTINDO", em disco (#203): vale para o item "A seguir",
// que nao tem ponto de retomada para apagar. Mesma regra de instante de
// prog_removido_vence, mas SOBREVIVE ao reinicio. Volta quando ha episodio NOVO.
void prog_ocultar_continuar(const char *imdb);
// 1 quando `imdb` (obra, perfil ativo) continua oculto para um item de instante
// `instanteMs`. Nao altera nada.
int  prog_oculto_vence(const char *imdb, long long instanteMs);
// Se a obra estava oculta e `instanteMs` a desfaz (episodio novo), apaga o
// registro e devolve 1: quem chama desfaz tambem o oculto do Trakt.
int  prog_oculto_soltar(const char *imdb, long long instanteMs);

// "ADIAR POR 7 DIAS": um filtro de EXIBICAO da fileira Continuar assistindo,
// nesta TV e neste perfil (cwadiado.txt: obra, tipo, instante). O item segue no
// catalogo com o ponto dele, fonte das outras copias; quem desenha ou oferece a
// fileira pula o que prog_adiado_vence responde 1. Nada vai as contas nem ao
// Farol. Volta ao vencer o prazo, ao assistir aqui ou com progresso mais novo;
// episodio que so estreou nao traz. `vistoMs` e o instante do ponto do cartao
// (retomadoMs; 0 = sem). Devolve o instante da volta, ou 0 se nao gravou.
#define PROG_ADIAR_MS (7LL * 24 * 60 * 60 * 1000)
long long prog_adiar_continuar(const char *imdb, const char *tipo, long long vistoMs);
void prog_adiar_desfazer(const char *imdb, const char *tipo);
// Marcar como assistido/nao assistido sem tocar: o adiamento continua, e o
// instante da marcacao (que volta das contas) nao conta como progresso novo.
void prog_adiar_marcou(const char *imdb, const char *tipo);
// Ponto gravado por marcacao: posicao nao alcancada, no fim ou no zero.
static inline int prog_marca_manual(double posSeg, double durSeg, int tocou) {
  return tocou < 0 && (posSeg <= 0 || posSeg >= durSeg);
}
// Temporada nova do Simkl: 1 = serie adiada para quem a viu ate vistoMs.
int  prog_adiado_serie(const char *imdb, long long vistoMs);
// 1 = esta obra, com um ponto deste instante, esta adiada agora.
int  prog_adiado_vence(const char *imdb, const char *tipo, long long instanteMs);
// Idem, para um cartao com a porcentagem: no meio do video nao ha folga de eco.
int  prog_adiado_vence_em(const char *imdb, const char *tipo, long long instanteMs, int pct);
// Muda quando o conjunto adiado muda, inclusive ao vencer; 0 = nada adiado.
// So no fio de desenho.
unsigned prog_adiado_rev(void);

// QUEM QUER SABER quando a pessoa tira algo do Continuar (prog_marcar_
// removido ou prog_ocultar_continuar), chamado no fio de quem gesturou, fora
// do mutex — o Farol le como recusa leve (farolsinal.c). `imdb` pode ser
// composto. Um ouvinte so; NULL desliga.
void prog_ao_retirar(void (*fn)(const char *imdb));

// Apaga o arquivo inteiro, todos os perfis. Chamar no logout, junto de
// sync_esquecer_usuario.
void prog_esquecer_tudo(void);

// Descarta o cache; a proxima leitura relê o disco. Chamar quando dados_dir()
// ou o perfil ativo mudam.
void prog_invalidar(void);

// Relogio, em ms desde a epoca. Substituivel para teste.
long long prog_agora_ms(void);
void prog_definir_relogio(long long (*relogio)(void));

#endif
