#ifndef NV_REDESONDA_H
#define NV_REDESONDA_H

// A INTERNET CAIU OU FOI A FONTE? Com o filme tocando o trafego vai a um host
// so, e redesaude.h exige falha em dois: a queda no meio do filme nunca chegava
// a "sem internet", e a volta dela so aparecia quando outra tela pedisse algo.
//
// Durante a travada, pergunta a dois enderecos publicos que o app ja usa, sem
// credencial nem dado da pessoa. A resposta vai ao detector pelo caminho comum
// de rede.c: qualquer HTTP diz "ha internet", falha de transporte conta.
#define REDESONDA_CADENCIA_MS 5000
#define REDESONDA_PRAZO_S 5
#define REDESONDA_ESPERA_MS 5000   // travada mais curta que isto nao pergunta

// Chamar a cada quadro da travada, no fio de desenho. Nao bloqueia: um fio por
// endereco, nunca dois para o mesmo.
void redesonda_passo(unsigned agora);

// Quantas perguntas ja tiveram resposta. Mudou = ha internet, seja qual for a via
// (libcurl ou o HTTP do sistema).
unsigned redesonda_respostas(void);

// Rede de casa ou provedor que bloqueia os dois enderecos nao e falta de
// internet: um add-on da pessoa que responde (qualquer HTTP) prova que ha.
// So a origem vai no pedido: o caminho do add-on pode levar a chave do debrid.
// Devolve 1 e escreve "https://host/" quando `base` serve de prova; endereco IP,
// nome da rede de casa e http ficam de fora (respondem com a internet fora).
int  redesonda_origem(const char *base, char *dst, unsigned tam);
// O add-on da proxima volta ("" = nenhum). Copiado; mesmo fio de redesonda_passo.
void redesonda_extra(const char *origem);
// 1 = o ultimo pedido a ele acabou sem resposta. Ler consome o aviso.
int  redesonda_extra_falhou(void);

#endif
