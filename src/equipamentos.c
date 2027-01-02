#include "equipamentos.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if !defined(EQUIP_SEM_SDL) && !defined(__EMSCRIPTEN__)
#include <SDL2/SDL.h>
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define EQUIP_TESTE_PRAZO_S  12.0f
#define EQUIP_ETAPA_DUR_S     0.22f
#define EQUIP_TAXA_HZ        48000
#define EQUIP_TOM_MS         360

static void eqCopia(char *dst, size_t n, const char *src) {
  if (!dst || !n) return;
  if (!src) { dst[0] = 0; return; }
  snprintf(dst, n, "%s", src);
}

static int eqContemCi(const char *hay, const char *needle) {
  size_t nl;
  if (!hay || !needle || !needle[0]) return 0;
  nl = strlen(needle);
  for (; *hay; hay++) {
    size_t i = 0;
    while (i < nl && hay[i] && tolower((unsigned char)hay[i]) == tolower((unsigned char)needle[i])) i++;
    if (i == nl) return 1;
  }
  return 0;
}

void equip_prefs_padrao(EquipPrefs *p) {
  if (!p) return;
  p->modoAudio = EQUIP_MODO_AUTO;
  p->aoFalhar = EQUIP_FALHA_PCM;
  p->avisosConexao = EQUIP_AVISO_ILHA;
  p->aoPerderFones = EQUIP_FONES_PAUSAR;
}

void equip_iniciar(EquipEstado *e) {
  if (!e) return;
  memset(e, 0, sizeof *e);
  equip_prefs_padrao(&e->prefs);
  e->sonda.hdr10 = e->sonda.dolbyVision = e->sonda.hevc = e->sonda.vp9 = e->sonda.av1 = -1;
  e->sonda.capTruehd = e->sonda.capDts = e->sonda.capDtshd = e->sonda.capEac3 = e->sonda.capAc3 = -1;
}

void equip_restaurar_padroes(EquipEstado *e) {
  if (!e) return;
  equip_prefs_padrao(&e->prefs);
}

const EquipSaida *equip_saida_ativa(const EquipEstado *e) {
  int i;
  if (!e || e->sonda.saidasN <= 0) return NULL;
  for (i = 0; i < e->sonda.saidasN; i++) if (e->sonda.saidas[i].ativa) return &e->sonda.saidas[i];
  return &e->sonda.saidas[0];
}

// Até a 2.1 a chave era "dev-N", a posição na lista. O que está salvo assim
// continua no arquivo e passa a valer pelo nome da saída (o mais novo primeiro).
static EquipResultadoSaida *eqResAntigo(const EquipEstado *e, const char *nome) {
  int i;
  if (!nome || !nome[0]) return NULL;
  for (i = e->resN - 1; i >= 0; i--)
    if (!strncmp(e->res[i].saidaChave, "dev-", 4) && !strcmp(e->res[i].saidaNome, nome))
      return (EquipResultadoSaida *)&e->res[i];
  return NULL;
}

static EquipResultadoSaida *eqResBuscar(EquipEstado *e, const char *chave, const char *nome, int criar) {
  int i;
  if (!e || !chave || !chave[0]) return NULL;
  for (i = 0; i < e->resN; i++) if (!strcmp(e->res[i].saidaChave, chave)) return &e->res[i];
  if (!criar) return NULL;
  {
    EquipResultadoSaida *r = eqResAntigo(e, nome);
    if (r) { eqCopia(r->saidaChave, sizeof r->saidaChave, chave); return r; }
  }
  if (e->resN < EQUIP_RES_MAX) {
    EquipResultadoSaida *r = &e->res[e->resN++];
    memset(r, 0, sizeof *r);
    eqCopia(r->saidaChave, sizeof r->saidaChave, chave);
    eqCopia(r->saidaNome, sizeof r->saidaNome, nome ? nome : chave);
    r->formatoOuvido = -1;
    return r;
  }
  // Reaproveita o slot mais antigo se cheio.
  memmove(&e->res[0], &e->res[1], sizeof(e->res[0]) * (EQUIP_RES_MAX - 1));
  {
    EquipResultadoSaida *r = &e->res[EQUIP_RES_MAX - 1];
    memset(r, 0, sizeof *r);
    eqCopia(r->saidaChave, sizeof r->saidaChave, chave);
    eqCopia(r->saidaNome, sizeof r->saidaNome, nome ? nome : chave);
    r->formatoOuvido = -1;
    return r;
  }
}

