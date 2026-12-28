// Roteiro do Fluxo 00. Os números são calculados após filtrar os recursos da
// TV e do perfil. As strings inteiras chegam a i18n antes da quebra de linha.
enum {
  JUNTOS, MULTIVIEW, DIARIO, CONQUISTAS, BIBLIOTECA, COLECOES, PERFIS, AJUSTES,
  AIO, SERVIDOR, EPISODIO, LEGENDAS, TRAILER, PROTETOR, TOTAL_TEMAS
};

typedef struct {
  const char *nome, *icone, *onde, *resumo;
  const char *passos[4];
} Tema;
static const Tema temas[TOTAL_TEMAS] = {
  [JUNTOS] = {"Assistir Juntos", "aj_users", "Página do título",
    "Crie uma sala privada e convide os amigos.",
    {"Criar sala", "Convidar", "Marcar como pronto", "Recomeçar"}},
  [MULTIVIEW] = {"Multiview", "aj_layout-grid", "Guia de TV",
    "Escolha qual canal fica ao vivo.",
    {"Ver quatro canais", "Trocar de canal", "Recomeçar"}},
  [DIARIO] = {"Diário", "aj_book-open", "Perfil",
    "Reveja as sessões do seu perfil.",
    {"Ver detalhes", "Histórico", "Recomeçar"}},
  [CONQUISTAS] = {"Conquistas", "aj_trophy", "Perfil",
    "Veja o que falta para fechar uma saga.",
    {"Ver a jornada", "Próximo filme", "Recomeçar"}},
  [BIBLIOTECA] = {"Biblioteca", "aj_library", "Menu principal",
    "Escolha entre cartazes e uma lista compacta.",
    {"Lista compacta", "Cartazes"}},
  [COLECOES] = {"Coleções", "aj_layers", "Biblioteca",
    "Filtre os títulos da coleção por gênero.",
    {"Ficção científica", "Limpar filtro"}},
  [PERFIS] = {"Perfis", "aj_user-round", "Perfil",
    "Cada perfil tem estatísticas próprias e o PIN continua valendo mesmo depois de um perfil ser apagado.",
    {"Trocar de perfil", "Recomeçar"}},
  [AJUSTES] = {"Ajustes", "aj_sliders-horizontal", "Menu principal",
    "Abra uma opção e veja a próxima coluna.",
    {"Reprodução", "Recomeçar"}},
  [AIO] = {"AIOStreams", "aj_puzzle", "Fontes e addons",
    "Configure o AIOStreams pelo celular.",
    {"Catálogos", "Visão geral"}},
  [SERVIDOR] = {"Jellyfin e Emby", "aj_server", "Biblioteca",
    "Biblioteca completa do servidor no app, com as legendas hospedadas nele.",
    {"Legendas", "Recomeçar"}},
  [EPISODIO] = {"Próximo episódio", "aj_skip-forward", "Reprodução",
    "O próximo episódio continua no mesmo anime.",
    {"Próximo episódio", "Recomeçar"}},
  [LEGENDAS] = {"Legendas", "aj_captions", "Reprodução",
    "A última faixa fica disponível mesmo com arquivos repetidos.",
    {"Última faixa", "Recomeçar"}},
  [TRAILER] = {"Trailer no idioma", "aj_circle-play", "Página do título",
    "O trailer do YouTube abre no idioma do app também na Samsung .tpk, pelo app do YouTube (#650, #687).",
    {"Ver trailer", "Recomeçar"}},
  [PROTETOR] = {"Protetor de tela", "aj_tv-minimal-play", "Reprodução",
    "O pedido de protetor de tela da TV é respondido durante o filme: ele não dispara no meio da sessão (LG webOS) (#706).",
    {"Reproduzir", "Recomeçar"}}
};

