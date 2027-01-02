// Interface de reproducao nativa, seguindo o Nuvio oficial.
// O video e fornecido por video.c na LG; no Mac ha somente a interface.
#ifndef NV_PLAYER_H
#define NV_PLAYER_H

void player_modo_canal_tentativa(int modo);
int player_modo_canal_usado(void);

// VideoLegendaEstilo vem daqui: o estilo da legenda e guardado nas
// preferencias do player, mas quem o define e o modulo de video.
#include "video.h"
#include "playmotivo.h"
#include "catalogo.h"
#include "farolerro.h"
#include "player_recuperacao.h"
#ifdef NV_ANDROID
#include "streams.h"
#endif
#include "aovivo.h"
#include <SDL2/SDL.h>

// Abre a reproducao do titulo `indiceCatalogo` (indice circular, igual ao do
// catalogo). Titulo, logo, sinopse e arte saem dali.
//
// Com NULL, aguarda a consulta de fontes; nao simula uma reproducao.
void player_abrir(int indiceCatalogo, const char *url);
// A chamada imediatamente anterior à abertura identifica uma intenção nova.
// As tentativas automáticas não repetem o pedido nem reiniciam o cronômetro.
typedef enum { PLR_INICIO_ASSISTIR, PLR_INICIO_RETOMAR, PLR_INICIO_PROXIMO,
               PLR_INICIO_EPISODIO, PLR_INICIO_SALA, PLR_INICIO_BIBLIOTECA,
               PLR_INICIO_GUIA, PLR_INICIO_REPARO } PlrEntrada;
void player_inicio_pedido(Uint32 inicio, PlrEntrada entrada, int preparado, int emCurso);
void player_inicio_cancelar(void);
void player_inicio_conferencia(int conferindo);
void player_inicio_falha(void);
void player_inicio_decisao(int parcial);
// Medicao do Play (playmotivo.h): nada disto muda a reproducao.
void player_inicio_manter(void);   // a proxima reabertura continua a mesma intencao
void player_inicio_soltar(void);   // a reabertura falhou: conclui a observacao
void player_inicio_saida(PlaySaida s);
void player_inicio_folha(void);
void player_inicio_motivo(PlayMotivo m);
#if NV_QUALIDADE_ADAPTAVEL
void player_inicio_qualidade(PlayMotivo m);   // motivo e carga nova, antes de reabrir
#endif
// A3: o logo e o Play do detalhe neste quadro; a abertura que comeca logo
// depois parte deles (o logo vai ao centro, o Play vira o anel).
void player_morph_de(GfxRect logo, GfxRect play);
// Logo depois dela: a linha de progresso da pagina (0..1), que vira o anel no lugar do Play.
void player_morph_linha(GfxRect trilho, float pct, const float cor[3]);
void player_definir_episodio(int temporada, int episodio);
int player_reassistindo(void);
void player_rewatch(int sim); // 0: retomada normal mesmo com reprise ativa
// Abre sem retomar (API legada: Minha Noite passiva, cenas, partes, Juntos).
// NAO guarda o ponto antigo: a sessao grava o ponto novo, mesmo abaixo dele.
void player_do_inicio(void);
// START OVER CONFIRMADO: player_do_inicio + o guarda do ponto antigo (nenhum
// ponto de persistencia grava abaixo dele ate a sessao passar dele).
void player_recomecar(void);
// 1 = o guarda do Start over desta sessao ainda vale (nao passou do ponto antigo).
int  player_recomeco_ativo(void);
// 1 = o ponto do arquivo (partes.h) nao pode descer agora: o guarda do Start
// over, ou o ponto salvo que nao coube numa fonte mais curta.
int  player_guarda_arquivo(void);
// 1 = a sessao aberta tocou de fato; *pos = a posicao (s) do arquivo agora.
int  player_tocou_real(double *pos);
#ifdef NV_SHOT_HOOKS
// Capturas: o ponto antigo guardado pelo Start over (sessao normal) e o guarda.
int player_shot_recomeco(double *pos, double *dur);
int player_shot_recomeco_segura(double pos, double dur);
// A fracao do ponto antigo (registro local ou, sem ele, o % do catalogo); -1 sem guarda.
double player_shot_recomeco_frac(void);
void player_shot_tocou(const char *url, double pos, double dur);
// O checkpoint local de 30 s (gravarProgressoParcial), com as guardas de sempre.
void player_shot_checkpoint(void);
#endif
// O parcial da reassistida gravado na saida: `doInicio` (sessao do Start over)
// guarda o parcial anterior do mesmo episodio ate `pct` passar dele.
void player_rewatch_parcial_saida(const char *imdb, int t, int e, int pct, int doInicio);
// 1 depois de player_do_inicio nesta abertura ("Do inicio"): sem ponto salvo.
int  player_sem_retomada(void);
// Minha noite (minhanoite.h): sessao aberta pelo canal pessoal. Passiva = nao
// grava progresso, visto, scrobble nem atividade ate player_passivo_assumir.
void player_passivo_armar(void);
void player_passivo_abrir(double fracao);
void player_passivo_assumir(int doInicio);
void player_passivo_repor(int minhaNoite, int passiva);       // depois de player_abrir
int  player_passivo(void);
int  player_minha_noite(void);
int  player_juntos_preparado(void); // first frame and resume applied
// O arquivo tocando e bem mais curto que o titulo (o aviso de duracao viu):
// pode ser uma parte de um filme em partes (partes.h).
int  player_parece_parte(void);
// Cancel duration rejection after confirming the playing file's multipart session.
void player_confirmar_partes(void);
// O aviso de duracao com a acao "Manter esta fonte (OK)" ainda esta no ar.
int  player_aviso_duracao_ativo(void);

