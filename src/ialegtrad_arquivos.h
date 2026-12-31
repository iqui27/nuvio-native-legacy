#ifndef NV_IALEGTRAD_ARQUIVOS_H
#define NV_IALEGTRAD_ARQUIVOS_H

#if defined(NV_TPK) || defined(NV_WEBOS) || defined(NV_ANDROID) || defined(NV_TESTE_CACHE_TRAD)
#define TRAD_CACHE
#define TRAD_SLOTS 12
#define TRAD_ARQUIVO "ialeg-%02d.bin"

void ialegtrad_cache_esquecer(void);
void ialegtrad_cache_esquecer_perfil(unsigned long long conta, int indice);
unsigned ialegtrad_cache_geracao(void);
int ialegtrad_cache_travar(unsigned geracao);
void ialegtrad_cache_destravar(void);
#else
static inline void ialegtrad_cache_esquecer(void) {}
static inline void ialegtrad_cache_esquecer_perfil(unsigned long long conta, int indice) { (void)conta; (void)indice; }
#endif
#endif
