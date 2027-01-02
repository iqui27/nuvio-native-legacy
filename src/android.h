// Ponte do nucleo com o Android (so existe com -DNV_ANDROID). Chamada cedo no
// main(), DEPOIS de o log da sessao ja estar redirecionado para o arquivo.
#ifndef NV_ANDROID_H
#define NV_ANDROID_H
#ifdef NV_ANDROID
#include <stddef.h>
// Escreve a linha "[tv] ..." no log (mesmo formato do host .tpk, LogaTv),
// espelha stdout/stderr no logcat (tag "nuvio") sem tirar nada do arquivo, e
// pede ao SDL que o Voltar chegue ao app em vez de fechar a Activity.
void android_iniciar(void);
void android_limpar_cache(void);
void android_tv_home(int ready);
void android_tv_home_agora(int ready);
// Saved device mode: changes the existing Activity, without recreating native state.
void android_interface_modo(int mobile);
// Salva uma copia local do registro pelo seletor de arquivos do Android.
// As mensagens ja vem traduzidas; nao envia nem altera o registro original.
void android_baixar_registro(const char *arquivo, const char *sucesso, const char *falha);
// Android device classification captured before SDL starts; never a screen heuristic.
int android_interface_mobile_auto(void);
#ifdef NV_TOUCH_UI
#include <SDL2/SDL.h>
// Sinal do host enfileirado antes do finger UP sintetizado pelo SDL.
int android_toque_cancelado(const SDL_Event *e);
// Orientacao do player em tela cheia; mini/trailer ficam com a navegacao.
void android_player_tela_cheia(int ativa);
#endif
// Pede ao Android uma superficie de w x h pixels (SurfaceHolder.setFixedSize)
// e espera ela chegar, ANTES do SDL_CreateWindow: no Android a janela do SDL
// tem o tamanho da superficie, nao o pedido. Usado pelo ajuste 4K. Devolve 1
// se a superficie veio nesse tamanho.
int android_pedir_superficie(int w, int h);
int android_hdr_interface(int ativa);
// 1 pede ao Android a taxa do painel para a superficie da interface; 0 retira
// o pedido. So chama a Activity quando o valor muda.
void android_taxa_interface(int ativa);
// Entrega o APK em `caminho` ao instalador do sistema (NuvioActivity.instalarApk,
// FileProvider). 1 = instalador aberto, 2 = falta a permissao de instalar apps
// desta fonte (a tela dela foi aberta), 0 = falhou. Chamar do fio do SDL.
int android_instalar_apk(const char *caminho);
// Prune superseded APKs before download; refuse while the installer is active.
int android_preparar_apk(const char *caminho);
// Texto do sistema (sistexto.h). Teclado do sistema com `inicial` no campo;
// voz no idioma dado ("pt-BR"); fechar os dois; e o proximo evento da fila do
// NuvioActivity (1 = veio um em dst). O formato dos eventos esta em sistexto.c.
int  android_st_teclado(const char *inicial, int max, const char *rotulo);
int  android_st_ditar(const char *idioma);
void android_st_fechar(void);
int android_importar_fonte(int slot);
int android_fonte_evento(char *dst, size_t n);
int  android_st_evento(char *dst, size_t n);
// #205: NuvioActivity.volumesExternos (getExternalFilesDirs), one path per line,
// index 0 = primary/emulated. 1 = veio texto em dst.
int  android_volumes_externos(char *dst, size_t n);
// ONDE ASSISTIR (ondever.c). Lista: "pacote\tnome" por linha, malloc (free
// pelo chamador), NULL se falhou. Abrir/loja: 1 = abriu.
char *android_listar_apps(void);
int android_abrir_app(const char *pacote);
int android_abrir_loja(const char *pacote, const char *nome);
// #501: entrega a URL a outro player (ACTION_VIEW, video/*). `pacote` vazio =
// o sistema escolhe. 1 = abriu.
int android_abrir_externo(const char *url, const char *titulo, const char *pacote);
// #501: players de video instalados, "pacote\tnome" por linha (malloc; NULL = falhou).
char *android_listar_players(void);
// VIDEOS DO PENDRIVE (usbvideos.h). Raiz do volume removivel montado (StorageManager;
// 0 sem volume) e a permissao de so leitura de video: 0 nenhuma, 1 todos, 2 parte.
int android_usb_raiz(char *out, size_t n);
int android_usb_permissao(void);
int android_usb_pedir(void);      // o dialogo do sistema; 0 = nao deu para pedir
int android_usb_pedindo(void);    // 1 enquanto a resposta nao veio
// Vigia do arranque (#266, ArranqueVigia.kt): a etapa do main() em que o fio do
// SDL esta (texto estatico) e um contador de quadros apresentados. So o fio
// do SDL chama.
void android_etapa(const char *nome);
// HTTP PELA PILHA DO ANDROID (#266/#332, NuvioActivity.httpPedir). Reserva da
// libcurl para pedidos simples: GET/POST com cabecalhos "Nome: valor" separados
// por '\n'. Devolve o corpo (malloc, com 0 no fim; *n = bytes) e *status = HTTP;
// NULL = falha de transporte, com o motivo em `erro`. Qualquer fio.
char *android_http(const char *verbo, const char *url, const char *cabs,
                   const char *corpo, int prazoMs, int *status, int *retryAfter, long *n,
                   char *erro, size_t nErro);
// Variante COM TETO (NuvioActivity.httpPedirTeto): mesmo contrato, mas o Java
// le no maximo teto + 1 bytes de corpo e solta a conexao. O byte a mais so diz
// ao rede.c que havia mais; o corte no teto exato (e o "limitado") e la, igual
// ao recebedor da libcurl. teto <= 0 = android_http.
char *android_http_teto(const char *verbo, const char *url, const char *cabs,
                        const char *corpo, int prazoMs, long teto, int *status,
                        int *retryAfter, long *n, char *erro, size_t nErro);
// Variante VERIFICADA (F94, NuvioActivity.httpPedirSeguro): mesmo contrato, mas
// o redirect fica DESLIGADO no Java e, numa resposta 3xx, o "corpo" devolvido
// e o Location ja resolvido contra a URL do salto (vazio sem Location). O
// proximo salto e decidido no C (rede.c, viaAndroidSeguro) contra a lista
// oficial de anexos — reservado ao download verificado de artefato de release.
char *android_http_seguro(const char *verbo, const char *url, const char *cabs,
                          const char *corpo, int prazoMs, int *status, int *retryAfter,
                          long *n, char *erro, size_t nErro);
void android_quadro(void);
// Taxa nominal do modo atual do painel, ou 0 enquanto a atividade nao avisou.
int android_taxa_tela(void);
// Nivel (nice) do fio que chama; e o do fio de desenho, uma vez, no main.
void android_prioridade(int nice);
void android_prioridade_desenho(void);
#endif
#endif