// Confirmacao >10% de divergencia de duracao (ligada a duracaook.c e streamfitdur.h).
int  player_duracao_divergente_aberta(void);
int  player_duracao_divergente_info(double *realSeg, double *esperadaSeg, double *diffPct);
void player_duracao_divergente_responder(int manter);

// "So resta outro corte", com o player esperando sem fonte (resolverOutroCorte
// em app.c). A pergunta nao tem prazo; a resposta sai uma vez.
enum { PLR_OUTRO_CORTE_NADA = 0, PLR_OUTRO_CORTE_AUTOMATICO, PLR_OUTRO_CORTE_MANUAL, PLR_OUTRO_CORTE_VOLTAR };
int  player_outro_corte_perguntar(void);   // 0 = nao da para perguntar agora
int  player_outro_corte_aberta(void);
int  player_outro_corte_resposta(void);

// Superficie de audio negociada (Bitstream / MAT / PCM) respeitando o gate por codec.
int  player_audio_superficie(void);
const char *player_audio_superficie_nome(void);

// Auto-failover de variantes de canal ao vivo (4K -> FHD -> HD) com trava anti-loop.
int  player_variante_failover_tentar(const char *motivo);
int  player_variante_tentadas(void);
void player_definir_resolvedor_variante(int (*fn)(const char *id, char *url, size_t n));
// Posicao confiavel para preparar o Android: registro com duracao conhecida,
// coerente com o percentual escolhido. Zero mantem a retomada normal depois
// da duracao real; metadados/reservas nao servem para converter percentual.
#define PLAYER_RETOMAR_MIN_SEG 120.0
double player_regra_retomada_inicial(double posSalva, double durSalva,
                                     int percentual, int concluido);
// F11-25 (P8): exibe Pergunta W1WJJ ("Retomar" / "Do inicio") somente quando
// assistido > 2:00 (> 120 s) e antes de "concluido", respeitando reassistida,
// Minha Noite, partes e Assistir Juntos. <= 120 s inicia direto do comeco.
int player_regra_perguntar_retomar(double posSalva, double durSalva,
                                   int percentual, int concluido,
                                   int semRetomada, int passiva,
                                   int partes, int juntos);
int  player_retomar_pergunta_aberta(void);
// A proxima abertura deste titulo retoma sem perguntar: a pessoa ja escolheu
// "Retomar" (cartao da ilha). Vale para uma abertura; "" ou NULL desfaz.
void player_retomar_decidido(const char *imdb);
// Comecar o proximo play deste titulo (t/e = 0 no filme) em `seg`, sem perguntar.
void player_pedir_posicao(const char *imdb, int t, int e, double seg);
void player_retomar_pergunta_responder(int retomar);
#ifdef NV_ANDROID
// Prepara a mesma retomada do Play sem abrir sessao nem gravar progresso.
int player_precarregar_fonte(int indiceCatalogo, int temporada, int episodio,
                            int indiceFonte, unsigned token);
unsigned player_precarregar_novo_token(void);
int player_precarregar_proxima_fonte(int indiceCatalogo, int temporada, int episodio,
                                    const Stream *fonte, unsigned token);