static const EquipResultadoSaida *eqResDaSaida(const EquipEstado *e) {
  const EquipSaida *s = equip_saida_ativa(e);
  int i;
  if (!e || !s || !s->ativa) return NULL;   // sem rota não há resultado desta saída
  for (i = 0; i < e->resN; i++) if (!strcmp(e->res[i].saidaChave, s->id)) return &e->res[i];
  return eqResAntigo(e, s->nome);
}

// Sem rota, vale o teste feito também sem rota: nunca o de um aparelho da lista.
const EquipResultadoSaida *equip_resultado_atual(const EquipEstado *e) {
  const EquipSaida *s = equip_saida_ativa(e);
  int i;
  if (!e || (s && s->ativa)) return eqResDaSaida(e);
  for (i = 0; i < e->resN; i++) if (!strcmp(e->res[i].saidaChave, "padrao")) return &e->res[i];
  return NULL;
}

static EquipSuporte eqCapParaSup(int cap, int estimado) {
  if (cap > 0) return estimado ? EQUIP_SUP_ESTIMADO : EQUIP_SUP_SIM;
  if (cap == 0) return EQUIP_SUP_NAO;
  return EQUIP_SUP_SEM_DADOS;
}

static int eqFaixaCasa(const char *codec, EquipFmtId id) {
  if (!codec || !codec[0]) return 0;
  switch (id) {
    case EQUIP_FMT_TRUEHD: return eqContemCi(codec, "truehd");
    case EQUIP_FMT_EAC3:   return eqContemCi(codec, "eac3") || eqContemCi(codec, "digital plus") || eqContemCi(codec, "dd+");
    case EQUIP_FMT_AC3:    return (eqContemCi(codec, "ac3") || eqContemCi(codec, "dolby digital")) && !eqContemCi(codec, "eac3") && !eqContemCi(codec, "plus");
    case EQUIP_FMT_DTSHD:  return eqContemCi(codec, "dts-hd") || eqContemCi(codec, "dtshd") || eqContemCi(codec, "dts:x");
    case EQUIP_FMT_DTS:    return eqContemCi(codec, "dts") && !eqContemCi(codec, "dts-hd") && !eqContemCi(codec, "dtshd");
    case EQUIP_FMT_PCM51:  return eqContemCi(codec, "pcm") && eqContemCi(codec, "5.1");
    case EQUIP_FMT_PCM20:  return eqContemCi(codec, "pcm") && !eqContemCi(codec, "5.1");
    default:               return 0;
  }
}

