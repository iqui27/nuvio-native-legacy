#!/bin/bash
# #216: login por e-mail e senha contra um servidor FALSO local. Ver o
# cabecalho de tests/sessao_email.c. Sem conta e sem credencial reais.
set -eu
cd "$(dirname "$0")/.."
dir="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-sessao-email.XXXXXX")"
srv=""
trap '[ -n "$srv" ] && kill "$srv" 2>/dev/null; rm -rf "$dir"' EXIT
echo ok > "$dir/modo"
python3 tests/sessao_falso.py "$dir/modo" "$dir/pedidos" "$dir/porta" & srv=$!
for i in $(seq 50); do [ -s "$dir/porta" ] && break; sleep 0.1; done
porta=$(cat "$dir/porta")
flags=(-O1 -g -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -pthread -Wall
       -Wno-deprecated-declarations -Wno-macro-redefined
       "-DNV_SUPABASE_URL=\"http://127.0.0.1:$porta\"" "-DNV_SUPABASE_ANON_KEY=\"anon-falsa\""
       "-DNV_TV_LOGIN_BASE=\"http://127.0.0.1:$porta/tv\"")
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
bin="$dir/teste"
cc "${flags[@]}" src/sessao.c src/nuvem.c src/rede.c src/redeurl.c src/js.c src/jsw.c tests/sessao_email.c tests/sessao_boundary_stub.c -o "$bin"
roda() {  # modo frase
  echo "$1" > "$dir/modo"; : > "$dir/pedidos"; rm -f "$dir/portao" "$dir/recebido" "$dir/libera" "$dir/polls" "$dir/codigos" "$dir/parear" "$dir/trocas"
  local d; d="$(mktemp -d "$dir/dados.XXXX")"
  NV_T_DIR="$d" NV_T_CTL="$dir" "$bin" "$1" "$2" > "$dir/saida" 2>&1 || { cat "$dir/saida"; echo "sessao_email.sh: FALHOU ($1)"; exit 1; }
  cat "$dir/saida"
  # NUNCA no log: e-mail, senha, token.
  if grep -E 'pessoa@exemplo|a@exemplo|b@exemplo|s3nh|senhaA|senhaB|outra|refresh-|eyJ' "$dir/saida"; then
    echo "sessao_email.sh: segredo no log ($1)"; exit 1; fi
}
roda ok ""
python3 - "$dir/pedidos" <<'PY'
import json, sys
p = [json.loads(l) for l in open(sys.argv[1])]
assert len(p) == 1, p
p = p[0]
assert p["path"] == "/auth/v1/token?grant_type=password", p["path"]
assert p["apikey"] == "anon-falsa" and p["auth"] == "Bearer anon-falsa", "cabecalhos"
assert p["ctype"].startswith("application/json"), p["ctype"]
assert p["corpo"] == {"email": "pessoa@exemplo.test", "password": "s3nh\"a\\fals@-ção"}, "corpo"
print("  pedido: caminho, apikey, Content-Type e corpo JSON escapado       ok")
PY
roda errado "E-mail ou senha incorretos."
roda errado_antigo "E-mail ou senha incorretos."
roda naoconfirmado "Este e-mail ainda não foi confirmado. Abra o link que a Nuvio mandou e tente de novo."
roda limite "Muitas tentativas. Espere um minuto e tente de novo."
roda fora503 "O servidor da conta Nuvio não respondeu (HTTP 503). Tente de novo em alguns minutos."
roda classes ""
roda lento ""
grep -q 'stage=email-response class=cancelled' "$dir/saida" || { echo "sessao_email.sh: cancelamento sem log"; exit 1; }
# Fluxo 00, Lote 1 (revisao C): resultado tardio nunca grava, em toda troca de
# modalidade. Cada caso segura UM pedido no portao do servidor falso.
roda email_ab ""
python3 - "$dir/pedidos" <<'PY'
import json, sys
p = [json.loads(l) for l in open(sys.argv[1]) if "grant_type=password" in l]
assert [x["corpo"] for x in p] == [{"email": "a@exemplo.test", "password": "senhaA"},
                                   {"email": "b@exemplo.test", "password": "senhaB"}], p
print("  pedidos no servidor: A com a senha de A, depois B com a senha de B  ok")
PY
echo qr > "$dir/modo"
roda qr_email ""
roda qr_email_back ""
roda email_qr ""
roda qr_expirado ""
roda qr_pendente ""
# Revisao C, rodada 3: o prazo da tentativa vale com o poll/troca em voo, e a
# falha de rede persistente do poll (codigo ja emitido) nao vira "expirou".
semTroca() { if grep -q tv-logins-exchange "$dir/pedidos"; then echo "sessao_email.sh: troca depois do prazo ($1)"; exit 1; fi
             echo "  servidor: nenhuma troca pedida depois do prazo                      ok"; }
roda qr_prazo_poll ""; semTroca qr_prazo_poll
roda qr_prazo_troca ""
roda qr_poll_fora ""; semTroca qr_poll_fora
roda qr_poll_transitorio ""; semTroca qr_poll_transitorio
# Revisao C, rodada 4: prazo no relogio do proprio fio (laco parado) e falha
# persistente da troca contada a parte do poll.
roda qr_troca_fora ""
roda qr_troca_transitoria ""
kill "$srv"; wait "$srv" 2>/dev/null || true; srv=""
roda semservidor "O servidor da conta Nuvio não respondeu. Tente de novo em alguns minutos."
roda qr_rede ""
echo "sessao_email.sh: ok"
