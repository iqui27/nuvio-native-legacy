"""Repetição de sete ciclos, sem transcodificar. Exige o padrão sintético exato do ensaio."""
from pathlib import Path
from hashlib import sha256
from struct import unpack_from,pack
import json,sys
digest='a90c639d44abb28613fa604d995b23ec9d614407131dc1cc573f8d1177573f5a'
def u(b,i):return unpack_from('>I',b,i)[0]
def nums(items):return b''.join(pack('>I',i) for i in items)
def fix(b,i,n):return b[:i]+nums([n])+b[i+4:]
def chunks(data):
    i=0
    while i<len(data):
        n=u(data,i)
        assert 8<=n<=len(data)-i
        yield data[i+4:i+8],data[i+8:i+n]
        i+=n
def box(k,b):return nums([8+len(b)])+k+b
def samples(st):
    co=st[b'stco']; sc=st[b'stsc']; sz=st[b'stsz']
    assert not u(sz,4)
    sizes=[u(sz,12+4*i) for i in range(u(sz,8))]
    counts={u(sc,8+12*i):u(sc,12+12*i) for i in range(u(sc,4))}
    out=[];n=0
    for i in range(u(co,4)):
        p=u(co,8+4*i);n=counts.get(i+1,n)
        for j in range(n):
            z=sizes[len(out)];out.append((p,z));p+=z
    assert len(out)==len(sizes)
    return out
def timing(b):
    return [u(b,12+8*i) for i in range(u(b,4)) for _ in range(u(b,8+8*i))]
def remux(data):
    assert sha256(data).hexdigest()==digest
    top=dict(chunks(data));payload=top[b'mdat'];base=len(data)-len(payload)
    assert base==15150 and len(payload)==21658264
    def table(raw,video,start):
        st=dict(chunks(raw));original=samples(st)
        assert len(original)==(480 if video else 939)
        seq=[]
        for i in range(7):
            # AAC 48 kHz. 20 s = 937.5 quadros, priming único de 1024 amostras.
            chosen=original if video or i==0 else original[1:1+(937 if i%2 else 938)]
            seq.extend([(start+p-base+i*len(payload),n) for p,n in chosen])
        assert len(seq)==(3360 if video else 6564)
        if video:
            assert timing(st[b'stts'])==[512]*480
            st[b'stts']=nums([0,1,len(seq),512])
            c=st[b'ctts'];st[b'ctts']=nums([0,u(c,4)*7])+c[8:]*7
            ids=st[b'stss'];keys=[u(ids,8+4*i) for i in range(u(ids,4))]
            assert keys==list(range(1,481,24))
            st[b'stss']=nums([0,140]+[k+480*i for i in range(7) for k in keys])
            pts=sorted(i*512+off-1024 for i,off in enumerate(timing(st[b'ctts'])))
            assert pts==[i*512 for i in range(3360)]
        else:
            assert timing(st[b'stts'])==[1024]*938+[512]
            st[b'stts']=nums([0,2,len(seq)-1,1024,1,512])
            st[b'sbgp']=fix(st[b'sbgp'],12,len(seq))
        st[b'stsc']=nums([0,1,1,1,1])
        st[b'stsz']=nums([0,0,len(seq)]+[z for _,z in seq])
        st[b'stco']=nums([0,len(seq)]+[p for p,_ in seq])
        assert samples(st)==seq and all(p+z<=q for (p,z),(q,_) in zip(seq,seq[1:]))
        return b''.join(box(k,b)for k,b in st.items())
    def rebuild(raw,start,video=None):
        out=[]
        for typ,b in chunks(raw):
            if typ==b'trak':
                b=rebuild(b,start,b'vide' in dict(chunks(dict(chunks(b))[b'mdia']))[b'hdlr'])
            elif typ in (b'mdia',b'edts',b'minf'): b=rebuild(b,start,video)
            elif typ==b'stbl': b=table(b,video,start)
            elif typ in (b'mvhd',b'tkhd',b'elst'):
                i={b'mvhd':16,b'tkhd':20,b'elst':8}[typ]
                assert u(b,i)==960000
                if typ==b'elst':assert u(b,12)==1024
                b=fix(b,i,6720000)
            elif typ==b'mdhd':
                assert u(b,12)==(12288 if video else 48000)
                b=fix(b,16,1720320 if video else 6721024)
            out.append(box(typ,b))
        return b''.join(out)
    def prefix(pos):
        return box(b'ftyp',top[b'ftyp'])+box(b'moov',rebuild(top[b'moov'],pos))+box(b'free',b'')+nums([8+7*len(payload)])+b'mdat'
    start=len(prefix(0));head=prefix(start)
    assert len(head)==start
    h=sha256(head)
    for _ in range(7):h.update(payload)
    compact=head+payload
    meta=dict(original=digest,compact=sha256(compact).hexdigest(),sha256=h.hexdigest(),prefix=start,cycle=len(payload),full_bytes=start+7*len(payload),compact_bytes=len(compact))
    return compact,meta
if __name__=='__main__':
    compact,meta=remux(Path(sys.argv[1]).read_bytes())
    if len(sys.argv)>2:
        out=Path(sys.argv[2])
        with out.open('xb') as f:
            f.write(compact)
            for _ in range(6):f.write(compact[meta['prefix']:])
        assert sha256(out.read_bytes()).hexdigest()==meta['sha256']
    print(json.dumps(meta))
