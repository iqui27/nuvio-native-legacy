// CÓDIGO DE PAREAMENTO DO LOGIN: a parte que fala com o servidor.
//
// A tela de login chama parear_rede_passo a cada quadro enquanto o QR esta na
// tela; aqui um fio pede o codigo UMA vez por endereco e a tela so le o
// resultado. Nada bloqueia o desenho, nada vai para o log alem do status.
// Sem NV_REC_URL (pacote sem servidor), com o ajuste desligado ou com o
// servidor sem a rota, parear_rede_codigo() fica "" e a tela e a de sempre.
#ifndef NV_PAREARREDE_H
#define NV_PAREARREDE_H

// `urlLogin` = o endereco do QR (sessao_url_login). `ligado` = o ajuste.
void parear_rede_passo(const char *urlLogin, int ligado);
// "483 921", "KQTR-4817" ou "" enquanto nao ha codigo valido para o endereco atual.
const char *parear_rede_codigo(void);
// "exemplo.com/c": onde quem ajuda digita o codigo.
const char *parear_rede_pagina(void);
int parear_rede_falhou(void);
// Rota configurada e endereço aceito para pareamento. NULL consulta só a
// configuração do pacote enquanto o login prepara o endereço.
int parear_rede_disponivel(const char *urlLogin);
// Validade do código remoto atual (legado ou D64). -1 sem código, 0 vencido.
int parear_rede_restante(void);
// Segundos restantes no contrato D64, 0 vencido e -1 antes da negociação/legado.
int parear_rede_d64_restante(void);
// Esquece codigo e tentativas (a tela de login abriu de novo).
void parear_rede_esquecer(void);
// "Novo codigo" (botao da tela de login): o codigo mostrado some na hora e a
// TV pede ja outro para o MESMO endereco; o servidor mata o antigo. 1 = aceito,
// 0 = sem endereco em uso ou cedo demais (PAREAR_RENOVAR_INTERVALO).
int parear_rede_renovar(void);

// Sincronizacao opcional com servico web do Editor Remoto (XXXX-XXXX, 48h).
void parear_rede_edremoto_definir_url(const char *urlBase);
int  parear_rede_edremoto_registrar(const char *codigo, long expiraEm);
int  parear_rede_edremoto_buscar(const char *codigo, char *jsonOut, unsigned tamJson);

#endif
