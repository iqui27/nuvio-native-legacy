#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-homekit-app.XXXXXX")
trap 'rm -rf "$work"' EXIT
if [ "$(uname -s)" = Darwin ]; then
  cflags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  strip=-Wl,-dead_strip
else
  read -r -a cflags <<< "$(pkg-config --cflags sdl2 glesv2 egl)"
  strip=-Wl,--gc-sections
fi
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [ "${SANITIZE_THREAD:-0}" = 1 ]; then flags+=(-fsanitize=thread -fno-omit-frame-pointer); fi
# Include fcntl.h first so libc's large-file alias cannot redirect the test hook.
cat > "$work/trava.h" <<'EOF'
#ifndef _FILE_OFFSET_BITS
#define _FILE_OFFSET_BITS 64
#endif
#include <fcntl.h>
int testeFcntl(int fd, int comando, struct flock *regiao);
#define fcntl testeFcntl
EOF
# Inject interruptions and lock errors without production hooks.
${CC:-cc} "${flags[@]}" -Drename=testeRenomear -Dremove=testeRemover -Dunlink=testeDesvincular \
  -Dfwrite=testeEscrever -Dfsync=testeSincronizar -Dgetpid=testePid \
  -Dsyscall=testeSyscall -Dread=testeLer -include "$work/trava.h" src/dados.c \
  -Isrc -Wno-format-truncation -O1 -g -ffunction-sections -fdata-sections "${cflags[@]}" -c -o "$work/dados.o"
${CC:-cc} "${flags[@]}" src/homekitapp.c src/homekit.c src/colfileiras.c src/colecoes.c src/catordem.c \
  src/homefil.c src/fileiras.c "$work/dados.o" src/redeurl.c src/js.c tests/homekit_app.c \
  -Isrc -Wno-format-truncation -O1 -g -ffunction-sections -fdata-sections "${cflags[@]}" "$strip" -pthread -lm -o "$work/test"
