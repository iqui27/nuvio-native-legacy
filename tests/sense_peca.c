// As respostas do Sense sobre series, pessoas e sagas, com o TMDB trocado por JSON fixo.
//   bash tests/sense_peca.sh
#include "sensepeca.h"
#include "idiomacod.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int falhas, pedidos, semRede;
#define OK(c, ...) do { if (!(c)) { falhas++; printf("FALHA %s:%d ", __func__, __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
#define IGUAL(a, b) OK(!strcmp(a, b), "\"%s\" != \"%s\"", a, b)

// ---- o que o app fornece ----------------------------------------------------------
static int idioma = IDIOMA_PT;
int ajustes_idioma(void) { return idioma; }
const char *desc_tmdb_idioma(void) { return "pt-BR"; }
const char *desc_chave_tmdb(void) { return ""; }
char *rede_baixar(const char *u, int s) { (void)u; (void)s; return NULL; }
void desc_data_extenso(const char *iso, char *d, size_t n) {
  static const char *const M[] = { "janeiro", "fevereiro", "março", "abril", "maio", "junho", "julho", "agosto", "setembro", "outubro", "novembro", "dezembro" };
  int a, m, k;
  d[0] = 0;
  if (sscanf(iso, "%d-%d-%d", &a, &m, &k) == 3) snprintf(d, n, a == 2026 ? "%d de %s" : "%d de %s de %d", k, M[m - 1], a);
}
static int vistoAte;   // episodios 1..vistoAte da primeira temporada
int vistoep_estado(const char *imdb, int t, int e) { return !strcmp(imdb, "tt100") && t == 1 && e <= vistoAte; }

