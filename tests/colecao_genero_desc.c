// Registra um catálogo de manifesto no cache real da descoberta, sem rede.
#include "../src/descoberta.c"

void registrarManifestoGenero(const char *base) {
  const char *catalogo = "{\"extra\":[{\"name\":\"genre\",\"options\":[\"Action\",\"Comedy\"]}]}";
  registrarNomeCatalogo(base, "movie", "long-url", "Long URL");
  registrarGenerosCatalogo(base, "movie", "long-url", catalogo, js_fim(catalogo));
}