int player_precarregar_estado(unsigned token);
void player_precarregar_cancelar(unsigned token);
void player_precarregar_adotar(unsigned token);
#endif
void player_episodio_atual(int *temporada, int *episodio);
unsigned player_reproducao_seq(void);
// Muda também ao substituir a fonte do mesmo título. Identifica prévias obsoletas.
unsigned player_fonte_geracao(void);
void player_aprender_creditos(void);
int player_indice(void);
const char *player_linha_episodio(void);
int player_pediu_fontes(void);
int player_pediu_sense(void);
// Os engasgos que a linha do Sense no painel de pausa conta, e a janela deles.
int player_engasgos(int *minutos);
// FAROL (#21): acao do botao primario do cartao de erro delegada ao app
// (debrid, enviar registro, tentar de novo). Devolve FAROL_A_* ou 0 e zera.
int player_pediu_farol_acao(void);
int player_pediu_pessoa(long *tmdb, const char **nome, const char **foto);   // abrir o perfil de alguem do elenco; zera ao ler
int player_pediu_marcar_cena(void);   // tecla de marcar cena (cenas.h); zera ao ler
// Troca pelo caminho VOD existente: 1 = OK no aviso, 2 = salto automatico.
int player_pediu_proxima_fonte(void);
// A contagem do aviso de duracao venceu e nao ha outra fonte: o aviso volta,
// sem contagem, com o OK que abre Fontes.
void player_duracao_sem_alternativa(void);
// A explicacao da espera na ilha do player (inicio.h, #202): texto ja traduzido
// por quadro, "" = nada. O OK no cartao de abertura com texto pede Ajustes >
// Fontes e addons > Escolha da fonte; o app.c consome com este.
void player_definir_motivo_inicio(const char *texto);
int  player_pediu_ajustes_fonte(void);
void player_pedir_ajustes_fonte(void);   // a folha de Fontes so com P2P: o botao Abrir Ajustes
// Ha quantos ms o player abriu (o Play); 0 fechado. Para o log do inicio (#202).
Uint32 player_aberto_ha_ms(void);
int player_pediu_proximo(int *temporada, int *episodio);
// Filme em partes: -1 = Parte anterior, +1 = Proxima parte (botoes do OSD); 0 = nada.
int player_pediu_parte(void);
// 1 enquanto a posicao devolvida pelo pipeline nao reflete um pedido de busca
// pendente (arrasto na barra ou seek sem confirmacao). app.c (parteNoFim).
int player_buscando(void);
// Barra do filme inteiro: o avanco caiu em outra parte (o indice na lista e o ponto nela).
int player_pediu_salto_parte(int *k, double *pos);
// Busca pedida pelo app (o ponto escolhido numa parte recem-aberta).
void player_buscar_para(double s);
// O fim do arquivo que toca e do app (a fileira de arquivos da fonte): sem pos-reproducao.
void player_fim_proprio(int sim);
int player_transporte_pedido_pendente(void);
// Libera somente uma troca ja consumida que o roteador cancelou; preserva a fila.
void player_episodio_pedido_liberar(void);
const CatEp *player_proximo_episodio(void);
// 1 se `alvo` e o episodio seguinte ao que acabou de terminar neste perfil
// (o Reproduzir da pagina logo depois do fim vale como o Next). Consome.
int player_proximo_do_concluido(const char *alvo);
void player_teste_concluiu(void);   // tests/app_next_manual.c
// A REGRA DO CARTAO DE PROXIMO EPISODIO, isolada do estado do player para
// poder ser exercitada por teste. `cred` e o segundo em que os creditos
// comecam (0 quando nenhuma das duas fontes tem marcador). Devolve 1 quando o
// cartao deve estar no ar.
int player_regra_proximo(double posSeg, double durSeg, double cred);
// Mesma janela do cartao, antecipada em segundos reais (0 = agora).
int player_janela_proximo(double antecedencia);
// Base (y, tela de 1080) da legenda principal: sobe para 690 so com o cartao
// do proximo episodio NA TELA (posplay_sobre_video), e volta no quadro em que
// ele some — dispensado, aceito ou contagem encerrada (2.0.3).
float player_base_legenda(float baseNormal, int cartaoProximoNoAr);
// A duracao do pipeline e menos de um terco da minutagem do catalogo (>= 15
// min): ela nao descreve este episodio e a estimativa de fim nao pode usa-la.
int player_duracao_suspeita(double durSeg, double catSeg);