static void eqRecalcularFormatos(EquipEstado *e) {
  const EquipSonda *s = &e->sonda;
  const EquipSaida *at = equip_saida_ativa(e);
  const EquipResultadoSaida *res = eqResDaSaida(e);
  if (at && !at->ativa) at = NULL;
  int estimado = at && at->origem == EQUIP_ORIG_MODELO;
  int modoCompat = e->prefs.modoAudio == EQUIP_MODO_COMPAT;
  int modoDireto = e->prefs.modoAudio == EQUIP_MODO_DIRETO;
  int i;

  for (i = 0; i < EQUIP_FORMATOS_N; i++) {
    EquipFormato *f = &e->formatos[i];
    memset(f, 0, sizeof *f);
    f->id = (EquipFmtId)i;
    f->nuvio = EQUIP_APP_DECODIFICA;
    f->saidaTv = EQUIP_SUP_SEM_DADOS;
    f->receptor = EQUIP_SUP_SEM_DADOS;

    switch (f->id) {
      case EQUIP_FMT_PCM20:
        f->nuvio = EQUIP_APP_DECODIFICA;
        f->saidaTv = EQUIP_SUP_SIM;
        if (res && res->estereoTotal > 0 && res->estereoOuvidos == res->estereoTotal) f->receptor = EQUIP_SUP_CONFIRMADO;
        break;
      case EQUIP_FMT_PCM51:
        f->nuvio = EQUIP_APP_DECODIFICA;
        f->saidaTv = (at && (at->conexao == EQUIP_CON_HDMI_EARC || at->conexao == EQUIP_CON_HDMI)) ? EQUIP_SUP_SIM :
                     (at && (at->conexao == EQUIP_CON_BLUETOOTH || at->conexao == EQUIP_CON_INTERNA)) ? EQUIP_SUP_NAO : EQUIP_SUP_SEM_DADOS;
        if (res && res->c51Total > 0 && res->c51Ouvidos == res->c51Total) f->receptor = EQUIP_SUP_CONFIRMADO;
        break;
      case EQUIP_FMT_AC3:
        f->saidaTv = eqCapParaSup(s->capAc3, estimado);
        if (!modoCompat && (s->passthrough || modoDireto) && f->saidaTv != EQUIP_SUP_NAO) f->nuvio = EQUIP_APP_DIRETO;
        break;
      case EQUIP_FMT_EAC3:
        f->saidaTv = eqCapParaSup(s->capEac3, estimado);
        if (!modoCompat && ((s->passthrough && s->bitEac3) || modoDireto) && f->saidaTv != EQUIP_SUP_NAO) f->nuvio = EQUIP_APP_DIRETO;
        if (res && res->formatoOuvido == 1 && eqContemCi(res->formatoNome, "Plus")) f->receptor = EQUIP_SUP_CONFIRMADO;
        break;
      case EQUIP_FMT_TRUEHD:
        f->saidaTv = eqCapParaSup(s->capTruehd, estimado);
        if (at && at->conexao == EQUIP_CON_HDMI_ARC) f->saidaTv = EQUIP_SUP_NAO;
        if (!modoCompat && ((s->passthrough && s->bitTruehd) || modoDireto) && f->saidaTv == EQUIP_SUP_SIM) f->nuvio = EQUIP_APP_DIRETO;
        break;
      case EQUIP_FMT_DTS:
        f->saidaTv = eqCapParaSup(s->capDts, estimado);
        if (!modoCompat && (s->dtsOriginal || (s->passthrough && f->saidaTv == EQUIP_SUP_SIM))) f->nuvio = EQUIP_APP_DIRETO;
        else if (!modoCompat && s->dtsAc3) f->nuvio = EQUIP_APP_CONVERTE_AC3;
        break;
      case EQUIP_FMT_DTSHD:
        f->saidaTv = eqCapParaSup(s->capDtshd, estimado);
        if (at && at->conexao == EQUIP_CON_HDMI_ARC) f->saidaTv = EQUIP_SUP_NAO;
        if (!modoCompat && ((s->passthrough && s->bitDtshd) || modoDireto) && f->saidaTv == EQUIP_SUP_SIM) f->nuvio = EQUIP_APP_DIRETO;
        else if (!modoCompat && s->dtsAc3) f->nuvio = EQUIP_APP_CONVERTE_AC3;
        break;
    }

    if (s->tocando && eqFaixaCasa(s->faixaCodec, f->id)) {
      if (f->nuvio == EQUIP_APP_DIRETO) f->envioDiretoAtual = 1;
      else f->envioPcmAtual = 1;
    }
  }
}

void equip_aplicar_sonda(EquipEstado *e, const EquipSonda *sonda, const char *horaTexto) {
  const EquipSaida *at;
  if (!e || !sonda) return;
  e->sonda = *sonda;
  if (e->sonda.saidasN > EQUIP_SAIDAS_MAX) e->sonda.saidasN = EQUIP_SAIDAS_MAX;
  if (e->sonda.acessN > EQUIP_ACESS_MAX) e->sonda.acessN = EQUIP_ACESS_MAX;
  if (horaTexto && horaTexto[0]) eqCopia(e->ultimaLeitura, sizeof e->ultimaLeitura, horaTexto);
  e->temAnterior = 1;
  at = equip_saida_ativa(e);
  if (at) {
    eqCopia(e->ultimaSaidaChave, sizeof e->ultimaSaidaChave, at->id);
    e->ultimaConexao = at->conexao;
  }
  eqRecalcularFormatos(e);
}

void equip_detectar_iniciar(EquipEstado *e) {
  if (!e) return;
  e->detectando = 1;
  e->etapa = 0;
  e->etapaTimer = 0.0f;
}

int equip_detectar_passo(EquipEstado *e, float dt, const EquipSonda *novaSonda, const char *horaTexto) {
  if (!e || !e->detectando) return 0;
  e->etapaTimer += dt > 0.0f ? dt : 0.0f;
  while (e->detectando && e->etapaTimer >= EQUIP_ETAPA_DUR_S) {
    e->etapaTimer -= EQUIP_ETAPA_DUR_S;
    e->etapa++;
    if (e->etapa >= 4) {
      e->etapa = 4;
      e->detectando = 0;
      if (novaSonda) equip_aplicar_sonda(e, novaSonda, horaTexto);
      else eqRecalcularFormatos(e);
      return 1;
    }
  }
  return 0;
}

int equip_formatos_informados(const EquipEstado *e) {
  int i, n = 0;
  if (!e) return 0;
  for (i = 0; i < EQUIP_FORMATOS_N; i++) {
    if (e->formatos[i].saidaTv == EQUIP_SUP_SIM || e->formatos[i].saidaTv == EQUIP_SUP_ESTIMADO) n++;
  }
  return n;
}

