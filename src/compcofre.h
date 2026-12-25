// COFRE DO COMPANION: o que o celular e a TV trocam sem o servidor poder ler
// (texto dos campos, senhas, contas de TV ao vivo, canais, registro).
// X25519 + XSalsa20-Poly1305 (crypto_box do TweetNaCl). A TV cria um par de
// chaves por execucao e publica a chave publica no estado; o celular cria o dele
// por conversa. Protege do servidor que repassa e do que ele guarda; nao protege
// de um servidor que troque as chaves, porque e ele quem entrega a pagina.
#ifndef NV_COMPCOFRE_H
#define NV_COMPCOFRE_H
#include <stddef.h>

#define COMPCOFRE_TEXTO_MAX 5600   // o envelope em base64 cabe nos 8192 do servidor
#define COMPCOFRE_K_MAX     48     // chave publica em base64
#define COMPCOFRE_N_MAX     40
#define COMPCOFRE_C_MAX     7600

// Chave publica da TV em base64, "" se o aparelho nao tem sorteio seguro.
const char *compcofre_chave(void);
// Abre o que o celular `k` mandou. Devolve o tamanho do texto, ou -1.
// Recusa o que nao abre e o que repete ou volta no tempo ("s" crescente por chave).
int  compcofre_abrir(const char *k, const char *n, const char *c, char *dst, size_t cap);
// Fecha `texto` para o celular `k`. 1 = nonce em `n` e cifra em `c` (base64).
int  compcofre_fechar(const char *k, const char *texto, char *n, size_t nCap, char *c, size_t cCap);
void compcofre_apagar(void *p, size_t n);   // zera sem o compilador poder tirar
#ifdef NV_TESTE
void compcofre_teste_zerar(void);
#endif
#endif
