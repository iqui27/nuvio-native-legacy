#!/usr/bin/env python3
"""Intervalos do PC e diferenças de tempo internas do TPK, com projeção de tempo delimitada."""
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
    search=[d for d in cap if d['serie']=='busca'];checks=[d for d in cap if d['serie']=='continuidade' and int(d['alvo_ms'])in(1500,5500)]
    positive=[d for d in search if int(d['pontos'])>=31]
    low=high=mid=None
    if positive:
        assert len(positive)==1 and positive[0]==search[-1]
        low=num(search[-2]['inicio_ms'] if len(search)>1 else cap[0]['inicio_ms']);high=num(positive[0]['fim_ms'])
        assert low<high
        mid=round((low+high)/2,4)
    movement=len(checks)==2 and all(int(e['pontos'])>=31 for e in checks) and all((num(motion[k])or 0)>0 for k in ['faixa_pixels','contador_pixels'])
    out=all(int(e['largura'])==1920 and int(e['altura'])==1080 for e in cap)
    provider=source==served and source==1 and unique('chosen','b')==unique('media_source','b')==2160
    format_ok=w==3840 and h==2160 and fps==24 and (vid,aud)==('h264','2|aac') and all(m.get('codec')==('h264' if int(m['a'])==2 else '2|aac') for m in choose('codec'))
    configured=number('profile','b')
    active=number('policy');deadline=number('policy','b')
    inputs={int(a['a']) for a in choose('addon_get')}
    expect=int(mode==22)
    profile_ok=number('profile')==mode and configured==active==expect and number('settings')==number('settings','b')==0 and inputs=={1,2}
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
def integrity(spec,events,cap,host,motion,trace,sync):
    # Somente marcas geradas na VM usam tempo_us. O traço de envio fica no eixo próprio do monitor.
    def gt(k,a=None):
        return next((int(e['tempo_us']) for e in events if e['evento']==k and (a is None or int(e['a'])==a)),None)
    def elapsed(x,y):
        return round((y-x)/1000,3) if x is not None and y is not None else None
    def teles(k,d=-1):
        return [e for e in trace if e['etapa']==k and (d<0 or int(e['direcao'])==d)]
    def first(k,d,key='tempo_us'):
        r=teles(k,d)
        return int(r[0][key])if r else None
    def diff(k,key='tempo_us',scale=1000):
        a,b=first(k,1,key),first(k,0,key)
        if a is not None and b is not None:
            x=b-a if scale==1000 else (b-a)%4294967296
            return round(x/scale,3)
    def action(k):return {1:'Play',2:'Fontes'}.get(first(k,-1,'x'),'')
    def waited(dir):
        a=first('fila',dir,'tick_ms');b=first('fila',dir,'stamp_ms')
        return (a-b)%4294967296 if None not in (a,b)else None
    b,a=action('ramo'),action('pedido')
    n=len(trace)
    complete=bool(n and int(host['n_marcas'])==n and all(int(r['indice'])==i for i,r in enumerate(trace)))
    expected={(k,dir) for k in ('callback','nativo','antes_push','apos_push','fila','app','ficha')for dir in (0,1)}
    expected.update({('armou',1),('duracao',0),('ramo',0),('pedido',-1)})
    complete=complete and expected.issubset({(r['etapa'],int(r['direcao']))for r in trace})
    explicit=sum(int(e['repeat'])!=0 for e in teles('fila'))
    d=calc(spec,events,cap,host,motion)
    d.update(acao=a,ramo=b,tela=host['resultado'],gesto_integro=int(complete),
             marcas=n,origem_descer=len(teles('callback',1)),origem_soltar=len(teles('callback',0)),
             press_sdl=len(teles('fila',1)),solta_sdl=len(teles('fila',0)),repeat_sdl=explicit,
             nui_ms=diff('callback','x',1),callback_ms=diff('callback','y'),ponte_ms=diff('nativo'),
             envio_sdl_ms=diff('apos_push'),evento_sdl_ms=diff('fila','stamp_ms',1),consumo_ms=diff('fila'),
             fila_descer_ms=waited(1),fila_soltar_ms=waited(0),duracao_ms=first('duracao',0,'x'),
             antes_ms=first('duracao',0,'y'),pedido_us=first('pedido',-1),sincronizacoes=len(sync))
    if not (complete and b==a=='Play' and explicit==0 and d['press_sdl']==d['solta_sdl']==1):
        d['principal']=0
        d['estado']=','.join(x for x in [d['estado'] if d['estado']!='ok' else '','gesto'] if x)
    for key,t in [('descer',first('callback',1)),('soltar',first('callback',0)),('pedido',first('pedido',-1)),
                  ('escolha',gt('chosen')),('host',gt('host_open')),('prepare',gt('prepare')),('prepared',gt('prepared')),('started',gt('started')),('relogio',gt('firstclock')),('camada',gt('hole')),('swap',gt('hole_swap')),('nui',gt('hole_nui'))]:
        val=bounds(sync,t)
        lo,hi=val if val else (None,None)
        d.update(timepair('ok_'+key,lo,hi))
        if key in ('pedido','prepare','prepared','started','relogio','camada','swap','nui'):
            d.update(timepair(key+'_imagem',d['pc_min_ms']-hi if d['imagem'] and hi is not None else None,
                d['pc_max_ms']-lo if d['imagem'] and lo is not None else None))
    def value(kind,key):
        return next((int(e[key]) for e in events if e['evento']==kind),None)
    gate=value('hole_trigger','b');real=value('hole_trigger','a');adjust=value('hole_ticks','b')
    tested=(real-adjust)%4294967296 if adjust is not None and real is not None and real>=0 else None
    d.update(camada_motivo=gate,camada_posicao_ms=value('hole','a'),camada_ate_swap_ms=value('hole','b'),
             ajuste_contador_ms=adjust,espera_contador_ms=real if real is not None and real>=0 else None,
             comparacao_contador_ms=tested,disparo_antes_prazo=int(gate==2 and real<3000<=tested) if tested is not None else None)
    def metric(x,y):
        return elapsed(gt(x),gt(y))
    stages=[
        ('pedido_decisao','play','decision'),
        ('decisao_worker','decision','worker_start'),
        ('worker_execucao','worker_start','worker_done'),
        ('worker_ui','worker_done','ui_result'),
        ('ui_join','ui_result','ui_join'),
        ('join_abertura','ui_join','ui_open'),
        ('abertura_escolha','ui_open','chosen'),
        ('ui_escolha','ui_result','chosen'),
        ('decisao_escolha','decision','chosen'),
        ('pedido_antecipada','play','early'),
        ('pedido_abertura_ui','play','ui_open'),
        ('escolha_host','chosen','host_open'),
        ('host_callback','host_open','host_callback'),
        ('callback_gerenciado','host_callback','host_managed'),
        ('gerenciado_preparo','host_managed','prepare'),
        ('inicio_camada','started','hole'),
        ('relogio_camada','firstclock','hole'),
        ('camada_swap','hole','hole_swap'),
        ('swap_nui','hole_swap','hole_nui'),
        ('pedido_camada','play','hole'),
        ('pedido_nui','play','hole_nui')]
    for label,x,y in stages:d['tpk_'+label+'_ms']=metric(x,y)
    small=[int(e['tempo_us'])for e in events if e['evento']=='loop_sent'and int(e['a'])==64 and int(e['b'])==64]
    def last_before(kind):
        t=gt(kind)
        return max((x for x in small if t is not None and x<=t),default=None)
    d['tpk_amostras_64']=len(small)
    d['tpk_sonda_worker_ms']=elapsed(last_before('worker_done'),gt('worker_done'))
    d['tpk_sonda_escolha_ms']=elapsed(last_before('chosen'),gt('chosen'))
    d['tpk_acao_nui_ms']=elapsed(first('pedido',-1),gt('hole_nui'))
    d['tpk_acao_pedido_ms']=elapsed(first('pedido',-1),gt('play'))
    d['tpk_fila_acao_ms']=elapsed(first('fila',0),first('pedido',-1))
    d['tpk_entrada_acao_ms']=elapsed(first('callback',1),first('pedido',-1))
    d['tpk_worker_tipo']=value('worker_start','a')
    d['tpk_ui_recebeu']=int(gt('ui_result') is not None)
    d['tpk_antecipada']=int(gt('early') is not None)
    d['tpk_nui_entregue']=int(gt('hole_nui') is not None)
    d['tpk_swap_entregue']=int(gt('hole_swap') is not None)
    d['tpk_primeira_posicao_ms']=value('firstclock','a')
    d['camada_ate_swap_ms']=metric('hole','hole_swap')
    d['tpk_retorno_aviso_ms']=value('prepared','b')
    sample=[e for e in events if e['evento']=='sample' and gt('started')is not None and int(e['tempo_us'])>=gt('started')]
    sample.sort(key=lambda e:int(e['tempo_us']))
    after=[]
    if d['imagem']:
        origin=d['pc_max_ms']; end=origin+30000
        for s in sample:
            limits=bounds(sync,int(s['tempo_us']))
            if limits:
                lo_t,hi_t=limits
                if lo_t>=origin and hi_t<=end:after.append((lo_t,hi_t,int(s['a'])))
    d.update(amostras_entre_imagem_30s=len(after),
             imagem_ate_amostra_max_ms=round(after[0][1]-origin,3)if after else None,
             amostra_ate_30s_max_ms=round(end-after[-1][0],3)if after else None,
             avanco_dentro_30s_ms=after[-1][2]-after[0][2]if len(after)>1 else None)
    def dif(e):return int(e['tempo_us'])/1000
    clock=[(dif(s),int(s['a']))for s in sample]
    clock_range=round(clock[-1][0]-clock[0][0],3)if clock else None
    advance=clock[-1][1]-clock[0][1]if clock else None
    maxgap=max((u-t for (t,p),(u,q)in zip(clock,clock[1:])),default=None)
    rewind=sum(q-p< -100 for (_,p),(_,q) in zip(clock,clock[1:]))
    stagnant=0
    for i,(t,p)in enumerate(clock):
        for j in range(i+1,len(clock)):
            u,q=clock[j]
            if u-clock[j-1][0]>1000 or abs(q-p)>=100:break
            stagnant=max(stagnant,u-t)
    seam=next(((t,p,u,q)for(t,p),(u,q)in zip(clock,clock[1:])if p<20000<=q),None)
    post=[e for e in cap if e['serie']=='continuidade']
    starts=[num(e['inicio_ms']) for e in post]
    finish=[num(e['fim_ms']) for e in post]
    span=round(finish[-1]-d['pc_max_ms'],3) if post and d['imagem'] else None
    gap=max((y-x for x,y in zip([d['pc_max_ms']]+starts,starts)),default=None)if d['imagem']else None
    still=0
    if post:
        since=starts[0]
        for i,r in enumerate(post[1:],1):
            if starts[i]-starts[i-1]>1000 or int(r['delta_faixa']) or int(r['delta_contador']):since=starts[i]
            still=max(still,starts[i]-since)
    misses=sum(int(e['pontos'])<31 for e in post)
    signals=[(int(e['tempo_us']),int(e['a']),int(e['b']))for e in events if e['evento']=='player']
    active=[(t,a,b)for t,a,b in signals if gt('started')is not None and t>=gt('started')]
    def count(k):return sum(a==k for t,a,b in active)
    errors=sum(a==5 for t,a,b in signals)
    pauses=count(3);stops=count(4);frozen=count(9);again=count(15)
    alert=sum(a==7 and b<100 for t,a,b in active)
    player_starts=sum(e['evento']=='started'for e in events)
    visible=bool(len(post)==61 and span is not None and span>=30000 and gap is not None and gap<=1000 and misses==0 and still<1000)
    valid_clock=bool(clock and clock_range>=30000 and advance>=29000 and seam and maxgap is not None and maxgap<=1000 and rewind==0 and stagnant<1000)
    signals_ok=not(errors or pauses or stops or frozen or player_starts!=1)
    states={'abertura':d['principal'],'capturas':visible,'relogio':valid_clock,'eventos':signals_ok,'coleta':bool(int(host['encerrado']) and not host['falha'])}
    d.update(estavel_30s=int(all(states.values())),continuidade=','.join(k for k,v in states.items()if not v)or 'ok',
             capturas_apos=len(post),duracao_tela_ms=span,max_lacuna_tela_ms=round(gap,3) if gap is not None else None,
             sem_padrao=misses,estatico_ms=round(still,3)if post else None,
             amostras=len(clock),janela_relogio_ms=clock_range,avanco_ms=advance,max_lacuna_relogio_ms=maxgap,
             consulta_max_ms=max((int(x['b'])for x in sample),default=None),recuos=rewind,imovel_ms=stagnant if clock else None,
             antes_emenda_ms=seam[1]if seam else None,depois_emenda_ms=seam[3]if seam else None,
             intervalo_emenda_ms=seam[2]-seam[0]if seam else None,
             inicios=player_starts,sinal_inicio=again,pausa=pauses,erro=errors,fim=stops,preso=frozen,consulta_lenta=count(10),
             buffer_abaixo_100=alert,retomada=count(14))
    return d

