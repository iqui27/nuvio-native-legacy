# Compila o modal real e inclui somente as funções usadas no teste isolado.
# Os demais objetos do teste mantêm o comportamento normal de link.
compilar_modal_isolado() {
  local destino=$1
  shift
  local -a funcoes=()
  while [[ $1 != -- ]]; do
    funcoes+=(-u "$1")
    shift
  done
  shift
  "$ccbin" "$@" -ffunction-sections -fdata-sections -c src/modal21.c -o "$destino.full.o" &&
    ld -r --gc-sections "${funcoes[@]}" "$destino.full.o" -o "$destino"
}
