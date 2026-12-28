// Catálogo da Ilha do relógio: todo estado, aviso, pergunta e folha que ela mostra
// hoje, em português, um PNG por item e uma linha no manifesto (catalogo.tsv).
// Os textos são os das chamadas de produção citadas na coluna `fonte`; nomes de
// pessoa, título e números são fixtures. NV_PARTE="i/n" divide o trabalho.
#define main fluxo01_main
#include "fluxo01_ilha_shot.c"
#undef main
#include "diario.h"
#include "diarionuvem.h"
#include "dormiu.h"
#include "faroltexto.h"
#include "idioma.h"
#include "juntosui.h"
#include "modal21.h"

#define N(s) "\x02" s "\x02"   // ênfase, como ilha_forte
#define EP "\xc2\xb7"

static FILE *manifesto;
static int parteI, parteN = 1, seq, gravados;
static char secao[80];

// Cada caso é numerado; só a parte da vez desenha. NV_SO="12,302" refaz só esses.
static int vez(void) {
  const char *so = getenv("NV_SO");
  int n = seq++;
  if (n % parteN != parteI) return 0;
  if (!so || !*so) return 1;
  for (; so; so = strchr(so, ','), so = so ? so + 1 : NULL) if (atoi(so) == n) return 1;
  return 0;
}

static void grava(const char *nome, const char *quando, const char *fonte, int doPlayer) {
  char id[32];
  GfxRect r = {0};
  int n = seq - 1;
  snprintf(id, sizeof id, "c%03d", n);
  for (int i = 0; i < 40; i++) {   // folha com o mesmo número leva sufixo
    char arq[600];
    snprintf(id, sizeof id, i ? "c%03d%c" : "c%03d", n, 'a' + i);
    snprintf(arq, sizeof arq, "%s/%s.png", saida, id);
    FILE *f = fopen(arq, "rb");
    if (!f) break;
    fclose(f);
  }
  if (doPlayer) { if (!plrilha_rect(&r)) r = (GfxRect){1500, 30, 400, 64}; }
  else if (!ilha_rect(&r.x, &r.y, &r.w, &r.h)) r = (GfxRect){1717, 35, 155, 56};
  capturar(id, "catalogo");
  fprintf(manifesto, "%s\t%s\t%s\t%s\t%s\t%.0f\t%.0f\t%.0f\t%.0f\n", id, secao, nome, quando, fonte, r.x, r.y, r.w, r.h);
  fflush(manifesto);
  gravados++;
}

static const char *fundoDaVez(void) {
  const char *const f[] = {clara, azul, escura, nevoa, social, estreia};
  return f[(seq - 1) % 6];
}

typedef struct { int tipo; const char *icone, *texto, *quando, *fonte; } Curto;
static void curtos(const Curto *c, int n) {
  for (int i = 0; i < n; i++) {
    if (!vez()) continue;
    cena(fundoDaVez());
    ilha_avisar("catalogo", c[i].tipo, c[i].icone, i18n(c[i].texto), 9000u, 0);
    assentar();
    grava("", c[i].quando, c[i].fonte, 0);
  }
}
#define CURTOS(v) curtos(v, (int)(sizeof v / sizeof v[0]))

static void rico(const char *nome, const char *quando, const char *fonte, IlhaAvisoEx e) {
  if (!vez()) return;
  cena(fundoDaVez());
  if (!e.chave) e.chave = "catalogo";
  e.ms = 9000u;
  ilha_avisar_ex(&e);
  assentar();
  grava(nome, quando, fonte, 0);
}

// Pílula e, com OK, a folha dela.
static void folhaAberta(const char *nome, const char *quando, const char *fonte) {
  char q[300];
  assentar();
  grava(nome, quando, fonte, 0);
  abrirOk();
  snprintf(q, sizeof q, "A folha, depois do OK na pílula");
  grava(nome, q, fonte, 0);
}
static void folha(const char *nome, const char *quando, const char *fonte, IlhaAvisoEx e, const IlhaModal *m) {
  if (!vez()) return;
  cena(fundoDaVez());
  if (!e.chave) e.chave = "catalogo";
  e.ms = 60000u; e.modal = m; e.abrir = 0;
  ilha_avisar_ex(&e);
  folhaAberta(nome, quando, fonte);
}

static void nada(const void *c) { (void)c; }
static void acao(const char *quando, const char *fonte, IlhaAcao a, int desfaz, int soPilula) {
  if (!vez()) return;
  cena(fundoDaVez());
  assentar();
  if (desfaz) a.desfazer = nada;
  ilhaacao_feita(&a);
  assentar();
  grava(a.frase, quando, fonte, 0);
  if (soPilula) return;
  abrirOk();
  grava(a.frase, desfaz ? "A folha «Feito», com Desfazer" : "A folha «Feito», sem Desfazer", fonte, 0);
}

// ---------------------------------------------------------------- 1. repouso
static void ajustesArquivo(const char *extra) {
  char t[400];
  snprintf(t, sizeof t, "idioma 0\nescalaTextoVersaoLocal 1\nescalaTextoLocal 2\ncollapseSidebar 1\n%s", extra);
  assert(dados_gravar("ajustes.txt", t));
  ajustes_dir(getenv("NUVIO_DADOS"));
}
static void repouso(void) {
  snprintf(secao, sizeof secao, "1 Repouso");
  if (vez()) { cena(clara); assentar(); grava("Hora e rosto", "Sempre, na Home e nas telas que mostram o relógio", "ilha.c", 0); }
  if (vez()) { cena(clara); ilha_relogio_focar(1); assentar(); grava("Em foco", "Ao subir com o controle até o relógio", "ilha.c", 0); }
  if (vez()) { cena(clara); ilha_ponto_enquete(1); assentar(); grava("Ponto de enquete", "Há enquete aberta que a pessoa ainda não respondeu", "enquete.c", 0); ilha_ponto_enquete(0); }
  if (vez()) { ajustesArquivo("relogioPesoLocal 1\n"); extern int ajustes_relogio_negrito(void);
    cena(clara); assentar(); grava(ajustes_relogio_negrito() ? "Números em Negrito" : "FALHOU negrito", "Ajustes › Números do relógio › Negrito (opção nova desta branch)", "ajustes.c", 0);
    ajustesArquivo("relogioPesoLocal 0\n"); assert(!ajustes_relogio_negrito()); }
  if (vez()) { cena(clara); ajustes_definir_vidro(0); assentar(); grava("Material Sólido", "Com o Vidro desligado em Ajustes", "ilha.c", 0); }
  if (vez()) { cena(nevoa); contexto = BIBLIOTECA; assentar(); grava("Na Biblioteca", "Pílula de 60, na linha do cabeçalho", "ilha.c", 0); }
  if (vez()) { cena(nevoa); contexto = AGENDA; assentar(); grava("Na Agenda", "Pílula de 64, na linha do cabeçalho", "ilha.c", 0); }
}

// ---------------------------------------------------------------- 2. em andamento
static void atv(const char *texto, float p, const char *icone, const char *quando, const char *fonte) {
  if (!vez()) return;
  cena(fundoDaVez());
  for (int i = 0; i < 24; i++) {
    if (icone) ilha_atividade_ex(i18n(texto), p, icone); else ilha_atividade(i18n(texto), p);
    passo(84);
  }
  grava("", quando, fonte, 0);
}
static void andamento(void) {
  snprintf(secao, sizeof secao, "2 Em andamento");
  for (int k = 0; k < 2; k++) {
    if (!vez()) continue;
    cena(clara);
    for (int i = 0; i < 52; i++) {
      ilha_atividade_detalhes(i18n("Carregamento da Home"), i18n(k ? "Home carregada" : "Carregando fileiras…"));
      ilha_atividade_carga(&(IlhaAtvCarga){i18n(k ? "Home carregada" : "Carregando fileiras…"), k ? 8000u : 4000u, k ? 6 : 4, 6, 11, 0, !k});
      ilha_atividade(i18n(k ? "Home carregada" : "Carregando fileiras…"), -1.f);
      if (i == 24) { grava("", k ? "As fileiras terminaram de chegar" : "A Home está buscando as fileiras", "app.c:14422", 0);
        ilha_relogio_focar(1); ilha_ok_armar(); ilha_ok_soltar(); ilha_relogio_focar(0); }
      passo(84);
    }
    grava("Carregamento da Home", "A folha, depois do OK durante o carregamento", "app.c:14400", 0);
  }
  atv("Atualizando a lista de canais…", -1, NULL, "O Guia baixa a lista de TV ao vivo", "app.c:14426");
  atv("Sincronizando a Home…", -1, NULL, "A Home ainda sincroniza, antes das fileiras", "app.c:14416");
  atv("Sincronizando a conta…", -1, NULL, "A sincronização passa de um instante", "ilhasinais.c:441");
  atv("Carregando…", -1, NULL, "A página do título busca pessoa ou episódios", "detail.c:2443");
  atv(FT_SONDANDO, -1, "", "O Sense testa o caminho do vídeo", "ilhasinais.c:598");
  atv("Procurando atualização…", -1, "", "Ajustes › Sobre › procurar atualização", "atualizacao.c:1484");
  atv("Baixando a atualização...", .64f, "aj_download", "Atualização baixando com a folha fechada", "atualizacao.c:1458");
  atv("Conferindo o arquivo...", 1.f, "aj_download", "Depois do download", "atualizacao.c:1398");
  atv("Instalando...", 1.f, "aj_download", "Durante a instalação", "atualizacao.c:1399");
  atv("Segure para opções", .55f, NULL, "OK preso num cartaz ou episódio", "ctxlista.c:74");
  atv("Solte para abrir opções", 1.f, NULL, "OK preso até o fim, na página do título", "detail.c:6564");
  atv("Segure OK para revelar", .55f, NULL, "OK preso num episódio com spoiler oculto", "detail.c:6564");
  atv(FT_ACAO_DESLIGAR_HDR_SEMPRE, .55f, NULL, "OK preso na ação de HDR do Sense", "resolver.c:1798");
}

