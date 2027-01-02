# app_busca_na_frente (src/app.c) contra cada camada que toma as teclas da Busca.
# Extrai a funcao de producao e a compila com dubles; chamado por leitor_busca.sh.
import pathlib, re, sys

app = pathlib.Path('src/app.c').read_text()

def function(name):
    match = re.search(r'^(?:static )?(?:int|void) ' + name + r'\([^)]*\) \{.*?\n\}', app, re.S | re.M)
    assert match, name
    return match[0]

# Cada uma destas, sozinha, tem de esconder a barra.
camadas = [
    'player_visivel',  # mini-player restaurado pela Azul: tela segue TELA_BUSCA
    'detail_aberto', 'relogioCamadaAberta', 'ctx_aberto', 'menu_aberto', 'spainel_aberto',
    'vertudo_aberta', 'central_aberta', 'senseui_aberto', 'ilha_modal_aberto', 'celb_aberto',
    'registro_envio_aberto', 'estatvivo_aberto', 'avisos_aberto', 'texto_sistema_aberto',
    'faixas_aberta', 'episodios_aberto', 'stream_folha_aberta', 'guia_overlay_aberta',
    'canallista_atalhos_aberto',
    'musicaui_visivel', 'conquistas_aviso_aberto', 'salaui_aberta', 'rewatchui_aberta',
    'farolgostoui_aberto', 'farolcompara_aberto', 'travaui_aberta', 'travaui_transicao_ativa',
    'juntosui_aberta', 'juntosui_cobre_tela', 'glem_cartao_aberto', 'pecatv_aberto',
    'aioui_aberto', 'sensecard_aberta', 'sensepag_aberta', 'addonguia_aberto',
    'srvsetup_aberto', 'recomenda_aberta', 'recenviar_aberto', 'pessoas_aberto',
    'sintro_aberto', 'pipintro_aberto', 'novidades_aberto', 'novidades11_aberto',
    'novidades12_aberto', 'novidades13_aberto', 'novidades131_aberto', 'novidades132_aberto',
    'novidades133_aberto', 'novidades134_aberto', 'novidades139_aberto', 'novidades142_aberto',
    'novidades148_aberto', 'novidades170_aberto', 'novidades180_aberto', 'novidades1312_aberto',
    'telemetria_aberto', 'recintro_aberto', 'atualizacao_aberta', 'agendaviso_aberto',
]

frente = function('app_busca_na_frente')
central = function('app_central_pode')

# Guarda contra camada nova: todo *_aberto/_aberta/_visivel que app_evento consulta
# antes de entregar a tecla a tela precisa estar numa das duas funcoes.
cadeia = function('app_evento')
cadeia = re.sub(r'//[^\n]*', '', cadeia[:cadeia.index('switch (tela) {')])
# player_aberto: quem decide o destino da tecla e player_visivel.
fora = set(re.findall(r'\b(\w+_(?:aberto|aberta|visivel))\(\)', cadeia)) - {'player_aberto'}
fora -= set(re.findall(r'\b(\w+)\(\)', frente + central))
if fora:
    sys.exit('FAIL: camadas de app_evento fora de app_busca_na_frente: ' + ', '.join(sorted(fora)))

nomes = set(re.findall(r'\b(\w+)\(\)', frente)) - {'app_busca_na_frente'}
nomes |= set(camadas) | {'app_central_pode'}
code = '#include <assert.h>\n#include <stdio.h>\n'
code += 'enum { TELA_HOME, TELA_BUSCA }; static int tela = TELA_BUSCA;\n'
code += 'static struct { int ativo; } relogioFoco;\n'
for nome in sorted(nomes):
    code += f'static int v_{nome}; static int {nome}(void) {{ return v_{nome}; }}\n'
code += frente + '\nint main(void) { int falhas = 0;\n'
code += 'v_app_central_pode = 1; assert(app_busca_na_frente());\n'
code += 'v_app_central_pode = 0; assert(!app_busca_na_frente()); v_app_central_pode = 1;\n'
code += 'tela = TELA_HOME; assert(!app_busca_na_frente()); tela = TELA_BUSCA;\n'
code += 'relogioFoco.ativo = 1; assert(!app_busca_na_frente()); relogioFoco.ativo = 0;\n'
for nome in camadas:
    code += f'''v_{nome} = 1;
  if (app_busca_na_frente()) {{ puts("FAIL: {nome} deixa a barra exposta"); falhas++; }}
  v_{nome} = 0;\n'''
# Lembrete adiado nao toma o controle: a barra continua.
code += '''v_glem_cartao_aberto = 1; v_appLembreteAdiado = 1;
  if (!app_busca_na_frente()) { puts("FAIL: lembrete adiado esconde a barra"); falhas++; }
  v_glem_cartao_aberto = v_appLembreteAdiado = 0;
  if (falhas) return 1;
  puts("PASS: a barra da Busca some sob toda camada que toma as teclas"); return 0; }
'''
if 'appLembreteAdiado' not in nomes:
    code = code.replace('enum {', 'static int v_appLembreteAdiado;\nenum {', 1)
pathlib.Path(sys.argv[1]).write_text(code)
