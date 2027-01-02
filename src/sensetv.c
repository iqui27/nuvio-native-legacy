// NUVIO SENSE — coleta passiva da matriz da TV e proposta atomica (Onda 3 E).
// Sem armazenamento local por fio; zero logs de frase, perfil, URL ou host.
#include "sensetv.h"
#include "farolsonda.h"
#include "faroltexto.h"
#include "redesaude.h"
#include "sensesaude.h"
#include "video.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
#define NV_WEAK_ATTR __attribute__((weak_import))
#elif defined(__GNUC__) || defined(__clang__)
#define NV_WEAK_ATTR __attribute__((weak))
#else
#define NV_WEAK_ATTR
#endif

#if defined(__GNUC__) || defined(__clang__)
#pragma weak farolsonda_estado
#pragma weak rede_saude_offline
#pragma weak rede_hosts_ler
#pragma weak sensesaude_listar
#pragma weak video_dts_saida
#pragma weak video_tem_atmos
#pragma weak video_velocidade_bloqueada
#pragma weak ajustes_fonte_hdr
#pragma weak ajustes_fonte_prioridade
#pragma weak ajustes_sense_geracao
#endif

extern NV_WEAK_ATTR void stream_capacidades(int *hdr, int *dv, int *hevc, int *av1);
extern NV_WEAK_ATTR void stream_audio_capacidades(int *truehd, int *dts, int *dtshd, int *eac3, int *ac3);
#ifdef NV_WEBOS
extern NV_WEAK_ATTR const char *video_webos_hdr_observado(void);
#endif
extern NV_WEAK_ATTR void stream_farol_fatos(int *fonteDv, int *fonteHdr, int *fonteGBx10, int *fonteMbps,
                                            int *fonteDebrid, int *temOutraFonte, int *temFonteMenor,
                                            int *temFonteSemDv, int *temFonteSemDts, int *tvHdr,
                                            int *tvDv, int *vazaoMbps);
extern NV_WEAK_ATTR void tex_orcamento_info(int *mb, long *memTotal, int *fixo, int *slots);
extern NV_WEAK_ATTR int gpun_nivel(void);
extern NV_WEAK_ATTR int player_aberto(void);
extern NV_WEAK_ATTR int player_mini_ativo(void);
extern NV_WEAK_ATTR const char *i18n(const char *s);

static void copiarTxt(char *dst, size_t cap, const char *src) {
  size_t n;
  if (!dst || !cap) return;
  if (!src) { dst[0] = 0; return; }
  n = strlen(src);
  if (n >= cap) n = cap - 1;
  if (n) memcpy(dst, src, n);
  dst[n] = 0;
}

static void anexarItem(char *dst, size_t cap, const char *item) {
  size_t cur, add, need;
  if (!dst || !cap || !item || !item[0]) return;
  cur = strlen(dst);
  add = strlen(item);
  if (cur == 0) {
    copiarTxt(dst, cap, item);
    return;
  }
  need = cur + 3 + add;
  if (need >= cap) return;
  memcpy(dst + cur, " · ", 3);
  memcpy(dst + cur + 3, item, add);
  dst[need] = 0;
}

static const char *txtLoc(const char *chave) {
  const char *s;
  if (!chave) return "";
  s = i18n ? i18n(chave) : chave;
  return (s && s[0]) ? s : chave;
}

static void preencherResultado(SenseTvLinha *ln) {
  const char *chave = FT_SENSE_TV_NAO_MEDIDO;
  if (!ln) return;
  if (ln->estado == SENSE_TV_CONFIRMADO) chave = FT_SENSE_TV_CONFIRMADO;
  else if (ln->estado == SENSE_TV_INDISPONIVEL) chave = FT_SENSE_TV_INDISPONIVEL;
  copiarTxt(ln->resultado, sizeof ln->resultado, txtLoc(chave));
}