def verify_media():
    a,b=read('tizen-estabilidade-uk-pacotes.csv')
    assert a['arm']=='U' and b['arm']=='K'
    assert a['revision']=='1c6b044bccb307084e8e2457bdfb820711c111ed' and b['revision']=='4dfdf63fb9905c58faaaee0507b4934dda975091'
    assert a['compacto']==b['compacto']=='20fe90a9a880e1fd30cc0f3479d52ba68dd40a23dc1e48c11e15badd1d4e4c7a'
    assert a['filme_140s']==b['filme_140s']=='2f070a92608cb32928e0a6d93ebf52cd4b6c038ed4828678c4f9234981df7a21'
    for k in ['fonte_20s','gcc','glibc','dotnet','tizen','alvo','receita','dependencias']:assert a[k]==b[k]
    for k in ['biblioteca','pacote_laboratorio','instalado_laboratorio','sonda_diff']:
        assert a[k]!=b[k] and all(len(x[k])==64 for x in (a,b))
    assert hashlib.sha256((base/'tizen-estabilidade-uk-emendas.csv').read_bytes()).hexdigest()=='dbc3a669d2dcebeef0b69cdf94d6fc0ba3c02053d8758d966ec31a92a9b9534a'
    pts=read('tizen-estabilidade-uk-emendas.csv')
    assert len(pts)==6
    for j,p in enumerate(pts,1):
        assert int(p['second'])==20*j and p['timebase']=='1/12288' and int(p['key'])==1
        assert int(p['last_pts'])+512==int(p['first_pts'])==12288*20*j and int(p['step_pts'])==512
        assert p['aac_timebase']=='1/48000' and int(p['aac_step_pts'])==1024
        assert int(p['aac_next_pts'])-int(p['aac_last_pts'])==1024
        assert int(p['aac_last_pts'])<20*j*48000<=int(p['aac_next_pts'])

