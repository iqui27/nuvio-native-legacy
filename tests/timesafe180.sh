#!/bin/bash
# Regressao da auditoria TASK-180: modulos do core nao podem usar as variantes
# nao-reentrantes de data/hora nem strtok. localtime/gmtime compartilham um
# buffer estatico em glibc (webOS/Tizen/Linux): qualquer par de chamadas
# concorrentes — worker x worker ou worker x UI — corrompe o resultado.
# O RSS de noticias roda em pthread destacado (noticias.c "buscar") e o Trakt
# em fios de scrobble/historico, entao a corrida e real, nao teorica.
# (macOS/Windows sao imunes por thread-local; o contrato protege as TVs.)
set -eu
cd "$(dirname "$0")/.."

falha=0
# 1) Nenhuma chamada nao-reentrante fora de src/app.c (reservado T3).
achados=$(grep -rn --include='*.c' -E '\blocaltime\s*\(|\bgmtime\s*\(|\bctime\s*\(|\basctime\s*\(' src/ \
  | grep -v '_r\s*(\|_s\s*(' \
  | grep -v '^src/app\.c:' \
  | grep -v '^src/contacache\.c:.*_WIN32' || true)
# contacache.c usa localtime somente no ramo _WIN32 (thread-safe la); filtrar:
achados=$(printf '%s\n' "$achados" | grep -v '^src/contacache\.c' | grep -v '^$' || true)
if [ -n "$achados" ]; then echo "chamadas nao-reentrantes:"; echo "$achados"; falha=1; fi

# 2) strtok sem _r em qualquer modulo do core.
achados2=$(grep -rn --include='*.c' -E '\bstrtok\s*\(' src/ | grep -v 'strtok_r\|strtok_s' || true)
if [ -n "$achados2" ]; then echo "strtok nao-reentrante:"; echo "$achados2"; falha=1; fi

# 3) Prova funcional: gmtime_r/localtime_r produzem o mesmo resultado que as
# variantes classicas em processo isolado (sao semanticamente identicas).
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-timesafe.XXXXXX")
trap 'rm -rf "$dir"' EXIT
cat > "$dir/t.c" <<'CEOF'
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
int main(void) {
  /* datas patologicas e de fronteira: pre-epoch, epoch, DST e futuro longo */
  static const long long ts[] = { -2208988800LL, -1, 0, 1, 915148800, 1582934400,
                                  1767225600, 2147483647LL, 4102444800LL };
  for (unsigned i = 0; i < sizeof ts / sizeof ts[0]; i++) {
    time_t t = (time_t)ts[i];
    struct tm a, b;
    /* gmtime_r == copia do resultado de gmtime num processo sem concorrencia */
    struct tm *ref = gmtime(&t); assert(ref); a = *ref;
    assert(gmtime_r(&t, &b) == &b);
    assert(a.tm_year == b.tm_year && a.tm_mon == b.tm_mon && a.tm_mday == b.tm_mday
           && a.tm_hour == b.tm_hour && a.tm_min == b.tm_min && a.tm_sec == b.tm_sec);
    ref = localtime(&t); assert(ref); a = *ref;
    memset(&b, 0, sizeof b);
    assert(localtime_r(&t, &b) == &b);
    assert(a.tm_year == b.tm_year && a.tm_mon == b.tm_mon && a.tm_mday == b.tm_mday
           && a.tm_hour == b.tm_hour && a.tm_min == b.tm_min && a.tm_sec == b.tm_sec);
  }
  /* strtok_r preserva o estado de parse independente por contexto */
  char s1[64] = "a,b,,c", s2[64] = "x,y", *c1 = 0, *c2 = 0;
  char *p1 = strtok_r(s1, ",", &c1), *p2 = strtok_r(s2, ",", &c2);
  assert(p1 && p2 && !strcmp(p1, "a") && !strcmp(p2, "x"));
  assert(!strcmp(strtok_r(NULL, ",", &c1), "b"));
  assert(!strcmp(strtok_r(NULL, ",", &c2), "y"));
  assert(!strcmp(strtok_r(NULL, ",", &c1), "c")); /* token vazio pulado, ordem mantida */
  puts("timesafe180 funcional: ok");
  return 0;
}
CEOF
cc -O1 -g -Wall "$dir/t.c" -o "$dir/t" && "$dir/t" || exit 1

[ "$falha" = 0 ] && echo "timesafe180.sh: ok" || { echo "timesafe180.sh: FALHOU"; exit 1; }