// ---- a rede ----------------------------------------------------------------------
#define F(id, nome, data, nota, votos) "{\"id\":" #id ",\"media_type\":\"movie\",\"title\":\"" nome "\",\"release_date\":\"" data "\",\"vote_average\":" #nota ",\"vote_count\":" #votos ",\"poster_path\":\"/p" #id ".jpg\",\"character\":\"Alguém\",\"order\":0}"
static const struct { const char *cam, *json; } R[] = {
  { "/search/multi?include_adult=false&query=silo", "{\"results\":[{\"id\":10,\"media_type\":\"tv\",\"name\":\"Silo\",\"first_air_date\":\"2023-05-04\",\"vote_average\":8.1,\"vote_count\":900,\"backdrop_path\":\"/f.jpg\",\"poster_path\":\"/p.jpg\"}]}" },
  { "/tv/10?append_to_response=external_ids", "{\"id\":10,\"name\":\"Silo\",\"status\":\"Returning Series\",\"number_of_seasons\":2,\"number_of_episodes\":5,\"episode_run_time\":[50],"
    "\"next_episode_to_air\":{\"season_number\":2,\"episode_number\":1,\"air_date\":\"2027-01-08\",\"name\":\"SEGREDO\"},"
    "\"last_episode_to_air\":{\"season_number\":1,\"episode_number\":3,\"air_date\":\"2023-06-30\",\"runtime\":52},"
    "\"seasons\":[{\"season_number\":0,\"episode_count\":4},{\"season_number\":1,\"episode_count\":3},{\"season_number\":2,\"episode_count\":2}],\"external_ids\":{\"imdb_id\":\"tt100\"}}" },
  { "/tv/10?append_to_response=season/1,season/2", "{\"season/1\":{\"episodes\":[{\"episode_number\":1,\"name\":\"Liberdade\",\"air_date\":\"2023-05-04\",\"vote_average\":8.4,\"vote_count\":90,\"runtime\":60,\"still_path\":\"/s1.jpg\"},"
    "{\"episode_number\":2,\"name\":\"SEGREDO\",\"air_date\":\"2023-05-05\",\"vote_average\":9.1,\"vote_count\":90,\"runtime\":50,\"still_path\":\"/s2.jpg\"},"
    "{\"episode_number\":3,\"name\":\"SEGREDO\",\"air_date\":\"2023-06-30\",\"vote_average\":7.0,\"vote_count\":90}]},\"season/2\":{\"episodes\":[{\"episode_number\":1,\"name\":\"SEGREDO\",\"air_date\":\"2027-01-08\",\"vote_average\":10,\"vote_count\":90}]}}" },
  { "/tv/10/credits", "{\"cast\":[{\"id\":1,\"name\":\"Rebecca Ferguson\",\"character\":\"Juliette Nichols\",\"profile_path\":\"/a.jpg\"},{\"id\":2,\"name\":\"Common\",\"character\":\"Sims\",\"profile_path\":\"/b.jpg\"},{\"id\":3,\"name\":\"Tim Robbins\",\"character\":\"Bernard\",\"profile_path\":\"/c.jpg\"},{\"id\":4,\"name\":\"Sem Foto\",\"character\":\"Zelador\"}]}" },
  { "/tv/10/watch/providers", "{\"results\":{\"US\":{\"flatrate\":[{\"provider_name\":\"Outra\"}]},\"BR\":{\"flatrate\":[{\"provider_name\":\"Apple TV+\"}],\"buy\":[{\"provider_name\":\"Loja\"}],\"rent\":[{\"provider_name\":\"Loja\"}]}}}" },
  { "/search/multi?include_adult=false&query=parada", "{\"results\":[{\"id\":11,\"media_type\":\"tv\",\"name\":\"Parada\",\"vote_count\":9}]}" },
  { "/tv/11?append_to_response=external_ids", "{\"status\":\"Returning Series\",\"next_episode_to_air\":null,\"last_episode_to_air\":{\"season_number\":3,\"episode_number\":8,\"air_date\":\"2026-02-01\"},\"external_ids\":{\"imdb_id\":\"tt101\"}}" },
  { "/tv/11/watch/providers", "{\"results\":{}}" }, { "/tv/11/credits", "{\"cast\":[]}" },
  { "/tv/11?append_to_response=season/1", "{}" },
  { "/search/person?include_adult=false&query=tom+hanks", "{\"results\":[{\"id\":31,\"name\":\"Tom Hanks\",\"popularity\":30,\"profile_path\":\"/t.jpg\",\"known_for\":[{\"id\":21,\"media_type\":\"movie\",\"title\":\"Forrest Gump\"}]}]}" },
  { "/search/person?include_adult=false&query=meg+ryan", "{\"results\":[{\"id\":32,\"name\":\"Meg Ryan\",\"popularity\":9,\"profile_path\":\"/m.jpg\"}]}" },
  { "/search/person?include_adult=false&query=chris", "{\"results\":[{\"id\":41,\"name\":\"Chris Evans\",\"popularity\":20,\"profile_path\":\"/1.jpg\",\"known_for\":[{\"id\":1,\"media_type\":\"movie\",\"title\":\"Capitão América\"}]},{\"id\":42,\"name\":\"Chris Pratt\",\"popularity\":18,\"profile_path\":\"/2.jpg\"},{\"id\":43,\"name\":\"Chris Ninguém\",\"popularity\":0.1,\"profile_path\":\"/3.jpg\"}]}" },
  { "/search/person?include_adult=false&query=ninguem", "{\"results\":[]}" },
  { "/person/31/combined_credits", "{\"cast\":[" F(21, "Forrest Gump: O Contador de Histórias", "1994-06-23", 8.47, 28000) "," F(22, "Toy Story", "1995-10-30", 7.9, 18000) "," F(23, "O Resgate do Soldado Ryan", "1998-07-24", 8.2, 16000) "," F(24, "Mensagem Para Você", "1998-12-18", 6.6, 2500) "," F(25, "Estreia Futura", "2027-05-01", 0, 0)
    ",{\"id\":26,\"media_type\":\"tv\",\"name\":\"Conversa\",\"first_air_date\":\"2000-01-01\",\"character\":\"Self\",\"episode_count\":9,\"vote_count\":9000,\"vote_average\":9.9},{\"id\":28,\"media_type\":\"tv\",\"name\":\"Tropa\",\"first_air_date\":\"2001-01-01\",\"character\":\"Oficial (uncredited)\",\"episode_count\":10,\"vote_count\":9000,\"vote_average\":9.8,\"poster_path\":\"/x.jpg\"},{\"id\":29,\"media_type\":\"movie\",\"title\":\"Aves\",\"release_date\":\"2026-07-02\",\"character\":\"Narrator (voice)\",\"genre_ids\":[36,99],\"vote_count\":9000,\"vote_average\":9.7,\"poster_path\":\"/y.jpg\"}],\"crew\":[{\"id\":28,\"media_type\":\"tv\",\"name\":\"Tropa\",\"first_air_date\":\"2001-01-01\",\"job\":\"Director\",\"episode_count\":1,\"vote_count\":9000,\"vote_average\":9.8,\"poster_path\":\"/x.jpg\"},{\"id\":27,\"media_type\":\"movie\",\"title\":\"The Wonders\",\"release_date\":\"1996-09-13\",\"job\":\"Director\",\"vote_average\":7.0,\"vote_count\":1500,\"poster_path\":\"/w.jpg\"}]}" },
  { "/person/32/combined_credits", "{\"cast\":[" F(24, "Mensagem Para Você", "1998-12-18", 6.6, 2500) "],\"crew\":[]}" },
  { "/person/41/combined_credits", "{\"cast\":[" F(51, "Capitão América", "2011-07-22", 7.0, 21000) "],\"crew\":[]}" },
  { "/person/1/combined_credits", "{\"cast\":[" F(61, "Duna", "2021-09-15", 7.8, 12000) "],\"crew\":[]}" },
  { "/person/31", "{\"birthday\":\"1956-07-09\",\"deathday\":null,\"place_of_birth\":\"Concord, California\"}" },
  { "/search/multi?include_adult=false&query=anel", "{\"results\":[{\"id\":71,\"media_type\":\"movie\",\"title\":\"Anel\",\"release_date\":\"2001-12-18\",\"vote_count\":20000}]}" },
  { "/movie/71", "{\"runtime\":178,\"imdb_id\":\"tt71\",\"belongs_to_collection\":{\"id\":7}}" }, { "/movie/72", "{\"runtime\":179,\"imdb_id\":\"tt72\"}" },
  { "/collection/7", "{\"name\":\"Anel\",\"parts\":[{\"id\":72,\"title\":\"Anel: As Duas Torres\",\"release_date\":\"2002-12-18\"},{\"id\":71,\"title\":\"Anel: A Sociedade\",\"release_date\":\"2001-12-18\"}]}" },
  { "/movie/71?append_to_response=credits", "{\"credits\":{\"crew\":[]}}" },
  { "/movie/71?append_to_response=external_ids,keywords,release_dates", "{\"budget\":0,\"revenue\":0,\"keywords\":{\"keywords\":[{\"name\":\"based on novel or book\"}]}}" },
  { "/movie/71?append_to_response=external_ids,release_dates", "{\"status\":\"Released\"}" },
};
static char *baixar(const char *cam) {
  char c[400]; size_t i;
  pedidos++;
  if (semRede) return NULL;
  for (i = 0; cam[i] && i + 1 < sizeof c; i++) c[i] = cam[i] >= 'A' && cam[i] <= 'Z' ? (char)(cam[i] + 32) : cam[i];
  c[i] = 0;
  for (i = 0; i < sizeof R / sizeof *R; i++) if (!strcmp(R[i].cam, c)) return strdup(R[i].json);
  if (!strstr(c, "external_ids")) printf("(sem dado para %s)\n", c);
  return NULL;
}

