// Synthetic counterexamples for the CMSD estimated throughput (etp) signal.
// Standalone process. No provider requests or updates to playback state.
#include "streamfit.h"
#include <assert.h>
#include <stdio.h>

static const char *url = "https://media.invalid/clip.mp4";
static const uint64_t bytes = 112500000; // 15 Mb/s over 60 seconds

static StreamfitClasse classify(const int *samples, int count, int *p20) {
    StreamfitFoto snapshot;
    StreamfitResultado result;
    streamfit_limpar();
    streamfit_rede(1);
    if (count) assert(streamfit_passiva(1, url, samples, count, 50000) == count);
    streamfit_foto(&snapshot, 50000);
    StreamfitClasse c = streamfit_classificar(&snapshot, url, bytes, 60, &result);
    if (p20) *p20 = result.sustentadoKbps;
    return c;
}

static StreamfitClasse constant_window(int throughput) {
    int window[5];
    for (int i = 0; i < 5; ++i) window[i] = throughput;
    return classify(window, 5, NULL);
}

static void compare(const char *name, int client, int etp, int next,
                    StreamfitClasse expectedLocal, StreamfitClasse expectedMix,
                    StreamfitClasse expectedMin) {
    const char *labels[] = {"unknown", "fits", "heavy"};
    int samples[10], p20;
    for (int i = 0; i < 10; ++i) samples[i] = client + i * 100;
    samples[0] = 0; samples[1] = client;
    StreamfitClasse local = classify(samples, client < 0 ? 0 : 10, &p20);
    // Compare signals only after obtaining a usable window for this host.
    StreamfitClasse mix = local, minimum = local;
    if (local != SF_DESCONHECIDA && etp > 0) {
        mix = constant_window((etp + p20) / 2);
        minimum = constant_window(etp < p20 ? etp : p20);
    }
    assert(local == expectedLocal && mix == expectedMix && minimum == expectedMin);
    printf("%s,%d,%d,%s,%s,%s,%s\n", name, client, etp, labels[local],
           labels[mix], labels[minimum], labels[constant_window(next)]);
}

int main(void) {
    puts("scenario,client_p20_kbps,server_etp_kbps,local,blend_50_50,min_throughput,future_fixture");
    compare("slow_wifi", 12000, 60000, 13000, SF_PESADA, SF_ADEQUADA, SF_PESADA);
    compare("slow_origin", 60000, 12000, 12000, SF_ADEQUADA, SF_ADEQUADA, SF_PESADA);
    compare("pessimistic_origin", 50000, 16000, 50000, SF_ADEQUADA, SF_ADEQUADA, SF_PESADA);
    compare("agreement", 35000, 32000, 30000, SF_ADEQUADA, SF_ADEQUADA, SF_ADEQUADA);
    compare("no_client", -1, 60000, 12000, SF_DESCONHECIDA, SF_DESCONHECIDA, SF_DESCONHECIDA);
    compare("no_server", 18000, -1, 19000, SF_PESADA, SF_PESADA, SF_PESADA);
    return 0;
}