// ---------------------------------------------------------------- 3. cartões
static IlhaCartao cartaoPt(int qual) {
  IlhaCartao c = cartao(qual, 0);
  const char *const t[] = {"Ruptura", "Andor", "Vidas Passadas", "Duna: Parte Dois"};
  const char *const s[] = {
    "Mark e a equipe voltam à Lumon e encontram o andar diferente do que deixaram.",
    "Um ano se passou. Cassian aceita um trabalho perigoso quando a rebelião começa a tomar forma.",
    "Duas pessoas ligadas desde a infância se reencontram por uma semana em Nova York.",
    "Paul Atreides se une a Chani e aos Fremen para vingar a família."};
  const char *const p[] = {"", "", "Leo", "Maya " EP " Assistir Juntos"};
  const char *const e[] = {"Olá, Sra. Cobel", "Um ano depois", "", ""};
  snprintf(c.titulo, sizeof c.titulo, "%s", t[qual]);
  snprintf(c.sinopse, sizeof c.sinopse, "%s", s[qual]);
  snprintf(c.pessoa, sizeof c.pessoa, "%s", p[qual]);
  snprintf(c.epNome, sizeof c.epNome, "%s", e[qual]);
  snprintf(c.quando, sizeof c.quando, "%s", qual == ILHA_ESTREIA ? "hoje" : "");
  return c;
}
static void cartoesPt(void) {
  static const struct { int q; const char *nome, *quando, *fonte; } v[] = {
    {ILHA_VIVO, "Continuar assistindo", "Ao sair de um filme ou episódio pela metade", "ilhacart.c:78"},
    {ILHA_ESTREIA, "Estreia da Agenda", "Saiu episódio de uma série com lembrete", "ilhacart.c"},
    {ILHA_JUNTOS, "Sala do Assistir Juntos", "Você está numa sala e saiu para a Home", "juntosui.c:1136"},
    {ILHA_AMIGO, "Amigo assistindo", "SEM USO: a ilha sabe desenhar, mas nenhum código posta mais este cartão", "ilha.c"},
  };
  snprintf(secao, sizeof secao, "3 Cartões ao lado da hora");
  for (int i = 0; i < 4; i++) {
    if (!vez()) continue;
    const char *const arte[] = {azul, estreia, social, clara};
    cena(arte[v[i].q]);
    IlhaCartao c = cartaoPt(v[i].q);
    ilha_cartao(v[i].q, &c); assentar();
    grava(v[i].nome, v[i].quando, v[i].fonte, 0);
    if (!i) { ilha_relogio_focar(1); assentar(); grava("Continuar assistindo, em foco", "Ao subir com o controle até a pílula", v[i].fonte, 0); }
    abrirOk(); grava(v[i].nome, "A folha, depois do OK na pílula", v[i].fonte, 0);
  }
  if (vez()) {
    cena(azul); IlhaCartao c = cartaoPt(ILHA_VIVO); ilha_cartao(ILHA_VIVO, &c); assentar();
    assert(ilha_minimizar(NULL)); for (int i = 0; i < 4; i++) passo(70);
    grava("Player virando pílula", "Movimento: o vídeo encolhe até a ilha ao sair do player", "ilha_voo.h", 0);
  }
}

// ---------------------------------------------------------------- 4 a 9. avisos de uma linha
static const Curto conexao[] = {
  {ILHA_ERRO, "aj_wifi-off", "Sem internet. Mostrando o que já estava salvo.", "A internet caiu. Fica até voltar", "ilhasinais.c:495"},
  {ILHA_OK, "aj_wifi", "Internet de volta", "A internet voltou", "ilhasinais.c:498"},
  {ILHA_INFO, "aj_smartphone", "Sem rede local. Conecte a TV ao Wi-Fi e aperte OK.", "Conectar o celular sem rede local", "addonguia.c:290"},
  {ILHA_ERRO, "aj_rotate-cw", "Não deu para sincronizar a conta. Tento de novo sozinho.", "A sincronização da conta falhou", "ilhasinais.c:446"},
  {ILHA_LIMITE, "aj_cloud-off", "Servidor da conta Nuvio fora do ar — usando seus addons salvos", "Servidor fora e há addons salvos", "app.c:10961"},
  {ILHA_LIMITE, "aj_cloud-off", "Conta Nuvio fora do ar. Os addons voltam com ela.", "Servidor fora e nada salvo", "app.c:10961"},
  {ILHA_OK, "aj_cloud", "A conta voltou. Addons atualizados.", "O servidor respondeu de novo", "app.c:10970"},
  {ILHA_INFO, "aj_rotate-cw", "Entre na conta Nuvio para sincronizar os addons.", "Sincronizar addons sem conta", "addonsui.c:68"},
  {ILHA_OK, "aj_rotate-cw", "Addons sincronizados: 3 adicionados, 1 removidos", "Sincronizar addons à mão", "ilhasinais.c:431"},
  {ILHA_OK, "aj_rotate-cw", "Addons atualizados com a conta", "Sincronizar à mão, só mudou configuração", "ilhasinais.c:432"},
  {ILHA_OK, "aj_rotate-cw", "Addons já estão em dia", "Sincronizar à mão, nada mudou", "ilhasinais.c:432"},
  {ILHA_ERRO, "aj_rotate-cw", "Não foi possível sincronizar os addons.", "Sincronizar à mão falhou", "ilhasinais.c:428"},
  {ILHA_ERRO, "aj_puzzle", "O addon " N("Comet") " não respondeu", "Um add-on ficou fora do ar", "ilhasinais.c:510"},
  {ILHA_ERRO, NULL, "Não foi possível agora. Tente novamente.", "Ligar ou desligar add-on falhou", "addonsui.c:88"},
  {ILHA_INFO, "aj_rotate-cw", "Testando conexão com o add-on…", "Testar um add-on à mão", "addonsui.c:210"},
  {ILHA_INFO, "aj_rotate-cw", "Saiu da quarentena; tentando novamente.", "Testar um add-on que estava de lado", "addonsui.c:210"},
  {ILHA_ERRO, "aj_triangle-alert", "Seu " N("Real-Debrid") " está sem plano. As fontes dele ficam de fora.", "O debrid recusou por falta de plano", "ilhasinais.c:409"},
  {ILHA_ERRO, "aj_triangle-alert", "Sua conta de debrid expirou — renove o plano em seu provedor", "O plano do debrid venceu", "debrid.c:506"},
  {ILHA_ERRO, "aj_triangle-alert", "Chave de debrid recusada — confira em Ajustes › Fontes e addons › Debrid", "O debrid recusou a chave", "debrid.c:499"},
  {ILHA_INFO, "aj_download", "O Real-Debrid está baixando " N("Ruptura") ". Volte em alguns minutos.", "A fonte escolhida não estava em cache", "ilhasinais.c:418"},
  {ILHA_OK, "aj_link-2", "Trakt reconectado", "O Trakt voltou depois de cair", "ilhasinais.c:395"},
};
static const Curto titulo[] = {
  {ILHA_INFO, "aj_user-round-x", "Esta pessoa não tem página ainda", "OK numa pessoa sem página", "detail.c:2452"},
  {ILHA_ERRO, NULL, "Não foi possível agora. Tente novamente.", "A página da pessoa falhou", "detail.c:2455"},
  {ILHA_INFO, "aj_list-video", "Escolha a temporada e o episódio e aperte OK", "Escolher o episódio dos comentários", "detail.c:2924"},
  {ILHA_INFO, "aj_list-video", "Segure OK em Episódio para escolher a temporada e o episódio", "Dica, uma vez, nos comentários de série", "detail.c:6322"},
  {ILHA_INFO, "aj_scale", "Ruptura (1/2) — escolha outro título", "Comparar com… no menu do cartaz", "ctxmenu.c:393"},
  {ILHA_OK, "aj_rotate-ccw-clock", "Retomada em ~48:00", "Resposta à pergunta do sono: voltar", "dormiuilha.c:168"},
  {ILHA_INFO, "aj_moon", "Certo, sem marca de sono.", "Resposta à pergunta do sono: não dormi", "dormiuilha.c:171"},
  {ILHA_LIMITE, "aj_tv", "Dolby Vision não abriu nesta fonte. Continuando em HDR10.", "O filme recuou de Dolby Vision", "app.c:10748"},
  {ILHA_LIMITE, "aj_tv", "A conexão não acompanhou o Dolby Vision. Continuando em HDR10.", "O filme recuou por falta de rede", "app.c:10748"},
  {ILHA_LIMITE, "aj_tv", "Dolby Vision desligado após 2 quedas. Religue em Ajustes.", "O app caiu duas vezes em Dolby Vision", "video.c:4857"},
  {ILHA_ACENTO, "aj_bell-ring", N("Jornal Nacional") " começa agora no " N("Globo"), "Lembrete do Guia, sem vídeo na tela", "guialembrete.c:549"},
  {ILHA_INFO, "aj_refresh-cw", "Na fila", "Nota ou resenha do diário espera envio", "diarioui.c:593"},
  {ILHA_ERRO, "aj_triangle-alert", "Não foi possível salvar. O valor anterior foi mantido.", "Gravar no diário falhou", "diarioui.c:597"},
  {ILHA_ERRO, "aj_triangle-alert", "Não foi possível apagar", "Apagar do diário falhou", "diarioui.c:597"},
  {ILHA_INFO, "aj_refresh-cw", "Trakt " EP " Na fila", "Nota a caminho do Trakt ou Simkl", "diarioui.c:979"},
  {ILHA_OK, "aj_check", "Trakt " EP " Confirmado", "O Trakt ou Simkl recebeu a nota", "diarioui.c:983"},
  {ILHA_ERRO, "aj_triangle-alert", "Não foi possível confirmar agora.", "O envio da nota não se confirmou", "diarioui.c:985"},
  {ILHA_OK, "aj_shield-check", "Seu diário fica guardado na sua conta.", "Aceitou guardar o diário", "diarionuvem.c:981"},
  {ILHA_OK, "aj_shield", "Cópia da nuvem apagada.", "Apagou o diário da conta", "diarionuvem.c:803"},
  {ILHA_INFO, "aj_link-2", "Ligue o Trakt para escrever e marcar resenhas", "Resenhas sem Trakt ligado", "cinemab.inc:3192"},
  {ILHA_ERRO, NULL, "Não deu para marcar a resenha como útil", "Marcar resenha falhou", "cinemab.inc:3259"},
  {ILHA_OK, "aj_check", "Resenha publicada no Trakt", "Publicou uma resenha", "cinemab.inc:3283"},
  {ILHA_ERRO, NULL, "Não deu para publicar a resenha", "Publicar resenha falhou", "cinemab.inc"},
};
static const Curto social_[] = {
  {ILHA_OK, "aj_user-x", "Pedido recusado", "Recusou um pedido de amizade", "ilhasinais.c:173"},
  {ILHA_ERRO, "aj_circle-alert", "Não deu para enviar o voto. Tente de novo.", "O voto da enquete falhou", "enquete.c:435"},
  {ILHA_ERRO, "aj_circle-alert", "Esta enquete já terminou.", "Votou depois do prazo", "enquete.c:435"},
  {ILHA_ERRO, NULL, "Não foi possível enviar. Tente novamente.", "Recomendar um título falhou", "recenviar.c:634"},
  {ILHA_INFO, "aj_users", "Disponível apenas em perfis adultos.", "Assistir Juntos num perfil infantil", "app.c:1798"},
  {ILHA_INFO, "aj_users", "Ligue a conta Nuvio e o Social para assistir junto", "Assistir Juntos sem conta ou sem Social", "juntosui.c:719"},
  {ILHA_INFO, "aj_users", "Esperando o anfitrião aceitar…", "Pediu para entrar numa sala", "juntosui.c:551"},
  {ILHA_ERRO, "aj_user-x", "O anfitrião não aceitou a entrada", "O pedido foi negado", "juntosui.c:548"},
  {ILHA_INFO, "aj_users", "Sala encerrada " EP " 1h 42min", "A sala acabou", "juntosui.c:558"},
  {ILHA_LIMITE, "aj_layers", "Clipe de aviso detectado " EP " trocando de fonte…", "A fonte abriu o vídeo curto do debrid", "juntosui.c:659"},
  {ILHA_LIMITE, "aj_triangle-alert", "Sua fonte tem duração diferente. Pode desalinhar em cenas.", "Sala: a sua versão tem outra duração", "juntosui.c:672"},
  {ILHA_LIMITE, "aj_triangle-alert", "Sua fonte é uma versão PAL, mais rápida. Pode desalinhar.", "Sala: a sua versão é PAL", "juntosui.c:672"},
  {ILHA_ERRO, "aj_users", "O pedido não foi aceito", "Erro de sala", "juntosui.c:603"},
  {ILHA_ERRO, "aj_users", "A sala já está cheia", "Erro de sala", "juntosui.c:603"},
  {ILHA_ERRO, "aj_users", "Esta sala foi encerrada", "Erro de sala", "juntosui.c:603"},
  {ILHA_ERRO, "aj_users", "Sala não encontrada", "Erro de sala", "juntosui.c:603"},
  {ILHA_ERRO, "aj_users", "Código inválido ou expirado", "Erro de sala", "juntosui.c:603"},
  {ILHA_ERRO, "aj_users", "Você saiu da sala porque a conexão caiu", "Erro de sala", "juntosui.c:603"},
  {ILHA_ERRO, "aj_users", "Não foi possível enviar agora.", "O convite não saiu", "juntosui.c:603"},
  {ILHA_ERRO, "aj_users", "Não foi possível falar com a sala agora", "Erro de sala", "juntosui.c:603"},
};
static const Curto travas[] = {
  {ILHA_OK, "aj_lock", N("Ruptura") " travada com Jake", "Criou uma trava de série", "travaui.c:1270"},
  {ILHA_OK, "aj_lock", "Trava atualizada", "Mudou membros ou modo", "travaui.c:1279"},
  {ILHA_OK, "aj_pause", "Trava pausada", "Pausou a trava", "travaui.c:1398"},
  {ILHA_OK, "aj_play", "Trava retomada", "Retomou a trava", "travaui.c:1398"},
  {ILHA_OK, "aj_log-out", "Você saiu da trava", "Saiu da trava", "travaui.c:1411"},
  {ILHA_OK, "aj_send", "Pedido de licença enviado", "Pediu para ver antes", "travaui.c:1428"},
  {ILHA_OK, "aj_lock-open", "Trava desfeita", "Apagou a trava", "travaui.c:1615"},
  {ILHA_ACENTO, "aj_lock", "Você alcançou " N("Jake") ". O T2E5 espera por vocês.", "Terminou o episódio junto dos outros", "travaui.c:1836"},
  {ILHA_INFO, "aj_lock", "Perfil infantil não usa travas de série", "Travar série num perfil infantil", "app.c:11542"},
  {ILHA_INFO, "aj_lock", "Adicione um amigo ou perfil para travar séries", "Travar sem ninguém para convidar", "app.c:11542"},
  {ILHA_INFO, "aj_lock", "Busque a série que vocês querem travar", "Criar trava a partir da Busca", "app.c:11576"},
};
static const Curto sense[] = {
  {ILHA_OK, "aj_sparkles", FT_FONTE_TROCADA_SIMPLES, "Conserto automático: outra fonte", "ilhasinais.c:577"},
  {ILHA_OK, "aj_sparkles", FT_AUDIO_CONVERTIDO, "Conserto automático: som", "ilhasinais.c:577"},
  {ILHA_OK, "aj_sparkles", FT_AUDIO_OUTRA_FAIXA_L2, "Conserto automático: outra faixa", "ilhasinais.c:577"},
  {ILHA_OK, "aj_sparkles", FT_ADDON_ISOLADO, "Conserto automático: add-on lento", "ilhasinais.c:577"},
  {ILHA_OK, "aj_sparkles", FT_REDE_RECONECTADA, "Conserto automático: rede", "ilhasinais.c:577"},
  {ILHA_OK, "aj_sparkles", FT_CACHE_LIMPO, "Conserto automático: cache", "ilhasinais.c:577"},
  {ILHA_OK, "aj_sparkles", FT_HDR_DESLIGADO, "Conserto automático: HDR", "ilhasinais.c:577"},
  {ILHA_OK, "aj_sparkles", FT_MEMORIA_LIBERADA, "Conserto automático: memória", "ilhasinais.c:577"},
  {ILHA_OK, "aj_sparkles", FT_VOLTOU_A_TOCAR, "Tentou de novo e deu certo", "ilhasinais.c:577"},
  {ILHA_OK, "check", FT_ANOTADO, "Respondeu a uma pergunta de gosto", "ctxmenu.c:1913"},
  {ILHA_OK, "check", FT_GOSTO_ZERADO, "Zerou o gosto em Ajustes", "farolgostoui.c:250"},
  {ILHA_OK, "check", FT_SENSE_REGRA_APLICADA, "Mudou uma regra permanente", "farolgostoui.c:297"},
  {ILHA_ERRO, NULL, FT_SENSE_FALHA_GRAVAR, "Fixar ou tirar um Mix falhou", "paraagora.c:717"},
  {ILHA_ERRO, NULL, FT_SENSE_MIX_HOME_CHEIA, "Fixar um Mix com a Home cheia", "paraagora.c:732"},
  {ILHA_ERRO, NULL, "Não foi possível fixar.", "Fixar um Mix falhou", "paraagora.c:732"},
  {ILHA_OK, "aj_undo-2", "Desfeito", "Desfez uma ação do Mix", "paraagora.c:761"},
};
static const Curto aparelho[] = {
  {ILHA_OK, "aj_download", "Atualizado. Feche e abra o app para usar.", "A atualização terminou", "atualizacao.c:1462"},
  {ILHA_ERRO, "aj_download", "Não deu para consultar agora", "Procurar atualização falhou", "atualizacao.c:1496"},
  {ILHA_OK, "aj_book-open", "Pronto. O guia ficou em Sobre e ajuda.", "Fechou o guia das novidades", "novidades20.c:355"},
  {ILHA_LIMITE, "aj_monitor", "Interface em 1080p: esta TV não aguenta 4K", "O 4K ficou lento e o app recuou", "main.c:3112"},
  {ILHA_INFO, "aj_usb", "O pendrive saiu. A gravação continua nesta TV.", "Tirou o pendrive durante uma gravação", "app.c:9655"},
  {ILHA_OK, "aj_smartphone", "Convite enviado ao celular.", "Chamou o celular para digitar ou parear", "detail.c:563"},
  {ILHA_INFO, "aj_smartphone", "Chamando celular...", "O celular foi chamado", "app.c:9261"},
  {ILHA_OK, "aj_smartphone", "Link do Letterboxd salvo pelo celular", "O celular mandou o link", "app.c:9492"},
  {ILHA_OK, "aj_smartphone", "Resenha atualizada pelo celular", "O celular mudou a resenha", "app.c:9492"},
  {ILHA_OK, "aj_smartphone", "Diário atualizado pelo celular", "O celular mudou o diário", "app.c:9508"},
};