def no_empty(d):
    return {k:'' if v is None else str(v)for k,v in d.items()}
def check_serial(tag,marcos,tecla,telemetria):
    records=sorted(marcos+tecla,key=lambda e:int(e['ordem_pc']))
    seq=[int(x['seq_tpk'])for x in records]
    assert [int(x['ordem_pc'])for x in records]==list(range(len(records)))
    expected=dict(id=tag,n_mensagens=len(seq),n_esperado=max(seq,default=-1)+1,
        n_duplicadas=len(seq)-len(set(seq)),ordem_continua=int(seq==list(range(len(seq)))))
    assert list(map(no_empty,telemetria))==[no_empty(expected)]
def check_pilots():
    raw=json.loads((base/'pilotos-uk.json').read_text())
    data=read('tizen-estabilidade-uk-pilotos.csv')
    assert len(data)==len(raw)==2
    for arm,p,d in zip('UK',raw,data):
        tag=arm+'DP00'
        assert tag==d['id'] and p['spec']==dict(id=tag,order=-1,block=0,scenario='D',pair='DP00',sequence='UK',arm=arm,mode=24,ms=86)
        assert all(e['id']==tag for k,v in p.items()if k!='spec' for e in v)
        check_serial(tag,p['marcos'],p['tecla'],p['telemetria'])
        w=p['injetor']
        h,=p['cliques']
        m,=p['movimento']
        assert [r['direcao']for r in w]==['descer','soltar']
        assert w[1]['tempo_us']-w[0]['tempo_us']==round(h['injetor_ms']*1000)
        norm=lambda rows:[no_empty(x)for x in rows]
        obs=integrity(p['spec'],norm(p['marcos']),norm(p['capturas']),no_empty(h),no_empty(m),norm(p['tecla']),norm(p['sync']))
        assert no_empty(obs)==d
    print('Pilotos conferidos à parte',len(data))