static void avaliarVideo(SenseTvLinha *ln, int hevc, int av1) {
  ln->cat = SENSE_TV_CAT_VIDEO;
  copiarTxt(ln->nome, sizeof ln->nome, txtLoc(FT_SENSE_TV_VIDEO));
  if (hevc > 0 || av1 > 0) {
    ln->estado = SENSE_TV_CONFIRMADO;
    ln->evidencia = SENSE_TV_EVID_BACKEND;
    if (hevc > 0) anexarItem(ln->valor, sizeof ln->valor, "HEVC");
    if (av1 > 0) anexarItem(ln->valor, sizeof ln->valor, "AV1");
    copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_TV_EVID_BACKEND));
  } else if (hevc == 0 && av1 == 0) {
    ln->estado = SENSE_TV_INDISPONIVEL;
    ln->evidencia = SENSE_TV_EVID_BACKEND;
    copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_TV_EVID_BACKEND));
  } else {
    ln->estado = SENSE_TV_NAO_MEDIDO;
    ln->evidencia = SENSE_TV_EVID_NENHUMA;
    copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_SAUDE_SEM_MEDIDA));
  }
  preencherResultado(ln);
}

static void avaliarHdrDv(SenseTvLinha *ln, int hdr, int dv) {
  ln->cat = SENSE_TV_CAT_HDR_DV;
  copiarTxt(ln->nome, sizeof ln->nome, txtLoc(FT_SENSE_TV_HDR_DV));
#ifdef NV_WEBOS
  if (hdr < 0 && dv < 0 && video_webos_hdr_observado) {
    const char *formato = video_webos_hdr_observado();
    if (formato) {
      ln->estado = SENSE_TV_CONFIRMADO;
      ln->evidencia = SENSE_TV_EVID_REPRODUCAO;
      copiarTxt(ln->valor, sizeof ln->valor, formato);
      copiarTxt(ln->resultado, sizeof ln->resultado, txtLoc("Formato no player"));
      copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_TV_EVID_REPRODUCAO));
      return;
    }
  }
#endif
  if (hdr > 0 || dv > 0) {
    ln->estado = SENSE_TV_CONFIRMADO;
    ln->evidencia = SENSE_TV_EVID_BACKEND;
    if (hdr > 0) anexarItem(ln->valor, sizeof ln->valor, "HDR");
    if (dv > 0) anexarItem(ln->valor, sizeof ln->valor, "Dolby Vision");
    copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_TV_EVID_BACKEND));
  } else if (hdr == 0 && dv == 0) {
    ln->estado = SENSE_TV_INDISPONIVEL;
    ln->evidencia = SENSE_TV_EVID_BACKEND;
    copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_TV_EVID_BACKEND));
  } else {
    ln->estado = SENSE_TV_NAO_MEDIDO;
    ln->evidencia = SENSE_TV_EVID_NENHUMA;
    copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_SAUDE_SEM_MEDIDA));
  }
  preencherResultado(ln);
}

static void avaliarAudio(SenseTvLinha *ln, int truehd, int dts, int dtshd, int eac3, int ac3) {
  ln->cat = SENSE_TV_CAT_AUDIO;
  copiarTxt(ln->nome, sizeof ln->nome, txtLoc(FT_SENSE_TV_AUDIO));
  if (truehd > 0 || dts > 0 || dtshd > 0 || eac3 > 0 || ac3 > 0) {
    ln->estado = SENSE_TV_CONFIRMADO;
    ln->evidencia = SENSE_TV_EVID_BACKEND;
    if (truehd > 0) anexarItem(ln->valor, sizeof ln->valor, "TrueHD");
    if (eac3 > 0) anexarItem(ln->valor, sizeof ln->valor, "E-AC-3");
    if (ac3 > 0) anexarItem(ln->valor, sizeof ln->valor, "AC-3");
    if (dtshd > 0) anexarItem(ln->valor, sizeof ln->valor, "DTS-HD");
    if (dts > 0) anexarItem(ln->valor, sizeof ln->valor, "DTS");
    copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_TV_EVID_BACKEND));
  } else if (truehd == 0 && dts == 0 && dtshd == 0 && eac3 == 0 && ac3 == 0) {
    ln->estado = SENSE_TV_INDISPONIVEL;
    ln->evidencia = SENSE_TV_EVID_BACKEND;
    copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_TV_EVID_BACKEND));
  } else {
    ln->estado = SENSE_TV_NAO_MEDIDO;
    ln->evidencia = SENSE_TV_EVID_NENHUMA;
    copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_SAUDE_SEM_MEDIDA));
  }
  preencherResultado(ln);
}

