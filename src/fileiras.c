#include "fileiras.h"
#include "catalogo.h"  // CAT_PREFIXO_FAROL (origem farol_, Farol 45)
#include "homeassistiu.h"
#include "homefil.h"
#include "homekit.h"
#include "ajustes.h"   // PALCO_* (#659)
#include "dados.h"
#include "addons.h"
#include "addonurl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <stdatomic.h>
#include "perfisessao.h"

extern unsigned addons_versao(void) NV_PERFIL_OPCIONAL;
extern int addons_perfil_da_lista(void) NV_PERFIL_OPCIONAL;
extern int addons_travar_lista(unsigned, int) NV_PERFIL_OPCIONAL;
extern void addons_destravar_lista(void) NV_PERFIL_OPCIONAL;

// Uma linha da escolha local. A ORDEM do vetor E a ordem da home: nao ha campo
// de posicao porque um numero de ordem gravado ao lado do indice sempre acaba
// discordando dele — foi o que o formato moderno do blob da conta precisou
// resolver com um sort, e aqui basta mover o elemento.
// DOIS JEITOS DE ESTAR FORA DA HOME (issue #197). 1 e a PESSOA dizendo "nao
// quero" (removeu, ou baixou o limite); 2 e o catalogo que a cota por addon
// deixou de fora e so esta na lista para PODER ser escolhido
// (fil_registrar_se_couber). Os dois aparecem na aba "Fora da Home"; so o 1 e
// escolha — so ele desliga o catalogo para a descoberta (fil_oculta), protege
// da poda e do despejo. O 2 nao ocupa vaga nem fila, e vira ligado quando a
// descoberta passa a pedi-lo. No arquivo e o mesmo campo: versao anterior le 2
// como oculta, que e o mesmo lugar da tela.
#define OC_PESSOA   1
#define OC_SUGESTAO 2
#define OC_COLECAO  3  // removed account collection; Add explicitly releases it
typedef struct {
  char chave[FIL_CHAVE];
  char titulo[FIL_TITULO];
  int  oculta;   // 0, OC_PESSOA ou OC_SUGESTAO
  int  tipo;    // FilTipo
  int  tam;     // FilTam
  // NA FILA POR ESCOLHA. So quem foi ADICIONADO com a home cheia fica ligado
  // alem do limite; tudo o mais que passar do limite vira "fora" quando a
  // folha abre (fil_normalizar). Sem esta marca nao ha como distinguir "a
  // pessoa pediu e esta esperando vaga" de "sobrou do arquivo antigo" ou de
  // "o addon declarou hoje e entrou no fim ligado". Vai para o arquivo como
  // quinto numero, ANTES do titulo; o leitor aceita a linha sem ele.
  int  fila;
  int servidorOrdem, servidorOcultarVistos;
  // SO EM MEMORIA — nao entram no arquivo. Ver o cabecalho de fil_registrar em
  // fileiras.h: o formato gravado tem o titulo no fim da linha e acrescentar
  // campos faria o arquivo de quem ja usa o app ser descartado inteiro.
  char addon[48];      // nome do addon que declara o catalogo; "" desconhecido
  char conteudo[8];    // "movie" | "series" | ""
  int  itens;          // titulos que a fileira tem agora; -1 desconhecido
  int  vista;          // registrada nesta sessao (descoberta ou home)
  int  naHome;         // estava na ultima lista que a home montou
  int  doDisco;        // a fileira foi lida por carregar()
  int  gravada;        // a fileira ja foi persistida neste perfil
  int  ocultaConta;    // current account visibility; not a personal preference
  int  emColecao;      // visible collection owns this source; runtime projection
  int  semAddon;       // runtime only: no ENABLED add-on declares this catalog any more (#319)
  int  visPessoal;     // explicit TV add/remove, persisted as an optional line
  // #360 EDGE-TRIGGER: 1 quando a fileira foi ADICIONADA nesta TV com a conta
  // ja dizendo "desligada" — escolha local consciente contra o estado conhecido,
  // vale para sempre. Add com a conta ligada nao congela nada: se a conta
  // desligar a fileira depois, o sync (mao unica, so puxa) esconde aqui
  // tambem. Linha opcional "addvence" no arquivo, como "visibilidade".
  int  addVenceConta;
  int  semDecl;        // runtime only (#204): no manifest read this session declares this exact catalog; takes no Home slot (#545)
  // CATALOGO NOVO QUE A PESSOA AINDA NAO TOCOU (#358). Marcado em registrar() ao
  // criar a linha e gravado como linha opcional "nova <chave>" (arquivo antigo
  // nao a tem). Vale ate a pessoa agir (alternar/adicionar/remover) ou a folha
  // normalizar. Se ao normalizar ele cai alem do limite, vai para a FILA e nao
  // para "Fora": a pessoa nunca pediu para tirar, so nao coube. Linha que ja
  // estava no arquivo sem a marca segue a regra antiga (alem do limite = Fora).
  int  nova;
  // ORDEM DOS ITENS da fileira de COLECAO (FilOrdem, 2.0.5). Gravada como
  // linha opcional "ordemfileira" — o mesmo truque de "visibilidade": o
  // formato posicional da linha `linha` nao muda e o arquivo de quem ja usa
  // o app continua valendo byte a byte.
  int  ordem;
  // FUNDO DO PALCO desta fileira (#659): modo+1 (0 = herda o global de
  // Ajustes), gravado como linha opcional "palco <chave> <modo>".
  int  palco;
} Linha;

static Linha linhas[FIL_MAX];
static int   nLinhas;
static int   limite = FIL_LIMITE_PADRAO;
// PERFIL DONO DESTA ESCOLHA. Ate aqui fileirasui.txt era UM por aparelho:
// quem trocava de perfil na tela "Quem esta assistindo?" herdava a home que o
// outro arrumou. Agora cada perfil tem o seu (fileirasui-p<N>.txt); 0 e o
// nome antigo, que continua valendo para quem nunca escolheu perfil e serve de
// SEMENTE para o primeiro arquivo do PERFIL 1 so (ver carregar) — ninguem perde
// a ordem que ja tinha no dia em que a separacao entrou, e ninguem herda a do
// perfil 1.
static int   perfil;
static const char *arquivoDoPerfil(void) {
  static char nome[48];
  if (perfil <= 0) return "fileirasui.txt";
  snprintf(nome, sizeof nome, "fileirasui-p%d.txt", perfil);
  return nome;
}
static int   ordemLocal;      // 1 = a pessoa MOVEU algo; ver fil_tem_ordem
static int   carregado;
// Arraste da folha de Ajustes: a ordem visivel pode mudar em memoria, mas o
// arquivo e a marca de ordem local so valem na confirmacao. O retrato tambem
// protege a gravacao concorrente de levar a previa junto.
struct FilSnapshot;
static struct FilSnapshot *arrasteAntes;
static int arrasteAtivo, arrastePerfil;
static unsigned arrasteRevisao, arrastePerfilGeracao;
// Generation of the profile that owns linhas[]; bumped on every real switch.
static unsigned perfilGeracao;
static struct FilSnapshot *salvarEstado(void);
static void restaurarEstado(const struct FilSnapshot *);
static int arrasteOrdemCanonico(void);
// 1 = arquivo lido e NENHUMA fileira tem ordem propria: fil_ordem responde sem a
// trava. So vira 1 em publicarOrdem, com a trava na mao; ver fil_ordem.
static atomic_int semOrdem;
static void publicarOrdem(void) {
  int sem = carregado;
  for (int i = 0; i < nLinhas && sem; i++) if (linhas[i].ordem > 0) sem = 0;
  atomic_store(&semOrdem, sem);
}
// LIMPEZA DO #197 JA FEITA NESTE ARQUIVO (linha "migracao 197"). Arquivo que
// nasce nesta versao ja nasce limpo; so o que veio de antes passa por ela, e
// uma vez so. Ver fil_migrar_197.
static int   migrado197;
static int   registroSujo;   // ver fil_gravar_registro
// FONTE DO DESTAQUE. "" = automatico (os primeiros titulos do catalogo, que e
// o que a home sempre fez), "*" = sorteio do catalogo, qualquer outra coisa = a
// chave da fileira que alimenta o destaque.
//
// Mora aqui e nao em ajustes.txt porque o valor E UMA CHAVE DE FILEIRA: quem
// sabe se ela ainda existe, quem a renomeia e quem a poda quando o addon sai da
// conta e este arquivo. Em ajustes.txt seria um texto solto que ninguem
// revisita.
static char  heroFonte[FIL_CHAVE];
static char donoAuto[128];
static unsigned revisao;
static struct {
  char chave[FIL_CHAVE];
  unsigned geracao;
  int tipo, tamanho;
} previaEstilo;
// Lista COMPLETA e identificada da conta deste perfil. So em memoria: impede
// que uma foto antiga da Home recrie catalogos que acabamos de apagar.
#define FIL_ADDONS_MAX ADDONS_MAX
static struct { char id[FIL_CHAVE], base[NV_ADDON_URL_MAX]; } addonsConta[FIL_ADDONS_MAX];
static int nAddonsConta = -1, addonsContaCompleta, addonsContaVinculada;
static unsigned addonsContaVersao;
static unsigned addonsContaSerie;   // sobe quando o retrato muda; ver fil_assinatura
static void esquecerAddonsConta(void) {
  addonsContaSerie++;
  memset(addonsConta, 0, sizeof addonsConta); nAddonsConta = -1; addonsContaCompleta = 0;
  addonsContaVinculada = 0; addonsContaVersao = 0;
}
// A leitura acontece no fio da DESCOBERTA (montar) e a escrita no fio de
// desenho (tela de Ajustes). Sao os dois unicos, e a secao critica e uma varredura
// de 64 strings — mutex simples, sem leitura sem trava: uma lista sendo
// reordenada no meio de uma varredura devolveria a mesma fileira duas vezes.
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

// Rotulos em portugues. Passam por i18n em text.c como todo texto de tela; os
// pares en estao em idioma_tab.h.
static const char *TIPO_ROT[FIL_TIPO_N] = {
  "Automático", "Cartaz em pé", "Destaque largo", "Coleção", "Serviço", "Ranking empilhado",
  "Destaque 4:3", "Ranking numerado", "Faixa com título",
  "Destaque 4:3 médio", "Destaque 4:3 grande",
  "Linha do tempo", "Cartaz com ficha", "Palco", "Redonda", "Herói",
  "Pôster grande", "Herói dividido",
  "Pôster grande menor", "Pôster grande maior", "Rico"
};
static const char *TAM_ROT[FIL_TAM_N] = { "Compacto", "Padrão", "Grande" };
// 0,85 e 1,2 e nao 0,5 e 2,0: o card do web mede 212x322 e o passo da fileira
// foi dimensionado para ele. Um fator maior que ~1,2 faz a fileira deitada
// ocupar mais que a metade util da tela e a de baixo sair do recorte.
static const float TAM_ESC[FIL_TAM_N] = { 0.85f, 1.0f, 1.2f };

const char *fil_tipo_rotulo(int t) {
  return (t >= 0 && t < FIL_TIPO_N) ? TIPO_ROT[t] : TIPO_ROT[FIL_TIPO_AUTO];
}
const char *fil_tam_rotulo(int t) {
  return (t >= 0 && t < FIL_TAM_N) ? TAM_ROT[t] : TAM_ROT[FIL_TAM_PADRAO];
}
float fil_tam_escala(int t) {
  return (t >= 0 && t < FIL_TAM_N) ? TAM_ESC[t] : 1.0f;
}
// 1,25 e 1,5 sobre os 540x405 do 4:3: 675x506 e 810x608. O maior MEDIDO na
// foto da Apple TV que o dono mandou (01/10): o card ocupa 42% da largura da
// tela, 595 de 1404 px na foto, que em 1920 sao ~810 — dois cards e um pedaco
// do terceiro por tela. O medio fica no meio do caminho.
#define FATOR_4_3_M 1.25f
#define FATOR_4_3_G 1.5f
// Pôster grande: o M e o de sempre (1); o menor cabe mais cartazes, o maior e
// 25% maior (a Moderna/Padrao limita a ALTURA, home.c alargaPosterG).
#define FATOR_PG_P 0.8f
#define FATOR_PG_G 1.25f
float fil_tipo_fator(int t) {
  if (t == FIL_TIPO_DESTAQUE_QUADRADO_M) return FATOR_4_3_M;
  if (t == FIL_TIPO_DESTAQUE_QUADRADO_G) return FATOR_4_3_G;
  if (t == FIL_TIPO_POSTER_GRANDE_P) return FATOR_PG_P;
  if (t == FIL_TIPO_POSTER_GRANDE_G) return FATOR_PG_G;
  return 1.0f;
}

// ------------------------------------------------------------------ origem

// A CHAVE JA DIZ DE ONDE A FILEIRA VEIO; esta funcao so le o que esta la.
//
// As tres chaves sinteticas sao escritas a mao em home.c e nao existem em addon
// nenhum: "continue_watching" e a retomada, "social_activity" e o feed dos
// amigos e "last_session" e o "Retomar agora" do pos-player. O prefixo
// `collection_` e o que col_chave_grupo monta, e e o mesmo que a conta usa na
// ordem de catalogos (ver colecoes.h). Todo o resto e homeCatalogKey —
// <addonId>_<tipo>_<catalogoId> — e portanto catalogo de addon.
//
// NAO HA ORIGEM "LISTA DO TRAKT", e a ausencia foi conferida: a watchlist e a
// colecao do Trakt entram como ITENS do catalogo (descoberta.c, trakt_lista),
// nunca como fileira. Inventar um selo para uma origem que a home nao produz
// seria mentira na tela.
int fil_origem_de(const char *chave) {
  if (!chave || !chave[0]) return FIL_ORIGEM_APP;
  if (!strcmp(chave, "continue_watching") ||
      !strcmp(chave, "library") ||
      !strcmp(chave, HOME_ASSISTIU_CHAVE) ||
      !strcmp(chave, "social_activity") ||
      !strcmp(chave, "last_session") ||
      !strncmp(chave, CAT_PREFIXO_FAROL, sizeof CAT_PREFIXO_FAROL - 1) ||
      !strncmp(chave, CAT_PREFIXO_SENSE_USR, sizeof CAT_PREFIXO_SENSE_USR - 1))
    return FIL_ORIGEM_APP;
  if (!strncmp(chave, "jellyfin_", 9) || !strncmp(chave, "emby_", 5) ||
      !strncmp(chave, "plex_", 5) || !strncmp(chave, "srv:", 4)) return FIL_ORIGEM_SERVIDOR;
  if (!strncmp(chave, "collection_", 11) ||
      !strncmp(chave, "colpin_", 7)) return FIL_ORIGEM_COLECAO;
  return FIL_ORIGEM_CATALOGO;
}

// Rotulos CURTOS: o selo e lido de relance, a 3 m, ao lado do nome da fileira.
// A frase inteira mora em fil_origem_ajuda e vai para a area de ajuda.
static const char *ORIGEM_ROT[FIL_ORIGEM_N] = { "Do app", "Coleção", "Catálogo", "Servidores pessoais" };
// Icones REAIS (SVG rasterizado em art/icones), nunca forma desenhada a mao no
// shader — ver a nota de gfx_icone em gfx.h. So a folha de fileiras dos Ajustes
// usa este selo, entao ele e do mesmo Lucide (aj_*, tools/icones-lucide.sh) que
// o resto dos Ajustes: um "menu_home" cheio ao lado do traco fino da linha do
// destaque lia como dois apps na mesma tela.
static const char *ORIGEM_ICONE[FIL_ORIGEM_N] = {
  "aj_house",      // fileira montada pelo proprio app
  "aj_folders",    // grupo de colecoes (uma pasta de atalhos)
  "aj_puzzle",     // catalogo de addon (o encaixe de quebra-cabeca)
  "aj_server"
};
static const char *ORIGEM_AJUDA[FIL_ORIGEM_N] = {
  "Fileira montada pelo próprio app com o que você já assistiu ou salvou. Não vem de addon nenhum.",
  "Grupo de coleções: uma pasta de atalhos para catálogos, montada na sua conta.",
  "Catálogo de um addon. Cada fileira destas é um pedido pela rede quando a Home monta.",
  "Servidores pessoais"
};

const char *fil_origem_rotulo(int o) {
  return (o >= 0 && o < FIL_ORIGEM_N) ? ORIGEM_ROT[o] : ORIGEM_ROT[FIL_ORIGEM_APP];
}
const char *fil_origem_icone(int o) {
  return (o >= 0 && o < FIL_ORIGEM_N) ? ORIGEM_ICONE[o] : ORIGEM_ICONE[FIL_ORIGEM_APP];
}
const char *fil_origem_ajuda(int o) {
  return (o >= 0 && o < FIL_ORIGEM_N) ? ORIGEM_AJUDA[o] : ORIGEM_AJUDA[FIL_ORIGEM_APP];
}

// ------------------------------------------------------------------ arquivo

// Chaves SINTETICAS e grupos de colecao: a forma do card delas nao e escolha
// desta tela. Ver o cabecalho de fil_aceita_tipo em fileiras.h. E a mesma
// pergunta que fil_origem_de responde, e por isso nao ha uma segunda lista de
// chaves aqui: duas listas divergem no dia em que uma chave nova nascer.
//
// GRUPO DE COLECAO ESCOLHE FORMA desde o menu do cartaz: o web deixa cada pasta
// ser paisagem, quadrado ou pôster (tileShape), e a TV passou a desenhar as tres.
// So as fileiras do app ficam de fora.
// AS DO SENSE ACEITAM FORMA (25/12/2026): sao titulos de catalogo escolhidos pelo gosto, e o
// verso do card delas oferece "Estilo da fileira". So os rankings ficam de fora: a ordem
// ali nao e uma posicao.
static int doSense(const char *c) {
  return c && (!strncmp(c, CAT_PREFIXO_FAROL, sizeof CAT_PREFIXO_FAROL - 1) ||
               !strncmp(c, CAT_PREFIXO_SENSE_USR, sizeof CAT_PREFIXO_SENSE_USR - 1));
}
static int formaFixa(const char *chave) {
  return fil_origem_de(chave) == FIL_ORIGEM_APP && !doSense(chave);
}

// AS FORMAS QUE CADA ORIGEM ACEITA, na ordem em que o menu do cartaz e a tela
// de Ajustes as oferecem. O NUMERO GRAVADO E O MESMO FilTipo de sempre, e numa
// colecao ele quer dizer a forma equivalente do grupo:
//   FIL_TIPO_COLECAO           -> paisagem (a deitada intermediaria)
//   FIL_TIPO_DESTAQUE_QUADRADO -> quadrado
//   FIL_TIPO_CARTAZ            -> pôster
// Reaproveitar os numeros, e nao criar tres novos, mantem fileirasui.txt no
// formato de sempre e deixa a traducao para a medida num lugar so (home.c).
// Os dois rankings entram no fim (issue #201): o numeral grande da Dinamica e
// o "Top 10" de numero pequeno sobre o cartaz, que antes so a tela de Ajustes
// oferecia.
//
// TODAS AS FORMAS QUE O DESENHO SABE FAZER desde o modal de estilo: o menu
// antigo parava em sete linhas (CTX_MAX de ctxmenu.c), e por isso o Destaque
// 4:3 — que a tela de Ajustes ja oferecia — e a faixa com titulo da Dinamica
// (FIL_TIPO_LARGA) nao cabiam. Ordem: do menor ao maior, depois os rankings.
//
// UMA LINHA POR FORMA desde 01/10: as tres paisagens (compacta, media e
// grande) e os tres Destaques 4:3 sao a MESMA forma em tamanhos diferentes, e
// cada uma ocupando uma linha fazia a lista crescer sem dizer isso. A lista
// achatada (fil_estilos) sai desta, na mesma ordem.
static const FilEstiloLinha LINHAS_CAT[] = {
  { "Automático", 1, { FIL_TIPO_AUTO }, { "Automático" } },
  { "Pôsteres",   1, { FIL_TIPO_CARTAZ }, { "Pôsteres" } },
  { "Paisagem",   3, { FIL_TIPO_SERVICO, FIL_TIPO_COLECAO, FIL_TIPO_DESTAQUE },
                     { "Paisagem pequena", "Paisagem média", "Paisagem grande" } },
  { "Faixa com título", 1, { FIL_TIPO_LARGA }, { "Faixa com título" } },
  { "Destaque 4:3", 3, { FIL_TIPO_DESTAQUE_QUADRADO, FIL_TIPO_DESTAQUE_QUADRADO_M,
                         FIL_TIPO_DESTAQUE_QUADRADO_G },
                       { "Destaque 4:3", "Destaque 4:3 médio", "Destaque 4:3 grande" } },
  { "Ranking numerado",  1, { FIL_TIPO_RANKING }, { "Ranking numerado" } },
  { "Ranking empilhado", 1, { FIL_TIPO_TOP10 }, { "Ranking empilhado" } },
  { "Linha do tempo",    1, { FIL_TIPO_LINHA_TEMPO }, { "Linha do tempo" } },
  { "Cartaz com ficha",  1, { FIL_TIPO_FICHA }, { "Cartaz com ficha" } },
  { "Palco",             1, { FIL_TIPO_PALCO }, { "Palco" } },
  { "Redonda",           1, { FIL_TIPO_REDONDA }, { "Redonda" } },
  { "Herói",             1, { FIL_TIPO_HEROI }, { "Herói" } },
  { "Pôster grande",     3, { FIL_TIPO_POSTER_GRANDE_P, FIL_TIPO_POSTER_GRANDE, FIL_TIPO_POSTER_GRANDE_G },
                           { "Pôster grande menor", "Pôster grande", "Pôster grande maior" } },
  { "Herói dividido",    1, { FIL_TIPO_HEROI_DIVIDIDO }, { "Herói dividido" } },
  { "Rico", 1, { FIL_TIPO_RICO }, { "Rico" } },
};
#define N_LINHAS_CAT (int)(sizeof LINHAS_CAT / sizeof *LINHAS_CAT)