def verify(require_all=True):
    if not __debug__:raise SystemExit('Use python3 -B sem desativar as verificações.')
    for name,sha in [('PROTOCOLO.md','92e7a83a085b37122af93ca128de0821e389091c4f2a786b3ece9b320781f605'),('plano-estabilidade-uk.json','b6fd9b73abc21a8d771020c494ac1731c4f8dc323f7e07a7ed22e49da0dd0801')]:
        assert hashlib.sha256((base/name).read_bytes()).hexdigest()==sha,name
    plan=json.loads((base/'plano-estabilidade-uk.json').read_text())
    assert len(plan)==40 and len(set(s['id']for s in plan))==40
    assert Counter((r['scenario'],r['sequence'],r['arm'])for r in plan)=={(s,q,a):6 if s=='D'else 4 for s in 'ED'for q in ['UK','KU']for a in 'UK'}
    for j,r in enumerate(plan):
        assert r['order']==j+1 and r['block']==1+j//10
        assert r['id']==r['arm']+r['pair']and r['scenario']==r['pair'][0]
        assert r['mode']==(22 if r['scenario']=='E'else 24)
        assert r['ms']==86 and r['sequence'][j%2]==r['arm']
        if j%2:assert plan[j-1]['pair']==r['pair'] and plan[j-1]['sequence']==r['sequence']
    tag='tizen-estabilidade-uk'
    data=read(tag+'.csv')
    if require_all:assert len(data)==len(plan)
    assert [d['id']for d in data]==[d['id']for d in plan[:len(data)]]
    ids={d['id']for d in data}
    env,cap,mot,key,inj,trace,sync=[grouped(read(tag+'-'+k+'.csv')) for k in ('marcos','capturas','movimento','cliques','injetor','tecla','sync')]
    for group in (env,cap,mot,key,inj,trace,sync):assert not set(group)-ids
    serial=grouped(read(tag+"-telemetria.csv"))
    assert set(serial)==ids
    for d,s in zip(data,plan):
        i=d['id']
        check_serial(i,env[i],trace[i],serial[i])
        h,=key[i]; m,=mot[i]
        assert int(h['emitido']) and num(h['desvio_ficha'])<=15
        downs=[w for w in inj[i] if w['direcao']=='descer']
        ups=[w for w in inj[i] if w['direcao']=='soltar']
        assert len(downs)==int(h['descer']) and len(ups)==int(h['soltar'])
        if ups and downs:assert int(ups[0]['tempo_us'])-int(downs[0]['tempo_us'])==round(1000*num(h['injetor_ms']))
        else:assert not h['injetor_ms']
        frames=cap[i]
        assert frames[0]['serie']=='ficha' and num(frames[0]['fim_ms'])<=0 and int(frames[0]['pontos'])<31
        assert all(num(e['inicio_ms'])<=num(e['fim_ms']) and 0<=int(e['pontos'])<=45 and 0<=int(e['escuros'])<=45 for e in frames)
        assert all(num(a['fim_ms'])<=num(b['inicio_ms'])for a,b in zip(frames,frames[1:]))
        samples=[x for x in frames if x['serie']=='continuidade']
        for k,f in enumerate(samples,1):
            assert int(f['alvo_ms'])==500*k and int(f['ordem'])==k
            assert len(f['rgb_sha256'])==64
            if k>1:
                assert 0<=int(f['delta_faixa'])<=780*99 and 0<=int(f['delta_contador'])<=480
                if f['rgb_sha256']==samples[k-2]['rgb_sha256']:assert not(int(f['delta_faixa']) or int(f['delta_contador']))
            if k in (3,11,39,41,60):assert len(f['png_sha256'])==64
        assert all(int(p['g1_us'])>=int(p['g0_us']) and int(p['h1_us'])>=int(p['h0_us'])for p in sync[i])
        expected=integrity(s,env[i],frames,h,m,trace[i],sync[i])
        assert set(expected)==set(d),i
        for k,v in no_empty(expected).items():assert d[k]==v,(i,k,d[k],v)
    return data
def differences(data):
    out=[]
    metrics=['pc_imagem_ms','tpk_pedido_escolha_ms','tpk_escolha_preparo_ms','tpk_preparo_ms','tpk_retorno_start_ms','tpk_start_ms','tpk_inicio_relogio_ms','tpk_retorno_relogio_ms','tpk_pedido_relogio_ms','ok_pedido_ms','ok_prepare_ms','ok_prepared_ms','prepare_imagem_ms','prepared_imagem_ms','relogio_imagem_ms','avanco_ms']
    metrics.extend(["tpk_pedido_decisao_ms","tpk_decisao_worker_ms","tpk_worker_execucao_ms","tpk_worker_ui_ms","tpk_ui_join_ms","tpk_join_abertura_ms","tpk_abertura_escolha_ms","tpk_ui_escolha_ms","tpk_decisao_escolha_ms","tpk_pedido_antecipada_ms","tpk_pedido_abertura_ui_ms","tpk_escolha_host_ms","tpk_host_callback_ms","tpk_callback_gerenciado_ms","tpk_gerenciado_preparo_ms","tpk_inicio_camada_ms","tpk_relogio_camada_ms","tpk_camada_swap_ms","tpk_swap_nui_ms","tpk_pedido_camada_ms","tpk_pedido_nui_ms","tpk_sonda_worker_ms","tpk_sonda_escolha_ms","tpk_acao_pedido_ms","tpk_fila_acao_ms","tpk_entrada_acao_ms","ok_descer_ms","ok_soltar_ms","ok_started_ms","ok_relogio_ms","ok_camada_ms","ok_swap_ms","ok_nui_ms","pedido_imagem_ms","started_imagem_ms","camada_imagem_ms","swap_imagem_ms","nui_imagem_ms"])
    assert len(set(metrics))==len(metrics)
    for key,records in itertools.groupby(data,key=lambda r:r['pair']):
        arms={d['arm']:d for d in records}
        if len(arms)<2:continue
        r,j=arms['U'],arms['K']
        info={k:r[k] for k in ['scenario','pair','sequence']}
        for k in ['imagem','principal','estavel_30s']:
            info[k]=int(r[k]==j[k]=='1')
        for k in metrics:
            a,b=num(r[k]),num(j[k])
            info[k+'_U']=a;info[k+'_K']=b
            info[k+'_delta']=round(b-a,4)if a is not None and b is not None else None
            if k=='pc_imagem_ms' or k.startswith('ok_') or k.endswith('imagem_ms'):
                short='pc'if k=='pc_imagem_ms'else k[:-3]
                for where,other in [('min','max'),('max','min')]:
                    a=num(r[short+'_'+other+'_ms']);b=num(j[short+'_'+where+'_ms'])
                    info[k+'_'+where]=round(b-a,3)if a is not None and b is not None else None
        out.append(info)
    return out
