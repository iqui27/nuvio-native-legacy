#ifndef NV_QUEDA_H
#define NV_QUEDA_H
#include <stdio.h>
// ONDE O APP MORREU. "A sessao anterior nao se despediu" (avisos.c) diz que
// houve queda, nao onde: na 2.0.0 duas TVs webOS 5+ somaram 12 quedas e o log
// nao tinha uma linha sobre o motivo. Aqui o sinal fatal grava, num arquivo
// proprio, o sinal, o endereco da falha, pc/lr, um trecho da pilha e o mapa de
// modulos; a abertura seguinte traduz tudo para "modulo+deslocamento" e poe no
// log, que e o que o envio automatico leva. O deslocamento e o do modulo
// carregado (o rel_pc do tombstone): vale direto no llvm-addr2line.
//
// queda_armar so serve onde o processo e nosso (webOS): SA_RESETHAND e voltar,
// sem chamar ninguem. No Android o processo e da ART, que usa SIGSEGV por
// conta propria; para ele existe queda_armar_encadeado (abaixo).

// Instala os tratadores. `arquivo` e o caminho completo do relato; a string e
// copiada. Chamar uma vez, cedo, no fio principal.
void queda_armar(const char *arquivo);

// ANDROID < 12 (#318): sem tombstone no ApplicationExitInfo, o "crash-nativo
// status=11" chega sem dizer onde. Mesmo relato, mas o tratador ENCADEIA:
//  * a ART instala o dela pela libsigchain, que intercepta o sigaction() de
//    toda biblioteca do processo. Quem chama sigaction(SIGSEGV) vira o
//    tratador "do usuario" da cadeia; a ART roda ANTES (checagem implicita de
//    nulo, estouro de pilha, suspensao no codigo gerenciado) e so passa adiante
//    o que nao e dela. Nao ha ordem a montar aqui: o sigaction normal ja entra
//    depois da ART.
//  * o tratador anterior que o sigaction devolve e o do debuggerd (instalado no
//    arranque do processo). Depois de gravar, este chama aquele com o mesmo
//    siginfo/contexto: tombstone, ApplicationExitInfo e a morte do processo
//    seguem como seriam sem nos. Nada e engolido.
//  * pc dentro de codigo gerenciado (.oat/.odex/jit) nao grava: so chegaria
//    aqui sem a libsigchain, e entao o tratador anterior e o da ART.
//  * so open/read/write/poll no tratador. Sem dladdr nem _Unwind_Backtrace: os
//    dois tomam o mutex do linker (dl_iterate_phdr), e uma queda no meio de um
//    dlopen (codec ou FFmpeg carregando) viraria travamento em vez de queda. O
//    modulo sai do /proc/self/maps, filtrado ali mesmo para as linhas que
//    contem algum endereco do relato (o maps de um app tem milhares de linhas).
// `antes` (pode ser NULL) roda no tratador com o relato ja gravado e tambem
// precisa ser async-signal-safe (android.c drena o fim do log para o arquivo).
void queda_armar_encadeado(const char *arquivo, void (*antes)(void));

// Le o relato da sessao anterior, imprime as linhas "[queda] ..." e apaga o
// arquivo. Devolve 1 se havia relato.
int  queda_relatar(const char *arquivo);
// Segundo destino do MESMO relato: o tratador grava nos dois (so open/write).
// O rastro do arranque (arranque.c) rearma o tratador depois, para outro
// arquivo; a queda no meio do app_iniciar tem de continuar achavel no de /tmp.
void queda_espelho(const char *arquivo);
// O mesmo que queda_relatar, escrevendo em `saida` (ex.: open_memstream).
int  queda_relatar_em(const char *arquivo, FILE *saida);
// Modo encadeado: o tratador de SIGSEGV (e dos outros sinais) ainda e o
// nosso? Outro sigaction depois do armar (biblioteca do host, player, runtime)
// tirava o relato sem aviso (28/10). Trocado: loga quem trocou ("[queda]
// signal N handler replaced (<quando>) by <modulo>+0x..", no maximo 8 linhas
// por sessao), poe o nosso de volta por cima e passa a encadear para quem
// entrou; se ele nos chamar de volta, a reentrada segue a cadeia original.
// 1 = nada trocado (ou nao armado); 0 = rearmado. Fora do tratador.
int  queda_conferir(const char *quando);
// Todo quadro (.tpk): confere o SIGSEGV com UMA chamada de sistema (os outros
// sinais a cada ~1 s) e rearma na hora se alguem trocou o nosso.
void queda_vigiar(void);