// A forma `t` vale para esta chave? Catalogo e colecao aceitam todo FilTipo (a
// tela de Ajustes oferece tambem Top 10 e 4:3): a fileira de colecao tem o MESMO
// conjunto de estilos da de catalogo, com a pasta no lugar do cartaz.
static int tipoValido(const char *chave, int t) {
  int o = fil_origem_de(chave);
  if (t == FIL_TIPO_AUTO) return 1;
  if (doSense(chave)) return t > 0 && t < FIL_TIPO_N && t != FIL_TIPO_RANKING && t != FIL_TIPO_TOP10;
  return (o == FIL_ORIGEM_CATALOGO || o == FIL_ORIGEM_COLECAO || o == FIL_ORIGEM_SERVIDOR) && t > 0 && t < FIL_TIPO_N;
}

static int limita(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

// GRAVA POR dados_gravar, E NAO COM fopen DIRETO. As duas coisas que o fopen
// direto nao fazia sao invisiveis no Mac e no webOS e FATAIS no Tizen:
//
//   1. NAO MARCA A LOJA COMO SUJA. No alvo Tizen "gravar" escreve em MEMFS, que
//      e RAM; o que leva o arquivo para o IndexedDB e dados_sincronizar(), e ela
//      so descarrega quando dados_gravar avisou que houve escrita. Sem esse
//      aviso a escolha de fileiras vivia ate a recarga e sumia — que e
//      exatamente o relato "mexo nos catalogos e eles nao recarregam ou salvam".
//   2. NAO PEGA A TRAVA DO SISTEMA DE ARQUIVOS. O FS do Emscripten e uma
//      estrutura JavaScript compartilhada entre os workers e NAO e segura entre
//      fios; esta funcao roda no fio do desenho (a tela de Ajustes) enquanto a
//      descoberta le no fio dela. O sintoma documentado de ignorar isso, em
//      dados.c, foi o app inteiro CONGELAR sem erro nenhum.
//
// dados_gravar ja e atomica (temporario + rename), ja pega a trava e ja marca a
// sujeira. Montar o texto e entrega-lo pronto e menos codigo do que estava aqui.
static char *serializar(void) {
  // Uma linha principal e ate seis registros opcionais por chave, mais o
  // cabecalho com a fonte do destaque e o dono da ordem automatica.
  size_t cap = FIL_CHAVE + 256 + (size_t)nLinhas * (7 * FIL_CHAVE + FIL_TITULO + 128);
  char *txt = malloc(cap);
  size_t k;
  int i;
  if (!txt) return NULL;
  // O comentario vai NO ARQUIVO: quem o encontrar pela primeira vez vai
  // procurar de onde ele e sincronizado, e a resposta e "de lugar nenhum".
  k = (size_t)snprintf(txt, cap,
        "# Fileiras da Home, escolha DESTE aparelho. Nunca e enviada para\n"
        "# a conta: ver o cabecalho de src/fileiras.h.\n"
        "limite %d\nordem %d\n", limite, ordemLocal);
  if (migrado197 && k < cap)
    k += (size_t)snprintf(txt + k, cap - k, "migracao 197\n");
  // Linha propria e com prefixo, como `limite` e `ordem`: o leitor ignora
  // prefixo que nao conhece, entao um arquivo escrito por esta versao continua
  // valendo numa anterior (ela so nao ve o destaque) e vice-versa.
  if (heroFonte[0] && k < cap)
    k += (size_t)snprintf(txt + k, cap - k, "hero %s\n", heroFonte);
  if (donoAuto[0] && k < cap)
    k += (size_t)snprintf(txt + k, cap - k, "conta_auto %s\n", donoAuto);
  for (i = 0; i < nLinhas && k < cap; i++)
    // Tabulacao e nao espaco: titulo de catalogo tem espaco dentro ("For You -
    // Filme") e a chave do Xperience carrega o id inteiro do addon.
    k += (size_t)snprintf(txt + k, cap - k, "linha %s\t%d\t%d\t%d\t%d\t%s\n",
                          linhas[i].chave, linhas[i].oculta, linhas[i].tipo,
                          linhas[i].tam, linhas[i].fila, linhas[i].titulo);
  for (i = 0; i < nLinhas && k < cap; i++)
    if (linhas[i].visPessoal)
      k += (size_t)snprintf(txt + k, cap - k, "visibilidade %s\n", linhas[i].chave);
  // Linha propria e opcional como "visibilidade": versao anterior nao a conhece
  // (ignora) e versao futura sem ela volta ao padrao "a conta vence".
  for (i = 0; i < nLinhas && k < cap; i++)
    if (linhas[i].visPessoal && linhas[i].addVenceConta)
      k += (size_t)snprintf(txt + k, cap - k, "addvence %s\n", linhas[i].chave);
  for (i = 0; i < nLinhas && k < cap; i++)
    if (linhas[i].nova)
      k += (size_t)snprintf(txt + k, cap - k, "nova %s\n", linhas[i].chave);
  for (i = 0; i < nLinhas && k < cap; i++)
    if (linhas[i].servidorOrdem || linhas[i].servidorOcultarVistos)
      k += (size_t)snprintf(txt + k, cap - k, "servidor %d %d %s\n", linhas[i].servidorOrdem, linhas[i].servidorOcultarVistos, linhas[i].chave);

  // ORDEM DOS ITENS da fileira de colecao (2.0.5): linha propria e opcional
  // como "visibilidade" — versao anterior nao a conhece (ignora) e arquivo
  // antigo, sem ela, volta ao padrao FIL_ORD_LISTA.
  for (i = 0; i < nLinhas && k < cap; i++)
    if (linhas[i].ordem > 0 && linhas[i].ordem < FIL_ORD_N)
      k += (size_t)snprintf(txt + k, cap - k, "ordemfileira %s %d\n",
                            linhas[i].chave, linhas[i].ordem);
  // FUNDO DO PALCO por fileira (#659): linha opcional como "ordemfileira";
  // arquivo sem ela volta a PALCO_PADRAO (o ajuste global manda em todas).
  // Sem PALCO_* aqui: fileiras.h nao inclui ajustes.h; a faixa valida (0..6)
  // e conferida por assert no quem grava/le.
  for (i = 0; i < nLinhas && k < cap; i++)
    if (linhas[i].palco > 0)
      k += (size_t)snprintf(txt + k, cap - k, "palco %s %d\n",
                            linhas[i].chave, linhas[i].palco - 1);

  if (k < cap) return txt;
  free(txt);
  return NULL;
}

static int gravar(void) {
  if (!carregado) return 0;
  // Durante o arraste a ordem em memoria e uma previa. Se outro escritor
  // precisar gravar no meio dela, o arquivo recebe a ordem de antes do
  // arraste com os demais campos atuais; a revisao sobe e a confirmacao/
  // cancelamento resolve o conflito sem persistir uma meia-ordem.
  struct FilSnapshot *atual = NULL;
  if (arrasteAtivo && arrasteAntes) {
    atual = salvarEstado();
    if (!atual || !arrasteOrdemCanonico()) { free(atual); return 0; }
  }
  char *txt = serializar();
  if (atual) { restaurarEstado(atual); free(atual); }
  if (!txt) return 0;
  int ok = dados_gravar(arquivoDoPerfil(), txt);
  free(txt);
  if (ok) {
    if (!arrasteAtivo)
      for (int i = 0; i < nLinhas; i++) linhas[i].gravada = 1;
    revisao++;
  }
  return ok;
}

static void carregar(void) {
  char buf[900];
  DadosLerEstado estado;
  carregado = 0;
  atomic_store(&semOrdem, 0);
  donoAuto[0] = 0;
  migrado197 = 0;
  // ZERA A FONTE DO DESTAQUE ANTES DE LER, e nao so ao achar a linha.
  //
  // `heroFonte` e estatico e carregar() roda de novo na TROCA DE PERFIL. Sem
  // isto, um perfil cuja escolha e o automatico (arquivo sem a linha `hero`)
  // herdava a fileira escolhida pelo perfil anterior — e o destaque do Gustavo
  // apareceria na home do Henrique sem ninguem ter escolhido nada. O teste que
  // pegou isso usa um arquivo de versao anterior, que e o mesmo caso: linha
  // ausente tem de significar "automatico", nunca "o que estava na memoria".
  heroFonte[0] = 0;
  size_t tam;
  char *txt = dados_ler_bytes(arquivoDoPerfil(), &tam, &estado);
  // Perfil sem arquivo proprio ainda: SO O PERFIL 1 comeca do arquivo antigo
  // do aparelho. A primeira mutacao grava o proprio.
  //
  // Antes QUALQUER perfil sem arquivo semeava de fileirasui.txt — e esse
  // arquivo e a escolha de quem usava o app antes da separacao, que sincronizava
  // sempre o perfil 1 (perfis.h). O perfil 2 abria com a ordem, o limite e o
  // destaque do perfil 1: relato do dono na C9, "o perfil 2 mostra as mesmas
  // fileiras do 1". Os outros perfis comecam do padrao (ordem automatica).
  if (estado == DADOS_LER_AUSENTE && perfil == 1)
    txt = dados_ler_bytes("fileirasui.txt", &tam, &estado);
  if (estado == DADOS_LER_ERRO) return;
  carregado = 1;
  // Sem arquivo: nada de antes para limpar.
  if (!txt) { migrado197 = 1; return; }
  const char *fimTxt = txt + tam;
  for (const char *linha = txt; linha < fimTxt;) {
    while (linha < fimTxt && (*linha == '\0' || *linha == '\r' || *linha == '\n')) linha++;
    if (linha == fimTxt) break;
    const char *eol = memchr(linha, '\n', (size_t)(fimTxt - linha));
    size_t n = (size_t)((eol ? eol : fimTxt) - linha);
    if (n >= sizeof buf) n = sizeof buf - 1;
    memcpy(buf, linha, n);
    buf[n] = 0;
    linha = eol ? eol + 1 : fimTxt;
    char *fim = buf + strlen(buf);
    while (fim > buf && (fim[-1] == '\n' || fim[-1] == '\r')) *--fim = 0;
    if (!buf[0] || buf[0] == '#') continue;
    if (!strncmp(buf, "limite ", 7)) {
      limite = limita(atoi(buf + 7), FIL_LIMITE_MIN, FIL_LIMITE_MAX);
    } else if (!strncmp(buf, "ordem ", 6)) {
      ordemLocal = atoi(buf + 6) ? 1 : 0;
    } else if (!strcmp(buf, "migracao 197")) {
      migrado197 = 1;
    } else if (!strncmp(buf, "hero ", 5)) {
      snprintf(heroFonte, sizeof heroFonte, "%s", buf + 5);
    } else if (!strncmp(buf, "conta_auto ", 11)) {
      snprintf(donoAuto, sizeof donoAuto, "%s", buf + 11);
    } else if (!strncmp(buf, "nova ", 5)) {
      for (int i = 0; i < nLinhas; i++)
        if (!strcmp(linhas[i].chave, buf + 5)) linhas[i].nova = 1;
    } else if (!strncmp(buf, "ordemfileira ", 13)) {
      // A chave termina no PRIMEIRO espaco; o resto e o numero. Chave de
      // fileira nunca tem espaco (e <addonId>_<tipo>_<catalogoId> ou
      // collection_<id>), e valor fora da faixa volta ao padrao na leitura.
      char *esp = strchr(buf + 13, ' ');
      if (esp) {
        *esp = 0;
        int o = atoi(esp + 1);
        if (o > 0 && o < FIL_ORD_N)
          for (int i = 0; i < nLinhas; i++)
            if (!strcmp(linhas[i].chave, buf + 13)) linhas[i].ordem = o;
      }
    } else if (!strncmp(buf, "palco ", 6)) {
      // "palco <chave> <modo>": a chave termina no primeiro espaco, como em
      // "ordemfileira"; modo fora da faixa volta a PALCO_PADRAO na leitura.
      char *esp = strchr(buf + 6, ' ');
      if (esp) {
        *esp = 0;
        int m = atoi(esp + 1);
        if (m >= 0 && m < PALCO_N)
          for (int i = 0; i < nLinhas; i++)
            if (!strcmp(linhas[i].chave, buf + 6)) linhas[i].palco = m + 1;
      }
    } else if (!strncmp(buf, "visibilidade ", 13)) {
      for (int i = 0; i < nLinhas; i++)
        if (!strcmp(linhas[i].chave, buf + 13)) linhas[i].visPessoal = 1;
    } else if (!strncmp(buf, "addvence ", 9)) {
      for (int i = 0; i < nLinhas; i++)
        if (!strcmp(linhas[i].chave, buf + 9)) linhas[i].addVenceConta = 1;
    } else if (!strncmp(buf, "servidor ", 9)) {
      int order, hide; char key[FIL_CHAVE];
      if (sscanf(buf + 9, "%d %d %191s", &order, &hide, key) == 3)
        for (int i = 0; i < nLinhas; i++) if (!strcmp(linhas[i].chave, key)) {
          linhas[i].servidorOrdem = order == 1; linhas[i].servidorOcultarVistos = hide == 1;
        }
    } else if (!strncmp(buf, "linha ", 6) && nLinhas < FIL_MAX) {
      char *p = buf + 6, *campo[4];
      int c;
      for (c = 0; c < 4; c++) {
        char *tab = strchr(p, '\t');
        // Linha truncada (arquivo de outra versao, ou editado a mao) e
        // DESCARTADA em vez de aplicada pela metade: metade dela poria a chave
        // de uma fileira com o tipo de outra.
        if (!tab) break;
        *tab = 0; campo[c] = p; p = tab + 1;
      }
      if (c < 4) continue;
      memset(&linhas[nLinhas], 0, sizeof linhas[nLinhas]);
      // QUINTO NUMERO OPCIONAL (fila), antes do titulo. Arquivo antigo nao o
      // tem, e ai `p` ja e o titulo. Um titulo nunca comeca por "digito+TAB".
      { char *tab = strchr(p, '\t');
        if (tab && tab > p && tab - p <= 2 && p[0] >= '0' && p[0] <= '9') {
          linhas[nLinhas].fila = atoi(p) ? 1 : 0;
          p = tab + 1;
        } }
      // -1 e nao 0: "ainda nao sei" e diferente de "vazia". Uma fileira lida do
      // arquivo so ganha contagem quando a home a monta nesta sessao, e mostrar
      // "0 títulos" antes disso acusaria de vazia uma fileira cheia.
      linhas[nLinhas].itens = -1;
      snprintf(linhas[nLinhas].chave,  FIL_CHAVE,  "%s", campo[0]);
      snprintf(linhas[nLinhas].titulo, FIL_TITULO, "%s", p);
      linhas[nLinhas].oculta = limita(atoi(campo[1]), 0, OC_COLECAO);
      linhas[nLinhas].tipo   = limita(atoi(campo[2]), 0, FIL_TIPO_N - 1);
      linhas[nLinhas].tam    = limita(atoi(campo[3]), 0, FIL_TAM_N - 1);
      if (!tipoValido(linhas[nLinhas].chave, linhas[nLinhas].tipo))
        linhas[nLinhas].tipo = FIL_TIPO_AUTO;
      linhas[nLinhas].doDisco = 1;
      linhas[nLinhas].gravada = 1;
      nLinhas++;
    }
  }
  free(txt);
  printf("[fileiras] escolha local: limite %d, %d fileira(s) conhecida(s)%s\n",
         limite, nLinhas, ordemLocal ? ", ordem propria" : "");
  fflush(stdout);
}

static int garantir(void) {
  if (!carregado) { carregar(); publicarOrdem(); }
  return carregado;
}

// ------------------------------------------------------------------ limite

static int tetoSessao;   // 0 = nenhum; ver fil_definir_teto_sessao

int fil_limite(void) {
  int v;
  pthread_mutex_lock(&trava);
  garantir();
  v = limite;
  if (tetoSessao > 0 && v > tetoSessao) v = tetoSessao;
  pthread_mutex_unlock(&trava);
  return v;
}

int fil_limite_gravado(void) {
  int v;
  pthread_mutex_lock(&trava);
  garantir();
  v = limite;
  pthread_mutex_unlock(&trava);
  return v;
}

int fil_limite_passo(int v, int dir) {
  int n;
#ifdef NV_ANDROID
  if (dir > 0 && v >= FIL_LIMITE_MAX_TV) return FIL_LIMITE_MAX;
  if (dir < 0 && v > FIL_LIMITE_MAX_TV) return FIL_LIMITE_MAX_TV;
#endif
  n = v + (dir > 0 ? 1 : dir < 0 ? -1 : 0);
  return limita(n, FIL_LIMITE_MIN, FIL_LIMITE_MAX);
}

int fil_limite_pede_aviso(int de, int para) {
#ifdef NV_ANDROID
  (void)de; (void)para;
  return 0;
#else
  return para > FIL_LIMITE_SEGURO && para > de;
#endif
}

int fil_limite_ilimitado(int v) {
#ifdef NV_ANDROID
  return v >= FIL_LIMITE_ILIMITADO;
#else
  (void)v;
  return 0;
#endif
}

void fil_definir_teto_sessao(int teto) {
  pthread_mutex_lock(&trava);
  tetoSessao = teto > 0 ? limita(teto, FIL_LIMITE_MIN, FIL_LIMITE_MAX) : 0;
  pthread_mutex_unlock(&trava);
}

// ----------------------------------------------------------------- destaque

const char *fil_hero_fonte(void) {
  static char copia[FIL_CHAVE];
  pthread_mutex_lock(&trava);
  garantir();
  snprintf(copia, sizeof copia, "%s", heroFonte);
  pthread_mutex_unlock(&trava);
  return copia;
}

void fil_definir_hero_fonte(const char *chave) {
  pthread_mutex_lock(&trava);
  if (!garantir()) { pthread_mutex_unlock(&trava); return; }
  if (strcmp(heroFonte, chave ? chave : "")) {
    snprintf(heroFonte, sizeof heroFonte, "%s", chave ? chave : "");
    gravar();
  }
  pthread_mutex_unlock(&trava);
}

// As primeiras `limite` linhas LIGADAS, na ordem local, sao a home; as ligadas
// depois disso sao a FILA (entram sozinhas quando alguem sai); as ocultas estao
// fora. Ver fil_estado. Devolve, para a linha i, quantas ligadas ha antes dela.
static int posicaoLigada(int i) {
  int k, p = 0;
  for (k = 0; k < i && k < nLinhas; k++)
    if (!linhas[k].oculta && !linhas[k].ocultaConta && !linhas[k].emColecao && !linhas[k].semAddon && !linhas[k].semDecl &&
        fil_origem_de(linhas[k].chave) == FIL_ORIGEM_CATALOGO) p++;
  return p;
}

// LIMITE MENOR: quem ficou de fora VIRA "fora da home", e nao fila. Decisao
// do dono ("viram fora da home"): a fila e para quem a pessoa ACABOU de
// pedir e nao coube; quem foi empurrado por um limite menor nao pediu
// nada, e re-entrar sozinho depois seria a home mudando por conta propria.
static void ocultarAlem(int n) {
  int i, p = 0;
  for (i = 0; i < nLinhas; i++) {
    if (linhas[i].oculta || linhas[i].ocultaConta || linhas[i].emColecao || linhas[i].semAddon || linhas[i].semDecl ||
        fil_origem_de(linhas[i].chave) != FIL_ORIGEM_CATALOGO) continue;
    if (p >= n) { linhas[i].oculta = OC_PESSOA; linhas[i].fila = 0; }
    p++;
  }
}

// Limite no inicio da rajada de fil_ajustar_limite; 0 = nenhuma em curso.
static int limiteOrigem;

void fil_definir_limite(int n) {
  pthread_mutex_lock(&trava);
  if (!garantir()) { pthread_mutex_unlock(&trava); return; }
  limiteOrigem = 0;
  n = limita(n, FIL_LIMITE_MIN, FIL_LIMITE_MAX);
  if (n != limite) {
    if (n < limite) ocultarAlem(n);
    limite = n; gravar();
  }
  pthread_mutex_unlock(&trava);
}

// A RAJADA DA SETA (issue #197). Na tela de Ajustes o limite muda um passo por
// toque e a seta segurada repete: ir de 15 a 20 passando por 3 escondia, no
// caminho, tudo depois da terceira ligada — e subir de volta nao desfazia.
// Medido no log do relator (UA55TU8200): "limite 15" -> "limite 3" -> "2
// fileiras na tela (limite 20, 16 fileira(s) no catalogo)". Agora os passos so
// mudam o numero (a home ja segue o valor da vez) e a decisao do dono vale UMA
// vez, no fim da edicao, comparando o valor final com o de partida.
void fil_ajustar_limite(int n) {
  pthread_mutex_lock(&trava);
  if (!garantir()) { pthread_mutex_unlock(&trava); return; }
  if (!limiteOrigem) limiteOrigem = limite;
  n = limita(n, FIL_LIMITE_MIN, FIL_LIMITE_MAX);
  if (n != limite) { limite = n; gravar(); }
  pthread_mutex_unlock(&trava);
}

void fil_confirmar_limite(void) {
  pthread_mutex_lock(&trava);
  if (limiteOrigem) {
    if (limite < limiteOrigem) { ocultarAlem(limite); gravar(); }
    limiteOrigem = 0;
  }
  pthread_mutex_unlock(&trava);
}

int fil_estado(int i) {
  int r = FIL_FORA;
  pthread_mutex_lock(&trava);
  garantir();
  if (i >= 0 && i < nLinhas && !linhas[i].oculta && !linhas[i].ocultaConta && !linhas[i].emColecao && !linhas[i].semAddon && !linhas[i].semDecl)
    r = fil_origem_de(linhas[i].chave) != FIL_ORIGEM_CATALOGO ||
        posicaoLigada(i) < limite ? FIL_NA_HOME : FIL_NA_FILA;
  pthread_mutex_unlock(&trava);
  return r;
}

// Estado de uma fileira pela CHAVE: FIL_NA_HOME, FIL_NA_FILA ou FIL_FORA; -1 se
// a tabela nao a conhece (ainda nao foi registrada). E a mesma regra do editor
// (fil_estado), para a home nao desenhar o que o editor diz que esta na fila.
static int achar(const char *chave);
int fil_estado_chave(const char *chave) {
  int i, r = -1;
  if (!chave || !chave[0]) return -1;
  pthread_mutex_lock(&trava);
  garantir();
  i = achar(chave);
  if (i >= 0) r = linhas[i].oculta || linhas[i].ocultaConta || linhas[i].emColecao || linhas[i].semAddon || linhas[i].semDecl ? FIL_FORA
                : (fil_origem_de(linhas[i].chave) != FIL_ORIGEM_CATALOGO ||
                   posicaoLigada(i) < limite ? FIL_NA_HOME : FIL_NA_FILA);
  pthread_mutex_unlock(&trava);
  return r;
}

int fil_n_na_home(void) {
  int i, p = 0, livres = 0;
  pthread_mutex_lock(&trava);
  garantir();
  for (i = 0; i < nLinhas; i++) if (!linhas[i].oculta && !linhas[i].ocultaConta && !linhas[i].emColecao && !linhas[i].semAddon && !linhas[i].semDecl) {
    if (fil_origem_de(linhas[i].chave) == FIL_ORIGEM_CATALOGO) p++;
    else livres++;
  }
  pthread_mutex_unlock(&trava);
  return livres + (p < limite ? p : limite);
}
int fil_n_capacidade(void) {
  int p = 0;
  pthread_mutex_lock(&trava);
  garantir();
  for (int i = 0; i < nLinhas; i++)
    if (!linhas[i].oculta && !linhas[i].ocultaConta && !linhas[i].emColecao && !linhas[i].semAddon && !linhas[i].semDecl &&
        fil_origem_de(linhas[i].chave) == FIL_ORIGEM_CATALOGO) p++;
  int n = p < limite ? p : limite;
  pthread_mutex_unlock(&trava);
  return n;
}

int fil_n_fila(void) {
  int i, p = 0;
  pthread_mutex_lock(&trava);
  garantir();
  for (i = 0; i < nLinhas; i++)
    if (!linhas[i].oculta && !linhas[i].ocultaConta && !linhas[i].emColecao && !linhas[i].semAddon && !linhas[i].semDecl &&
        fil_origem_de(linhas[i].chave) == FIL_ORIGEM_CATALOGO) p++;
  pthread_mutex_unlock(&trava);
  return p > limite ? p - limite : 0;
}

// ADICIONAR A HOME: liga e vai para o FIM do bloco ligado. Se ainda cabe no
// limite, entra na home; senao entra na fila, atras de quem ja esperava — e
// sobe sozinha quando alguem for removido, porque a fila e so a ordem. Devolve
// o indice novo da linha (ela pode ter se movido) e escreve o estado em
// `estado`. Marca ordemLocal: colocar alguem no fim e uma escolha de posicao.
int fil_adicionar(int i, int *estado) {
  int j, ultimo = -1;
  Linha tmp;
  pthread_mutex_lock(&trava);
  garantir();
  if (i < 0 || i >= nLinhas) { pthread_mutex_unlock(&trava); if (estado) *estado = FIL_FORA; return i; }
  linhas[i].oculta = 0;
  linhas[i].visPessoal = 1;
  // Snapshot do momento do add (#360): so e escolha contra a conta se a conta
  // ja dizia "desligada" quando a pessoa adicionou.
  linhas[i].addVenceConta = linhas[i].ocultaConta;
  // #327: adicionar e uma escolha que VENCE a colecao. Sem isto o catalogo
  // engolido por uma pasta visivel continuava emColecao, o estado seguia
  // "fora" e a tela dizia "Adicionada" sem nada mudar.
  linhas[i].emColecao = 0;
  // Adicionar tambem vence o "desligado" vindo da ordem da conta: sem isto a
  // tela dizia "Added to Home" e a linha ficava em "Not on Home".
  linhas[i].ocultaConta = 0;
  linhas[i].nova = 0;
  for (j = nLinhas - 1; j >= 0; j--) if (!linhas[j].oculta && j != i) { ultimo = j; break; }
  // Ja esta depois do ultimo ligado: nao ha para onde ir.
  if (ultimo >= 0 && i < ultimo) {
    tmp = linhas[i];
    memmove(&linhas[i], &linhas[i + 1], sizeof(Linha) * (size_t)(ultimo - i));
    linhas[ultimo] = tmp;
    i = ultimo;
    ordemLocal = 1;
  }
  linhas[i].fila = fil_origem_de(linhas[i].chave) != FIL_ORIGEM_CATALOGO ||
                  posicaoLigada(i) < limite ? 0 : 1;
  if (estado) *estado = linhas[i].fila ? FIL_NA_FILA : FIL_NA_HOME;
  gravar();
  pthread_mutex_unlock(&trava);
  return i;
}

// NORMALIZA: ligada alem do limite SEM a marca de fila vira "fora"; ligada
// dentro do limite perde a marca (ja entrou). Decisao do dono: "o que tiver
// fora do limite ja colocar no fora da home, para facilitar". Roda quando a
// folha abre e depois de cada leva de registros — e o que impede o arquivo
// antigo (100 ligadas, limite 14) de virar uma fila de 86.
//
// PROTECAO: linha que a home ESTA desenhando (naHome) nunca e escondida por
// aqui, mesmo alem do limite — e o caso da "vaga garantida por addon", que a
// descoberta promove para dentro da janela por conta propria.
void fil_normalizar(void) {
  int i, p = 0, mudou = 0, w = 0;
  pthread_mutex_lock(&trava);
  if (!garantir()) { pthread_mutex_unlock(&trava); return; }
  // #504: a folha abre com a lista DO ARQUIVO, e a limpeza da remocao do addon
  // (#365, em fil_marcar_sem_addon) e mais estreita: ela exige !vista, e uma
  // linha que a descoberta chegou a registrar — ou oculta pelo arquivo antigo
  // com a marca vista relida como tal — fica na aba "Fora da Home" para
  // sempre. Aqui nao se sabe a lista de addons da volta, so o semAddon ja
  // marcado: e a mesma barra de escolha da #365 (intocada pela pessoa), que e o
  // que separa "fantasma" de "a pessoa pediu isto e o addon pode voltar".
  for (i = 0; i < nLinhas; i++) {
    int morto = fil_origem_de(linhas[i].chave) == FIL_ORIGEM_CATALOGO &&
                linhas[i].semAddon && !linhas[i].naHome &&
                !linhas[i].ocultaConta && !linhas[i].emColecao &&
                linhas[i].oculta != OC_COLECAO &&
                !linhas[i].visPessoal && !linhas[i].fila &&
                linhas[i].tipo == FIL_TIPO_AUTO && linhas[i].tam == FIL_TAM_PADRAO &&
                !(heroFonte[0] && !strcmp(heroFonte, linhas[i].chave));
    if (morto) { mudou = 1; continue; }
    if (w != i) linhas[w] = linhas[i];
    w++;
  }
  if (w != nLinhas) { nLinhas = w; revisao++; }
  for (i = 0; i < nLinhas; i++) {
    int nova = linhas[i].nova;
    if (linhas[i].oculta || linhas[i].ocultaConta || linhas[i].emColecao || linhas[i].semAddon || linhas[i].semDecl) {
      if (nova && (linhas[i].oculta || linhas[i].ocultaConta)) { linhas[i].nova = 0; mudou = 1; }
      continue;
    }
    if (fil_origem_de(linhas[i].chave) != FIL_ORIGEM_CATALOGO) {
      if (linhas[i].fila) { linhas[i].fila = 0; mudou = 1; }
      if (nova) { linhas[i].nova = 0; mudou = 1; }
      continue;
    }
    if (p < limite) { if (linhas[i].fila) { linhas[i].fila = 0; mudou = 1; } }
    else if (!linhas[i].fila && !linhas[i].naHome) {
      // #358: catalogo novo e intocado que nao coube espera na FILA; so o que
      // ja estava no arquivo (ou a pessoa tirou) vai para Fora.
      if (nova) { linhas[i].fila = 1; linhas[i].nova = 0; mudou = 1; p++; continue; }
      linhas[i].oculta = OC_PESSOA; mudou = 1; continue;
    }
    if (nova) { linhas[i].nova = 0; mudou = 1; }
    p++;
  }
  if (mudou) gravar();
  pthread_mutex_unlock(&trava);
}

typedef struct FilSnapshot {
  int n, limite, ordemLocal, carregado, migrado197;
  char heroFonte[FIL_CHAVE], donoAuto[128];
  Linha linhas[];
} FilSnapshot;

static FilSnapshot *salvarEstado(void) {
  size_t bytes = (size_t)nLinhas * sizeof *linhas;
  FilSnapshot *antes = malloc(sizeof *antes + bytes);
  if (!antes) return NULL;
  antes->n = nLinhas;
  antes->limite = limite;
  antes->ordemLocal = ordemLocal;
  antes->carregado = carregado;
  antes->migrado197 = migrado197;
  memcpy(antes->heroFonte, heroFonte, sizeof heroFonte);
  memcpy(antes->donoAuto, donoAuto, sizeof donoAuto);
  memcpy(antes->linhas, linhas, bytes);
  return antes;
}

static void restaurarEstado(const FilSnapshot *antes) {
  nLinhas = antes->n;
  limite = antes->limite;
  ordemLocal = antes->ordemLocal;
  carregado = antes->carregado;
  migrado197 = antes->migrado197;
  memcpy(heroFonte, antes->heroFonte, sizeof heroFonte);
  memcpy(donoAuto, antes->donoAuto, sizeof donoAuto);
  memcpy(linhas, antes->linhas, (size_t)nLinhas * sizeof *linhas);
  publicarOrdem();
}

// Ordem canonica durante a previa: as chaves voltam as posicoes de antes do
// arraste, mas o CONTEUDO atual de cada linha fica. Assim uma gravacao
// concorrente preserva limite/visibilidade/forma novos sem transformar a
// previa em ordem persistida. Chaves nascidas depois vao para o fim.
static int arrasteOrdemCanonico(void) {
  if (!arrasteAntes) return 0;
  Linha *tmp = malloc((size_t)(nLinhas > 0 ? nLinhas : 1) * sizeof *tmp);
  unsigned char usada[FIL_MAX] = {0};
  int w = 0;
  if (!tmp) return 0;
  for (int a = 0; a < arrasteAntes->n; a++) {
    int j;
    for (j = 0; j < nLinhas; j++)
      if (!usada[j] && !strcmp(linhas[j].chave, arrasteAntes->linhas[a].chave)) break;
    if (j < nLinhas) { tmp[w++] = linhas[j]; usada[j] = 1; }
  }
  for (int j = 0; j < nLinhas; j++) if (!usada[j]) tmp[w++] = linhas[j];
  memcpy(linhas, tmp, (size_t)w * sizeof *tmp);
  nLinhas = w;
  free(tmp);
  return 1;
}

static int fileiraDeKit(const char *chave) {
  return !strncmp(chave, "collection_" HK_GRUPO_PREFIXO, sizeof "collection_" HK_GRUPO_PREFIXO - 1) ||
         !strncmp(chave, CF_PREFIXO "kit_", sizeof CF_PREFIXO "kit_" - 1);
}

// As chaves do kit sao posicionais. Se o JSON mudou em outro processo,
// uma fileira que so existia nesta sessao pode ter perdido seu dono.
static pthread_mutex_t kitVersaoTrava = PTHREAD_MUTEX_INITIALIZER;
static int kitPerfil = -1;
static uint64_t kitVersao;

static uint64_t versaoKit(const char *json, size_t tam) {
  if (!json) return 0;
  uint64_t hash = UINT64_C(14695981039346656037);
  for (size_t i = 0; i < tam; i++) hash = (hash ^ (unsigned char)json[i]) * UINT64_C(1099511628211);
  return hash ? hash : 1;
}

void fil_kit_carregado(int p, const char *json, size_t tam) {
  uint64_t versao = versaoKit(json, tam);
  pthread_mutex_lock(&kitVersaoTrava);
  kitPerfil = p;
  kitVersao = versao;
  pthread_mutex_unlock(&kitVersaoTrava);
}

int fil_kit_corresponde(int p, const char *json, size_t tam) {
  uint64_t versao = versaoKit(json, tam);
  pthread_mutex_lock(&kitVersaoTrava);
  int corresponde = p == kitPerfil && versao == kitVersao;
  pthread_mutex_unlock(&kitVersaoTrava);
  return corresponde;
}

static int recarregarMesclando(const FilSnapshot *antes, int preservarKit) {
  nLinhas = 0;
  ordemLocal = 0;
  limite = FIL_LIMITE_PADRAO;
  carregar();
  if (!carregado) return 0;
  for (int i = 0; i < antes->n; i++) {
    const Linha *antiga = &antes->linhas[i];
    if (!preservarKit && fileiraDeKit(antiga->chave)) continue;
    int j = achar(antiga->chave);
    if (j >= 0) {
      // A linha persistida vence. Conserva somente a projecao da sessao.
      Linha *nova = &linhas[j];
      memcpy(nova->addon, antiga->addon, sizeof nova->addon);
      memcpy(nova->conteudo, antiga->conteudo, sizeof nova->conteudo);
      nova->itens = antiga->itens;
      nova->vista = antiga->vista;
      nova->doDisco = antiga->doDisco;
      nova->naHome = antiga->naHome;
      nova->ocultaConta = antiga->ocultaConta;
      nova->emColecao = antiga->emColecao;
      nova->semAddon = antiga->semAddon;
      nova->semDecl = antiga->semDecl;
    } else if (!antiga->gravada && nLinhas < FIL_MAX) linhas[nLinhas++] = *antiga;
  }
  publicarOrdem();
  return 1;
}

// O arraste so precisa comparar a SEQUENCIA das chaves. Contagem de itens e
// projecoes da sessao podem mudar com a rede enquanto a fileira esta na mao;
// elas nao transformam uma ida-e-volta para a mesma posicao em ordem nova.
static int arrasteOrdemMudou(const FilSnapshot *antes) {
  int pos = -1;
  if (!antes) return 1;
  // Ignora chaves NOVAS no meio do arraste: elas nao transformam uma ida-e-
  // volta em ordem manual. Se uma chave antiga sumiu ou sua posicao relativa
  // mudou, ai sim ha ordem nova para confirmar.
  for (int a = 0; a < antes->n; a++) {
    int j;
    for (j = pos + 1; j < nLinhas; j++)
      if (!strcmp(linhas[j].chave, antes->linhas[a].chave)) break;
    if (j >= nLinhas) return 1;
    pos = j;
  }
  return 0;
}

// Recarrega a versao persistida sem levar a previa. Se nem isso for possivel,
// volta ao retrato de antes do arraste — e o lado que nunca inventa uma ordem.
static void arrasteDescartar(FilSnapshot *antes) {
  if (!recarregarMesclando(antes, 1)) restaurarEstado(antes);
}

int fil_arraste_iniciar(void) {
  pthread_mutex_lock(&trava);
  if (!garantir()) { pthread_mutex_unlock(&trava); return 0; }
  if (arrasteAtivo) { pthread_mutex_unlock(&trava); return 1; }
  arrasteAntes = salvarEstado();
  if (!arrasteAntes) { pthread_mutex_unlock(&trava); return 0; }
  arrastePerfil = perfil;
  arrasteRevisao = revisao;
  arrastePerfilGeracao = perfilGeracao;
  arrasteAtivo = 1;
  pthread_mutex_unlock(&trava);
  return 1;
}

int fil_arraste_ativo(void) {
  int v;
  pthread_mutex_lock(&trava);
  v = arrasteAtivo;
  pthread_mutex_unlock(&trava);
  return v;
}

// 1 = ordem nova persistida; 0 = sem arraste ou sem mudanca liquida; -1 =
// conflito de perfil/revisao ou falha de gravacao, com a previa descartada.
int fil_arraste_confirmar(void) {
  int ret = 0;
  pthread_mutex_lock(&trava);
  if (!arrasteAtivo || !arrasteAntes) { pthread_mutex_unlock(&trava); return 0; }
  FilSnapshot *antes = arrasteAntes;
  const int mesmoPerfil = perfil == arrastePerfil && perfilGeracao == arrastePerfilGeracao;
  const int mesmaRevisao = revisao == arrasteRevisao;
  const int mudou = arrasteOrdemMudou(antes);
  if (!mesmoPerfil) {
    // A troca de perfil ja descartou linhas[]. O retrato e do perfil antigo e
    // nao pode ser regravado aqui; so solta a previa.
    ret = -1;
  } else if (!mesmaRevisao) {
    arrasteDescartar(antes);
    ret = -1;
  } else if (mudou) {
    // Desliga a protecao antes de gravar: este e o unico caminho em que a
    // previa vira ordem persistida, e a gravacao e uma so.
    arrasteAtivo = 0;
    ordemLocal = 1;
    if (gravar()) ret = 1;
    else { restaurarEstado(antes); ret = -1; }
  }
  arrasteAtivo = 0;
  arrasteAntes = NULL;
  free(antes);
  pthread_mutex_unlock(&trava);
  return ret;
}

// Cancelamento com a trava ja na mao. Troca de perfil e logout passam por
// aqui antes de esvaziar linhas[] para que nenhum retrato atravesse perfis.
static void arrasteCancelarTravado(void) {
  if (!arrasteAtivo || !arrasteAntes) return;
  FilSnapshot *antes = arrasteAntes;
  const int mesmoPerfil = perfil == arrastePerfil && perfilGeracao == arrastePerfilGeracao;
  const int mesmaRevisao = revisao == arrasteRevisao;
  if (mesmoPerfil) {
    if (mesmaRevisao) restaurarEstado(antes);
    else arrasteDescartar(antes);
  }
  arrasteAtivo = 0;
  arrasteAntes = NULL;
  free(antes);
}

void fil_arraste_cancelar(void) {
  pthread_mutex_lock(&trava);
  arrasteCancelarTravado();
  pthread_mutex_unlock(&trava);
}

typedef struct {
  char chave[FIL_CHAVE];
  int indice, mostrar;
} FilVisibilidade;

static int alterarVisibilidade(void *contexto) {
  const FilVisibilidade *escolha = contexto;
  int preservarKit = 1;
  pthread_mutex_lock(&kitVersaoTrava);
  int pKit = kitPerfil;
  uint64_t versao = kitVersao;
  pthread_mutex_unlock(&kitVersaoTrava);
  if (pKit >= 0 && (perfil == pKit || (!perfil && pKit == 1))) {
    char nome[48];
    size_t tam;
    DadosLerEstado estado;
    snprintf(nome, sizeof nome, "kit-home-p%d.json", pKit);
    char *json = dados_ler_bytes(nome, &tam, &estado);
    preservarKit = estado != DADOS_LER_ERRO && versaoKit(json, tam) == versao;
    free(json);
    if (estado == DADOS_LER_ERRO || (!preservarKit && fileiraDeKit(escolha->chave))) return 0;
  }
  FilSnapshot *antes = salvarEstado();
  if (!antes) return 0;
  int ok = 0;
  if (recarregarMesclando(antes, preservarKit)) {
    int i = escolha->chave[0] ? achar(escolha->chave) : escolha->indice;
    if (i >= 0 && i < nLinhas) {
      Linha *linha = &linhas[i];
      if (!escolha->mostrar || linha->oculta == OC_PESSOA || linha->oculta == OC_COLECAO || linha->ocultaConta) {
        linha->oculta = escolha->mostrar ? 0 : OC_PESSOA;
        linha->visPessoal = 1;
        linha->nova = 0;
        if (!escolha->mostrar) linha->fila = 0;
        linha->addVenceConta = escolha->mostrar && linha->ocultaConta;
        ok = gravar();
      }
    }
  }
  if (!ok) restaurarEstado(antes);
  free(antes);
  return ok;
}

// A posicao fica. Quem estava na fila sobe quando abre a vaga.
int fil_remover(int i) {
  int ok = 0;
  pthread_mutex_lock(&trava);
  if (i >= 0 && (i < nLinhas || !carregado)) {
    FilVisibilidade remocao = { .indice = i };
    if (i < nLinhas) memcpy(remocao.chave, linhas[i].chave, sizeof remocao.chave);
    ok = dados_lote_executar(alterarVisibilidade, &remocao);
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

void fil_mostrar(const char *chave) {
  if (!chave || !chave[0]) return;
  FilVisibilidade escolha = { .mostrar = 1 };
  snprintf(escolha.chave, sizeof escolha.chave, "%s", chave);
  pthread_mutex_lock(&trava);
  dados_lote_executar(alterarVisibilidade, &escolha);
  pthread_mutex_unlock(&trava);
}

static int reconciliarPrefixo(const FilRemapeamento *mapa) {
  const char *prefixo = mapa->prefixo;
  const char *const *antes = mapa->antes, *const *depois = mapa->depois;
  int n = mapa->n;
  size_t plen = strlen(prefixo);
  int mudou = 0, w = 0;
  for (int i = 0; i < nLinhas; i++) {
    if (!strncmp(linhas[i].chave, prefixo, plen)) {
      int j;
      for (j = 0; j < n; j++) if (!strcmp(linhas[i].chave + plen, antes[j])) break;
      if (j == n) { mudou = 1; continue; }
      if (strcmp(antes[j], depois[j])) {
        snprintf(linhas[i].chave, sizeof linhas[i].chave, "%s%s", prefixo, depois[j]);
        mudou = 1;
      }
    }
    if (w != i) linhas[w] = linhas[i];
    w++;
  }
  if (!strncmp(heroFonte, prefixo, plen)) {
    int j;
    for (j = 0; j < n; j++) if (!strcmp(heroFonte + plen, antes[j])) break;
    if (j == n) { heroFonte[0] = 0; mudou = 1; }
    else if (strcmp(antes[j], depois[j])) {
      snprintf(heroFonte, sizeof heroFonte, "%s%s", prefixo, depois[j]);
      mudou = 1;
    }
  }
  nLinhas = w;
  return mudou;
}

int fil_lote_executar(int (*fn)(void *), void *contexto) {
  pthread_mutex_lock(&trava);
  int ok = fn(contexto);
  pthread_mutex_unlock(&trava);
  return ok;
}

int fil_perfil_trancado(int p) {
  return p == perfil || (p == 1 && !perfil);
}

static int temEscolha(const Linha *l);

// Procura por hash para quem consulta a tabela inteira com a trava na mao. As
// chaves de um addon dividem um prefixo longo, e achar() por item (fileiras x
// fileiras de strcmp) era o topo das amostras da entrada da Home na TCL.
static uint32_t somarChave(const char *s) {
  uint32_t h = 2166136261u;
  while (*s) h = (h ^ (unsigned char)*s++) * 16777619u;
  return h;
}
void fil_indice_montar(FilIndice *x, const char *base, size_t passo, int n) {
  memset(x->cab, 0xff, sizeof x->cab);
  // Do fim para o comeco: a primeira da corrente e a de menor posicao, a mesma
  // que a varredura linear encontraria.
  for (int i = n - 1; i >= 0; i--) {
    uint32_t h = somarChave(base + (size_t)i * passo) % FIL_IDX_BALDES;
    x->prox[i] = x->cab[h];
    x->cab[h] = (uint16_t)i;
  }
}
int fil_indice_achar(const FilIndice *x, const char *base, size_t passo,
                     const char *chave, int ant) {
  unsigned i = ant < 0 ? x->cab[somarChave(chave) % FIL_IDX_BALDES] : x->prox[ant];
  while (i != 0xffff && strcmp(base + (size_t)i * passo, chave)) i = x->prox[i];
  return i == 0xffff ? -1 : (int)i;
}
static void indexarLinhas(FilIndice *x) {
  fil_indice_montar(x, linhas[0].chave, sizeof *linhas, nLinhas);
}
static int proximaIdx(const FilIndice *x, const char *chave, int ant) {
  return fil_indice_achar(x, linhas[0].chave, sizeof *linhas, chave, ant);
}
static int acharIdx(const FilIndice *x, const char *chave) { return proximaIdx(x, chave, -1); }

static int renomearUmaChave(const char *antes, const char *depois) {
  if (!strcmp(antes, depois) || strlen(depois) >= FIL_CHAVE) return 0;
  int mudou = 0;
  int i = achar(antes), j = achar(depois);
  if (i >= 0 && j >= 0) {
    const Linha *legada = &linhas[i];
    Linha *destino = &linhas[j];
    int manterDestino = temEscolha(destino);
    if (!destino->visPessoal && destino->oculta != OC_PESSOA && !destino->fila && !destino->addVenceConta) {
      destino->oculta = legada->oculta;
      destino->visPessoal = legada->visPessoal;
      destino->fila = legada->fila;
      destino->addVenceConta = legada->addVenceConta;
    }
    if (destino->tipo == FIL_TIPO_AUTO) destino->tipo = legada->tipo;
    if (destino->tam == FIL_TAM_PADRAO) destino->tam = legada->tam;
    if (!destino->ordem) destino->ordem = legada->ordem;
    if (!destino->palco) destino->palco = legada->palco;
    destino->nova = legada->nova && destino->nova;
    destino->vista |= legada->vista;
    destino->naHome |= legada->naHome;
    destino->doDisco |= legada->doDisco;
    destino->gravada |= legada->gravada;
    if (!destino->titulo[0]) memcpy(destino->titulo, legada->titulo, sizeof destino->titulo);
    if (!destino->addon[0]) memcpy(destino->addon, legada->addon, sizeof destino->addon);
    if (!destino->conteudo[0]) memcpy(destino->conteudo, legada->conteudo, sizeof destino->conteudo);
    if (destino->itens < 0) destino->itens = legada->itens;
    if (!manterDestino) linhas[i] = *destino;
    int duplicata = manterDestino ? i : j;
    nLinhas--;
    memmove(&linhas[duplicata], &linhas[duplicata + 1], (size_t)(nLinhas - duplicata) * sizeof *linhas);
    mudou = 1;
  } else if (i >= 0) {
    snprintf(linhas[i].chave, sizeof linhas[i].chave, "%s", depois);
    mudou = 1;
  }
  if (!strcmp(heroFonte, antes)) {
    snprintf(heroFonte, sizeof heroFonte, "%s", depois);
    mudou = 1;
  }
  return mudou;
}

static int chaveTemporaria(const FilRemapeamento *mapa, int k, char *dst, size_t tam) {
  static unsigned serial;
  for (unsigned tentativa = 0; tentativa < 1000; tentativa++) {
    int n = snprintf(dst, tam, "__cf_migracao_%p_%d_%u", (const void *)mapa, k, ++serial);
    if (n < 0 || (size_t)n >= tam || achar(dst) >= 0 || !strcmp(dst, heroFonte)) continue;
    int usada = 0;
    for (int j = 0; j < mapa->n; j++) {
      if (!strcmp(dst, mapa->antes[j]) || !strcmp(dst, mapa->depois[j])) { usada = 1; break; }
    }
    if (!usada) return 1;
  }
  return 0;
}

// Stage every source before applying destinations. This makes chains and
// cycles independent of pin order and prevents a destination from consuming
// another pin's source row.
static int renomearChaves(const FilRemapeamento *mapa) {
  if (mapa->n <= 0) return 0;
  char (*temporarias)[FIL_CHAVE] = calloc((size_t)mapa->n, sizeof *temporarias);
  unsigned char *movidas = calloc((size_t)mapa->n, sizeof *movidas);
  if (!temporarias || !movidas) { free(temporarias); free(movidas); return -1; }
  int mudou = 0;
  for (int k = 0; k < mapa->n; k++) {
    const char *antes = mapa->antes[k], *depois = mapa->depois[k];
    if (!strcmp(antes, depois) || strlen(depois) >= FIL_CHAVE) continue;
    int i = achar(antes);
    int temHero = !strcmp(heroFonte, antes);
    if (i < 0 && !temHero) continue;
    if (!chaveTemporaria(mapa, k, temporarias[k], sizeof temporarias[k])) {
      free(temporarias); free(movidas); return -1;
    }
    if (i >= 0) snprintf(linhas[i].chave, sizeof linhas[i].chave, "%s", temporarias[k]);
    if (temHero) snprintf(heroFonte, sizeof heroFonte, "%s", temporarias[k]);
    movidas[k] = 1;
    mudou = 1;
  }
  for (int k = 0; k < mapa->n; k++)
    if (movidas[k]) mudou |= renomearUmaChave(temporarias[k], mapa->depois[k]);
  free(temporarias);
  free(movidas);
  return mudou;
}

static int editarLote(const FilRemapeamento *mapas, int n, int preservarKit, int gravarSempre,
                      DadosPersistir persistir, void *contexto) {
  FilSnapshot *antes = salvarEstado();
  if (!antes) return 0;
  int ok = 0;
  if (recarregarMesclando(antes, preservarKit)) {
    int mudou = gravarSempre, falha = 0;
    for (int i = 0; i < n; i++) {
      int alteracao = mapas[i].prefixo ? reconciliarPrefixo(&mapas[i]) : renomearChaves(&mapas[i]);
      if (alteracao < 0) { falha = 1; break; }
      mudou |= alteracao;
    }
    if (!falha) {
      char *txt = mudou ? serializar() : NULL;
      DadosGravacao gravacao = { arquivoDoPerfil(), txt };
      ok = (!mudou || txt) && persistir(contexto, txt ? &gravacao : NULL);
      free(txt);
      if (ok && mudou)
        for (int i = 0; i < nLinhas; i++) linhas[i].gravada = 1;
      if (ok && (mudou || nLinhas != antes->n || limite != antes->limite ||
                 ordemLocal != antes->ordemLocal || strcmp(heroFonte, antes->heroFonte) ||
                 memcmp(linhas, antes->linhas, (size_t)nLinhas * sizeof *linhas))) revisao++;
    }
  }
  if (!ok) restaurarEstado(antes);
  free(antes);
  return ok;
}

int fil_reconciliar_prefixos(const FilRemapeamento *mapas, int n, int preservarKit, int gravarSempre,
                             DadosPersistir persistir, void *contexto) {
  return editarLote(mapas, n, preservarKit, gravarSempre, persistir, contexto);
}

int fil_renomear_chaves(const char *const *antes, const char *const *depois, int n,
                        DadosPersistir persistir, void *contexto) {
  const FilRemapeamento mapa = { NULL, antes, depois, n };
  return editarLote(&mapa, 1, 1, 0, persistir, contexto);
}

// PODA DE FANTASMAS. Um addon removido da conta deixa os catalogos dele na
// lista — e na home, ate o proximo login (relato do @rawldon: "ghost
// entries... only disappear after I sign out and back in"). Chamada quando
// TODOS os manifestos da volta foram lidos, com os ids e as bases dos addons
// que existem AGORA: catalogo cuja chave nao comeca por nenhum deles, e que
// ninguem registrou nesta sessao, e de um addon que ja nao esta na conta.
//
// So catalogo: fileira do app e grupo de colecao nao tem addon. So `vista == 0`:
// o que foi visto nesta sessao esta vivo por definicao, e a dupla condicao
// protege contra chamar isto cedo demais. Devolve quantas linhas sairam.
//
// DUAS TRAVAS A MAIS, e as duas vieram de um relato do dono na C9 (24/09):
// "as fileiras dos addons que eu tirei voltam; eu sempre tiro e elas voltam".
//
//   1. A LISTA TEM DE SER A DA CONTA DESTE PERFIL. A primeira volta do
//      arranque le os addons do art/addons.txt do PACOTE (4 addons, de 31/08),
//      e a da conta do perfil 1 (12) so chega depois do sync. A poda rodava na
//      primeira: "16 fileira(s) de addon que ja nao existe sairam da lista",
//      todas de addons que o perfil 1 TEM — Meu Futebol, Pluto TV, FrostView,
//      Bingecat. Quando a lista certa chegava, as fileiras voltavam no fim, no
//      estado de fabrica: ligadas. A escolha "fora da home" da pessoa era
//      apagada em TODO arranque. `perfilDaLista` e o perfil cuja conta mandou a
//      lista (addons_perfil_da_lista); qualquer outra coisa — 0 (pacote, sem
//      conta) ou o perfil anterior — nao poda nada.
//   2. IDENTIDADE INCOMPLETA NAO CONFIRMA REMOCAO. Um addon desligado pode
//      ainda nao ter id de manifesto. Nesse caso nao apagamos catalogos que
//      poderiam ser dele. Com a lista identificada, remover o addon apaga
//      tambem as escolhas das suas fileiras (#365/#504), mesmo ja vistas.
// A chave de catalogo comeca por <id do manifesto>_ ou, sem id, <base>_.
static int doAddon(const char *chave, const char *id, const char *base) {
  // So a chave de instancia comeca por "~nv" (addonurl.h). Normalizar e somar a URL
  // inteira para cada par fileira x addon, com a trava na mao, custava 1,2 ms por
  // volta da descoberta na bancada (458 fileiras x 12 addons); agora 0,1.
  if (!strncmp(chave, "~nv", 3)) {
    char instance[32];
    nv_addon_chave(base, instance, sizeof instance);
    size_t len = strlen(instance);
    if (len && !strncmp(chave, instance, len) && chave[len] == '_') return 1;
  }
  size_t li = id ? strlen(id) : 0, lb = base ? strlen(base) : 0;
  if (li && !strncmp(chave, id, li) && chave[li] == '_') return 1;
  if (lb && !strncmp(chave, base, lb) && chave[lb] == '_') return 1;
  return 0;
}

// Com a trava. Sem retrato autoritativo, nao bloqueia o arranque.
static int autoridadeAtual(void) {
  return addonsContaCompleta && (!addonsContaVinculada ||
    (addons_versao && addons_perfil_da_lista &&
     addons_versao() == addonsContaVersao && addons_perfil_da_lista() == perfil));
}

static int catalogoInstalado(const char *chave) {
  if (!autoridadeAtual() || fil_origem_de(chave) != FIL_ORIGEM_CATALOGO) return 1;
  for (int i = 0; i < nAddonsConta; i++)
    if (doAddon(chave, addonsConta[i].id, addonsConta[i].base)) return 1;
  return 0;
}

int fil_addon_ausente(const char *id, const char *base) {
  int ausente = 0, vinculada, dono;
  unsigned versao;
  // Nao segure fileiras ao adquirir addons: a descoberta usa a ordem inversa.
  pthread_mutex_lock(&trava);
  vinculada = addonsContaVinculada; versao = addonsContaVersao; dono = perfil;
  pthread_mutex_unlock(&trava);
  if (vinculada && (!addons_travar_lista || !addons_destravar_lista ||
                    !addons_travar_lista(versao, dono))) return 0;
  pthread_mutex_lock(&trava);
  if (autoridadeAtual() && perfil == dono && addonsContaVinculada == vinculada &&
      (!vinculada || addonsContaVersao == versao) &&
      ((id && *id) || (base && *base))) {
    ausente = 1;
    for (int i = 0; i < nAddonsConta; i++)
      if (base && *base ? !strcmp(base, addonsConta[i].base) :
          (id && *id && !strcmp(id, addonsConta[i].id))) ausente = 0;
  }
  pthread_mutex_unlock(&trava);
  if (vinculada) addons_destravar_lista();
  return ausente;
}

static int temEscolha(const Linha *l) {
  return l->visPessoal || l->oculta == OC_PESSOA || l->fila || l->tipo != FIL_TIPO_AUTO ||
         l->tam != FIL_TAM_PADRAO || (heroFonte[0] && !strcmp(heroFonte, l->chave));
}

// #327: o catalogo que a pessoa ADICIONOU a Home nesta TV (visPessoal, ligado)
// nao e engolido por colecao: a escolha local vence a regra automatica, do mesmo
// jeito que ela ja vence a ordem da conta.
static int adicionadaNaTv(const Linha *l) { return l->visPessoal && !l->oculta; }
int fil_adicionada_na_tv(const char *chave) {
  int i, r = 0;
  if (!chave || !chave[0]) return 0;
  pthread_mutex_lock(&trava);
  garantir();
  i = achar(chave);
  if (i >= 0) r = adicionadaNaTv(&linhas[i]);
  pthread_mutex_unlock(&trava);
  return r;
}

void fil_adicionadas_na_tv(const char *const *chaves, int n, char *saida) {
  int algum = 0;
  memset(saida, 0, (size_t)n);
  pthread_mutex_lock(&trava);
  garantir();
  for (int i = 0; i < nLinhas && !algum; i++) algum = adicionadaNaTv(&linhas[i]);
  if (algum) {
    FilIndice x;
    indexarLinhas(&x);
    for (int k = 0; k < n; k++) {
      int i = acharIdx(&x, chaves[k]);
      if (i >= 0) saida[k] = (char)adicionadaNaTv(&linhas[i]);
    }
  }
  pthread_mutex_unlock(&trava);
}

// ESCOLHA EXPLICITA DA PESSOA (#204), a unica que protege do despejo uma linha
// de catalogo que NINGUEM DECLARA MAIS. E mais estreita que temEscolha de
// proposito: `oculta == OC_PESSOA` sozinha NAO conta, porque fil_normalizar
// tambem a grava sozinha (catalogo antigo alem do limite vira "Fora" sem a
// pessoa pedir) — e foram essas linhas, 659 delas, que lotaram a tabela. O que
// a pessoa fez de verdade deixa marca propria: ligar/desligar/"Fora" na TV
// (visPessoal), fila pedida (fila), forma ou tamanho (tipo/tam) e a fonte do
// destaque. Renomear e ordem local nao moram na linha (tabela a parte / flag
// global). Custo aceito: arquivo anterior a visPessoal nao distingue um "Fora"
// da pessoa de um automatico; vale como automatico.
static int escolhaExplicita(const Linha *l) {
  return l->visPessoal || l->fila || l->tipo != FIL_TIPO_AUTO ||
         l->tam != FIL_TAM_PADRAO || (heroFonte[0] && !strcmp(heroFonte, l->chave));
}

// Despejavel por "ninguem declara mais": catalogo de addon, sem escolha
// explicita, fora da home, nao registrado nesta sessao, nao da conta/colecao.
static int orfaDespejavel(const Linha *l) {
  return fil_origem_de(l->chave) == FIL_ORIGEM_CATALOGO &&
         (l->semDecl || l->semAddon) && !l->vista && !l->naHome &&
         !l->ocultaConta && !l->emColecao && l->oculta != OC_COLECAO &&
         !escolhaExplicita(l);
}

static unsigned orfasLiberadas;   // despejos ainda nao logados

static void logarOrfas(void) {   // com a trava
  int i, mantidas = 0;
  if (!orfasLiberadas) return;
  for (i = 0; i < nLinhas; i++)
    if (fil_origem_de(linhas[i].chave) == FIL_ORIGEM_CATALOGO &&
        (linhas[i].semDecl || linhas[i].semAddon) && escolhaExplicita(&linhas[i])) mantidas++;
  printf("[fileiras] liberadas %u vagas de catalogos que nenhum addon declara "
         "(mantidas %d escolhas da pessoa)\n", orfasLiberadas, mantidas);
  fflush(stdout);
  orfasLiberadas = 0;
}

// Diz quais catalogos os manifestos declaram AGORA, ANTES do registro do ciclo.
// `chaves` = chaves de todos os candidatos lidos. Marca semDecl nas demais
// linhas de catalogo e, se o despejavel passar de 25% da tabela, poda tudo ja,
// sem esperar encher (barato: uma varredura). Quem chama garante lista completa
// (mesmas travas da poda). Devolve quantas linhas sairam.
int fil_marcar_declaradas(const char *const *chaves, int n, int perfilDaLista) {
  int i, k, lixo = 0, fora = 0, w = 0;
  char achou[FIL_MAX] = {0};
  FilIndice x;
  if (n <= 0 || !chaves) return 0;
  pthread_mutex_lock(&trava);
  if (!garantir()) { pthread_mutex_unlock(&trava); return 0; }
  if (perfilDaLista <= 0 || perfilDaLista != perfil) { pthread_mutex_unlock(&trava); return 0; }
  // Era fileiras x declarados de strcmp (um addon sozinho declara 605) com a trava
  // na mao: 1,4 ms na bancada, e quem desenha espera por ela. Agora 0,13.
  indexarLinhas(&x);
  for (k = 0; k < n; k++)
    if (chaves[k])
      for (i = acharIdx(&x, chaves[k]); i >= 0; i = proximaIdx(&x, chaves[k], i)) achou[i] = 1;
  for (i = 0; i < nLinhas; i++)
    linhas[i].semDecl = fil_origem_de(linhas[i].chave) == FIL_ORIGEM_CATALOGO && !achou[i];
  for (i = 0; i < nLinhas; i++) if (orfaDespejavel(&linhas[i])) lixo++;
  if (lixo > FIL_MAX / 4) {
    for (i = 0; i < nLinhas; i++) {
      if (orfaDespejavel(&linhas[i])) { fora++; continue; }
      if (w != i) linhas[w] = linhas[i];
      w++;
    }
    nLinhas = w;
    orfasLiberadas += (unsigned)fora;
    gravar();
  }
  logarOrfas();
  revisao++;
  pthread_mutex_unlock(&trava);
  return fora;
}

static int podarCatalogos(const char *const *ids, const char *const *bases, int n,
                         int perfilDaLista, unsigned versao, int vinculada) {
  int i, w = 0, fora = 0, mudouLista, limpouHero = 0, completa = 1;
  if (n < 0 || n > FIL_ADDONS_MAX || (n && (!ids || !bases))) return 0;
  pthread_mutex_lock(&trava);
  if (!garantir()) { pthread_mutex_unlock(&trava); return 0; }
  if (perfilDaLista <= 0 || perfilDaLista != perfil) {
    pthread_mutex_unlock(&trava);
    printf("[fileiras] poda adiada: lista de addons %s\n",
           perfilDaLista <= 0 ? "nao veio da conta (pacote/arquivo)" : "e de outro perfil");
    return 0;
  }
  // Nao transforme falta de manifesto (inclusive de addon desligado) em
  // desinstalacao. Tambem nao guarde identidade/base truncada como autoridade.
  for (i = 0; i < n; i++) {
    if (!ids[i] || !ids[i][0]) completa = 0;
    if ((ids[i] && strlen(ids[i]) >= sizeof addonsConta[i].id) ||
        (bases[i] && strlen(bases[i]) >= sizeof addonsConta[i].base)) {
      pthread_mutex_unlock(&trava);
      return 0;
    }
  }
  mudouLista = nAddonsConta != n || addonsContaCompleta != completa;
  for (i = 0; i < n; i++) {
    const char *id = ids[i] ? ids[i] : "", *base = bases[i] ? bases[i] : "";
    if (strcmp(addonsConta[i].id, id) || strcmp(addonsConta[i].base, base)) mudouLista = 1;
    snprintf(addonsConta[i].id, sizeof addonsConta[i].id, "%s", id);
    snprintf(addonsConta[i].base, sizeof addonsConta[i].base, "%s", base);
  }
  for (i = n; i < FIL_ADDONS_MAX; i++) memset(&addonsConta[i], 0, sizeof addonsConta[i]);
  if (mudouLista || addonsContaVersao != versao || addonsContaVinculada != vinculada) addonsContaSerie++;
  nAddonsConta = n; addonsContaCompleta = completa;
  addonsContaVersao = versao; addonsContaVinculada = vinculada;
  for (i = 0; i < nLinhas; i++) {
    if (completa && !catalogoInstalado(linhas[i].chave)) { fora++; continue; }
    if (w != i) linhas[w] = linhas[i];
    w++;
  }
  if (completa && heroFonte[0] && strcmp(heroFonte, "*") && !catalogoInstalado(heroFonte)) {
    heroFonte[0] = 0; limpouHero = 1;
  }
  if (fora || limpouHero) {
    memset(linhas + w, 0, sizeof *linhas * (size_t)(nLinhas - w));
    nLinhas = w; gravar(); registroSujo = 0;
  } else if (mudouLista) revisao++; // colecoes tambem precisam limpar suas fontes
  pthread_mutex_unlock(&trava);
  if (fora) { printf("[fileiras] %d catalogo(s) de addon desinstalado apagados\n", fora); fflush(stdout); }
  return fora;
}

int fil_podar_catalogos(const char *const *ids, const char *const *bases, int n,
                        int perfilDaLista) {
  return podarCatalogos(ids, bases, n, perfilDaLista, 0, 0);
}

int fil_podar_catalogos_de(const char *const *ids, const char *const *bases, int n,
                           int perfilDaLista, unsigned versao) {
  // Quem chama mantem addons_travar_lista ate terminar esta publicacao.
  if (!addons_versao || !addons_perfil_da_lista || addons_versao() != versao ||
      addons_perfil_da_lista() != perfilDaLista) return 0;
  return podarCatalogos(ids, bases, n, perfilDaLista, versao, 1);
}

// #319: um addon DESLIGADO conserva as escolhas, mas nao ocupa vaga na Home.
// O desinstalado ja saiu pela poda autoritativa acima. posicaoLigada
// counts every row that is not hidden, so such a row used to eat one of the
// `limite` slots: the real rows after it fell into the queue and the Home was
// shorter than the limit with nothing visible in the gap. `ativos[k]` = the
// add-on is enabled. Only ENABLED add-ons keep rows alive. Returns how many rows changed state.
// Runtime only, never written to the file: re-enabling the add-on brings the
// row back exactly as the person left it.
int fil_marcar_sem_addon(const char *const *ids, const char *const *bases,
                         const int *ativos, int n, int perfilDaLista) {
  int i, mudou = 0, w = 0, limpeza = 0;
  pthread_mutex_lock(&trava);
  if (!garantir()) { pthread_mutex_unlock(&trava); return 0; }
  if (perfilDaLista <= 0 || perfilDaLista != perfil) {
    pthread_mutex_unlock(&trava);
    return 0;
  }
  for (i = 0; i < nLinhas; i++) {
    int vivo = 0, k;
    if (fil_origem_de(linhas[i].chave) != FIL_ORIGEM_CATALOGO) continue;
    for (k = 0; k < n && !vivo; k++)
      if (ativos[k] && doAddon(linhas[i].chave, ids[k], bases[k])) vivo = 1;
    if (linhas[i].semAddon != !vivo) { linhas[i].semAddon = !vivo; mudou++; }
  }
  // #365: FANTASMAS EM "FORA DA HOME". A linha sem escolha valida — tipo e
  // tamanho padrao, sem fila, sem visPessoal, nao e fonte do destaque e
  // so foi escondida (OC_SUGESTAO — a proposta automatica — ou OC_PESSOA
  // sem visPessoal, que e o arquivo antigo escondendo sem registrar
  // vinculo proprio — e a aparencia do relato: a linha fica "Not on Home
  // Screen" para sempre mesmo depois do addon sair) NAO tem mais volta
  // possivel. Quem guardou valor de verdade tem visPessoal/destaque e
  // fica. O passo nao usa orfaDespejavel: esse exige !vista, e o relato e
  // do arranque que NUNCA publicou a linha nesta sessao.
  for (i = 0; i < nLinhas; i++) {
    int morto = fil_origem_de(linhas[i].chave) == FIL_ORIGEM_CATALOGO &&
                linhas[i].semAddon && !linhas[i].vista && !linhas[i].naHome &&
                !linhas[i].ocultaConta && !linhas[i].emColecao &&
                linhas[i].oculta != OC_COLECAO &&
                !linhas[i].visPessoal && !linhas[i].fila &&
                linhas[i].tipo == FIL_TIPO_AUTO && linhas[i].tam == FIL_TAM_PADRAO &&
                (linhas[i].oculta == OC_SUGESTAO ||
                 linhas[i].oculta == OC_PESSOA) &&
                !(heroFonte[0] && !strcmp(heroFonte, linhas[i].chave));
    if (morto) { limpeza++; continue; }
    if (w != i) linhas[w] = linhas[i];
    w++;
  }
  if (w != nLinhas) nLinhas = w;
  if (mudou || limpeza) { revisao++; if (limpeza) gravar(); }
  pthread_mutex_unlock(&trava);
  if (limpeza) {
    printf("[fileiras] #365: %d catalogo(s) sem escolha de addon removido "
           "sairam da aba Fora da Home\n", limpeza);
    fflush(stdout);
  }
  return mudou;
}

// O ADDON E NOVO PARA ESTE PERFIL NESTA TV? E a pergunta da vaga garantida
// (cota_vaga_garantida em cotacat.h). Novo = nenhuma fileira dele veio do
// arquivo deste perfil (foi so registrada nesta sessao) e nenhuma carrega
// escolha.
int fil_addon_novo(const char *id, const char *base) {
  int i, novo = 1;
  pthread_mutex_lock(&trava);
  garantir();
  for (i = 0; i < nLinhas && novo; i++)
    if (fil_origem_de(linhas[i].chave) == FIL_ORIGEM_CATALOGO &&
        doAddon(linhas[i].chave, id, base) &&
        (linhas[i].doDisco || temEscolha(&linhas[i])))
      novo = 0;
  pthread_mutex_unlock(&trava);
  return novo;
}

// TROCA DE PERFIL: solta a lista e le o arquivo do perfil novo na proxima
// consulta. Nao grava nada aqui — o arquivo do perfil que saiu ja esta em dia.
// Generation of the profile that owns linhas[] lives near the drag state;
// callers holding per-profile snapshots (colfileiras.c) use it to tell they are stale.
// #392: geracao das FOTOS de passada. Sobe a cada selecao de perfil (inclusive o
// mesmo indice) e no logout; perfilGeracao so sobe na troca real, porque
// colfileiras.c a usa para saber de quem sao as colecoes em memoria.
static unsigned passadaGeracao;
static int previaDaFileira(const char *chave) {
  return previaEstilo.chave[0] && previaEstilo.geracao == passadaGeracao &&
         !strcmp(previaEstilo.chave, chave);
}
unsigned fil_perfil_geracao(void) {
  unsigned g; pthread_mutex_lock(&trava); g = perfilGeracao; pthread_mutex_unlock(&trava); return g;
}

// Perfil cuja conta mandou a lista de addons de agora (addons.c). Fraca para os
// testes que compilam este arquivo sem addons.c: la vale 0 (pacote), que passa.
__attribute__((weak)) int addons_perfil_da_lista(void) { return 0; }

// Com o mutex: a lista (tag) e a geracao pertencem a este perfil das fileiras.
static int listaValidaLocked(int perfilLista) {
  return perfilLista <= 0 || perfilLista == perfil;
}

FilPassada fil_passada_ler(void) {
  FilPassada p;
  pthread_mutex_lock(&trava);
  p.geracao = passadaGeracao;
  pthread_mutex_unlock(&trava);
  p.perfilLista = addons_perfil_da_lista();
  return p;
}

int fil_passada_valida(const FilPassada *p) {
  int r;
  pthread_mutex_lock(&trava);
  r = p->geracao == passadaGeracao && listaValidaLocked(p->perfilLista) &&
      listaValidaLocked(addons_perfil_da_lista());
  pthread_mutex_unlock(&trava);
  return r;
}

int fil_lista_e_deste_perfil(int perfilDaLista) {
  int r;
  pthread_mutex_lock(&trava);
  r = perfilDaLista <= 0 || perfilDaLista == perfil;
  pthread_mutex_unlock(&trava);
  return r;
}

void fil_definir_perfil(int p) {
  pthread_mutex_lock(&trava);
  arrasteCancelarTravado();
  if (p < 0) p = 0;
  passadaGeracao++;   // toda selecao, mesmo a do mesmo perfil
  if (p != perfil) {
    // #294: a pending registry write belongs to the profile that is leaving.
    // Flush it now; left pending, the next fil_gravar_registro wrote it under
    // the NEW profile's file name — with nLinhas already 0 when nothing had
    // reloaded yet, wiping that profile's saved order.
    if (registroSujo && carregado) gravar();
    registroSujo = 0;
    perfilGeracao++;
    perfil = p;
    esquecerAddonsConta();
    nLinhas = 0; ordemLocal = 0; limite = FIL_LIMITE_PADRAO; limiteOrigem = 0;
    memset(linhas, 0, sizeof linhas);
    carregado = 0;
    atomic_store(&semOrdem, 0);
    migrado197 = 0;
    revisao++;
  }
  pthread_mutex_unlock(&trava);
}

// ------------------------------------------------------------------ registro

static int achar(const char *chave) {
  int i;
  for (i = 0; i < nLinhas; i++) if (!strcmp(linhas[i].chave, chave)) return i;
  return -1;
}

static void registrar(const FilPassada *passada, const char *chave,
                      const char *titulo, const char *addon,
                      const char *conteudo, int itens, int podeDespejar) {
  int i, grava = 0;
  if (!chave || !chave[0]) return;
  pthread_mutex_lock(&trava);
  if (!garantir()) { pthread_mutex_unlock(&trava); return; }
  // #392: FOTO VELHA NAO MUDA NADA, nem chave que ja existe (promover sugestao,
  // sujar o registro, limpar semAddon).
  if (passada && (passada->geracao != passadaGeracao ||
                  !listaValidaLocked(passada->perfilLista))) {
    pthread_mutex_unlock(&trava);
    return;
  }
  // Mesmo uma foto capturada depois da poda pode conter o catalogo antigo.
  i = achar(chave);
  if (!catalogoInstalado(chave)) {
    pthread_mutex_unlock(&trava); return;
  }
  // #392: CHAVE NOVA DE CATALOGO NAO ENTRA ENQUANTO A LISTA DE ADDONS AINDA E DO
  // PERFIL QUE SAIU. Vale para todo escritor (descoberta, home, fora da cota):
  // os catalogos dela despejariam as fileiras deste perfil e entrariam no fim.
  // Fileira do app e grupo de colecao nao dependem da lista e passam. Perfil
  // sem lista na conta (addons_marcar_da_conta so roda com lista nao vazia)
  // fica sem catalogo novo ate ela chegar: pular e o lado seguro. Resposta
  // VAZIA da conta (a lista local fica em memoria, e e a de OUTRO perfil)
  // tambem: marcar essa lista como do perfil novo inseria os catalogos do
  // outro na ordem dele e despejava as dele no teto; quem decide e uma lista
  // de verdade (addons_marcar_da_conta), que tambem refaz a passada.
  if (i < 0) {
    int o = fil_origem_de(chave);
    if (o != FIL_ORIGEM_APP && o != FIL_ORIGEM_COLECAO &&
        !listaValidaLocked(addons_perfil_da_lista())) {
      pthread_mutex_unlock(&trava);
      return;
    }
  }
  if (i < 0 && !podeDespejar && nLinhas >= FIL_MAX) {
    // SO SE COUBER: e o registro dos catalogos que a cota de declaracoes deixou
    // de fora (descoberta.c). Eles entram para poderem ser ESCOLHIDOS, e nao
    // valem o despejo de nada que ja esta na lista.
    pthread_mutex_unlock(&trava);
    return;
  }
  if (i < 0) {
    // Catalogo novo entra no FIM: a mesma regra do
    // ensureOrderKeysWithPrefs do web. Catalogo que o addon passou a declarar
    // hoje nao pode empurrar para baixo a fileira que a pessoa deixou no topo.
    // TABELA CHEIA: DESPEJA UMA DISPENSAVEL EM VEZ DE RECUSAR A NOVA.
    //
    // Recusar em silencio foi um defeito real, medido na C9 em 15/09/2026: a
    // conta declara 279 catalogos, o arquivo tinha as 192 linhas do teto de
    // entao, e SEIS fileiras desenhadas na home nao existiam na tela de
    // fileiras — nao dava para move-las nem para desliga-las. A lista tem de
    // conter, sempre, o que a pessoa esta vendo; e o proposito dela.
    //
    // O QUE PODE SAIR: so entrada que (a) nao esta na home agora, (b) nao foi
    // vista nesta sessao, e (c) esta com tudo no padrao — ninguem desligou,
    // nem escolheu forma ou tamanho. Configuracao da pessoa nunca e despejada
    // por falta de espaco; se so houver linhas configuradas, a nova fica de
    // fora, mas AGORA COM LOG, que e o que faltava para isto ser diagnosticavel.
    //
    // SAI A ULTIMA ELEGIVEL, e nao a primeira: a posicao na tabela carrega a
    // ordem da home, e tirar do fim e o que menos mexe no que ja esta em cima.
    //
    // CORRIGIDO em 20/09/2026, na C9 do dono: o arquivo tinha 320 linhas, 283
    // delas do Xperience (que declara 605 catalogos) com FORMA escolhida
    // (tipo 2/3/4) e o resto oculto — NADA dispensavel pela regra acima. Duas
    // consequencias: (1) canais, AICat e colecoes que a home desenhava ficaram
    // fora da folha ("varias fileiras nao aparecem no reorder"); (2) PIOR:
    // antes de lotar, a regra despejou "Continuar assistindo" e "Amigos
    // assistindo" — sao AUTO/padrao e no arranque ainda nao estao naHome nem
    // vista — e elas voltaram a entrar NO FIM da lista ("desceram"). Portanto:
    //   a. fileira do APP (continue_watching, social_activity) NUNCA sai;
    //   b. segunda passada: sem dispensavel puro, sai a ultima que nao esta
    //      na home, nao foi vista e nao esta oculta MESMO com forma/tamanho
    //      escolhidos — a forma de uma fileira que nem aparece vale menos do
    //      que a pessoa poder mexer na que aparece. Oculta continua protegida:
    //      despeja-la faria a fileira voltar.
    //   c. as primeiras `limite` LIGADAS tambem nao saem: sao a home por
    //      definicao (fil_unir emite nesta ordem e a home corta em `limite`),
    //      mesmo que naHome ainda nao tenha sido marcado neste arranque —
    //      e no arranque que a descoberta registra centenas de chaves.
    //   d. terceira passada, ultimo recurso: `vista` deixa de proteger. Na C9
    //      TODAS as 283 do Xperience sao declaradas em todo arranque (vista=1)
    //      e nenhuma esta na home — sem esta passada a fileira que a pessoa
    //      VE continuava fora da folha. Sai a ultima que nao esta na home,
    //      nao e do app, nao e do topo e nao esta oculta.
    // #294: GRUPO DE COLECAO NUNCA SAI POR FALTA DE ESPACO. Na troca de perfil
    // o arquivo do perfil novo carrega (762 de 768 linhas) e a descoberta
    // registra centenas de catalogos ANTES de a conta devolver as colecoes
    // (colecoes.c foi esvaziada na troca). Nessa janela as pastas lidas do
    // disco tem vista=0 e naHome=0, ou seja, "dispensaveis": 5 delas (Canon &
    // Best-Of, Awards, Directors...) saiam para catalogo entrar e voltavam
    // depois NO FIM da lista — "as colecoes foram para o fim da Home" (logs
    // 2KGKSE e DSWQTX). Colecao morta de verdade sai por
    // fil_colecoes_reconciliar, que e quem sabe o que a conta ainda tem.
    if (nLinhas >= FIL_MAX) {
      int v = -1, k, passo, ligadas = 0, topo[FIL_MAX];
      for (k = 0; k < nLinhas; k++) {
        topo[k] = !linhas[k].oculta && ligadas < limite;
        if (!linhas[k].oculta) ligadas++;
      }
      // Antes de tudo sai uma SUGESTAO (catalogo fora da cota, ninguem pediu):
      // ela volta sozinha na proxima volta se ainda couber.
      for (k = nLinhas - 1; k >= 0 && v < 0; k--)
        if (linhas[k].oculta == OC_SUGESTAO && !linhas[k].naHome) v = k;
      // #204: catalogo que nenhum addon declara mais e sobre o qual a pessoa
      // nunca escolheu nada: sai o MAIS ANTIGO (o primeiro da tabela).
      for (k = 0; k < nLinhas && v < 0; k++)
        if (orfaDespejavel(&linhas[k])) { v = k; orfasLiberadas++; break; }
      for (passo = 0; passo < 3 && v < 0; passo++)
        for (k = nLinhas - 1; k >= 0 && v < 0; k--)
          if (!linhas[k].naHome && (passo == 2 || !linhas[k].vista) &&
              !linhas[k].oculta && !topo[k] &&
              fil_origem_de(linhas[k].chave) != FIL_ORIGEM_APP &&
              fil_origem_de(linhas[k].chave) != FIL_ORIGEM_COLECAO &&
              (passo >= 1 || (linhas[k].tipo == FIL_TIPO_AUTO &&
                              linhas[k].tam == FIL_TAM_PADRAO)))
            v = k;
      if (v < 0) {
        pthread_mutex_unlock(&trava);
        printf("[fileiras] tabela cheia (%d) e nada dispensavel: \"%s\" ficou "
               "fora da lista de fileiras\n", FIL_MAX, chave);
        fflush(stdout);
        return;
      }
      // SO AS CINCO PRIMEIRAS, depois uma linha a cada 100. Um addon com mais
      // de FIL_MAX catalogos (registros 9869/9879: com.aicat, ~300 despejos por
      // arranque) enchia o log de linhas iguais, e o envio corta em 200 KB — o
      // resto da sessao, que era o que interessava, nao chegava.
      { static unsigned despejos;
        despejos++;
        if (despejos <= 5)
          printf("[fileiras] tabela cheia (%d): \"%s\" saiu para \"%s\" entrar\n",
                 FIL_MAX, linhas[v].titulo[0] ? linhas[v].titulo : linhas[v].chave,
                 chave);
        else if (despejos % 100 == 0)
          printf("[fileiras] tabela cheia (%d): %u fileiras ja sairam para outras entrarem\n",
                 FIL_MAX, despejos);
        fflush(stdout); }
      if (v < nLinhas - 1)
        memmove(&linhas[v], &linhas[v + 1],
                sizeof(Linha) * (size_t)(nLinhas - 1 - v));
      nLinhas--;
    }
    i = nLinhas;
    if (ordemLocal && !strcmp(chave, HOME_ASSISTIU_CHAVE)) {
      int cw = achar("continue_watching");
      int farol = cw < 0 ? achar("farol_gosto1") : -1;
      i = cw >= 0 ? cw + 1 : farol >= 0 ? farol : 0;
      memmove(&linhas[i + 1], &linhas[i], sizeof(Linha) * (size_t)(nLinhas - i));
    }
    nLinhas++;
    memset(&linhas[i], 0, sizeof linhas[i]);
    snprintf(linhas[i].chave, FIL_CHAVE, "%s", chave);
    linhas[i].tam = FIL_TAM_PADRAO;
    linhas[i].itens = -1;
    if (podeDespejar) linhas[i].nova = 1;   // #358: ainda nao tocado pela pessoa
    // Fora da cota entra FORA DA HOME (issue #197). Ligado, ele caia na
    // primeira vaga livre do limite e fil_escolhida o dava como escolhido na
    // TV: a volta seguinte o pedia e ele aparecia na home sem ninguem pedir.
    if (!podeDespejar) linhas[i].oculta = OC_SUGESTAO;
    grava = 1;
  } else if (podeDespejar && linhas[i].oculta == OC_SUGESTAO) {
    // A descoberta passou a pedi-lo (ordem da conta, cota maior): deixa de ser
    // sugestao e fica como todo candidato novo, ligado.
    linhas[i].oculta = 0;
    grava = 1;
  }
  linhas[i].vista = 1;
  linhas[i].semAddon = 0;   // an add-on declared it again
  // Listing a quota-excluded catalog must not restore its Home slot.
  if (podeDespejar) linhas[i].semDecl = 0;
  // O PRIMEIRO A REGISTRAR MANDA NO NOME, e nao o ultimo. Sao dois
  // registradores: a descoberta com o nome do catalogo (ja com customTitles) e
  // a home com o nome que ela desenha, que para meia dezena de chaves conhecidas
  // e diferente ("Trending Movies" no lugar de "trending movies - Filme"). Com
  // "o ultimo manda", cada ciclo de sync trocava o nome de volta, a revisao
  // subia e a lista era remontada por nada — e o nome piscava na tela de
  // Ajustes. O nome do catalogo e o que IDENTIFICA a fileira, entao ele fica.
  if (titulo && titulo[0] && !linhas[i].titulo[0]) {
    snprintf(linhas[i].titulo, FIL_TITULO, "%s", titulo);
    grava = 1;
  }
  // NENHUM DOS TRES MEXE EM `grava`. Eles nao vao para o arquivo (ver
  // fil_registrar em fileiras.h), e `itens` em particular muda a cada ciclo de
  // sync: marcar sujeira aqui reescreveria fileirasui.txt e bumparia `revisao`
  // a cada volta da descoberta, que e o defeito que o nome piscando ja causou.
  //
  // Mesma regra de "quem souber primeiro preenche" do titulo, e pelo mesmo
  // motivo: sao DOIS registradores e so um deles conhece o addon. A descoberta
  // registra com o nome do addon e o tipo do catalogo; home.c registra a lista
  // final, onde ha fileira que addon nenhum declarou.
  if (addon && addon[0] && !linhas[i].addon[0])
    snprintf(linhas[i].addon, sizeof linhas[i].addon, "%s", addon);
  if (conteudo && conteudo[0] && !linhas[i].conteudo[0])
    snprintf(linhas[i].conteudo, sizeof linhas[i].conteudo, "%s", conteudo);
  // A contagem e a excecao: o ULTIMO a saber manda, porque ela e um retrato do
  // agora. -1 significa "nao sei" e nunca apaga um numero ja conhecido.
  if (itens >= 0) linhas[i].itens = itens;
  // Marca, nao grava: quem varre registra dezenas de chaves em sequencia e uma
  // reescrita por chave e escrita em flash sem motivo. O flush e explicito, em
  // fil_gravar_registro. E "so quando MUDOU": a descoberta registra as mesmas
  // ~16 chaves a cada ciclo de sync, e nenhuma delas e novidade.
  if (grava) registroSujo = 1;
  pthread_mutex_unlock(&trava);
}

void fil_registrar(const char *chave, const char *titulo,
                   const char *addon, const char *conteudo, int itens) {
  registrar(NULL, chave, titulo, addon, conteudo, itens, 1);
}
void fil_registrar_de(const FilPassada *p, const char *chave, const char *titulo,
                      const char *addon, const char *conteudo, int itens) {
  registrar(p, chave, titulo, addon, conteudo, itens, 1);
}
void fil_registrar_se_couber_de(const FilPassada *p, const char *chave,
                                const char *titulo, const char *addon,
                                const char *conteudo) {
  registrar(p, chave, titulo, addon, conteudo, -1, 0);
}

void fil_registrar_se_couber(const char *chave, const char *titulo,
                             const char *addon, const char *conteudo) {
  registrar(NULL, chave, titulo, addon, conteudo, -1, 0);
}

int fil_escolhida(const char *chave) {
  int i, r = -1;
  if (!chave || !chave[0]) return -1;
  pthread_mutex_lock(&trava);
  garantir();
  i = achar(chave);
  if (i >= 0 && !linhas[i].oculta && !linhas[i].ocultaConta && !linhas[i].emColecao && !linhas[i].semAddon) {
    int p = posicaoLigada(i);
    // Explicit additions retain quota priority even while excluded from slots.
    if ((!linhas[i].semDecl || linhas[i].visPessoal || linhas[i].fila) &&
        (p < limite || linhas[i].fila)) r = p;
  }
  pthread_mutex_unlock(&trava);
  return r;
}

void fil_colecao_catalogo_removido(const char *chave) {
  // Retain removed collection members as known, selectable rows, without
  // promoting them into the next free catalogue slots (#233).
  fil_registrar_se_couber(chave, "", "", "");
  pthread_mutex_lock(&trava);
  int i = achar(chave);
  if (i >= 0 && !temEscolha(&linhas[i]) && !linhas[i].naHome &&
      !(ordemLocal && linhas[i].gravada && !linhas[i].oculta &&
        posicaoLigada(i) < limite) && linhas[i].oculta != OC_COLECAO) {
    linhas[i].oculta = OC_COLECAO;
    registroSujo = 1;
  }
  pthread_mutex_unlock(&trava);
}

void fil_colecao_catalogos_restaurados(const char *const *chaves, int n) {
  int algum = 0;
  pthread_mutex_lock(&trava);
  garantir();
  // Quase sempre nao ha nada a devolver: uma varredura de inteiros responde.
  for (int i = 0; i < nLinhas && !algum; i++) algum = linhas[i].oculta == OC_COLECAO;
  if (algum) {
    FilIndice x;
    indexarLinhas(&x);
    for (int k = 0; k < n; k++) {
      int i = acharIdx(&x, chaves[k]);
      if (i >= 0 && linhas[i].oculta == OC_COLECAO) {
        linhas[i].oculta = 0;
        registroSujo = 1;
      }
    }
  }
  pthread_mutex_unlock(&trava);
}

int fil_conta_dono(const char *usuario) {
  if (!usuario) usuario = "";
  pthread_mutex_lock(&trava);
  if (!garantir()) { pthread_mutex_unlock(&trava); return 0; }
  int mudou = donoAuto[0] && strcmp(donoAuto, usuario);
  if (mudou) esquecerAddonsConta();
  if (mudou) for (int i = 0; i < nLinhas; i++) {
    if (linhas[i].oculta == OC_COLECAO) linhas[i].oculta = OC_SUGESTAO;
    linhas[i].ocultaConta = 0; linhas[i].emColecao = 0;
    linhas[i].addVenceConta = 0;   // a escolha era contra a OUTRA conta
  }
  if (strcmp(donoAuto, usuario)) {
    snprintf(donoAuto, sizeof donoAuto, "%s", usuario);
    gravar();
  }
  pthread_mutex_unlock(&trava);
  return mudou;
}

void fil_gravar_registro(void) {
  pthread_mutex_lock(&trava);
  if (registroSujo) { registroSujo = 0; gravar(); }
  logarOrfas();
  pthread_mutex_unlock(&trava);
}

void fil_colecoes_reconciliar(const char *const *chaves,
                              const char *const *titulos,
                              const int *ocultas, int n, int autoritativo) {
  int mudou = 0, w = 0;
  if (n < 0 || n > FIL_MAX || (n && !chaves)) return;
  pthread_mutex_lock(&trava);
  if (!garantir()) { pthread_mutex_unlock(&trava); return; }
  for (int i = 0; i < nLinhas; i++) {
    int viva = 1;
    if (autoritativo && !strncmp(linhas[i].chave, "collection_", 11)) {
      viva = 0;
      for (int j = 0; j < n && !viva; j++)
        viva = chaves[j] && !strcmp(linhas[i].chave, chaves[j]);
    }
    if (viva) { if (w != i) linhas[w] = linhas[i]; w++; }
    else {
      if (!strcmp(heroFonte, linhas[i].chave)) heroFonte[0] = 0;
      mudou = 1;
    }
  }
  memset(linhas + w, 0, sizeof *linhas * (size_t)(nLinhas - w));
  nLinhas = w;
  if (mudou) registroSujo = 1;
  pthread_mutex_unlock(&trava);
  // Register all known collection groups, even while Settings is the active
  // screen and Home is not drawing. A rename keeps the same local identity.
  for (int j = 0; j < n; j++) {
    if (!chaves[j] || fil_origem_de(chaves[j]) != FIL_ORIGEM_COLECAO) continue;
    fil_registrar(chaves[j], titulos ? titulos[j] : "", "", "", -1);
    pthread_mutex_lock(&trava);
    int i = achar(chaves[j]);
    if (i >= 0) {
      int o = ocultas && ocultas[j] && !(linhas[i].visPessoal && !linhas[i].oculta &&
                                          linhas[i].addVenceConta);
      if (linhas[i].ocultaConta != o) { linhas[i].ocultaConta = o; revisao++; }
      if (titulos && titulos[j] && strcmp(linhas[i].titulo, titulos[j])) {
        snprintf(linhas[i].titulo, sizeof linhas[i].titulo, "%s", titulos[j]);
        registroSujo = 1;
      }
      linhas[i].fila = 0;
    }
    pthread_mutex_unlock(&trava);
  }
  fil_gravar_registro();
}

int fil_copiar_chaves(char (*saida)[FIL_CHAVE], int max) {
  int n;
  if (!saida || max < 1) return 0;
  pthread_mutex_lock(&trava);
  garantir();
  n = nLinhas < max ? nLinhas : max;
  for (int i = 0; i < n; i++) memcpy(saida[i], linhas[i].chave, FIL_CHAVE);
  pthread_mutex_unlock(&trava);
  return n;
}

void fil_conta_reconciliar(const char *const *chaves, const int *ocultas,
                           const int *emColecao, int n) {
  static Linha novo[FIL_MAX];
  int slots[FIL_MAX], dela[FIL_MAX], m = 0, k = 0;
  char usados[FIL_MAX] = {0};
  FilIndice x;
  if (n < 0 || n > FIL_MAX || (n && !chaves)) return;
  pthread_mutex_lock(&trava);
  if (!garantir()) { pthread_mutex_unlock(&trava); return; }
  indexarLinhas(&x);
  // dela[i] = a primeira posicao de `chaves` igual a fileira i (de tras para a
  // frente, a menor fica por ultimo).
  for (int i = 0; i < nLinhas; i++) dela[i] = -1;
  for (int j = n - 1; j >= 0; j--)
    if (chaves[j])
      for (int i = acharIdx(&x, chaves[j]); i >= 0; i = proximaIdx(&x, chaves[j], i)) dela[i] = j;
  for (int i = 0; i < nLinhas; i++) {
    int o = 0, c = 0, j = dela[i];
    if (j >= 0) {
      o = ocultas && ocultas[j] && !(linhas[i].visPessoal && !linhas[i].oculta &&
                                     linhas[i].addVenceConta);
      c = emColecao && emColecao[j];
    }
    if (linhas[i].ocultaConta != o) { linhas[i].ocultaConta = o; revisao++; }
    if (linhas[i].emColecao != c) { linhas[i].emColecao = c; revisao++; }
    if (fil_origem_de(linhas[i].chave) != FIL_ORIGEM_APP) slots[m++] = i;
  }
  if (!ordemLocal && m) {
    memcpy(novo, linhas, sizeof(Linha) * (size_t)nLinhas);
    for (int j = 0; j < n; j++) {
      int i = chaves[j] ? acharIdx(&x, chaves[j]) : -1;
      if (i >= 0 && !usados[i] && fil_origem_de(linhas[i].chave) != FIL_ORIGEM_APP) {
        usados[i] = 1; novo[slots[k++]] = linhas[i];
      }
    }
    for (int i = 0; i < nLinhas; i++)
      if (!usados[i] && fil_origem_de(linhas[i].chave) != FIL_ORIGEM_APP)
        novo[slots[k++]] = linhas[i];
    if (memcmp(novo, linhas, sizeof(Linha) * (size_t)nLinhas)) {
      memcpy(linhas, novo, sizeof(Linha) * (size_t)nLinhas);
      registroSujo = 1;
    }
  }
  pthread_mutex_unlock(&trava);
  fil_gravar_registro();
}

// A HOME CHAMA colfileiras_sincronizar A CADA MUDANCA DE REVISAO, e na entrada sao
// pelo menos quatro. As revisoes nao servem de chave: varias mudancas daqui nao as
// sobem (fil_registrar, fil_espelhar_ordem), e outras sobem sem mudar nada do que
// a reconciliacao le. Entao a chave e o proprio conteudo: chave, titulo, as marcas
// de visibilidade e a ordem do vetor. FORA DELA, de proposito: contagem, addon,
// naHome, semAddon e semDecl, que ela nao le — a nao ser com a tabela cheia, que
// e quando registrar() olha tudo para escolher quem despejar.
static uint64_t somarPalavras(uint64_t h, const void *p, size_t tam) {
  const unsigned char *b = p;
  for (; tam >= 4; b += 4, tam -= 4) {
    uint32_t w;
    memcpy(&w, b, 4);
    h = (h ^ w) * UINT64_C(1099511628211);
    h ^= h >> 29;
  }
  return h;
}
uint64_t fil_assinatura(void) {
  uint64_t h = UINT64_C(14695981039346656037);
  pthread_mutex_lock(&trava);
  if (!garantir()) { pthread_mutex_unlock(&trava); return 0; }
  int cheia = nLinhas >= FIL_MAX;
  for (int i = 0; i < nLinhas; i++) {
    const Linha *l = &linhas[i];
    if (cheia) { h = somarPalavras(h, l, sizeof *l); continue; }
    int marcas[] = { l->oculta, l->fila, l->vista, l->ocultaConta, l->emColecao,
                     l->visPessoal, l->addVenceConta };
    h = somarPalavras(h, l->chave, sizeof l->chave);
    h = somarPalavras(h, l->titulo, sizeof l->titulo);
    h = somarPalavras(h, marcas, sizeof marcas);
  }
  int resto[] = { nLinhas, limite, ordemLocal, perfil, registroSujo, (int)orfasLiberadas,
                  autoridadeAtual(), (int)addonsContaSerie, (int)perfilGeracao };
  h = somarPalavras(h, resto, sizeof resto);
  h = somarPalavras(h, heroFonte, sizeof heroFonte);
  h = somarPalavras(h, donoAuto, sizeof donoAuto);
  pthread_mutex_unlock(&trava);
  return h ? h : 1;
}

int fil_n(void) { int v; pthread_mutex_lock(&trava); garantir(); v = nLinhas; pthread_mutex_unlock(&trava); return v; }

const char *fil_chave(int i) {
  return (i >= 0 && i < nLinhas) ? linhas[i].chave : "";
}
const char *fil_titulo(int i) {
  // Sem titulo conhecido a tela mostra a CHAVE, que e feia mas verdadeira.
  // Inventar "Fileira 3" esconderia qual catalogo esta sendo desligado.
  if (i < 0 || i >= nLinhas) return "";
  return linhas[i].titulo[0] ? linhas[i].titulo : linhas[i].chave;
}
int fil_linha_oculta(int i) { return (i >= 0 && i < nLinhas && (linhas[i].oculta || linhas[i].ocultaConta || linhas[i].emColecao || linhas[i].semAddon || linhas[i].semDecl)) ? 1 : 0; }
int fil_linha_sem_addon(int i) { return (i >= 0 && i < nLinhas && linhas[i].semAddon) ? 1 : 0; }
int fil_linha_tipo(int i)   { return (i >= 0 && i < nLinhas) ? linhas[i].tipo : FIL_TIPO_AUTO; }
int fil_linha_tam(int i)    { return (i >= 0 && i < nLinhas) ? linhas[i].tam : FIL_TAM_PADRAO; }

int fil_linha_origem(int i) {
  return fil_origem_de((i >= 0 && i < nLinhas) ? linhas[i].chave : "");
}
const char *fil_linha_addon(int i) {
  return (i >= 0 && i < nLinhas) ? linhas[i].addon : "";
}
const char *fil_linha_conteudo(int i) {
  // Traduz o codigo do protocolo para a palavra da tela. "movie"/"series" e o
  // que os addons falam; ninguem sentado no sofa precisa ver isso.
  const char *t = (i >= 0 && i < nLinhas) ? linhas[i].conteudo : "";
  if (!strcmp(t, "movie"))  return "Filmes";
  if (!strcmp(t, "series")) return "Séries";
  return "";
}
int fil_linha_itens(int i) {
  return (i >= 0 && i < nLinhas) ? linhas[i].itens : -1;
}
int fil_linha_na_home(int i) {
  return (i >= 0 && i < nLinhas) ? linhas[i].naHome : 0;
}
int fil_linha_vista(int i) {
  return (i >= 0 && i < nLinhas) ? linhas[i].vista : 0;
}
int fil_aceita_tipo(int i)  { return (i >= 0 && i < nLinhas) && !formaFixa(linhas[i].chave); }

// ------------------------------------------------------------------ mutacao

void fil_alternar(int i) {
  pthread_mutex_lock(&trava);
  if (i >= 0 && i < nLinhas) {
    linhas[i].oculta = linhas[i].oculta ? 0 : OC_PESSOA;
    linhas[i].visPessoal = 1;
    linhas[i].nova = 0;
    // Voltar a ficar ligado pela alternancia e um add como outro qualquer:
    // mesmo snapshot contra a conta (#360).
    if (linhas[i].oculta) linhas[i].addVenceConta = 0;
    else linhas[i].addVenceConta = linhas[i].ocultaConta;
    gravar();
  }
  pthread_mutex_unlock(&trava);
}

void fil_ciclar_tipo(int i) {
  pthread_mutex_lock(&trava);
  if (i >= 0 && i < nLinhas && !formaFixa(linhas[i].chave)) {
    int t = linhas[i].tipo;
    do t = (t + 1) % FIL_TIPO_N; while (t != FIL_TIPO_AUTO && t != linhas[i].tipo && !tipoValido(linhas[i].chave, t));
    linhas[i].tipo = t;
    gravar();
  }
  pthread_mutex_unlock(&trava);
}

int fil_estilo_linhas(const char *chave, FilEstiloLinha *l, int max) {
  int o = fil_origem_de(chave), n = 0, k;
  const int sense = doSense(chave);
  if (o == FIL_ORIGEM_CATALOGO || o == FIL_ORIGEM_COLECAO || sense)
    for (k = 0; k < N_LINHAS_CAT && n < max; k++) {
      if (sense && !tipoValido(chave, LINHAS_CAT[k].tipos[0])) continue;
      if (l) l[n] = LINHAS_CAT[k];
      n++;
    }
  return n;
}

int fil_estilos(const char *chave, int *tipos, const char **rotulos, int max) {
  FilEstiloLinha l[FIL_TIPO_N];
  int nl = fil_estilo_linhas(chave, l, FIL_TIPO_N), n = 0, k, j;
  for (k = 0; k < nl; k++)
    for (j = 0; j < l[k].n && n < max; j++, n++) {
      if (tipos) tipos[n] = l[k].tipos[j];
      if (rotulos) rotulos[n] = l[k].nomes[j];
    }
  return n;
}

static const char *TAM_PALAVRA[FIL_ESTILO_TAMS] = { "Pequeno", "Médio", "Grande" };
const char *fil_estilo_tam_palavra(int k) {
  return TAM_PALAVRA[k >= 0 && k < FIL_ESTILO_TAMS ? k : 0];
}

const char *fil_estilo_rotulo(const char *chave, int t) {
  (void)chave;
  return fil_tipo_rotulo(t);
}

const char *fil_estilo_ajuda(const char *chave, int t) {
  if (fil_origem_de(chave) == FIL_ORIGEM_COLECAO) {
    if (t == FIL_TIPO_AUTO) return "A forma que a coleção tem na sua conta.";
    // #205: todo estilo vale para a fileira de colecao, mas o card e sempre a
    // PASTA — a capa da colecao no formato do estilo. O que a ajuda do
    // catalogo promete alem do formato (pilha do Top 10, numeros do Ranking,
    // linha do tempo, ficha, palco, recorte redondo) a pasta nao desenha:
    // a frase diz so o que renderiza de verdade.
    switch (t) {
      case FIL_TIPO_CARTAZ:
      case FIL_TIPO_TOP10:
      case FIL_TIPO_RANKING:
      case FIL_TIPO_LINHA_TEMPO:
        return "Cartaz em pé com a capa da coleção.";
      case FIL_TIPO_PALCO:
      case FIL_TIPO_POSTER_GRANDE:
      case FIL_TIPO_POSTER_GRANDE_G: return "Cartaz em pé maior com a capa da coleção.";
      case FIL_TIPO_POSTER_GRANDE_P: return "Cartaz em pé com a capa da coleção.";
      case FIL_TIPO_REDONDA: return "Card quadrado com a capa da coleção.";
      case FIL_TIPO_FICHA:   return "Cartaz com a capa da coleção num card mais largo.";
      case FIL_TIPO_DESTAQUE:
      case FIL_TIPO_LARGA:   return "Card deitado 16:9 com a capa da coleção.";
      case FIL_TIPO_COLECAO:  return "Card deitado médio com a capa da coleção.";
      case FIL_TIPO_SERVICO:  return "Card deitado compacto com a capa da coleção.";
      case FIL_TIPO_DESTAQUE_QUADRADO:
      case FIL_TIPO_DESTAQUE_QUADRADO_M:
      case FIL_TIPO_DESTAQUE_QUADRADO_G:
        return "Card em 4:3 com a capa da coleção.";
      default:                return "A capa da coleção no card do formato escolhido.";
    }
  }
  // As frases das formas sao as da tela de Ajustes (aj_fil_forma_ajuda): as
  // mesmas chaves, ja traduzidas nos 28 idiomas.
  switch (t) {
    case FIL_TIPO_CARTAZ:   return "Cartaz em pé 2:3, o mesmo das fileiras de catálogo.";
    case FIL_TIPO_DESTAQUE: return "Arte deitada panorâmica 16:9, como a faixa Destaques.";
    case FIL_TIPO_COLECAO:  return "Arte deitada média: cabe mais que a grande e ainda mostra o cenário.";
    case FIL_TIPO_SERVICO:  return "Arte deitada compacta: a que cabe mais títulos por fileira.";
    case FIL_TIPO_TOP10:    return "Os cartazes empilhados num card só; OK abre a fileira com o número do ranking sobre cada cartaz.";
    case FIL_TIPO_RANKING:  return "Número grande ao lado de cada cartaz, como o Top 10 da Dinâmica. Mostra todos os itens da fileira.";
    case FIL_TIPO_DESTAQUE_QUADRADO:
      return "Arte maior em 4:3: recorta a capa para preencher todo o card.";
    case FIL_TIPO_DESTAQUE_QUADRADO_M:
      return "Arte em 4:3 ainda maior: cabem dois cards e meio por tela.";
    case FIL_TIPO_DESTAQUE_QUADRADO_G:
      return "A maior arte em 4:3: dois cards e um pedaço do próximo por tela.";
    case FIL_TIPO_LARGA:    return "Arte deitada 16:9 com o nome do título dentro do card.";
    case FIL_TIPO_LINHA_TEMPO: return "Cartazes em ordem de lançamento sobre uma linha com os anos, que se desenha conforme você anda.";
    case FIL_TIPO_FICHA:    return "Cartaz com a ficha ao lado: ano, gênero, nota e o começo da sinopse.";
    case FIL_TIPO_PALCO:    return "O título em foco fica grande no centro e os vizinhos diminuem dos dois lados.";
    case FIL_TIPO_HEROI_DIVIDIDO: return "O título em foco aparece grande à esquerda, com arte, nota, sinopse e elenco; os cartazes da fileira correm à direita.";
    case FIL_TIPO_RICO:     return "Arte no topo e, embaixo, gênero e uma linha de sinopse.";
    case FIL_TIPO_POSTER_GRANDE: return "Cartaz 3:4 grande com logo, gênero, classificação e duas linhas de sinopse na base, sobre um véu na cor predominante da arte.";
    case FIL_TIPO_POSTER_GRANDE_P: return "Pôster 3:4 menor, com logo, gênero e uma linha de sinopse: cabem mais cartazes por tela.";
    case FIL_TIPO_POSTER_GRANDE_G: return "Pôster 3:4 maior, com logo, gênero e três linhas de sinopse sobre o véu na cor da arte.";
    case FIL_TIPO_REDONDA:  return "Foto circular com o nome embaixo, para fileiras de pessoas.";
    case FIL_TIPO_HEROI:    return "Um cartão único do tamanho da fileira, com fundo, selo, título e duas linhas — o banner entre fileiras do Apple TV.";
    default:                return "O app escolhe a forma pelo nome do catálogo e pelo layout da Home.";
  }
}

const char *fil_linha_tipo_rotulo(int i) {
  if (i < 0 || i >= nLinhas) return fil_tipo_rotulo(FIL_TIPO_AUTO);
  return fil_estilo_rotulo(linhas[i].chave, linhas[i].tipo);
}

// --- ORDEM DOS ITENS da fileira de colecao (FilOrdem, 2.0.5) ----------------
// O dono pediu o quatro opcoes ao lado do estilo: "ordenar elas por ano,
// ordem alfabetica, ordem da lista ou aleatorio". Vale so para fileira de
// colecao — a de catalogo e a ordem do addon, e Continuar assistindo e a
// posicao de retomada; em ambas inventar uma ordem aqui seria prometer o que
// a fonte nao entrega.
static const char *ORDEM_ROT[FIL_ORD_N] = {
  "Ordem da lista", "Ano", "Alfabética", "Aleatória"
};

const char *fil_ordem_rotulo(int o) {
  return ORDEM_ROT[o >= 0 && o < FIL_ORD_N ? o : 0];
}

int fil_ordem(const char *chave) {
  int i, v = FIL_ORD_LISTA;
  if (!chave || !chave[0]) return v;
  // A montagem da Home pergunta uma vez por colecao, e a descoberta segura a trava
  // enquanto registra, poda e grava o arquivo: na TCL o fio de desenho dormiu ~8 ms
  // nesta linha. Sem nenhuma ordem escolhida a resposta e sempre a mesma.
  if (atomic_load(&semOrdem)) return v;
  pthread_mutex_lock(&trava);
  garantir();
  i = achar(chave);
  if (i >= 0 && linhas[i].ordem > 0 && linhas[i].ordem < FIL_ORD_N)
    v = linhas[i].ordem;
  pthread_mutex_unlock(&trava);
  return v;
}

int fil_definir_ordem(const char *chave, int o) {
  int i, ok = 0;
  if (!chave || !chave[0] || o < 0 || o >= FIL_ORD_N ||
      (fil_origem_de(chave) != FIL_ORIGEM_COLECAO &&
       (strcmp(chave, "library") || o == FIL_ORD_ALEATORIA))) return 0;
  pthread_mutex_lock(&trava);
  garantir();
  i = achar(chave);
  if (i >= 0) {
    ok = 1;
    // Mesma ordem: nao reescreve o arquivo nem remonta a home por nada.
    if (linhas[i].ordem != o) { linhas[i].ordem = o; publicarOrdem(); gravar(); }
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

// O FUNDO DO PALCO desta fileira (#659): PALCO_PADRAO quando a fileira nunca
// ganhou um proprio — a leitura devolve o ajuste global. So fileira com forma
// escolhivel (catalogo, colecao, servidor) pode ter fundo proprio; as fixas
// do app nao viram PALCO de forma nenhuma.
int fil_palco(const char *chave) {
  int i, v = PALCO_PADRAO;
  if (!chave || !chave[0]) return v;
  pthread_mutex_lock(&trava);
  garantir();
  i = achar(chave);
  if (i >= 0 && linhas[i].palco > 0 && linhas[i].palco <= PALCO_N)
    v = linhas[i].palco - 1;
  pthread_mutex_unlock(&trava);
  return v;
}

int fil_definir_palco(const char *chave, int modo) {
  int i, ok = 0;
  if (!chave || !chave[0] || modo < PALCO_PADRAO || modo >= PALCO_N ||
      formaFixa(chave)) return 0;
  pthread_mutex_lock(&trava);
  garantir();
  i = achar(chave);
  if (i >= 0) {
    ok = 1;
    if (linhas[i].palco != modo + 1) { linhas[i].palco = modo + 1; gravar(); }
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

int fil_definir_tipo(const char *chave, int t) {
  int i, ok = 0;
  if (!chave || !chave[0] || formaFixa(chave) || !tipoValido(chave, t)) return 0;
  pthread_mutex_lock(&trava);
  garantir();
  i = achar(chave);
  if (i >= 0) {
    ok = 1;
    // Mesma forma: nao reescreve o arquivo nem remonta a home por nada.
    if (linhas[i].tipo != t) { linhas[i].tipo = t; gravar(); }
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

int fil_tamanho(const char *chave) {
  int tam = FIL_TAM_PADRAO;
  pthread_mutex_lock(&trava);
  garantir();
  int i = achar(chave);
  if (i >= 0) tam = linhas[i].tam;
  pthread_mutex_unlock(&trava);
  return tam;
}

// A prévia só muda as consultas da montagem. O arquivo e o sync recebem a
// escolha final uma vez, mesmo quando estilo e tamanho mudam juntos.
void fil_previa_estilo(const char *chave, int tipo, int tamanho, int salvar) {
  pthread_mutex_lock(&trava);
  garantir();
  if (chave && tipoValido(chave, tipo) && !formaFixa(chave) &&
      tamanho >= 0 && tamanho < FIL_TAM_N) {
    int i = achar(chave);
    if (i >= 0 && salvar && previaDaFileira(chave)) {
      linhas[i].tipo = tipo;
      linhas[i].tam = tamanho;
      previaEstilo.chave[0] = 0;
      gravar();
    } else if (i >= 0 && !salvar &&
               (!previaDaFileira(chave) || previaEstilo.tipo != tipo || previaEstilo.tamanho != tamanho)) {
      snprintf(previaEstilo.chave, sizeof previaEstilo.chave, "%s", chave);
      previaEstilo.geracao = passadaGeracao;
      previaEstilo.tipo = tipo;
      previaEstilo.tamanho = tamanho;
      revisao++;
    }
  } else if (!chave && previaEstilo.chave[0]) {
    previaEstilo.chave[0] = 0;
    revisao++;
  }
  pthread_mutex_unlock(&trava);
}

int fil_definir_servidor(const char *chave, int ordem, int ocultarVistos) {
  if (!chave || ordem < 0 || ordem > 1 || fil_origem_de(chave) != FIL_ORIGEM_SERVIDOR) return 0;
  pthread_mutex_lock(&trava); garantir(); int i = achar(chave);
  if (i >= 0 && (linhas[i].servidorOrdem != ordem || linhas[i].servidorOcultarVistos != !!ocultarVistos)) {
    linhas[i].servidorOrdem = ordem; linhas[i].servidorOcultarVistos = !!ocultarVistos; gravar();
  }
  pthread_mutex_unlock(&trava); return i >= 0;
}
int fil_servidor_ordem(const char *chave) {
  pthread_mutex_lock(&trava); garantir(); int i = chave ? achar(chave) : -1;
  int r = i >= 0 ? linhas[i].servidorOrdem : 0; pthread_mutex_unlock(&trava); return r;
}
int fil_servidor_ocultar_vistos(const char *chave) {
  pthread_mutex_lock(&trava); garantir(); int i = chave ? achar(chave) : -1;
  int r = i >= 0 ? linhas[i].servidorOcultarVistos : 0; pthread_mutex_unlock(&trava); return r;
}
void fil_ciclar_tam(int i) {
  pthread_mutex_lock(&trava);
  if (i >= 0 && i < nLinhas) {
    linhas[i].tam = (linhas[i].tam + 1) % FIL_TAM_N;
    gravar();
  }
  pthread_mutex_unlock(&trava);
}

// A LISTA DE AJUSTES SEGUE A HOME ATE A PRIMEIRA REORDENACAO.
//
// `linhas[]` nascia na ordem de REGISTRO, que e a ordem em que cada fileira
// apareceu pela primeira vez — nao a ordem em que a home a desenha. Enquanto
// ninguem reordena isso nao aparece, porque fil_unir devolve a identidade. Mas
// no PRIMEIRO fil_mover `ordemLocal` vira 1 e `linhas[]` passa a mandar de uma
// vez: a home inteira salta da ordem da descoberta para a ordem de registro.
//
// Na TV o efeito e o do relato — "mexo na reordenacao e ele caga, joga pra
// baixo o do topo": as fileiras fixas ("Continuar assistindo", "Amigos
// assistindo") sao registradas por home.c DEPOIS das de catalogo, entao no
// primeiro movimento elas desabavam para o fim da home.
//
// Com isto a lista de Ajustes ja mostra a ordem real da home, e o primeiro
// movimento move UMA fileira em vez de reembaralhar todas.
//
// NAO GRAVA E NAO MEXE EM `revisao`: e chamada do fio de desenho a cada
// remontagem, e bumpar a revisao aqui faria a home se remontar para sempre.
// Nada se perde por nao gravar — enquanto ordemLocal e 0 esta ordem e
// recalculada da home a cada arranque.
// A LISTA SEGUE A HOME ATE A PRIMEIRA REORDENACAO — e quem a home nao tem
// fica marcado, nao apagado nem reordenado.
//
// Duas ausencias tem destinos diferentes de proposito:
//
// - AUSENTE FICA ONDE ESTA. Uma linha fora da home pode estar so AINDA NAO
//   MONTADA — no arranque a home publica em ~16 etapas e as colecoes chegam
//   por ultimo. Mover as ausentes para o fim (a tentacao obvia) regravaria a
//   posicao que a pessoa deu a elas, e a cada boot uma colecao tardia
//   reapareceria no fim. Elas ficam paradas e a folha as marca "Fora da
//   Home"; o poço do #30 nao volta porque a visibilidade nao depende da
//   posicao — fil_unir emite na ordem da propria lista, ausente ou nao.
//
// - CHAVE VIVA SEM REGISTRO ENTRA NO FIM. fil_registrar descarta quando a
//   tabela lota (FIL_MAX=192 e o arquivo do dono esta cheio de chaves mortas
//   que o AICat gera a cada ciclo — "because_watched_v11201192"). Era assim
//   que a colecao do FrostView aparecia na home e nunca na folha. O resgate
//   toma a vaga de uma linha morta SEM nenhuma escolha da pessoa (ligada,
//   forma e tamanho padrao) — perder esse registro nao perde nada.
void fil_espelhar_ordem(const char *const *chaves,
                        const char *const *titulos, int n) {
  static Linha novo[FIL_MAX];
  char usado[FIL_MAX];
  int i, k = 0;
  if (!chaves || n < 1) return;
  pthread_mutex_lock(&trava);
  if (!garantir()) { pthread_mutex_unlock(&trava); return; }
  memset(usado, 0, sizeof usado);
  for (i = 0; i < n; i++) {
    // "last_session" nao entra nem no mapa: e contexto do player, nao fileira
    // — home.c nao a registra e ela nao pode virar linha da folha.
    int p = (chaves[i] && strcmp(chaves[i], "last_session"))
            ? achar(chaves[i]) : -1;
    if (p >= 0) usado[p] = 1;
  }
  // O RESGATE. O titulo vem de quem chama — a home o tem na mao; sem ele a
  // linha mostraria a chave crua ate o proximo registro. A vaga sai de linha
  // morta sem escolha, compactada para fora; sem morta e sem vaga, fica para
  // a proxima montagem.
  for (i = 0; i < n; i++) {
    int v;
    if (!chaves[i] || !strcmp(chaves[i], "last_session") ||
        achar(chaves[i]) >= 0) continue;
    // #392: chave NOVA de catalogo nao entra (nem despeja) com a lista de outro
    // perfil; app e colecao nao dependem dela.
    { int o = fil_origem_de(chaves[i]);
      if (o != FIL_ORIGEM_APP && o != FIL_ORIGEM_COLECAO &&
          !listaValidaLocked(addons_perfil_da_lista())) continue; }
    if (nLinhas < FIL_MAX) {
      v = nLinhas++;
    } else {
      // Morta de verdade e NUNCA vista nesta sessao: uma colecao que so monta
      // tarde tem vista=1 e naHome=0 nesta volta — sem o !vista o resgate
      // roubava o registro dela na primeira publicacao parcial da home.
      for (v = 0; v < nLinhas; v++)
        if (!usado[v] && (linhas[v].oculta == OC_SUGESTAO ||
            (!linhas[v].vista && !linhas[v].oculta &&
             linhas[v].tipo == FIL_TIPO_AUTO && linhas[v].tam == FIL_TAM_PADRAO)))
          break;
      if (v >= nLinhas) continue;
      memmove(linhas + v, linhas + v + 1,
              sizeof(Linha) * (size_t)(nLinhas - v - 1));
      nLinhas--;
      memset(usado, 0, sizeof usado);
      for (k = 0; k < n; k++) {
        int p = (chaves[k] && strcmp(chaves[k], "last_session"))
                ? achar(chaves[k]) : -1;
        if (p >= 0) usado[p] = 1;
      }
      v = nLinhas++;
    }
    memset(&linhas[v], 0, sizeof linhas[v]);
    snprintf(linhas[v].chave, FIL_CHAVE, "%s", chaves[i]);
    if (titulos && titulos[i])
      snprintf(linhas[v].titulo, FIL_TITULO, "%s", titulos[i]);
    linhas[v].tam = FIL_TAM_PADRAO;
    linhas[v].itens = -1;
    linhas[v].vista = 1;
    usado[v] = 1;
    registroSujo = 1;
  }
  for (i = 0; i < nLinhas; i++) linhas[i].naHome = usado[i] ? 1 : 0;
  if (ordemLocal || arrasteAtivo) {
    // A ordem e da pessoa (ou uma previa da folha): NAO REORDENA por fora. O
    // resgate acima ja poe a chave nova no fim, que e onde fil_unir a colocaria.
    pthread_mutex_unlock(&trava);
    return;
  }
  if (nLinhas > 0) {
    // SO REORDENA O QUE A TELA CONHECE, dentro das posicoes que elas ja
    // ocupam — quem ela nao mencionou fica exatamente onde estava. E o que
    // impede a home pela metade de rebaixar a colecao que ainda nao chegou.
    int slots[FIL_MAX], m = 0;
    char posto[FIL_MAX];
    k = 0;
    for (i = 0; i < nLinhas && m < FIL_MAX; i++)
      if (usado[i]) slots[m++] = i;
    memcpy(novo, linhas, sizeof(Linha) * (size_t)nLinhas);
    memset(posto, 0, sizeof posto);
    for (i = 0; i < n && k < m; i++) {
      int p = (chaves[i] && strcmp(chaves[i], "last_session"))
              ? achar(chaves[i]) : -1;
      if (p >= 0 && !posto[p]) { posto[p] = 1; novo[slots[k++]] = linhas[p]; }
    }
    memcpy(linhas, novo, sizeof(Linha) * (size_t)nLinhas);
  }
  pthread_mutex_unlock(&trava);
}

int fil_mover_apos(const char *chave, const char *depois) {
  int de = -1, para = 0, mudou = 0;
  pthread_mutex_lock(&trava);
  // Movimento explicito fora da folha e uma autoridade concorrente: a previa
  // perde antes, nao depois de ter sido gravada por engano.
  arrasteCancelarTravado();
  for (int i = 0; i < nLinhas; i++) if (!strcmp(linhas[i].chave, chave)) { de = i; break; }
  if (de >= 0) {
    Linha *t = malloc(sizeof *t);
    if (t) {
      *t = linhas[de];
      memmove(&linhas[de], &linhas[de + 1], (size_t)(nLinhas - de - 1) * sizeof linhas[0]);
      for (int i = 0; depois && i < nLinhas - 1; i++) if (!strcmp(linhas[i].chave, depois)) { para = i + 1; break; }
      memmove(&linhas[para + 1], &linhas[para], (size_t)(nLinhas - 1 - para) * sizeof linhas[0]);
      linhas[para] = *t; free(t);
      if (para != de) { ordemLocal = 1; gravar(); mudou = 1; }
    }
  }
  pthread_mutex_unlock(&trava);
  return mudou;
}
int fil_repor_ordem(const char (*chaves)[FIL_CHAVE], int n, int local) {
  int p = 0, mudou = 0;
  Linha *t = malloc(sizeof *t);
  if (!t) return 0;
  pthread_mutex_lock(&trava);
  arrasteCancelarTravado();
  for (int k = 0; k < n; k++) {
    int i = p;
    while (i < nLinhas && strcmp(linhas[i].chave, chaves[k])) i++;
    if (i >= nLinhas) continue;
    if (i != p) { *t = linhas[i]; memmove(&linhas[p + 1], &linhas[p], (size_t)(i - p) * sizeof linhas[0]); linhas[p] = *t; mudou = 1; }
    p++;
  }
  if (mudou || ordemLocal != local) { ordemLocal = local; gravar(); mudou = 1; }
  pthread_mutex_unlock(&trava);
  free(t);
  return mudou;
}
int fil_mover(int i, int direcao) {
  int j, ret = i;
  pthread_mutex_lock(&trava);
  if (i >= 0 && i < nLinhas) {
    int dir = direcao > 0 ? 1 : -1;
    // LINHA OCULTA E TRANSPARENTE: mover pula por cima dela e troca com a
    // proxima LIGADA. A regra anterior pulava quem NAO ESTAVA NA HOME
    // (naHome), e isso quebrou a folha em duas abas: a aba "Na Home" lista as
    // ligadas, e uma ligada recem-adicionada (ou na fila) ainda tem naHome=0
    // ate a home remontar — o movimento saltava por cima dela, ou nao
    // encontrava vizinho nenhum e travava ("clico na fileira e ela trava e
    // nao mexe, as vezes move so uma"). Na aba, o vizinho visivel e a proxima
    // ligada; e o que a home tambem entende, porque ela e as primeiras N
    // ligadas na ordem.
    j = i + dir;
    while (j >= 0 && j < nLinhas &&
           (linhas[j].oculta || linhas[j].ocultaConta || linhas[j].emColecao || linhas[j].semAddon || linhas[j].semDecl)) j += dir;
    if (j >= 0 && j < nLinhas) {
      Linha t = linhas[i]; linhas[i] = linhas[j]; linhas[j] = t;
      // A partir do primeiro movimento a ordem local EXISTE e passa a vencer
      // a da conta. Antes disso o arquivo so guarda liga/desliga e forma, e a
      // ordem continua sendo a do app web — que e o certo para quem nunca
      // mexeu aqui.
      if (!arrasteAtivo) {
        ordemLocal = 1;
        gravar();
      }
      ret = j;
    }
  }
  pthread_mutex_unlock(&trava);
  return ret;
}

// O GRUPO de uma linha: o nome do addon que a declarou, ou "" para as fixas do
// app. Duas linhas com o mesmo addon formam um bloco, e o bloco inteiro se move
// junto. Ver o comentario de fil_registrar sobre o campo addon.
// O "grupo" de uma linha para fins de mover-em-bloco: nao e so o nome do
// addon. Linhas do app tem addon vazio e COLECOES tambem — pelo nome cru as
// tres coisas virariam um bloco so, e mover uma colecao arrastaria
// "Continuar assistindo" junto. Por isso o grupo segue a ORIGEM da chave:
// todas as do app sao um bloco, todas as colecoes sao outro, e cada addon e
// um bloco proprio — as mesmas secoes que a folha de Ajustes desenha.
static const char *grupoDe(int i) {
  static char app[] = "\x01" "app", col[] = "\x01" "col", vazio[] = "";
  int o;
  if (i < 0 || i >= nLinhas) return vazio;
  o = fil_origem_de(linhas[i].chave);
  if (o == FIL_ORIGEM_APP)      return app;
  if (o == FIL_ORIGEM_COLECAO)  return col;
  return linhas[i].addon;
}

// Extensao do bloco que contem a linha `i`: anda para tras e para a frente
// enquanto o addon for o mesmo. Devolve [ini, fim] inclusive.
static void blocoDe(int i, int *ini, int *fim) {
  const char *addon = grupoDe(i);
  int a = i, b = i;
  for (; a > 0 && !strcmp(grupoDe(a - 1), addon); a--) {}
  for (; b < nLinhas - 1 && !strcmp(grupoDe(b + 1), addon); b++) {}
  *ini = a; *fim = b;
}

// Move o BLOCO inteiro de um addon para cima ou para baixo, trocando com o
// bloco vizinho inteiro (que pode ter varias linhas). Devolve o novo indice
// da linha `i` dentro do bloco, ou `i` se nao deu para mover.
//
// BLOCO FANTASMA NAO VALE TROCA. Um bloco todo fora da home (addon que saiu,
// catalogo ainda nao montado) trocado com um bloco vivo mudava a folha sem
// mudar a home — o mesmo defeito de fil_mover, uma camada acima. Um bloco
// vivo pula quantos blocos fantasmas estiverem no caminho ate o proximo vivo;
// um bloco fantasma troca com o vizinho direto, vivo ou nao — a ordem dele
// so vale entre os fantasmas.
int fil_mover_grupo(int i, int direcao) {
  int ret = i;
  pthread_mutex_lock(&trava);
  garantir();
  if (i >= 0 && i < nLinhas) {
    int ini, fim, vIni, vFim, b, q, meuVivo = 0;
    blocoDe(i, &ini, &fim);
    // Mesma regra de fil_mover: bloco "vivo" e bloco com alguma linha LIGADA.
    for (q = ini; q <= fim; q++) if (!linhas[q].oculta) { meuVivo = 1; break; }
    if (direcao > 0) {
      b = fim + 1;
      if (b >= nLinhas) goto sair;
      blocoDe(b, &vIni, &vFim);
      while (meuVivo) {
        int vivo = 0;
        for (q = vIni; q <= vFim; q++) if (!linhas[q].oculta) { vivo = 1; break; }
        if (vivo) break;
        b = vFim + 1;
        if (b >= nLinhas) goto sair;
        blocoDe(b, &vIni, &vFim);
      }
      // Rotaciona [eu][o que passou por cima][vizinho] -> [meio][vizinho][eu].
      { int tamMeu = fim - ini + 1, tamMeio = vFim - fim;
        static Linha tmp[FIL_MAX];
        memcpy(tmp, linhas + ini, sizeof(Linha) * (size_t)tamMeu);
        memmove(linhas + ini, linhas + fim + 1, sizeof(Linha) * (size_t)tamMeio);
        memcpy(linhas + ini + tamMeio, tmp, sizeof(Linha) * (size_t)tamMeu);
        if (!arrasteAtivo) { ordemLocal = 1; gravar(); }
        ret = ini + tamMeio + (i - ini); }
    } else {
      b = ini - 1;
      if (b < 0) goto sair;
      blocoDe(b, &vIni, &vFim);
      while (meuVivo) {
        int vivo = 0;
        for (q = vIni; q <= vFim; q++) if (!linhas[q].oculta) { vivo = 1; break; }
        if (vivo) break;
        b = vIni - 1;
        if (b < 0) goto sair;
        blocoDe(b, &vIni, &vFim);
      }
      // Rotaciona [vizinho][o que passei por baixo][eu] -> [eu][vizinho][meio].
      { int tamMeu = fim - ini + 1, tamMeio = ini - vIni;
        static Linha tmp[FIL_MAX];
        memcpy(tmp, linhas + ini, sizeof(Linha) * (size_t)tamMeu);
        memmove(linhas + vIni + tamMeu, linhas + vIni,
                sizeof(Linha) * (size_t)tamMeio);
        memcpy(linhas + vIni, tmp, sizeof(Linha) * (size_t)tamMeu);
        if (!arrasteAtivo) { ordemLocal = 1; gravar(); }
        ret = vIni + (i - ini); }
    }
  }
sair:
  pthread_mutex_unlock(&trava);
  return ret;
}

// ------------------------------------------------------------------ consulta

int fil_oculta(const char *chave) {
  int i, v = 0;
  if (!chave || !chave[0]) return 0;
  pthread_mutex_lock(&trava);
  garantir();
  i = achar(chave);
  // So a escolha da pessoa desliga: sugestao (OC_SUGESTAO) nao e "nao quero",
  // e a ordem da conta ainda pode pedir o catalogo.
  if (i >= 0) v = linhas[i].oculta == OC_PESSOA || linhas[i].oculta == OC_COLECAO || linhas[i].ocultaConta;
  pthread_mutex_unlock(&trava);
  return v;
}

int fil_tipo(const char *chave) {
  int i, v = FIL_TIPO_AUTO;
  if (!chave || !chave[0]) return FIL_TIPO_AUTO;
  pthread_mutex_lock(&trava);
  garantir();
  i = achar(chave);
  if (i >= 0) v = previaDaFileira(chave) ? previaEstilo.tipo : linhas[i].tipo;
  pthread_mutex_unlock(&trava);
  return v;
}

// O Tamanho da fileira vezes o fator da forma. Com teto no fator do maior 4:3:
// "Grande" (1,2) sobre o 4:3 grande daria 972x729, e a fileira sozinha passaria
// de dois tercos da tela — o maior ja e o do tamanho pedido.
static float escalaCom(int tam, int t) {
  float f = fil_tipo_fator(t), v = fil_tam_escala(tam) * f;
  if (f > 1.0f && v > FATOR_4_3_G) v = FATOR_4_3_G;
  return v;
}
float fil_escala(const char *chave) {
  int i;
  float v = 1.0f;
  if (!chave || !chave[0]) return 1.0f;
  pthread_mutex_lock(&trava);
  garantir();
  i = achar(chave);
  if (i >= 0) v = previaDaFileira(chave) ? escalaCom(previaEstilo.tamanho, previaEstilo.tipo)
                                        : escalaCom(linhas[i].tam, linhas[i].tipo);
  pthread_mutex_unlock(&trava);
  return v;
}
float fil_escala_tipo(const char *chave, int t) {
  int i, tam = FIL_TAM_PADRAO;
  if (chave && chave[0]) {
    pthread_mutex_lock(&trava);
    garantir();
    i = achar(chave);
    if (i >= 0) tam = previaDaFileira(chave) ? previaEstilo.tamanho : linhas[i].tam;
    pthread_mutex_unlock(&trava);
  }
  return escalaCom(tam, t);
}

unsigned fil_revisao(void) {
  unsigned v;
  pthread_mutex_lock(&trava);
  garantir();
  v = revisao;
  pthread_mutex_unlock(&trava);
  return v;
}

int fil_tem_ordem(void) {
  int v;
  pthread_mutex_lock(&trava);
  garantir();
  v = ordemLocal && nLinhas > 0;
  pthread_mutex_unlock(&trava);
  return v;
}

int fil_unir(const char *const *chaves, int n, int *saida, int max) {
  int q = 0, i, j;
  char usado[FIL_MAX * 8];
  if (!chaves || !saida || n < 1) return 0;
  if (n > (int)sizeof usado) n = (int)sizeof usado;
  pthread_mutex_lock(&trava);
  garantir();
  memset(usado, 0, (size_t)n);
  if (ordemLocal) {
    for (i = 0; i < nLinhas; i++)
      for (j = 0; j < n && q < max; j++)
        if (!usado[j] && chaves[j] && !strcmp(chaves[j], linhas[i].chave)) {
          saida[q++] = j; usado[j] = 1; break;
        }
  }
  // O QUE A ESCOLHA LOCAL NAO CONHECE NAO SE PERDE: vai para o fim, na ordem em
  // que ja estava (que e a da conta, aplicada antes deste ponto). Mesma regra e
  // mesmo motivo de catordem_unir — sem este laco, catalogo instalado depois de
  // a ordem local ter sido gravada sumiria da home.
  for (j = 0; j < n && q < max; j++) if (!usado[j]) saida[q++] = j;
  pthread_mutex_unlock(&trava);
  return q;
}

void fil_recarregar(void) {
  pthread_mutex_lock(&trava);
  arrasteCancelarTravado();
  // The cloud row snapshot omits this device's row/memory budget.
  nLinhas = 0; ordemLocal = 0; limiteOrigem = 0;
  memset(linhas, 0, sizeof linhas);
  registroSujo = 0;
  carregar(); publicarOrdem(); revisao++;
  pthread_mutex_unlock(&trava);
}

void fil_esquecer(void) {
  pthread_mutex_lock(&trava);
  arrasteCancelarTravado();
  passadaGeracao++;   // #392: fotos de antes do logout nao valem
  esquecerAddonsConta();
  nLinhas = 0;
  ordemLocal = 0;
  donoAuto[0] = 0;
  limite = FIL_LIMITE_PADRAO;
  limiteOrigem = 0;
  carregado = 1;   // nao reler o arquivo de quem saiu
  migrado197 = 1;  // lista vazia: nada a limpar
  memset(linhas, 0, sizeof linhas);
  publicarOrdem();
  gravar();
  registroSujo = 0;  // just written; nothing pending for a later switch to flush
  pthread_mutex_unlock(&trava);
}

#ifdef FIL_TESTE
// Costura de teste: esquecer() NAO pode reler o arquivo (apagou o de quem
// saiu), mas o teste da tabela cheia precisa de linhas "mortas" de verdade —
// carregadas do disco, com vista=0, que e o que o resgate procura.
void fil_teste_recarregar(void) { carregado = 0; atomic_store(&semOrdem, 0); }
// Zera a marca de "vista nesta sessao" de UMA linha. O despejo da tabela cheia
// so pode tirar quem nao foi vista, e num teste todas acabam de ser
// registradas — sem esta costura nao da para exercitar o caminho que o defeito
// da C9 percorreu (linhas antigas, lidas do disco, com vista=0).
void fil_teste_esquecer_vista(int i) {
  if (i >= 0 && i < nLinhas) linhas[i].vista = 0;
}
// Indice da linha de uma chave: com a mexida no resumo da tabela as linhas se
// reordenam, e quem testa a mudanca do addon precisa da linha MARCADA, nao
// de uma posicao fixa.
int fil_teste_achar(const char *chave) {
  int i;
  for (i = 0; i < nLinhas; i++) if (chave && !strcmp(linhas[i].chave, chave)) return i;
  return -1;
}
#endif

// ORDENA A LISTA POR ADDON: primeiro as fixas do app, depois colecoes, depois
// os catalogos agrupados pelo nome do addon. Dentro de cada addon a ordem
// relativa se preserva — a funcao e um sort estavel.
//
// A pessoa chama isto quando a lista esta misturada e ela quer ver "o que e do
// Xperience junto". Como muda a ordem, `ordemLocal` vira 1 — a ordenacao e a
// escolha dela, nao um efeito colateral.
void fil_ordenar_por_addon(void) {
  static Linha novo[FIL_MAX];
  int i, k = 0;
  pthread_mutex_lock(&trava);
  arrasteCancelarTravado();
  if (!garantir()) { pthread_mutex_unlock(&trava); return; }
  // Passo 1: app e colecao primeiro, na ordem em que ja estao.
  for (i = 0; i < nLinhas; i++)
    if (fil_origem_de(linhas[i].chave) != FIL_ORIGEM_CATALOGO)
      novo[k++] = linhas[i];
  // Passo 2: catalogos agrupados por addon, na ordem de primeira aparicao.
  { char vistos[FIL_MAX][48]; int nV = 0;
    for (i = 0; i < nLinhas; i++) {
      const char *a = linhas[i].addon;
      int j;
      if (fil_origem_de(linhas[i].chave) != FIL_ORIGEM_CATALOGO) continue;
      for (j = 0; j < nV; j++) if (!strcmp(vistos[j], a)) break;
      if (j < nV) continue;   // addon ja teve a vez
      if (nV < FIL_MAX) snprintf(vistos[nV], 48, "%s", a);
      nV++;
      for (j = i; j < nLinhas; j++)
        if (fil_origem_de(linhas[j].chave) == FIL_ORIGEM_CATALOGO &&
            !strcmp(linhas[j].addon, a))
          novo[k++] = linhas[j];
    }
  }
  memcpy(linhas, novo, sizeof(Linha) * (size_t)k);
  nLinhas = k;
  ordemLocal = 1;
  gravar();
  pthread_mutex_unlock(&trava);
}

// LIMPEZA UNICA DO #197, para quem ja tem o arquivo estragado pelos dois
// defeitos que b98ae90 fechou: (a) a rajada da seta no limite escondeu as
// fileiras que a pessoa tinha e (b) catalogos fora da cota entraram LIGADOS e
// tomaram as vagas (as fileiras de ator do Xperience do relator).
//
// O ARQUIVO NAO GUARDA O PORQUE DE UMA LINHA ESTAR OCULTA OU LIGADA: escondida
// pela rajada e escondida pela pessoa sao o mesmo "1"; ligada pelo registro
// automatico e adicionada pela pessoa sao o mesmo "0". Entao a regra nao
// adivinha linha a linha — ela so age quando o arquivo tem o PADRAO do defeito,
// e usa como prova de escolha a unica coisa que a pessoa disse fora deste
// arquivo: a ordem de catalogos DA CONTA (`contaLigadas`, as chaves que a conta
// tem na ordem e nao desligou).
//
//   padrao: tabela grande (>= 256 linhas: so addon com centenas de catalogos
//           produz o registro em massa), ocultas >= 2 x limite, pelo menos uma
//           oculta que a conta tem ligada E pelo menos um intruso.
//   (a)     oculta pela pessoa, sem fila, catalogo, LIGADO NA CONTA -> volta a
//           ligar, no lugar em que estava (a rajada nao movia ninguem).
//   (b)     intruso: ligado, catalogo, sem fila, forma e tamanho padrao, que a
//           conta NAO tem na ordem, de um addon com >= 100 linhas na tabela ->
//           vira sugestao (aba "Fora da Home", um OK o traz de volta).
//
// Fora do padrao nao mexe em nada. Com ou sem limpeza, grava a marca e nao
// roda de novo neste perfil. Devolve quantas linhas mudaram.
#define MIGRA_MIN_LINHAS 256
#define MIGRA_MIN_ADDON  100
static int naLista(const char *chave, const char *const *l, int n) {
  int k;
  for (k = 0; k < n; k++) if (l[k] && !strcmp(l[k], chave)) return 1;
  return 0;
}
static int linhasDoPrefixo(const char *chave) {
  const char *u = strchr(chave, '_');
  size_t t = u ? (size_t)(u - chave) : strlen(chave);
  int i, c = 0;
  for (i = 0; i < nLinhas; i++)
    if (!strncmp(linhas[i].chave, chave, t) && linhas[i].chave[t] == '_') c++;
  return c;
}
static int intruso(int i, const char *const *conta, int n) {
  const Linha *l = &linhas[i];
  return !l->oculta && !l->fila && l->tipo == FIL_TIPO_AUTO &&
         l->tam == FIL_TAM_PADRAO &&
         fil_origem_de(l->chave) == FIL_ORIGEM_CATALOGO &&
         !naLista(l->chave, conta, n) && linhasDoPrefixo(l->chave) >= MIGRA_MIN_ADDON;
}
static int restauravel(int i, const char *const *conta, int n) {
  const Linha *l = &linhas[i];
  return l->oculta == OC_PESSOA && !l->fila &&
         fil_origem_de(l->chave) == FIL_ORIGEM_CATALOGO && naLista(l->chave, conta, n);
}
int fil_migrar_197(const char *const *contaLigadas, int n) {
  int i, ocultas = 0, volta = 0, saem = 0, feito = 0;
  pthread_mutex_lock(&trava);
  if (!garantir()) { pthread_mutex_unlock(&trava); return 0; }
  if (migrado197) { pthread_mutex_unlock(&trava); return 0; }
  for (i = 0; i < nLinhas; i++) {
    if (linhas[i].oculta) ocultas++;
    if (restauravel(i, contaLigadas, n)) volta++;
    else if (intruso(i, contaLigadas, n)) saem++;
  }
  if (nLinhas >= MIGRA_MIN_LINHAS && ocultas >= 2 * limite && volta > 0 && saem > 0) {
    for (i = 0; i < nLinhas; i++) {
      if (restauravel(i, contaLigadas, n)) { linhas[i].oculta = 0; feito++; }
      else if (intruso(i, contaLigadas, n)) { linhas[i].oculta = OC_SUGESTAO; feito++; }
    }
    printf("[fileiras] limpeza #197: %d fileira(s) da conta voltaram para a home, "
           "%d catalogo(s) fora da cota foram para Fora da Home (%d linhas, %d ocultas, limite %d)\n",
           volta, saem, nLinhas, ocultas, limite);
  } else {
    printf("[fileiras] limpeza #197: arquivo sem o padrao do defeito, nada mudou "
           "(%d linhas, %d ocultas, limite %d, %d da conta ocultas, %d intrusos)\n",
           nLinhas, ocultas, limite, volta, saem);
  }
  fflush(stdout);
  migrado197 = 1;
  gravar();
  pthread_mutex_unlock(&trava);
  return feito;
}
