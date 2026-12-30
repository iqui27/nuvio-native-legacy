#!/usr/bin/env python3
"""Recalcula a classificação do gesto com os CSV locais e a biblioteca padrão."""
from pathlib import Path
from statistics import median
from collections import Counter, defaultdict
import csv, hashlib, json
p=Path(__file__).resolve().parent
def load(f):
    with (p/f).open(encoding='utf8',newline='') as h:
        return list(csv.DictReader(h))
def n(r,k):
    return None if not r[k] else float(r[k])
def gap(series,k):
    first=next((e for e in series if e['direcao']=='descer'),None)
    last=next((e for e in series if e['direcao']=='soltar'),None)
    if not first or not last or first[k]=='' or last[k]=='':return None
    return float(last[k])-float(first[k])
def equal(a,b):
    assert a is None and b is None or (a is not None and b is not None and abs(a-b)<.0011),(a,b)
plan=(p/'plan-delay.json').read_bytes()
assert hashlib.sha256(plan).hexdigest()=='870498ef0d84841cd4ab1c91ae75bac2d42106f3aaa1c47f4cf3b5e2e4743c8d'
plan=json.loads(plan)
data=load('tizen-controle.csv')
events=load('tizen-controle-eventos.csv')
assert [r['id'] for r in data]==[s['id'] for s in plan] and len(data)==12
assert Counter((s['scenario'],s['ms'],s['delay']) for s in plan)=={('E',86,0):3,('E',86,950):3,('E',1100,0):3,('E',1100,950):3}
by_id=defaultdict(list)
by_wire=defaultdict(list)
for e in load('tizen-controle-injetor.csv'):by_wire[e['id']].append(e)
assert not set(by_wire)-{r['id'] for r in data}
for e in events:by_id[e['id']].append(e)
assert not set(by_id)-{r['id'] for r in data}
for r,s in zip(data,plan):
    assert int(r['programado_ms'])==s['ms'] and r['esperado']==s['expected']
    assert int(r['order'])==s['order'] and int(r['block'])==s['block'] and r['scenario']==s['scenario']
    assert int(r['atraso_programado_ms'])==s['delay']
    source=by_wire[r['id']]
    assert len(source)==int(r['injetor_descer'])+int(r['injetor_soltar'])
    if r['injetor_ms']:
        equal(gap(source,'tempo_us')/1000,float(r['injetor_ms']))
        assert int(r['injetor_diverge'])==int((float(r['injetor_ms'])>=700)!=(s['ms']>=700))
    if r['tela']=='Fontes': assert r['cabecalho_fontes_igual']==r['cartao_fontes_igual']=='1'
    if r['tela']=='vídeo': assert int(r['max_pontos_video'])>=31
    rows=by_id[r['id']]
    assert int(r['registros'])==len(rows)
    if r['completo']=='1':
        assert [int(x['ordem']) for x in rows]==list(range(len(rows)))
    if r['estado']!='ok':continue
    by=defaultdict(list)
    for row in rows:by[row['etapa']].append(row)
    assert len(by['ramo'])==len(by['pedido'])==len(by['duracao'])==1
    assert r['obtido']==by['pedido'][0]['acao']==by['ramo'][0]['acao']
    assert r['limiar_ms']=='700'
    assert r['obtido']==('Fontes' if int(by['duracao'][0]['ok_ms'])>=700 else 'Play')
    equal(float(r['duracao_ms']),float(by['duracao'][0]['ok_ms']))
    if r['nui_ms']:equal(gap(by['callback'],'nui_ms'),float(r['nui_ms']))
    if r['callback_ms']:equal(gap(by['callback'],'callback_us')/1000,float(r['callback_ms']))
    if r['evento_sdl_ms']:equal(gap(by['sdl_poll'],'evento_sdl_ms'),float(r['evento_sdl_ms']))
    for stage,k in [('sdl_poll','retirada_ms'),('app_evento','app_ms'),('ficha','ficha_ms')]:
        equal(gap(by[stage],'tick_ms'),n(r,k))
    assert int(r['app_ate_ficha_soltar_ms'])-int(r['app_ate_ficha_descer_ms'])==int(r['ficha_ms'])-int(r['app_ms'])
    assert int(r['retirada_ate_app_soltar_ms'])-int(r['retirada_ate_app_descer_ms'])==int(r['app_ms'])-int(r['retirada_ms'])
    if r['delta_fila_ms'] and r['delta_sdl_retirada_ms']:
        equal(n(r,'delta_fila_ms'),n(r,'delta_sdl_retirada_ms'))
    assert int(r['repeat_sdl'])==sum(int(x['repeticao']) for x in by['sdl_poll'])
    assert int(r['down_nui'])==sum(x['direcao']=='descer' for x in by['callback'])
    assert int(r['down_sdl'])==sum(x['direcao']=='descer' for x in by['sdl_poll'])
    assert int(r['armou'])==len(by['armou'])
print('Tentativas',len(data),'eventos',len(events),'completas',sum(r['estado']=='ok' for r in data))
print('Desfechos por prioridade, gesto e resultado')
for group,count in sorted(Counter((x['scenario'],int(x['programado_ms']),x['obtido']) for x in data).items()):
    print(*group,count)
