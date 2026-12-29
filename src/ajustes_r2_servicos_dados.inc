// AJUSTES · RODADA 2: O CONTEUDO DAS PAGINAS DE SERVICO (pranchas rCFcd, b3QaFg, UzC28...).
// Cada item aponta para uma opcao de verdade: o estado escrito e o dela, e OK faz o que a
// linha dela faz. Uma opcao que nao existe nesta TV nao ocupa lugar.
enum { PS_CARTAO = 1, PS_CAMPO, PS_LINHA, PS_FUNC, PS_BOTAO, PS_SUB, PS_PASSO, PS_NOTA, PS_DICA, PS_EX, PS_VIT, PS_FOTO, PS_PERFIL, PS_SYNC, PS_VOTOS };
enum { PS_AJ_DEBRID = -10, PS_AJ_SRV = -11, PS_AJ_IPTV = -12, PS_AJ_TRAKT = -13, PS_AJ_CEL = -14, PS_PADRAO = -15 };
typedef struct { unsigned char t; short op, op2; const char *a, *b, *ic, *bt; unsigned cor; } PsItem;
#define PS_IT_N 34
typedef struct { const char *peca, *tit, *res; short chave; const char *mais; PsItem it[PS_IT_N]; } PsPagina;
static const PsPagina PS_PAGINAS[] = {
  { "debrid", "Seus serviços de Debrid", "Eles baixam por você e entregam o vídeo pronto, sem travar. Conecte os que você assina.", AJ_DEBRID_LIGADO, NULL, {
    { PS_CARTAO, AJ_DEBRID_RD, -1, "Real-Debrid", "real-debrid.com", "realdebrid", "Conectar", NV_C_AJ_MARCA_REALDEBRID },
    { PS_CARTAO, AJ_DEBRID_TB, -1, "TorBox", "torbox.app", "torbox", "Conectar", NV_C_AJ_MARCA_TORBOX },
    { PS_CARTAO, AJ_DEBRID_PM, -1, "Premiumize", "premiumize.me", "premiumize", "Conectar", NV_C_AJ_MARCA_PREMIUMIZE },
    { PS_CARTAO, AJ_DEBRID_AD, -1, "AllDebrid", "alldebrid.com", NULL, "Conectar", NV_C_AJ_MARCA_ALLDEBRID },
    { PS_PASSO, -1, -1, "Assine no site", "O Nuvio não vende nem recebe nada por isso." },
    { PS_PASSO, -1, -1, "Conecte pelo QR ou digite a chave", "Ela fica guardada nesta TV." },
    { PS_PASSO, -1, -1, "O Nuvio confere", "Você vê na hora se a conta está ativa." },
    { PS_LINHA, AJ_PROVEDORES_ESCOPO, -1, "Onde valem as chaves", NULL, "aj_users" },
    { PS_LINHA, PS_AJ_DEBRID, -1, "O que é debrid?", "E como saber se vale a pena para você", "aj_life-buoy" } } },
  { "servidores", "Sua coleção de filmes, aqui na TV", "Ligue o servidor da sua casa. Os seus arquivos entram na Biblioteca e aparecem primeiro na lista de fontes.", AJ_JF_LIGADO, NULL, {
    { PS_CARTAO, AJ_PX_ENTRAR, AJ_PX_SAIR, "Plex", "Você confirma no celular com um código. Não digita nada na TV.", "plex", "Conectar", NV_C_AJ_MARCA_PLEX },
    { PS_CARTAO, AJ_JF_ENTRAR, AJ_JF_SAIR, "Jellyfin", "Entre pelo Quick Connect ou com usuário e senha.", "jellyfin", "Conectar", NV_C_AJ_MARCA_JELLYFIN },
    { PS_CARTAO, AJ_EM_ENTRAR, AJ_EM_SAIR, "Emby", "Entre pelo Emby Connect ou com usuário e senha.", "emby", "Conectar", NV_C_AJ_MARCA_EMBY },
    { PS_PASSO, -1, -1, "Escolha o serviço", "O mesmo que já roda no seu computador ou NAS." },
    { PS_PASSO, -1, -1, "Entre na sua conta", "O acesso fica só nesta TV e neste perfil." },
    { PS_PASSO, -1, -1, "Escolha as bibliotecas", "Só o que você marcar aparece no Nuvio." },
    { PS_LINHA, AJ_SRV_GUIADO, -1, "Procurar na rede", "A TV acha o servidor e mostra o passo a passo", "aj_radar" },
    { PS_LINHA, PS_AJ_SRV, -1, "Não sabe qual é o seu?", "O que é, onde achar o endereço e o que fazer se não aparecer", "aj_life-buoy" } } },
  { "contatv", "Suas contas de TV ao vivo", "O Guia junta os canais de todas as contas ligadas neste perfil.", -1, NULL, {
    { PS_SUB, -1, -1, "Conta escolhida" },
    { PS_FUNC, AJ_IPTV_CONTA, -1 }, { PS_FUNC, AJ_IPTV_ATIVA, -1 }, { PS_FUNC, AJ_IPTV_NOME, -1 }, { PS_FUNC, AJ_IPTV_ORDEM, -1 }, { PS_FUNC, AJ_IPTV_REMOVER, -1 },
    { PS_SUB, -1, -1, "Adicionar outra conta" },
    { PS_CARTAO, AJ_IPTV_ADD_XTREAM, -1, "Xtream", "O provedor mandou servidor, usuário e senha.", "aj_radio-tower", "Adicionar", NV_C_AJ_MARCA_XTREAM },
    { PS_CARTAO, AJ_IPTV_ADD_STALKER, -1, "Stalker", "O provedor mandou um portal e cadastrou um endereço MAC.", "aj_satellite-dish", "Adicionar", NV_C_AJ_MARCA_STALKER },
    { PS_CARTAO, AJ_IPTV_ADD_M3U, -1, "Lista M3U", "Você tem um link que termina em .m3u ou .m3u8.", "aj_list-music", "Adicionar", NV_C_AJ_MARCA_M3U },
    { PS_LINHA, PS_AJ_IPTV, -1, "Não sabe qual é a sua?", "Compare a mensagem do provedor com três exemplos", "aj_life-buoy" } } },
  { "xtream", "Conta Xtream", "Três dados que vieram do seu provedor.", -1, NULL, {
    { PS_CAMPO, AJ_XTREAM_SERVIDOR, -1, "Servidor", NULL, "aj_link" }, { PS_CAMPO, AJ_XTREAM_USUARIO, -1, "Usuário", NULL, "aj_user" }, { PS_CAMPO, AJ_XTREAM_SENHA, -1, "Senha", NULL, "aj_key-round" }, { PS_CAMPO, AJ_XTREAM_CONEXOES, -1, "Limite de conexões", NULL, "aj_network" },
    { PS_BOTAO, AJ_IPTV_ADD_XTREAM, -1, "Adicionar conta", NULL, "aj_plus" }, { PS_BOTAO, AJ_XTREAM_LIMPAR, -1, "Remover conta", NULL, "aj_trash-2" },
    { PS_NOTA, -1, -1, "A senha fica só nesta TV e nunca aparece na tela.", NULL, "aj_shield-check" },
    { PS_EX, -1, -1, "Servidor", "meu-servidor.tv:8080" }, { PS_EX, -1, -1, "Usuário", "marina.sala" }, { PS_EX, -1, -1, "Senha", "••••••••" },
    { PS_DICA, -1, -1, "Escreva o servidor como veio, sem espaço no começo nem no fim.", NULL, "aj_link" },
    { PS_DICA, -1, -1, "Se um canal cai quando você abre outro, troque o limite para uma conexão.", NULL, "aj_tv" } } },
  { "stalker", "Portal Stalker", "O endereço do portal e o MAC que o provedor cadastrou.", -1, NULL, {
    { PS_CAMPO, AJ_STALKER_PORTAL, -1, "Portal", NULL, "aj_link" }, { PS_CAMPO, AJ_STALKER_MAC, -1, "MAC", NULL, "aj_hash" },
    { PS_BOTAO, AJ_IPTV_ADD_STALKER, -1, "Adicionar conta", NULL, "aj_plus" }, { PS_BOTAO, AJ_STALKER_LIMPAR, -1, "Remover conta", NULL, "aj_trash-2" },
    { PS_NOTA, -1, -1, "O MAC vale como senha: fica só nesta TV e aparece escondido.", NULL, "aj_shield-check" },
    { PS_EX, -1, -1, "Portal", "meu-portal.exemplo.tv:8080" }, { PS_EX, -1, -1, "MAC", "00:1A:79:4C:20:B7" },
    { PS_DICA, -1, -1, "O provedor só mandou o portal? Peça a ele o MAC da sua assinatura.", NULL, "aj_message-circle" } } },
  { "m3u", "Lista M3U", "Um link com os canais e, se tiver, outro com a programação.", -1, NULL, {
    { PS_CAMPO, AJ_M3U_URL, -1, "Link da lista", NULL, "aj_link" }, { PS_CAMPO, AJ_M3U_EPG, -1, "Link da programação", NULL, "aj_calendar-days" },
    { PS_BOTAO, AJ_IPTV_ADD_M3U, -1, "Adicionar conta", NULL, "aj_plus" }, { PS_BOTAO, AJ_M3U_LIMPAR, -1, "Remover conta", NULL, "aj_trash-2" },
    { PS_NOTA, -1, -1, "Sem o segundo link, o guia usa a programação indicada na própria lista.", NULL, "aj_calendar-days" },
    { PS_EX, -1, -1, "Lista", "exemplo.tv/canais.m3u" }, { PS_EX, -1, -1, "Guia", "exemplo.tv/guia.xml.gz" },
    { PS_DICA, -1, -1, "Se a lista abre no navegador, mas não aqui, confira se o link não venceu.", NULL, "aj_circle-alert" } } },
  { "posteres", "Cartazes com nota e selo", "Um serviço de fora desenha o cartaz já com nota, 4K e Top 10. Escolha um.", -1, NULL, {
    { PS_FUNC, AJ_POSTER_PROV, -1 },
    { PS_CARTAO, AJ_POSTER_INST, -1, "SpatialPosters", "Pede o endereço e o token do servidor.", "aj_sparkles", "Configurar", NV_C_AJ_MARCA_XTREAM },
    { PS_CARTAO, AJ_POSTER_CHAVE, -1, "RPDB", "Pede a chave do ratingposterdb.com.", "aj_star", "Configurar", NV_C_AJ_MARCA_ALLDEBRID },
    { PS_CARTAO, AJ_POSTER_MODELO, -1, "Seu link", "Um endereço seu, com o código do título.", "aj_link", "Configurar", NV_C_AJ_MARCA_STALKER },
    { PS_LINHA, AJ_FANART_CHAVE, -1, "Fundos do fanart.tv", NULL, "aj_image" }, { PS_LINHA, AJ_POSTER_TESTAR, -1, "Testar com um filme", "Baixa um cartaz e mostra se deu certo", "aj_circle-check" } } },
  { "trakt", "Leve seu histórico com você", "Conecte um serviço e o que você assistir aqui conta lá também.", -1, NULL, {
    { PS_CARTAO, AJ_TRAKT, -1, "Trakt", "Marca o que você viu, traz sua lista e o que os amigos assistem.", "trakt", "Conectar", NV_C_AJ_MARCA_TRAKT },
    { PS_CARTAO, AJ_SIMKL, -1, "Simkl", "Uma alternativa ao Trakt, boa para séries e animes.", "simkl", "Conectar", NV_C_AJ_MARCA_SIMKL },
    { PS_CARTAO, AJ_DISCORD, -1, "Discord", "Mostra no seu perfil o que está tocando, com cartaz e tempo.", "aj_messages-square", "Conectar", NV_C_AJ_MARCA_DISCORD },
    { PS_SUB, -1, -1, "O que vai para onde" },
    { PS_FUNC, AJ_SALVOS_DEST, -1 }, { PS_FUNC, AJ_HIST_CONTA, -1 }, { PS_FUNC, AJ_SOCIAL, -1 }, { PS_FUNC, AJ_DIARIO_NUVEM, -1 },
    { PS_LINHA, PS_AJ_TRAKT, -1, "Trakt ou Simkl?", "Compare os dois e veja o que cada um guarda", "aj_life-buoy" } } },
  { "perfil", NULL, "Para trocar de perfil, volte à tela de perfis.", -1, NULL, {
    { PS_PERFIL, AJ_PERFIL_ATIVO, -1 }, { PS_SYNC, AJ_SYNC, -1 },
    { PS_BOTAO, AJ_SAIR, -1, "Sair da conta", NULL, "aj_log-out" },
    { PS_LINHA, AJ_PERFIL_EDITAR, -1, "Meu perfil público", "Apelido, bio e o que os amigos veem", "aj_globe" }, { PS_LINHA, AJ_AMIGOS_PERFIS, -1, "Perfis desta conta", "Adicione um deles aos seus amigos", "aj_users" },
    { PS_SUB, -1, -1, "Ao abrir o Nuvio" },
    { PS_FUNC, AJ_REMEMBER_PROFILE, -1 }, { PS_FUNC, AJ_LOGIN_CODIGO, -1 },
    { PS_SUB, -1, -1, "Este perfil" },
    { PS_FUNC, AJ_PERFIL_PESQ, -1 }, { PS_FUNC, AJ_PERFIL_INFANTIL, -1 }, { PS_FUNC, AJ_PERFIL_LIVETV, -1 },
    { PS_NOTA, -1, -1, "Sair apaga desta TV a sessão, os add-ons e o progresso guardados. A sua conta continua igual.", NULL, "aj_shield-check" } } },
  { "sessao", "O que a gente vai ver hoje?", "Todo mundo vota pelo celular. A TV abre o primeiro título que agradar a todos.", -1, NULL, {
    { PS_VOTOS, -1, -1 },
    { PS_PASSO, -1, -1, "A TV mostra um código", "Cada pessoa entra pelo celular, sem instalar nada." }, { PS_PASSO, -1, -1, "Todos veem os mesmos títulos", "Cada um diz sim ou não no próprio celular." }, { PS_PASSO, -1, -1, "Deu sim de todo mundo", "O título abre aqui, pronto para tocar." },
    { PS_BOTAO, AJ_SESSAO_SALA, -1, "Criar sala", NULL, "aj_users" } } },
  // Os itens destas vem do estado (psViva, ajustes_r2_lugares.inc).
  { "armazenamento", "", "", -1, NULL, { { PS_NOTA, -1, -1, "" } } }, { "armusos", "", "", -1, NULL, { { PS_NOTA, -1, -1, "" } } }, { "armliberar", "", "", -1, NULL, { { PS_NOTA, -1, -1, "" } } },
  { "tailnet", "", "", -1, NULL, { { PS_NOTA, -1, -1, "" } } },
  { "equipamentos", "", "", -1, NULL, { { PS_NOTA, -1, -1, "" } } },
  { "gravacao", "", "", -1, NULL, { { PS_NOTA, -1, -1, "" } } }, { "gravrede", "", "", -1, NULL, { { PS_NOTA, -1, -1, "" } } }, { "acertar", "", "", -1, NULL, { { PS_NOTA, -1, -1, "" } } }, { "addons", "", "", -1, NULL, { { PS_NOTA, -1, -1, "" } } },
  { "celulares", "Seu celular junto da TV", "", -1, NULL, { { PS_BOTAO, AJ_CEL_CONECTAR, -1, "Conectar celular", NULL, "aj_plus" } } },   // os itens vem de clPagina
  { "servidor", "Servidor da sua conta", "Quase ninguém precisa mexer aqui.", -1, NULL, {
    { PS_CAMPO, AJ_NUVIO_BACKEND_URL, -1, "Endereço em uso", NULL, "aj_server" },
    { PS_BOTAO, PS_PADRAO, -1, "Voltar ao padrão", NULL, "aj_rotate-ccw" },
    { PS_NOTA, -1, -1, "Só aceita https, ou http dentro da sua rede.", NULL, "aj_shield-check" },
    { PS_DICA, -1, -1, "Mude se você mantém o seu próprio servidor Nuvio em casa.", NULL, "aj_house" },
    { PS_DICA, -1, -1, "Quem cuida da sua instalação pediu para trocar.", NULL, "aj_user-round" },
    { PS_DICA, -1, -1, "Com o endereço errado, as recomendações e os serviços da conta param. Voltar ao padrão resolve.", NULL, "aj_triangle-alert" } } },
  { "openseek", "Miniaturas pelo seu servidor", "O OpenSeek lê o vídeo no computador e manda as cenas para a barra de tempo.", -1, NULL, {
    { PS_CAMPO, AJ_OPENSEEK_SERVIDOR, -1, "Endereço", NULL, "aj_link" }, { PS_CAMPO, AJ_OPENSEEK_PAREAR, -1, "Código de pareamento", NULL, "aj_key-round" }, { PS_CAMPO, AJ_OPENSEEK_COMPART, -1, "Biblioteca compartilhada", NULL, "aj_users" },
    { PS_LINHA, AJ_OPENSEEK_ESTADO, -1, "Conferir conexão", NULL, "aj_refresh-cw" }, { PS_NOTA, -1, -1, "Trocar o endereço desfaz o pareamento.", NULL, "aj_shield-check" },
    { PS_DICA, -1, -1, "No computador, abra o OpenSeek e escolha Parear.", NULL, "aj_monitor" }, { PS_DICA, -1, -1, "Digite aqui o código de 8 letras que aparecer.", NULL, "aj_keyboard" } } },
  { "ajuda", "Como podemos ajudar?", "Comece pelo guia. Ele leva você direto ao ajuste certo.", -1, NULL, {
    { PS_LINHA, AJ_GUIA, -1, "Guia de uso", "O que o Nuvio faz, com atalho para cada recurso", "aj_book-open" },
    { PS_CARTAO, AJ_DICASCONTROLE, -1, "Controle", "O que cada tecla faz, em qualquer tela.", "aj_gamepad-2", "Abrir", NV_C_AJ_MARCA_XTREAM },
    { PS_CARTAO, AJ_NOVIDADES20, -1, "Novidades", "O tour do que mudou, com o que vale nesta TV.", "aj_sparkles", "Abrir", NV_C_AJ_MARCA_STALKER },
    { PS_CARTAO, AJ_APOIAR, -1, "Apoiar", "Opcional. Nada muda no app se você não apoiar.", "aj_heart", "Abrir", NV_C_AJ_MARCA_PREMIUMIZE },
    { PS_CARTAO, AJ_AVISO_LEGAL, -1, "Aviso legal", "O que o Nuvio é, e o que ele não oferece.", "aj_scroll-text", "Abrir", NV_C_AJ_MARCA_SIMKL } } },
};
typedef struct { short de; const char *q, *r, *ic; const char *l[4]; } PsDuvida;
static const PsDuvida PS_DUVIDAS[] = {
  { PS_AJ_DEBRID, "O que é debrid?", "Um serviço pago, de outra empresa. Ele baixa o arquivo nos servidores dele e a sua TV toca direto de lá.", "aj_cloud", { "Vale a pena se as suas fontes demoram para começar ou param no meio.", "Não faz diferença se você só usa servidor pessoal ou TV ao vivo.", "Preço e regras são de cada serviço. O Nuvio não recebe nada por isso." } },
  { PS_AJ_DEBRID, "Qual deles escolher?", "Comece pelo que você já assina. No Nuvio, os quatro fazem o mesmo trabalho.", "aj_scale", { "Com mais de um, ligue Trocar provedor se falhar: a TV tenta o próximo sozinha." } },
  { PS_AJ_DEBRID, "Onde acho a chave?", "Na página da sua conta, no site do serviço. É mais fácil abrir pelo celular.", "aj_key-round", { "A chave vale como senha. Não mande para ninguém." } },
  { PS_AJ_DEBRID, "A chave não funciona", "A TV confere a chave quando você salva. Se ela for recusada, veja estes pontos.", "aj_circle-alert", { "Copiou a chave inteira? Sem espaço no começo nem no fim.", "A assinatura está ativa? Com o plano vencido, a chave é recusada.", "Gerou uma chave nova? A antiga para de valer.", "É do serviço certo? Cada cartão aceita só a chave dele." } },
  { PS_AJ_DEBRID, "Onde a chave fica guardada?", "A chave que você digita aqui fica nesta TV. A que já está na sua conta Nuvio chega quando você entra.", "aj_shield-check", { "Na tela só aparecem os últimos caracteres.", "Você decide se vale para todos os perfis ou só para um." } },
  { PS_AJ_SRV, "O que é um servidor pessoal?", "Um programa no seu computador ou NAS. Ele organiza os filmes que você já tem e manda para a TV pela rede da casa.", "aj_server", { "Vale a pena se você guarda filmes e séries em casa.", "Não faz diferença se você só assiste pelos add-ons ou pela TV ao vivo." } },
  { PS_AJ_SRV, "Qual deles devo usar?", "Se algum já roda na sua casa, use esse. Dá para ligar mais de um: tudo aparece junto na Biblioteca.", "aj_scale", { "Plex: o mais simples de ligar. Pede uma conta no Plex.", "Jellyfin: gratuito e de código aberto. Não pede conta fora da sua casa.", "Emby: parecido com o Jellyfin. A conta Emby Connect é opcional." } },
  { PS_AJ_SRV, "Onde acho o endereço?", "Quase nunca precisa. A TV procura sozinha na rede. Se não achar, é o IP do computador ou NAS seguido da porta.", "aj_link", { "Plex: porta 32400.", "Jellyfin e Emby: porta 8096." } },
  { PS_AJ_SRV, "Ele não aparece na TV", "Confira nesta ordem. Quase sempre é um dos dois primeiros.", "aj_wifi-off", { "O computador está ligado, com o programa do servidor aberto?", "Estão na mesma rede? Rede de convidados não enxerga o computador.", "O computador está bloqueando? Libere o servidor no firewall.", "Digite o endereço: funciona mesmo quando a busca não acha." } },
  { PS_AJ_SRV, "Aparece como desligado", "A TV conhece o servidor, mas ele não respondeu agora. Os títulos continuam aparecendo, mas só tocam quando ele voltar.", "aj_wifi-off", { "Ligue o computador ou NAS. Ele pode ter entrado em suspensão.", "Veja se o endereço mudou. Procure na rede outra vez.", "Entre de novo se a TV avisar que o acesso não vale mais." } },
  { PS_AJ_SRV, "O que o Nuvio guarda?", "Só o necessário para voltar ao servidor sem pedir tudo outra vez.", "aj_shield-check", { "Ficam neste perfil o endereço do servidor, a autorização de acesso e as bibliotecas escolhidas.", "A senha e os arquivos de vídeo não ficam guardados.", "Remover o servidor apaga o acesso desta TV." } },
  { PS_AJ_IPTV, "Tem usuário e senha", "É uma conta Xtream. A mensagem do provedor traz servidor, usuário e senha.", "aj_radio-tower", { "Servidor: meu-servidor.tv:8080", "Usuário: marina.sala", "Senha: ••••••••" } },
  { PS_AJ_IPTV, "Fala em portal e MAC", "É um portal Stalker. O provedor cadastra o endereço MAC do seu aparelho.", "aj_satellite-dish", { "Portal: meu-portal.tv:8080", "MAC: 00:1A:79:4C:20:B7" } },
  { PS_AJ_IPTV, "É um link só, com m3u no nome", "É uma lista M3U. Às vezes vem um segundo link, com a programação.", "aj_list-music", { "Lista: exemplo.tv/canais.m3u", "Guia: exemplo.tv/guia.xml.gz" } },
  { PS_AJ_IPTV, "Nenhuma parece", "Pergunte ao provedor se a conta é Xtream, Stalker ou M3U.", "aj_message-circle", { NULL } },
  { PS_AJ_CEL, "Quem pode usar?", "Você escolhe ao conectar. Pode valer só para o seu perfil ou para todos os perfis desta TV.", "aj_users", { "Cada pessoa pode conectar o próprio celular.", "Perfil infantil não conecta celular." } },
  { PS_AJ_CEL, "É seguro?", "Sim. Ninguém entra só com o código: a TV pergunta, e só quem está com o controle permite.", "aj_shield-check", { "Senhas e chaves digitadas no celular chegam cifradas à TV.", "O PIN dos perfis continua só no controle.", "Desconectar corta o acesso na hora." } },
  { PS_AJ_CEL, "Preciso instalar algo?", "Não. É uma página que abre no navegador do celular.", "aj_globe", { "Dá para pôr a página na tela inicial do celular, como um app." } },
  { PS_AJ_CEL, "O celular não conecta", "Confira nesta ordem.", "aj_wifi-off", { "O código venceu? Ele vale poucos minutos. Peça outro.", "A TV e o celular estão com internet? Não precisa ser a mesma rede.", "A câmera não lê o QR? Abra o endereço e digite o código." } },
  { PS_AJ_CEL, "Não recebo o aviso", "O aviso só chega se as notificações do Nuvio estiverem permitidas no celular.", "aj_bell-off", { "Sem elas, deixe a página aberta quando quiser usar." } },
};
