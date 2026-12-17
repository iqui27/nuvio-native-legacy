#include "modal06.h"

Modal06 abrir06(Tela06 tela, uint64_t perfil, uint64_t lista, uint32_t ms,
                int reduzido, int ok_pressionado) {
    return (Modal06){
        .tela = tela,
        .reduzido = reduzido,
        .travado = ok_pressionado,
        .inicio = ms,
        .cartao = { 0.f, 1.f, ms, reduzido ? 120u : 200u, reduzido ? LINEAR06 : ENTRA06 },
        .veu = { 0.f, .42f, ms, reduzido ? 120u : 160u, LINEAR06 },
        .conteudo = { 1.f, 1.f, ms, 0u, LINEAR06 },
        .chave = { perfil, lista, 0u }
    };
}

Pose06 pose06(const Modal06 *m, uint32_t ms, int url_valida) {
    int w = m->tela == EXCLUIR06 ? 780 : 900;
    int h = m->tela == EXCLUIR06 ? 472 : m->tela == PRIVADA06 ? 463 : 498;
    float a = valor06(m->cartao, ms);
    int qr = m->tela == PUBLICA06 && !m->pendente && !m->saindo && url_valida && a == 1.f;
    return (Pose06){
        (1920 - w) / 2,
        (1081 - h) / 2,
        w,
        h,
        qr,
        a,
        m->reduzido ? 1.f : .96f + .04f * a,
        valor06(m->veu, ms),
        valor06(m->conteudo, ms)
    };
}

static Acao06 fechar(Modal06 *m, uint32_t ms, Acao06 destino) {
    m->saindo = 1;
    alvo06(&m->cartao, ms, 0.f, m->reduzido ? 120u : 140u, m->reduzido ? LINEAR06 : SAI06);
    alvo06(&m->veu, ms, 0.f, m->reduzido ? 120u : 140u, LINEAR06);
    return destino;
}

Acao06 tecla06(Modal06 *m, Tecla06 tecla, uint32_t ms, int repeticao,
               int pode_editar, uint64_t pedido) {
    if (tecla == SOLTO06) {
        m->travado = 0;
        return SEM06;
    }
    if (m->saindo || repeticao) return SEM06;
    if (tecla == VOLTAR06) return fechar(m, ms, RETORNAR06);
    if (tecla == OK06) {
        if (m->travado) return SEM06;
        m->travado = 1;
    }
    if (m->pendente || ms - m->inicio < (m->reduzido ? 120u : 200u)) return SEM06;
    if (tecla == ESQ06 || tecla == DIR06) {
        m->secundario = tecla == DIR06 && pode_editar;
        return SEM06;
    }
    if (tecla != OK06 || ms - m->inicio < 200u) return SEM06;
    if (!m->secundario) return fechar(m, ms, RETORNAR06);
    if (!pode_editar || !pedido || !m->chave.lista) {
        m->secundario = 0;
        m->erro = 1;
        return SEM06;
    }
    m->chave.pedido = pedido;
    m->erro = 0;
    m->pendente = m->tela == PRIVADA06 ? PUBLICAR06
                : m->tela == PUBLICA06 ? RESTRINGIR06 : APAGAR06;
    return m->pendente;
}

Acao06 concluir06(Modal06 *m, Chave06 chave, Acao06 operacao, int sucesso, uint32_t ms) {
    if (!m->pendente || m->pendente != operacao || chave.pedido != m->chave.pedido ||
        chave.perfil != m->chave.perfil || chave.lista != m->chave.lista) {
        return SEM06;
    }
    m->pendente = SEM06;
    if (m->saindo) return SEM06;
    m->secundario = 0;
    m->erro = !sucesso;
    if (!sucesso) return SEM06;
    if (operacao == APAGAR06) return fechar(m, ms, VIZINHO06);
    m->tela = operacao == PUBLICAR06 ? PUBLICA06 : PRIVADA06;
    m->inicio = ms;
    m->conteudo = (Faixa06){ 0.f, 1.f, ms, 120u, LINEAR06 };
    return SEM06;
}

int terminou06(const Modal06 *m, uint32_t ms) {
    if (!m || !m->saindo) return 0;
    return valor06(m->cartao, ms) == 0.f && valor06(m->veu, ms) == 0.f;
}

int vizinho06(int pos_removida, int total_restante) {
    if (total_restante <= 0) return -1;
    if (pos_removida < 0) return 0;
    return pos_removida < total_restante ? pos_removida : total_restante - 1;
}
