// A frase vira o pedido certo, e o que nao e pergunta destas familias passa reto.
#include "../src/sensepeca.h"
#include <stdio.h>
#include <string.h>
static int falhas;
typedef struct { const char *f; int quer; const char *obra, *pes, *pes2, *papel; int fato; } T;
static void um(const T *t, const PecaPedido *a) {
  PecaPedido p;
  int r = sensepeca_entender(t->f, a, &p);
  if (r != (t->quer != 0) || p.quer != t->quer || strcmp(p.obra, t->obra ? t->obra : "") || strcmp(p.pessoa, t->pes ? t->pes : "") ||
      strcmp(p.pessoa2, t->pes2 ? t->pes2 : "") || strcmp(p.papel, t->papel ? t->papel : "") || (t->fato && (p.quer == PQ_EQUIPE ? p.equipe : p.fato) != t->fato)) {
    printf("FALHA «%s» -> quer=%d obra=[%s] p=[%s] q=[%s] r=[%s] fato=%d eq=%d\n", t->f, p.quer, p.obra, p.pessoa, p.pessoa2, p.papel, p.fato, p.equipe);
    falhas++;
  }
}
int main(void) {
  static const T t[] = {
    { "Qual a data do próximo episódio da série Silo?", PQ_DATA, "Silo", 0, 0, 0, 0 },
    { "Quando sai o próximo episódio de Silo?", PQ_DATA, "Silo", 0, 0, 0, 0 },
    { "quando volta Ruptura", PQ_DATA, "Ruptura", 0, 0, 0, 0 },
    { "Quando estreia a nova temporada de The Last of Us?", PQ_DATA, "The Last of Us", 0, 0, 0, 0 },
    { "que dia sai o novo episódio de Pluribus", PQ_DATA, "Pluribus", 0, 0, 0, 0 },
    { "já saiu o episódio de hoje de Silo?", PQ_DATA, "Silo", 0, 0, 0, 0 },
    { "quanto falta para o próximo episódio de Silo", PQ_DATA, "Silo", 0, 0, 0, 0 },
    { "quando lança Duna: Parte Três", PQ_DATA, "Duna: Parte Três", 0, 0, 0, 0 },
    { "when is the next episode of Severance", PQ_DATA, "Severance", 0, 0, 0, 0 },
    { "when does Silo come back", PQ_DATA, "Silo", 0, 0, 0, 0 },
    { "¿Cuándo sale el próximo episodio de Silo?", PQ_DATA, "Silo", 0, 0, 0, 0 },
    { "Wann kommt die nächste Folge von Silo?", PQ_DATA, "Silo", 0, 0, 0, 0 },
    { "Ruptura foi cancelada?", PQ_SITUACAO, "Ruptura", 0, 0, 0, 0 },
    { "vai ter outra temporada de Ruptura?", PQ_SITUACAO, "Ruptura", 0, 0, 0, 0 },
    { "Round 6 vai ter mais uma temporada?", PQ_SITUACAO, "Round 6", 0, 0, 0, 0 },
    { "a série Fallout acabou?", PQ_SITUACAO, "Fallout", 0, 0, 0, 0 },
    { "Quem são os atores de Silo?", PQ_ELENCO, "Silo", 0, 0, 0, 0 },
    { "quem é o ator da série Reacher", PQ_ELENCO, "Reacher", 0, 0, 0, 0 },
    { "elenco de Duna", PQ_ELENCO, "Duna", 0, 0, 0, 0 },
    { "quem é o protagonista de Breaking Bad?", PQ_ELENCO, "Breaking Bad", 0, 0, 0, 0 },
    { "who is in Silo?", PQ_ELENCO, "Silo", 0, 0, 0, 0 },
    { "Quem faz a Juliette em Silo?", PQ_PAPEL, "Silo", 0, 0, "Juliette", 0 },
    { "que ator interpreta o Walter White em Breaking Bad", PQ_PAPEL, "Breaking Bad", 0, 0, "Walter White", 0 },
    { "who plays Juliette in Silo", PQ_PAPEL, "Silo", 0, 0, "Juliette", 0 },
    { "Quem dirigiu Duna?", PQ_EQUIPE, "Duna", 0, 0, 0, 0 },
    { "quem fez a música de Interestelar", PQ_EQUIPE, "Interestelar", 0, 0, 0, PEQ_MUSICA },
    { "quem criou a série Dark?", PQ_EQUIPE, "Dark", 0, 0, 0, PEQ_CRIACAO },
    { "Quais filmes o Tom Hanks fez?", PQ_FILMES, 0, "Tom Hanks", 0, 0, 0 },
    { "quais filmes o ator Wagner Moura fez", PQ_FILMES, 0, "Wagner Moura", 0, 0, 0 },
    { "filmes do Tom Hanks", PQ_FILMES, 0, "Tom Hanks", 0, 0, 0 },
    { "séries com Pedro Pascal", PQ_FILMES, 0, "Pedro Pascal", 0, 0, 0 },
    { "o filme mais recente do Tom Cruise", PQ_FILMES, 0, "Tom Cruise", 0, 0, 0 },
    { "filmes do Tom Hanks que eu ainda não vi", PQ_FILMES, 0, "Tom Hanks", 0, 0, 0 },
    { "o que não vi do Tom Hanks", PQ_FILMES, 0, "Tom Hanks", 0, 0, 0 },
    { "melhores filmes do Christopher Nolan", PQ_FILMES, 0, "Christopher Nolan", 0, 0, 0 },
    { "Filmes com Tom Hanks e Meg Ryan", PQ_FILMES, 0, "Tom Hanks", "Meg Ryan", 0, 0 },
    { "what movies has Tom Hanks been in", PQ_FILMES, 0, "Tom Hanks", 0, 0, 0 },
    { "crie uma fileira com o melhores filmes do ator Tom Hanks", PQ_FILEIRA, 0, "Tom Hanks", 0, 0, 0 },
    { "Fileira com os melhores do Tom Hanks", PQ_FILEIRA, 0, "Tom Hanks", 0, 0, 0 },
    { "crie uma fileira com os melhores filmes do Tom Hanks", PQ_FILEIRA, 0, "Tom Hanks", 0, 0, 0 },
    { "create a row with the best movies of Tom Hanks", PQ_FILEIRA, 0, "Tom Hanks", 0, 0, 0 },
    { "Qual o melhor episódio de Breaking Bad?", PQ_MELHOR_EP, "Breaking Bad", 0, 0, 0, 0 },
    { "Melhor episódio de Breaking Bad?", PQ_MELHOR_EP, "Breaking Bad", 0, 0, 0, 0 },
    { "Quanto falta para terminar Breaking Bad?", PQ_FALTA, "Breaking Bad", 0, 0, 0, 0 },
    { "Quanto falta de Breaking Bad?", PQ_FALTA, "Breaking Bad", 0, 0, 0, 0 },
    { "quantos episódios faltam para eu terminar The Bear", PQ_FALTA, "The Bear", 0, 0, 0, 0 },
    { "quantas temporadas tem Lost?", PQ_FALTA, "Lost", 0, 0, 0, PFATO_TEMPORADAS },
    { "Em que ordem ver O Senhor dos Anéis?", PQ_ORDEM, "O Senhor dos Anéis", 0, 0, 0, 0 },
    { "Ordem de O Senhor dos Anéis?", PQ_ORDEM, "O Senhor dos Anéis", 0, 0, 0, 0 },
    { "qual a ordem dos filmes de Star Wars", PQ_ORDEM, "Star Wars", 0, 0, 0, 0 },
    { "qual vem depois de Duna", PQ_ORDEM, "Duna", 0, 0, 0, 0 },
    { "Onde assistir Duna?", PQ_ONDE, "Duna", 0, 0, 0, 0 },
    { "em qual serviço está The Bear", PQ_ONDE, "The Bear", 0, 0, 0, 0 },
    { "Oppenheimer está na Netflix?", PQ_ONDE, "Oppenheimer", 0, 0, 0, 0 },
    { "quantos anos tem o Tom Hanks", PQ_PESSOA, 0, "Tom Hanks", 0, 0, 0 },
    { "de onde é a Fernanda Torres?", PQ_PESSOA, 0, "Fernanda Torres", 0, 0, PFATO_ORIGEM },
    { "quanto custou o filme Avatar", PQ_TITULO, "Avatar", 0, 0, 0, PFATO_CUSTO },
    { "Duna é baseado em quê?", PQ_TITULO, "Duna", 0, 0, 0, PFATO_BASE },
    { "Me diz, por favor, quando volta Ruptura?", PQ_DATA, "Ruptura", 0, 0, 0, 0 },
    // passa reto
    { "filmes de terror", 0, 0, 0, 0, 0, 0 }, { "quero um filme de ação curto", 0, 0, 0, 0, 0, 0 },
    { "séries de comédia dos anos 90", 0, 0, 0, 0, 0, 0 }, { "onde vejo minha lista", 0, 0, 0, 0, 0, 0 },
    { "onde mudo a legenda", 0, 0, 0, 0, 0, 0 }, { "aumenta o brilho", 0, 0, 0, 0, 0, 0 },
    { "melhores filmes de 2024", 0, 0, 0, 0, 0, 0 }, { "crie uma lista de ficção", 0, 0, 0, 0, 0, 0 },
    { "o que eu vejo hoje", 0, 0, 0, 0, 0, 0 }, { "onde parei em Silo", 0, 0, 0, 0, 0, 0 },
    { "filmes para rir", 0, 0, 0, 0, 0, 0 }, { "crie uma fileira de terror", 0, 0, 0, 0, 0, 0 },
    { "algo parecido com Silo", 0, 0, 0, 0, 0, 0 }, { "", 0, 0, 0, 0, 0, 0 }, { "Silo", 0, 0, 0, 0, 0, 0 },
    { "quem está no sofá", 0, 0, 0, 0, 0, 0 }, { "me avise quando Silo voltar", 0, 0, 0, 0, 0, 0 },
    { "movies like Inception", 0, 0, 0, 0, 0, 0 }, { "filmes da Netflix", 0, 0, 0, 0, 0, 0 },
    { "quem é o assassino de Broadchurch", 0, 0, 0, 0, 0, 0 }, { "quem morre em Silo", 0, 0, 0, 0, 0, 0 } };
  static const T cp[] = {
    { "e as séries dele?", PQ_FILMES, 0, "Tom Hanks", 0, 0, 0 }, { "só os que não vi", PQ_FILMES, 0, "Tom Hanks", 0, 0, 0 },
    { "os mais recentes", PQ_FILMES, 0, "Tom Hanks", 0, 0, 0 }, { "quantos anos ele tem?", PQ_PESSOA, 0, "Tom Hanks", 0, 0, 0 },
    { "crie uma fileira com eles", PQ_FILEIRA, 0, "Tom Hanks", 0, 0, 0 } };
  static const T co[] = {
    { "e o elenco?", PQ_ELENCO, "Silo", 0, 0, 0, 0 }, { "e o próximo?", PQ_DATA, "Silo", 0, 0, 0, 0 },
    { "onde assistir?", PQ_ONDE, "Silo", 0, 0, 0, 0 }, { "filmes de terror", 0, 0, 0, 0, 0, 0 } };
  PecaPedido a, b;
  size_t i;
  for (i = 0; i < sizeof t / sizeof *t; i++) um(&t[i], NULL);
  sensepeca_entender("filmes do Tom Hanks", NULL, &a);
  for (i = 0; i < sizeof cp / sizeof *cp; i++) um(&cp[i], &a);
  sensepeca_entender("quando volta Silo", NULL, &b);
  for (i = 0; i < sizeof co / sizeof *co; i++) um(&co[i], &b);
  sensepeca_entender("só os que não vi", &a, &b);
  if (!b.naoVistos) { puts("FALHA filtro nao vistos"); falhas++; }
  sensepeca_entender("séries com Pedro Pascal", NULL, &b);
  if (b.midia != PMID_SERIE) { puts("FALHA midia"); falhas++; }
  sensepeca_entender("filmes do Tom Hanks que eu ainda não vi", NULL, &b);
  if (!b.naoVistos || b.midia != PMID_FILME) { puts("FALHA filtro na frase"); falhas++; }
  printf("sense_peca_frase: %s (%d falhas)\n", falhas ? "FALHA" : "ok", falhas);
  return falhas != 0;
}
