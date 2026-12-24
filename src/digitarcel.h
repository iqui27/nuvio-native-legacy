// OK NO BOTAO DO CELULAR (Busca e Spotlight), um caminho so:
//   1. ja ha celular pareado: chama ele e a ilha diz o que fazer;
//   2. nao ha: a folha de conectar (companionui_digitar.inc). Ao conectar, volta ao 1;
//   3. sem o servico de pareamento: o cartao com o QR da rede local, como antes.
// OK de novo logo depois do aviso abre a folha: e a saida de quem quer outro celular
// ou esta com o pareado longe.
#ifndef NV_DIGITARCEL_H
#define NV_DIGITARCEL_H
#include "celbotao.h"
#include "companion.h"
#include "companionui.h"
#include "idioma.h"
#include "ilha.h"
#include "layout.h"

#define DIGITARCEL_AVISO "digitar-celular"
#define DIGITARCEL_DENOVO_MS 12000u

static inline int digitarcel_chamar(void) {
  CompDispositivo d[COMP_MAX_DISPOSITIVOS];
  if (companion_dispositivos(d, COMP_MAX_DISPOSITIVOS) <= 0 && companion_conectado_n() <= 0) return 0;
  if (!companion_chamar_celular("", COMP_MOTIVO_BUSCA)) return 0;
  ilha_avisar(DIGITARCEL_AVISO, ILHA_INFO, "aj_smartphone", i18n("Abra o Nuvio no celular para digitar"), 6000u, 0);
  return 1;
}
static inline void digitarcel_ok(int dono, const char *onde, const char *tituloQr) {
  static Uint32 chamou;
  Uint32 agora = SDL_GetTicks();
  if (!(chamou && agora - chamou < DIGITARCEL_DENOVO_MS) && digitarcel_chamar()) { chamou = agora ? agora : 1u; return; }
  chamou = 0;
  if (companion_disponivel()) {
    if (layout_tv_ativo()) companionui_abrir_digitar(i18n(onde)); else companionui_abrir_parear();
  } else if (celb_digitar_disponivel()) celb_abrir(dono, tituloQr);
}
#endif
