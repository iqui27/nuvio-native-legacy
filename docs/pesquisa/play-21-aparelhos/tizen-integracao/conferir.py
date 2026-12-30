#!/usr/bin/env python3
"""Reconstrói os intervalos com dados relativos. Não acessa o emulador."""
from pathlib import Path
from collections import defaultdict,Counter
from statistics import median
import csv,hashlib,json,itertools
root=Path(__file__).resolve().parent
def rows(p):
    with (root/p).open(encoding='utf8',newline='') as f:return list(csv.DictReader(f))
def by_id(data):
    out=defaultdict(list)
    for d in data:out[d['id']].append(d)
    return out
def val(row,k):
    return None if row.get(k) in (None,'') else float(row[k])
def timepair(t,lo,hi):
    return {t+'_min_ms':round(lo,3) if lo is not None else None,
            t+'_ms':round(.5*(lo+hi),4) if lo is not None else None,
            t+'_max_ms':round(hi,3) if hi is not None else None}
def bounds(sync,t):
    if t is None:return None
    pre=[e for e in sync if int(e['g1_us'])<=t]
    post=[e for e in sync if int(e['g0_us'])>=t]
    if not pre or not post:return None
    prev=max(pre,key=lambda e:int(e['g1_us']))
    nxt=min(post,key=lambda e:int(e['g0_us']))
    if t-int(prev['g1_us'])>2000000 or int(nxt['g0_us'])-t>2000000:return None
    rng=[]
    for e in (prev,nxt):
        g0,g1,h0,h1=[int(e[k]) for k in ['g0_us','g1_us','h0_us','h1_us']]
        if not 0<=g1-g0<=500000 or h1<h0 or h1-g1>h0-g0:return None
        rng.append((h1-g1,h0-g0))
    return (t+min(v[0] for v in rng)-1000)/1000,(t+max(v[1] for v in rng)+1000)/1000
