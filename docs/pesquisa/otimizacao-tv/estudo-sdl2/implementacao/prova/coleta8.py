"""Coleta só o processo da cópia de laboratório. Não controla energia nem instala."""
from pathlib import Path
import os,sys,subprocess,re,time,struct,zlib,hashlib,json
from time import monotonic as rel
pkg='space.nuvio.nativelegacy.provasdl'
alvo=os.environ['ALVO']
pasta=Path(sys.argv[1])
assert __debug__
virt=alvo=='emulator-5586'
assert re.fullmatch(('avd' if virt else 'g08')+r'-[0-9]{2,3}',pasta.name) and pasta.parent==Path('.')
def comando(*args,tempo=8,obrig=True,binario=False):
    r=subprocess.run(['adb','-s',alvo,*args],timeout=tempo,stdout=subprocess.PIPE,stderr=subprocess.DEVNULL)
    if obrig and r.returncode: raise RuntimeError('falha ao executar etapa '+args[0])
    return r.stdout if binario else r.stdout.decode('utf-8','replace').strip()
def sh(*args,**kwargs): return comando('shell',*args,**kwargs)
def prop(k):return sh('getprop',k)
def processo():return sh('pidof','-s',pkg,obrig=False)
def dados(p):
    return comando('logcat','-d','--pid='+p,'-v','raw','-T',data,'-s','NuvioCena:I','*:S')
def filtrar(s):
    return [t for t in s.splitlines() if t.startswith(('[fid] ','[cena] '))]
def verificar_png(b):
    assert b.startswith(b'\x89PNG\r\n\x1a\n')
    i=8
    while i+12<=len(b):
        tam=int.from_bytes(b[i:i+4],'big')
        parte=b[i+4:i+8+tam]
        assert len(parte)==tam+4 and zlib.crc32(parte)==int.from_bytes(b[i+8+tam:i+12+tam],'big')
        i+=12+tam
        if parte[:4]==b'IEND':break
    assert i==len(b) and b[i-8:i-4]==b'IEND'
    return struct.unpack_from('>II',b,16)
TV='/data/local/tmp/nvprova-%02d.raw'
def png(b):
    # screencap sem -p: largura, altura, formato e espaço de cor (4 bytes cada), depois RGBA.
    w,h,f=struct.unpack_from('<III',b)
    assert f==1 and len(b)==16+w*h*4,'formato bruto inesperado'
    m=memoryview(b)[16:]
    linhas=b''.join(b'\0'+bytes(m[y*w*4:(y+1)*w*4]) for y in range(h))
    def parte(t,d):return struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
    return (b'\x89PNG\r\n\x1a\n'+parte(b'IHDR',struct.pack('>IIBBBBB',w,h,8,6,0,0,0))
            +parte(b'IDAT',zlib.compress(linhas,6))+parte(b'IEND',b''))
def capturar(n,p):
    # Na TCL, um adb por etapa ou comprimir PNG na TV passa dos 5 s da cena.
    # Por isso: um comando só, imagem bruta, e o PNG é feito aqui no fim.
    # As marcas são lidas depois da captura: sem "saiu n", ela terminou com a tela no ar.
    t=rel()
    s=sh("screencap "+TV%n+" && echo CAPTUROU; logcat -d --pid="+p+" -v raw -T '"+data+"' -s NuvioCena:I '*:S'; "
         "echo PID=$(pidof -s "+pkg+"); dumpsys window | grep mCurrentFocus=",tempo=12,obrig=False)
    took=round((rel()-t)*1000)
    linhas=s.splitlines()
    if 'CAPTUROU' not in linhas or 'PID='+p not in linhas:return None
    if '[fid] pronto '+str(n)+' ' not in s or '[fid] saiu '+str(n) in linhas:return None
    if not any('mCurrentFocus=' in k and pkg+'/' in k for k in linhas):return None
    return dict(indice=n,ms_captura=took)