const char *equip_conexao_nome(EquipConexao c) {
  switch (c) {
    case EQUIP_CON_INTERNA:     return "Interna";
    case EQUIP_CON_HDMI_EARC:   return "HDMI eARC";
    case EQUIP_CON_HDMI_ARC:    return "HDMI ARC";
    case EQUIP_CON_HDMI:        return "HDMI";
    case EQUIP_CON_OPTICA:      return "Óptica";
    case EQUIP_CON_BLUETOOTH:   return "Bluetooth";
    case EQUIP_CON_USB_DAC:     return "USB";
    case EQUIP_CON_FIO:         return "Com fio";
    default:                    return "Sem dados";
  }
}

const char *equip_origem_nome(EquipOrigem o) {
  switch (o) {
    case EQUIP_ORIG_SISTEMA:    return "Informada pelo sistema";
    case EQUIP_ORIG_REPRODUCAO: return "Verificado durante a reprodução";
    case EQUIP_ORIG_MODELO:     return "Estimativa pelo modelo";
    case EQUIP_ORIG_USUARIO:    return "Confirmado por você";
    default:                    return "Sem leitura";
  }
}

const char *equip_formato_nome(EquipFmtId id) {
  switch (id) {
    case EQUIP_FMT_PCM20:  return "PCM 2.0";
    case EQUIP_FMT_PCM51:  return "PCM 5.1";
    case EQUIP_FMT_AC3:    return "Dolby Digital";
    case EQUIP_FMT_EAC3:   return "Dolby Digital Plus";
    case EQUIP_FMT_TRUEHD: return "Dolby TrueHD";
    case EQUIP_FMT_DTS:    return "DTS";
    case EQUIP_FMT_DTSHD:  return "DTS-HD";
    default:               return "PCM 2.0";
  }
}

const char *equip_app_modo_nome(EquipAppModo m) {
  switch (m) {
    case EQUIP_APP_DECODIFICA:   return "Decodifica";
    case EQUIP_APP_DIRETO:       return "Passa direto";
    case EQUIP_APP_CONVERTE_AC3: return "Converte em AC3";
    default:                     return "Sem dados";
  }
}

const char *equip_suporte_nome(EquipSuporte s) {
  switch (s) {
    case EQUIP_SUP_SIM:        return "Sim";
    case EQUIP_SUP_NAO:        return "Não";
    case EQUIP_SUP_ESTIMADO:   return "Estimado";
    case EQUIP_SUP_CONFIRMADO: return "Confirmado";
    default:                   return "Sem dados";
  }
}

const char *equip_modo_audio_nome(EquipModoAudio m) {
  switch (m) {
    case EQUIP_MODO_COMPAT: return "Compatível";
    case EQUIP_MODO_DIRETO: return "Áudio direto";
    default:                return "Automático";
  }
}

const char *equip_ao_falhar_nome(EquipAoFalhar f) {
  return f == EQUIP_FALHA_AVISAR ? "Manter silêncio e avisar" : "Tentar PCM estéreo";
}

const char *equip_avisos_nome(EquipAvisosConexao a) {
  switch (a) {
    case EQUIP_AVISO_PROBLEMAS: return "Só problemas";
    case EQUIP_AVISO_DESLIGADO: return "Desligados";
    default:                    return "Mostrar na ilha";
  }
}

const char *equip_fones_nome(EquipAoPerderFones f) {
  return f == EQUIP_FONES_CONTINUAR ? "Continuar nos alto-falantes" : "Pausar o vídeo";
}

const char *equip_teste_tipo_nome(EquipTesteTipo t) {
  switch (t) {
    case EQUIP_TESTE_51:      return "Canais 5.1";
    case EQUIP_TESTE_71:      return "Canais 7.1";
    case EQUIP_TESTE_FORMATO: return "Formato de áudio";
    default:                  return "Estéreo";
  }
}

const char *equip_teste_sinal_nome(EquipTesteTipo t) {
  switch (t) {
    case EQUIP_TESTE_51:      return "PCM 5.1 · 48 kHz";
    case EQUIP_TESTE_71:      return "PCM 7.1 · 48 kHz";
    case EQUIP_TESTE_FORMATO: return "Dolby Digital Plus · 5.1";
    default:                  return "PCM 2.0 · 48 kHz";
  }
}

int equip_teste_canais(EquipTesteTipo t) {
  switch (t) {
    case EQUIP_TESTE_51:      return 6;
    case EQUIP_TESTE_71:      return 8;
    case EQUIP_TESTE_FORMATO: return 1;
    default:                  return 2;
  }
}