// O EPISODIO CONTA COMO ASSISTIDO AO SAIR? — issue #100.
//
// Havia DOIS numeros para o mesmo acontecimento, e eles discordavam:
//   - o cartao de "proximo episodio" (player_regra_proximo) declara o episodio
//     terminado no marcador de creditos ou a 120 s do fim;
//   - o progresso enviado ao Trakt so virava /scrobble/stop ("assisti") com
//     >= 90% do tempo, porque player_encerrar so arredondava a posicao para o
//     fim dentro dos ULTIMOS 60 s.
// Em todo episodio com menos de 20 min os 120 s caem ABAIXO dos 90% — num de
// 18 min o cartao sobe aos 88,9% —, entao aceitar o proximo episodio que o
// proprio app ofereceu mandava /scrobble/pause e nada marcava. Era preciso
// marcar a mao, que e o relato do #100.
//
// Um numero so: o mesmo que abre o cartao. Mais os 60 s de folga de sempre,
// para quem sai por cima do fim sem passar pelo cartao.
int player_regra_concluiu(double posSeg, double durSeg, double cred);
// VISTO (#205): `tocado` segundos de midia tocados desde `base` (o ponto
// retomado, 0 quando ele nao foi alcancado tocando) cobrem o trecho ate `pos`?
// `*chegou` e o `tocou` gravado com a posicao. Visto = `fim` (concluiu) com
// cobertura e ao menos 2 min no total: o seek ate o fim nao marca, e 70 s
// contra a duracao falsa de 129 s de um trailer tambem nao.
int player_regra_visto(double base, double tocado, double pos, int fim, int *chegou);
void player_erro_fonte(void);
// Play opened the source sheet and Back closed it with no pick: leave the
// player (Android: the source error card, as before).
void player_desistir_fonte(void);
// O mesmo cartao, com a causa no lugar das frases genericas (issue #112):
// `titulo` substitui "Nao foi possivel abrir a fonte" e `dica` a linha de
// baixo. Os dois ja traduzidos; "" ou NULL mantem a frase generica.
void player_erro_fonte_motivo(const char *titulo, const char *dica);
// O30: arquivo do pendrive. O ponto so desta TV; a retirada durante o filme.
int  player_ponto_local(double *pos, double *dur);
void player_pendrive_saiu(double pos);
int  player_pendrive_fora(void);
double player_pendrive_ponto(void);   // o ponto que a ilha promete; 0 = nenhum
int  player_arquivo_usb(void);
int  player_pediu_lista_usb(void);
void player_erro_fonte_corrigir(const char *titulo, const char *dica);
// Aviso curto no alto da tela do player (a mesma pilula do modo de aspecto),
// por `ms`. Some sozinho; a sessao nova do player apaga o que estiver de pe.
void player_toast(const char *texto, unsigned ms);
// A COR DO AVISO, a mesma regra da ilha do app (docs/ui-direto/ILHA-FOLHA-640.md):
// branco informa, ambar deu certo com limite, acento e novidade ou convite,
// vermelho falhou, verde foi feito. 0, 1 e 2 sao os valores de antes.
enum { PLR_TOM_INFO = 0, PLR_TOM_LIMITE, PLR_TOM_NOVO, PLR_TOM_FALHA, PLR_TOM_FEITO };
// O mesmo aviso com o icone do assunto (art/icones) e a cor (PLR_TOM_*): a
// pilula da ilha abre com eles (plrilha.h). player_toast e o informativo.
void player_toast_ex(const char *texto, unsigned ms, const char *icone, int tom);
void player_toast_apagar_se(const char *texto);
void player_limpar_erro_fonte(void);   // fonte "morta" que voltou a entregar
// FAROL (6B): o erro nativo ja normalizado do ultimo player_erro_fonte
// (mesma idade da falha de resolverregra_falha_recente). `*foiDebrid` diz se a
// fonte que falhou era de um servico de cache. 0 = nenhum registrado.
void player_registrar_erro_farol_silencioso(void);
int  player_ultimo_erro_farol(FarolErro *out, int *foiDebrid);
// FAROL (6D): identidade da tentativa em que player_ultimo_erro_farol foi gravado (0 = nenhuma).
uint64_t player_ultimo_erro_tentativa(void);
// FAROL (#14): sequencia do anel em que player_ultimo_erro_farol foi gravado
// (0 = nenhum). A fachada compara com a fronteira da sessao para descartar o
// erro de uma tentativa anterior a farol_sessao_reiniciar().
uint64_t player_ultimo_erro_seq(void);
// FAROL (6C): identidade do add-on da fonte que falhou (0 se desconhecida) e o
// ultimo titulo VOD aberto nesta sessao de perfil (para reabrir no ponto apos
// reconectar o debrid pelo Resolver com o player fechado).
uint64_t player_ultimo_addon_farol(void);
int  player_ultimo_titulo(CatItem *out, int *temporada, int *episodio);
// FAROL (6B/6C/6D): "Player externo" do cartao do Resolver — a fonte que acabou
// de falhar sai para o player externo instalado (Android; nas outras 0),
// inclusive com o player fechado (Resolver aberto por Ajustes), desde que a
// fonte e o titulo guardados ainda pertencam a tentativa diagnosticada.
int  player_externo_disponivel(void);
int  player_externo_disponivel_tentativa(uint64_t tentativa);
int  player_abrir_externo(void);
int  player_abrir_externo_tentativa(uint64_t tentativa);
// A tentativa do automatico de fontes ("Fonte 2 de 3" na ilha ao abrir):
// `n` = qual (1 = a primeira), `max` = o teto. 0, 0 = nenhuma.
void player_definir_tentativa(int n, int max);
// 1 quando a fonte atual falhou. O app usa no watchdog de canal: stream de TV
// ao vivo que nao abre troca sozinho para o proximo da lista.
int  player_fonte_falhou(void);
int  player_fonte_fora_cache(void); // Current source is a short warning clip.
int  player_tem_video(void);   // esta sessao abriu um video (nao o trailer)

// 1 quando ha video de verdade por tras desta sessao. O desenho usa isto para
// nao pintar a arte-chave por cima do plano de video.
int  player_com_video(void);
// Pinta o que fica fora do furo do video (ver player.c). So o recuado leva arte.
void player_fundo_fora_do_furo(GfxRect furo, int recuado, const CatItem *c);
int  player_pediu_faixas(void);   // CIMA no player abre audio/legendas