def baixar(q):
    b=png(comando('exec-out','cat',TV%q['indice'],tempo=30,binario=True))
    w,h=verificar_png(b)
    arq='quadro-%02d.png'%q['indice']
    (pasta/arq).write_bytes(b)
    q.update(arq=arq,w=w,h=h,sha256=hashlib.sha256(b).hexdigest())
if virt:
    assert prop('ro.kernel.qemu')=='1'
    assert comando('emu','avd','name').splitlines()[0]=='NuvioFidelidadeQA'
else:
    assert prop('ro.product.device')=='G08' and prop('ro.product.brand')=='TCL' and prop('ro.product.cpu.abi')=='armeabi-v7a'
assert prop('ro.build.version.sdk')=='34'
assert not processo()
apk=sh('pm','path',pkg).removeprefix('package:')
assert apk.startswith('/data/app/') and '/'+pkg+'-' in apk and apk.endswith('/base.apk')
assert re.fullmatch(r'/data/app/[a-zA-Z0-9.~_=/+-]+/base.apk',apk)
sha=hashlib.sha256(Path('candidato.apk').read_bytes()).hexdigest()
assert sh('sha256sum',apk,tempo=25).split()[0]==sha
pasta.mkdir()
data=sh('date','+%m-%d_%H:%M:%S.000').replace('_',' ')
assert re.fullmatch(r'\d\d-\d\d \d\d:\d\d:\d\d\.000',data)
tipo=prop('ro.product.cpu.abi')
print('Início',pasta,tipo,flush=True)
execucao=sh('am','start','-W','-n',pkg+'/space.nuvio.nativelegacy.NuvioActivity',tempo=24)
if 'Error' in execucao or 'Exception' in execucao:raise RuntimeError('atividade recusada')
p=processo()
assert p.isdigit(),'sem processo de laboratório'
fim=rel()+165
ja=set()
telas=[]
linhas=[]
try:
    while rel()<fim:
        linhas=filtrar(dados(p))
        lista=[int(m.group(1)) for k in linhas if (m:=re.match(r'\[fid\] pronto (\d+) ',k))]
        if lista and lista[-1] not in ja:
            n=lista[-1]
            assert 0<=n<=10 and n not in ja
            ja.add(n)
            time.sleep(.21)
            quadro=None
            for j in range(2):
                if '[fid] saiu '+str(n) in filtrar(dados(p)):break
                quadro=capturar(n,p)
                if quadro:break
                time.sleep(.10)
            if quadro:telas.append(quadro)
            print(n,'captura '+str(quadro['ms_captura'])+' ms' if quadro else 'captura descartada',flush=True)
        if '[cena] fim' in linhas:break
        if '[cena] interrompida' in linhas:raise RuntimeError('intervenção externa')
        if processo()!=p:
            linhas=filtrar(dados(p))
            if '[cena] fim' not in linhas:
                err=comando('logcat','-d','--pid='+p,'-v','raw','-T',data,'-s','libc:F','DEBUG:F','AndroidRuntime:E','*:S',obrig=False)
                for l in err.splitlines():
                    if 'assertion' in l.lower() or 'Abort message:' in l or 'UnsatisfiedLinkError' in l:
                        print(l[-175:])
                raise RuntimeError('cena interrompida')
            break
        time.sleep(.22)
    for q in telas:baixar(q)
finally:
    for n in ja:sh('rm','-f',TV%n,obrig=False)
    (pasta/'marcas.txt').write_text('\n'.join(linhas)+'\n')
    (pasta/'arquivos.json').write_text(json.dumps(dict(abi=tipo,apk=sha,quadros=telas),indent=2)+'\n')
assert '[cena] fim' in linhas and lista==list(range(11))
assert all(' gl=0 ' in x for x in linhas if x.startswith('[fid] pronto'))
print('Fim',pasta,len(telas),'capturas',flush=True)
assert len(telas)==11