// ---------------------------------------------------------------- avisos com rosto, capa ou duas linhas
#define R(nome, quando, fonte, ...) rico(nome, quando, fonte, (IlhaAvisoEx){__VA_ARGS__})
static void ricosTitulo(void) {
  R("", "Um episódio com lembrete vai ao ar hoje", "avisos.c:1395", .tipo = ILHA_ACENTO, .icone = "aj_calendar", .texto = N("Andor") " estreia hoje");
  if (vez()) { cena(estreia); IlhaCartao c = cartaoPt(ILHA_ESTREIA); ilha_cartao(ILHA_ESTREIA, &c);
    ilha_avisar_ex(&(IlhaAvisoEx){.chave = "av:ag", .tipo = ILHA_ACENTO, .icone = "aj_tv-minimal-play", .texto = "Saiu T2E1 de " N("Andor"), .ms = 9000u, .cartao = ILHA_ESTREIA + 1, .tecla = 1});
    assentar(); grava("", "Saiu episódio de série com lembrete. OK abre a folha da estreia", "avisos.c:1400", 0); }
  R("", "O canal da prévia do Guia não abriu", "app.c:2873", .tipo = ILHA_ERRO, .texto = N("Globo") " " EP " Nenhuma fonte deste canal abriu agora", .comHora = 1);
}
static void ricosSocial(void) {
  R("", "Um amigo começou um episódio agora", "ilhacart.c:174", .tipo = ILHA_INFO, .rosto = "", .rostoNome = "Ana", .capa = poster, .meta = "T2E4", .vivo = 1, .acao = 1, .texto = N("Ana") " está vendo " N("Ruptura"));
  R("", "Dois amigos começaram", "ilhacart.c:253", .tipo = ILHA_INFO, .rosto = "", .rostoNome = "Ana", .acao = 1, .texto = N("Ana") " e mais 1 estão assistindo");
  R("", "Três ou mais amigos começaram", "ilhacart.c:254", .tipo = ILHA_INFO, .rosto = "", .rostoNome = "Ana", .acao = 1, .texto = N("Ana") " e mais 3 estão assistindo");
  static const char *const txt[][2] = {
    {N("Ana") " terminou " N("Vidas Passadas"), "Um amigo terminou, sem opinião"},
    {N("Ana") " terminou " N("Vidas Passadas") " e gostou", "Um amigo terminou e gostou"},
    {N("Ana") " terminou " N("Vidas Passadas") " e não gostou", "Um amigo terminou e não gostou"},
    {N("Ana") " viu 3 episódios de " N("Ruptura"), "Um amigo viu vários episódios"},
    {N("Ana") " gostou de " N("Vidas Passadas"), "Um amigo reagiu: gostou"},
    {N("Ana") " não gostou de " N("Vidas Passadas"), "Um amigo reagiu: não gostou"},
    {N("Ana") " achou " N("Vidas Passadas") " mais ou menos", "Um amigo reagiu: mais ou menos"},
    {N("Ana") " deu 9/10 para " N("Vidas Passadas"), "Um amigo deu nota"}};
  for (int i = 0; i < 8; i++)
    R("", txt[i][1], "ilhacart.c:161", .tipo = ILHA_INFO, .rosto = "", .rostoNome = "Ana", .capa = posterSocial, .acao = 1, .texto = txt[i][0]);
  R("", "Várias notícias de amigos juntas", "ilhacart.c:246", .tipo = ILHA_INFO, .rosto = "", .rostoNome = "Ana", .capa = posterSocial, .meta = "+2", .acao = 1, .texto = N("Ana") " terminou " N("Vidas Passadas") " e gostou");
  R("", "Um pedido de amizade foi aceito", "ilhasinais.c:350", .tipo = ILHA_OK, .rosto = "", .rostoNome = "Ana", .texto = "Você e " N("Ana") " agora são amigos");
  R("", "Dois ou mais pedidos de amizade", "ilhasinais.c:312", .tipo = ILHA_ACENTO, .rosto = "", .rostoNome = "Ana", .acao = 1, .texto = "3 pedidos de amizade");
  R("", "Trocou de perfil", "ilhasinais.c:476", .tipo = ILHA_INFO, .rosto = "", .rostoNome = "Jake", .texto = "Agora no perfil " N("Jake"));
}
static void ricosTravas(void) {
  R("", "Alguém da trava chegou no seu episódio", "travarede.c:830", .tipo = ILHA_ACENTO, .icone = "aj_users", .capa = poster, .texto = N("Jake") " alcançou você em Ruptura. Próximo: T2E5");
  R("", "Deixaram você ver antes", "travarede.c:1095", .tipo = ILHA_OK, .icone = "aj_lock-open", .capa = poster, .texto = "Licença concedida: " N("Ruptura") " " EP " T2E5");
}
static void ricosSense(void) {
  R("", "O vídeo falhou ou parou várias vezes. OK abre o Sense, Voltar cala", "ilhasinais.c:544", .tipo = ILHA_ERRO, .prior = ILHA_P1, .icone = "aj_sparkles", .texto = FT_PILULA_FALHA, .dica = i18n(FT_ABRE_O_FAROL), .tecla = 1, .acao = 1, .ponto = 1, .dispensavel = 1);
}
static void ricosAparelho(void) {
  R("", "Há versão nova. OK abre a folha da atualização", "avisos.c:1408", .tipo = ILHA_ACENTO, .icone = "aj_download", .titulo = "Atualização disponível", .texto = "Versão 2.1.4 disponível. Você está na 2.1.3.", .acao = 1, .dica = "Ver o que mudou");
  R("", "Procurou atualização e está em dia", "atualizacao.c:1494", .tipo = ILHA_OK, .icone = "check", .kicker = "Em dia", .texto = "Você está na versão mais recente (2.1.4)");
  R("", "Chegaram vários avisos juntos. OK abre a Central", "avisos.c:1501", .tipo = ILHA_ACENTO, .icone = "sino", .texto = "3 avisos novos", .tecla = 1, .grupo = 1);
  if (vez()) { cena(escura);
    ilha_avisar("rede", ILHA_ERRO, "aj_wifi-off", "Sem internet. Mostrando o que já estava salvo.", 9000, 0);
    ilha_avisar("fila1", ILHA_INFO, NULL, "Primeiro na fila", 6000, 0); ilha_avisar("fila2", ILHA_INFO, NULL, "Segundo na fila", 6000, 0);
    assentar(); grava("Fila de avisos", "Há mais avisos esperando: a ponta mostra +2", "ilha.c", 0); }
  R("", "Mudou qualquer ajuste", "ajustes.c:14251", .tipo = ILHA_OK, .icone = "aj_check", .texto = "Ajuste salvo", .comHora = 1);
  R("", "Criou o PIN do perfil", "ajustes.c:14239", .tipo = ILHA_OK, .icone = "aj_check", .texto = "PIN do perfil criado", .comHora = 1);
}

