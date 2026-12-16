#!/usr/bin/env python3
"""#745: a troca de velocidade aceita no TPK reescolhe a faixa de audio atual."""
from pathlib import Path
import sys

src = Path('tizen-tpk/Video.cs').read_text(encoding='utf-8')
start = src.index('        void Velocidade(int centesimos)')
end = src.index('        // Lista de faixas para o C', start)
m = src[start:end]

required = [
    'p.SetPlaybackRate(v)',
    'NvVid.Evento(EV_VELOCIDADE, centesimos, 1)',
    'if (centesimos != 100 && p != null && f != null)',
    'await Task.Delay(350)',
    'int ger = Interlocked.Increment(ref velAudioGer)',
    'ger != Volatile.Read(ref velAudioGer)',
    'playerSessao != minha',
    'int sel = p.AudioTrackInfo.Selected',
    'p.AudioTrackInfo.Selected = sel',
]
missing = [x for x in required if x not in m]
if missing:
    print('trechos ausentes:', missing)
    sys.exit(1)

rate = m.index('p.SetPlaybackRate(v)')
delay = m.index('await Task.Delay(350)')
reselect = m.index('p.AudioTrackInfo.Selected = sel')
guard = m.index('playerSessao != minha')
if not (rate < delay < guard < reselect):
    print('ordem errada: taxa, espera, guarda de sessao e reescolha')
    sys.exit(1)

# A reescolha nao pode ficar fora do ramo de velocidade diferente de 1x, nem
# depender de um indice fixo/idioma: ela repete a faixa atual lida no momento.
branch = m.index('if (centesimos != 100')
if not (branch < delay < reselect):
    print('reescolha fora do ramo de velocidade != 1x')
    sys.exit(1)
if 'Selected = 0' in m or 'Selected = 1' in m:
    print('reescolha com indice fixo')
    sys.exit(1)

# Modelo do contrato: somente taxas != 1x disparam a reescolha; a sessao ou o
# player trocado invalida a escrita atrasada; a faixa reescrita e a mesma lida.
def modelo(rate_cent, mesma_sessao=True, mesmo_player=True, selecionado=2):
    escritas = []
    if rate_cent == 100:
        return escritas
    if not (mesma_sessao and mesmo_player):
        return escritas
    atual = selecionado
    escritas.append(('select-audio', atual))
    return escritas

casos = [
    (125, True, True, [('select-audio', 2)]),
    (200, True, True, [('select-audio', 2)]),
    (100, True, True, []),
    (150, False, True, []),
    (150, True, False, []),
]
for rate_cent, sessao_ok, player_ok, esperado in casos:
    got = modelo(rate_cent, sessao_ok, player_ok)
    if got != esperado:
        print('modelo falhou', rate_cent, sessao_ok, player_ok, got, esperado)
        sys.exit(1)

print('tpk_velocidade_audio: PASS (taxa !=1x agenda reescolha da mesma faixa, com guarda de sessao/player)')
