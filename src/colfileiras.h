#ifndef NV_COLFILEIRAS_H
#define NV_COLFILEIRAS_H
// Main-thread publication of collection identities into the local Home editor.
// Does not push anything to the account or overwrite personal row choices.
void colfileiras_sincronizar(void);
int colfileiras_receber(const char *json);
int colfileiras_receber_cache(const char *json);
int colfileiras_receber_semente(const char *json);
// The three above in two steps: preparar reads the body on any thread and looks at
// no live state (NULL = out of memory, use the calls above); adotar publishes on
// the main thread and consumes `p`.
typedef struct ColFilPronta ColFilPronta;
ColFilPronta *colfileiras_preparar(const char *json);
int colfileiras_adotar(ColFilPronta *p, int fresco, int semente);
void colfileiras_soltar(ColFilPronta *p);
int colfileiras_perfil_vazio(void);
void colfileiras_contexto(void);
#endif