static void avaliarDtsAtmos(SenseTvLinha *ln, int truehd, int dts, int dtshd) {
  ln->cat = SENSE_TV_CAT_DTS_ATMOS;
  copiarTxt(ln->nome, sizeof ln->nome, txtLoc(FT_SENSE_TV_DTS_ATMOS));
#ifndef NV_WEBOS
  const char *dtsConv = video_dts_saida ? video_dts_saida() : NULL;
  int atmos = video_tem_atmos ? video_tem_atmos() : 0;
  int passthrough = video_velocidade_bloqueada ? video_velocidade_bloqueada() : 0;
  if (dtsConv && dtsConv[0]) {
    ln->estado = SENSE_TV_CONFIRMADO;
    ln->evidencia = SENSE_TV_EVID_CONVERSAO;
    copiarTxt(ln->valor, sizeof ln->valor, dtsConv);
    copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_TV_EVID_CONVERSAO));
  } else if (atmos > 0 && passthrough > 0) {
    ln->estado = SENSE_TV_CONFIRMADO;
    ln->evidencia = SENSE_TV_EVID_REPRODUCAO;
    copiarTxt(ln->valor, sizeof ln->valor, "Dolby Atmos (passthrough)");
    copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_TV_EVID_REPRODUCAO));
  } else
#endif
  if (dts > 0 || dtshd > 0 || truehd > 0) {
    ln->estado = SENSE_TV_CONFIRMADO;
    ln->evidencia = SENSE_TV_EVID_BACKEND;
    if (dtshd > 0) anexarItem(ln->valor, sizeof ln->valor, "DTS-HD");
    if (dts > 0) anexarItem(ln->valor, sizeof ln->valor, "DTS");
    if (truehd > 0) anexarItem(ln->valor, sizeof ln->valor, "TrueHD");
    copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_TV_EVID_BACKEND));
  } else if (dts == 0 && dtshd == 0 && truehd == 0) {
    ln->estado = SENSE_TV_INDISPONIVEL;
    ln->evidencia = SENSE_TV_EVID_BACKEND;
    copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_TV_EVID_BACKEND));
  } else {
    ln->estado = SENSE_TV_NAO_MEDIDO;
    ln->evidencia = SENSE_TV_EVID_NENHUMA;
    copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_SAUDE_SEM_MEDIDA));
  }
  preencherResultado(ln);
}

static void avaliarRamGpu(SenseTvLinha *ln) {
  long memMb = 0;
  int gpu = gpun_nivel ? gpun_nivel() : -1;
  char buf[64];

  if (tex_orcamento_info) tex_orcamento_info(NULL, &memMb, NULL, NULL);

  ln->cat = SENSE_TV_CAT_RAM_GPU;
  copiarTxt(ln->nome, sizeof ln->nome, txtLoc(FT_SENSE_TV_RAM_GPU));
  if (memMb > 0 || gpu >= 0) {
    ln->estado = SENSE_TV_CONFIRMADO;
    ln->evidencia = SENSE_TV_EVID_BACKEND;
    if (memMb > 0) {
      int mbClamped = memMb > (long)INT_MAX ? INT_MAX : (int)memMb;
      snprintf(buf, sizeof buf, txtLoc(FT_SENSE_TV_RAM_MB), mbClamped);
      anexarItem(ln->valor, sizeof ln->valor, buf);
    }
    if (gpu >= 0) {
      snprintf(buf, sizeof buf, txtLoc(FT_SENSE_TV_GPU_NIVEL), gpu);
      anexarItem(ln->valor, sizeof ln->valor, buf);
    }
    copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_TV_EVID_BACKEND));
  } else {
    ln->estado = SENSE_TV_NAO_MEDIDO;
    ln->evidencia = SENSE_TV_EVID_NENHUMA;
    copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_SAUDE_SEM_MEDIDA));
  }
  preencherResultado(ln);
}

