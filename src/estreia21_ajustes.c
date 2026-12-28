#include "estreia21_ajustes.h"
#include "ajustes.h"
#include "idioma.h"
#include "linguas.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>

// O idioma de uma fala de exemplo acompanha a faixa, não a interface. O
// original do filme mostrado na estreia é inglês. A prévia nunca muda o
// idioma original do título que estiver aberto no player.
static const char *amostra(const char *codigo) {
  if (!*codigo || !strcmp(codigo, "*") || !strcasecmp(codigo, "none")) return "";
  if (!strcmp(codigo, "~")) codigo = "en";
  // Casar as variantes ISO envolve procurar sinônimos da língua. A prévia
  // roda em cada quadro, a resolução só precisa rodar ao trocar a faixa.
  static char ultima[32];
  static const char *fala;
  if (fala && !strcmp(ultima, codigo)) return fala;
  fala = idioma_amostra_legenda(codigo);
  // Códigos vindos da conta podem usar um alias de três letras. Preferir a
  // variante exata do seletor antes de procurar uma equivalência por família.
  if (!fala) {
    for (int i = 2; i < ling_opcao_n(); i++) {
      const char *iso = ling_opcao_codigo(i);
      if (!ling_casa(codigo, iso)) continue;
      fala = idioma_amostra_legenda(iso);
      if (fala) break;
    }
  }
  if (fala) {
    snprintf(ultima, sizeof ultima, "%s", codigo);
    return fala;
  }
  return i18n(ling_nome(codigo));
}

static const char *idiomaDaFaixa(int i) {
  int v = e21_ajustes_valor(i);
  if (v) return ling_opcao_codigo(v);
  return i == E21_LEGENDA ? ling_conta_legenda_valor() : ling_conta_audio_valor();
}

static const char *nomeValor(int i) {
  int v = e21_ajustes_valor(i);
  switch (i) {
    case E21_AUDIO: case E21_LEGENDA: {
      const char *codigo = idiomaDaFaixa(i);
      if (!*codigo) return i18n("Da conta");
      if (!strcmp(codigo, "*")) return i18n("Todas");
      if (!strcmp(codigo, "~")) return i18n("Original");
      if (i == E21_LEGENDA && !strcasecmp(codigo, "none")) return i18n("Desligadas");
      return i18n(ling_nome(codigo));
    }
    case E21_VIDRO: return i18n(v == 1 ? "Sólido" : "Vidro");
    case E21_FOCO: return i18n(v == AJ_FOCO_DISCRETO ? "Discreto" : "Claro");
    case E21_MOVIMENTO: return i18n(v == 2 ? "Automático" : v == 1 ? "Ligado" : "Desligado");
  }
  return "";
}

const char *e21_ajustes_resumo(void) {
  static char texto[320];
  snprintf(texto, sizeof texto, i18n("Áudio: %s · Legenda: %s"), nomeValor(E21_AUDIO), nomeValor(E21_LEGENDA));
  return texto;
}

void e21_ajustes_previa(E21Quadro *q, int inicio) {
  static const char *const rotulos[E21_AJUSTES_N] = {
    "Áudio", "Legendas", "Aparência", "Foco do controle", "Reduzir movimento"
  };
  static const char *const icones[E21_AJUSTES_N] = {
    "aj_audio-lines", "aj_captions", "aj_layers", "aj_focus", "aj_activity"
  };
  static char audio[160], daConta[2][160];
  if (!q) return;
  q->solido = e21_ajustes_valor(E21_VIDRO) == 1;
  q->discreto = e21_ajustes_valor(E21_FOCO) == AJ_FOCO_DISCRETO;
  q->reduzido = q->reduzido || e21_ajustes_valor(E21_MOVIMENTO) == 1;
  snprintf(audio, sizeof audio, i18n("Áudio: %s"), nomeValor(E21_AUDIO));
  q->exemploAudio = audio;
  q->exemploLegenda = amostra(idiomaDaFaixa(E21_LEGENDA));
  if (inicio < 0 || inicio > (int)(sizeof q->linhas / sizeof *q->linhas) - E21_AJUSTES_N) return;
  for (int i = 0; i < E21_AJUSTES_N; i++) {
    int estado = !e21_ajustes_confirmado(i) ? E21_ALERTA :
                 q->atualizacao ? E21_OK : E21_NORMAL;
    const char *nome = nomeValor(i);
    // A mesma língua pode ser uma decisão local ou seguir futuras mudanças
    // da conta. No seletor essas duas opções precisam ser distinguíveis.
    if (!inicio && i <= E21_LEGENDA && !e21_ajustes_valor(i) && *idiomaDaFaixa(i)) {
      snprintf(daConta[i], sizeof daConta[i], "%s · %s", i18n("Da conta"), nome);
      nome = daConta[i];
    }
    q->linhas[inicio + i] = (E21Linha){ i18n(rotulos[i]), nome, icones[i], estado };
  }
  if (!inicio || q->nLinhas < inicio + E21_AJUSTES_N) q->nLinhas = inicio + E21_AJUSTES_N;
}