// ---------------------------------------------------------------- 10. perguntas e folhas
#define S(campo, ...) snprintf(m.campo, sizeof m.campo, __VA_ARGS__)
#define PESSOA(i, n, t) do { S(pessoas[i].nome, n); S(pessoas[i].ep, t); } while (0)
static void perguntas(void) {
  snprintf(secao, sizeof secao, "10 Perguntas e folhas");
  { IlhaModal m = {.cabecalho = 1, .tipo = ILHA_ERRO, .nBotoes = 2};
    S(kicker, "Aviso"); S(titulo, "O Nuvio fechou de repente"); S(texto, "Enviar o registro ajuda a encontrar a causa. Ele some sozinho em 30 dias.");
    S(icone, "aj_triangle-alert"); S(botao[0], "Agora não"); S(botaoIcone[0], "aj_clock"); S(botao[1], "Enviar registro"); S(botaoIcone[1], "aj_send");
    folha("Queda", "Ao abrir, se o app fechou sozinho e o envio automático está desligado", "avisos.c:1424",
      (IlhaAvisoEx){.tipo = ILHA_ERRO, .prior = ILHA_P2, .icone = "aj_triangle-alert", .texto = "O app fechou sozinho da última vez"}, &m); }
  { IlhaModal m = {.nBotoes = 2};
    S(kicker, "Aviso"); S(titulo, "Manutenção na madrugada"); S(texto, "A conta Nuvio fica fora do ar das 3h às 4h. Filmes, séries e listas salvas nesta TV continuam funcionando.");
    S(icone, "aj_megaphone"); S(botao[0], "Fechar"); S(botaoIcone[0], "aj_check"); S(botao[1], "Dispensar"); S(botaoIcone[1], "aj_x");
    folha("Aviso do Nuvio", "Você publicou um aviso para todos", "avisos.c:1447", (IlhaAvisoEx){.tipo = ILHA_INFO, .icone = "aj_megaphone", .texto = "Manutenção na madrugada"}, &m); }
  { IlhaModal m = {.salvos = 1, .nBotoes = 3, .midia = ILHA_MIDIA_CENA};
    S(kicker, "Maya recomendou"); S(cabIcone, "aj_heart"); S(titulo, "Vidas Passadas"); S(linha, "2023 · Filme"); S(fala, "“Você vai chorar na cena do bar. Confia.”"); S(estado, "IMDb 7,8 · há 2 h");
    S(arte, "%s", social); S(logo, "%s", logoSocial); S(rostoNome, "Maya");
    S(botao[0], "Ver"); S(botaoIcone[0], "aj_info"); S(botao[1], "Salvar"); S(botaoIcone[1], "aj_plus"); S(botao[2], "Dispensar"); S(botaoIcone[2], "aj_x");
    folha("Recomendação de amigo", "Um amigo mandou um título", "avisos.c:1350", (IlhaAvisoEx){.tipo = ILHA_ACENTO, .rosto = "", .rostoNome = "Maya", .capa = posterSocial, .texto = N("Maya") " recomendou " N("Vidas Passadas")}, &m); }
  { IlhaModal m = {.nBotoes = 2, .tipo = 0};
    S(kicker, "Pedido de amizade"); S(titulo, "Leo quer ser seu amigo"); S(linha, "Gosta de drama, ficção científica e suspense"); S(cabIcone, "aj_user-plus"); S(rostoNome, "Leo");
    S(chips[0], "Drama"); S(chips[1], "Ficção científica"); S(chips[2], "Suspense"); S(rodape, "Recusar não avisa a pessoa. O pedido também fica em Amigos.");
    S(botao[0], "Agora não"); S(botaoIcone[0], "aj_clock"); S(botao[1], "Aceitar"); S(botaoIcone[1], "aj_check");
    folha("Pedido de amizade", "Chegou um pedido", "ilhasinais.c:256", (IlhaAvisoEx){.tipo = ILHA_ACENTO, .rosto = "", .rostoNome = "Leo", .texto = N("Leo") " quer ser seu amigo"}, &m); }
  if (vez()) { cena(fundoDaVez());
    JuntosConvite c = {0};
    snprintf(c.id, sizeof c.id, "abc"); snprintf(c.titulo, sizeof c.titulo, "Ruptura"); snprintf(c.poster, sizeof c.poster, "%s", poster); snprintf(c.deNome, sizeof c.deNome, "Maya"); snprintf(c.imp.rotulo, sizeof c.imp.rotulo, "4K · Dolby Vision");
    juntosui_convite(&c); folhaAberta("Convite do Assistir Juntos", "Um amigo chamou para a sala", "juntosui.c:446"); }
  { IlhaModal m = {.nBotoes = 2};
    m.midia = ILHA_MIDIA_CENA; S(kicker, "Maya convidou você"); S(cabIcone, "aj_users"); S(titulo, "Ruptura"); S(linha, "Sem passar na frente"); S(estado, "Todos veem seu episódio"); S(arte, "%s", azul);
    PESSOA(0, "Maya", "T2E4"); PESSOA(1, "Jake", "T2E2"); PESSOA(2, "Você", "T2E3"); S(rostoNome, "Maya");
    S(botao[0], "Aceitar"); S(botaoIcone[0], "aj_check"); S(botao[1], "Recusar"); S(botaoIcone[1], "aj_x");
    folha("Convite de trava", "Alguém quer ver a série no mesmo ritmo", "travarede.c:983", (IlhaAvisoEx){.tipo = ILHA_ACENTO, .rosto = "", .rostoNome = "Maya", .capa = poster, .texto = N("Maya") " convidou você para travar Ruptura"}, &m); }
  { IlhaModal m = {.nBotoes = 2};
    m.midia = ILHA_MIDIA_CENA; S(kicker, "Maya pede licença"); S(cabIcone, "aj_users"); S(titulo, "Ruptura · T2E5"); S(linha, "Maya quer ver antes de você"); S(estado, "Trava de série"); S(arte, "%s", azul);
    PESSOA(0, "Maya", "T2E4"); PESSOA(1, "Você", "T2E3"); S(rostoNome, "Maya");
    S(botao[0], "Deixar"); S(botaoIcone[0], "aj_check"); S(botao[1], "Não deixar"); S(botaoIcone[1], "aj_x");
    folha("Pedido de licença", "Alguém da trava quer passar na frente", "travarede.c:1034", (IlhaAvisoEx){.tipo = ILHA_ACENTO, .rosto = "", .rostoNome = "Maya", .capa = poster, .texto = N("Maya") " pediu licença para ver T2E5 em Ruptura"}, &m); }
  if (vez()) { cena(fundoDaVez());
    DiarioEntrada e = {.tipo = DIARIO_SERIE, .temporada = 2, .episodio = 4, .dormiuSeg = 1860, .durSeg = 3120};
    snprintf(e.id, sizeof e.id, "tt11280740"); dormiu_definir_ativo(1);
    dormiu_perguntar("Ruptura", poster, azul, &e); folhaAberta("Pegou no sono?", "O vídeo seguiu muito tempo sem ninguém tocar no controle", "dormiuilha.c:55"); }
  { IlhaModal m = {.cabecalho = 1, .tipo = ILHA_ACENTO, .nBotoes = 3, .focoInicial = 1};
    S(kicker, "Enquete"); S(titulo, "O que vamos ver na sexta?"); m.midia = ILHA_MIDIA_CENA; S(texto, "Leva poucos segundos. Ninguém vê seu voto, só o total."); S(icone, "aj_vote"); S(arte, "%s", clara); S(estado, "Termina em 2 dias"); S(botaoIcone[0], "aj_check"); S(botaoIcone[2], "aj_bell-off");
    S(botao[0], "Responder"); S(botao[1], "Agora não"); S(botaoIcone[1], "aj_clock"); S(botao[2], "Sem enquetes");
    folha("Enquete: convite", "Há uma enquete nova", "enquete.c:293", (IlhaAvisoEx){.tipo = ILHA_ACENTO, .icone = "aj_vote", .texto = "Tem uma enquete para você"}, &m); }
  { IlhaModal m = {.cabecalho = 1, .tipo = ILHA_ACENTO, .nBotoes = 3, .focoInicial = 1};
    S(kicker, "Enquete"); S(titulo, "O que vamos ver na sexta?"); m.midia = ILHA_MIDIA_CENA; S(texto, "Leva poucos segundos. Ninguém vê seu voto, só o total."); S(icone, "aj_vote"); S(arte, "%s", clara); S(estado, "Termina em 2 dias"); S(botaoIcone[0], "aj_check"); S(botaoIcone[2], "aj_bell-off");
    S(botao[0], "Responder"); S(botao[1], "Dispensar"); S(botaoIcone[1], "aj_x"); S(botao[2], "Sem enquetes");
    if (vez()) { cena(fundoDaVez()); ilha_ponto_enquete(1); assentar(); assert(ilha_ponto_abrir("enquete:convite", &m)); assentar();
      grava("Enquete: reaberta pelo ponto", "OK no relógio com o ponto aceso: «Dispensar» no lugar de «Agora não»", "enquete.c:293", 0); ilha_ponto_enquete(0); } }
  { IlhaModal m = {.tipo = ILHA_ACENTO, .nBotoes = 3};
    S(kicker, "Enquete"); S(titulo, "O que vamos ver na sexta?"); S(arte, "%s", clara); m.opcoes = 3; m.midia = ILHA_MIDIA_CENA; S(cabIcone, "aj_vote"); S(linha, "Escolha uma opção"); S(estado, "Termina em 2 dias");
    S(botao[0], "Duna: Parte Dois"); S(botao[1], "Vidas Passadas"); S(botao[2], "Nenhum dos dois");
    folha("Enquete: opções", "Depois de «Responder»", "enquete.c:322", (IlhaAvisoEx){.tipo = ILHA_ACENTO, .icone = "aj_vote", .texto = "Tem uma enquete para você"}, &m); }
  { IlhaModal m = {.tipo = ILHA_OK, .nBotoes = 1, .resultado = 1, .escolha = 1, .pct = {62, 27, 11}};
    S(kicker, "Obrigado pelo voto"); S(titulo, "O que vamos ver na sexta?"); S(arte, "%s", clara); m.midia = ILHA_MIDIA_CENA; S(cabIcone, "aj_vote"); S(linha, "184 votos"); S(estado, "Termina em 2 dias");
    S(lista[0], "Duna: Parte Dois"); S(lista[1], "Vidas Passadas"); S(lista[2], "Nenhum dos dois"); S(botao[0], "Fechar"); S(botaoIcone[0], "aj_x");
    folha("Enquete: resultado", "Depois de votar", "enquete.c:346", (IlhaAvisoEx){.tipo = ILHA_OK, .icone = "aj_check", .texto = "Obrigado pelo voto"}, &m); }
  for (int k = 0; k < 4; k++) {   // ilhasalvar.c:1225, os quatro arranjos de contas
    static const char *const qual[] = {"só esta TV", "Trakt ligado", "Simkl ligado", "Trakt e Simkl ligados"};
    char nome[80]; IlhaModal m = {.tipo = ILHA_ACENTO}; int n = 0;
#define OPC(b, i, t) do { S(botao[n], b); S(botaoIcone[n], i); S(opcaoNota[n], t); n++; } while (0)
    OPC("Salvos", "aj_bookmark", "Nesta TV, no painel Salvos");
    if (k & 1) OPC("Lista do Trakt", "aj_list", "Sincronizada com sua conta Trakt");
    if (k & 2) OPC("Simkl", "aj_list", "Sincronizada com sua conta Simkl");
    if (k == 1) OPC("Ambos", "aj_copy", "Salvos e Trakt ao mesmo tempo");
    m.opcoes = n; m.nBotoes = n + 1; m.focoInicial = n; S(botao[n], "Agora não"); S(botaoIcone[n], "aj_clock");
    S(kicker, "Primeira vez na lista"); S(titulo, "Onde o + salva?"); S(cabIcone, "aj_bookmark"); S(arte, "%s", posterDuna); m.midia = ILHA_MIDIA_CARTAZ;
    S(texto, "Escolha onde o botão + adiciona um título. Você pode mudar depois em Ajustes › Listas.");
    snprintf(nome, sizeof nome, "Onde o + salva? (%s)", qual[k]);
    folha(nome, "Na primeira vez que usa o botão +", "ilhasalvar.c:1193", (IlhaAvisoEx){.tipo = ILHA_ACENTO, .icone = "aj_bookmark", .texto = "Onde o + salva?"}, &m); }
  { IlhaModal m = {.cabecalho = 1, .tipo = ILHA_ACENTO, .nBotoes = 2};
    S(kicker, "Player"); S(titulo, "Onde reproduzir?"); S(texto, "Ruptura abre no player do Nuvio ou em outro app desta TV."); S(icone, "aj_circle-play"); S(botao[0], "Player do Nuvio"); S(botaoIcone[0], "aj_circle-play"); S(botao[1], "Outro app"); S(botaoIcone[1], "aj_monitor-play");
    folha("Onde reproduzir?", "Ao dar play com «Perguntar» em Ajustes", "extplayer.c:113", (IlhaAvisoEx){.tipo = ILHA_ACENTO, .icone = "aj_monitor-play", .texto = "Onde reproduzir?"}, &m); }
  { IlhaModal m = {.nBotoes = 2};
    S(kicker, "Armazenamento"); S(titulo, "Pendrive novo"); S(linha, "64 GB"); S(texto, "Pode guardar o cache de filmes, a pausa da TV ao vivo e uma cópia dos ajustes. Nada do que está nele muda."); S(icone, "aj_usb");
    S(botao[0], "Escolher usos"); S(botaoIcone[0], "aj_hard-drive"); S(botao[1], "Agora não"); S(botaoIcone[1], "aj_clock");
    folha("Pendrive novo", "Conectou um pendrive (não aparece na LG)", "app.c:9635", (IlhaAvisoEx){.tipo = ILHA_INFO, .icone = "aj_usb", .texto = "Pendrive novo", .meta = "64 GB"}, &m); }
  for (int liga = 1; liga >= 0; liga--) {   // digitarcel.h:33, com e sem o celular ligado
    IlhaModal m = {.nBotoes = 2, .tipo = liga ? ILHA_OK : ILHA_INFO};
    S(kicker, "Digitar no celular"); S(cabIcone, "%s", liga ? "aj_check" : "aj_smartphone"); S(icone, "aj_smartphone");
    S(titulo, "iPhone de Maya"); S(linha, "%s", liga ? "O que você escrever no celular aparece aqui." : "Abra o Nuvio no celular para digitar");
    S(estado, "%s", liga ? "Celular conectado" : "Esperando o celular");
    S(botao[0], "Chamar de novo"); S(botaoIcone[0], "aj_refresh-cw"); S(botao[1], "Teclado da TV"); S(botaoIcone[1], "aj_keyboard");
    folha(liga ? "Digitar no celular (conectado)" : "Digitar no celular (esperando)", "Escolheu digitar pelo celular na Busca", "digitarcel.h:33",
      (IlhaAvisoEx){.tipo = m.tipo, .icone = "aj_smartphone", .texto = liga ? "Digitar no celular" : "Esperando o celular", .comHora = 1}, &m); }
  if (vez()) { cena(fundoDaVez()); diarionuvem_mostrar_pergunta(); folhaAberta("Guardar o diário", "O diário tem entradas e nunca perguntamos", "diarionuvem.c:958"); }
  if (vez()) { cena(fundoDaVez()); diarionuvem_pedir_desligar(); folhaAberta("Apagar o diário da conta", "Desligou o diário na conta em Ajustes", "diarionuvem.c:992"); }
  { IlhaModal m = {.cabecalho = 1, .tipo = ILHA_ERRO, .nBotoes = 2};
    S(kicker, "Trakt desconectado"); S(cabIcone, "aj_link-2-off"); S(icone, "aj_smartphone"); S(titulo, "Reconectar o Trakt");
    S(linha, "O que você assiste não está indo para lá"); S(estado, "Leva um minuto, com o celular");
    S(botao[0], "Reconectar"); S(botaoIcone[0], "aj_refresh-cw"); S(botao[1], "Agora não"); S(botaoIcone[1], "aj_clock");
    folha("Trakt caiu", "A sessão do Trakt expirou", "ilhasinais.c:363", (IlhaAvisoEx){.tipo = ILHA_ERRO, .icone = "aj_link-2-off", .texto = "O Trakt desconectou"}, &m); }
}