// 1 enquanto a fonte abre. A tela mostra a arte-chave e um indicador; sem isso
// o usuario aperta Reproduzir e encara uma tela parada sem saber se funcionou.
int  player_carregando(void);
// Exposto para regressao de D-pad: BAIXO na fileira deve fechar a barra.
int  player_controles_visiveis(void);
int  player_opcoes_aberta(void);
int  player_overlay_ativo(void);
// Idem, para #121: foco na barra de tempo e a posicao que ela mostra.
int   player_foco_na_barra(void);
// 1 quando o CIMA e do player (controles na tela, "Pular abertura", cartao de
// abertura, painel de pausa): as estatisticas fixadas cedem a tecla.
int   player_cima_dele(void);
// #128: 1 na busca que comecou com os controles escondidos, quando so a barra
// e o tempo estao na tela.
int   player_so_barra(void);
// A mola da fileira de botoes: fecha (0) com o foco na barra, volta (1) com
// ele embaixo. Para teste.
float player_fileira(void);
// #122: texto da legenda embutida entregue pelo player nativo, ja limpo.
void  player_limpar_legenda_nativa(char *s);
int   player_texto_legenda_nativa(char *dst, int tam);
float player_posicao_seg(void);
// posSeg no eixo do FILME INTEIRO (partes.h): marcas de cena de filme em
// partes gravam este, nao o segundo do arquivo que toca.
double player_posicao_filme_seg(void);
// Instante de busca na legenda principal, com relogio, mapa do AutoSync
// e atraso do usuario ja aplicados. Nao somar offsets novamente.
double player_posicao_legenda_efetiva(void);
int   player_pausado(void);
int   player_vai_tocar(void);   // tocando, ou parado so ate a fonte nova responder (volta sozinho)
// Rever um trecho do canal, `atrasS` segundos atras, no que a TV guardou; 0 = ao vivo.
// Devolve 0 quando nao ha gravacao que chegue la.
int   player_canal_rever(int atrasS);
int   player_canal_janela_s(void);   // quantos segundos a TV guardou para tras; 0 = nada
int   player_pausa_pessoa(void);   // so a pausa pedida pela pessoa (#302)
// Fator de cor do OSD do player (Ajustes > Brilho da interface no player + degrau
// automatico com a barra parada). 1 = sem efeito. Ver esmaecer.h.
float player_osd_brilho(void);
float player_ui_hdr(void);   // HDR_UI_BRILHO com o video em HDR/DV, senao 1 (esmaecer.h)
float player_duracao_seg(void);
int   player_eh_canal(void);
// StreamFit (F03): 1 + real backend duration of the player's own source.
int   player_duracao_midia(double *seg);

// Liga a fonte numa sessao ja aberta. Existe porque o link so pode ser pedido
// no ultimo instante (ver stream_idade_ms), entao a tela abre antes de haver
// URL e o video entra quando chega.
void player_definir_fonte(const char *url);
// Troca automatica do mesmo filme/episodio: preservar segundos, inclusive
// quando a sessao foi iniciada com "Assistir do comeco". Chamar antes de parar.
// Zero e um ponto valido (a pessoa voltou ao inicio), nao retomada ausente.
void player_definir_retomada_fonte(double segundos);
// Guarda da fonte curta (0 = nenhuma): ler antes de reabrir, repor no mesmo titulo.
double player_ponto_recusado(void);
void player_repor_ponto_recusado(double seg);
// Alvo da troca antes de o player aplicar a retomada. -1 se nao ha alvo pendente.
double player_retomada_fonte_pendente(void);
// Antes de uma recuperacao automatica. Se o VOD da TV ja tocou, a espera
// segue na ilha. O Sense pode levar o mesmo relogio pela reabertura do titulo.
PlrRecuperacao player_recuperacao_automatica(void);
void player_recuperacao_restaurar(PlrRecuperacao espera);
// Recarga manual do VOD (o botao da ilha/transporte): repassa ao backend e,
// se a carga foi aceita, rearma o ciclo FE_ABRIR/FE_PRONTO da fonte corrente.
// Devolve 0 quando o backend recusa — o chamador avisa "Indisponível agora".
int player_recarregar_vod(void);
// Desfaz a fonte em curso SEM fechar a tela: o video para e a sessao volta a
// "abrindo fonte", como logo depois de player_abrir. E o recuo da fonte
// guardada (fontevolta.h) para a busca normal, sem a pessoa ver o player
// fechar e abrir.
void player_voltar_a_esperar(void);

