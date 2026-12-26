#!/usr/bin/env python3
"""A pausa da TV ao vivo com pendrive precisa ser alcancavel no Android.

Recorta as funcoes reais de src/ e compila cada uma como a plataforma a ve.
"""
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def ler(nome):
    return (ROOT / "src" / nome).read_text(encoding="utf-8")


def funcao(texto, assinatura):
    ini = texto.index(assinatura)
    return texto[ini:texto.index("\n}\n", ini) + 3]


def rodar(corpo, *flags):
    with tempfile.TemporaryDirectory() as pasta:
        fonte, saida = Path(pasta) / "t.c", Path(pasta) / "t"
        fonte.write_text(corpo, encoding="utf-8")
        subprocess.run(["cc", "-std=gnu11", "-Wall", "-Werror", *flags, str(fonte), "-o", str(saida)], check=True)
        subprocess.run([str(saida)], check=True)


# 1. O ajuste aparece no Android e segue fora do navegador e do Windows.
ajustes = ler("ajustes.c")
guardas = re.findall(r"#if [^\n]*\n  if \(op == AJ_TIMESHIFT_LOCAL\) return [01];\n#endif\n", ajustes)
assert len(guardas) == 2, guardas
teste = ("#include <assert.h>\nenum { AJ_TIMESHIFT_LOCAL = 7 };\n"
         "static int disponivel(int op) {\n" + guardas[0] + "  return 1;\n}\n"
         "static int fora(int op) {\n" + guardas[1] + "  return 0;\n}\n"
         "int main(void) { assert(disponivel(7) == TEM); assert(fora(7) == !TEM); return 0; }\n")
rodar(teste, "-DTEM=1", "-DNV_ANDROID")
rodar(teste, "-DTEM=1")
rodar(teste, "-DTEM=0", "-D__EMSCRIPTEN__")
rodar(teste, "-DTEM=0", "-D_WIN32")

# 2. No Android o proxy so entra com a pausa ligada E um pendrive: sem ele o
# canal vai direto ao player. Nas outras plataformas ele nao depende de nada.
proxyts = ler("proxyts.c")
ini = proxyts.index("#ifdef NV_ANDROID\nextern int ajustes_timeshift_local")
teste = ("#include <assert.h>\n#include <stddef.h>\nstatic int pausa, usb;\n"
         "int ajustes_timeshift_local(void) { return pausa; }\n"
         "int p2pmotor_usb_volume(char *o, size_t n) { (void)n; o[0] = 0; return usb; }\n"
         + proxyts[ini:proxyts.index("#endif\n", ini) + 7] +
         "int main(void) {\n  for (pausa = 0; pausa < 2; pausa++) for (usb = 0; usb < 2; usb++)\n"
         "    assert(!!proxyts_disponivel() == (ANDROID ? pausa && usb : 1));\n  return 0;\n}\n")
rodar(teste, "-DANDROID=1", "-DNV_ANDROID")
rodar(teste, "-DANDROID=0")

# 3. Ligar a pausa zera a rota lembrada dos hosts so no Android, e sem proxy
# para comparar nenhum host e lembrado como "direto".
app = ler("app.c")
teste = ("#include <assert.h>\nstatic int pausa, proxy;\n"
         "int ajustes_timeshift_local(void) { return pausa; }\nint ajustes_livetv_proxy(void) { return proxy; }\n"
         + funcao(app, "static int ajusteRotaCanal(void) {") +
         "int main(void) {\n  proxy = 1; int antes = ajusteRotaCanal(); pausa = 1;\n"
         "  assert((ajusteRotaCanal() != antes) == ANDROID);\n"
         "  antes = ajusteRotaCanal(); proxy = 0; assert(ajusteRotaCanal() != antes);\n  return 0;\n}\n")
rodar(teste, "-DANDROID=1", "-DNV_ANDROID")
rodar(teste, "-DANDROID=0")
assert "int px = ajusteRotaCanal()" in app
assert re.search(r"#ifdef NV_ANDROID\n(?: *//[^\n]*\n)* *if \(!proxyts_disponivel\(\)\) atual = NULL;\n#endif", app)

# Um TS continuo nao precisa do proxy, mas a rota direta dele nao deve tirar
# o timeshift de um canal HLS no mesmo host.
inicio = app.index("    if (video_pronto() && !canalMemorizado) {")
fim = app.index("    if (morta) {", inicio)
trecho = app[inicio:fim]
teste = ("""#include <assert.h>
#include <stddef.h>
typedef struct { const char *url; int tsContinuo, mp4; } Stream;
static Stream fonte = { "https://host/live.ts", 1, 0 };
static int canalFonteIdx, canalMemorizado, canalViaProxy, chamadas, proxy = 1;
static const Stream *stream_item(int i) { (void)i; return &fonte; }
static int video_pronto(void) { return 1; }
static int proxyts_disponivel(void) { return proxy; }
static int proxyts_candidata(const char *url, int mp4) { (void)url; return !mp4; }
static int player_modo_canal_usado(void) { return 0; }
static void rotahost_funcionou(const char *url, int viaProxy, int modo) {
  (void)url; (void)viaProxy; (void)modo; chamadas++;
}
static void atualizar(void) {
""" + trecho + """
}
int main(void) {
  assert(proxyts_disponivel());
  atualizar(); assert(!chamadas);
  fonte.tsContinuo = 0; canalMemorizado = 0;
  atualizar(); assert(chamadas == 1);
  fonte.mp4 = 1; canalMemorizado = 0;
  atualizar(); assert(chamadas == 1);
  return 0;
}
""")
rodar(teste, "-DNV_ANDROID")
rodar(teste)

# 4. Com o pendrive pronto, o canal comeca sem janela gravada. Isso nao e falta
# de pendrive: o aviso so entra se a gravacao existia e parou.
player = ler("player.c")
teste = ("""#include <assert.h>
typedef unsigned Uint32;
#include "usbsonda.h"
static int canal = 1, janela, tocando = 1, avTsUsado, avTsGravou, avTsUsbEstado = USB_TS_PRONTO, avTsAtrasoS, avisos;
static double avLat0, avAtraso; static Uint32 avPausaDesde;
static int ehCanal(void) { return canal; }
static void avCanalSincronizar(void) {}
static double video_duracao(void) { return 0; }
static double video_pos(void) { return 0; }
static int avTsLocal(void) { return janela > 0; }
static int avPodePausar(void) { return avTsLocal(); }
static void avRecuperarSemUsb(int i) { (void)i; avisos++; avTsUsado = 0; avTsUsbEstado = USB_TS_SEM_DISCO; }
""" + funcao(player, "static void avRelogioAoVivo(Uint32 agora) {") + """
int main(void) {
  for (int i = 0; i < 100; i++) avRelogioAoVivo(i);
  assert(!avisos && avTsUsbEstado == USB_TS_PRONTO);   // ainda abrindo
  janela = 6; avRelogioAoVivo(100); assert(!avisos);
  janela = 0; avRelogioAoVivo(101); avRelogioAoVivo(102); assert(avisos == 1);   // arrancado
  avTsUsbEstado = USB_TS_PRONTO; avTsGravou = 0; avTsUsado = 1;
  avRelogioAoVivo(103); assert(avisos == 2);
  return 0;
}
""")
rodar(teste, "-I" + str(ROOT / "src"))

print("pausa_ao_vivo_android: passed")
