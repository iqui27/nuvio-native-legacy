// Testes unitarios do Kit de Avatares v1 (src/avatar_kit.c):
// - 54 camadas PNG 512x512 presentes e validas;
// - 8 exemplos OPa2d: composicao sem cache vs cache bit-exata;
// - Paridade vs examples/0..7.png sobre branco e preto (MAE < 1.0/255 por canal);
// - Round-trip do encoder PNG zlib (0 pixels diferentes RGBA);
// - Indices invalidos e diretorios inexistentes retornam NULL sem crash.
#include "avatar_kit.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef SDL_PIXELFORMAT_RGBA32
#define TEST_RGBA32 SDL_PIXELFORMAT_RGBA32
#elif SDL_BYTEORDER == SDL_BIG_ENDIAN
#define TEST_RGBA32 SDL_PIXELFORMAT_RGBA8888
#else
#define TEST_RGBA32 SDL_PIXELFORMAT_ABGR8888
#endif

static int falhas = 0;

#define EXIGIR(cond, ...) do { \
  if (!(cond)) { \
    fprintf(stderr, "FAIL (%s:%d): ", __FILE__, __LINE__); \
    fprintf(stderr, __VA_ARGS__); \
    fprintf(stderr, "\n"); \
    falhas++; \
  } \
} while (0)

static SDL_Surface *carregarRgba(const char *path) {
  SDL_RWops *rw = SDL_RWFromFile(path, "rb");
  if (!rw) return NULL;
  SDL_Surface *raw = IMG_Load_RW(rw, 1);
  if (!raw) return NULL;
  if (raw->format && raw->format->format == TEST_RGBA32) return raw;
  SDL_Surface *conv = SDL_ConvertSurfaceFormat(raw, TEST_RGBA32, 0);
  SDL_FreeSurface(raw);
  return conv;
}

static size_t contarPixelsDiferentes(const SDL_Surface *a, const SDL_Surface *b) {
  if (!a || !b || a->w != b->w || a->h != b->h) return (size_t)-1;
  size_t diff = 0;
  for (int y = 0; y < a->h; y++) {
    const Uint8 *pa = (const Uint8 *)a->pixels + (size_t)y * (size_t)a->pitch;
    const Uint8 *pb = (const Uint8 *)b->pixels + (size_t)y * (size_t)b->pitch;
    for (int x = 0; x < a->w; x++, pa += 4, pb += 4) {
      if (pa[0] != pb[0] || pa[1] != pb[1] || pa[2] != pb[2] || pa[3] != pb[3]) diff++;
    }
  }
  return diff;
}

static double maeSobreFundo(const SDL_Surface *a, const SDL_Surface *b, unsigned bg) {
  double soma[3] = { 0.0, 0.0, 0.0 };
  double n = (double)a->w * (double)a->h;
  for (int y = 0; y < a->h; y++) {
    const Uint8 *pa = (const Uint8 *)a->pixels + (size_t)y * (size_t)a->pitch;
    const Uint8 *pb = (const Uint8 *)b->pixels + (size_t)y * (size_t)b->pitch;
    for (int x = 0; x < a->w; x++, pa += 4, pb += 4) {
      for (int c = 0; c < 3; c++) {
        int va = (int)((pa[c] * (unsigned)pa[3] + bg * (255u - (unsigned)pa[3]) + 127u) / 255u);
        int vb = (int)((pb[c] * (unsigned)pb[3] + bg * (255u - (unsigned)pb[3]) + 127u) / 255u);
        soma[c] += fabs((double)(va - vb));
      }
    }
  }
  double m = soma[0] / n;
  if (soma[1] / n > m) m = soma[1] / n;
  if (soma[2] / n > m) m = soma[2] / n;
  return m;
}

