"""Review regressions at the application/UI boundaries (also runnable on HEAD)."""
import subprocess
import sys
from pathlib import Path


def source(path):
    if '--head' in sys.argv:
        return subprocess.check_output(['git', 'show', f'HEAD:{path}'], text=True)
    return Path(path).read_text()


ui = source('src/juntosui.c')
app = source('src/app.c')
player = source('src/player.c')
sala = source('src/juntosui_sala.inc')
chat = source('src/juntosui_player.inc')


def function(text, signature):
    start = text.index(signature)
    return text[start:text.index('\n}', start)]


entry = function(ui, 'void juntosui_abrir_folha(')
opening = function(ui, 'static void abrirSalaDaFolha(')
settings = function(sala, 'static void f10s_executar_ajustes_ok(')
confirm = function(sala, 'static void f10s_executar_pergunta_ok(')
stay = function(sala, 'static void f10s_fechar_pergunta_ficar(')
event = function(sala, 'int f10_sala_evento(')
qr_back = event.rpartition('if (ctx->camada == F10_CAM_SALA && ctx->mostrarConvite) {')[2].partition('} else if')[0]
join_code = settings.partition('case F10_ACT_ENTRAR_CODIGO:')[2].partition('break;')[0]
sources = function(sala, 'void f10_sala_retorno_fontes(')
bubbles = function(chat, 'static void f10p_chat_desenhar(')
checks = {
    'P1: lobby preloads the selected episode with playback paused':
        'abrirSalaDaFolha();' in entry and
        'juntos_preparar(ci->imdb, folhaT, folhaE,' in opening and
        'juntosui_sala_abriu();' in opening and
        'f10_sala_abrir(&f10,' in function(ui, 'void juntosui_sala_abriu(') and
        'juntos_precarregando()) player_juntos_pausar(1)' in player,
    'P1: Join with code requires confirmation before switching rooms':
        'F10_ACT_ENTRAR_CODIGO,' in function(sala, 'static int f10s_ajustes_build_items(') and
        'f10s_abrir_trocar_sala(ctx, agoraMs);' in join_code and
        'ctx->focoPergunta = 0;' in function(sala, 'static void f10s_abrir_trocar_sala(') and
        'ctx->camada = F10_CAM_CODIGO;' in confirm and
        'ctx->camada = F10_CAM_AJUSTES;' in stay,
    'P1: browsing releases player input and presentation, Back restores lobby':
        'return aberto && !juntosui_escolhendo_filme();' in player and
        'if (!player_visivel()) return;' in function(player, 'void player_desenhar(') and
        'if (player_visivel()) { player_evento(e); return; }' in app and
        '(!player_visivel() || player_janela_animando' in app and
        'juntosui_voltar_filme()' in app and
        'if (juntosui_pediu_escolher_filme()) {\n    juntos_trocar_titulo();\n    detail_fechar_seco();\n    trocarTela(TELA_BUSCA);' in app,
    'P2: QR Back closes only QR; Sources and exit restore invoking focus':
        'if (ehBack)' in qr_back and 'ctx->mostrarConvite = 0;' in qr_back and
        'f10_surf_close(&ctx->surfConvite,' in qr_back and 'juntos_sair()' not in qr_back and
        'f10s_abrir_fontes(ctx, agoraMs, 1);' in sala and
        'f10_focus_capture(&ctx->focoSala,' in sources and
        'ctx->focoSala.action_id = F10_ACT_ESCOLHER_FONTE;' in sources and
        'ctx->camada = ctx->lobbyAberto ? F10_CAM_SALA : F10_CAM_NADA;' in stay,
    'P12: one island, right-aligned chat with a shadow and M7 tray motion':
        'desenharRostos' not in ui + chat and 'int juntosui_ilha_resumo(' in ui and
        'gfx_vidro_painel' not in bubbles and 'f10p_chat_sombra(sombra)' in bubbles and
        '1872.0f' in bubbles and 'f10_m7_base_y(trayG, ctx->reduzido)' in chat,
    'P2: Play compares full room movie/episode identity':
        'strcmp(salaJ->sala.ep, alvoJ)' in app and
        'idDoAlvo(tituloJ, alvoJ, sizeof alvoJ);' in app,
}
for name, passed in checks.items():
    print(('PASS: ' if passed else 'FAIL: ') + name)
assert all(checks.values()), 'Watch Together review regression'
