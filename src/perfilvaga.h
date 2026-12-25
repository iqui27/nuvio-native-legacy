// A VAGA DE UM PERFIL REMOVIDO. Os perfis da conta sao numerados (1..8) e a
// vaga de quem saiu e reaproveitada pelo proximo perfil criado. O estado local
// mora em arquivos por vaga (`<nome>-p<N>...`): sem limpeza, o perfil novo
// herda Diario, notas, Salvos, Trakt e o resto da pessoa removida.
#ifndef NV_PERFILVAGA_H
#define NV_PERFILVAGA_H

// A conta confirmou a remocao do perfil `indice`, ou acabou de criar um perfil
// nele. Laco principal. Apaga o Diario da conta em uso (e pede a exclusao da
// copia na nuvem) e os demais arquivos da vaga.
void perfil_vaga_removida(int indice);
void perfil_vaga_ocupada(int indice);
// Arranque, depois de perfis_carregar_ativo e antes de alguem ler arquivo de
// perfil: o perfil removido podia ser o ativo, e algum modulo pode ter regravado
// o arquivo dele depois da limpeza.
void perfil_vagas_arranque(void);

// Puro, para teste: `nome` e um arquivo da vaga `indice` que pode sair?
int  perfil_vaga_arquivo(const char *nome, int indice);
#endif
