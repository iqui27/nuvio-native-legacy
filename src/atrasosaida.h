// Atraso do áudio por saída de som (TV, fone, soundbar), guardado por TV e não
// por perfil: é do aparelho. Só o Android informa a saída.
#ifndef NV_ATRASOSAIDA_H
#define NV_ATRASOSAIDA_H
#include <stddef.h>

// A interface só aparece onde o app muda o atraso durante o filme.
#if (defined(NV_ANDROID) && defined(NV_ANDROID_AUDIO_DELAY_EXPERIMENT) && NV_ANDROID_AUDIO_DELAY_EXPERIMENT) || defined(NV_SOM_SAIDA_TESTE)
#define NV_ATRASO_SAIDA 1
#endif

enum { SOM_DESCONHECIDA = 0, SOM_TV, SOM_FONE, SOM_SOUNDBAR, SOM_N };
enum { SOM_SAIDAS_MAX = 8 };

// `tipo` e o AudioDeviceInfo.TYPE_* do Android.
int som_grupo_tipo(int tipo);
// Saída + título, limitado à faixa do player.
int som_somar(int saida, int titulo);

// Fio SDL. Grupo desconhecido vale sempre 0.
int som_atraso(int grupo);
void som_atraso_definir(int grupo, int ms);

// De qualquer fio (JNI). `rota` 0 = o sistema nao disse.
void som_rota_definir(int tipo);
void som_lista_definir(const int *tipos, const char *const *nomes, int n, int rota);
int som_grupo_atual(void);
int som_rota(void);
// Copia o item `i`; devolve quantos há. `som_geracao` muda quando a lista ou a rota mudam.
int som_lista(int i, int *tipo, char *nome, size_t n);
unsigned som_geracao(void);

#endif