static void testar54Camadas(const char *dirArte) {
  static const struct { const char *parte; int n; } specs[] = {
    { "back", 5 }, { "band", 5 }, { "skin", 5 }, { "hair", 20 },
    { "brows", 5 }, { "face", 3 }, { "nose", 5 }, { "glasses", 1 }, { "phones", 5 }
  };
  int total = 0;
  for (size_t i = 0; i < sizeof specs / sizeof specs[0]; i++) {
    for (int id = 0; id < specs[i].n; id++) {
      char path[1024];
      snprintf(path, sizeof path, "%s/avatares-v1/layers/%s-%d.png", dirArte, specs[i].parte, id);
      SDL_Surface *s = carregarRgba(path);
      EXIGIR(s != NULL, "camada ausente ou invalida: %s", path);
      if (s) {
        EXIGIR(s->w == 512 && s->h == 512, "dimensao inesperada em %s: %dx%d", path, s->w, s->h);
        int temTransp = 0, temOpaco = 0;
        for (int y = 0; y < s->h; y++) {
          const Uint8 *p = (const Uint8 *)s->pixels + (size_t)y * (size_t)s->pitch;
          for (int x = 0; x < s->w; x++, p += 4) {
            if (p[3] == 0) temTransp = 1;
            if (p[3] > 0) temOpaco = 1;
          }
        }
        EXIGIR(temTransp && temOpaco, "alfa inesperado em %s (transp=%d opaco=%d)", path, temTransp, temOpaco);
        SDL_FreeSurface(s);
      }
      total++;
    }
  }
  EXIGIR(total == 54, "esperadas 54 camadas, verificado %d", total);
  printf("ok  54 camadas PNG 512x512 RGBA verificadas\n");
}

static void testarExemplosERoundTrip(const char *dirArte, const char *dirTmp, const char *dirRef) {
  int comparadosRef = 0;
  avatar_kit_dir(dirArte);
  EXIGIR(strcmp(avatar_kit_dir_atual(), dirArte) == 0, "avatar_kit_dir_atual divergente");

  for (int i = 0; i < AVATAR_KIT_EXEMPLOS_N; i++) {
    NvLook v = avatar_kit_exemplo(i);
    EXIGIR(avatar_kit_valido(v) == 1, "exemplo %d invalido", i);

    SDL_Surface *direto = avatar_kit_compor(NULL, v);
    SDL_Surface *cacheado = avatar_kit_compor_cache(NULL, v);
    EXIGIR(direto != NULL, "avatar_kit_compor falhou no exemplo %d", i);
    EXIGIR(cacheado != NULL, "avatar_kit_compor_cache falhou no exemplo %d", i);

    if (direto && cacheado) {
      size_t dCache = contarPixelsDiferentes(direto, cacheado);
      EXIGIR(dCache == 0, "exemplo %d: cacheado difere do direto em %zu pixels", i, dCache);

      char outPng[1024];
      snprintf(outPng, sizeof outPng, "%s/exemplo-%d.png", dirTmp, i);
      int rc = avatar_kit_salvar_png(direto, outPng);
      EXIGIR(rc == 0, "avatar_kit_salvar_png falhou no exemplo %d", i);

      SDL_Surface *lido = carregarRgba(outPng);
      EXIGIR(lido != NULL, "IMG_Load falhou ao reler %s", outPng);
      if (lido) {
        size_t dPng = contarPixelsDiferentes(direto, lido);
        EXIGIR(dPng == 0, "exemplo %d: round-trip PNG zlib diferiu em %zu pixels", i, dPng);

        if (dirRef && dirRef[0]) {
          char refPng[1024];
          snprintf(refPng, sizeof refPng, "%s/%d.png", dirRef, i);
          SDL_Surface *ref = carregarRgba(refPng);
          if (ref) {
            double maeBranco = maeSobreFundo(lido, ref, 255u);
            double maePreto = maeSobreFundo(lido, ref, 0u);
            printf("ok  exemplo %d [%d,%d,%d,%d,%d,%d]: MAE branco=%.4f/255 preto=%.4f/255\n",
                   i, v.skin, v.cut, v.hair, v.gear, v.accent, v.face, maeBranco, maePreto);
            EXIGIR(maeBranco < 1.0, "exemplo %d MAE branco=%.4f >= 1.0", i, maeBranco);
            EXIGIR(maePreto < 1.0, "exemplo %d MAE preto=%.4f >= 1.0", i, maePreto);
            SDL_FreeSurface(ref);
            comparadosRef++;
          }
        }
        SDL_FreeSurface(lido);
      }
    }
    SDL_FreeSurface(direto);
    SDL_FreeSurface(cacheado);
  }

  // Testar modulo negativo e acima de 7 em avatar_kit_exemplo.
  NvLook exNeg = avatar_kit_exemplo(-1);
  NvLook ex7 = avatar_kit_exemplo(7);
  EXIGIR(memcmp(&exNeg, &ex7, sizeof(NvLook)) == 0, "avatar_kit_exemplo(-1) deve bater com exemplo 7");

  // Segunda passagem no cache incremental (alterando apenas um campo por vez).
  NvLook base = avatar_kit_exemplo(0);
  for (int face = 0; face < AVATAR_KIT_FACE_N; face++) {
    base.face = face;
    SDL_Surface *a = avatar_kit_compor(dirArte, base);
    SDL_Surface *b = avatar_kit_compor_cache(dirArte, base);
    EXIGIR(a && b && contarPixelsDiferentes(a, b) == 0, "cache incremental divergiu em face=%d", face);
    SDL_FreeSurface(a);
    SDL_FreeSurface(b);
  }
  avatar_kit_liberar_cache();

  if (dirRef && dirRef[0]) {
    EXIGIR(comparadosRef == AVATAR_KIT_EXEMPLOS_N,
           "esperados 8 exemplos comparados em %s, achou %d", dirRef, comparadosRef);
  }
  printf("ok  8 exemplos OPa2d: direto==cacheado e round-trip PNG zlib bit-exato (0 diffs)\n");
}

