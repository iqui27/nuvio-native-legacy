#include "f06_mov.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>

static void testar_curvas_e_faixa(void) {
    for (int c = LINEAR06; c <= LISTA06; c++) {
        float prev = 0.f;
        assert(ease06(-0.5f, (Curva06)c) == 0.f);
        assert(ease06(0.f, (Curva06)c) == 0.f);
        for (int i = 0; i <= 500; i++) {
            float u = ease06((float)i / 500.f, (Curva06)c);
            assert(u >= prev && u <= 1.f);
            prev = u;
        }
        assert(prev == 1.f);
        assert(ease06(1.5f, (Curva06)c) == 1.f);
    }

    /* Wraparound de uint32_t + retarget sem salto + ms == 0 */
    Faixa06 f = { 0 };
    alvo06(&f, UINT32_MAX - 79u, 1.f, 160u, ENTRA06);
    float meio = valor06(f, 0u);
    assert(meio > 0.f && meio < 1.f);
    /* Retarget idempotente nao reinicia o relogio */
    uint32_t ini_antes = f.inicio;
    alvo06(&f, 10u, 1.f, 160u, ENTRA06);
    assert(f.inicio == ini_antes);
    /* Retarget para destino novo parte exatamente do valor atual */
    alvo06(&f, 0u, 0.f, 200u, SAI06);
    assert(valor06(f, 0u) == meio && valor06(f, 200u) == 0.f);
    /* Duracao zero conclui na hora sem divisao por zero */
    Faixa06 z = { 0.f, 0.75f, 42u, 0u, LINEAR06 };
    assert(valor06(z, 42u) == 0.75f);
}

static void testar_lista_e_painel(void) {
    uint32_t fase = 0u;
    float p = lista06(&fase, 200u, 1, 0);
    assert(p > 0.f && p < 1.f);
    /* Reversao no meio preserva posicao exata e volta a 0 */
    assert(lista06(&fase, 0u, 0, 0) == p);
    assert(lista06(&fase, 210u, 0, 0) == 0.f && fase == 0u);
    /* Normal completo em 500 ms */
    assert(lista06(&fase, 500u, 1, 0) == 1.f && fase == 500u);
    /* Alternar para reduzido no meio clampa fase para 120 ms */
    assert(lista06(&fase, 0u, 1, 1) == 1.f && fase == 120u);
    assert(lista06(&fase, 60u, 0, 1) == 0.5f && fase == 60u);
    assert(lista06(&fase, 60u, 0, 1) == 0.f && fase == 0u);
    assert(lista06(&fase, 120u, 1, 1) == 1.f);

    /* Painel B8 normal (160 ms) e reduzido (120 ms) */
    Painel06 p0 = painel06(0u, 0);
    Painel06 a = painel06(80u, 0);
    Painel06 b = painel06(160u, 0);
    Painel06 r0 = painel06(60u, 1);
    Painel06 r1 = painel06(120u, 1);
    assert(p0.arte == 0.f && p0.alphaTexto == 1.f && !p0.textoNovo && p0.escalaNova == 1.f);
    assert(a.arte == .5f && a.alphaTexto == 0.f && a.textoNovo);
    assert(b.arte == 1.f && b.alphaTexto == 1.f && b.escalaNova == 1.08f && b.textoNovo);
    assert(r0.arte == .5f && r0.alphaTexto == 0.f && r0.textoNovo && r0.escalaNova == 1.f);
    assert(r1.arte == 1.f && r1.alphaTexto == 1.f && r1.escalaNova == 1.f && r1.textoNovo);
}

static void testar_gesto(void) {
    int tecla = 0;
    assert(gesto06(&tecla, DOWN06, 0, 0) == NADA06);
    assert(gesto06(&tecla, UP06, 0, 0) == ABRIR06);
    assert(gesto06(&tecla, UP06, 0, 0) == NADA06);
    gesto06(&tecla, DOWN06, 0, 0);
    assert(gesto06(&tecla, HOLD06, 0, 0) == CONTEXTO06);
    assert(gesto06(&tecla, UP06, 0, 0) == NADA06);
    gesto06(&tecla, DOWN06, 1, 0);
    assert(gesto06(&tecla, UP06, 0, 0) == NADA06);
    gesto06(&tecla, DOWN06, 0, 1);
    assert(gesto06(&tecla, UP06, 0, 0) == NADA06);
    gesto06(&tecla, DOWN06, 0, 0);
    gesto06(&tecla, CANCEL06, 0, 0);
    assert(gesto06(&tecla, UP06, 0, 0) == NADA06);
    assert(gesto06(&tecla, MENU06, 0, 0) == CONTEXTO06);
    assert(gesto06(NULL, MENU06, 0, 0) == NADA06);
}