def calc(spec,ok,marks,sync,captures,motion):
    late=spec['scenario']=='L'
    wanted=2 if late else 1
    d={k:spec[k] for k in ['id','order','block','pair','scenario','sequence','arm']}
    def find(kind,a=None):
        return [m for m in marks if m['evento']==kind and (a is None or int(m['a'])==a)]
    def first(kind,a=None):
        v=find(kind,a)
        return v[0] if v else {}
    def get(kind,k='a',a=None):
        v=first(kind,a).get(k)
        return int(v) if v not in (None,'') else None
    def t(kind,a=None):return get(kind,'tempo_us',a)
    def elapsed(start,end):
        if start is not None and end is not None:return round((end-start)/1000,3)
    def unique(kind,k='a'):
        s={m.get(k) for m in find(kind)}
        return int(next(iter(s))) if len(s)==1 else None
    principal=[s for s in captures if s['serie']=='busca']
    positive=[s for s in principal if int(s['pontos'])>=31]
    lo=hi=None
    if positive:
        assert len(positive)==1 and positive[0]==principal[-1]
        prev=principal[-2] if len(principal)>1 else next(s for s in captures if s['serie']=='ficha')
        lo=val(prev,'inicio_ms');hi=val(positive[0],'fim_ms')
        assert lo<hi
    extra=[s for s in captures if s['serie']=='movimento']
    width,height=unique('size'),unique('size','b')
    video=first('codec',2).get('codec','')
    audio=first('codec',3).get('codec','')
    selected,served=unique('chosen'),unique('media_source')
    source=selected==served==wanted and unique('chosen','b')==unique('media_source','b')==2160
    rate=unique('rate')
    fmt=width==3840 and height==2160 and rate==24 and video=='h264' and audio=='2|aac' and all(m.get('codec')==('h264' if int(m['a'])==2 else '2|aac') for m in find('codec'))
    out1080=bool(captures) and all(int(s['largura'])==1920 and int(s['altura'])==1080 for s in captures)
    moving=len(extra)==2 and all(int(s['pontos'])>=31 for s in extra) and all((val(motion,k) or 0)>0 for k in ('faixa_pixels','contador_pixels'))
    valid=ok['estado']=='ok' and ok['obtido']=='Play' and ok['injetor_classificacao']=='curto' and int(ok['injetor_descer'])==int(ok['injetor_soltar'])==1 and not int(ok['repeat_sdl'])
    settings=(get('profile')==spec['mode'] and get('profile','b')==1 and get('ranks')==int(late) and get('ranks','b')==int(not late) and
              get('settings')==get('settings','b')==0 and get('policy')==1 and get('policy','b')==5000)
    wait=elapsed(t('pedido'),t('offer',2))
    pre=elapsed(t('published',1),t('pedido'))
    profile_met=(pre is not None and pre>=0 and (not late or wait is not None and wait>=3999))
    checks={'gesto':valid,'imagem':bool(positive),'movimento':moving,'fonte':source,
            'formato':fmt,'saida_1080p':out1080,'configuracao':settings}
    d.update(acao=ok['obtido'],tela=ok['tela'],injetor_ms=val(ok,'injetor_ms'),nui_ms=val(ok,'nui_ms'),
             evento_sdl_ms=val(ok,'evento_sdl_ms'),antes_ms=val(ok,'antes_ms'),duracao_ms=val(ok,'duracao_ms'),
             fonte_esperada=wanted,busca_parcial=get('decision'),itens_decisao=get('decision','b'),pedido_decisao_ms=elapsed(t('pedido'),t('decision')),decisao_escolha_ms=elapsed(t('decision'),t('chosen')),escolha_publicacao_2_ms=elapsed(t('chosen'),t('published',2)),publicada_1_antes_ms=pre,espera_oferta_2_ms=wait,perfil_observado=int(profile_met),escolhida=selected,servida=served,largura=width,altura=height,fps=rate,
             video=video,audio=audio,faixa_pixels=motion.get('faixa_pixels'),contador_pixels=motion.get('contador_pixels'),
             capturas=len(principal),sincronizacoes=len(sync),motivo=','.join(k for k,v in checks.items() if not v) or 'ok',
             principal=int(all(checks.values())),**{k+'_ok':int(v) for k,v in checks.items()})
    d.update(timepair('ok_imagem',lo,hi))
    gestos={'pedido':t('pedido'),'play':t('play'),'oferta':t('offer',wanted),'publicacao':t('published',wanted),
             'escolha':t('chosen'),'prepare':t('prepare'),'prepared':t('prepared'),
             'start':t('start'),'started':t('started'),'relogio':t('firstclock')}
    for key,stamp in gestos.items():
        interval=bounds(sync,stamp)
        a,b=interval if interval else (None,None)
        d.update(timepair('ok_'+key,a,b))
        if key in ('prepare','prepared','started','relogio'):
            d.update(timepair(key+'_imagem',lo-b if a is not None and lo is not None else None,hi-a if a is not None and hi is not None else None))
    for a,b in [('pedido','play'),('pedido','oferta'),('pedido','escolha'),('play','oferta'),('play','escolha'),('oferta','escolha'),('escolha','prepare'),
                ('prepare','prepared'),('prepared','start'),('start','started'),('started','relogio')]:
        d[a+'_'+b+'_ms']=elapsed(gestos[a],gestos[b])
    return d