static void testarVariantes(const char *dirArte) {
  NvLook v = { 0, 2, 0, 3, 0, 1 };
  int *campos[] = { &v.skin, &v.hair, &v.accent, &v.cut };
  const int n[] = { AVATAR_KIT_SKIN_N, AVATAR_KIT_HAIR_N, AVATAR_KIT_ACCENT_N, AVATAR_KIT_CUT_N };
  for (int i = 0; i < 4; i++) {
    SDL_Surface *anterior = NULL;
    for (int j = 0; j < n[i]; j++) {
      *campos[i] = j;
      SDL_Surface *direto = avatar_kit_compor(dirArte, v);
      SDL_Surface *cache = avatar_kit_compor_cache(dirArte, v);
      EXIGIR(direto && cache && contarPixelsDiferentes(direto, cache) == 0,
             "variante %d/%d divergiu com cache", i, j);
      if (anterior && direto)
        EXIGIR(contarPixelsDiferentes(anterior, direto) > 0, "variante repetida %d/%d", i, j);
      SDL_FreeSurface(anterior);
      SDL_FreeSurface(cache);
      anterior = direto;
    }
    SDL_FreeSurface(anterior);
  }
  avatar_kit_liberar_cache();
}

static void testarInvalidos(const char *dirArte, const char *dirTmp) {
  static const NvLook invalidos[] = {
    { -1, 0, 0, 0, 0, 0 },
    {  AVATAR_KIT_SKIN_N, 0, 0, 0, 0, 0 },
    {  0, AVATAR_KIT_CUT_N, 0, 0, 0, 0 },
    {  0, -1, 0, 0, 0, 0 },
    {  0, 0, AVATAR_KIT_HAIR_N, 0, 0, 0 },
    {  0, 0, 0, 4, 0, 0 },
    {  0, 0, 0, 0, AVATAR_KIT_ACCENT_N, 0 },
    {  0, 0, 0, 0, 0, 3 },
  };
  for (size_t i = 0; i < sizeof invalidos / sizeof invalidos[0]; i++) {
    EXIGIR(avatar_kit_valido(invalidos[i]) == 0, "invalido[%zu] aceito", i);
    EXIGIR(avatar_kit_compor(dirArte, invalidos[i]) == NULL, "compor aceitou invalido[%zu]", i);
    EXIGIR(avatar_kit_compor_cache(dirArte, invalidos[i]) == NULL, "compor_cache aceitou invalido[%zu]", i);
  }

  // Diretorio ausente (ex.: TPK .so-only sem avatares-v1/) -> NULL limpo sem crash.
  NvLook ok = avatar_kit_exemplo(0);
  EXIGIR(avatar_kit_compor("/dev/shm/dir-inexistente-avatares-v1", ok) == NULL,
         "compor deveria falhar em dir inexistente");
  EXIGIR(avatar_kit_compor_cache("/dev/shm/dir-inexistente-avatares-v1", ok) == NULL,
         "compor_cache deveria falhar em dir inexistente");

  avatar_kit_dir("");
  EXIGIR(avatar_kit_compor(NULL, ok) == NULL, "compor deveria falhar com dir vazio");

  // Salvar PNG com parametros invalidos -> -1 limpo.
  EXIGIR(avatar_kit_salvar_png(NULL, "/dev/shm/nao.png") == -1, "salvar_png aceitou NULL");
  char badPath[1024];
  snprintf(badPath, sizeof badPath, "%s/sub-nao-existe/x.png", dirTmp);
  SDL_Surface *s = avatar_kit_compor(dirArte, ok);
  EXIGIR(s != NULL, "compor falhou ao preparar teste de erro PNG");
  if (s) {
    EXIGIR(avatar_kit_salvar_png(s, badPath) == -1, "salvar_png aceitou caminho inexistente");
    SDL_FreeSurface(s);
  }
  avatar_kit_liberar_cache();
  printf("ok  indices invalidos e diretorios ausentes rejeitados sem crash\n");
}

