// Persistencia local transacional de avatares (PNG 512x512 versionado + receita v1/v2)
// chaveada por conta + indice estavel do perfil, com cache de textura GL na TV.
// Contrato: nunca grava caminho local nem base64 em ContaPerfil.avatarUrl.
#ifndef NV_AVATAR_STORE_H
#define NV_AVATAR_STORE_H

#include <stddef.h>
#include "avatar_kit.h"

#ifndef NV_AVATAR_STORE_SEM_GL
#include "gfx.h"
#else
typedef unsigned int GLuint;
#endif

// Devolve a textura GL em cache do perfil (1..CONTA_PERFIL_MAX), ou 0 se nao
// ha avatar local. Mantem cache negativo em memoria para evitar I/O por quadro.
GLuint avatar_store_textura(int indice);

// 1 quando existe PNG local valido no disco para (conta atual, indice).
int avatar_store_existe(int indice);

// Carrega a receita v1/v2 do perfil. Devolve 1 se valida, 0 senao.
int avatar_store_carregar_receita(int indice, NvLook *out);

// Compõe o avatar, publica o par PNG/receita pela receita atomica e invalida o slot GL.
// Retorna 0 em sucesso ou -1 em erro, preservando arquivos anteriores em falha.
int avatar_store_salvar(int indice, NvLook look);

// Remove PNG e receita locais do perfil e invalida o slot GL.
// Definicao forte compativel com chamada weak em perfis.c.
void avatar_store_apagar_perfil(int indice);

// Invalida o cache de texturas GL (ex.: troca de conta) sem apagar arquivos.
void avatar_store_invalidar(void);

// Libera todas as texturas GL mantidas pelo cache ao encerrar ou trocar conta.
void avatar_store_liberar(void);

// Ganchos de isolamento para testes unitarios (NULL/"" restaura dados_dir/conta real).
void avatar_store_definir_dir_teste(const char *dir);
void avatar_store_definir_conta_teste(const char *conta);

// Caminhos resolvidos em disco para diagnostico e testes (retorna 1 em sucesso).
int avatar_store_caminho_png(int indice, char *dst, size_t tam);
int avatar_store_caminho_receita(int indice, char *dst, size_t tam);

#endif