static void testar_ordem_basica(void) {
    long ids[] = { 10, 20, 30 };
    long v[3] = { 0 };
    Ordem06 o = { .base = ids, .previa = v, .n = 3u };

    assert(!pegar06(&o, 3u) && pegar06(&o, 0u));
    /* Limite esquerdo nao move */
    assert(!mover_passo06(&o, -1) && o.pos == 0u);
    mover06(&o, -1);
    mover06(&o, 1);
    mover06(&o, 1);
    /* Limite direito nao move */
    assert(!mover_passo06(&o, 1) && o.pos == 2u);
    assert(v[0] == 20 && v[1] == 30 && v[2] == 10);

    /* Back (confirmar == 0) cancela sem envio e restaura base + pos */
    assert(!soltar06(&o, 0) && !o.alto && !o.pendente);
    assert(v[0] == 10 && v[1] == 20 && v[2] == 30 && o.pos == 0u);

    /* OK com mudanca envia 1x; resposta06 FALHA restaura; OK confirma */
    for (int ok = 0; ok < 2; ok++) {
        assert(pegar06(&o, 0u));
        mover06(&o, 1);
        assert(soltar06(&o, 1) == 1);
        assert(soltar06(&o, 1) == 0);
        assert(!pegar06(&o, 0u));
        assert(ids[0] == 10 && o.pendente);
        resposta06(&o, ok);
        assert(!o.pendente);
        assert(ids[0] == (ok ? 20 : 10));
        assert(v[0] == ids[0] && o.pos == (size_t)ok);
    }

    /* OK sem mudanca (ou indo e voltando para a origem) nao envia */
    assert(pegar06(&o, 1u) && !soltar06(&o, 1));
    assert(pegar06(&o, 1u));
    mover06(&o, 1);
    mover06(&o, -1);
    assert(!soltar06(&o, 1) && !o.pendente);
}

static void testar_ordem_vertical_e_limites(void) {
    long ids[16], v[16];
    for (int i = 0; i < 16; i++) ids[i] = 100L + i;
    Ordem06 o = { .base = ids, .previa = v, .n = 16u };

    /* Pegar indice 2 (id 102) e mover +7 -> indice 9 */
    assert(pegar06(&o, 2u));
    assert(mover_passo06(&o, F06_ORDEM_COLS) == 1);
    assert(o.pos == 9u && v[9] == 102L);
    assert(v[0] == 100L && v[1] == 101L && v[2] == 103L && v[8] == 109L && v[10] == 110L);

    /* Mover +7 a partir de 9 -> clampa em 15 (n - 1) */
    assert(mover_passo06(&o, F06_ORDEM_COLS) == 1);
    assert(o.pos == 15u && v[15] == 102L);
    assert(v[9] == 110L && v[14] == 115L);

    /* No fim da grade, +7 e +1 nao movem */
    assert(mover_passo06(&o, F06_ORDEM_COLS) == 0 && o.pos == 15u);
    assert(mover_passo06(&o, 1) == 0 && o.pos == 15u);

    /* Mover -7 de 15 -> 8; depois -7 -> 1; depois -7 -> clampa em 0 */
    assert(mover_passo06(&o, -F06_ORDEM_COLS) == 1 && o.pos == 8u && v[8] == 102L);
    assert(mover_passo06(&o, -F06_ORDEM_COLS) == 1 && o.pos == 1u && v[1] == 102L);
    assert(mover_passo06(&o, -F06_ORDEM_COLS) == 1 && o.pos == 0u && v[0] == 102L);
    assert(v[1] == 100L && v[2] == 101L && v[3] == 103L);
    assert(mover_passo06(&o, -F06_ORDEM_COLS) == 0 && o.pos == 0u);

    /* Extremos de int (INT_MAX / INT_MIN / 0) sem UB */
    assert(mover_passo06(&o, 0) == 0);
    assert(mover_passo06(&o, INT_MAX) == 1 && o.pos == 15u && v[15] == 102L);
    assert(mover_passo06(&o, INT_MIN) == 1 && o.pos == 0u && v[0] == 102L);

    /* Back restaura todos os 16 itens intactos sem envio */
    assert(soltar06(&o, 0) == 0 && o.pos == 2u);
    for (int i = 0; i < 16; i++) assert(v[i] == 100L + i && ids[i] == 100L + i);

    /* Confirmar passo vertical +7 e falhar -> restaura; confirmar +7 e sucesso -> grava */
    assert(pegar06(&o, 2u));
    mover06(&o, F06_ORDEM_COLS);
    assert(soltar06(&o, 1) == 1);
    resposta06(&o, 0);
    assert(o.pos == 2u && ids[2] == 102L && v[2] == 102L);

    assert(pegar06(&o, 2u));
    mover06(&o, F06_ORDEM_COLS);
    assert(soltar06(&o, 1) == 1);
    resposta06(&o, 1);
    assert(o.pos == 9u && ids[9] == 102L && ids[2] == 103L);

    /* Listas de tamanho 0 e 1 */
    long unico[1] = { 77 }, vu[1] = { 0 };
    Ordem06 o1 = { .base = unico, .previa = vu, .n = 1u };
    assert(pegar06(&o1, 0u));
    assert(mover_passo06(&o1, 1) == 0 && mover_passo06(&o1, -7) == 0);
    assert(soltar06(&o1, 1) == 0);

    Ordem06 o0 = { .base = unico, .previa = vu, .n = 0u };
    assert(!pegar06(&o0, 0u));
}

int main(void) {
    testar_curvas_e_faixa();
    testar_lista_e_painel();
    testar_gesto();
    testar_ordem_basica();
    testar_ordem_vertical_e_limites();
    puts("OK · f06_core: curvas, reversao, B8, gesto, ordem H+V e limites");
    return 0;
}
