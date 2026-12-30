#!/usr/bin/env python3
"""Intervalos do PC e diferenças de tempo internas do TPK, sem projetar um relógio no outro."""
from pathlib import Path
from collections import Counter,defaultdict
from statistics import median
import csv,json,hashlib,itertools
base=Path(__file__).resolve().parent
def read(name):
    with (base/name).open(newline='',encoding='utf8') as f:return list(csv.DictReader(f))
def grouped(rows):
    d=defaultdict(list)
    for row in rows:d[row['id']].append(row)
    return d
def num(v):return None if v in (None,'') else float(v)
def calc(spec,events,cap,host,motion):
    def choose(k,a=None):return [m for m in events if m['evento']==k and (a is None or int(m['a'])==a)]
    def one(k,a=None):
        options=choose(k,a)
        return options[0] if options else {}
    def number(kind,key='a',a=None):
        v=one(kind,a).get(key)
        return int(v) if v is not None else None
    def unique(kind,key='a'):
        values={int(q[key]) for q in choose(kind)}
        return next(iter(values)) if len(values)==1 else None
    def gap(x,y):
        a=number(x,'tempo_us');b=number(y,'tempo_us')
        return round((b-a)/1000,3) if a is not None and b is not None else None
    def rel(x,y,a=None,b=None):
        t=number(x,'tempo_us',a);u=number(y,'tempo_us',b)
        return round((u-t)/1000,3) if t is not None and u is not None else None
    source=unique('chosen');served=unique('media_source')
    h=unique('size','b');w=unique('size');fps=unique('rate')
    vid=one('codec',2).get('codec','');aud=one('codec',3).get('codec','')
    mode=spec['mode'];single=mode==21
    press=num(host.get('injetor_ms'))
    valid=press is not None and 0<=press<700 and int(host['descer'])==int(host['soltar'])==1
    search=[d for d in cap if d['serie']=='busca'];checks=[d for d in cap if d['serie']=='movimento']
    positive=[d for d in search if int(d['pontos'])>=31]
    low=high=mid=None
    if positive:
        assert len(positive)==1 and positive[0]==search[-1]
        low=num(search[-2]['inicio_ms'] if len(search)>1 else cap[0]['inicio_ms']);high=num(positive[0]['fim_ms'])
        assert low<high
        mid=round((low+high)/2,4)
    movement=len(checks)==2 and all(int(e['pontos'])>=31 for e in checks) and all((num(motion[k])or 0)>0 for k in ['faixa_pixels','contador_pixels'])
    out=all(int(e['largura'])==1920 and int(e['altura'])==1080 for e in cap)
    provider=source==served and source in ([1] if single else [1,2]) and unique('chosen','b')==unique('media_source','b')==2160
    format_ok=w==3840 and h==2160 and fps==24 and (vid,aud)==('h264','2|aac') and all(m.get('codec')==('h264' if int(m['a'])==2 else '2|aac') for m in choose('codec'))
    configured=number('profile','b')
    active=number('policy');deadline=number('policy','b')
    inputs={int(a['a']) for a in choose('addon_get')}
    expect=int(single)
    profile_ok=number('profile')==mode and configured==active==expect and number('settings')==number('settings','b')==0 and inputs==({1} if single else {1,2})
    rules=dict(tecla=valid,pedido=bool(choose('play')),imagem=bool(positive),movimento=movement,
               fonte=provider,formato=format_ok,saida=out,configuracao=profile_ok)
    d={k:spec[k] for k in ('id','order','block','scenario','pair','sequence','arm','mode')}
    d.update(injetor_ms=press,recuperacao_esperada=expect,recuperacao=active,complementos=configured,
             prazo_ms=deadline,provedores_consultados=len(inputs),parcial=number('decision'),itens=number('decision','b'),
             selecionada=source,servida=served,largura=w,altura=h,fps=fps,video=vid,audio=aud,
             faixa_pixels=motion['faixa_pixels'],contador_pixels=motion['contador_pixels'],capturas=len(search),
             principal=int(all(rules.values())),estado=','.join(k for k,v in rules.items() if not v)or 'ok',
             imagem=int(bool(positive)),pc_min_ms=low,pc_imagem_ms=mid,pc_max_ms=high,
             tpk_oferta_1_ms=rel('play','offer',None,1),tpk_oferta_2_ms=rel('play','offer',None,2),
             tpk_publicacao_2_ate_escolha_ms=rel('published','chosen',2),tpk_pedido_decisao_ms=gap('play','decision'),
             tpk_pedido_escolha_ms=gap('play','chosen'),tpk_escolha_preparo_ms=gap('chosen','prepare'),
             tpk_preparo_ms=gap('prepare','prepared'),tpk_retorno_start_ms=gap('prepared','start'),
             tpk_start_ms=gap('start','started'),tpk_inicio_relogio_ms=gap('started','firstclock'),
             tpk_retorno_relogio_ms=gap('prepared','firstclock'),tpk_pedido_relogio_ms=gap('play','firstclock'))
    return d
