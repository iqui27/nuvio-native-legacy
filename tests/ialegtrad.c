// IALEGTRAD — reproducao simulada: o video "anda" por posicoes e o worker e
// um poster falso. Prova: blocos a frente sao traduzidos a tempo, consenti-
// mento desligado nao envia nada, salto cancela e rearma, documento nunca
// tem buraco (original onde falta traducao). Nenhum byte de rede real.
#include "../src/ialegenda.c"
#include "../src/ialegtrad.c"
#include <assert.h>
#include <unistd.h>

// ---- poster simulado: traduz ecoando "PT:<texto>" para cada id ------------
int farolconsent_llm_ativo(void) { return 1; }
static int chamadas;
static int segurar;   // 1 = demora propositalmente (simula API lenta)
static char *posterFalso(const char *url, int segundos, const char *const *cab,
                         const char *corpo, int *http) {
  (void)segundos; (void)cab;
  chamadas++;
  *http = 200;
  if (!strstr(url, "/v1/ia/traduzir")) return NULL;
  if (segurar) usleep(60000);
  // monta {"falas":{"t0":"PT:...","t1":"PT:..."}} a partir dos blocos do corpo
  static char resp[16384];
  size_t o = 0;
  o += (size_t)snprintf(resp + o, sizeof resp - o, "{\"falas\":{");
  const char *p = corpo;
  int primeiro = 1;
  while ((p = strstr(p, "\"id\":\"")) != NULL) {
    p += 6;
    char id[24]; int n = 0;
    while (*p && *p != '"' && n < 23) id[n++] = *p++;
    id[n] = 0;
    const char *t = strstr(p, "\"texto\":\"");
    if (!t) break;
    t += 9;
    char txt[700]; int m = 0;
    while (*t && *t != '"' && m < 690) txt[m++] = *t++;
    txt[m] = 0;
    if (!primeiro) resp[o++] = ',';
    o += (size_t)snprintf(resp + o, sizeof resp - o, "\"%s\":\"PT:%s\"", id, txt);
    primeiro = 0;
    if (o > sizeof resp - 800) break;
  }
  o += (size_t)snprintf(resp + o, sizeof resp - o, "},\"conjunto\":\"x\",\"cache\":0}");
  return strdup(resp);
}

// SRT de 20 cues, 10s cada, cobrindo 200s de video.
static char srt[20000];
static void montarSrt(void) {
  size_t o = 0;
  for (int i = 0; i < 20; i++) {
    o += (size_t)snprintf(srt + o, sizeof srt - o,
        "%d\n00:%02d:%02d,000 --> 00:%02d:%02d,000\nHello world cue %d\n\n",
        i + 1, (i * 10) / 60, (i * 10) % 60,
        (i * 10 + 8) / 60, (i * 10 + 8) % 60, i);
  }
}

static void zerar(void) {
  chamadas = 0; segurar = 0;
  ialegtrad_encerrar();
}

// avanca a reproducao em passos, chamando quadro a cada passo e dando
// tempo dos fios trabalharem
static void reproduzir(double de, double ate, double passo) {
  for (double pos = de; pos <= ate; pos += passo) {
    ialegtrad_quadro(pos);
    usleep(40000);   // margem para o fio do worker simulado ir e voltar
  }
}

int main(void) {
  montarSrt();
  ialegenda_definir_poster(posterFalso);
  ialegenda_definir_url("https://worker.teste.invalid");
  ialegenda_definir_sem_auth(1);
  ialegenda_definir_ativo(1);

  // ---- sem consentimento: nada alimenta, nada sai -------------------------
  zerar();
  ialegenda_definir_consentimento(0);
  ialegtrad_alimentar(srt, "eng", 200.0);
  reproduzir(0, 2, 0.5);
  {
    IaLegTradStats st; ialegtrad_stats(&st);
    assert(st.cuesTotal == 0 && chamadas == 0);
    printf("PASS: sem consentimento o driver nem alimenta\n");
  }

  // ---- com consentimento: janelas a frente traduzem progressivamente ------
  zerar();
  ialegenda_definir_consentimento(1);
  ialegtrad_alimentar(srt, "eng", 200.0);
  {
    IaLegTradStats st; ialegtrad_stats(&st);
    assert(st.cuesTotal == 20);
  }
  reproduzir(0, 1.5, 0.3);
  {
    IaLegTradStats st; ialegtrad_stats(&st);
    assert(st.pedidos >= 1);
    assert(st.cuesTraduzidos > 0);
    printf("PASS: primeira janela traduzida com reproducao andando\n");
  }
  // segue o video: cobertura cresce acompanhando a posicao
  reproduzir(2, 60, 1.0);
  {
    IaLegTradStats st; ialegtrad_stats(&st);
    assert(st.cuesTraduzidos >= 10);
    printf("PASS: cobertura acompanha a posicao (%d/20 cues)\n", st.cuesTraduzidos);
  }

  // ---- salto: cancela em voo e rearma no trecho novo ----------------------
  zerar();
  ialegenda_definir_consentimento(1);
  segurar = 1;
  ialegtrad_alimentar(srt, "eng", 200.0);
  ialegtrad_quadro(0);
  usleep(30000);           // pedido em voo
  ialegtrad_invalidar();   // SALTOU para 150s
  reproduzir(150, 154, 0.5);
  {
    IaLegTradStats st; ialegtrad_stats(&st);
    // os cues do trecho 150s+ sao os traduzidos, nao os do comeco
    assert(st.cuesTraduzidos > 0);
    assert(traduzido[15][0] != 0 || traduzido[16][0] != 0 || traduzido[17][0] != 0);
    printf("PASS: salto rearma a janela no trecho novo\n");
  }

  // ---- documento sem buraco: montarDocumento cobre tudo --------------------
  {
    int cobertos = 0;
    char *doc = montarDocumento(&cobertos);
    assert(doc != NULL);
    assert(strstr(doc, "00:00:00,000 --> 00:00:08,000") != NULL);   // tempos originais
    // cue 0 nao traduzido neste cenario (salto): original presente
    if (!traduzido[0][0]) assert(strstr(doc, "Hello world cue 0") != NULL);
    // algum cue do trecho novo traduzido presente
    assert(strstr(doc, "PT:Hello world") != NULL);
    free(doc);
    printf("PASS: documento sem buraco, tempos originais preservados\n");
  }

  // ---- troca de episodio: encerrar limpa tudo ------------------------------
  ialegtrad_encerrar();
  {
    IaLegTradStats st; ialegtrad_stats(&st);
    assert(st.cuesTotal == 0 && st.cuesTraduzidos == 0);
    printf("PASS: encerrar limpa estado\n");
  }

  // ---- legenda nao-ingles nao alimenta -------------------------------------
  zerar();
  ialegenda_definir_consentimento(1);
  ialegtrad_alimentar(srt, "por", 200.0);
  reproduzir(0, 1, 0.5);
  {
    IaLegTradStats st; ialegtrad_stats(&st);
    assert(st.cuesTotal == 0 && chamadas == 0);
    printf("PASS: piloto so aceita ingles\n");
  }

  printf("ialegtrad: ok\n");
  return 0;
}