def summarize(pairs):
    def mid(seq):return round(median(seq),4)if seq else None
    output=[]
    for sc in 'ED':
        for cond in ('principal','imagem','estavel_30s'):
            eligible=[r for r in pairs if r['scenario']==sc and r[cond]]
            for name in [k[:-6]for k in pairs[0]if k.endswith('_delta')]if pairs else []:
                if cond!='principal' and name not in ('pc_imagem_ms','tpk_preparo_ms','prepared_imagem_ms','avanco_ms'):continue
                ok=[r for r in eligible if r[name+'_delta']is not None]
                changes=[r[name+'_delta']for r in ok]
                mins=[r[name+'_min']for r in ok if name+'_min'in r]
                maxs=[r[name+'_max']for r in ok if name+'_max'in r]
                order={q:[r[name+'_delta']for r in ok if r['sequence']==q]for q in ('UK','KU')}
                output.append(dict(scenario=sc,grupo=cond,metrica=name,n=len(ok),
                    mediana_U=mid([r[name+'_U']for r in ok]),mediana_K=mid([r[name+'_K']for r in ok]),
                    mediana_delta=mid(changes),negativos=sum(t<0 for t in changes),positivos=sum(t>0 for t in changes),
                    n_UK=len(order['UK']),delta_UK=mid(order['UK']),n_KU=len(order['KU']),delta_KU=mid(order['KU']),
                    minimo=mid(mins),maximo=mid(maxs),antes=sum(v<0 for v in maxs)if maxs else None,
                    depois=sum(v>0 for v in mins)if mins else None,sobreposicao=sum(a<=0<=b for a,b in zip(mins,maxs))if mins else None))
    return output
def group_by_timer(data):
    """Análise exploratória. Agrupa após observar o primeiro disparo em U."""
    rows=[]
    labels={d['pair']:d['disparo_antes_prazo']for d in data if d['arm']=='U'}
    table={d['id']:d for d in data}
    pairs=differences(data)
    cols={'pc_imagem_ms','ok_started_ms','tpk_preparo_ms','tpk_inicio_camada_ms','tpk_inicio_relogio_ms',
          'tpk_relogio_camada_ms','started_imagem_ms','camada_imagem_ms','nui_imagem_ms','tpk_camada_swap_ms'}
    for scenario in 'DE':
        for code,name in [('1','prazo_prematuro'),('0','sem_disparo_prematuro'),('','sem_contador')]:
            part=[r for r in pairs if r['scenario']==scenario and labels[r['pair']]==code]
            if not part:continue
            for stat in summarize(part):
                k=stat['metrica']
                if stat['grupo']!='principal' or stat['scenario']!=scenario or k not in cols:continue
                use=[r for r in part if r['principal'] and r[k+'_delta'] is not None]
                assert len(use)==stat['n']
                rows.append(dict(scenario=scenario,grupo_U=name,pares_totais=len(part),metrica=k,n=stat['n'],
                    pares_medidos=' '.join(r['pair'] for r in use),
                    disparos_K=sum(table['K'+r['pair']]['disparo_antes_prazo']=='1' for r in use),
                    mediana_U=stat['mediana_U'],mediana_K=stat['mediana_K'],mediana_delta=stat['mediana_delta'],
                    minimo=stat['minimo'],maximo=stat['maximo'],n_UK=stat['n_UK'],n_KU=stat['n_KU']))
    return rows

def deadlines(rows):
    out=[]
    for scenario in 'ED':
        for arm in 'UK':
            block=[r for r in rows if r['arm']==arm and r['scenario']==scenario]
            for ms in (1000,2000,3000,5000):
                record=dict(scenario=scenario,arm=arm,prazo_ms=ms,total=len(block))
                for criterion in ['principal','estavel_30s']:
                    included=[r for r in block if int(r[criterion])]
                    record[criterion+'_min']=sum(num(r['pc_max_ms'])<=ms for r in included)
                    record[criterion+'_max']=sum(num(r['pc_min_ms'])<=ms for r in included)
                    assert record[criterion+'_min']<=record[criterion+'_max']<=len(block)
                out.append(record)
    return out
def omit_one(pairs):
    out=[]
    for scenario in 'ED':
        for metric in ['pc_imagem_ms','tpk_preparo_ms','prepared_imagem_ms']:
            diff=[r[metric+'_delta'] for r in pairs if r['scenario']==scenario and r['principal'] and r[metric+'_delta']is not None]
            med=[median(diff[:i]+diff[i+1:])for i in range(len(diff))]if len(diff)>1 else []
            out.append(dict(scenario=scenario,metrica=metric,n=len(diff),
                mediana_delta=round(median(diff),4)if diff else None,
                menor_sem_um=round(min(med),4)if med else None,
                maior_sem_um=round(max(med),4)if med else None))
    return out