static void avaliarRede(SenseTvLinha *ln, int offline) {
  unsigned latMs = 0;
  int vazaoMbps = 0;
  int plrAtivo = ((player_aberto && player_aberto()) || (player_mini_ativo && player_mini_ativo())) ? 1 : 0;

  ln->cat = SENSE_TV_CAT_REDE;
  copiarTxt(ln->nome, sizeof ln->nome, txtLoc(FT_SENSE_TV_REDE));
  if (offline) {
    ln->estado = SENSE_TV_INDISPONIVEL;
    ln->evidencia = SENSE_TV_EVID_REDE;
    copiarTxt(ln->valor, sizeof ln->valor, txtLoc(FT_SENSE_SAUDE_OFFLINE));
    copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_TV_EVID_REDE));
    preencherResultado(ln);
    return;
  }

  if (rede_hosts_ler) {
    RedeHost hosts[REDE_HOSTS_MAX];
    int nh = rede_hosts_ler(hosts, REDE_HOSTS_MAX);
    for (int i = 0; i < nh && i < REDE_HOSTS_MAX; i++) {
      if (hosts[i].tipicoMs > 0) {
        latMs = hosts[i].tipicoMs;
        break;
      }
    }
  }

  // Sonda e vazao lidas apenas passivamente fora do player. Nunca expor hosts.
  if (!plrAtivo && farolsonda_estado) {
    FarolSonda fs;
    memset(&fs, 0, sizeof fs);
    if (farolsonda_estado(&fs) && !fs.cancelada && fs.ttfb_ms > 0 && latMs == 0)
      latMs = (unsigned)fs.ttfb_ms;
  }
  if (!plrAtivo && stream_farol_fatos) {
    int d0 = 0, d1 = 0, d2 = 0, d3 = 0, d4 = 0, d5 = 0, d6 = 0, d7 = 0, d8 = 0, d9 = 0, d10 = 0;
    stream_farol_fatos(&d0, &d1, &d2, &d3, &d4, &d5, &d6, &d7, &d8, &d9, &d10, &vazaoMbps);
  }

  if (latMs > 0 || vazaoMbps > 0) {
    char buf[48];
    ln->estado = SENSE_TV_CONFIRMADO;
    ln->evidencia = SENSE_TV_EVID_REDE;
    if (latMs > 0) {
      snprintf(buf, sizeof buf, txtLoc(FT_SENSE_SAUDE_MEDIANA_MS), latMs);
      anexarItem(ln->valor, sizeof ln->valor, buf);
    }
    if (vazaoMbps > 0) {
      snprintf(buf, sizeof buf, "%d Mbps", vazaoMbps);
      anexarItem(ln->valor, sizeof ln->valor, buf);
    }
    copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_TV_EVID_REDE));
  } else {
    ln->estado = SENSE_TV_NAO_MEDIDO;
    ln->evidencia = SENSE_TV_EVID_NENHUMA;
    copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_SAUDE_SEM_MEDIDA));
  }
  preencherResultado(ln);
}

