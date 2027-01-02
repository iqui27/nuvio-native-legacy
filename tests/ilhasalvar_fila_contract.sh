#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"

# Toda escrita de lista Trakt/Simkl fora do provedor passa pela fila duravel.
# A fila e quem serializa com retomadas, guarda add/remove e impede replay em
# outra conta vinculada.
for f in src/app.c src/ctxmenu.c src/avisos.c; do
  if rg -n 'trakt_watchlist(_tipo)?\(|simkl_lista_tipo\(' "$f"; then
    echo "ilhasalvar fila: escrita remota direta em $f" >&2
    exit 1
  fi
done
rg -q 'ilhasalvar_remoto_fila\(c, entrar\)' src/app.c
comp_salvar=$(sed -n '/case COMP_CMD_SALVAR:/,/case COMP_CMD_PEDIR_SALA:/p' src/app.c)
printf '%s\n' "$comp_salvar" | rg -q 'ilhasalvar_perguntar\(c, entrar\)'
printf '%s\n' "$comp_salvar" | rg -q 'ilhasalvar_aviso\(c, entrar\)'
printf '%s\n' "$comp_salvar" | rg -q 'player_toast_ex'
rg -q 'ilhasalvar_perguntar\(&ci, entrar\)' src/amigoperfil.c
rg -q 'ilhasalvar_remoto_fila\(&ci, entrar\)' src/amigoperfil.c
rg -q 'ilhasalvar_aviso\(&ci, entrar\)' src/amigoperfil.c
rg -q 'ilhasalvar_remoto_fila\(ci, intencao\)' src/ctxmenu.c
bloco_ctx=$(sed -n '/case OP_LISTA:/,/case OP_REWATCH:/p' src/ctxmenu.c)
linha_fila=$(printf '%s\n' "$bloco_ctx" | grep -n 'ilhasalvar_remoto_fila(ci, intencao)' | cut -d: -f1)
linha_aviso=$(printf '%s\n' "$bloco_ctx" | grep -n 'ilhasalvar_aviso(ci, intencao)' | cut -d: -f1)
if [ -z "$linha_fila" ] || [ -z "$linha_aviso" ] || [ "$linha_fila" -ge "$linha_aviso" ]; then
  echo 'ilhasalvar fila: aviso do menu contextual precisa nascer depois da fila/autoria' >&2
  exit 1
fi
rg -q 'ilhasalvar_remoto_fila\(ci, 1\)' src/avisos.c

# O item persistido carrega a intencao e a assinatura da credencial autora.
rg -q 'int adicionar;' src/ilhasalvar.c
rg -q 'char conta\[65\];' src/ilhasalvar.c
rg -q '%d\\t%d\\t%s\\t%s\\t%d\\t%s\\n' src/ilhasalvar.c
rg -q 'trakt_conta_assinatura' src/ilhasalvar.c
rg -q 'simklauth_credencial_copiar' src/ilhasalvar.c
rg -q 'trakt_watchlist_tipo_autoria\(r->id, r->tipo, r->adicionar, r->autoria\)' src/ilhasalvar.c
rg -q 'simkl_lista_tipo\(r->id, r->tipo, r->adicionar\)' src/ilhasalvar.c
rg -q 'simkl_plantowatch_conclusivo' src/ilhasalvar.c
rg -q 'simkl_plantowatch_remocao_provada' src/ilhasalvar.c
rg -q 'remotoProntoParaTentar' src/ilhasalvar.c
rg -q 'temRemotoAnteriorMesmoTitulo' src/ilhasalvar.c
rg -q 'remocaoSimklJaSatisfeita' src/ilhasalvar.c
rg -q 'ptwPronto = 1' src/simkl.c
rg -q 'ptwPronto = 0' src/simkl.c
rg -q 'ptwConclusivo' src/simkl.c
rg -q 'ptwEscrito' src/simkl.c

# A confirmacao imediata e local-first: ela pode dizer que entrou na
# biblioteca/lista local, mas nunca nomear Trakt/Simkl como sucesso antes do
# 2xx da fila duravel.
aviso=$(sed -n '/^void ilhasalvar_aviso/,/^}/p' src/ilhasalvar.c)
printf '%s
' "$aviso" | rg -q 'i18n\("Salvo na biblioteca"\)'
if printf '%s
' "$aviso" | rg -q 'ilhasalvar_destino\('; then
  echo 'ilhasalvar fila: confirmacao imediata ainda afirma destino remoto' >&2
  exit 1
fi

echo 'ilhasalvar fila contract: PASS'
