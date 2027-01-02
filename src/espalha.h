// ESPALHAR OS PASSOS DA PRIMEIRA HOME. Logo depois da troca de perfil muitos
// modulos percebem o perfil novo e abrem arquivos no mesmo quadro (~90 ms na
// TV de Mali-G52). Durante uma volta, cada grupo de passos roda num quadro
// so; fora dela todos rodam em todo quadro. So a regra, sem SDL (o teste usa
// este mesmo arquivo). Quem pode esperar, e quando, fica em app.c.
#ifndef NV_ESPALHA_H
#define NV_ESPALHA_H

typedef struct { int grupos, quadro; } Espalha;   // {0} = fechada

// Este quadro passa a ser o primeiro da volta: um quadro por grupo.
static inline void espalha_abrir(Espalha *e, int grupos) { e->grupos = grupos; e->quadro = 0; }
static inline void espalha_fechar(Espalha *e) { e->grupos = e->quadro = 0; }
static inline int  espalha_aberta(const Espalha *e) { return e->grupos > 0; }
// Uma vez por quadro. Depois do ultimo grupo a volta fecha sozinha.
static inline void espalha_quadro(Espalha *e) {
  if (e->grupos > 0 && ++e->quadro >= e->grupos) espalha_fechar(e);
}
static inline int espalha_vez(const Espalha *e, int grupo) {
  return e->grupos <= 0 || e->quadro == grupo;
}
#endif