def check_gesture(prefix,plan):
    oks=rows(prefix+'-ok.csv')
    assert [e['id'] for e in oks]==[s['id'] for s in plan]
    ev=by_id(rows(prefix+'-eventos.csv'));inject=by_id(rows(prefix+'-injetor.csv'))
    keys={s['id'] for s in plan}
    assert not (set(ev)|set(inject))-keys
    def single(v,stage,side=None):
        result=[k for k in v if k['etapa']==stage and (not side or side==k['direcao'])]
        assert len(result)==1,(stage,side,len(result))
        return result[0]
    for s,o in zip(plan,oks):
        tag=o['id']; events=ev[tag]
        assert int(o['order'])==s['order'] and int(o['block'])==s['block'] and o['arm']==s.get('arm','I')
        assert int(o['programado_ms'])==s['ms'] and int(o['atraso_programado_ms'])==s.get('delay',0)
        assert o['esperado']==s['expected'] and o['emitido']=='1'
        down=[e for e in inject[tag] if e['direcao']=='descer']
        up=[e for e in inject[tag] if e['direcao']=='soltar']
        assert int(o['injetor_descer'])==len(down) and int(o['injetor_soltar'])==len(up)
        if up:
            assert down and int(down[0]['tempo_us'])==0
            assert int(up[0]['tempo_us'])==round(float(o['injetor_ms'])*1000)
            assert o['injetor_classificacao']==('longo' if val(o,'injetor_ms')>=700 else 'curto')
        else:assert o['injetor_classificacao']=='indisponível'
        assert int(o['registros'])==len(events)
        if o['estado']!='ok':continue
        assert o['completo']=='1' and o['limiar_ms']=='700'
        dt=single(events,'duracao')
        assert dt['ok_ms']==o['duracao_ms'] and dt['antes_ms']==o['antes_ms']
        assert single(events,'ramo')['acao']==single(events,'pedido')['acao']==o['obtido']
        assert o['obtido']==('Fontes' if val(o,'duracao_ms')>=700 else 'Play')
        assert o['antes_acao']==('Fontes' if val(o,'antes_ms')>=700 else 'Play')
        if up:
            target='Fontes' if val(o,'injetor_ms')>=700 else 'Play'
            assert int(o['corrigiu'])==int(o['antes_acao']!=target and o['obtido']==target)
            assert int(o['piorou'])==int(o['antes_acao']==target and o['obtido']!=target)
        if o['arm']=='R':assert o['antes_ms']==o['duracao_ms']
        if o['tela']=='vídeo':assert int(o['max_pontos_video'])>=31
        if o['tela']=='Fontes':assert o['cabecalho_fontes_igual']==o['cartao_fontes_igual']=='1'
        begin=single(events,'início_pausa');end=single(events,'fim_pausa')
        assert int(begin['ok_ms'])==s.get('delay',0)
        assert int(end['tempo_us'])-int(begin['tempo_us'])==round(float(o['atraso_observado_ms'])*1000)
        if o['atraso_programado_ms']=='950':
            wire=int(single(events,'depois_push','soltar')['tempo_us'])
            stage='antes' if wire<int(begin['tempo_us']) else 'durante' if wire<=int(end['tempo_us']) else 'depois'
            assert o['soltura_relativa_a_pausa']==stage
        if o['down_sdl']==o['up_sdl']=='1':
            key_down=single(events,'sdl_poll','descer');key_up=single(events,'sdl_poll','soltar')
            for k,v in [('evento_sdl_ms','evento_sdl_ms'),('retirada_ms','tick_ms')]:
                if key_up[v] and key_down[v]:assert int(key_up[v])-int(key_down[v])==int(o[k])
    return oks
def plan(name,digest):
    b=(root/name).read_bytes()
    assert hashlib.sha256(b).hexdigest()==digest
    return json.loads(b)
def verify_pairs():
    specs=plan('plano-pares.json','6305b2773d138d3d6fc95259663d293ade9efb677614dcf979cf5459fe102ab7')
    assert len(specs)==32 and len({s['id'] for s in specs})==32
    assert Counter((s['scenario'],s['sequence'],s['arm']) for s in specs)=={(c,q,a):4 for c in 'EL' for q in ('RI','IR') for a in 'RI'}
    assert all(s['order']==i+1 and s['ms']==86 for i,s in enumerate(specs))
    for a,b in zip(specs[::2],specs[1::2]):
        assert a['pair']==b['pair'] and a['arm']+b['arm']==a['sequence']==b['sequence']
    oks=check_gesture('tizen-pares',specs)
    data=rows('tizen-pares.csv')
    assert [d['id'] for d in data]==[s['id'] for s in specs]
    marks,sync,capture,move=(by_id(rows('tizen-pares-'+key+'.csv')) for key in ('marcos','sync','capturas','movimento'))
    for table in (marks,sync,capture,move):assert not set(table)-{s['id'] for s in specs}
    for s,o,row in zip(specs,oks,data):
        tag=s['id']
        assert len(move[tag])==1 and capture[tag][0]['serie']=='ficha'
        assert int(capture[tag][0]['pontos'])<31 and val(capture[tag][0],'fim_ms')<=0
        assert all(val(t,'inicio_ms')<=val(t,'fim_ms') for t in capture[tag])
        assert all(val(a,'fim_ms')<=val(b,'inicio_ms') for a,b in zip(capture[tag],capture[tag][1:]))
        rebuilt=calc(s,o,marks[tag],sync[tag],capture[tag],move[tag][0])
        for k,v in rebuilt.items():
            if v is None:assert row[k]=='',(tag,k,row[k])
            elif isinstance(v,(float,int)):assert abs(float(row[k])-float(v))<.00001,(tag,k,row[k],v)
            else:assert row[k]==v,(tag,k,row[k],v)
    return data