const char *equip_canal_nome(EquipTesteTipo t, int idx) {
  static const char *const N2[2] = { "Esquerda", "Direita" };
  static const char *const N8[8] = {
    "Frontal esquerda", "Frontal direita", "Central", "Subwoofer",
    "Surround esquerda", "Surround direita", "Traseira esquerda", "Traseira direita"
  };
  if (t == EQUIP_TESTE_FORMATO) return "Trecho de formato";
  if (t == EQUIP_TESTE_ESTEREO) return (idx >= 0 && idx < 2) ? N2[idx] : N2[0];
  return (idx >= 0 && idx < 8) ? N8[idx] : N8[0];
}

const char *equip_canal_sigla(EquipTesteTipo t, int idx) {
  static const char *const S2[2] = { "E", "D" };
  static const char *const S8[8] = { "E", "D", "C", "SUB", "SE", "SD", "TE", "TD" };
  if (t == EQUIP_TESTE_FORMATO) return "DD+";
  if (t == EQUIP_TESTE_ESTEREO) return (idx >= 0 && idx < 2) ? S2[idx] : S2[0];
  return (idx >= 0 && idx < 8) ? S8[idx] : S8[0];
}

// --- Persistencia local (chave=valor simples, sem travessia e sem segredos) ----------------
static void eqLimparLinha(char *dst, size_t n, const char *src) {
  size_t i = 0;
  if (!dst || !n) return;
  for (; src && *src && i + 1 < n; src++) {
    unsigned char c = (unsigned char)*src;
    if (c == '\n' || c == '\r' || c == '|' || c == '=') dst[i++] = ' ';
    else if (c >= 0x20) dst[i++] = (char)c;
  }
  dst[i] = 0;
}

int equip_salvar_arquivo(const EquipEstado *e, const char *caminho) {
  FILE *f;
  int i;
  if (!e || !caminho || !caminho[0]) return 0;
  f = fopen(caminho, "w");
  if (!f) return 0;
  fprintf(f, "v=1\n");
  fprintf(f, "modoAudio=%d\n", (int)e->prefs.modoAudio);
  fprintf(f, "aoFalhar=%d\n", (int)e->prefs.aoFalhar);
  fprintf(f, "avisosConexao=%d\n", (int)e->prefs.avisosConexao);
  fprintf(f, "aoPerderFones=%d\n", (int)e->prefs.aoPerderFones);
  for (i = 0; i < e->resN && i < EQUIP_RES_MAX; i++) {
    char ch[64], nm[96], dt[32], fn[32];
    eqLimparLinha(ch, sizeof ch, e->res[i].saidaChave);
    eqLimparLinha(nm, sizeof nm, e->res[i].saidaNome);
    eqLimparLinha(dt, sizeof dt, e->res[i].dataTexto);
    eqLimparLinha(fn, sizeof fn, e->res[i].formatoNome);
    fprintf(f, "res=%s|%s|%s|%d|%d|%d|%d|%d|%d|%s|%d\n",
            ch, nm, dt,
            e->res[i].estereoOuvidos, e->res[i].estereoTotal,
            e->res[i].c51Ouvidos, e->res[i].c51Total,
            e->res[i].c71Ouvidos, e->res[i].c71Total,
            fn, e->res[i].formatoOuvido);
  }
  fclose(f);
  return 1;
}

static int eqClamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