static void testarStudio3D(const char *arte, const char *tmp) {
  avatar_kit_dir(arte);
  int antes = falhas;
  for (int id = 0; id < AVATAR_3D_ROSTOS; id++) {
    NvLook3D v = avatar_kit_padrao_3d(id+1);
    EXIGIR(v.id == id && avatar_kit_valido_3d(v), "preset 3D %d", id);
    SDL_Surface *mini = avatar_kit_miniatura_3d(AVATAR_3D_MINI_ROSTO,id);
    EXIGIR(mini && mini->w == 168 && mini->h == 168, "miniatura do rosto %d", id);
    SDL_FreeSurface(mini);
    SDL_Surface *repousos[AVATAR_3D_CORTES] = {0};
    for (int corte = 0; corte < AVATAR_3D_CORTES; corte++) {
      v.cut = corte;
      SDL_Surface *quadros[AVATAR_3D_QUADROS];
      for (int e = 0; e < AVATAR_3D_QUADROS; e++) {
        SDL_Surface *s = quadros[e] = avatar_kit_compor_3d(arte,v,e);
        EXIGIR(s && s->format->format == TEST_RGBA32 && s->w == 512 && s->h == 512,
               "quadro ausente %d / %d / %d", id,corte,e);
        if (!s) continue;
        Uint8 *px = s->pixels;
        EXIGIR(!px[3] && px[256*s->pitch+256*4+3] == 255,
               "alpha invalido %d / %d / %d",id,corte,e);
        for (int j = 0; j < e; j++)
          EXIGIR(contarPixelsDiferentes(quadros[j],s) > 1000, "expressao repetida %d / %d",id,corte);
      }
      repousos[corte] = quadros[AVATAR_3D_REPOUSO];
      for (int j = 0; j < corte; j++) {
        if (repousos[j] && repousos[corte])
          EXIGIR(maeSobreFundo(repousos[j],repousos[corte],255) > 2,
                 "cortes repetidos no rosto %d: %d e %d",id,j,corte);
      }
      for (int e = 1; e < AVATAR_3D_QUADROS; e++) SDL_FreeSurface(quadros[e]);
      NvLook3D cor = v;
      cor.tint = 6;
      SDL_Surface *tingido = avatar_kit_compor_3d(arte,cor,AVATAR_3D_REPOUSO);
      if (avatar_kit_sem_cabelo_3d(v))
        EXIGIR(!tingido, "aceitou tintura sem cabelo %d / %d",id,corte);
      else
        EXIGIR(tingido && repousos[corte] && contarPixelsDiferentes(repousos[corte],tingido) > 500,
               "tintura sem efeito %d / %d",id,corte);
      SDL_FreeSurface(tingido);
    }
    for (int c = 0; c < AVATAR_3D_CORTES; c++) SDL_FreeSurface(repousos[c]);
  }
  NvLook3D ana = avatar_kit_padrao_3d(1);
  SDL_Surface *base = avatar_kit_compor_3d(NULL,ana,0);
  for (int i = 1; i < AVATAR_3D_OCULOS; i++) {
    NvLook3D v = ana;
    v.frame = i;
    SDL_Surface *clara = avatar_kit_compor_3d(arte,v,0);
    EXIGIR(base && clara && contarPixelsDiferentes(base,clara) > 500, "armacao %d",i);
    for (v.lens = 1; i != 10 && v.lens < AVATAR_3D_LENTES; v.lens++) {
      SDL_Surface *s = avatar_kit_compor_3d(arte,v,0);
      EXIGIR(clara && s && contarPixelsDiferentes(clara,s) > 500, "lente %d / %d",i,v.lens);
      SDL_FreeSurface(s);
    }
    SDL_FreeSurface(clara);
  }
  for (int i = 1; i < AVATAR_3D_BRINCOS; i++) {
    NvLook3D v = ana;
    v.jewel = i;
    size_t pixels[3];
    for (v.side = 0; v.side < 3; v.side++) {
      SDL_Surface *s = avatar_kit_compor_3d(arte,v,0);
      pixels[v.side] = contarPixelsDiferentes(base,s);
      EXIGIR(base && s && pixels[v.side] > 50, "brinco %d / %d",i,v.side);
      SDL_FreeSurface(s);
    }
    EXIGIR(pixels[0] == pixels[1] + pixels[2], "lados do brinco %d",i);
  }
  NvLook3D cor = ana;
  int *campos[] = {&cor.skin,&cor.iris,&cor.tint};
  const int limites[] = {AVATAR_3D_TONS,AVATAR_3D_IRIS,AVATAR_3D_TONS};
  for (int i = 0; i < 3; i++) {
    for (int j = 1; j < limites[i]; j++) {
      *campos[i] = j;
      SDL_Surface *s = avatar_kit_compor_3d(arte,cor,0);
      EXIGIR(base && s && contarPixelsDiferentes(base,s) > 50, "cor %d / %d",i,j);
      SDL_FreeSurface(s);
    }
    *campos[i] = 0;
  }
  SDL_FreeSurface(base);
  for (int i = 1; i <= AVATAR_3D_ROSTOS; i++) {
    for (int corte = 0; corte < AVATAR_KIT_CUT_N; corte++) {
      for (int tom = 0; tom < AVATAR_KIT_SKIN_N; tom++) {
        NvLook v = {tom,corte,tom,tom%4,tom,tom%3};
        NvLook3D proposto = avatar_kit_adaptar_3d(i,v);
        EXIGIR(avatar_kit_valido_3d(proposto), "sugestao invalida %d/%d/%d",i,corte,tom);
        EXIGIR(avatar_kit_sem_cabelo_3d(proposto) == (corte == 4), "corte sem cabelo");
        EXIGIR(avatar_kit_tecido_3d(proposto) == (corte == 3), "perdeu a touca");
        EXIGIR(!!proposto.frame == !!(v.gear&2) && !proposto.jewel, "acessorio trocado");
        EXIGIR(proposto.gesture == (v.face == 1 ? 3 : v.face), "expressao trocada");
      }
    }
  }
  NvLook3D invalido = ana;
  invalido.id = AVATAR_3D_ROSTOS;
  EXIGIR(!avatar_kit_valido_3d(invalido), "aceitou rosto inexistente");
  invalido = ana; invalido.frame = AVATAR_3D_OCULOS;
  EXIGIR(!avatar_kit_valido_3d(invalido), "aceitou armacao inexistente");
  invalido = ana; invalido.jewel = AVATAR_3D_BRINCOS;
  EXIGIR(!avatar_kit_valido_3d(invalido), "aceitou brinco inexistente");
  invalido = ana;
  invalido.frame = 10; invalido.lens = 4;
  EXIGIR(!avatar_kit_valido_3d(invalido), "aceitou lente em oculos escuros");
  invalido = ana; invalido.side = 2;
  EXIGIR(!avatar_kit_valido_3d(invalido), "aceitou lado sem joia");
  invalido = ana; invalido.id = 1; invalido.cut = 1; invalido.tint = 7;
  EXIGIR(!avatar_kit_valido_3d(invalido), "aceitou tinta sem cabelo");
  EXIGIR(!avatar_kit_compor_3d(arte,ana,AVATAR_3D_QUADROS) && !avatar_kit_compor_3d(arte,invalido,0),
         "composicao invalida nao foi recusada");
  EXIGIR(!avatar_kit_compor_3d("/pasta-inexistente-studio",ana,0),
         "cache ignorou a troca de pasta");
  // Alguns estágios ainda convertem WebP para PNG. A mesma composição deve
  // funcionar com ambos, inclusive com os recortes de óculos e brincos.
  char caminho[1200], saida[1200];
  snprintf(saida,sizeof saida,"%s/avatares-v2",tmp);
  if (mkdir(saida,0700) != 0) {
    EXIGIR(0, "diretorio para simular pacote PNG");
    avatar_kit_liberar_cache();
    return;
  }
  static const char *nomes[] = {"ana","oculos-2","brinco-6","yunax","oculos-15","brinco-15"};
  for (size_t i = 0; i < sizeof nomes / sizeof nomes[0]; i++) {
    snprintf(caminho,sizeof caminho,"%s/avatares-v2/%s.webp",arte,nomes[i]);
    snprintf(saida,sizeof saida,"%s/avatares-v2/%s.png",tmp,nomes[i]);
    SDL_Surface *s = carregarRgba(caminho);
    if (!s) {
      snprintf(caminho,sizeof caminho,"%s/avatares-v2/%s.png",arte,nomes[i]);
      s = carregarRgba(caminho);
    }
    EXIGIR(s && !avatar_kit_salvar_png(s,saida), "conversao de %s",nomes[i]);
    SDL_FreeSurface(s);
  }
  ana.frame = 2; ana.lens = 1; ana.jewel = 6;
  NvLook3D yuna = avatar_kit_exemplo_3d(15);
  yuna.cut = 3; yuna.frame = 15; yuna.lens = 3; yuna.jewel = 15;
  const NvLook3D looks[] = {ana,yuna};
  for (size_t i = 0; i < SDL_arraysize(looks); i++) {
    SDL_Surface *a = avatar_kit_compor_3d(arte,looks[i],AVATAR_3D_PISCADA);
    SDL_Surface *b = avatar_kit_compor_3d(tmp,looks[i],AVATAR_3D_PISCADA);
    EXIGIR(a && b && !contarPixelsDiferentes(a,b), "WebP e PNG divergiram no rosto %d",looks[i].id);
    SDL_FreeSurface(a);
    SDL_FreeSurface(b);
  }
  avatar_kit_liberar_cache();
  if (falhas == antes)
    printf("ok  Studio 3D: WebP e PNG, %d rostos, %d visuais, %d quadros, paletas, %d armações e %d brincos\n",
           AVATAR_3D_ROSTOS,AVATAR_3D_ROSTOS*AVATAR_3D_CORTES,
           AVATAR_3D_ROSTOS*AVATAR_3D_CORTES*AVATAR_3D_QUADROS,AVATAR_3D_OCULOS-1,AVATAR_3D_BRINCOS-1);
}

int main(int argc, char **argv) {
  const char *dirArte = argc > 1 ? argv[1] : "deploy/app/art";
  const char *dirTmp  = argc > 2 ? argv[2] : "/dev/shm";
  const char *dirRef  = argc > 3 ? argv[3] : "";

  if ((IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG) != IMG_INIT_PNG) {
    fprintf(stderr, "IMG_Init(PNG) falhou: %s\n", IMG_GetError());
    return 2;
  }

  testar54Camadas(dirArte);
  testarExemplosERoundTrip(dirArte, dirTmp, dirRef);
  testarVariantes(dirArte);
  testarInvalidos(dirArte, dirTmp);
  testarStudio3D(dirArte,dirTmp);

  IMG_Quit();
  if (falhas > 0) {
    fprintf(stderr, "avatar_kit: %d falha(s)\n", falhas);
    return 1;
  }
  printf("avatar_kit: tudo ok\n");
  return 0;
}