// An app-drawn text subtitle (main or second) is on screen or about to be
// (tpkborda.c: the premultiplied layer). Marked by whoever draws one.
void player_legenda_app_marcar(void);
int  player_legenda_app_quer(void);
int  player_aberto(void);   // 1 enquanto a tela existe, inclusive durante o fade de saida
// Pedidos que so existem com um CANAL no ar (tipo "channel"/"tv"):
// Live OK without controls, DOWN or BLUE requested the mini guide.
// `player_pediu_zap` — CH+/CH- (NV_SCANCODE_CH_UP/DOWN), PgUp/PgDn e os botoes
//   do OSD, somados por um debounce de 600 ms (aovivo.h): o deslocamento total.
int  player_pediu_guia(void);
// Guide/Menu or the live OSD Guide button: full guide with channel preview.
int  player_pediu_guia_cheio(void);
int  player_pediu_zap(void);        // deslocamento em canais (+3, -1...), 0 = nenhum
int  player_pediu_recarregar(void);  // live OSD or current VOD source reload
// Capture on Sources open. A changed source/session rejects the request.
unsigned player_recarregar_contexto(void);
int player_recarregar_fonte(unsigned contexto);
// "0" ou o botao "Ultimo canal" na Live TV (decisao 5): voltar ao canal anterior.
int  player_pediu_ultimo(void);
// Numero digitado na Live TV (M7) ja confirmado (1,5 s ou OK); 0 = nada.
int  player_pediu_numero(void);
const char *player_titulo_canal(void);   // nome do canal no ar ("" sem canal)
// Identidade do canal congelada na abertura: o indice do catalogo pode ser
// remapeado por uma republicacao da descoberta em plena reproducao, e zap/foco
// do guia nao podem depender dele. "" quando a sessao nao e de canal.
const char *player_id_canal(void);
// Para a lista sobre o video (canallista.h): segundos atras do ao vivo; se o
// canal nao abriu (1) ou o provedor pediu pausa, HTTP 429/458 (2); e se a tela
// esta so com o video.
int  player_canal_atraso_s(void);
int  player_canal_recusa(void);
int  player_canal_limpo(void);
void player_canal_abriu(void);   // canal novo: a faixa do nome (canallista.h) no lugar dos controles
// Original resource type, including live-event add-ons using sport/sports.
const char *player_tipo_canal(void);
// Marca a sessao como CANAL com o item inteiro de quem abriu — usada pelo
// guia, que e quem sabe o que pediu para tocar.
void player_marcar_canal(const CatItem *item);
void player_evento(const SDL_Event *e);
void player_pausar(int pausado);
void player_bloquear_pausa_quadro(void);
// Watch Together (juntos.c): o relogio da sala pausa/solta e busca por aqui.
void player_juntos_pausar(int pausado);
void player_juntos_buscar(double seg);
// "Sair da sessao" confirmado: fecha o player como o VOLTAR.
void player_sair(void);
void player_atualizar(float dt, Uint32 agora);
void player_desenhar(Uint32 agora);
int  player_visivel(void); // Presentation/input; the prepared session can stay open while browsing.
int  player_quer_sair(void);  // 1 assim que o Back foi apertado
void player_encerrar(void);
// 1 uma vez se a ultima saida marcou o titulo como visto (aviso das Conquistas).
int player_saiu_visto(void);
// Aviso de conquista sobre o video: creditos (ou 95% sem marcador)
// e cobertura do trecho assistido conforme player_regra_visto.
int player_regra_celebracao(double base, double tocado, double pos, double dur, double cred);
int player_concluiu_assistido(void);
// Duck de audio (-12 dB -> 0 dB) da celebracao Platina (Decisao #6).
void player_duck_conquista(float db);
// A-13. Saída de interface independente da faixa do vídeo.
// 1 se a abertura foi aceita, 0 enquanto fecha a saída anterior, -1 em erro.
int  player_som_platina_preparar(void);
int  player_som_platina_pronto(void);
void player_som_platina(void);
void player_som_platina_parar(int fadeMs);
void player_som_platina_liberar(void);
void player_som_platina_encerrar(void);
// Manual source replacement saves resume position without marking watched.
void player_encerrar_fonte(void);
#ifdef NV_ANDROID
void player_fonte_largada(void);   // falhou ou foi trocada: nada dela serve a proxima abertura
#endif
// VOD na ilha: pausa antecipada durante a saida, conserva somente com ack,
// depois retoma o mesmo IMDb/episodio sem reabrir fonte ou buscar posicao.
void player_preparar_retencao(void);
int  player_suspender(void);
int  player_retido(void);
// 1 = retida so ate o voo da saida pousar (Android, sem "Manter o video
// pronto ao sair"); player_validar_retido solta em PLR_RETIDO_VOO_MS.
int  player_retido_so_voo(void);
int  player_retomar_retido(const char *imdb, int temporada, int episodio);
void player_validar_retido(Uint32 agora);
#ifdef NV_TPK
// Saida/volta do app no .tpk: a cada quadro, tela aberta e avisos da reabertura.
void player_tpk_fundo_passo(void);
#endif
#ifdef NV_WEBOS
// Saida/volta do app na LG: main.c avisa (saiu=1 escondido, 0 de volta) e
// app.c chama o passo a cada quadro.
void player_webos_janela(int saiu, const char *porque);
void player_webos_fundo_passo(void);
#endif
void player_descartar_retido(void);
void player_ciclo_evento(Uint32 tipo);