def stages(data):
    """A mesma amostra em toda a soma de cada linha temporal."""
    out=[]
    def projected(row):
        checkpoints=[('ok',0.0)]
        for k in ('descer','soltar','pedido','escolha','host','prepare','prepared','started','camada','swap','nui'):
            checkpoints.append((k,num(row['ok_'+k+'_ms'])))
        checkpoints.append(('imagem',num(row['pc_imagem_ms'])))
        if any(x is None for k,x in checkpoints):return {}
        return {a+'_'+b:round(y-x,4) for (a,x),(b,y)in zip(checkpoints,checkpoints[1:])}
    def raw(row,keys):
        times={k:num(row['tpk_'+k+'_ms'])for k in keys}
        return times if all(x is not None for x in times.values()) else {}
    def internal(row):
        return raw(row,['acao_pedido','pedido_escolha','escolha_host','host_callback','callback_gerenciado',
                        'gerenciado_preparo','preparo','retorno_start','start','inicio_camada','camada_swap','swap_nui'])
    def decision(row):
        if row['tpk_antecipada']=='1':return {}
        return raw(row,['pedido_decisao','decisao_worker','worker_execucao','worker_ui','ui_join','join_abertura','abertura_escolha'])
    def layer(row):return raw(row,['inicio_relogio','relogio_camada'])
    for scenario in ['D','E']:
        for cond in ['principal','estavel_30s']:
            for axis,method,target in [('pc',projected,'pc_imagem_ms'),('interno',internal,'tpk_acao_nui_ms'),('escolha',decision,'tpk_pedido_escolha_ms'),('camada',layer,'tpk_inicio_camada_ms')]:
                complete=[];names=[]
                for pair,group in itertools.groupby(data,key=lambda x:x['pair']):
                    arms={r['arm']:r for r in group}
                    if len(arms)!=2 or arms['U']['scenario']!=scenario:continue
                    if not all(int(d[cond])for d in arms.values()):continue
                    u,k=method(arms['U']),method(arms['K'])
                    if not u or not k:continue
                    assert list(u)==list(k)
                    for r,parts in [(arms['U'],u),(arms['K'],k)]:
                        assert abs(sum(parts.values())-num(r[target]))<.012,(pair,axis)
                    complete.append((u,k));names.append(pair)
                if not complete:
                    out.append(dict(scenario=scenario,grupo=cond,eixo=axis,pares='',n=0,etapa='total',media_U_ms=None,
                                    media_K_ms=None,media_delta_ms=None,mediana_delta_ms=None))
                    continue
                for step in [*complete[0][0],'total']:
                    def at(row):return sum(row.values())if step=='total'else row[step]
                    a=[at(u)for u,k in complete];b=[at(k)for u,k in complete]
                    delta=[y-x for x,y in zip(a,b)]
                    average=lambda values:round(sum(values)/len(values),4)
                    out.append(dict(scenario=scenario,grupo=cond,eixo=axis,pares=' '.join(names),n=len(complete),etapa=step,
                                    media_U_ms=average(a),media_K_ms=average(b),media_delta_ms=average(delta),mediana_delta_ms=round(median(delta),4)))
    return out

def expensive_frames(data,events):
    rows=[]
    for d in data:
        tag=d['id']
        frames=defaultdict(dict)
        for x in events[tag]:
            if x['evento'].startswith('frame_'):
                frames[int(x['tempo_us'])][x['evento']]=(int(x['a']),int(x['b']))
        def first(k):return next((int(r['tempo_us'])for r in events[tag]if r['evento']==k),None)
        for t,frame in sorted(frames.items()):
            e,p=frame.get('frame_ev',(None,None))
            u,b=frame.get('frame_ui',(None,None))
            s,_=frame.get('frame_swap',(None,None))
            elapsed=sum([e,p,u,b,s])if None not in (e,p,u,b,s)else None
            def diff(k):return round((t-first(k))/1000,3)if first(k)is not None else None
            rows.append(dict(id=tag,scenario=d['scenario'],pair=d['pair'],arm=d['arm'],tempo_us=t,eventos_us=e,
                mensagens_us=p,atualizacao_us=u,desenho_us=b,troca_us=s,soma_us=elapsed,desde_play_ms=diff('play'),
                desde_worker_ms=diff('worker_done'),desde_ui_ms=diff('ui_result'),desde_escolha_ms=diff('chosen')))
    return rows

def causal_limits(data):
    # Consequências estritas da ordem dos eventos, sem assumir que os relógios
    # tenham o mesmo ritmo. Nunca se usa esta tabela para preencher o CSV principal.
    marks=grouped(read('tizen-estabilidade-uk-marcos.csv'))
    sync=grouped(read('tizen-estabilidade-uk-sync.csv'))
    out=[]
    for d in data:
        tag=d['id']
        for kind in ('prepare','prepared','started','firstclock'):
            key='relogio' if kind=='firstclock' else kind
            row=next((m for m in marks[tag]if m['evento']==kind),{})
            lower=upper=prev=follow=receive=short=long=None
            if row:
                t=int(row['tempo_us'])
                receive=num(row['recepcao_pc_ms'])
                before=[int(s['h1_us'])for s in sync[tag]if int(s['g1_us'])<=t-1000]
                after=[int(s['h0_us'])for s in sync[tag]if int(s['g0_us'])>=t+1000]
                prev=round(max(before)/1000,3)if before else None
                follow=round(min(after)/1000,3)if after else None
                lower=round(max(0,prev-1 if prev is not None else 0),3)
                upper=round(min(receive,follow if follow is not None else receive)+1,3)
                assert lower<=upper
                if int(d['imagem']):
                    short=round(num(d['pc_min_ms'])-upper,3)
                    long=round(num(d['pc_max_ms'])-lower,3)
                    assert short<=long
            out.append(dict(id=tag,scenario=d['scenario'],pair=d['pair'],arm=d['arm'],evento=kind,
                principal=int(d['principal']),cruzamento_original=int(bool(d[key+'_imagem_ms'])),
                resposta_anterior_ms=prev,envio_posterior_recebido_ms=follow,recepcao_pc_ms=receive,
                evento_min_ms=lower,evento_max_ms=upper,ate_imagem_min_ms=short,ate_imagem_max_ms=long))
    return out
def buffer_report(records):
    signals=grouped(read("tizen-estabilidade-uk-marcos.csv"))
    result=[]
    for d in records:
        events=signals[d['id']]
        start=next((int(e['tempo_us']) for e in events if e['evento']=='started'),None)
        frames=[(round((int(e['tempo_us'])-start)/1000,3),int(e['b']))for e in events
                if e['evento']=='player' and int(e['a'])==7 and start is not None and int(e['tempo_us'])>=start]
        frames.sort(key=lambda row:row[0])
        under=[f for f in frames if f[1]<100]
        assert len(under)==int(d['buffer_abaixo_100'])
        last=max((i for i,x in enumerate(frames) if x[1]<100),default=None)
        recovered=next((t for t,pct in frames[last+1:] if pct==100),None)if last is not None else None
        base={k:d[k] for k in ['id','scenario','pair','arm','principal','estavel_30s']}
        result.append(dict(**base,start_observado=int(start is not None),
            sinais_apos_start=len(frames)if start is not None else None,
            abaixo_100=len(under)if start is not None else None,
            primeiro_abaixo_ms=under[0][0]if under else None,
            ultimo_abaixo_ms=under[-1][0]if under else None,
            menor_percentual=min((p for t,p in frames),default=None),
            proximo_100_ms=recovered,
            recuos_percentual=sum(q[1]<p[1] for p,q in zip(frames,frames[1:]))if len(frames)>1 else None,
            tempo_primeira_posicao_ms=d['tpk_inicio_relogio_ms']))
    return result