print('Classificação hipotética de duração de pelo menos 700 ms por relógio')
for ms in (86,1100):
    candidates=[r for r in data if int(r['programado_ms'])==ms and r['estado']=='ok']
    print('Programado',ms,'ms')
    for key in ('injetor_ms','nui_ms','callback_ms','evento_sdl_ms','retirada_ms','app_ms','ficha_ms','duracao_ms'):
        values=[n(r,key) for r in candidates if r[key]]
        if values:
            print(key,'n',len(values),'mín, mediana, máx',min(values),median(values),max(values),
                  'divergências',sum((x>=700)!=(ms>=700) for x in values))
        else:print(key,'indisponível')
print('Divergências ou incompletas',[r['id'] for r in data if r['classificacao']!='conforme'])

for ms in (86,1100):
    timing=('injetor_ms','nui_ms','callback_ms','evento_sdl_ms','retirada_ms','app_ms','ficha_ms','duracao_ms')
    valid=[r for r in data if r['estado']=='ok' and int(r['programado_ms'])==ms and all(r[k] for k in timing)]
    print('Duração média no mesmo conjunto de',len(valid),'tentativas programadas para',ms,'ms')
    if not valid:continue
    for k in timing:
        print(k,round(sum(float(r[k]) for r in valid)/len(valid),3))
    nearly_zero=[r for r in valid if float(r['duracao_ms'])<=1]
    print('Pressão de no máximo 1 ms na ficha',len(nearly_zero))
    print('Primeira marca de até 1 ms',Counter(next(k for k in timing if n(r,k)<=1) for r in nearly_zero))
    print('Cruzaram o limiar no injetor',[r['id'] for r in valid if r['injetor_diverge']=='1'])
    print('Algum relógio divergiu do programado',[r['id'] for r in valid if r['primeira_divergencia']!='nenhuma'])

print('Cruzamento dos relógios com o pedido real da ficha')
for target in ('programado_ms','injetor_ms'):
    both=[r for r in data if r['estado']=='ok' and all(r[k] for k in ('nui_ms','evento_sdl_ms','duracao_ms',target))]
    truth=lambda r: ('Fontes' if n(r,target)>=700 else 'Play')
    print('Referência',target,'comparáveis',len(both),'erros atuais',[r['id'] for r in both if r['obtido']!=truth(r)])
    for clock in ['nui_ms','evento_sdl_ms','callback_ms','retirada_ms','app_ms']:
        alternate=lambda r: ('Fontes' if n(r,clock)>=700 else 'Play')
        corrected=[r['id'] for r in both if r['obtido']!=truth(r) and alternate(r)==truth(r)]
        regressed=[r['id'] for r in both if r['obtido']==truth(r) and alternate(r)!=truth(r)]
        remaining=[r['id'] for r in both if r['obtido']!=truth(r) and alternate(r)!=truth(r)]
        print(clock,'corrigidos',corrected,'novos erros',regressed,'permanecem errados',remaining)

print('Decisão sombra com retorno à regra da ficha quando as marcas são inválidas')
sample=[r for r in data if r['estado']=='ok' and r['injetor_ms'] and r['sombra_acao']]
for r in sample:
    truth='Fontes' if float(r['injetor_ms'])>=700 else 'Play'
    equivalent=float(r['evento_sdl_ms']) if r['sombra_fallback']=='não' else float(r['duracao_ms'])
    equal(equivalent,float(r['sombra_ms']))
    assert r['sombra_acao']==('Fontes' if equivalent>=700 else 'Play')
    assert int(r['sombra_corrigiu'])==int(r['obtido']!=truth and r['sombra_acao']==truth)
    assert int(r['sombra_piorou'])==int(r['obtido']==truth and r['sombra_acao']!=truth)
    if r['sombra_origem']=='laboratório':
        ev=by_id[r['id']]
        m,=[x for x in ev if x['etapa']=='sombra']
        assert int(m['ok_ms'])==int(r['sombra_ms']) and m['acao']==r['sombra_acao']
        start,=[x for x in ev if x['etapa']=='início_pausa']
        finish,=[x for x in ev if x['etapa']=='fim_pausa']
        assert int(start['ok_ms'])==int(r['atraso_programado_ms'])
        equal((int(finish['tempo_us'])-int(start['tempo_us']))/1000,float(r['atraso_observado_ms']))
        before,=[x for x in ev if x['etapa']=='depois_push' and x['direcao']=='soltar']
        if r['atraso_programado_ms']=='950':
            stage='antes' if int(before['tempo_us'])<int(start['tempo_us']) else 'durante' if int(before['tempo_us'])<=int(finish['tempo_us']) else 'depois'
            assert r['soltura_relativa_a_pausa']==stage
print('Comparáveis',len(sample),'origem',Counter(r['sombra_origem'] for r in sample))
print('Sombra corrigiria',[r['id'] for r in sample if r['sombra_corrigiu']=='1'])
print('Sombra introduziria erro',[r['id'] for r in sample if r['sombra_piorou']=='1'])
print('Retorno à regra original',Counter(r['sombra_fallback'] for r in sample))

print('Contagens por pausa, gesto, decisão observada e decisão sombra')
print(Counter((r['atraso_programado_ms'],r['programado_ms'],r['obtido'],r['sombra_acao']) for r in data))