// --- MINI-PLAYER (PiP) DE CANAL ---------------------------------------------
// Sair de um canal para a home nao mata a transmissao: o destino do plano de
// video encolhe para um canto e o app fura a superficie ali. O decode nao
// muda — so muda para onde o quadro vai.
//
// `player_minimizavel`: 1 quando a sessao e de canal com pipeline no ar — o
//   app chama player_minimizar() no lugar de player_encerrar() na saida.
// `player_restaurar`:  volta a tela cheia instantaneamente (o fluxo nunca
//   parou). `player_fechar_mini`: fecha de vez. `player_manter_mini`: marca
//   a proxima abertura como zap dentro do PiP (o CH+/- chama antes de
//   tocarCanal) — sem ela, abrir um canal volta a tela cheia.
int  player_minimizavel(void);
void player_minimizar(void);
int  player_mini_ativo(void);
// O endereco entregue ao player nesta sessao, antes de proxy ou conversao ("" = nenhum).
const char *player_fonte_url(void);
// A espera e pela internet, nao pela fonte: muda so o texto da ilha.
void player_espera_internet(int sim);
void player_manter_mini(void);
void player_restaurar(void);
void player_fechar_mini(void);
void player_mini_desenhar(Uint32 agora);
#ifdef NV_TOUCH_UI
// The app supplies its current modal eligibility; saved touch callbacks check
// it again before restoring or closing the PiP. Drawing keeps page targets.
void player_mini_toque_guarda(int (*pode)(void));
void player_toque_modal_guarda(int (*pode)(void));
#endif
// MINI NO GUIA: o "mini" cujo destino e o preview do guia (sem moldura: o
// guia fura e desenha em volta). `player_mini_no_guia` define a caixa e liga
// o modo — antes de player_manter_mini()+abrir, a sessao nova ja nasce no
// preview; com um PiP de canto no ar, ele desliza ate a caixa.
// `player_minimizar_para_guia`: da tela cheia ao preview, encolhendo, com o
// mesmo fluxo. `player_restaurar` com o mini no guia faz o caminho inverso,
// crescendo. `player_janela_animando` devolve 1 e o retangulo do degrau
// enquanto a janela anda — o guia fura ali durante o encolher.
void player_mini_no_guia(float x, float y, float w, float h);
void player_mini_guia_preencher(int on);
int  player_mini_no_guia_ativo(void);
void player_minimizar_para_guia(float x, float y, float w, float h);
int  player_janela_animando(float *x, float *y, float *w, float *h);
// 1 nos 120 ms da abertura com movimento reduzido (M10a), quando a pagina de
// onde se abriu ainda precisa ser desenhada por baixo do crossfade.
int  player_abertura_cruzando(void);
// Depois de player_retomar_retido: o video cresce deste retangulo (a mini capa
// do cartao da Ilha) ate a tela cheia, 320 ms expo-out; reduzido, cruza em 120.
void player_crescer_de(float x, float y, float w, float h);

// --- MODOS DE PROPORCAO -----------------------------------------------------
// Os OITO modos do app web, na mesma ordem e com os mesmos fatores
// (js/core/player/playerAspect.js). A ordem importa: e ela que o ciclo percorre,
// e trocar a ordem aqui muda o que o dono encontra ao apertar a tecla.
//
// POR QUE ZOOM, e nao object-fit: a barra preta de um filme widescreen esta
// EMBUTIDA no quadro. Um 2.39:1 entregue como 3840x2160 tem proporcao de quadro
// 1.778 — a mesma da tela — entao "encaixar" e "preencher" dao exatamente a
// mesma imagem e nenhum dos dois corta coisa alguma. Cortar exige AMPLIAR e
// deixar o excesso sair da tela.
//
// Os fatores sao 16/9 dividido pela proporcao do filme, nao numeros escolhidos
// a gosto:  2.35:1 -> 1.32,  2.39:1 -> 1.34,  2.76:1 -> 1.55. O ULTRA existe
// porque o CINEMA (1.34) ainda deixa barra visivel num 2.76:1 — observado na
// TV do dono, nao deduzido.
//
// No nativo o video NAO e um elemento HTML: e um plano de hardware atras da
// superficie GL, posicionado por video_janela(). Entao cada modo vira um
// RETANGULO, e o "excesso que sai da viewport" do web vira um retangulo com
// coordenadas negativas e tamanho maior que a tela.
typedef enum {
  PLR_ASP_ORIGINAL = 0,   // "Fit (Original)"  contain, sem zoom  — PADRAO
  PLR_ASP_CROP,           // "Crop"            cover
  PLR_ASP_ESTICAR,        // "Stretch"         fill
  PLR_ASP_ZOOM_LEVE,      // "Slight Zoom"     cover x 1.15
  PLR_ASP_ZOOM_CINEMA,    // "Cinema Zoom"     cover x 1.34
  PLR_ASP_ZOOM_ULTRA,     // "Ultra Zoom"      contain x 1.55
  PLR_ASP_FIT_ALTURA,     // "Fit Height"      cover
  PLR_ASP_FIT_LARGURA,    // "Fit Width"       contain
  PLR_ASP_N
} PlrAspecto;

// Fatores de zoom, iguais aos do resolveAspectScale do web.
#define PLR_ZOOM_LEVE    1.15f
#define PLR_ZOOM_CINEMA  1.34f
#define PLR_ZOOM_ULTRA   1.55f
// Quanto tempo o aviso de troca de modo fica na tela. 1400ms e o setTimeout do
// showAspectToast do web.
#define PLR_TOAST_MS     1400u

int         player_aspecto(void);              // modo atual (PlrAspecto)
const char *player_aspecto_rotulo(int modo);   // "Cinema Zoom", "Encaixar"...
void        player_aspecto_definir(int modo);  // aplica e grava
void        player_aspecto_ciclar(void);       // proximo modo + aviso na tela

