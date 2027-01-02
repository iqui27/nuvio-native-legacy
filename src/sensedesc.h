// O SENSE NA TELA DE DESCANSO (vitrine com a fonte "Escolhas do Sense"). No escuro o fio desenha
// o MOTIVO de um titulo; a cena se abre da ponta dele, diz uma frase e se recolhe no ponto onde
// nasce o fio seguinte. Nove desenhos, sorteados sem repetir o tipo em seguida:
//   fio     o que voce viu e quem liga          pausa    o minuto em que voce parou
//   nova    a temporada que chegou              curto    de agora ate a meia-noite
//   final   o anel de episodios quase fechado   melhor   as notas da sua lista
//   estreia uma lua por noite ate a data        ano      a volta de doze meses
//   ceu     a cada cinco, os cinco para escolher
// So entra titulo com prova (Diario, progresso, lista, Agenda). Sem nenhum, quem chama mostra a
// vitrine comum. Implementacao em sensepag_descanso.inc.
#ifndef NV_SENSEDESC_H
#define NV_SENSEDESC_H
int  sensedesc_entrar(unsigned semente);   // quantas cenas ha; 0 = nada com motivo (ou perfil restrito)
void sensedesc_quadro(float dt);
void sensedesc_desenhar(float a, int okVale);
void sensedesc_sair(void);
int  sensedesc_ativo(void);
void sensedesc_tecla(int dir);             // -1 / +1: passa a cena (ou anda no ceu), sem acordar
int  sensedesc_tipo(void);                 // 1..9 na ordem acima; 0 = parado
void sensedesc_ok(void);                   // o pedido sai por sensepag_pediu
// PURA (teste): a ordem sorteada de `n` cenas pelos tipos delas; escreve indices em `ordem`.
void sensedesc_sortear(const int *tipo, int n, unsigned semente, int *ordem);
#endif