def check_preparations(records):
    setup=read("tizen-estabilidade-uk-preparacao.csv")
    assert all(int(a["encerrado"]) and not int(a["pediu_play"]) and not int(a["atendeu_midia"]) for a in setup)
    assert all(r["id"] in {d["id"]for d in records}for r in setup)
    for record in setup:
        if record["etapa"]=="preparacao":
            assert int(record["ok"])==0
            if int(record["falhas_modo"]) and int(record["pedidos_modo"]):
                assert num(record["espera_modo_ate_falha_ms"])>=0
            else:
                assert not record["espera_modo_ate_falha_ms"]
        if record["resultado"]=="zerada":
            assert int(record["ok"])==2 and int(record["direita"])==int(record["esquerda"])==2
            assert num(record["desvio_final"])<=15
    print("Aberturas sem medição",Counter(a["resultado"]for a in setup))

def audit_input(data):
    events=grouped(read('tizen-estabilidade-uk-tecla.csv'))
    checks=[]
    def as_int(e,k):
        x=e.get(k)
        return int(x)if x not in (None,'') else None
    def delta(a,b):
        return (a-b)%4294967296 if a is not None and b is not None else None
    def action(t):return ('Fontes'if t>=700 else 'Play')if t is not None else ''
    for d in data:
        tag=d['id'];trace=events[tag]
        def first(stage,direction):
            return next((t for t in trace if t['etapa']==stage and int(t['direcao'])==direction),{})
        start=first('armou',1);end=first('duracao',0)
        a=as_int(start,'stamp_ms');b=as_int(end,'stamp_ms')
        t=as_int(start,'x');u=as_int(end,'tick_ms')
        gap=delta(b,a);age_down=delta(t,a);age_up=delta(u,b);age_total=delta(u,a)
        before=as_int(end,'y');observed=as_int(end,'x')
        valid=bool(int(d['gesto_integro']) and start and end and
            int(d['press_sdl'])==int(d['solta_sdl'])==1 and not int(d['repeat_sdl']) and
            as_int(start,'stamp_nao_zero')==as_int(end,'stamp_nao_zero')==1 and
            as_int(start,'repeat')==as_int(end,'repeat')==0 and
            all(x is not None and x<=5000 for x in [gap,age_down,age_up,age_total]))
        projected=gap if valid else before
        expected=action(num(d['injetor_ms']))if num(d['injetor_ms'])is not None else ''
        if expected and d['acao'] and action(projected):
            changed=int(d['acao']!=action(projected))
            corrected=int(d['acao']!=expected and action(projected)==expected)
            regressed=int(d['acao']==expected and action(projected)!=expected)
        else:changed=corrected=regressed=None
        checks.append(dict(id=tag,arm=d['arm'],scenario=d['scenario'],esperado=expected,acao=d['acao'],tela=d['tela'],
            marca_inicio_nao_nula=as_int(start,'stamp_nao_zero'),marca_fim_nao_nula=as_int(end,'stamp_nao_zero'),
            duracao_fila_ms=gap,idade_descer_ms=age_down,idade_soltar_ms=age_up,idade_total_ms=age_total,
            quadro_descer_ms=as_int(first('fila',1),'x'),quadro_soltar_ms=as_int(first('fila',0),'x'),
            antes_ms=before,duracao_ms=observed,elegivel=int(valid),regra_k_ms=projected,regra_k_acao=action(projected),
            mudanca_projetada=changed,correcao_projetada=corrected,regressao_projetada=regressed,
            mudou_na_aplicacao=int(action(before)!=d['acao'])if before is not None and d['acao'] else None))
    return checks
def gaps(data):
    """Descrição de intervalos > 1 s. Sem substituir as regras de continuidade."""
    captures=grouped(read('tizen-estabilidade-uk-capturas.csv'))
    sync=grouped(read('tizen-estabilidade-uk-sync.csv'))
    events=grouped(read('tizen-estabilidade-uk-marcos.csv'))
    result=[]
    for d in data:
        if d['imagem']!='1':continue
        tag=d['id'];clock=events[tag];shots=captures[tag]
        t0=next((int(e['tempo_us'])for e in clock if e['evento']=='started'),None)
        samples=[e for e in clock if e['evento']=='sample' and t0 is not None and int(e['tempo_us'])>=t0]
        stamps=[bounds(sync[tag],int(e['tempo_us'])) for e in samples]
        post=[e for e in shots if e['serie']=='continuidade']
        starts=[num(d['pc_max_ms'])]+[num(e['inicio_ms'])for e in post]
        screen=[(j,j+1,a,b)for j,(a,b)in enumerate(zip(starts,starts[1:]))if b-a>1000]
        delayed=[(j,j+1,(int(v['tempo_us'])-int(u['tempo_us']))/1000)
                 for j,(u,v)in enumerate(zip(samples,samples[1:])) if int(v['tempo_us'])-int(u['tempo_us'])>1000000]
        def register(kind,one,two,dt,left,right,increase=None,inside=None,lag=None,same=None):
            overlap_low=[];overlap_high=[]
            if left and right:
                spans=([(stamps[a],stamps[b])for a,b,g in delayed] if kind=='tela' else
                       [((a,a),(b,b))for i,j,a,b in screen])
                for x,y in spans:
                    if x and y:
                        overlap_low.append(max(0,min(y[0],right[0])-max(x[1],left[1])))
                        overlap_high.append(max(0,min(y[1],right[1])-max(x[0],left[0])))
            result.append(dict(id=tag,cenario=d['scenario'],arm=d['arm'],serie=kind,de=one,ate=two,
                intervalo_ms=round(dt,3),inicio_pc_min_ms=left[0]if left else None,
                inicio_pc_max_ms=left[1]if left else None,fim_pc_min_ms=right[0]if right else None,
                fim_pc_max_ms=right[1]if right else None,maior_sobreposicao_min_ms=round(max(overlap_low),3)if overlap_low else None,
                maior_sobreposicao_max_ms=round(max(overlap_high),3)if overlap_high else None,
                leituras_internas=inside,avanco_ms=increase,maior_atraso_min_ms=lag,rgb_igual=same))
        for i,j,a,b in screen:
            inner=[(x,h)for x,h in zip(samples,stamps)if h and h[0]>=a and h[1]<=b]
            delta=int(inner[-1][0]['a'])-int(inner[0][0]['a'])if len(inner)>=2 else None
            lag=max((max(0,num(e['recepcao_pc_ms'])-t[1])for e,t in inner),default=None)
            same=int(post[i-1]['rgb_sha256']==post[j-1]['rgb_sha256'])if i else None
            register('tela',i,j,b-a,(a,a),(b,b),delta,len(inner),round(lag,3)if lag is not None else None,same)
        for i,j,dt in delayed:
            register('relogio',i+1,j+1,dt,stamps[i],stamps[j],int(samples[j]['a'])-int(samples[i]['a']))
        assert bool(screen)==((num(d['max_lacuna_tela_ms'])or 0)>1000)
        assert bool(delayed)==((num(d['max_lacuna_relogio_ms'])or 0)>1000)
    return result

