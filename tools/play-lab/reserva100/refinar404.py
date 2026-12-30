"""Reexecuta a quarta variante com proteção restrita ao mesmo par de links."""
from pathlib import Path

lab = Path(__file__).resolve().parent
assert str(lab) == "/lab/kbase/tools/play-lab/reserva100"


def escrever(destino, nome, trocas):
    texto = (lab / nome).read_text()
    for antes, depois in trocas:
        assert texto.count(antes) == 1, antes
        texto = texto.replace(antes, depois)
    (lab / destino).write_text(texto)


# Só a mesma requisição de mídia pode aproveitar o diagnóstico.
# A revisão e a ordem na lista podem mudar. Nenhum índice novo será excluído.
mesmo_par = '''static Stream reservaNoPedido;
static int lab_mesmo_pedido_http(const Stream *a, const Stream *b) {
  return a && b && a->addonIdentidade && a->addonIdentidade == b->addonIdentidade &&
    !strcmp(a->addonChave, b->addonChave) && !strcmp(a->provedor, b->provedor) &&
    a->altura == b->altura && !strcmp(a->arquivo, b->arquivo) &&
    !a->cabecalhos[0] && !b->cabecalhos[0] && !strcmp(a->url, b->url);
}
static int lab_mesmos_links(const char *alvo) {
  if (stream_n() != 2 || !stream_lista_do_alvo(alvo)) return 0;
  const Stream *a = stream_item(0), *b = stream_item(1);
  return (lab_mesmo_pedido_http(&reservaNoPedido, a) && lab_mesmo_pedido_http(&rv.original, b)) ||
         (lab_mesmo_pedido_http(&reservaNoPedido, b) && lab_mesmo_pedido_http(&rv.original, a));
}
'''
decl = "static int rv_comecar(const char *alvo, const Stream *s) {"
init = "  RedeGrupo *g = rede_grupo_criar();"
escrever("janela404rev.inc", "janela404.inc", [
    (decl, mesmo_par + decl),
    (init, '''  if (i < 0 || i > 1) return 0;
  const Stream *b = stream_item(1-i);
  if (!b || strcmp(b->url, hd)) return 0;
  reservaNoPedido = *b;
''' + init),
    ('''      rv.perfil != perfis_ativo() || rv.lista != stream_lista_geracao() ||
      rv100.revisao != stream_lista_revisao() ||''', '''      rv.perfil != perfis_ativo() ||'''),
    ('''  if (strcmp(alvo, rv.alvo) || !rv_politica(alvo) || stream_n() != 2 || !stream_lista_do_alvo(alvo)) return 0;
  int fim = atomic_load_explicit(&rv100.fim, memory_order_acquire);
  lab_recuo_404(alvo, fim && rv100.status == 404 && rv100.erro == REDE_OK, 1);''',
     '''  if (strcmp(alvo, rv.alvo) || !lab_mesmos_links(alvo)) return 0;
  int fim = atomic_load_explicit(&rv100.fim, memory_order_acquire);
  int ambas = fim && rv100.status == 404 && rv100.erro == REDE_OK;
  int mesma = rv.lista == stream_lista_geracao() && rv100.revisao == stream_lista_revisao() &&
              rv_politica(alvo) && stream_preferida() < 0;
  // Uma lista mudada só permite encerrar sem repetir se ambos os links
  // idênticos acabaram em 404. Não transferir exclusões para a nova geração.
  if (!mesma && !ambas) return 0;
  lab_recuo_404(alvo, ambas, mesma);'''),
    ("rv100.conferirTardia = valido && tem &&", "rv100.conferirTardia = tem &&"),
])
escrever("app404rev.c", "app404.c", [('#include "janela404.inc"', '#include "janela404rev.inc"')])
escrever("roteador404rev.c", "roteador404.c", [('#include "app404.c"', '#include "app404rev.c"')])
escrever("medir404rev.c", "medir404.c", [('#include "roteador404.c"', '#include "roteador404rev.c"')])
escrever("conflitos404rev.c", "conflitos404.c", [
    ('#include "roteador404.c"', '#include "roteador404rev.c"'),
    ('static _Atomic int repetirHD, repetir4;', 'static Stream atualizada[2];\nstatic _Atomic int repetirHD, repetir4;'),
    ('if (!strcmp(url, fontes[0].url))', 'if (!strcmp(url, atualizada[0].url[0] ? atualizada[0].url : fontes[0].url))'),
    ('if (!strcmp(url, fontes[1].url))', 'if (!strcmp(url, atualizada[1].url[0] ? atualizada[1].url : fontes[1].url))'),
    ('''  } else if (eh("manual_apos"))''', '''  } else if (eh("invertida")) {
    static Stream inversa[2];
    inversa[0] = fontes[1];
    inversa[1] = fontes[0];
    stream_definir_lista(inversa, 2);
  } else if (eh("substituta") || eh("outra_conta")) {
    for (int i = 0; i < 2; ++i) {
      atualizada[i] = fontes[i];
      if (eh("substituta")) snprintf(atualizada[i].url, sizeof atualizada[i].url,
                                   "http://127.0.0.1:%d/nova%d.mp4", porta, i);
      else atualizada[i].addonIdentidade = 72;
    }
    stream_definir_lista(atualizada, 2);
  } else if (eh("manual_apos"))'''),
    ('''  if (eh("inalterada")) assert''', '''  if (eh("lista") || eh("revisao") || eh("manual_apos") || eh("invertida")) {
    assert(!tentativas && !rv100.descartes && stream_folha_aberta());
    if (momento != 0) assert(rv100.tardia && rv100.dupla404);
  }
  if (eh("substituta") || eh("outra_conta"))
    assert(!rv100.descartes && !rv100.tardia && tentativas && stream_folha_aberta());
  if (eh("inalterada")) assert'''),
])
escrever("conflitos404rev.py", "conflitos404.py", [
    ('"./conflitos404"', '"./conflitos404rev"'),
    ('ABANDONOS + MUDANCAS if momento != 2 else MUDANCAS + ["inalterada","imagem"]',
     'ABANDONOS + MUDANCAS + ["invertida"] if momento != 2 else MUDANCAS + '
     '["inalterada","imagem","invertida","substituta","outra_conta"]'),
])