if [ "$#" -eq 0 ]; then
  set -- preferencias id-explicito homonimas ids-pastas ids-pastas-mistos pasta-movida \
    migrar-ids-p1-p2 migrar-ids-p2-p1 migrar-id-compartilhado ambiguas \
    renomear-id-unico renomear-id-empatado gravar gravar-fileiras gravar-fixadas gravar-ocultavistos alternar-fixacao reservar-fixadas \
    interromper-reserva interromper-limpeza interromper-publicacao remover-fileiras-bloqueadas \
    concorrer-diario concorrer-diario-tmp concorrer-reservas perfil-lote-fixadas \
    perfil-lote-fixadas-bloqueadas perfil-lote-fileiras perfil-lote-kit capacidade concorrencia download \
    remover-sigkill-reserva remover-sigkill-commit remover-contencao arquivos-independentes \
    remover-eio-commit importar-eio-commit importar-unico-eio-commit remover-unico-eio-commit \
    refixar-kit-removido refixar-kit-trocado fixar-pasta-da-conta fixar-pastas-com-mesmo-id escapar-prefixo-conta \
    migrar-fixacoes migrar-primeiro-kit migrar-colisao-kit migrar-colisao-conta migrar-colisao-empate migrar-falha \
    migrar-origem-pendente migrar-arranque-conta alternar-com-orfao-legado \
    migrar-troca-perfil-sem-vazamento trocar-kit-preserva-conta-sem-sync \
    cache-nao-decide-origem \
    remover-kit-offline-preserva-empate \
    trocar-kit-offline-segue-destino \
    recuperar-kit-offline-segue-destino \
    renomear-e-trocar-kit-offline \
    renomear-e-recuperar-kit-offline \
    reinstalar-kit-apos-recuperacao-divergente \
    reinstalar-kit-apos-recuperacao-homonima \
    reimportar-kit-mantem-fixacao-offline \
    recuperar-kit-ilegivel-preserva-pino \
    pasta-alheia-reutiliza-id \
    pasta-alheia-homonima-reutiliza-id \
    conta-renomeada-apos-remover-kit \
    pino-sem-titulo-reordenado recuperar-kit-fora-de-ordem pino-sem-titulo-grupo-renomeado \
    pino-nao-segue-id-explicito-alheio pino-segue-id-explicito-adicionado pino-nao-segue-duplicata-ambigua pino-fonte-com-titulo-reutilizado pino-fonte-trocada-com-outra-pasta pino-renomeado-fonte-compartilhada pino-id-estavel-movido ids-estaveis-capacidade \
    addon-removido-mantem-pin fonte-conta-removida-antes-migracao \
    remover-kit-preserva-fileira-legada fixar-kit-com-legado-pendente-isola-fileiras \
    mesclar-fileira-padrao-migracao reinstalar-kit-corrompido-legado \
    avulsos-thread catalogo-gravado-colecao-removida \
    progresso-concorrente temporario-orfao-inicio temporario-orfao-gravacao \
    temporario-legado-inicio temporario-legado-gravacao trava-eopnotsupp trava-enosys trava-enolck \
    addon-novo-apos-flush cliente-ilegivel \
    cache-antigo refixar-cache-antigo reimportar-cache-antigo ler-apos-nul kit-corrompido ocultar-fileira-bloqueada \
    ocultar-vistos-bloqueado download-contencao
  set -- "$@" \
    cache-vazio-nao-decide-pin cabecalho-nao-ocupa-vaga cabecalho-misto-usa-formato-seguro \
    remap-preferencias-ciclo refixar-kit-legado-sem-sync \
    reparar-conta-dupla-apos-rollback preservar-id-literal-prefixo-conta \
    preservar-origem-conta-titulo-antigo cache-nao-migra-id-literal-conta remover-pin-orfao-sync-fresco \
    preservar-pin-kit-renomeado-corrompido pin-exato-prevalece-fallback-titulo \
    recuperar-kit-com-pin-conta-mesmo-id pin-exato-kit-titulo-antigo \
    falha-importacao-nao-move-pin fonte-editada-pin-conta-offline interromper-primeiro-commit-remanejo \
    conta-renomeada-sem-kit-mesmo-id destino-kit-salvo-nao-vira-orfao \
    titulo-compartilhado-nao-mescla-pins titulo-compartilhado-destino-incerto \
    preservar-pin-conta-apos-poda-addon \
    preservar-pins-rollback-sobrepostos ocultar-vistos-reordena-kit \
    ocultar-vistos-pin-pendente-reordenado ocultar-vistos-pin-removido \
    compat16-reimport-reordered-kit compat16-reimport-reordered-renamed \
    compat16-reimport-reordered-renamed-mixed \
    compat16-unreadable-kit-preserves-title
  if [ "$(uname -s)" = Linux ]; then set -- "$@" tpk40-sem-tls; fi
fi
for caso in "$@"; do
  if [ "$caso" = tpk40-sem-tls ]; then
    ${CC:-cc} -DNV_TPK40 -fPIC -Isrc "${cflags[@]}" -c src/dados.c -o "$work/tpk40.o"
    ${CC:-cc} -shared "$work/tpk40.o" -o "$work/tpk40.so"
    readelf -lW "$work/tpk40.so" > "$work/segmentos"
    readelf -rW "$work/tpk40.o" "$work/tpk40.so" > "$work/relocacoes"
    readelf -sW "$work/tpk40.o" "$work/tpk40.so" > "$work/simbolos"
    if grep -E '[[:space:]]TLS[[:space:]]|TLS|TPOFF|DTPMOD|DTPOFF|__tls_get_addr' \
        "$work/segmentos" "$work/relocacoes" "$work/simbolos"; then exit 1; fi
    printf "%s\n" "TPK40 dados.c: 0 PT_TLS, 0 relocacoes TLS, 0 __tls_get_addr"
    continue
  fi
  mkdir "$work/$caso"
  NUVIO_DADOS="$work/$caso" "$work/test" "$caso"
done