static PecaResposta r;
static int pergunta(const char *frase) {
  PecaPedido p;
  PecaAmbiente a = { "2026-12-28", "BR", NULL, NULL, NULL };
  int tem = r.tipo != 0;
  PecaPedido antes = r.pedido;
  if (!sensepeca_entender(frase, tem ? &antes : NULL, &p)) { OK(0, "nao entendeu: %s", frase); memset(&r, 0, sizeof r); return 0; }
  pedidos = 0;
  return sensepeca_responder(&p, &a, &r);
}
static void limpa(void) { memset(&r, 0, sizeof r); }
static int temTexto(const char *s) { return memmem(&r, sizeof r, s, strlen(s)) != NULL; }

static void datas(void) {
  limpa(); OK(pergunta("quando sai o próximo episódio de Silo"), "sem resposta");
  IGUAL(r.linha, "8 de janeiro de 2027"); IGUAL(r.apoio, "Sexta-feira, com a estreia da segunda temporada."); IGUAL(r.grande, "11"); IGUAL(r.unidade, "dias");
  IGUAL(r.cena.imdb, "tt100"); OK(r.bot[0].acao == PCA_AVISAR && r.nBot == 2, "botoes"); OK(!temTexto("SEGREDO"), "nome do episodio vazou");
  OK(r.proxT == 2 && r.proxE == 1 && !strcmp(r.dataProx, "2027-01-08"), "dados do aviso");
  OK(pedidos == 2, "%d pedidos", pedidos);
  limpa(); OK(pergunta("quando sai o próximo episódio de Parada"), "sem resposta");
  IGUAL(r.linha, "Ainda sem data"); IGUAL(r.grande, ""); OK(r.bot[0].acao == PCA_AVISAR_SAIR, "avisar quando sair");
  limpa(); OK(pergunta("Parada foi cancelada?"), "sem resposta"); IGUAL(r.linha, "A série continua");
  { PecaLocal l = { "tt100", "Silo", "", "", "Returning Series", "2026-12-29", "", 2, 3 };
    PecaPedido p; PecaResposta o;
    memset(&p, 0, sizeof p); p.quer = PQ_DATA;
    pedidos = 0;
    OK(sensepeca_data_local(&p, &l, "2026-12-28", &o), "agenda"); IGUAL(o.linha, "Sai amanhã"); IGUAL(o.unidade, "dia"); OK(!o.rede && !pedidos, "usou a rede");
    l.dataProx = "2026-12-01"; OK(!sensepeca_data_local(&p, &l, "2026-12-28", &o), "data passada nao responde");
    l.status = "Ended"; l.dataProx = ""; OK(sensepeca_data_local(&p, &l, "2026-12-28", &o), "terminou"); IGUAL(o.linha, "A série terminou"); IGUAL(o.dado, ""); }
}
static void pessoas(void) {
  limpa(); OK(pergunta("quem faz Silo"), "sem resposta"); IGUAL(r.linha, "Rebecca Ferguson, Common e Tim Robbins"); OK(r.nItens == 3, "sem foto fica fora: %d", r.nItens);
  limpa(); OK(pergunta("quem faz a Juliette em Silo"), "sem resposta"); IGUAL(r.linha, "Rebecca Ferguson"); OK(r.tipo == PCT_PESSOA_TITULOS && r.nItens == 1, "titulos");
  limpa(); OK(pergunta("quem faz o Zorro em Silo"), "sem resposta"); IGUAL(r.linha, "Não achei Zorro no elenco"); OK(r.tipo == PCT_PESSOAS, "mostra o elenco");
  limpa(); OK(pergunta("quem faz Parada"), "sem resposta"); IGUAL(r.linha, "O elenco não foi informado");
  limpa(); OK(pergunta("quantos anos tem o Tom Hanks"), "sem resposta"); IGUAL(r.linha, "70 anos"); IGUAL(r.apoio, "Nasceu em 9 de julho de 1956.");
}
static void titulos(void) {
  limpa(); OK(pergunta("filmes com Tom Hanks"), "sem resposta");
  IGUAL(r.linha, "Forrest Gump tem a maior nota"); OK(r.tipo == PCT_CARTAZES && r.nItens == 5, "%d itens", r.nItens); OK(!temTexto("Conversa") && !temTexto("Tropa") && !temTexto("Aves") && !temTexto("Estreia Futura"), "entrou o que nao devia");
  IGUAL(r.item[0].sub, "1994 · 8,5"); OK(pedidos == 2, "%d pedidos", pedidos);
  OK(pergunta("e os mais recentes?"), "continuacao"); OK(strstr(r.linha, "é o mais recente") != NULL, "%s", r.linha);
  limpa(); OK(pergunta("filmes com Tom Hanks e Meg Ryan"), "sem resposta"); IGUAL(r.linha, "Mensagem Para Você"); OK(r.nPast == 2, "pastilhas"); IGUAL(r.past[0].sem, "filmes com Meg Ryan");
  limpa(); OK(pergunta("crie uma fileira com os melhores filmes do Tom Hanks"), "sem resposta");
  OK(r.tipo == PCT_FILEIRA && !r.linha[0] && !r.nBot, "a fileira ainda nao existe"); IGUAL(r.fileira, "Melhores de Tom Hanks");
  limpa(); OK(pergunta("filmes com o ator Chris"), "sem resposta"); IGUAL(r.linha, "Qual Chris?"); OK(r.nItens == 2, "%d opcoes", r.nItens);
  { PecaPedido p = r.pedido; PecaAmbiente a = { "2026-12-28", "BR", NULL, NULL, NULL };
    p.pessoaId = r.item[0].tmdb; snprintf(p.pessoa, sizeof p.pessoa, "%s", r.item[0].nome);
    r.nItens = 0; OK(sensepeca_responder(&p, &a, &r) || r.tipo == 0, "escolha"); }
}
static void series(void) {
  vistoAte = 1;
  limpa(); OK(pergunta("melhor episódio de Silo"), "sem resposta"); IGUAL(r.linha, "T1 E2, com nota 9,1"); OK(!temTexto("SEGREDO"), "contou o nome do que nao foi visto"); IGUAL(r.item[0].nome, "Liberdade"); IGUAL(r.bot[0].rot, "Assistir");
  limpa(); OK(pergunta("quanto falta para terminar Silo"), "sem resposta"); IGUAL(r.linha, "Faltam 2 episódios"); IGUAL(r.apoio, "Um por dia, você termina em 29 de dezembro."); OK(r.nTemp == 1 && r.temp[0].vistos == 1, "temporada que nao estreou fica fora"); IGUAL(r.item[0].nome, "Continuar em T1 E2");
  sensepeca_ritmo(&r, 2, "2026-12-28"); IGUAL(r.apoio, "Dois por dia, você termina em 28 de dezembro.");
  vistoAte = 3;
  limpa(); OK(pergunta("quanto falta para terminar Silo"), "sem resposta"); IGUAL(r.linha, "Você está em dia"); IGUAL(r.apoio, "Você viu todos os episódios que já saíram.");
}
static void obras(void) {
  limpa(); OK(pergunta("qual a ordem para ver Anel"), "sem resposta"); IGUAL(r.linha, "Comece por A Sociedade"); IGUAL(r.apoio, "São dois filmes, 5 h 57 no total."); IGUAL(r.item[1].rot, "2. As Duas Torres");
  limpa(); OK(pergunta("onde assistir Silo"), "sem resposta"); IGUAL(r.linha, "Apple TV+, com assinatura"); OK(!temTexto("Outra"), "servico de outro pais");
  limpa(); OK(pergunta("onde assistir Parada"), "sem resposta"); IGUAL(r.linha, "Fora dos serviços agora");
  limpa(); OK(pergunta("quanto custou Anel"), "sem resposta"); IGUAL(r.linha, "O valor não foi informado");
  limpa(); OK(pergunta("Anel é baseado em livro?"), "sem resposta"); IGUAL(r.linha, "É baseado em um livro");
}
// A varredura estatica nao cobre chaves escolhidas por indice ou condicao.
static void respostasEmIngles(void) {
  idioma = IDIOMA_EN;
  limpa();
  OK(pergunta("qual a ordem para ver Anel"), "sem resposta");
  IGUAL(r.apoio, "There are two films, 5 h 57 in total.");
  limpa();
  OK(pergunta("quando sai o próximo episódio de Silo"), "sem resposta");
  IGUAL(r.apoio, "Friday, with the second season premiere.");
  limpa();
  OK(pergunta("onde assistir Silo"), "sem resposta");
  IGUAL(r.item[0].sub, "Subscription");
  idioma = IDIOMA_PT;
}
static void escrita(void) {
  char a[40] = "tom hanks", b[40] = "ícaro da silva", c[40] = "Álvaro e ana";
  sensepeca_maiuscula(a, 0); IGUAL(a, "Tom hanks"); sensepeca_maiuscula(a, 1); IGUAL(a, "Tom Hanks");
  sensepeca_maiuscula(b, 1); IGUAL(b, "Ícaro da Silva"); sensepeca_maiuscula(c, 1); IGUAL(c, "Álvaro e Ana");
}
static int semTempo(void *u) { (void)u; return 0; }
static void rede(void) {
  PecaPedido p;
  PecaAmbiente a = { "2026-12-28", "BR", semTempo, NULL, NULL };
  semRede = 1; limpa(); OK(!pergunta("filmes com Tom Hanks"), "respondeu sem rede"); OK(r.tipo == PCT_NADA && !r.linha[0], "deixou resto");
  { int f = 0; PecaResposta s; PecaAmbiente b = { "2026-12-28", "BR", NULL, NULL, &f };
    sensepeca_entender("filmes com Tom Hanks", NULL, &p);
    OK(!sensepeca_responder(&p, &b, &r) && f == 1, "falha da rede nao foi contada: %d", f);
    sensepeca_sem_rede(&p, 1, &s); IGUAL(s.linha, "Sem internet agora"); OK(s.bot[0].acao == PCA_DENOVO && s.nBot == 1 && s.tipo && !strcmp(s.pedido.pessoa, p.pessoa), "tentar de novo guarda o pedido");
    sensepeca_sem_rede(&p, 0, &s); IGUAL(s.linha, "A resposta não chegou"); }
  semRede = 0;
  sensepeca_entender("filmes com Tom Hanks", NULL, &p); pedidos = 0;
  OK(!sensepeca_responder(&p, &a, &r) && !pedidos, "consultou depois do prazo");
}
int main(void) {
  sensepeca_teste_baixar = baixar;
  datas(); pessoas(); titulos(); series(); obras(); escrita(); rede();
  respostasEmIngles();
  printf("sense_peca: %s (%d falhas)\n", falhas ? "FALHA" : "ok", falhas);
  return falhas != 0;
}
