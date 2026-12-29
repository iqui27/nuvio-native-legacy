"""Execute production routing prefixes with playback/UI boundaries stubbed."""
from pathlib import Path
import subprocess
import tempfile

source = Path('src/app.c').read_text()


def block(text, start, stop):
    a = text.index(start) + len(start)
    return text[a:text.index(stop, a)]


# The public choice now forwards to the same implementation as source retry.
assert 'tocarFonteInterno(fonte, manual, 0, -1.0);' in block(
    source, 'static void tocarFonteEscolhida(int fonte, int manual) {', '\n}')
manual = block(source, 'static void tocarFonteInterno(int fonte, int manual, int farolReabrir, double farolPos) {',
               '\n  if (navegando) {')
picker = block(source, '(retomar || episodios_escolheu(&t,&e)) && player_aberto()) {', 'reabrirGuardar(titulo);')
next_ep = block(source, 'player_pediu_proximo(&t,&e) && player_aberto()) {', '\n    }')
room = block(source, 'if (juntos_pediu_abrir(', 'limparFonteVOD();')
room = block(room, 'if (idx >= 0) {', 'int escolherFonteSala =')
program = r'''
#include <assert.h>
#include <stdio.h>
static int opened, blocked = 1, playing, aguardandoFonte, folhaParaTocar;
static int left, checked, restricted, in_room, freed, cancelled;
static void player_episodio_pedido_liberar(void) { freed++; }
static void proximopreparo_cancelar(void) { cancelled++; }
static struct { int ativa, index, t, e, perfil, item; char *url; } guiaTrava;
static int player_aberto(void) { return playing; }
static int player_indice(void) { return 7; }
static int player_reassistindo(void) { return 0; }
static int detail_indice(void) { return 7; }
static void player_episodio_atual(int *t, int *e) { *t=2; *e=5; }
static void detail_ep_foco(int *t, int *e) { *t=2; *e=5; }
static int perfilPermiteReproduzir(int idx) { assert(idx == 7); return !restricted; }
static void consumirFolhaTocar(int *t, int *e) { assert(*t == 2 && *e == 5); }
static int juntosui_escolhendo_filme(void) { return 0; }
static void juntos_sair(void) { left++; }
static int nv_perfil_sessao_atual(int perfil) { return perfil == 1; }
static void guiaTocarVod(int *item, const char *url) { assert(!"Unexpected guide handoff"); }
static int travaui_abrir_espera(int idx, int t, int e) {
  assert(idx == 7 && t == 2 && e == 5); checked++; return blocked;
}
static int episodioNaSala(int idx, int t, int e) { return in_room; }
static void abrirProximoEpisodio(int t, int e, int apontar) {
  assert(t == 2 && e == 5 && !apontar); opened++;
}
static void manual_source(void) { int manual=1, farolReabrir=0;
''' + manual + r'''
  opened++;
}
static void picker(void) { int t=2,e=5, retomar=0, autorizado=-1;
''' + picker + r'''
  (void)reassistindo;
  opened++;
  semEscolhaEpisodio:;
}
static void next_episode(void) { int t=2,e=5;
''' + next_ep + r'''
}
static void room_target(void) { int idx=7, t=2, e=5;
''' + room + r'''
  opened++;
  aguardandoFonte=1;
}
int main(void) {
  room_target(); assert(opened == 0 && aguardandoFonte == 0 && left == 1);
  aguardandoFonte=folhaParaTocar=1;
  manual_source(); assert(opened == 0 && !aguardandoFonte && !folhaParaTocar);
  playing=1; room_target(); manual_source(); picker(); next_episode();
  assert(!opened && checked == 6 && left == 2 && freed == 1 && cancelled == 1);
  blocked=0; room_target(); assert(opened == 1 && aguardandoFonte == 1);
  manual_source(); picker(); next_episode(); assert(opened == 4 && checked == 10 && freed == 1 && cancelled == 1);
  in_room=1; picker(); next_episode(); assert(opened == 4 && checked == 12 && freed == 2 && cancelled == 2);
  restricted=1; manual_source(); assert(opened == 4 && checked == 12);
}
'''
with tempfile.TemporaryDirectory() as directory:
    c = Path(directory) / 'routing.c'
    exe = Path(directory) / 'routing'
    c.write_text(program)
    subprocess.run(['cc', '-std=c11', '-Wall', '-Werror', str(c), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
print('playback gate routing: ok')
