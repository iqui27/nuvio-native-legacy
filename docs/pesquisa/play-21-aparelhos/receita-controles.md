# Reprodução dos controles complementares do cartão

Os controles foram executados apenas em uma cópia transitória de teste em Linux ARM64. Use os arquivos da [segunda variante do cartão](retomar-cartao.md) com as versões exatas abaixo. A etapa usa uma cópia do teste de despacho. Não substitui os quatro executáveis do roteiro completo.

| Entrada | SHA-256 |
|---|---|
| `src/app.c` | `12e85a480adb81ad5b56e0e80c1e12c01fc4d552e526325ba32c76bb44b3e1b5` |
| `tests/farol_dica_app.c` | `7b3a73a34449fac7f384340c031a4163e9de6acf9e7755647ba3a819795ea35b` |
| `tests/farol_dica.sh` | `dc3732432991b9727d9fa214be2ac82af0897bb619445f11f0c13760a0f1622a` |
| Complemento em C | `57ad12b868a343e1f6ca01fcfc9ca554bc9aa1a3da528e733373f9236966d730` |

A bancada montou o código e os testes somente para leitura em `/work/src` e `/work/tests` dentro de um ambiente descartável sem rede. O diretório atual foi `/work`. O diretório de escrita e `TMPDIR` foram `/qa`, em memória. `/camada/controle.inc` contém o primeiro bloco abaixo, incluindo a quebra de linha final. Esses caminhos se referem ao ambiente isolado. A execução normal deixou `SANITIZE` ausente. A execução com `SANITIZE=1` usou as opções do próprio roteiro, `ASAN_OPTIONS=detect_leaks=1:abort_on_error=1` e `UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1`.

A extração usa as posições das linhas do roteiro identificado pelo hash. O código de Comparar vem diretamente de `app.c`. A injeção em memória acrescenta dois controles à fase 3 e preserva as asserções existentes. O sinal de aprovação exige retorno zero, as três linhas `CONTROLE_COMPARAR` com índices 0 a 2 e as três linhas `CONTROLE_AVULSO` com índices 0 a 2, todas com `OK` e sem diagnóstico de sanitizador.

## Complemento em C

```c
#include "farolpeca.h"
static int eventoAvulso(int *i, char *ref, size_t cap, int alvo, int ativo) {
  if (!ativo) return 0;
  const CatItem *item = cat_item(alvo);
  assert(item && item->imdb[0]);
  *i = alvo;
  snprintf(ref, cap, "%s", item->imdb);
  return 1;
}
static void compararAvulso(int destino, int play) {
#define farolcompara_pediu_abrir(i,r,n) eventoAvulso((i),(r),(n),destino,!play)
#define farolcompara_pediu_tocar(i,r,n) eventoAvulso((i),(r),(n),destino,play)
  /* RAMO_COMPARAR */
#undef farolcompara_pediu_abrir
#undef farolcompara_pediu_tocar
}
static void tresCasosAvulsos(void) {
  for (int caso=0; caso<3; caso++) {
    tocarCartaoComArte("tmdb:7723123", 5, 40, 1);
    assert(cwPedido.ativo && cwEspera == 2 && cwRetomar);
    assert(espDetailReproduzir == 0 && !espDetailPedReproduzir);
    compararAvulso(caso ? 1 : 2, caso != 1);
    assert(espDetailReproduzir == (caso == 2) && espDetailPedReproduzir == (caso == 2));
    passoConsumoApp();
    if (!caso) {
      assert(cwPedido.ativo && cwEspera == 2 && !espPlayerAbrir && !espAddonsBuscar);
      cwCancelar();
    } else {
      assert(!cwPedido.ativo && !cwEspera && detail_indice() == 1);
      assert(espPlayerAbrir == (caso == 2) && espAddonsBuscar == (caso == 2));
      if (caso == 2) assert(espPlayerIdx == 1 && !espPlayerT && !espPlayerE && !espDeCw && !espRetomar[0]);
    }
    printf("CONTROLE_COMPARAR %d OK\n", caso);
  }
}
static void avulsoCartaoResolvido(void) {
  for (int caso = 0; caso < 3; caso++) {
    tocarCartaoComArte("tmdb:7723123", 5, 40, 1);
    assert(cwPedido.ativo && cwEspera == 2 && cwRetomar);
    CatEp eps[2] = { { .temporada = 1, .episodio = 3 }, { .temporada = 1, .episodio = 5 } };
    strcpy(eps[0].vid, "publicado:1:3");
    strcpy(eps[1].vid, "publicado:1:5");
    cat_definir_episodios(0, eps, 2);
    liberacao.pedido = 1; liberacao.idx = 0; liberacao.t = 1; liberacao.e = 3;
    liberacao.ciclo = detail_ciclo() + (caso == 0);
    strcpy(liberacao.id, caso == 1 ? "tt0000009" : "tmdb:7723123");
    detail_pedir_reproduzir();
    passoEsperaApp();
    assert(cwPedido.ativo && !cwEspera && espDetailPedReproduzir);
    if (caso == 2) stubSessao++;
    passoConsumoApp();
    assert(!liberacao.pedido && liberacao.idx == -1 && !cwPedido.ativo && !cwEspera);
    if (caso == 2) {
      assert(!espPlayerAbrir && !espAddonsBuscar);
    } else {
      assert(espPlayerAbrir == 1 && espPlayerIdx == 0 && espPlayerT == 1 && espPlayerE == 5);
      assert(espAddonsBuscar == 1 && !strcmp(espAddonsAlvo, "publicado:1:5"));
      assert(espDeCw == 1 && espEntrada == PLR_INICIO_RETOMAR && !strcmp(espRetomar, "tmdb:7723123"));
    }
    passoEsperaApp(); passoConsumoApp();
    assert(espPlayerAbrir == (caso != 2) && espAddonsBuscar == (caso != 2));
    printf("CONTROLE_AVULSO %d OK\n", caso);
  }
}
```

## Etapa isolada executada em Bash

```bash
#!/bin/bash
set -euo pipefail
python3 -B - <<'PY'
from pathlib import Path
test=Path("tests/farol_dica_app.c").read_text()
control=Path("/camada/controle.inc").read_text()
app=Path('src/app.c').read_text()
a=app.index('  { char cmpRef[FAROL_REF_TAM]; int cmpK=-1, cmpTocar=0;')
b=app.index('  { int fIdx = -1, fT = 0, fE = 0;',a)
assert app[a:b].count('abrirPorIndice(cmpK)')==1
control=control.replace('  /* RAMO_COMPARAR */',app[a:b])
assert test.count("int main(void) {")==1 and test.count("  substituirCartaoPendente();")==1
test=test.replace("int main(void) {",control+"\nint main(void) {").replace("  substituirCartaoPendente();","  substituirCartaoPendente();\n  tresCasosAvulsos();\n  avulsoCartaoResolvido();")
Path("/qa/avulso.c").write_text(test)
s=Path("tests/farol_dica.sh").read_text().splitlines()
assert s[196].strip().endswith('"$bin3"') and s[89].startswith('  "$CC_BIN"') and s[59].startswith('"$CC_BIN"')
app=s[:58]+s[71:89]+s[97:197]+["fi"]
app[app.index('cd "$(dirname "$0")/.."')]="cd /work"
t="\n".join(app).replace("Path('tests/farol_dica_app.c')","Path('/qa/avulso.c')")+"\n"
assert t.count("Path('/qa/avulso.c')")==1
Path("/qa/fase3.sh").write_text(t)
PY
bash /qa/fase3.sh
```