int equip_carregar_arquivo(EquipEstado *e, const char *caminho) {
  FILE *f;
  char lin[512];
  if (!e || !caminho || !caminho[0]) return 0;
  f = fopen(caminho, "r");
  if (!f) return 0;
  e->resN = 0;
  while (fgets(lin, sizeof lin, f)) {
    char *nl = strpbrk(lin, "\r\n");
    char *eq;
    if (nl) *nl = 0;
    eq = strchr(lin, '=');
    if (!eq) continue;
    *eq++ = 0;
    if (!strcmp(lin, "modoAudio")) e->prefs.modoAudio = (EquipModoAudio)eqClamp(atoi(eq), 0, EQUIP_MODO_N - 1);
    else if (!strcmp(lin, "aoFalhar")) e->prefs.aoFalhar = (EquipAoFalhar)eqClamp(atoi(eq), 0, EQUIP_FALHA_N - 1);
    else if (!strcmp(lin, "avisosConexao")) e->prefs.avisosConexao = (EquipAvisosConexao)eqClamp(atoi(eq), 0, EQUIP_AVISO_N - 1);
    else if (!strcmp(lin, "aoPerderFones")) e->prefs.aoPerderFones = (EquipAoPerderFones)eqClamp(atoi(eq), 0, EQUIP_FONES_N - 1);
    else if (!strcmp(lin, "res") && e->resN < EQUIP_RES_MAX) {
      char *tok[11];
      int nt = 0;
      char *p = eq;
      while (nt < 11) {
        tok[nt++] = p;
        p = strchr(p, '|');
        if (!p) break;
        *p++ = 0;
      }
      if (nt == 11 && tok[0][0]) {
        EquipResultadoSaida *r = &e->res[e->resN++];
        memset(r, 0, sizeof *r);
        eqCopia(r->saidaChave, sizeof r->saidaChave, tok[0]);
        eqCopia(r->saidaNome, sizeof r->saidaNome, tok[1]);
        eqCopia(r->dataTexto, sizeof r->dataTexto, tok[2]);
        r->estereoOuvidos = eqClamp(atoi(tok[3]), 0, 2);
        r->estereoTotal   = eqClamp(atoi(tok[4]), 0, 2);
        r->c51Ouvidos     = eqClamp(atoi(tok[5]), 0, 6);
        r->c51Total       = eqClamp(atoi(tok[6]), 0, 6);
        r->c71Ouvidos     = eqClamp(atoi(tok[7]), 0, 8);
        r->c71Total       = eqClamp(atoi(tok[8]), 0, 8);
        eqCopia(r->formatoNome, sizeof r->formatoNome, tok[9]);
        r->formatoOuvido  = eqClamp(atoi(tok[10]), -1, 1);
      }
    }
  }
  fclose(f);
  eqRecalcularFormatos(e);
  return 1;
}

// --- Maquina de estados do teste de canais (EQ F1..G6 / L4..L6) ----------------------------
void equip_teste_preparar(EquipEstado *e, EquipTesteTipo tipo, int playerTocando, int playerPausado) {
  const EquipSaida *at;
  int i;
  if (!e) return;
  equip_audio_parar();
  memset(&e->teste, 0, sizeof e->teste);
  e->teste.estado = EQUIP_TS_PREPARAR;
  e->teste.tipo = tipo;
  e->teste.canaisTotal = equip_teste_canais(tipo);
  for (i = 0; i < EQUIP_CANAIS_MAX; i++) e->teste.ouvidos[i] = -1;
  e->teste.tempoRestante = EQUIP_TESTE_PRAZO_S;
  e->teste.pausouPlayer = playerTocando && !playerPausado ? 1 : 0;
  e->teste.estavaPausado = playerPausado ? 1 : 0;
  at = equip_saida_ativa(e);
  if (at && at->ativa) {   // sem rota o teste não é de nenhum aparelho da lista
    eqCopia(e->teste.saidaIniChave, sizeof e->teste.saidaIniChave, at->id);
    eqCopia(e->teste.saidaIniNome, sizeof e->teste.saidaIniNome, at->nome);
  }
  for (i = 0; i < e->sonda.saidasN && i < EQUIP_SAIDAS_MAX; i++)
    eqCopia(e->teste.saidasIni[i], sizeof e->teste.saidasIni[i], e->sonda.saidas[i].id);
  e->teste.saidasIniN = i;
}

// Saiu ou entrou um aparelho desde o começo do teste; a ordem não conta.
static int eqSaidasMudaram(const EquipEstado *e) {
  int i, j;
  if (e->sonda.saidasN != e->teste.saidasIniN) return 1;
  for (i = 0; i < e->teste.saidasIniN; i++) {
    for (j = 0; j < e->sonda.saidasN && strcmp(e->teste.saidasIni[i], e->sonda.saidas[j].id); j++) {}
    if (j == e->sonda.saidasN) return 1;
  }
  return 0;
}

int equip_teste_comecar(EquipEstado *e) {
  if (!e || e->teste.estado != EQUIP_TS_PREPARAR) return 0;
  e->teste.estado = EQUIP_TS_TOCANDO;
  e->teste.canalIdx = 0;
  e->teste.totalOuvidos = 0;
  e->teste.totalNaoOuvidos = 0;
  e->teste.tempoRestante = EQUIP_TESTE_PRAZO_S;
  e->teste.motivo = EQUIP_INT_NENHUMA;
  e->teste.sinalAtivo = equip_audio_tocar_canal(e->teste.tipo, 0);
  return 1;
}