static const char *const secoes[] = {"Destaques", "Mais novidades", "Correções"};
typedef struct {
  int tema;
  const char *titulo, *chamada, *legenda;
} Capitulo;
static const Capitulo capitulos[] = {
  {JUNTOS, "Assistir Juntos", "Hoje tem sessão com os amigos.",
   "Na página do título, abra uma sala e convide os amigos. Escolham a fonte e marquem Pronto."},
  {MULTIVIEW, "Multiview", "De olho na rodada.",
   "O canal principal passa ao vivo. Os outros exibem prévias. Selecione um para trocar."},
  {DIARIO, "Diário", "Seu mês de cinema.",
   "Reveja o que assistiu e quanto tempo passou em cada título. Cada perfil tem seu próprio diário."},
  {CONQUISTAS, "Conquistas", "Até onde vai sua jornada?",
   "Veja o que falta para completar uma saga. Ganhe medalhas e reveja seus marcos no perfil."},
  {BIBLIOTECA, "Biblioteca e coleções", "Seu acervo, do seu jeito.",
   "Jellyfin e Emby agora trazem os títulos e as legendas do servidor para a TV."},
  {AJUSTES, "Ajustes e AIOStreams", "O foco vai com você.",
   "Abra uma opção e veja a próxima coluna. No AIOStreams, configure pelo celular."}
};
static const char *const esportes[] = {"Futebol", "Automobilismo", "Basquete", "Tênis"};
static const char *const linhasAjustes[] = {
  "Reprodução", "Idiomas e legendas", "Fontes e addons", "Conta e serviços", "Sobre e ajuda"
};
static const char *const linhasFontes[] = {
  "Configurar AIOStreams", "Gerenciar add-ons",
#if !defined(NV_TPK40) && !defined(__EMSCRIPTEN__)
  "Plugins",
#endif
  "Jellyfin", "Emby"
};
static const char *const linhasAio[] = {"Estado", "Serviços", "Catálogos"};

#define N21_TITULO "Novidades do Nuvio 2.1"
#define N21_CHAMADA "Uma sala para todos. Um diário só seu."
#define N21_CORPO "Assista agora ou escolha um capítulo. Para rever, abra Sobre e ajuda nos Ajustes."
#define N21_MANUAL "Avance com OK, no seu ritmo. Para rever, abra Sobre e ajuda nos Ajustes."
#define N21_VER "Ver apresentação"
#define N21_SEM "Ver sem movimento"
#define N21_ESCOLHER "Por capítulo"
#define N21_ABRIR "Ver capítulo"
#define N21_CAPS "Escolha um capítulo"
#define N21_TEMAS "Explore por tema"
#define N21_TODOS "Todas as novidades"
#define N21_EXEMPLO "Experimentar"
#define N21_NOTA "Demonstração   ·   Nenhuma alteração na sua conta"
#define N21_RETORNO "Retomar o filme"
#define N21_FIM "Fim da apresentação"
#define N21_SAUDACAO "Boa sessão."
#define N21_NOME "Boa sessão,"
#define N21_REVER "Rever"
#define N21_NOVO "O que há de novo"
#define N21_REVER_TEXTO "Reveja as novidades em Ajustes, na seção Sobre e ajuda."
#define N21_CATALOGO "Seu pôster personalizado também aparece nas fileiras e na capa da coleção."
#define N21_AMIGOS "Convide os amigos e dê o play quando todos estiverem prontos."
#define N21_RODADA "Acompanhe a rodada sem perder o jogo principal."
#define N21_DIARIO "Diário e Conquistas"
#define N21_SAGA "Relembre suas sessões e descubra o que falta em cada saga."
#define N21_SALA "Uma sala privada para assistir em companhia."
#define N21_PREVIAS "Um canal ao vivo e as outras prévias."
#define N21_CAPAS "As capas das suas histórias."
#define N21_MES "O seu mês de cinema e as suas jornadas."
#define N21_ANA "Ana entrou na sala"
#define N21_PRONTOS "Tudo pronto. É só dar play."
#define N21_MEDALHA "Medalha de saga"
#define N21_OURO "Nível ouro"
#define N21_DEMO "O Senhor dos Anéis"
#define N21_ULTIMO "O Retorno do Rei"
#define N21_DICA "OK para pausar   ·   Setas para mudar de capítulo   ·   Voltar para sair"
#define N21_SEM_MOVIMENTO "Sem movimento"
#define N21_NOVIDADES "Novidades da 2.1"
#define N21_PRONTA "Pronta"
#define N21_ANFITRIAO "Anfitrião"
#define N21_DUAS "2 pessoas"
#define N21_FILMES "2 de 3 filmes"
#define N21_TOCANDO "Filme em reprodução"
#define N21_ESTREIA "Conheça o Nuvio 2.1"
#define N21_PRIMEIRA "Sua primeira sessão começa aqui."
