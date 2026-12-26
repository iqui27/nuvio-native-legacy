/* Compilar junto de src/farolescolha.c na revisão indicada em SENSE.md. */
#include "farolescolha.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    const int minutos[] = {0, 45, 90, 91, 105, 180};
    FarolEscCand candidatos[6];
    FarolEsc e;
    for (int i=0;i<6;i++){
        FarolEscFatos f={.id=i,.minutos=minutos[i]};
        farolescolha_cand_de(&candidatos[i],&f);
    }
    farolescolha_iniciar(&e,candidatos,6,NULL);
    assert(farolescolha_pergunta(&e)==FESC_TEMPO);
    assert(farolescolha_responder_minutos(&e,90));
    assert(e.vivo[0] && e.vivo[1] && e.vivo[2] && !e.vivo[3]);
    assert(farolescolha_vivos(&e)==3);
    assert(farolescolha_voltar(&e) && !e.limiteMin);
    assert(farolescolha_vivos(&e)==6);
    assert(farolescolha_pular(&e) && e.orig[FESC_TEMPO]==FESC_ORIG_NADA);
    assert(farolescolha_voltar(&e));
    assert(farolescolha_responder_minutos(&e,0));
    assert(e.orig[FESC_TEMPO]==FESC_ORIG_PESSOA && e.limiteMin==0);
    assert(farolescolha_vivos(&e)==6);
    farolescolha_iniciar(&e,candidatos,2,NULL);
    assert(farolescolha_terminou(&e));
    FarolEscResultado r;
    farolescolha_resultado(&e,&r);
    assert(r.n==2);
    puts("O7 OK");
    return 0;
}