// MODO REGISTRO (.tpk): encadeado como acima, mas TODA falha vira um
// registro, sem filtro: "tipo=net" (o pc caiu em codigo do .NET, que a
// transforma em NullReferenceException) ou "tipo=nativo", com o tempo de
// sessao (`sessaoMs` = SDL_GetTicks agora, a mesma base do "t=" do ultimo
// sinal de vida). As 16 primeiras ficam no arquivo; dali em diante cada uma
// sobrescreve `arquivo`.ult, entao a que matou o processo sempre fica
// completa. Cada falha tambem poe "[queda] fault #n t=.. signal .. (.NET|
// native) pc modulo+0x.." no log, na hora (no maximo 20 por sessao).
// Apaga o que houver: chamar depois de queda_relatar_sessao.
void queda_armar_registro(const char *arquivo, unsigned sessaoMs);
// Na abertura seguinte: le e apaga os registros da sessao anterior. `caiu` =
// ela nao se despediu, `caiuS` = o "t=" do ultimo sinal de vida (-1 sem).
// Caiu: todas as falhas, a ULTIMA completa e marcada; as .NET anteriores numa
// linha cada. Nao caiu: as nativas completas, as .NET numa linha (ate 10).
// 1 = havia registro.
int  queda_relatar_sessao(const char *arquivo, int caiu, long caiuS, FILE *saida);

// PODA DE CORES (#766): o webOS larga core/core.<pid> (~118 MB cada) no
// diretorio do app; ~16 quedas lotaram a particao de 2 GB de duas TVs. Uma
// varredura por abertura: fica o arquivo MAIS NOVO que ainda vale como
// evidencia (ate 7 dias e 256 MiB) e apaga o resto — mas so o que prova ser
// core dump do proprio processo:
//  * nome exato "core" ou "core." + 1..10 digitos;
//  * fstatat(AT_SYMLINK_NOFOLLOW): regular e do nosso uid;
//  * aberto com openat(O_NOFOLLOW) e cabecalho ELF e_type=ET_CORE conferido;
//  * na hora de apagar, fstatat de novo conferindo dev/ino — se trocaram o
//    arquivo no meio, nao apaga o impostor.
// Sem recursao, sem seguir link, sem shell. Linhas "[queda] core ..." vao ao
// `log` (no maximo 16 + resumo) e saem no relato de arranque: contagem,
// datas e tamanhos sobrevivem como texto mesmo quando o binario e apagado.
// Devolve o numero de arquivos apagados; -1 quando a API falha (sem /proc,
// dir inexistente) — o diagnóstico fica no log, nada e removido.
int  queda_podar_cores(const char *dir, FILE *log);
/* WORKER THREADS (.tpk relay, owner 23/11/2026). The previous session died in
 * an "nv-relay" thread (the mkvfix local server) with no record: .NET's
 * handler ran, ours left nothing. These give such a thread what the record
 * needs:
 *  - queda_fio_iniciar: at the start of the thread. Its own signal stack (64
 *    KB, so a stack overflow there still reaches the handler) and a
 *    breadcrumb slot. queda_fio_fim before the thread returns.
 *  - queda_passo: what the thread is doing now (`passo` must be a string
 *    literal; a/b any two numbers, e.g. a byte position and a size). The
 *    crash record and the live "[queda] fault" line carry the last one.
 *  - queda_vigiar_fio: queda_vigiar from that thread, at most every 100 ms,
 *    so a handler that replaced ours is caught there too, not only once per
 *    frame on the app thread. */
void queda_fio_iniciar(void);
void queda_fio_fim(void);
void queda_passo(const char *passo, long long a, long long b);
void queda_vigiar_fio(void);
#endif