// ---------------------------------------------------------------- 11. ação feita
#define A(quando, fonte, desfaz, so, ...) acao(quando, fonte, (IlhaAcao){__VA_ARGS__}, desfaz, so)
static void acoes(void) {
  snprintf(secao, sizeof secao, "11 Ação feita");
  if (vez()) { cena(clara); assentar();
    ilhaacao_feita(&(IlhaAcao){.icone = "aj_bookmark", .frase = "Salvo na biblioteca", .titulo = "Duna: Parte Dois", .thumb = posterDuna, .tipo = ILHA_OK, .voar = 1, .desfazer = nada});
    for (int i = 0; i < 8; i++) passo(55);
    grava("Capa voando até a pílula", "Movimento: ao salvar, a capa vai até a ilha", "ilha_voo.h", 0); }
  A("Salvou com o botão +", "ilhasalvar.c:1095", 1, 0, .onde = "Nesta TV · 12 salvos", .icone = "aj_check", .frase = "Salvo na biblioteca", .titulo = "Duna: Parte Dois", .thumb = posterDuna, .tipo = ILHA_OK, .linha = "2024 · Ficção científica", .abre = ILHAACAO_ABRE_TITULO, .alvo = "tt11280740");
  A("Tirou com o botão +", "ilhasalvar.c:1096", 1, 1, .icone = "aj_bookmark-x", .frase = "Removido da lista", .titulo = "Duna: Parte Dois", .thumb = posterDuna, .tipo = ILHA_OK);
  A("Menu do cartaz", "ctxmenu.c:1430", 1, 0, .icone = "check", .frase = "Marcado como assistido", .titulo = "Ruptura", .thumb = poster, .arte = azul, .tipo = ILHA_OK, .linha = "2022 · Drama", .abre = ILHAACAO_ABRE_TITULO, .alvo = "tt11280740");
  A("Menu do cartaz", "ctxmenu.c:1430", 1, 1, .icone = "aj_circle-minus", .frase = "Marcado como não assistido", .titulo = "Ruptura", .thumb = poster, .arte = azul, .tipo = ILHA_OK);
  A("Menu de uma fileira Mix", "ctxmenu.c:1684", 1, 0, .icone = "aj_shuffle", .frase = "Mix embaralhado", .tipo = ILHA_OK);
  if (vez()) { cena(escura); ilha_avisar("catalogo", ILHA_OK, "aj_undo-2", "Ordem restaurada", 9000u, 0); assentar(); grava("", "Desfez o embaralhar", "ilhaacao.c", 0); }
  A("«Não é para mim» no menu ou na página", "ctxmenu.c:1939", 1, 0, .icone = "aj_eye-off", .frase = FT_NAO_MOSTRO_MAIS, .titulo = "Ruptura", .thumb = poster, .arte = azul, .tipo = ILHA_OK, .linha = "2022 · Drama", .abre = ILHAACAO_ABRE_TITULO, .alvo = "tt11280740");
  A("Avaliou um título", "reacao.c:494", 1, 0, .icone = "aj_star", .frase = "Avaliação salva", .titulo = "Ruptura", .tipo = ILHA_OK, .thumb = poster, .arte = azul, .linha = "2022 · Drama", .onde = "Sua nota: 9 de 10", .abre = ILHAACAO_ABRE_TITULO, .alvo = "tt11280740");
  A("Recomendou a um amigo", "recenviar.c:621", 0, 0, .icone = "aj_send", .frase = "Enviado para Ana", .titulo = "Ruptura", .fala = "Você precisa ver isso", .linha = "2022 · Drama", .thumb = poster, .arte = azul, .tipo = ILHA_OK);
  A("Adicionou a uma lista do Trakt", "listasescrita.c:472", 0, 0, .icone = "aj_bookmark", .frase = "Adicionado a Ver em 2027", .titulo = "Ruptura", .onde = "", .thumb = poster, .tipo = ILHA_OK, .linha = "2022 · Drama", .abre = ILHAACAO_ABRE_TITULO, .alvo = "tt11280740");
  A("A lista recusou", "listasescrita.c:472", 0, 1, .frase = "Não foi possível adicionar à lista", .titulo = "Ruptura", .thumb = poster, .tipo = ILHA_ERRO);
  A("O título não existe no serviço da lista", "listasescrita.c:472", 0, 1, .frase = "Nada encontrado para “Ruptura”.", .titulo = "Ruptura", .thumb = poster, .tipo = ILHA_ERRO);
  A("Marcou para quem está na trava", "travarede.c:728", 1, 0, .icone = "aj_users", .frase = "Marcado para Jake", .titulo = "Ruptura", .onde = "Trava de série · Assistir Juntos", .thumb = poster, .tipo = ILHA_OK, .linha = "T2E1 · Hello, Ms. Cobel", .abre = ILHAACAO_ABRE_TITULO, .alvo = "tt11280740");
  A("Ganhou uma conquista", "caca.c:909", 0, 0, .icone = "aj_trophy", .frase = "Conquista: Ouro · Denis Villeneuve", .titulo = "Denis Villeneuve", .cab = "Conquista: Ouro", .linha = "Você viu 8 de 11 filmes", .onde = "Filmes de 1998 a 2026", .vistos = 8, .total = 11, .faltaTitulo = "Incêndios", .faltaArte = posterDuna, .abre = ILHAACAO_ABRE_CACA, .alvo = "p:137427", .tipo = ILHA_ACENTO);
  A("Começou uma caça numa pessoa", "filmo.c:225", 0, 0, .icone = "aj_crosshair", .frase = "Caçando Denis Villeneuve", .titulo = "Denis Villeneuve", .onde = "Filmes de 1998 a 2026", .linha = "Você viu 3 de 11 filmes", .vistos = 3, .total = 11, .faltaTitulo = "Duna: Parte Dois", .faltaArte = posterDuna, .abre = ILHAACAO_ABRE_CACA, .alvo = "p:137427", .tipo = ILHA_OK);
  A("«Sem enquetes»", "enquete.c:399", 1, 0, .icone = "aj_bell-off", .frase = "Você não vai mais receber enquetes", .titulo = "", .onde = "Dá para ligar de novo em Ajustes.", .tipo = ILHA_OK);
  A("O Sense isolou um add-on", "farolacao_addon.c:164", 1, 0, .icone = "aj_sparkles", .ladrilho = "aj_puzzle", .cab = "Add-on lento ficou de fora", .linha = "Demorou 7,4 s para responder", .frase = FT_ADDON_ISOLADO, .titulo = "Comet", .onde = FT_ADDON_DE_LADO, .tipo = ILHA_OK);
  A("Ação do Sense", "farolacao_fonte.c:222", 1, 0, .icone = "aj_sparkles", .ladrilho = "aj_funnel", .frase = FT_FEITO_ESCONDER_DV, .onde = "Filtros das fontes", .tipo = ILHA_OK);
  A("Ação do Sense", "farolacao_rede.c:250", 1, 1, .icone = "aj_sparkles", .frase = FT_FEITO_DESLIGAR_HDR_SEMPRE, .onde = "Ajustes", .tipo = ILHA_OK);
  A("Ação do Sense", "farolacao_audio.c:104", 1, 1, .icone = "aj_sparkles", .frase = FT_FEITO_CONVERTER, .titulo = "", .onde = "", .tipo = ILHA_OK);
  if (vez()) { cena(escura); ilha_avisar("catalogo", ILHA_OK, "aj_undo-2", "Desfeito", 9000u, 0); assentar(); grava("", "Depois de «Desfazer»", "ilhaacao.c", 0); }
}

