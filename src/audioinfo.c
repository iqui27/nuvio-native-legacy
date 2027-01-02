#include "audioinfo.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>

// strcasestr is a GNU extension the webOS toolchain does not declare.
static const char *achaSemCaixa(const char *h, const char *n) {
  size_t ln = strlen(n);
  for (; *h; h++) if (!strncasecmp(h, n, ln)) return h;
  return ln ? NULL : h;
}

// Prefixos, comparados SEM maiusculas, o mais especifico primeiro
// ("audio/eac3" antes de "eac3" nao importa; "A_DTS/LOSSLESS" antes de "A_DTS").
static const struct { const char *pre, *nome; } T[] = {
  // Matroska
  { "A_EAC3", "E-AC-3" }, { "A_AC3", "AC-3" }, { "A_TRUEHD", "TrueHD" },
  { "A_DTS/LOSSLESS", "DTS-HD MA" }, { "A_DTS/EXPRESS", "DTS-HD" }, { "A_DTS", "DTS" },
  { "A_AAC", "AAC" }, { "A_OPUS", "Opus" }, { "A_FLAC", "FLAC" }, { "A_VORBIS", "Vorbis" },
  { "A_MPEG/L3", "MP3" }, { "A_MPEG/L2", "MP2" }, { "A_PCM", "PCM" }, { "A_MLP", "MLP" },
  // mime do ExoPlayer
  { "audio/eac3", "E-AC-3" }, { "audio/ac3", "AC-3" }, { "audio/true-hd", "TrueHD" },
  { "audio/vnd.dts.hd", "DTS-HD" }, { "audio/vnd.dts.uhd", "DTS:X" }, { "audio/vnd.dts", "DTS" },
  { "audio/mp4a-latm", "AAC" }, { "audio/opus", "Opus" }, { "audio/flac", "FLAC" },
  { "audio/vorbis", "Vorbis" }, { "audio/mpeg", "MP3" }, { "audio/raw", "PCM" },
  // uMS da LG e FFmpeg
  { "eac3", "E-AC-3" }, { "ec3", "E-AC-3" }, { "ac3", "AC-3" }, { "truehd", "TrueHD" },
  { "dts-hd", "DTS-HD" }, { "dtshd", "DTS-HD" }, { "dts", "DTS" }, { "aac", "AAC" },
  { "opus", "Opus" }, { "flac", "FLAC" }, { "vorbis", "Vorbis" }, { "mp3", "MP3" },
  { "mp2", "MP2" }, { "pcm", "PCM" }, { "lpcm", "PCM" },
};

const char *audioinfo_codec(const char *c) {
  size_t i;
  if (!c || !*c) return "";
  if (achaSemCaixa(c, "dts-hd ma") || achaSemCaixa(c, "dtshd_ma") || achaSemCaixa(c, "dts_hd_ma"))
    return "DTS-HD MA";
  for (i = 0; i < sizeof T / sizeof *T; i++)
    if (!strncasecmp(c, T[i].pre, strlen(T[i].pre))) return T[i].nome;
  return "";
}

const char *audioinfo_canais(int n) {
  switch (n) {
    case 1: return "1.0"; case 2: return "2.0"; case 3: return "3.0"; case 4: return "4.0";
    case 5: return "5.0"; case 6: return "5.1"; case 7: return "6.1"; case 8: return "7.1";
    case 10: return "9.1";
    default: return "";
  }
}

int audioinfo_codec_atmos(const char *c) { return c && !strncasecmp(c, "audio/eac3-joc", 14); }

int audioinfo_texto(const char *codec, int canais, int atmos, char *out, size_t n) {
  const char *nome = audioinfo_codec(codec), *ch = audioinfo_canais(canais);
  int w;
  if (!out || !n) return 0;
  out[0] = 0;
  if (!nome[0]) return 0;
  w = snprintf(out, n, "%s%s%s%s", nome, ch[0] ? " " : "", ch,
               (atmos || audioinfo_codec_atmos(codec)) ? " Atmos" : "");
  return w < 0 || (size_t)w >= n ? (int)strlen(out) : w;
}

