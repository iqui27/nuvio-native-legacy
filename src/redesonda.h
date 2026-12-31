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

#endif