def boundaries():
    controls=base/'plano-controles.json'
    for name,sha in {controls:'c22967df1ca1d6085fa9397f6c62f3b9606aea60913da6aa9d1242a6d4e82233',base/'tizen-controles-pacotes.csv':'c5a779195597ca25bb40a0b49e9847a3eb5c450e364a57a9225f38ee316e3b98',base/'PROTOCOLO.md':'3449e869c98476b2661d9f2d9b25fbe27af740b87ec6e049cf1cb9fcb1132936'} .items():
        assert hashlib.sha256(name.read_bytes()).hexdigest()==sha
    specs=json.loads(controls.read_text())
    assert len(specs)==32 and len(set(s['id'] for s in specs))==32
    assert Counter((s['scenario'],s['sequence'],s['arm'])for s in specs)=={(scenario,seq,arm):4 for scenario in 'SD' for seq in ('RI','IR') for arm in 'RI'}
    assert all(s['order']==i+1 and s['mode']==(21 if s['scenario']=='S' else 24) and s['ms']==86 for i,s in enumerate(specs))
    for a,b in zip(specs[::2],specs[1::2]):
        assert a['pair']==b['pair']and a['arm']+b['arm']==a['sequence']==b['sequence']
    return specs
def verify(specs):
    records=read('tizen-controles.csv')
    assert [r['id']for r in records]==[s['id']for s in specs]
    keys={s['id'] for s in specs}
    ev,caps,motion,button,trace=[grouped(read('tizen-controles-'+k+'.csv')) for k in ('marcos','capturas','movimento','cliques','injetor')]
    for store in (ev,caps,motion,button,trace):assert not set(store)-keys
    for tag,s,row in zip((s['id']for s in specs),specs,records):
        host,=button[tag]
        m,=motion[tag]
        assert host['emitido']=='1' and float(host['desvio_ficha'])<=15
        for key in ('descer','soltar'):
            assert int(host[key])==sum(w['direcao']==key for w in trace[tag])
        down=[q for q in trace[tag]if q['direcao']=='descer']
        up=[q for q in trace[tag]if q['direcao']=='soltar']
        if up:
            assert down and int(down[0]['tempo_us'])==0
            assert round(float(host['injetor_ms'])*1000)==int(up[0]['tempo_us'])
        else:assert not host['injetor_ms']
        assert caps[tag][0]['serie']=='ficha' and float(caps[tag][0]['fim_ms'])<=0
        assert int(caps[tag][0]['pontos'])<31
        assert all(float(e['inicio_ms'])<=float(e['fim_ms']) for e in caps[tag])
        assert all(float(x['fim_ms'])<=float(y['inicio_ms'])for x,y in zip(caps[tag],caps[tag][1:]))
        image=calc(s,ev[tag],caps[tag],host,m)
        assert set(row)==set(image)
        for k,v in image.items():
            assert row[k]==('' if v is None else str(v)),(tag,k,row[k],v)
    return records
