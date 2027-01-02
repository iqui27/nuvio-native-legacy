#!/usr/bin/env python3
"""Native cache over parallel 4 MiB blocks: first byte, plain reading, cut block.

Each connection of the origin is paced, like a CDN that shares the line between
the lanes, so a block takes about one second."""
import http.server,re,subprocess,sys,threading,time,urllib.request
TOTAL=256*1024*1024
PATTERN=bytes(range(251))
BLOCK=4*1024*1024-1
lock=threading.Lock()
requests=[]
aborted=[]
cuts={}
run=0
def content(start,n):
    i=start%251
    return (PATTERN*((i+n+250)//251))[i:i+n]
class Origin(http.server.BaseHTTPRequestHandler):
    protocol_version='HTTP/1.1'
    def log_message(self,*a):pass
    def do_GET(self):
        # A connection left over from the previous case must not count in this one.
        path,_,mine=self.path.partition('?')
        m=re.fullmatch(r'bytes=(\d+)-(\d+)',self.headers.get('Range',''))
        start,end=int(m[1]),min(int(m[2]),TOTAL-1)
        if path=='/capped':end=min(end,start+1024*1024-1)
        with lock:
            requests.append((start,end))
            seen=cuts[start]=cuts.get(start,0)+1
        self.send_response(206);self.send_header('Content-Range',f'bytes {start}-{end}/{TOTAL}')
        self.send_header('Content-Length',str(end-start+1));self.end_headers()
        try:
            for at in range(start,end+1,65536):
                if path=='/cut' and end-start>255 and seen==1 and at-start>=1024*1024:
                    self.close_connection=True;return
                self.wfile.write(content(at,min(65536,end-at+1)));self.wfile.flush()
                time.sleep(.016)
        except (BrokenPipeError,ConnectionResetError):
            with lock:
                if mine==str(run):aborted.append(start)
class Server(http.server.ThreadingHTTPServer):
    daemon_threads=True
    def handle_error(self,*a):pass
server=Server(('127.0.0.1',0),Origin);threading.Thread(target=server.serve_forever,daemon=True).start()
origin=f'http://localhost:{server.server_port}'
def daemon(path):
    global run
    run+=1;path+=f'?{run}'
    requests.clear();aborted.clear();cuts.clear()
    p=subprocess.Popen([sys.argv[1],origin+path,'64',sys.argv[2],'0','3'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
    log=[]
    while True:
        line=p.stdout.readline();assert line,p.poll()
        log.append(line)
        if line.startswith('URL '):break
    def drain():
        for l in p.stdout:log.append(l)
    threading.Thread(target=drain,daemon=True).start()
    return p,line.strip()[4:],log
def close(p):
    p.stdin.write('q\n');p.stdin.flush();assert p.wait(timeout=8)==0
def open_at(url,start):
    return urllib.request.urlopen(urllib.request.Request(url,headers={'Range':f'bytes={start}-'}),timeout=15)
def read_equal(f,start,n):
    at=start
    while at<start+n:
        b=f.read(min(65536,start+n-at));assert b,('short',at)
        assert b==content(at,len(b)),('bytes differ',at)
        at+=len(b)

# The first bytes of a block reach the player while the rest still arrives.
p,url,log=daemon('/movie.mkv')
try:
    for start in [0,100*1024*1024+17]:
        begun=time.monotonic()
        with open_at(url,start) as f:
            read_equal(f,start,256*1024)
            ms=(time.monotonic()-begun)*1000
        assert ms<700,f'block held back: {ms:.0f} ms for the first 256 KiB at {start}'
        print(f'PASS first 256 KiB at {start}: {ms:.0f} ms',flush=True)
finally:close(p)

# Reading straight through downloads every block once and drops none.
p,url,log=daemon('/movie.mkv')
try:
    with open_at(url,0) as f:read_equal(f,0,48*1024*1024)
    with lock:blocks=[r for r in requests if r[1]-r[0]>255];lost=list(aborted)
    assert len(blocks)==len(set(blocks)),('block downloaded twice',sorted(blocks))
    assert not lost,('download thrown away',lost)
    assert not [l for l in log if l.startswith('[range-reset]')],[l for l in log if 'range-reset' in l]
    # A small jump back still comes from memory.
    before=len(blocks)
    with open_at(url,48*1024*1024-300*1024) as f:read_equal(f,48*1024*1024-300*1024,64*1024)
    with lock:again=[r for r in requests if r[1]-r[0]>255 and r[0]<44*1024*1024]
    assert len(again)==len(set(again)),'jump back downloaded an old block again'
    print(f'PASS 48 MiB in a row: {before} blocks, none twice, none dropped',flush=True)
finally:close(p)

# A block cut after the player already took its beginning: same bytes, no gap.
p,url,log=daemon('/cut')
try:
    with open_at(url,0) as f:read_equal(f,0,20*1024*1024)
    assert max(cuts.values())>=2,'fixture did not cut any block'
    print('PASS blocks cut half way: exact bytes after the retry',flush=True)
finally:close(p)

# An origin that answers less than asked: the rest of the block is not skipped.
p,url,log=daemon('/capped')
try:
    with open_at(url,0) as f:read_equal(f,0,20*1024*1024)
    print('PASS capped ranges: exact bytes',flush=True)
finally:close(p)

# A jump into a block already on its way keeps the blocks ahead of it.
p,url,log=daemon('/movie.mkv')
try:
    with open_at(url,0) as f:read_equal(f,0,200*1024)
    with lock:assert {r[0] for r in requests if r[1]-r[0]>255}>={BLOCK,2*BLOCK},requests
    with open_at(url,5*1024*1024) as f:read_equal(f,5*1024*1024,19*1024*1024)
    with lock:
        ahead=[r[0] for r in requests if r[1]-r[0]>255 and r[0]>=BLOCK]
        lost=[a for a in aborted if a>=BLOCK]
    assert len(ahead)==len(set(ahead)),('block downloaded twice after the jump',sorted(ahead))
    assert not lost,('download ahead thrown away',lost)
    assert not [l for l in log if l.startswith('[range-reset]')],[l for l in log if 'range-reset' in l]
    print(f'PASS jump into the next block: {len(ahead)} blocks ahead, none twice',flush=True)
finally:close(p)

# Jumps over blocks in flight.
p,url,log=daemon('/movie.mkv')
try:
    for start in [0,5*1024*1024+1,2*1024*1024+3,TOTAL-4096,1024,90*1024*1024,90*1024*1024+BLOCK-10]:
        n=min(200*1024,TOTAL-start)
        with open_at(url,start) as f:read_equal(f,start,n)
    print('PASS jumps: exact bytes',flush=True)
finally:close(p)
server.shutdown()