static void eqGravarResultadoTeste(EquipEstado *e, const char *horaTexto) {
  const char *chave = e->teste.saidaIniChave[0] ? e->teste.saidaIniChave : "padrao";
  const char *nome = e->teste.saidaIniNome[0] ? e->teste.saidaIniNome : "Saída padrão";
  EquipResultadoSaida *r = eqResBuscar(e, chave, nome, 1);
  if (!r) return;
  if (horaTexto && horaTexto[0]) eqCopia(r->dataTexto, sizeof r->dataTexto, horaTexto);
  switch (e->teste.tipo) {
    case EQUIP_TESTE_ESTEREO:
      r->estereoOuvidos = e->teste.totalOuvidos;
      r->estereoTotal = e->teste.canaisTotal;
      break;
    case EQUIP_TESTE_51:
      r->c51Ouvidos = e->teste.totalOuvidos;
      r->c51Total = e->teste.canaisTotal;
      break;
    case EQUIP_TESTE_71:
      r->c71Ouvidos = e->teste.totalOuvidos;
      r->c71Total = e->teste.canaisTotal;
      break;
    case EQUIP_TESTE_FORMATO:
      eqCopia(r->formatoNome, sizeof r->formatoNome, "Dolby Digital Plus");
      r->formatoOuvido = e->teste.totalOuvidos > 0 ? 1 : 0;
      break;
    default: break;
  }
  eqRecalcularFormatos(e);
}

void equip_teste_responder(EquipEstado *e, int ouviu, const char *horaTexto) {
  if (!e || e->teste.estado != EQUIP_TS_TOCANDO) return;
  equip_audio_parar();
  if (e->teste.canalIdx >= 0 && e->teste.canalIdx < e->teste.canaisTotal) {
    e->teste.ouvidos[e->teste.canalIdx] = ouviu ? 1 : 0;
    if (ouviu) e->teste.totalOuvidos++;
    else e->teste.totalNaoOuvidos++;
  }
  e->teste.canalIdx++;
  if (e->teste.canalIdx >= e->teste.canaisTotal) {
    e->teste.estado = EQUIP_TS_RESULTADO;
    e->teste.sinalAtivo = 0;
    eqGravarResultadoTeste(e, horaTexto);
    return;
  }
  e->teste.tempoRestante = EQUIP_TESTE_PRAZO_S;
  e->teste.sinalAtivo = equip_audio_tocar_canal(e->teste.tipo, e->teste.canalIdx);
}

void equip_teste_repetir(EquipEstado *e) {
  if (!e || e->teste.estado != EQUIP_TS_TOCANDO) return;
  e->teste.tempoRestante = EQUIP_TESTE_PRAZO_S;
  e->teste.sinalAtivo = equip_audio_tocar_canal(e->teste.tipo, e->teste.canalIdx);
}

void equip_teste_cancelar(EquipEstado *e) {
  if (!e || e->teste.estado == EQUIP_TS_INATIVO) return;
  equip_audio_parar();
  e->teste.sinalAtivo = 0;
  e->teste.motivo = EQUIP_INT_CANCELADO;
  e->teste.estado = EQUIP_TS_INTERROMPIDO;
}

void equip_teste_fechar(EquipEstado *e) {
  if (!e) return;
  equip_audio_parar();
  e->teste.sinalAtivo = 0;
  e->teste.estado = EQUIP_TS_INATIVO;
}

int equip_teste_passo(EquipEstado *e, float dt, const char *saidaAtualChave) {
  if (!e || e->teste.estado != EQUIP_TS_TOCANDO) return 0;
  // Começado sem rota (chave vazia), a saída que aparece no meio também interrompe.
  // Sem rota agora (pode ser só a pausa), vale o conjunto de saídas.
  if (saidaAtualChave && saidaAtualChave[0] ? strcmp(saidaAtualChave, e->teste.saidaIniChave) != 0
                                            : eqSaidasMudaram(e)) {
    equip_audio_parar();
    e->teste.sinalAtivo = 0;
    e->teste.motivo = EQUIP_INT_SAIDA_MUDOU;
    e->teste.estado = EQUIP_TS_INTERROMPIDO;
    return 1;
  }
  if (dt > 0.0f) e->teste.tempoRestante -= dt;
  if (e->teste.tempoRestante <= 0.0f) {
    equip_audio_parar();
    e->teste.tempoRestante = 0.0f;
    e->teste.sinalAtivo = 0;
    e->teste.motivo = EQUIP_INT_TEMPO_ESGOTADO;
    e->teste.estado = EQUIP_TS_INTERROMPIDO;
    return 1;
  }
  return 0;
}