int audioinfo_bitstream_codec(const char *codec, const char *rotulo) {
  const char *c = codec ? codec : "";
  const char *r = rotulo ? rotulo : "";
  const char *norm = audioinfo_codec(c);
  if (!strcmp(norm, "TrueHD") || !strcmp(norm, "MLP") ||
      achaSemCaixa(c, "truehd") || achaSemCaixa(c, "true-hd") ||
      achaSemCaixa(r, "truehd") || achaSemCaixa(r, "true-hd"))
    return AUDIO_BS_TRUEHD;
  if (!strncmp(norm, "DTS-HD", 6) || !strcmp(norm, "DTS:X") ||
      achaSemCaixa(c, "dtshd") || achaSemCaixa(c, "dts-hd") ||
      achaSemCaixa(c, "dts_hd") || achaSemCaixa(c, "dts.hd") ||
      achaSemCaixa(c, "dts.uhd") || achaSemCaixa(r, "dts-hd") ||
      achaSemCaixa(r, "dtshd") || achaSemCaixa(r, "dts:x") ||
      achaSemCaixa(r, "dts-ma") || achaSemCaixa(r, "dts-hra") ||
      achaSemCaixa(r, "dts ma") || achaSemCaixa(r, "dts hd"))
    return AUDIO_BS_DTSHD;
  if (!strcmp(norm, "E-AC-3") ||
      achaSemCaixa(c, "eac3") || achaSemCaixa(c, "e-ac3") ||
      achaSemCaixa(c, "e-ac-3") || achaSemCaixa(c, "ec-3") ||
      achaSemCaixa(c, "ec3") || achaSemCaixa(r, "e-ac-3") ||
      achaSemCaixa(r, "eac3") || achaSemCaixa(r, "dd+") ||
      achaSemCaixa(r, "dolby digital plus"))
    return AUDIO_BS_EAC3;
  return AUDIO_BS_NENHUM;
}

const char *audioinfo_bitstream_nome(int bsCodec) {
  switch (bsCodec) {
    case AUDIO_BS_TRUEHD: return "TrueHD";
    case AUDIO_BS_DTSHD:  return "DTS-HD";
    case AUDIO_BS_EAC3:   return "E-AC-3";
    default:              return "";
  }
}

int audioinfo_superficie(int passthrough, const char *codec, const char *rotulo,
                         int canais, int atmos, int matCapaz, int bitstreamPermitido) {
  int bs = audioinfo_bitstream_codec(codec, rotulo);
  int temAtmos = atmos || audioinfo_codec_atmos(codec) ||
                 (rotulo && achaSemCaixa(rotulo, "Atmos") != NULL);
  int dolbyObj = temAtmos || bs == AUDIO_BS_TRUEHD || bs == AUDIO_BS_EAC3 ||
                 !strcmp(audioinfo_codec(codec), "AC-3");
  if (passthrough > 0 && bitstreamPermitido != 0)
    return AUDIO_SUP_BITSTREAM;
  if (matCapaz > 0 && (temAtmos || (dolbyObj && canais > 2)))
    return AUDIO_SUP_MAT;
  if (passthrough == 0 || bitstreamPermitido == 0)
    return AUDIO_SUP_PCM;
  return AUDIO_SUP_DESCONHECIDA;
}

const char *audioinfo_superficie_nome(int superficie) {
  switch (superficie) {
    case AUDIO_SUP_BITSTREAM: return "Bitstream";
    case AUDIO_SUP_MAT:       return "MAT";
    case AUDIO_SUP_PCM:       return "PCM";
    default:                  return "";
  }
}

int audioinfo_superficie_texto(int superficie, const char *codec, int canais,
                               int atmos, char *out, size_t n) {
  char base[96];
  const char *sup = audioinfo_superficie_nome(superficie);
  int w;
  if (!out || !n) return 0;
  out[0] = 0;
  if (audioinfo_texto(codec, canais, atmos, base, sizeof base) <= 0)
    base[0] = 0;
  if (!base[0] && !sup[0]) return 0;
  if (base[0] && sup[0])
    w = snprintf(out, n, "%s · %s", base, sup);
  else
    w = snprintf(out, n, "%s", base[0] ? base : sup);
  return w < 0 || (size_t)w >= n ? (int)strlen(out) : w;
}