def pairs(data):
    contrasts=[]
    for key,group in itertools.groupby(data,key=lambda r:r['pair']):
        R,I=sorted(group,key=lambda r:r['arm'],reverse=True)
        assert R['arm']=='R' and I['arm']=='I'
        d=dict(par=key,cenario=R['scenario'],ordem=R['sequence'],principal=int(R['principal']==I['principal']=='1'),
               imagem=int(R['imagem']==I['imagem']=='1'),estado_R=R['estado'],estado_I=I['estado'])
        for k in ['pc_imagem_ms','tpk_pedido_escolha_ms','tpk_escolha_preparo_ms','tpk_preparo_ms','tpk_retorno_start_ms',
                  'tpk_start_ms','tpk_inicio_relogio_ms','tpk_retorno_relogio_ms','tpk_pedido_relogio_ms']:
            a,b=num(R[k]),num(I[k])
            d.update({k+'_R':a,k+'_I':b,k+'_delta':round(b-a,4) if None not in (a,b) else None})
        d.update(delta_min_pc_ms=round(float(I['pc_min_ms'])-float(R['pc_max_ms']),3) if d['imagem'] else None,
                 delta_max_pc_ms=round(float(I['pc_max_ms'])-float(R['pc_min_ms']),3) if d['imagem'] else None)
        contrasts.append(d)
    return contrasts
def summary(contrasts):
    def med(v):return round(median(v),4)if v else None
    out=[]
    for scenario in ('S','D'):
        records=[p for p in contrasts if p['cenario']==scenario]
        for group in ('principal','imagem','sem_primeiro_bloco'):
            ok=[p for p in records if p[group if group!='sem_primeiro_bloco' else 'principal'] and (group!='sem_primeiro_bloco'or p['par'][1:]!='01')]
            for k in ['pc_imagem_ms','tpk_pedido_escolha_ms','tpk_escolha_preparo_ms','tpk_preparo_ms','tpk_retorno_start_ms','tpk_start_ms','tpk_inicio_relogio_ms','tpk_retorno_relogio_ms','tpk_pedido_relogio_ms']:
                if group=='imagem' and k!='pc_imagem_ms':continue
                if group=='sem_primeiro_bloco' and k not in ('pc_imagem_ms','tpk_preparo_ms'):continue
                pc=k=='pc_imagem_ms'
                eligible=[p for p in ok if p[k+'_delta']is not None]
                change=[p[k+'_delta']for p in eligible]
                a=[p[k+'_R']for p in eligible];b=[p[k+'_I']for p in eligible]
                ordinals={q:[p[k+'_delta'] for p in eligible if p['ordem']==q]for q in ('RI','IR')}
                lower=[p['delta_min_pc_ms']for p in eligible]if pc else []
                upper=[p['delta_max_pc_ms']for p in eligible]if pc else []
                out.append(dict(cenario=scenario,grupo=group,metrica=k,n=len(eligible),
                    mediana_R=med(a),mediana_I=med(b),mediana_delta=med(change),
                    negativos=sum(x<0 for x in change),positivos=sum(x>0 for x in change),
                    n_RI=len(ordinals['RI']),delta_RI=med(ordinals['RI']),n_IR=len(ordinals['IR']),delta_IR=med(ordinals['IR']),
                    limite_inferior=med(lower),limite_superior=med(upper),
                    antes=sum(x<0 for x in upper) if pc else None,depois=sum(x>0 for x in lower) if pc else None,
                    sobreposicao=sum(lo<=0<=hi for lo,hi in zip(lower,upper)) if pc else None))
    return out
def as_text(records):
    return [{k:''if v is None else str(v)for k,v in row.items()}for row in records]
def main():
    assert __debug__,'Usar sem -O para que as verificações fiquem ativas'
    data=verify(boundaries())
    print('Registros',len(data),'por cenário, revisão e resultado')
    print(Counter((d['scenario'],d['arm'],d['estado'])for d in data))
    print('Recuperação, número de provedores e decisão parcial')
    print(Counter((d['scenario'],d['recuperacao'],d['provedores_consultados'],d['parcial'])for d in data))
    comp=pairs(data)
    assert read('tizen-controles-pares.csv')==as_text(comp)
    sums=summary(comp)
    assert read('tizen-controles-resumo.csv')==as_text(sums)
    for d in sums:
        if d['grupo']=='principal' and d['metrica']in('pc_imagem_ms','tpk_preparo_ms','tpk_retorno_relogio_ms'):
            print(d['cenario'],d['metrica'],'n',d['n'],'R',d['mediana_R'],'I',d['mediana_I'],'I − R',d['mediana_delta'],'RI',d['delta_RI'],'IR',d['delta_IR'])
    print('Comparação conferida. Não há alinhamento dos relógios do PC e do aplicativo.')
if __name__=='__main__':main()