// ---------------------------------------------------------------- 12. player
static void playerCena(void) {
  static int aberto;
  cena(azul); contexto = PLAYER;
  if (!aberto) {
    GfxRect r;
    aberto = 1;
    player_abrir(0, NULL); player_shot_video(1);
    player_shot_estado(agora, 900.f, 3600.f, 1, 0, 0, 0); assentar();
    for (int i = 0; i < 40 && plrilha_rect(&r) && r.h > 100.f; i++) { player_shot_estado(agora, 900.f, 3600.f, 1, 0, 0, 0); assentar(); }
  }
  agora += 60000u;
  player_shot_esconder();
  passo(16); passo(400); passo(400);
}
typedef struct { const char *icone; int tom; const char *texto, *quando, *fonte; } Toast;
static const Toast toasts[] = {
  {"aj_loader", PLR_TOM_INFO, "Abrindo fonte", "Trocou de fonte", "app.c:3753"},
  {"aj_download", PLR_TOM_INFO, "Pedindo o torrent ao servidor P2P… pode levar até um minuto", "Fonte P2P", "app.c:3267"},
  {"aj_download", PLR_TOM_INFO, "Pedindo o torrent ao serviço de debrid…", "Fonte por debrid", "app.c:3269"},
  {"aj_download", PLR_TOM_INFO, "O debrid ainda prepara o arquivo. Nova tentativa em segundos.", "Debrid lento", "app.c:5255"},
  {"aj_download", PLR_TOM_LIMITE, "Fora do cache: o debrid está baixando. Volte em alguns minutos.", "Fonte fora do cache", "app.c:8459"},
  {"aj_refresh-cw", PLR_TOM_LIMITE, "Fonte falhou, tentando a próxima", "Autoplay pula uma fonte", "app.c:5374"},
  {"aj_wifi-off", PLR_TOM_LIMITE, "Conexão caiu, reconectando…", "A fonte caiu", "app.c:5188"},
  {"aj_wifi-off", PLR_TOM_LIMITE, "Conexão caiu, reconectando…", "A rede caiu", "app.c:12711"},
  {"aj_triangle-alert", PLR_TOM_FALHA, "Não deu para recarregar a fonte", "A TV não aceitou reabrir a mesma fonte", "app.c:5203"},
  {"aj_film", PLR_TOM_INFO, "Esta fonte tem 2 partes: elas tocam em sequência", "Filme em partes", "app.c:4598"},
  {"aj_film", PLR_TOM_INFO, "Parte 2 de 2", "Passou para a outra parte", "app.c:4103"},
  {"aj_triangle-alert", PLR_TOM_FALHA, "Não foi possível abrir esta parte", "A parte falhou", "app.c:4503"},
  {"aj_tv", PLR_TOM_LIMITE, "Dolby Vision não abriu nesta fonte. Continuando em HDR10.", "Recuo de Dolby Vision", "app.c:10747"},
  {"aj_tv", PLR_TOM_LIMITE, "A conexão não acompanhou o Dolby Vision. Continuando em HDR10.", "Recuo por rede", "app.c:10747"},
  {"aj_refresh-cw", PLR_TOM_LIMITE, "Variante 4K indisponível · mudando para 1080p", "Canal: a variante caiu", "player.c:2203"},
  {"aj_check", PLR_TOM_FEITO, "Fonte mantida neste título", "Manteve a fonte com duração diferente", "player.c:6333"},
  {"aj_triangle-alert", PLR_TOM_FALHA, "Não foi possível pular para esse ponto. Seguindo daqui.", "A busca no vídeo falhou", "player.c:8700"},
  {"aj_database", PLR_TOM_LIMITE, "Cache de seek desligado: pouco espaço livre", "Sem espaço para o cache", "player.c:8707"},
  {"aj_database", PLR_TOM_LIMITE, "Cache de seek desligado: o disco encheu", "O disco encheu", "player.c:8707"},
  {"aj_skip-forward", PLR_TOM_LIMITE, "Este arquivo não deixa avançar ou voltar nesta TV", "Arquivo sem busca", "player.c:8659"},
  {"aj_triangle-alert", PLR_TOM_FALHA, "Esta TV não aceitou mudar a velocidade.", "Velocidade", "faixas.c:3276"},
  {"aj_monitor-play", PLR_TOM_LIMITE, "Player externo indisponível; usando o interno", "O outro app não abriu", "extplayer.c:109"},
  {"aj_skip-forward", PLR_TOM_FEITO, "Abertura pulada", "Pulo automático", "player.c:9412"},
  {"aj_skip-forward", PLR_TOM_FEITO, "Resumo pulado", "Pulo automático", "player.c:9412"},
  {"aj_skip-forward", PLR_TOM_FEITO, "Créditos pulados", "Pulo automático", "player.c:9412"},
  {"aj_send", PLR_TOM_FEITO, "Marcador na fila de envio", "Marcou uma abertura", "player.c:7950"},
  {"aj_info", PLR_TOM_INFO, "Este marcador já está na fila", "Marcou de novo", "player.c:7950"},
  {"aj_triangle-alert", PLR_TOM_FALHA, "Não foi possível agora. Tente novamente.", "O marcador falhou", "player.c:7950"},
  {"pl_star-f", PLR_TOM_FEITO, "Cena marcada em 48:12 · aperte de novo para enviar", "Marcou uma cena", "cenas.c:154"},
  {"pl_star-f", PLR_TOM_INFO, "Abrindo na cena marcada: 48:12", "Abriu uma cena recebida", "cenas.c:181"},
  {"aj_timer", PLR_TOM_LIMITE, "Outra duração: a cena pode estar um pouco antes ou depois", "Cena recebida, outra versão", "cenas.c:194"},
  {"aj_users", PLR_TOM_INFO, "Entre na conta e adicione um amigo para enviar cenas", "Enviar cena sem amigo", "cenas.c:117"},
  {"aj_send", PLR_TOM_FEITO, "Enviado para Ana", "Enviou cena ou título", "recenviar.c:622"},
  {"aj_triangle-alert", PLR_TOM_FALHA, "Não foi possível enviar. Tente novamente.", "O envio falhou", "recenviar.c:632"},
  {"aj_info", PLR_TOM_INFO, "Miniaturas não solicitadas", "Miniaturas sem chave", "player.c:9804"},
  {"aj_smartphone", PLR_TOM_FEITO, "Resenha atualizada pelo celular", "Pelo celular", "app.c:9490"},
  {"aj_smartphone", PLR_TOM_FEITO, "Link do Letterboxd salvo pelo celular", "Pelo celular", "app.c:9490"},
  {"aj_smartphone", PLR_TOM_FEITO, "Diário atualizado pelo celular", "Pelo celular", "app.c:9506"},
  {"aj_check", PLR_TOM_FEITO, "Salvo na biblioteca", "Salvou pelo celular", "app.c:9294"},
  {"aj_bookmark-x", PLR_TOM_FEITO, "Removido da biblioteca", "Tirou pelo celular", "app.c:9294"},
  {"aj_triangle-alert", PLR_TOM_FALHA, "Sua conta de debrid expirou — renove o plano em seu provedor", "O debrid recusou", "app.c:12518"},
  {"aj_send", PLR_TOM_INFO, FT_ENVIANDO, "Mandou o registro", "app.c:13072"},
  {"aj_users", PLR_TOM_LIMITE, "Só Maya controla nesta sala", "Sala: tentou pausar sem controle", "juntos.c:1380"},
  {"aj_users", PLR_TOM_NOVO, "Maya te chamou para assistir Ruptura", "Convite durante um vídeo", "juntosui.c:491"},
  {"aj_users", PLR_TOM_FALHA, "Não foi possível falar com a sala agora", "Erro de sala durante um vídeo", "juntosui.c:602"},
  {"aj_sparkles", PLR_TOM_INFO, FT_SENSE_AUTO_ARRUMANDO, "Sense consertando", "app.c:8577"},
  {"aj_sparkles", PLR_TOM_FEITO, FT_SENSE_AUTO_TROCOU_FONTE, "Sense consertou", "app.c:8571"},
  {"aj_sparkles", PLR_TOM_FEITO, FT_SENSE_AUTO_OUTRO_FORMATO, "Sense consertou", "app.c:8571"},
  {"aj_sparkles", PLR_TOM_FEITO, FT_SENSE_AUTO_AUDIO, "Sense consertou", "app.c:8571"},
  {"aj_sparkles", PLR_TOM_FEITO, FT_SENSE_AUTO_MEMORIA, "Sense consertou", "app.c:8571"},
  {"aj_sparkles", PLR_TOM_FEITO, FT_SENSE_AUTO_REDE, "Sense consertou", "app.c:8571"},
  {"aj_sparkles", PLR_TOM_FEITO, FT_SENSE_AUTO_BUFFER, "Sense consertou", "app.c:8571"},
  {"aj_sparkles", PLR_TOM_FEITO, FT_SENSE_AUTO_HDR, "Sense consertou", "app.c:8571"},
  {"aj_sparkles", PLR_TOM_FEITO, FT_SENSE_AUTO_ADDON, "Sense consertou", "app.c:8571"},
  {"aj_sparkles", PLR_TOM_FEITO, FT_SENSE_AUTO_RESOLVIDO, "Sense consertou", "app.c:8571"},
};
static const Toast faixasT[] = {
  {"aj_captions-off", PLR_TOM_INFO, "Legenda desligada", "Tecla de legenda", "app.c:9135"},
  {"aj_captions", PLR_TOM_INFO, "Português (Brasil)", "Trocou a faixa pelo celular", "app.c:9164"},
  {"aj_audio-lines", PLR_TOM_FALHA, "Nenhuma faixa disponível nesta fonte.", "Fonte sem áudio extra", "streams.c:7986"},
  {"aj_audio-lines", PLR_TOM_INFO, "This source is already playing.", "Escolheu a fonte atual", "streams.c:7990"},
  {"aj_audio-lines", PLR_TOM_FEITO, "Áudio desmarcado", "Desmarcou o áudio de outra fonte", "streams.c:8000"},
  {"aj_audio-lines", PLR_TOM_FEITO, "Áudio marcado. Toca com a próxima fonte.", "Usar o áudio de outra fonte", "streams.c:8019"},
  {"aj_loader", PLR_TOM_INFO, "Carregando…", "Usar o áudio de outra fonte", "streams.c:8016"},
  {"aj_triangle-alert", PLR_TOM_FALHA, "Legenda em imagem (PGS): não foi possível carregar", "Legenda PGS", "faixas.c:3177"},
  {"aj_wifi-off", PLR_TOM_LIMITE, "Legenda PGS: falha de rede; o app tenta de novo", "Legenda PGS", "faixas.c:3395"},
  {"aj_captions", PLR_TOM_LIMITE, "Legenda ASS: a TV vai desenhar (o servidor recusou: HTTP 403)", "Legenda ASS", "faixas.c:3190"},
  {"aj_captions", PLR_TOM_LIMITE, "Legenda ASS: a TV vai desenhar (servidor sem Range)", "Legenda ASS", "faixas.c:3190"},
  {"aj_captions", PLR_TOM_LIMITE, "Legenda ASS: a TV vai desenhar (o servidor recusou)", "Legenda ASS", "faixas.c:3190"},
  {"aj_captions", PLR_TOM_LIMITE, "Legenda ASS: a TV vai desenhar (a fonte não é MKV)", "Legenda ASS", "faixas.c:3190"},
  {"aj_captions", PLR_TOM_LIMITE, "Legenda ASS: a TV vai desenhar (faixa não é ASS)", "Legenda ASS", "faixas.c:3190"},
  {"aj_captions", PLR_TOM_LIMITE, "Legenda ASS: a TV vai desenhar (arquivo sem índice)", "Legenda ASS", "faixas.c:3190"},
  {"aj_captions", PLR_TOM_FEITO, "Legenda ASS: o app voltou a desenhar", "Legenda ASS", "faixas.c:3359"},
  {"aj_wifi-off", PLR_TOM_LIMITE, "Falha de rede: a TV desenha a legenda por enquanto", "Legenda ASS", "faixas.c:3400"},
  {"aj_captions", PLR_TOM_LIMITE, "Legenda: não deu para casar as faixas com o arquivo; a TV desenha", "Legenda ASS", "faixas.c:3466"},
  {"aj_captions", PLR_TOM_INFO, "Preparando no TorBox…", "Legenda queimada", "faixas.c:3250"},
  {"aj_captions", PLR_TOM_FEITO, "Legenda queimada pronta: aperte OK para trocar", "Legenda queimada", "faixas.c:3247"},
  {"aj_captions", PLR_TOM_LIMITE, "Queima lenta: aperte OK para voltar ao original", "Legenda queimada", "faixas.c:3254"},
  {"aj_captions", PLR_TOM_LIMITE, "Legenda queimada do TorBox indisponível: o Nuvio desenha a legenda", "Legenda queimada", "faixas.c:3242"},
  {"aj_loader", PLR_TOM_INFO, "Loading the audio of the other version…", "Áudio de outra versão", "faixas.c:2104"},
  {"aj_audio-lines", PLR_TOM_INFO, "Back to this file's own audio…", "Voltou ao áudio do arquivo", "faixas.c:2051"},
  {"aj_audio-lines", PLR_TOM_INFO, "Áudio de: Torrentio · CH+/CH- sincroniza", "Áudio de outra versão", "player.c:8617"},
  {"aj_triangle-alert", PLR_TOM_LIMITE, "Arquivo grande (18,4 GB): ele é baixado inteiro junto com este vídeo.", "Áudio de outra versão", "faixas.c:2103"},
  {"aj_triangle-alert", PLR_TOM_FALHA, "This version is not ready on the debrid service yet (not cached).", "Áudio de outra versão", "player.c:8535"},
  {"aj_triangle-alert", PLR_TOM_FALHA, "O áudio da outra versão falhou: HTTP 403", "Áudio de outra versão", "player.c:8538"},
  {"aj_loader", PLR_TOM_INFO, "O debrid está preparando esta versão… (tentativa 1 de 3)", "Áudio de outra versão", "player.c:8544"},
  {"aj_audio-lines", PLR_TOM_INFO, "+0.250 s", "Acertando o tempo com CH+/CH-", "player.c:8139"},
  {"aj_audio-lines", PLR_TOM_FEITO, "Sincronizado automaticamente: +1.250 s", "Sincronia do áudio", "player.c:8558"},
  {"aj_audio-lines", PLR_TOM_FEITO, "Velocidade corrigida (+4.271%). Sincronia: +1.250 s", "Sincronia do áudio", "player.c:8557"},
  {"aj_triangle-alert", PLR_TOM_FALHA, "Não sincronizou: 210 s mais longa. Pode ser outro episódio.", "Sincronia do áudio", "player.c:8574"},
  {"aj_triangle-alert", PLR_TOM_LIMITE, "Sincronia incerta. Veja as sugestões em Sincronia do áudio.", "Sincronia do áudio", "player.c:8577"},
  {"aj_triangle-alert", PLR_TOM_FALHA, "Não sincronizou sem baixar demais. Ajuste no menu de áudio.", "Sincronia do áudio", "player.c:8579"},
  {"aj_triangle-alert", PLR_TOM_FALHA, "Não sincronizou sozinha. Ajuste no menu de áudio.", "Sincronia do áudio (LG e Samsung)", "player.c:8581"},
  {"aj_audio-lines", PLR_TOM_LIMITE, "A scene the other version does not have: this file's own audio plays.", "Sincronia do áudio", "player.c:8588"},
  {"aj_audio-lines", PLR_TOM_FEITO, "O áudio da outra versão voltou (+1.250 s).", "Sincronia do áudio", "player.c:8589"},
  {"aj_triangle-alert", PLR_TOM_FALHA, "A sincronia se perdeu. Ajuste no menu de áudio.", "Sincronia do áudio (LG e Samsung)", "player.c:8591"},
  {"aj_audio-lines", PLR_TOM_LIMITE, "A outra versão termina aqui: o áudio deste arquivo continua", "Sincronia do áudio", "player.c:8596"},
  {"aj_audio-lines", PLR_TOM_FEITO, "Sincronia do áudio ajustada sozinha (+1.250 s).", "Sincronia do áudio", "player.c:8598"},
  {"aj_wifi-off", PLR_TOM_LIMITE, "The source slowed down: reconnecting…", "Áudio de outra versão", "player.c:8600"},
  {"aj_loader", PLR_TOM_LIMITE, "The other version downloads slowly: opening it again…", "Áudio de outra versão", "player.c:8602"},
  {"aj_triangle-alert", PLR_TOM_FALHA, "This version downloads too slowly. Pick another one in the audio menu.", "Áudio de outra versão", "player.c:8604"},
  {"aj_triangle-alert", PLR_TOM_FALHA, "This version doesn't respond. Pick another one in the audio menu.", "Áudio de outra versão", "player.c:8608"},
  {"aj_audio-lines", PLR_TOM_LIMITE, "O áudio da outra versão falhou antes. Tocando o original.", "Áudio de outra versão", "player.c:8610"},
  {"aj_triangle-alert", PLR_TOM_LIMITE, "This version plays at another speed: the sync corrects it.", "Áudio de outra versão", "player.c:8629"},
  {"aj_triangle-alert", PLR_TOM_LIMITE, "Esta versão é 24 s mais longa (outro corte): a sincronia pode variar.", "Áudio de outra versão", "player.c:8629"},
  {"aj_audio-lines", PLR_TOM_INFO, "Scanning the sync again: subtitles, then about 2 min of audio", "Sincronia do áudio", "faixas.c:2801"},
  {"aj_audio-lines", PLR_TOM_INFO, "Mudança de sincronia cancelada: +1.250 s", "Sincronia do áudio", "faixas.c:2823"},
  {"aj_audio-lines", PLR_TOM_INFO, "Escaneamento parado: o deslocamento atual fica", "Sincronia do áudio", "faixas.c:2870"},
  {"aj_audio-lines", PLR_TOM_INFO, "Matching the audio automatically… (about 2 min)", "Sincronia do áudio", "faixas.c:2882"},
  {"aj_audio-lines", PLR_TOM_FEITO, "Sincronia do áudio salva: +1.250 s", "Sincronia do áudio", "faixas.c:2888"},
};
static void toastsRodar(const Toast *t, int n) {
  for (int i = 0; i < n; i++) {
    if (!vez()) continue;
    playerCena();
    player_toast_ex(i18n(t[i].texto), 9000u, t[i].icone, t[i].tom);
    assentar();
    // Os que levam número entram aqui já no molde pt.
    grava("", t[i].quando, t[i].fonte, 1);
  }
}
static void pedido(const char *nome, const char *quando, const char *fonte, PlrIlhaPedido p) {
  if (!vez()) return;
  playerCena();
  for (int i = 0; i < 24; i++) { plrilha_pedir(&p); passo(84); }
  grava(nome, quando, fonte, 1);
}
#define P(quando, fonte, ...) pedido("", quando, fonte, (PlrIlhaPedido){.semFim = 1, .aberta = 1, __VA_ARGS__})
static void playerEstados(void) {
  snprintf(secao, sizeof secao, "12 Player: estados");
  if (vez()) { playerCena(); player_shot_estado(agora, 900.f, 3600.f, 1, 0, 0, 0); assentar(); grava("Hora e fim", "Controles do player na tela", "plrilha.c", 1); }
  pedido("Pausado", "Tela de pausa", "pausao.c:966", (PlrIlhaPedido){.icone = "aj_pause", .texto = "Pausado"});
  for (int m = 0; m < PLR_ASP_N; m++) if (vez()) { playerCena(); player_shot_toast(agora, NULL, NULL, 0, m); assentar(); grava("Proporção", "Tecla de proporção: os pontos dizem a posição no ciclo", "player.c:12254", 1); }
  P("Voltou ao vídeo que estava pausado atrás", "player.c:12071", .respira = 1, .texto = "Retomando…");
  P("Trocou de canal", "player.c:12092", .respira = 1, .texto = "Globo · Sintonizando…");
  P("Áudio de outra versão a caminho", "player.c:12062", .respira = 1, .texto = "Carregando…", .direita = "Áudio de outra versão");
  P("Fonte com DTS", "player.c:12046", .icone = "dts", .texto = "Áudio DTS nativo");
  P("Fonte com DTS", "player.c:12046", .icone = "dts", .texto = "Áudio DTS convertido nesta TV");
  P("Fonte com DTS", "player.c:12046", .icone = "dts", .corIcone = PLR_TOM_FALHA, .texto = "Não deu para converter o áudio DTS");
  P("Fonte com DTS", "player.c:12046", .icone = "dts", .corIcone = PLR_TOM_FALHA, .texto = "Esta TV não toca áudio DTS");
  P("Miniaturas feitas no aparelho (Android)", "player.c:12055", .icone = "aj_film", .texto = "Miniaturas iniciadas");
  P("Miniaturas feitas no aparelho (Android)", "player.c:12055", .icone = "aj_film", .texto = "Miniaturas 50%");
  P("Miniaturas feitas no aparelho (Android)", "player.c:12055", .icone = "aj_film", .texto = "Miniaturas geradas");
  P("Miniaturas feitas no aparelho (Android)", "player.c:12055", .icone = "aj_film", .texto = "Miniaturas em cache");
  P("Sense consertou durante o vídeo", "ilhasinais.c:589", .icone = "aj_sparkles", .corIcone = PLR_TOM_FEITO, .video = 1, .texto = FT_VOLTOU_A_TOCAR);
  snprintf(secao, sizeof secao, "13 Player: avisos");
  toastsRodar(toasts, (int)(sizeof toasts / sizeof toasts[0]));
  snprintf(secao, sizeof secao, "14 Player: áudio e legenda");
  toastsRodar(faixasT, (int)(sizeof faixasT / sizeof faixasT[0]));
}

