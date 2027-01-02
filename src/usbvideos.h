// VIDEOS DO PENDRIVE (O30). A lista da pessoa em Ajustes, o ponto de cada arquivo e o
// vigia da retirada. SO LEITURA no pendrive. Nada daqui (nome, caminho, ponto, id) sai
// da TV: quem manda algo para fora recusa os ids "usb:" (usbvideos_e_id).
#ifndef NV_USBVIDEOS_H
#define NV_USBVIDEOS_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static inline int usbvideos_e_id(const char *id) { return id && !strncmp(id, "usb:", 4); }

typedef struct {
  char *caminho;                   // absoluto; `titulo` mora no mesmo bloco
  char *titulo;
  int ano, temporada, episodio;
  uint64_t bytes;
  int64_t mtime;
} UsbVideo;

enum { USBV_FECHADA = 0, USBV_LENDO, USBV_PRONTA, USBV_FALHOU, USBV_SEM_PENDRIVE };

// A lista. Tudo no fio principal; a leitura corre num fio proprio.
void usbvideos_ler(void);                 // (re)le; nao bloqueia
int  usbvideos_estado(void);              // adota o que o fio terminou
int  usbvideos_n(void);
const UsbVideo *usbvideos_item(int i);
int  usbvideos_parcial(void);
const char *usbvideos_raiz(void);         // o volume lido ("" sem lista)
void usbvideos_fechar(void);              // solta a memoria; o fio em curso e descartado

// O pedido de tocar, da lista para o app. O caminho e copiado (a lista pode sumir).
int  usbvideos_tocar(int i);              // 0 = o arquivo nao abre
int  usbvideos_pediu(char *id, size_t nid, char *tit, size_t ntit, char *caminho, size_t ncam);
void usbvideos_id(const UsbVideo *v, const char *raiz, char *out, size_t n);
// O que o player recebe: caminho puro, ou file:// onde o cache do pendrive ja toca assim (LG).
void usbvideos_url(const char *caminho, int comoUri, char *out, size_t n);

// O ponto por arquivo e por perfil (usb-pontos.txt em dados_dir).
int  usbvideos_ponto_ler(const char *id, double *pos, double *dur);
void usbvideos_ponto_gravar(const char *id, double pos, double dur, int concluido);   // concluido em %
void usbvideos_esquecer(void);            // logout

// VIGIA: confere num fio o volume e se o caminho ainda existe (e, arquivo, se ainda le).
// Chamar a cada quadro; 1 quando o pendrive DESTE caminho saiu (volume fora, ou dois
// exames seguidos com erro de disco). Sem permissao nao conta.
int  usbvideos_sumiu(const char *caminho, uint32_t agora);
void usbvideos_vigiar_de_novo(void);   // abertura nova: o exame anterior nao vale
#endif
