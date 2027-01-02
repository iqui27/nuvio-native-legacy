// TECLADO DE TELA, a superficie de digitacao compartilhada.
//
// POR QUE EXISTE: a tela de busca ja tinha uma grade 6x6 de `a-z0-9`
// (busca.c:106), feita exatamente para este alfabeto e para o D-pad. Quando o
// codigo de pareamento precisou de digitacao, a saida obvia era copiar aquela
// grade para dentro da tela de amigos — e uma segunda grade e o comeco de duas
// que divergem: uma ganha a tecla de apagar maior, a outra nao; uma troca de
// alfabeto, a outra fica para tras.
//
// O QUE E COMPARTILHADO DE VERDADE: o ALFABETO (teclado_alfabeto, que busca.c
// tambem usa) e esta MODAL. A grade embutida na tela de busca continua la
// porque ela nao e modal — ela divide o foco com as fileiras de resultado a
// direita, e transformar aquilo numa camada por cima mudaria a tela de busca
// inteira, que nao e o assunto de quem so quer digitar seis caracteres.
//
// A FORMA: uma ilha de duas colunas. A ESQUERDA o contexto, o titulo, a dica,
// o campo e os modos (teclado da TV | falar | digitar pelo celular) — e, com o
// celular aberto, o QR embaixo deles, dentro da modal. A DIREITA a grade e a
// fileira apagar / limpar / concluir.
//
// O FOCO SEGUE O DESENHO: ESQUERDA na primeira coluna de qualquer fileira da
// grade entra na coluna da esquerda; DIREITA volta para a tecla de onde saiu.
// La dentro, o campo fica em cima e os segmentos embaixo (CIMA/BAIXO), e
// ESQUERDA/DIREITA andam entre os segmentos. CIMA da primeira fileira da grade
// nao faz nada.
//
// O ALFABETO E DO CHAMADOR, sempre: so se digita o que ele passou. A modal
// nasceu para codigo de pareamento (seis caracteres de `a-z0-9`) e esse
// teclado continua igual. O espaco existe onde o alfabeto o tem.
#ifndef NV_TECLADO_H
#define NV_TECLADO_H
#include <SDL2/SDL.h>
#include "arteurl.h"
#include "gfx.h"

// Os 36 caracteres da grade, em ordem de leitura (6 fileiras de 6).
const char *teclado_alfabeto(void);

// 64 e nao 24: o endereco de um portal IPTV ("meu-portal.exemplo.tv:8080") nao
// cabe em 24, e o campo de texto que a modal ja usa quando as caixas ficam
// estreitas rola pelo fim — texto longo sempre foi desenhavel aqui.
#define TECLADO_MAX 64
// Teto do campo LONGO: quem pede `max` acima de TECLADO_MAX ate isto. Existe
// para o token de configuracao do SpatialPosters (centenas de caracteres) e para
// a regex do auto-play, que o oficial guarda ate 500 (FR_REGEX_MAX): com 400, uma
// regex de 450 vinda da conta era cortada so de abrir o campo e dar OK, e o corte
// voltava para a conta. Em BYTES (o texto e UTF-8). Quem passa TECLADO_MAX ou
// menos continua igual.
// Posters Plus templates share the poster URL limit, including native/phone input.
#define TECLADO_LONGO (NV_ARTE_URL_MAX - 1)

// Abre a modal. `titulo` e a linha de cima ("Código do amigo"), `dica` a linha
// de apoio logo abaixo, e `max` o teto de caracteres (limitado a TECLADO_MAX).
// As duas frases passam por i18n no desenho, como todo texto do app.
void teclado_abrir(const char *titulo, const char *dica, int max);

// Mesma modal com ALFABETO proprio e valor inicial. `alfabeto` NULL cai no
// padrao a-z0-9; um alfabeto maior que 36 ganha fileiras (ate 7 de caractere)
// e, passando de 42, colunas (13, depois ate 20 — ver TE_COLS_LONGO em
// teclado.c e a #88); um menor encolhe a grade. `inicial` NULL comeca vazio.
//
// ALFABETO COM AS DUAS CAIXAS VIRA CAMADAS (ver CAMADAS em teclado.c): em vez
// de a-z, A-Z, digitos e sinais todos a vista, a grade mostra 0-9 e a-z em 10
// colunas, com uma tecla de MAIUSCULAS (um OK = so a proxima letra, dois =
// travada, tres = desliga) e, se os sinais nao couberem ao lado do "z", uma
// tecla que troca para a camada de SINAIS. O conjunto que pode ser digitado
// continua sendo exatamente o do alfabeto: maiuscula que ele nao tem nao sai,
// e alfabeto sem as duas caixas nao ganha tecla nenhuma.
//
// Existe porque endereco de portal precisa de ponto, dois pontos e hifen, e
// MAC precisa so de 0-9a-f e dois pontos — grades diferentes, uma modal so. Ver
// a nota no topo: a saida errada seria uma segunda modal.
void teclado_abrir_com(const char *titulo, const char *dica, int max,
                       const char *alfabeto, const char *inicial);
