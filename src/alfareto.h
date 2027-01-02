// ALFA RETO NA LG: a transparencia da interface sobre o video sai certa na tela.
//
// O framebuffer guarda a cor ja multiplicada pelo alfa. MEDIDO na LG C9 (webOS 4.10.2, Mali-G71,
// 02/01/2027): ao por a interface sobre o plano de video a TV multiplica a cor pelo alfa DE NOVO.
// Branco a 50% sai 64/122/181 sobre preto/cinza/branco em vez de 128/186/245. Por isso, com video
// por baixo, o quadro e desenhado numa textura e o ultimo passe escreve na janela cor / alfa
// (gpunivel.c). Alfa 0 da 0; opaco e preto translucido sao pontos fixos da conta.
//
// So o webOS 4.10 foi medido. Uma TV que ja mistura certo ficaria CLARA demais com a correcao: ela
// nasce desligada em toda outra versao (4.0 a 4.9 tambem), e quando a versao nao pode ser lida. A TCL
// (Android) foi medida e mistura certo; fora do webOS este codigo nem compila.
//
// Comparar na TV: `echo 0 > /tmp/nuvio-alfa-reto` desliga, `echo 1 >` liga, apagar o arquivo volta
// ao automatico. Vale em ate 3 s, sem reabrir o app. No computador: NUVIO_ALFA_RETO=0 ou 1.
#ifndef NV_ALFARETO_H
#define NV_ALFARETO_H
// NV_GPUN_TESTE: testes da escada que compilam gpunivel.c sem o gfx.
#if defined(NV_WEBOS) && !defined(NV_GPUN_TESTE) && !defined(NV_ALFA_RETO)
#define NV_ALFA_RETO 1
#endif

#ifdef NV_ALFA_RETO
#define NV_ALFA_RETO_ARQ "/tmp/nuvio-alfa-reto"
// `maior`.`menor` = versao do webOS (0 e -1 = desconhecida); `chave` = 0 ou 1 forcado, -1 sem chave.
static inline int alfareto_regra(int maior, int menor, int chave) { return chave >= 0 ? chave : maior == 4 && menor == 10; }
static inline int alfareto_chave(const char *texto) {
  return texto && texto[0] == '0' ? 0 : texto && texto[0] == '1' ? 1 : -1;
}

// Programas do ultimo passe (gfx.c). `modo` vale para os proximos gfx_rect de copia:
enum { GFX_RETO_NAO, GFX_RETO_PASSE, GFX_RETO_TEXEL };   // TEXEL = 1:1, sem ampliar
void gfx_reto_usar(int modo);
int  gfx_reto_preparar(void);     // monta o TEXEL; 0 = nao compila nesta GPU
extern int gfx_reto_feito;        // 1 = o passe deste quadro saiu dividido
extern int gfx_furos_abertos;     // furos deste quadro, de qualquer forma; gpunivel zera
// Marca do furo de tela inteira: 1 + desenhos ate ele. Igual no fim do quadro = nada por cima do filme,
// a janela toda em zero, e dividir zero nao muda nada: o passe e dispensado. gpunivel zera.
extern int gfx_furo_marca;

// Lado de gpunivel.c.
void gpun_alfa_reler(void);       // le a chave de novo (a cada relatorio de 3 s)
void gpun_alfa_video(int ativo);  // ha plano de video por baixo; antes de gpun_quadro_inicio
int  gpun_alfa_ligada(void);
// Captura da janela depois do passe: devolve a cor multiplicada, a do quadro sem correcao (folga de 1/255).
void gpun_alfa_captura(unsigned char *rgba, unsigned long pixels);
#endif
#endif
