#!/usr/bin/env python3
"""python3 -B folga.py tizen-estabilidade-rj-marcos.csv
Diagnóstico interno do braço J. Todas as horas no relógio do TPK, em ms.
Não lê vídeo, PC ou rede, não interpola posição e não mede apresentação.
"""
from collections import defaultdict, namedtuple
import csv, hashlib, io, re, sys
from pathlib import Path
from statistics import median

Row = namedtuple('Row', 'name t a b')
Sample = namedtuple('Sample', 'pos cost mid begin end_lo end_hi')

def require(ok, msg):
    if not ok:
        raise ValueError(msg)

def check(rows):
    names = ('detail play chosen media_source prepare prepared ready start started '
             'playing firstclock hole hole_trigger hole_swap').split()
    groups = defaultdict(list)
    for e in rows:
        groups[e.name].append(e)
    for k in names:
        require(len(groups[k]) == 1, f'{k} ausente ou duplicado')
    ev = {k: groups[k][0] for k in names}
    h, tr, swap = (ev[k] for k in ('hole', 'hole_trigger', 'hole_swap'))
    times = [ev[k].t for k in 'detail play chosen prepare prepared ready start started playing hole'.split()]
    require(times == sorted(times), 'ordem da abertura')
    require(ev['chosen'][2:] == ev['media_source'][2:] and ev['chosen'].b == 2160, 'fonte')
    require(tr.b == 1 and tr.t == h.t and h.a >= 250 and 0 <= tr.a < 3000, 'regra de posição')
    require(swap.t == h.t + h.b and swap.a + swap.b == h.b, 'duração da troca')
    require(not (groups['end'] or groups['error']), 'fim/erro no ensaio')
    require([e.a for e in groups['player'] if e.a in (1,2)] == [1,2], 'sessão')
    # Intervalos sem buffer após tocar. Não reutilizar uma amostra de outra janela.
    pl = ev['playing'].t
    spans, begin, live = [], None, False
    for e in groups['player']:
        require(e.a not in {3,4,5,9,11,12,14,15}, 'mudança de estado sem modelo')
        if e.a == 2:
            begin, live = pl + 1, True
        if e.a == 7 and live:
            if e.b < 100 and begin is not None:
                spans.append((begin, e.t))
                begin = None
            if e.b >= 100 and begin is None:
                begin = max(pl,e.t) + 1
    if begin is not None:
        spans.append((begin, float('inf')))
    # Meio da consulta e duração truncados a ms. O fim é anterior à publicação.
    sm = []
    for _, t, pos, cost in sorted(groups['sample'], key=lambda e: e.t):
        require(pos >= 0 and cost >= 0, 'leitura inválida')
        require(not sm or t - sm[-1].mid >= 145, 'cadência da sonda')
        sm.append(Sample(pos, cost, t, t - (cost+1)/2, t+cost/2, t+cost/2+1.5))
    def pair(zero=False, overlap=False):
        for a,b in zip(sm, sm[1:]):
            if (not zero and not a.pos) or not 100 <= b.pos - a.pos <= 5000:
                continue
            # Na sensibilidade, admitir uma leitura iniciada durante Start,
            # encerrada depois de playing. Não relaxar interrupções de buffer.
            if a.begin < ev['start'].t or b.begin < a.end_hi:
                continue
            for lo,hi in spans:
                first = a.end_lo if overlap and lo == pl+1 else a.begin
                if lo <= first and b.end_hi <= hi:
                    return a,b
        raise ValueError('sem par válido')
    def gap(p):
        return h.t - p[1].end_hi, h.t + 1 - p[1].end_lo
    a,b = pair()
    low,high = gap((a,b))
    last = next(s for s in reversed(sm) if s.end_hi < h.t
                and any(lo <= s.begin and h.t < hi for lo,hi in spans))
    result = dict(inicio=round(h.t-ev['started'].t,3), tocando=h.t-pl,
                  primeira=h.t-ev['firstclock'].t, acompanhamento=tr.a,
                  pos1=a.pos,pos2=b.pos,cadencia=b.mid-a.mid,consulta=b.cost,
                  fim_par=round(b.end_hi-ev['started'].t,3), min_ms=low,max_ms=high,
                  ultima=last.pos,idade=h.t-last.end_hi,decisao=h.a,troca=h.b,
                  zero=gap(pair(zero=True))[0],sobreposta=gap(pair(overlap=True))[0])
    return result

def main(path):
    data = Path(path).read_bytes()
    print('SHA-256', hashlib.sha256(data).hexdigest())
    grouped = defaultdict(list)
    for row in csv.DictReader(io.StringIO(data.decode('utf-8-sig'))):
        tag = row['id']
        if tag.startswith('J'):
            require(re.fullmatch(r'J[DE]J0[1-8]', tag), 'id de J desconhecido')
            grouped[tag].append(Row(row['evento'],int(row['tempo_us'])/1000,int(row['a']),int(row['b'])))
    require(grouped,'braço J ausente')
    values = []
    for tag, events in grouped.items():
        try:
            v = check(events)
        except (ValueError, StopIteration) as err:
            raise ValueError(f'{tag} incompleto ou fora do protocolo: {err}') from err
        if not values:
            print('id', *v)
        print(tag,*v.values())
        values.append(v)
    print('J completas', len(values), '/ 16')
    def med(x):
        return round(median(x),4)
    for col in ('inicio','tocando','primeira','acompanhamento','cadencia','consulta','fim_par',
                'min_ms','max_ms','ultima','idade','decisao','troca','zero','sobreposta'):
        x = [v[col] for v in values]
        print(col, 'mín/med/max', min(x), med(x), max(x))
    for field in ('min_ms','zero','sobreposta'):
        print('antes, critério',field,sum(v[field] > 0 for v in values))
    print('par no limite',sum(v['min_ms'] <= 0 <= v['max_ms'] for v in values))
    print('par posterior',sum(v['max_ms'] < 0 for v in values))
    print('última < 250',sum(v['ultima'] < 250 for v in values))
    print('última igual à posição na decisão',sum(v['ultima'] == v['decisao'] for v in values))
    cases = [v for v in values if v['min_ms'] > 0 and v['pos2'] < 250]
    print('par antes e segunda <250',len(cases))
    if cases:
        print('nesse recorte, medianas dos limites',*(median(v[k] for v in cases) for k in ('min_ms','max_ms')))
        print('nesse recorte, última <250',sum(v['ultima'] < 250 for v in cases))
        print('nesse recorte, par após início do acompanhamento',
              sum(v['max_ms'] < v['acompanhamento']-1 for v in cases))
    print('medianas descritivas com zero nos demais',
          *(med(v[k] if v in cases else 0 for v in values) for k in ('min_ms','max_ms')))

if __name__ == '__main__':
    main(sys.argv[1])
