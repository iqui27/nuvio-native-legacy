#include "modal06.h"
#include <assert.h>
#include <stdio.h>

static void testar_geometria_e_saida(int red) {
    Modal06 m = abrir06(PRIVADA06, 1u, 2u, 0u, red, 1);
    Pose06 p = pose06(&m, 100u, 1);
    assert(p.x == 510 && p.y == 309 && p.w == 900 && p.h == 463);
    assert(!p.qr && p.alpha > 0.f && p.alpha < 1.f && (p.escala == 1.f) == red);
    assert(!terminou06(&m, 100u));

    /* Back fecha sem escrita, preservando alpha inicial da saida */
    assert(tecla06(&m, VOLTAR06, 100u, 0, 1, 0u) == RETORNAR06);
    assert(pose06(&m, 100u, 1).alpha == p.alpha);
    assert(!terminou06(&m, 100u));
    /* Apos 140 ms (normal) ou 120 ms (reduzido), cartao e veu chegam a zero */
    assert(pose06(&m, 240u, 1).veu == 0.f && pose06(&m, 240u, 1).alpha == 0.f);
    assert(terminou06(&m, 240u));

    Modal06 pub = abrir06(PUBLICA06, 1u, 2u, 0u, red, 0);
    Pose06 pp = pose06(&pub, 200u, 1);
    assert(pp.x == 510 && pp.y == 291 && pp.w == 900 && pp.h == 498 && pp.qr == 1);
    assert(pose06(&pub, 200u, 0).qr == 0);
    /* Done (secundario == 0) fecha sem escrita */
    assert(tecla06(&pub, OK06, 200u, 0, 1, 10u) == RETORNAR06);
    assert(pose06(&pub, 200u, 1).qr == 0);

    Modal06 del = abrir06(EXCLUIR06, 1u, 2u, 0u, red, 0);
    Pose06 pd = pose06(&del, 200u, 1);
    assert(pd.x == 570 && pd.y == 304 && pd.w == 780 && pd.h == 472 && pd.qr == 0);
    /* Cancel (secundario == 0) fecha sem escrita */
    assert(tecla06(&del, OK06, 200u, 0, 1, 11u) == RETORNAR06);
}

static void testar_b4_09_e_b4_11(int red) {
    Modal06 m = abrir06(PRIVADA06, 1u, 2u, 0u, red, 1);
    /* Com ok_pressionado == 1, OK continua bloqueado ate SOLTO06 */
    tecla06(&m, DIR06, 200u, 0, 1, 0u);
    assert(m.secundario == 1);
    assert(tecla06(&m, OK06, 201u, 0, 1, 3u) == SEM06);
    tecla06(&m, SOLTO06, 202u, 0, 1, 0u);
    /* Repeticao de tecla nunca confirma */
    assert(tecla06(&m, OK06, 203u, 1, 1, 3u) == SEM06);
    /* Novo OK real dispara PUBLICAR06 uma unica vez */
    assert(tecla06(&m, OK06, 204u, 0, 1, 3u) == PUBLICAR06);
    Chave06 k = m.chave;
    assert(k.perfil == 1u && k.lista == 2u && k.pedido == 3u);
    assert(!pose06(&m, 205u, 1).qr);

    /* Durante pendente, novo OK e bloqueado */
    tecla06(&m, SOLTO06, 206u, 0, 1, 0u);
    assert(tecla06(&m, OK06, 210u, 0, 1, 4u) == SEM06);

    /* Respostas de outro perfil, outra lista ou outra operacao sao descartadas */
    assert(concluir06(&m, (Chave06){ 9u, 2u, 3u }, PUBLICAR06, 1, 220u) == SEM06);
    assert(concluir06(&m, (Chave06){ 1u, 7u, 3u }, PUBLICAR06, 1, 220u) == SEM06);
    assert(concluir06(&m, k, APAGAR06, 1, 220u) == SEM06);
    assert(m.pendente == PUBLICAR06 && m.tela == PRIVADA06);

    /* Falha mantem privada, limpa foco secundario e nunca libera QR */
    assert(concluir06(&m, k, PUBLICAR06, 0, 230u) == SEM06);
    assert(m.erro && !m.secundario && m.tela == PRIVADA06 && !pose06(&m, 230u, 1).qr);

    /* Nova tentativa com pedido monotonico 4 */
    tecla06(&m, SOLTO06, 240u, 0, 1, 0u);
    tecla06(&m, DIR06, 250u, 0, 1, 0u);
    assert(tecla06(&m, OK06, 260u, 0, 1, 4u) == PUBLICAR06);
    /* Resposta atrasada do pedido 3 e descartada */
    assert(concluir06(&m, k, PUBLICAR06, 1, 265u) == SEM06);
    assert(m.pendente == PUBLICAR06);
    /* Resposta do pedido 4 publica e anima conteudo em 120 ms */
    assert(concluir06(&m, m.chave, PUBLICAR06, 1, 270u) == SEM06);
    assert(m.tela == PUBLICA06 && !m.secundario && !m.erro);
    assert(pose06(&m, 330u, 1).conteudo == .5f);
    assert(pose06(&m, 330u, 1).veu == .42f);
    /* Sem URL valida, QR permanece bloqueado; com URL valida, libera */
    assert(!pose06(&m, 470u, 0).qr && pose06(&m, 470u, 1).qr);

    /* Guarda de 200 ms rearmada apos troca para PUBLICA06 (inicio == 270) */
    tecla06(&m, SOLTO06, 395u, 0, 1, 0u);
    tecla06(&m, DIR06, 400u, 0, 1, 0u);
    assert(tecla06(&m, OK06, 469u, 0, 1, 5u) == SEM06); /* 199 ms < 200 ms */
    tecla06(&m, SOLTO06, 471u, 0, 1, 0u);
    tecla06(&m, DIR06, 472u, 0, 1, 0u);
    /* Make private oculta QR imediatamente e dispara RESTRINGIR06 */
    assert(tecla06(&m, OK06, 473u, 0, 1, 5u) == RESTRINGIR06);
    assert(!pose06(&m, 473u, 1).qr);
    assert(concluir06(&m, m.chave, RESTRINGIR06, 1, 490u) == SEM06);
    assert(m.tela == PRIVADA06 && !pose06(&m, 800u, 1).qr);
}

