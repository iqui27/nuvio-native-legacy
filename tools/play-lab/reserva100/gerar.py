"""Apenas para a cópia privada de laboratório após procedencia.patch e espera.patch."""
from pathlib import Path

lab = Path(__file__).resolve().parent
base = Path.cwd()
assert str(base) == "/lab/kbase" and str(lab).startswith("/lab/kbase/tools/play-lab/")
ref = base / "tools/play-lab/retomada-qualidade/temporaria"


def trocar(texto, antes, depois):
    if texto.count(antes) != 1:
        raise ValueError("Trecho ausente ou ambíguo")
    return texto.replace(antes, depois)


app = (base / "src/app.c").read_text()
app = trocar(app, '#include "espera.inc"', '#include "janela.inc"')
app = trocar(app, "if (!rv150.semSonda) fontevolta_conferir_fonte(&s);", "lab_conferir_reserva(&s);")
app = trocar(app, "  if (!motivo) return;\n  printf(\"[voltafonte]",
             "  if (!motivo) return;\n  rv100.recuou = rv_micros();\n  printf(\"[voltafonte]")
(lab / "app.c").write_text(app)
r = (ref / "roteador.c").read_text()
r = trocar(r, "int lab_perfil(void) { return 1; }", "static int perfilLab = 1;\nint lab_perfil(void) { return perfilLab; }")
r = trocar(r, '  strcpy(s->provedor, "Laboratorio");', '''  strcpy(s->provedor, alternativa && eh("provedor") ? "Outro" : "Laboratorio");
  s->addonIdentidade = alternativa && eh("outro_id") ? 72 : 71;
  strcpy(s->addonChave, alternativa && eh("outra_chave") ? "outra-fixture" : "grupo-fixture");
  if (alternativa && eh("sem_id")) s->addonIdentidade = 0;
  s->arquivoReal = 1;
  strcpy(s->container, "mp4");
  strcpy(s->legendaIdiomas, alternativa && eh("legenda") ? "en" : "pt");
  if (alternativa && eh("cabecalhos")) strcpy(s->cabecalhos, "X-Test: fixture");''')
r = trocar(r, "  stream_definir_lista(fontes, qtd);",
            '''  if (!strcmp(caso, "velha_lista")) stream_definir_lista_idade(fontes, qtd, 40000);
  else stream_definir_lista(fontes, qtd);''')
r = trocar(r, 'static int perfilLab = 1;', 'static int perfilLab = 1, aberturasLab;')
r = trocar(r, '  assert(!i && !url);', '  assert(!i && !url && ++aberturasLab == 1);')
(lab / "roteador.c").write_text(r)
