// DIGITAR PELO CELULAR (Fluxo 08, pranchas uuS9y, q5kum, Uised, RaWFO, v4eAP, eSuv4, laXdo e
// f4ksgj; spec/CELULAR.md): a TV chama o celular pareado, ele abre o campo e o texto pousa
// aqui. Uma folha so, com fases, no lugar do teclado da TV enquanto esta aberta.
//
// O caminho do texto ja existia: a TV publica o campo aberto (companion_cofre.inc) e o
// celular devolve o valor cifrado de ponta a ponta. O servidor so repassa. Nada do que foi
// escrito vai para o registro. Sem conta, sem internet ou em perfil infantil, a folha nao
// abre e o teclado segue com o QR da rede de casa.
#ifndef NV_TECLADOCEL_H
#define NV_TECLADOCEL_H
void tecladocel_ligar(void);                    // app.c, uma vez
int  tecladocel_aberta(void);
int  tecladocel_conectado(void);                // 1 = celular pareado pronto para receber texto
void tecladocel_remetente(const char *nome);    // quem mandou o proximo texto
#ifdef NV_TESTE_TECLADOCEL
const char *tecladocel_teste_fase(void);
int  tecladocel_teste_acao(void);               // a acao em foco
#endif
#endif