// Opt-in after opening an optional field: Concluir may submit empty text to
// clear its saved value. Every new keyboard resets this to disabled.
void teclado_permitir_vazio(int permitir);
// Depois de abrir: ja mostra o QR do "Digitar pelo celular" (a linha da busca).
void teclado_celular_abrir(void);
void teclado_comecar_maiusculas(void);   // depois de abrir: maiusculas travadas (chaves so em caixa alta)
int  teclado_voz_disponivel(void);   // a TV tem ditado e o teclado pode usa-lo
void teclado_voz_abrir(void);         // com o teclado aberto: comeca a ouvir, como o botao "Falar"
// Depois de teclado_abrir_com: que campo e este. SENHA mostra um ponto por
// caractere; EMAIL e SENHA pedem o teclado certo ao sistema (Android). A
// proxima abertura volta a TEXTO.
// EMAIL e SENHA (#216) tambem tiram o modo do celular: quem entra por e-mail
// e quem nao tem celular a mao. EMAIL ganha 13 colunas e uma fileira de
// atalhos (.com, @gmail.com...); SENHA ganha "mostrar/ocultar". Onde o teclado
// do sistema abre sozinho (Android) ele ja abre aqui.
enum { TECLADO_TIPO_TEXTO = 0, TECLADO_TIPO_EMAIL, TECLADO_TIPO_SENHA };
void teclado_tipo(int tipo);
void teclado_abrir_fluxo00(int tipo, const char *titulo, const char *dica, int max,
                          const char *alfabeto, const char *inicial);
// Fluxo 06 (B5): teclado opaco largo (1200x605, campo 1200x84, acentos 60 px,
// foco inicial na tecla 'd', 220/160/120 ms) com limite por codepoints UTF-8
// (ate TECLADO_F06_CHARS_MAX = 500 codepoints e teto fisico TECLADO_LONGO = 2047 bytes).
#define TECLADO_F06_CHARS_MAX 500
void teclado_abrir_f06(const char *titulo, const char *dica, int maxChars,
                       const char *alfabeto, const char *inicial);
void teclado_ancora(GfxRect r);
// Opt-in apos abrir: impoe teto em codepoints UTF-8 (0 = modo legado em bytes),
// respeitando sempre o teto fisico de TECLADO_LONGO (2047 bytes).
void teclado_limite_caracteres(int maxChars);
int  teclado_f06_ativo(void);
void teclado_perfis_abrir(const char *nome, int max, int criando);
// O véu que o editor de perfis já tinha na tela e se o fundo pode desfocar.
void teclado_perfis_veu(float presenca, int desfoque);
int teclado_credencial_ime(void);
int teclado_fluxo00_ativo(void);
// Senha: pontos (1) ou texto (0). Quem abre pode comecar mostrando; quem
// fecha le o que a pessoa escolheu.
void teclado_mascarar(int liga);
// Depois de teclado_abrir_com: o campo nao se preenche pelo celular (sem QR e
// sem o celular pareado). Vale ate fechar.
void teclado_so_na_tv(void);
// Modo segredo estrito (BYOK): sem revelacao de caracteres, sem ditado e sem IME/historico.
void teclado_segredo(int liga);
// Depois de teclado_abrir_com: o texto que chega do CELULAR ou do teclado do
// sistema mantem os caracteres fora do ASCII (n, acentos, emoji) inteiros, em vez
// de descarta-los. Para a regex: "Espa(ñ|n)ol|🇪🇸" sem eles virava
// "Espa(|n)ol||", e a alternativa vazia casa com TUDO. A grade da TV continua
// com o alfabeto do chamador. A proxima abertura volta a so ASCII.
void teclado_aceitar_utf8(int liga);
// Linha de contexto da PROXIMA modal ("Contas e serviços · Chaves"), em caixa
// alta acima do titulo. Consumida pela abertura seguinte.
void teclado_contexto(const char *kicker);
int  teclado_mascarado(void);
void teclado_ocultar_contador(int ocultar);
int  teclado_contador_visivel(void);
int  teclado_aberto(void);
// Encerra imediatamente a modal sem fade de saida e limpa estado/resultado/IME/QR.
void teclado_fechar_imediato(void);
// Modo de apresentacao da PROXIMA abertura: 0 = modal central; 1 = folha
// fixa na direita, com o campo e a grade na MESMA ilha (o teclado embutido do
// mock de servidores). O modo volta a 0 depois de abrir.
void teclado_apresentacao(int modo);
// Uma linha verde no topo da folha (ex.: o celular desta pessoa esta na sala).
// Vale para a PROXIMA abertura.
void teclado_folha_aviso(const char *texto);
// Ate 4 frases prontas numa fileira acima das teclas (so na folha da TV), para a
// PROXIMA abertura. OK numa delas conclui a modal; teclado_frase_escolhida diz
// qual foi (-1 = nenhuma) e zera na leitura.
void teclado_folha_frases(const char *const *frases, int n);
int  teclado_frase_escolhida(void);
// Depois de abrir: a modal central vai para o meio dos primeiros `vao` pixels da tela, sem
// escurecer o painel da direita. A proxima abertura volta ao centro.
void teclado_ao_lado(float vao);
// O teclado da folha da TV (teclado_folha.inc): quem abre monta e desenha a folha
// com teclado_folha_montar (folhatv.h) enquanto teclado_folha() for 1.
enum { TECLADO_FOLHA_TV = 2 };
int  teclado_folha(void);
// PIN (alfabeto so de digitos e tipo SENHA): de quem e. Depois de abrir.
void teclado_folha_dono(const char *nome, void (*avatar)(GfxRect r, int p, float a), int p);
// Os botoes de fora que ja dizem COMO escrever (Dock, D3-05: "Falar" e "Pelo
// celular"): teclado_modo_existe diz se o aparelho tem o modo, e
// teclado_iniciar_modo, chamado depois de abrir, entra nele direto.
enum { TECLADO_MODO_FALAR = 1, TECLADO_MODO_CELULAR };
int  teclado_modo_existe(int modo);
void teclado_iniciar_modo(int modo);
// Para testes: foco na coluna da esquerda (0 na grade; 1 campo, 2 Falar,
// 3 Digitar pelo celular, 4 o segmento Teclado da TV).
int  teclado_foco_campo(void);
// Para testes: camada a vista (0 letras, 1 sinais) e maiusculas (0 desligada,
// 1 so a proxima letra, 2 travada).
int  teclado_camada(void);
int  teclado_caixa(void);
#ifdef AJUSTES_TESTE
int  teclado_teste_colunas(void);
char teclado_teste_glifo(void);
#endif
// Para testes: finge o que existe neste aparelho (teclado da TV, voz,
// celular); -1 devolve cada um ao que o aparelho diz.
void teclado_teste_modos(int ime, int voz, int cel);
// Para testes: em que parte da modal o foco esta.
enum { TECLADO_FOCO_ESQUERDA = 0, TECLADO_FOCO_CARACTERE, TECLADO_FOCO_MEIO, TECLADO_FOCO_ACOES };
int  teclado_foco_tipo(void);
// Para testes: finge em que fileira do segmentado cada modo caiu (a quebra de
// verdade e medida no desenho e depende do idioma). Vale ate o proximo desenho.
void teclado_teste_quebra(int f0, int f1, int f2);
void teclado_evento(const SDL_Event *e);
void teclado_atualizar(float dt, Uint32 agora);
void teclado_desenhar(Uint32 agora);
int  teclado_painel_furo(float *x, float *y, float *w, float *h);