static void avaliarAddons(SenseTvLinha *ln, int *medidosOut, int *lentosOut) {
  SenseSaudeLinha linhas[32];
  unsigned medVals[32];
  int ns = sensesaude_listar ? sensesaude_listar(linhas, 32, NULL) : 0;
  int medidos = 0, lentos = 0;

  ln->cat = SENSE_TV_CAT_ADDONS;
  copiarTxt(ln->nome, sizeof ln->nome, txtLoc(FT_SENSE_TV_ADDONS));
  for (int i = 0; i < ns && i < 32; i++) {
    if (linhas[i].origem != SENSE_SAUDE_ADDON) continue;
    if (linhas[i].respostas <= 0) continue;
    medVals[medidos++] = linhas[i].medianaMs;
    if (linhas[i].estado == SENSE_SAUDE_LENTO ||
        linhas[i].estado == SENSE_SAUDE_FORA ||
        linhas[i].quarentena) {
      lentos++;
    }
  }

  if (medidosOut) *medidosOut = medidos;
  if (lentosOut) *lentosOut = lentos;

  if (medidos > 0) {
    char msBuf[40];
    for (int i = 1; i < medidos; i++) {
      unsigned key = medVals[i];
      int j = i - 1;
      while (j >= 0 && medVals[j] > key) {
        medVals[j + 1] = medVals[j];
        j--;
      }
      medVals[j + 1] = key;
    }
    snprintf(msBuf, sizeof msBuf, txtLoc(FT_SENSE_SAUDE_MEDIANA_MS), medVals[medidos / 2]);
    ln->estado = SENSE_TV_CONFIRMADO;
    ln->evidencia = SENSE_TV_EVID_REDE;
    if (lentos > 0) {
      snprintf(ln->valor, sizeof ln->valor, "%d/%d · %s", lentos, medidos, msBuf);
      copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_SAUDE_LENTO));
    } else {
      snprintf(ln->valor, sizeof ln->valor, "%d · %s", medidos, msBuf);
      copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_SAUDE_OK));
    }
  } else {
    ln->estado = SENSE_TV_NAO_MEDIDO;
    ln->evidencia = SENSE_TV_EVID_NENHUMA;
    copiarTxt(ln->justificativa, sizeof ln->justificativa, txtLoc(FT_SENSE_SAUDE_SEM_MEDIDA));
  }
  preencherResultado(ln);
}

int sensetv_avaliar(SenseTvMatriz *out) {
  int hdr = -1, dv = -1, hevc = -1, av1 = -1;
  int truehd = -1, dts = -1, dtshd = -1, eac3 = -1, ac3 = -1;
  int offline, medidos = 0, lentos = 0;

  if (!out) return 0;
  memset(out, 0, sizeof *out);

  if (stream_capacidades) stream_capacidades(&hdr, &dv, &hevc, &av1);
  // No webOS, pistas da fonte e regras de selecao/conversao nao medem a saida interna.
#ifndef NV_WEBOS
  if (stream_audio_capacidades) stream_audio_capacidades(&truehd, &dts, &dtshd, &eac3, &ac3);
#endif
  offline = (rede_saude_offline && rede_saude_offline()) ? 1 : 0;
  out->offline = offline;

  avaliarVideo(&out->linhas[0], hevc, av1);
  avaliarHdrDv(&out->linhas[1], hdr, dv);
  avaliarAudio(&out->linhas[2], truehd, dts, dtshd, eac3, ac3);
  avaliarDtsAtmos(&out->linhas[3], truehd, dts, dtshd);
  avaliarRamGpu(&out->linhas[4]);
  avaliarRede(&out->linhas[5], offline);
  avaliarAddons(&out->linhas[6], &medidos, &lentos);
  out->nLinhas = SENSE_TV_LINHAS_MAX;
  out->addonsMedidos = medidos;
  out->addonsLentos = lentos;

  out->pacote.geracao = ajustes_sense_geracao ? ajustes_sense_geracao() : 0;
  if (hdr == 0 && dv == 0) {
    int curHdr = ajustes_fonte_hdr ? ajustes_fonte_hdr() : 0;
    if (curHdr != 2 && out->pacote.n < AJ_SENSE_PACOTE_MAX) {
      AjSenseMudanca *m = &out->pacote.itens[out->pacote.n++];
      m->op = AJ_SENSE_OP_FONTE_HDR;
      m->antes = curHdr;
      m->depois = 2;
    }
  }
  if (!offline && medidos >= 2 && lentos * 2 >= medidos) {
    int curPrio = ajustes_fonte_prioridade ? ajustes_fonte_prioridade() : 0;
    if (curPrio != 2 && out->pacote.n < AJ_SENSE_PACOTE_MAX) {
      AjSenseMudanca *m = &out->pacote.itens[out->pacote.n++];
      m->op = AJ_SENSE_OP_FONTE_PRIORIDADE;
      m->antes = curPrio;
      m->depois = 2;
    }
  }
  return out->nLinhas;
}