static void testar_b4_10_exclusao(int red) {
    /* Wraparound de uint32_t + trava 200 ms em normal e reduzido */
    Modal06 m = abrir06(EXCLUIR06, 1u, 2u, UINT32_MAX - 99u, red, 0);
    /* Em reduzido, DIR06 funciona apos 120 ms (60 - (UINT32_MAX-99) = 160 ms),
       mas OK06 continua travado ate 200 ms (99 -> 199 ms < 200 ms)! */
    tecla06(&m, DIR06, 60u, 0, 1, 0u);
    assert(m.secundario == red);
    assert(tecla06(&m, OK06, 99u, 0, 1, 6u) == SEM06);
    tecla06(&m, SOLTO06, 100u, 0, 1, 0u);

    /* Perda de permissao antes de confirmar impede escrita e volta foco seguro */
    tecla06(&m, DIR06, 101u, 0, 1, 0u);
    assert(tecla06(&m, OK06, 102u, 0, 0, 6u) == SEM06 && !m.secundario && m.erro);
    tecla06(&m, SOLTO06, 103u, 0, 1, 0u);

    /* Pedido zero e recusado sem escrita */
    tecla06(&m, DIR06, 104u, 0, 1, 0u);
    assert(tecla06(&m, OK06, 105u, 0, 1, 0u) == SEM06 && !m.secundario && m.erro);
    tecla06(&m, SOLTO06, 106u, 0, 1, 0u);

    /* Confirmacao valida em 2 etapas (DIR06 -> OK06) dispara APAGAR06 */
    tecla06(&m, DIR06, 107u, 0, 1, 0u);
    assert(tecla06(&m, OK06, 108u, 0, 1, 6u) == APAGAR06);

    /* Back durante envio fecha a interface; resposta tardia nao rouba foco */
    Modal06 saiu = m;
    assert(tecla06(&saiu, VOLTAR06, 109u, 0, 1, 0u) == RETORNAR06);
    assert(concluir06(&saiu, m.chave, APAGAR06, 1, 110u) == SEM06);

    /* Sucesso no modal aberto retorna VIZINHO06 uma unica vez */
    assert(concluir06(&m, m.chave, APAGAR06, 1, 110u) == VIZINHO06);
    assert(m.saindo);
    assert(concluir06(&m, m.chave, APAGAR06, 1, 111u) == SEM06);
    assert(terminou06(&m, 250u));
}

static void testar_vizinho(void) {
    /* Item do meio: 5 itens -> remove indice 2 -> restam 4 -> foca indice 2 */
    assert(vizinho06(2, 4) == 2);
    /* Primeiro item: 3 itens -> remove indice 0 -> restam 2 -> foca indice 0 */
    assert(vizinho06(0, 2) == 0);
    /* Ultimo item: 5 itens -> remove indice 4 -> restam 4 -> foca indice 3 */
    assert(vizinho06(4, 4) == 3);
    /* Lista vazia: 1 item -> remove indice 0 -> restam 0 -> -1 (acao do vazio) */
    assert(vizinho06(0, 0) == -1);
    /* Entradas defensivas */
    assert(vizinho06(-1, 3) == 0);
    assert(vizinho06(0, -2) == -1);
}

int main(void) {
    for (int red = 0; red <= 1; red++) {
        testar_geometria_e_saida(red);
        testar_b4_09_e_b4_11(red);
        testar_b4_10_exclusao(red);
    }
    testar_vizinho();
    puts("OK · f06_modal06: B4-09/10/11, trava 200ms, Chave06, SOLTO06 e VIZINHO06");
    return 0;
}
