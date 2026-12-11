// Header-only clock + active profile badge adapter for modal21_cabecalho().
#ifndef NV_MODAL21_TOPO_H
#define NV_MODAL21_TOPO_H
#include "modal21.h"
#include "horafmt.h"
#include "perfis.h"
#include "idioma.h"
#include <stddef.h>
#include <time.h>

static inline unsigned modal21_hex_nib_(char c) {
  if (c >= '0' && c <= '9') return (unsigned)(c - '0');
  if (c >= 'a' && c <= 'f') return (unsigned)(c - 'a' + 10);
  if (c >= 'A' && c <= 'F') return (unsigned)(c - 'A' + 10);
  return 0u;
}

static inline unsigned modal21_cor_hex_(const char *hex) {
  if (!hex || hex[0] != '#') return NV_C_AVATAR_VIOLET;
  for (int i = 1; i <= 6; i++) {
    char c = hex[i];
    int ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
    if (!ok) return NV_C_AVATAR_VIOLET;
  }
  unsigned r = (modal21_hex_nib_(hex[1]) << 4) | modal21_hex_nib_(hex[2]);
  unsigned g = (modal21_hex_nib_(hex[3]) << 4) | modal21_hex_nib_(hex[4]);
  unsigned b = (modal21_hex_nib_(hex[5]) << 4) | modal21_hex_nib_(hex[6]);
  return (r << 24) | (g << 16) | (b << 8) | 255u;
}

static inline void modal21_perfil_badge_(char *ini, size_t tam, unsigned *corOut) {
  if (ini && tam) ini[0] = 0;
  if (corOut) *corOut = NV_C_AVATAR_VIOLET;
  const ContaPerfil *p = perfis_item_ativo();
  if (!p) return;
  if (corOut) *corOut = modal21_cor_hex_(p->corHex);
  if (p->nome[0] && ini && tam >= 2) {
    unsigned char c0 = (unsigned char)p->nome[0];
    if (c0 < 0x80u) {
      if (c0 >= 'a' && c0 <= 'z') c0 = (unsigned char)(c0 - 'a' + 'A');
      ini[0] = (char)c0;
      ini[1] = 0;
    } else {
      size_t n = 1;
      while (n < 4 && (n + 1) < tam && ((unsigned char)p->nome[n] & 0xC0u) == 0x80u) n++;
      for (size_t i = 0; i < n; i++) ini[i] = p->nome[i];
      ini[n] = 0;
    }
  }
}

static inline float modal21_cabecalho_relogio(GfxRect box, float padX, float topoY,
                                              const char *titulo, float a) {
  char hora[16] = "";
  char ini[8] = "";
  unsigned corBadge = NV_C_AVATAR_VIOLET;
  hora_tela_t(hora, sizeof hora, time(NULL));
  modal21_perfil_badge_(ini, sizeof ini, &corBadge);
  return modal21_cabecalho(box, padX, topoY, titulo, hora, ini, corBadge, a);
}


static inline void modal21_desenhar_erro(GfxRect box, const char *titulo, const char *mensagem,
                                         int foco, float a) {
  char hora[16] = "";
  char ini[8] = "";
  unsigned corBadge = NV_C_AVATAR_VIOLET;
  hora_tela_t(hora, sizeof hora, time(NULL));
  modal21_perfil_badge_(ini, sizeof ini, &corBadge);
  modal21_desenhar_erro_rotulos(box, (titulo && titulo[0]) ? titulo : i18n("Erro"),
                                mensagem, hora, ini, corBadge,
                                i18n("Tentar de novo"), i18n("Fechar"), foco, a);
}

#endif
