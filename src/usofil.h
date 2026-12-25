// O USO DA HOME, SO NESTA TV (Sua Home do seu jeito, 25/12/2026): que fileiras a pessoa abre,
// o que ela toca a partir delas, em que dias, quanto para em cenas e em posteres, e se o
// destaque serve para alguma coisa. Um arquivo pequeno por perfil; nada sai do aparelho, e
// "Zerar o gosto" apaga. Os numeros caem pela metade a cada 30 dias: vale o habito de agora.
#ifndef NV_USOFIL_H
#define NV_USOFIL_H
#define USO_FIL_MAX 64
#define USO_CHAVE 192   // FIL_CHAVE
typedef struct { char chave[USO_CHAVE]; float abertas, tocadas; int ultimoDia; float dia[7]; } UsoFil;   // dia[0] = segunda
typedef struct {
  int perfil, noites, primeiroDia, ultimoDia, meiaVida;
  float destaqueVisto, destaqueAberto;      // dias em que o destaque apareceu; vezes em que foi aberto
  float segCena, segPoster; int nCena, nPoster;   // tempo parado num cartao de cada forma, e quantas paradas
  int n; UsoFil f[USO_FIL_MAX];
} UsoHome;
void usofil_abriu(const char *chave, const char *imdb);   // chave NULL = pelo destaque
void usofil_tocou(const char *imdb);                      // o play do que saiu de uma fileira ha pouco
void usofil_parou(int cena, float seg);
void usofil_na_home(void);                                // a Home esta a vista: conta a noite
void usofil_passo(void);                                  // grava, no maximo a cada 40 s
void usofil_ler(UsoHome *out);
void usofil_zerar(void);                                  // apaga o do perfil ativo
void usofil_esquecer(void);                               // logout: solta a memoria
// Puras, para o teste.
int  usofil_texto(const UsoHome *u, char *dst, int cap);
int  usofil_de_texto(UsoHome *u, const char *s);
void usofil_envelhecer(UsoHome *u, int hoje);
#endif