def summary(data):
    result=[]
    def med(seq):
        return round(median(seq),4) if seq else None
    def times(rows,k):
        return [val(d,k) for d in rows if val(d,k) is not None]
    for scenario in 'EL':
        subset=[d for d in data if d['scenario']==scenario]
        print('\nCenário',scenario)
        print('Inclusão',Counter((d['arm'],d['motivo']) for d in subset))
        for key,v in itertools.groupby(subset,key=lambda d:d['pair']):
            a,b=v
            assert a['arm']+b['arm']==a['sequence']
        pairs=[{d['arm']:d for d in subset if d['pair']==p} for p in sorted(set(d['pair'] for d in subset))]
        for group,field in [('principal','principal'),('com imagem','imagem_ok')]:
            qualified=[p for p in pairs if p['R'][field]==p['I'][field]=='1']
            for phase in ('ok_imagem','prepare_imagem','prepared_imagem','ok_prepare','ok_prepared','ok_started','ok_relogio','started_imagem','relogio_imagem'):
                if group!='principal' and phase not in ('ok_imagem','prepare_imagem','prepared_imagem'):continue
                mid,mn,mx=(phase+suffix for suffix in ('_ms','_min_ms','_max_ms'))
                chosen=[p for p in qualified if all(d[mid] for d in p.values())]
                diff=[val(p['I'],mid)-val(p['R'],mid) for p in chosen]
                lower=[val(p['I'],mn)-val(p['R'],mx) for p in chosen]
                upper=[val(p['I'],mx)-val(p['R'],mn) for p in chosen]
                orders={k:[v for p,v in zip(chosen,diff) if p['R']['sequence']==k] for k in ('RI','IR')}
                row=dict(cenario=scenario,grupo=group,trecho=phase,n=len(chosen),
                    R_ms=med([val(p['R'],mid) for p in chosen]),I_ms=med([val(p['I'],mid) for p in chosen]),
                    delta_ms=med(diff),delta_min_ms=med(lower),delta_max_ms=med(upper),
                    antes=sum(u<0 for u in upper),depois=sum(l>0 for l in lower),
                    sobreposicao=sum(l<=0<=u for l,u in zip(lower,upper)),
                    n_RI=len(orders['RI']),delta_RI_ms=med(orders['RI']),n_IR=len(orders['IR']),delta_IR_ms=med(orders['IR']))
                result.append(row)
                if phase in ('ok_imagem','prepare_imagem','prepared_imagem'):
                    print(group,phase,'pares',len(chosen),'R',row['R_ms'],'I',row['I_ms'],'Δ',row['delta_ms'],
                          'limites',row['delta_min_ms'],row['delta_max_ms'],'antes/depois/sobreposição',row['antes'],row['depois'],row['sobreposicao'],
                          'RI',row['delta_RI_ms'],'IR',row['delta_IR_ms'])
    return result
def verify_gesture():
    specs=plan('gesto-aplicado/plano-gesto.json','488f1f4618c21fed9ab012255a32d34c0806c88f40e3c089d7dc116c3253bea6')
    assert len(specs)==12
    assert Counter((s['ms'],s['delay'])for s in specs)=={(ms,pause):3 for ms in (86,1100)for pause in (0,950)}
    oks=check_gesture('gesto-aplicado/tizen-gesto',specs)
    print('\nControle do gesto em I')
    print(Counter((d['atraso_programado_ms'],d['programado_ms'],d['antes_acao'],d['obtido'])for d in oks))
    for name in ('corrigiu','piorou'):
        print(name,[d['id'] for d in oks if d[name]=='1'])
    print('Erros com a regra de I ou dados incompletos',[d['id'] for d in oks if d['classificacao']!='conforme'])
    return oks