// --- Sintese pura de tom de teste multicanal (-18 dBFS, suave, seguro para TV) -------------
int equip_gerar_tom_pcm(float *dst, int quadros, int canais, int canalAlvo, int taxaHz) {
  int i, c;
  float freq;
  if (!dst || quadros <= 0 || canais <= 0 || canais > EQUIP_CANAIS_MAX || taxaHz <= 0) return 0;
  if (canalAlvo < 0 || canalAlvo >= canais) canalAlvo = 0;
  // LFE/Subwoofer (canal 3 em 5.1/7.1) usa pulso grave de 85 Hz; demais usam chime 440+660 Hz.
  freq = (canais >= 6 && canalAlvo == 3) ? 85.0f : 440.0f;
  for (i = 0; i < quadros; i++) {
    float t = (float)i / (float)taxaHz;
    float u = (float)i / (float)quadros;
    float env = 0.5f * (1.0f - cosf((float)(2.0 * M_PI) * u));
    float s;
    if (canais >= 6 && canalAlvo == 3) {
      s = sinf((float)(2.0 * M_PI) * freq * t);
    } else {
      s = 0.72f * sinf((float)(2.0 * M_PI) * freq * t) +
          0.28f * sinf((float)(2.0 * M_PI) * (freq * 1.5f) * t);
    }
    s *= 0.14f * env;   // ~ -17 dBFS, volume baixo seguro
    for (c = 0; c < canais; c++) {
      dst[i * canais + c] = (c == canalAlvo) ? s : 0.0f;
    }
  }
  return quadros;
}

int equip_deve_avisar(const EquipPrefs *p, int ehProblema) {
  if (!p) return ehProblema ? 1 : 0;
  if (p->avisosConexao == EQUIP_AVISO_DESLIGADO) return 0;
  if (p->avisosConexao == EQUIP_AVISO_PROBLEMAS) return ehProblema ? 1 : 0;
  return 1;
}

// --- Saida de audio SDL (isolada para nao bloquear testes sem audio) -----------------------
#if !defined(EQUIP_SEM_SDL) && !defined(__EMSCRIPTEN__)
static SDL_AudioDeviceID eqAudioDev = 0;

void equip_audio_parar(void) {
  if (eqAudioDev) {
    SDL_ClearQueuedAudio(eqAudioDev);
    SDL_CloseAudioDevice(eqAudioDev);
    eqAudioDev = 0;
  }
}

int equip_audio_tocar_canal(EquipTesteTipo tipo, int canalIdx) {
  SDL_AudioSpec want, have;
  int ch = tipo == EQUIP_TESTE_71 ? 8 : tipo == EQUIP_TESTE_51 ? 6 : 2;
  int quadros = (EQUIP_TAXA_HZ * EQUIP_TOM_MS) / 1000;
  float *buf;
  int alvo = (tipo == EQUIP_TESTE_FORMATO) ? 0 : canalIdx;
  equip_audio_parar();
  if (getenv("NUVIO_EQUIP_SEM_AUDIO")) return 0;
  if (!(SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO)) {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return 0;
  }
  memset(&want, 0, sizeof want);
  want.freq = EQUIP_TAXA_HZ;
  want.format = AUDIO_F32SYS;
  want.channels = (Uint8)ch;
  want.samples = 1024;
  eqAudioDev = SDL_OpenAudioDevice(NULL, 0, &want, &have, SDL_AUDIO_ALLOW_CHANNELS_CHANGE);
  if (!eqAudioDev) return 0;
  ch = have.channels > 0 && have.channels <= EQUIP_CANAIS_MAX ? have.channels : 2;
  if (alvo >= ch) alvo = alvo % ch;
  buf = (float *)malloc((size_t)quadros * (size_t)ch * sizeof(float));
  if (!buf) { equip_audio_parar(); return 0; }
  equip_gerar_tom_pcm(buf, quadros, ch, alvo, have.freq > 0 ? have.freq : EQUIP_TAXA_HZ);
  if (tipo == EQUIP_TESTE_FORMATO && ch >= 2) {
    int i;
    for (i = 0; i < quadros; i++) buf[i * ch + 1] = buf[i * ch + 0];
  }
  SDL_QueueAudio(eqAudioDev, buf, (Uint32)((size_t)quadros * (size_t)ch * sizeof(float)));
  free(buf);
  SDL_PauseAudioDevice(eqAudioDev, 0);
  return 1;
}
#else
void equip_audio_parar(void) {}
int  equip_audio_tocar_canal(EquipTesteTipo tipo, int canalIdx) { (void)tipo; (void)canalIdx; return 0; }
#endif