// ESTILO DA LEGENDA, guardado em art/player.txt junto com o aspecto: e
// preferencia do APARELHO e nao do titulo. A folha de faixas edita a struct e
// chama player_leg_estilo_mudou(), que aplica no pipeline e grava.
VideoLegendaEstilo *player_leg_estilo(void);
const VideoLegendaEstilo *player_leg_estilo_efetivo(void);
// The same persisted style, before the first playback as well.
void player_leg_estilo_carregar(void);
void player_leg_estilo_mudou(void);
// Settings commits a complete draft only after confirmation. A failed write
// leaves both the playing style and its authored-ASS override flags intact.
int player_leg_fonte_definir(int familia);
int player_leg_fonte_local_definir(int indice);
int player_leg_estilo_restaurar(void);
int player_leg_estilo_definir(const VideoLegendaEstilo *estilo, int tocou);
const VideoLegendaEstilo *player_leg_estilo_padrao(void);

// QUAIS CAMPOS A PESSOA MEXEU DE FATO.
//
// Existe por causa da legenda ASS: o arquivo traz cor propria (o letreiro
// amarelo, o narrador em azul) e a folha de faixas tambem oferece cor. Quando
// os dois falam, GANHA A PESSOA — um ajuste que ela mexeu e intencao
// explicita, e sobrepo-la com o que o arquivo acha seria o app discutindo com
// quem usa. Enquanto ela nao mexeu, o arquivo fala.
//
// "Restaurar padrao" LIMPA a marca (PLR_LEG_NADA): voltar ao padrao e dizer
// "quero o comportamento normal do app", e o normal do app e respeitar o
// arquivo. Authored ASS overrides only the marked fields; size remains a
// proportional libass scale. These bits match PLAIN_ASS_* in plainass.h.
#define PLR_LEG_NADA  0
#define PLR_LEG_COR   1
#define PLR_LEG_FONTE 2
#define PLR_LEG_COR_BORDA 4
#define PLR_LEG_BORDA 8
#define PLR_LEG_FUNDO 16
#define PLR_LEG_POSICAO 32
#define PLR_LEG_NEGRITO 64
int  player_osd_novo(void);   // 1 = o OSD novo da TV esta no ar (Fluxo 11)
void player_leg_estilo_tocou(int campos);  // PLR_LEG_NADA zera
int  player_leg_estilo_tocado(int campo);
// Diretorio de DADOS (nao de arte) onde art/player.txt e gravado. Chamada por
// main.c com o mesmo valor de ajustes_dir — sem isto o arquivo ia parar na
// pasta de arte, que a TV nao trata como persistente. Ver a nota em
// prefsArquivo (player.c).
void player_dir(const char *dir);

#ifdef NV_SHOT_HOOKS
// Capturas (Fluxo 02): o ponto de retomada desta abertura (% do episodio).
int player_shot_retomada_pct(void);
int player_shot_retomar_perguntado(void);  // abertura ja tinha Retomar decidido
double player_shot_retomada_fonte(void);   // s do arquivo; -1 = nenhum
// Capturas (tests/player_glass_shot.c): estado de tela sem pipeline.
void player_shot_estado(Uint32 agora, float pos, float dur, int tocando, int botao,
                        int barraFoco, int soBarra);
void player_shot_foco(int botao, int barra);
void player_shot_toast(Uint32 agora, const char *texto, const char *icone, int ambar, int modo);
void player_shot_esconder(void);
void player_shot_retomar(Uint32 agora, double pos, double dur, int foco);
const char *player_shot_toast_texto(Uint32 agora);
void player_shot_carregando(int sim);
void player_shot_recuperacao(int ativo, Uint32 agora, Uint32 esperaMs);
void player_shot_buscando(int sim);
void player_shot_video(int sim);
void player_shot_engasgos(Uint32 agora, int n);   // n engasgos nos ultimos 2 min
void player_shot_quadro_cru(int sim);   // o quadro parado sem o escurecido do GFX_CARD
void player_shot_furo_real(void);
// Canal: a grade, o numero, quanto atras do ao vivo, o botao em foco e o
// painel de Informacoes.
void player_shot_favorito(int f);   // 1 = botao Favorito na fileira, 2 = e o canal nos favoritos
void player_shot_canal(const AoVivoEpg *e, int numero, int atrasS, int botaoFoco, int info);   // comVideo sem furo: a arte faz de video
#include "capmkv.h"
void player_shot_ep(int t, int e, const char *nomeEp, const char *meta);
void player_shot_opcoes(Uint32 agora, int abrir, int foco, int deCentral);
void player_shot_capitulos(Uint32 agora, const MkvCap *caps, int n, int foco, int sel);
void player_shot_thumbs(GLuint centerTex, GLuint prevTex, GLuint nextTex,
                        const GLuint *capTex, int nCapTex);
void player_shot_motion_ler(float *outAnim, float *outCheio, float *outSeek,
                            float *outCap, int *outOpEstado, float *outOpP,
                            float *outOpVeu);
#endif

// #202: a velocidade (centesimos) que o pipeline esta MEDIDO tocando; 100
// ate a pedida se confirmar pela posicao contra o relogio (velocidade.h).
int player_velocidade_efetiva(void);

#endif