def check_png(data):
    """Confronta as releituras feitas no PC com as leituras gravadas durante o ensaio."""
    imgs=read('tizen-estabilidade-uk-png.csv')
    post=read('tizen-estabilidade-uk-movimento.csv')
    pilots=json.loads((base/'pilotos-uk.json').read_text())
    motion={x['id']:x for x in post+[no_empty(p['movimento'][0])for p in pilots]}
    ids=[p['spec']['id']for p in pilots]
    obs=read('tizen-estabilidade-uk-pilotos.csv')+data
    assert [e['id']for e in imgs]==[d['id']for d in obs]
    for d,r in zip(obs,imgs):
        assert (r['id']in ids)==bool(int(r['piloto']))
        m=motion[r['id']]
        assert r['pagina']==d['tela'] and r['imagem_sha256']==m['primeira_sha256']
        if r['imagem_sha256']:
            assert 0<=int(r['pontos_800'])<=45 and 0<=int(r['escuros_800'])<=45
        assert int(r['png_apos'])==sum(int(d['capturas_apos'])>=k for k in (3,11,39,41,60))
        for col,expected in [('faixa','faixa_pixels'),('contador','contador_pixels'),('faixa_emenda','faixa_20'),('contador_emenda','contador_20')]:
            assert r[col]==m[expected]
    print('PNG relidos no PC, incluindo pilotos',sum(bool(r['imagem_sha256'])+int(r['png_apos'])for r in imgs))

def check_sources(data):
    shots=read('tizen-estabilidade-uk-fontes.csv')
    captures={d['id']:d for d in read('tizen-estabilidade-uk-movimento.csv')}
    expected={d['id']for d in data if d['acao']=='Fontes'}
    assert len(shots)==len(expected) and expected=={q['id']for q in shots}
    for s in shots:
        assert captures[s['id']]['primeira_sha256']==s['captura_sha256']
        assert int(s['titulo_confere'])==int(s['titulo_sha256']=='482bed0fa56c77c55108bc7873a4c900515a2da69a5f0e5849232988befc6bf8')
    print('Fontes confirmado pelo título',sum(int(s['titulo_confere'])for s in shots),'de',len(shots))

def main():
    if not __debug__:raise SystemExit('Use python3 -B sem desativar as verificações.')
    verify_media()
    check_pilots()
    d=verify()
    check_preparations(d)
    assert read('tizen-estabilidade-uk-buffer.csv')==list(map(no_empty,buffer_report(d)))
    assert read('tizen-estabilidade-uk-gesto.csv')==list(map(no_empty,audit_input(d)))
    check_sources(d)
    check_png(d)
    assert read('tizen-estabilidade-uk-lacunas.csv')==list(map(no_empty,gaps(d)))
    assert read('tizen-estabilidade-uk-contador.csv')==list(map(no_empty,group_by_timer(d)))
    assert read("tizen-estabilidade-uk-limites.csv")==list(map(no_empty,causal_limits(d)))
    assert read('tizen-estabilidade-uk-decomposicao.csv')==list(map(no_empty,stages(d)))
    assert read('tizen-estabilidade-uk-quadros.csv')==list(map(no_empty,expensive_frames(d,grouped(read('tizen-estabilidade-uk-marcos.csv')))))
    pairs=differences(d)
    assert read('tizen-estabilidade-uk-pares.csv')==list(map(no_empty,pairs))
    assert read('tizen-estabilidade-uk-prazos.csv')==list(map(no_empty,deadlines(d)))
    assert read('tizen-estabilidade-uk-sensibilidade.csv')==list(map(no_empty,omit_one(pairs)))
    summary=summarize(pairs)
    assert read('tizen-estabilidade-uk-resumo.csv')==list(map(no_empty,summary))
    for scenario in 'ED':
        for arm in 'UK':
            block=[r for r in d if r['scenario']==scenario and r['arm']==arm]
            print(scenario,arm,'tentativas',len(block),'com imagem',sum(int(r['imagem'])for r in block),'qualificadas',sum(int(r['principal'])for r in block),'estáveis',sum(int(r['estavel_30s']) for r in block))
        for s in summary:
            if s['scenario']==scenario and s['grupo']=='principal' and s['metrica']in('pc_imagem_ms','tpk_preparo_ms','prepared_imagem_ms'):
                print(scenario,s['metrica'],'n',s['n'],'U',s['mediana_U'],'K',s['mediana_K'],'K − U',s['mediana_delta'])
    print('Tentativas, intervalos, critérios de estabilidade e pares conferidos.')
if __name__=='__main__':main()