int main(int argc, char **argv) {
  assert(argc == 2);
  setvbuf(stdout, NULL, _IOLBF, 0);
  saida = argv[1];
  if (getenv("NV_PARTE")) assert(sscanf(getenv("NV_PARTE"), "%d/%d", &parteI, &parteN) == 2 && parteN > 0 && parteI < parteN);
  artes_iniciar();
  char arq[600];
  snprintf(arq, sizeof arq, "%s/catalogo-%02d.tsv", saida, parteI);
  manifesto = fopen(arq, "w"); assert(manifesto);
  motion = stderr;
  const char *dados = getenv("NUVIO_DADOS"); assert(dados);
  dados_iniciar(dados);
  assert(dados_gravar("aparencia-20.txt", "1\n"));
  assert(dados_gravar("perfis.txt", "1\t0\t1\t0\t#4831A1\tMaya\t\t\t0\n2\t1\t0\t0\t#1E88E5\tJake\t\t\t0\n"));
  assert(dados_gravar("perfil.txt", "1\n"));
  perfis_carregar_ativo();
  ajustesArquivo("");
  layout_modo_definir(0);
  assert(layout_tv_ativo() && ajustes_idioma() == IDIOMA_PT);
  app_shot_sessao_pronta();
  layout_tela_definir(SHOT_W, SHOT_H);
  shot = fluxo00_shot_iniciar("Catálogo da Ilha");
  gfx_escala_ui_definir(1.f); gfx_escala_txt_definir(1.f);
  gfx_icones_dir("deploy/app/art");
  assert(gfx_snap_iniciar(SHOT_W, SHOT_H));
  assert(menu_iniciar());
  const char *const artes[] = {clara, azul, escura, nevoa, social, estreia, poster, posterDuna, posterSocial, logoAzul, logoEstreia, logoSocial, logoClara};
  for (size_t i = 0; i < sizeof artes / sizeof artes[0]; i++) if (artes[i][0]) carregarArte(artes[i]);
  semearCatalogo();

  repouso(); andamento(); cartoesPt();
  snprintf(secao, sizeof secao, "4 Avisos: conexão, conta e add-ons"); CURTOS(conexao);
  snprintf(secao, sizeof secao, "5 Avisos: títulos, agenda e diário"); ricosTitulo(); CURTOS(titulo);
  snprintf(secao, sizeof secao, "6 Avisos: amigos e Assistir Juntos"); ricosSocial(); CURTOS(social_);
  snprintf(secao, sizeof secao, "7 Avisos: travas de série"); ricosTravas(); CURTOS(travas);
  snprintf(secao, sizeof secao, "8 Avisos: Sense"); ricosSense(); CURTOS(sense);
  snprintf(secao, sizeof secao, "9 Avisos: app, TV, celular e Ajustes"); ricosAparelho(); CURTOS(aparelho);
  perguntas(); acoes(); playerEstados();
  fclose(manifesto);
  fluxo00_shot_fechar(shot);
  printf("ilha_catalogo_shot: ok, %d imagens de %d casos\n", gravados, seq);
  return 0;
}