def stage_summary(data):
    def calculate(data,level,stages):
        def at(d,key):
            return 0.0 if key=='ok' else val(d,'ok_'+key+'_ms')
        def delta(d,x,y):return at(d,y)-at(d,x)
        def avg(v):return round(sum(v)/len(v),4) if v else None
        result=[]
        for scenario in 'EL':
            grouped=defaultdict(dict)
            for d in data:
                if d['scenario']==scenario and d['principal']=='1' and all(at(d,key) is not None for key,_ in stages):
                    grouped[d['pair']][d['arm']]=d
            pairs=[p for p in grouped.values() if set(p)=={'I','R'}]
            for x,y in stages:
                R=[delta(p['R'],x,y) for p in pairs]
                I=[delta(p['I'],x,y) for p in pairs]
                diff=[i-r for i,r in zip(I,R)]
                result.append(dict(cenario=scenario,serie=level,trecho=x+'_'+y,n=len(pairs),
                    R_media_ms=avg(R),I_media_ms=avg(I),media_delta_ms=avg(diff),
                    mediana_delta_ms=round(median(diff),4) if diff else None,
                    menores=sum(v<0 for v in diff),maiores=sum(v>0 for v in diff)))
            block=result[-len(stages):]
            if pairs:
                assert abs(sum(d['media_delta_ms'] for d in block[:-1])-block[-1]['media_delta_ms'])<.001
        return result
    base=[('ok','prepare'), ('prepare','prepared'), ('prepared','imagem'), ('ok','imagem')]
    detailed=[('ok','play'), ('play','escolha'), ('escolha','prepare'),
              ('prepare','prepared'), ('prepared','start'), ('start','started'),
              ('started','relogio'), ('relogio','imagem'), ('ok','imagem')]
    return calculate(data,'preparo',base)+calculate(data,'detalhada',detailed)
def paired_rows(data):
    result=[]
    for _,group in itertools.groupby(data,key=lambda row:row['pair']):
        R,I=sorted(group,key=lambda row:row['arm'],reverse=True)
        assert R['arm']=='R' and I['arm']=='I'
        out=dict(par=R['pair'],ordem=R['sequence'],principal=int(R['principal']==I['principal']=='1'),
                 estado_R=R['motivo'],estado_I=I['motivo'])
        for k in ('ok_imagem','ok_prepare','prepare_imagem','prepared_imagem'):
            a,b=val(R,k+'_ms'),val(I,k+'_ms')
            low=high=delta=None
            if a is not None and b is not None:
                delta=round(b-a,4)
                low=round(val(I,k+'_min_ms')-val(R,k+'_max_ms'),3)
                high=round(val(I,k+'_max_ms')-val(R,k+'_min_ms'),3)
            out.update({k+'_R_ms':a,k+'_I_ms':b,k+'_delta_ms':delta,k+'_min_ms':low,k+'_max_ms':high})
        result.append(out)
    return result

def main():
    assert __debug__,'Execute sem -O para manter as verificações'
    for name,sha in [('PROTOCOLO.md','5e6c6301a2f21a5a475a80b460290aa5d216ae727b6bc2a7b00721d88650336d'),('VERSOES.md','38fe96d2958d3f4ba75301567c96ec14f13b1784f2061ae6e38c2398203ababb')]:
        assert hashlib.sha256((root/name).read_bytes()).hexdigest()==sha
    data=verify_pairs()
    print('Tentativas de imagem',len(data))
    distilled=summary(data)
    assert rows('tizen-pares-resumo.csv')==[{k:'' if v is None else str(v) for k,v in d.items()} for d in distilled]
    assert rows('tizen-pares-etapas.csv')==[{k:'' if v is None else str(v) for k,v in d.items()} for d in stage_summary(data)]
    assert rows('tizen-pares-contrastes.csv')==[{k:'' if v is None else str(v) for k,v in d.items()} for d in paired_rows(data)]
    verify_gesture()
    prep=rows('gesto-aplicado/preparacao.csv')
    assert [x['id'] for x in prep]==['V07EC','V12EH']
    assert all(x['ok_enviado']=='0' and x['app_encerrado']=='1' and x['ficha_aberta']=='0' for x in prep)
    ss=rows('gesto-aplicado/v10-sync.csv')
    calls=rows('gesto-aplicado/v10-recepcao.csv')
    assert len(calls)==11
    for row in calls:
        a,b=bounds(ss,int(row['tpk_us']))
        assert abs(float(row['pc_min_ms'])-a)<.001 and abs(float(row['pc_max_ms'])-b)<.001
    receive=[int(q['tpk_us']) for q in calls if q['etapa']=='callback']
    v10=next(q for q in rows('gesto-aplicado/tizen-gesto-ok.csv') if q['id']=='V10EH')
    assert len(receive)==2 and receive[1]-receive[0]==round(1000*float(v10['callback_ms']))
    print('Conferência concluída')
if __name__=='__main__':main()