// O que aconteceu, CONSUMIDO NA LEITURA (mesmo contrato de
// recomenda_pediu_abrir): quem pergunta duas vezes recebe TECLADO_NADA na
// segunda, e nao age duas vezes sobre o mesmo OK.
enum { TECLADO_NADA = 0, TECLADO_PRONTO, TECLADO_CANCELOU };
int  teclado_resultado(void);
// O CAMPO PELO COMPANION (celular ja pareado). _id: numero desta abertura, 0 sem
// teclado, em campo que nao aceita celular (teclado_segredo) ou em PIN, que so
// entra pelo controle da TV. _receber: o texto inteiro do campo; `pronto` conclui
// como o OK. 0 = o campo ja nao e aquele, ou `pronto` com valor que ele nao aceita.
int  teclado_campo_id(void);
void teclado_campo_info(char *titulo, size_t nT, char *dica, size_t nD, int *senha, int *max);
int  teclado_campo_receber(int id, const char *t, int pronto);
// A FOLHA DO CELULAR (tecladocel.c) no lugar do teclado da TV. Sem ninguem ligado, o botao
// do celular abre o QR da rede de casa, como sempre. `folha` e um Folha (folhatv.h).
typedef struct {
  int  (*pode)(void);
  int  (*abrir)(const char *contexto, const char *campo, int senha);
  int  (*evento)(const SDL_Event *e);
  void (*atualizar)(float dt);
  int  (*montar)(void *folha, int id);
  int  (*recebeu)(void);      // 1 = a folha mostra o que chegou; o teclado nao conclui sozinho
  void (*fechou)(void);
  int  (*conectado)(void);    // 1 = celular pareado/conectado pronto para abrir direto sem teclado na tela
} TecladoCel;
void teclado_ligar_celular(const TecladoCel *c);
int  teclado_celular_conectado(void);   // 1 = celular pareado pronto para chamar direto
void teclado_folha_salvar(void);   // conclui com o que esta no campo
void teclado_qr_rede(void);        // o QR da rede de casa, dentro da folha do teclado
// O que foi digitado. Continua valido depois de teclado_resultado(); so a
// proxima abertura o zera.
const char *teclado_texto(void);
// Zera o que foi digitado (senha): quem leu teclado_texto() e nao precisa mais.
void teclado_esquecer(void);

#endif
