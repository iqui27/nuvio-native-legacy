#!/usr/bin/env python3
import argparse, base64, json, os, shutil, subprocess, sys, time, urllib.request, urllib.error, zipfile
from pathlib import Path

TV_IP = os.environ.get('NUVIO_TV_IP', '192.168.1.32')
TV_PASS = os.environ.get('NUVIO_TV_PASS', 'alpine')
APP_ID = 'space.nuvio.native.legacy'
APPDIR = f'/media/developer/apps/usr/palm/applications/{APP_ID}'
DATA = f'{APPDIR}/.nuvio'
BRANCH = os.environ.get('NUVIO_C9_BRANCH', 'devin/1798590000-reta-final-corrida')
BACKEND = os.environ.get('NUVIO_LAB_BASE', 'https://ixhun-140-232-64-7.free.pinggy.net').rstrip('/')
TOKEN = 'lab.eyJzdWIiOiIwMDAwMDAwMC0wMDAwLTQwMDAtODAwMC0wMDAwMDAwMDAwMDkiLCJleHAiOjE5OTk5OTk5OTl9.dummy'
SESSION_TXT = TOKEN + '\n\n0\n'
ADDON_URL = BACKEND + '/addon/manifest.json'

def log(msg):
    print(msg, flush=True)
    LOG.append(msg)

def run(cmd, timeout=30, input=None, env=None, check=True):
    p = subprocess.run(cmd, input=input, text=True, errors='replace', capture_output=True, timeout=timeout, env=env)
    if check and p.returncode != 0:
        raise RuntimeError(f"comando falhou rc={p.returncode}: {' '.join(cmd)}\nstdout={p.stdout[-1000:]}\nstderr={p.stderr[-1500:]}")
    return p

def ssh(cmd, timeout=25, check=True):
    return run(['sshpass','-p',TV_PASS,'ssh','-o','StrictHostKeyChecking=no','-o','ProxyJump=none',f'root@{TV_IP}',cmd], timeout=timeout, check=check)

def scp_from(remote, local, timeout=30, check=True):
    return run(['sshpass','-p',TV_PASS,'scp','-o','StrictHostKeyChecking=no','-o','ProxyJump=none',f'root@{TV_IP}:{remote}',str(local)], timeout=timeout, check=check)

def shq(s):
    return "'" + s.replace("'", "'\\''") + "'"

def write_tv(path, content):
    b64 = base64.b64encode(content.encode()).decode()
    ssh(f"mkdir -p {DATA}; printf '%s' {shq(b64)} | base64 -d > {shq(path)}; chmod 666 {shq(path)}")

def launch():
    cmd = f'luna-send -n 1 -f luna://com.webos.applicationManager/launch \'{{"id":"{APP_ID}"}}\'\nexit\n'
    p = run(['nc','-w20',TV_IP,'23'], input=cmd, timeout=25, check=False)
    log('launch: ' + (p.stdout.strip() or p.stderr.strip() or 'sem resposta telnet'))

def launch_deeplink(url):
    payload = json.dumps({'id': APP_ID, 'params': {'contentTarget': url}}, separators=(',', ':'))
    cmd = 'luna-send -n 1 -f luna://com.webos.applicationManager/launch ' + shq(payload) + '\nexit\n'
    p = run(['nc','-w20',TV_IP,'23'], input=cmd, timeout=25, check=False)
    log('launch deeplink: ' + (p.stdout.strip() or p.stderr.strip() or 'sem resposta telnet'))

def kill_app():
    ssh('pidof nuvio-proto 2>/dev/null | xargs -r kill 2>/dev/null || true', check=False)
    time.sleep(2)

def inject(key, wait=0.7):
    ssh(f"printf '%s\\n' {shq(key)} > /tmp/nuvio-key; chmod 666 /tmp/nuvio-key")
    time.sleep(wait)

def shot(outdir, name):
    ssh('rm -f /tmp/nuvio-shot.bmp; printf "1\\n" > /tmp/nuvio-shot-req; chmod 666 /tmp/nuvio-shot-req')
    ok = False
    for _ in range(20):
        time.sleep(0.25)
        p = ssh('test -s /tmp/nuvio-shot.bmp', check=False)
        if p.returncode == 0:
            ok = True; break
    if not ok:
        log('AVISO: captura falhou em ' + name); return None
    bmp = outdir / (name + '.bmp')
    scp_from('/tmp/nuvio-shot.bmp', bmp)
    png = outdir / (name + '.png')
    if shutil.which('sips'):
        p = run(['sips','-s','format','png',str(bmp),'--out',str(png)], check=False)
        if p.returncode == 0 and png.exists():
            bmp.unlink(missing_ok=True)
            log('captura ' + png.name)
            return png
    log('captura ' + bmp.name)
    return bmp

def req_json(path, method='GET', body=None, auth=False, timeout=20):
    data = None
    headers = {'User-Agent':'nuvio-c9-validation/1'}
    if auth: headers['Authorization'] = 'Bearer ' + TOKEN
    if body is not None:
        data = json.dumps(body).encode()
        headers['Content-Type'] = 'application/json'
    r = urllib.request.Request(BACKEND + path, data=data, headers=headers, method=method)
    try:
        with urllib.request.urlopen(r, timeout=timeout) as x:
            return x.status, json.loads(x.read().decode() or '{}')
    except urllib.error.HTTPError as e:
        try: payload = json.loads(e.read().decode() or '{}')
        except Exception: payload = {}
        return e.code, payload

def latest():
    st, js = req_json('/lab/ultimo-codigo', auth=True)
    if st != 200: raise RuntimeError(f'/lab/ultimo-codigo HTTP {st}: {js}')
    return js

def wait_code(timeout=20, not_code=None):
    end = time.time() + timeout
    last = None
    while time.time() < end:
        last = latest()
        c = last.get('codigo')
        if c and c != not_code and last.get('estado') == 'disponivel': return last
        time.sleep(0.7)
    raise RuntimeError('não apareceu código disponível; último=' + json.dumps(last, ensure_ascii=False))

def resgatar(codigo, nome):
    st, js = req_json('/v1/companion/parear/resgatar', method='POST', body={'codigo':codigo,'nomeCel':nome})
    if st != 200 or not js.get('ok'):
        raise RuntimeError(f'resgatar HTTP {st}: {js}')
    return js

def cel_sessao(cred):
    return req_json('/v1/companion/celular/sessao', method='POST', body={k:cred[k] for k in ('tvId','celId','celSegredo')})

def cel_desconectar(cred):
    return req_json('/v1/companion/celular/desconectar', method='POST', body={k:cred[k] for k in ('tvId','celId','celSegredo')})

def prepare_repo(base_repo, outdir):
    wt = outdir / 'worktree'
    if base_repo and Path(base_repo).exists():
        log('fetch no repositório existente')
        run(['git','-C',base_repo,'fetch','origin',BRANCH], timeout=120)
        run(['git','-C',base_repo,'worktree','add','--detach',str(wt),'origin/' + BRANCH], timeout=120)
    else:
        log('clonando repositório')
        run(['git','clone','--branch',BRANCH,'--single-branch','https://github.com/iqui27/nuvio-native-legacy.git',str(wt)], timeout=600)
    return wt

def inject_lab_addon(wt):
    art = Path(wt) / 'deploy' / 'app' / 'art'
    art.mkdir(parents=True, exist_ok=True)
    linha = 'C9 Lab\t' + ADDON_URL + '\t1\t1\t1\n'
    arq = art / 'addons.txt'
    atual = arq.read_text() if arq.exists() else ''
    if ADDON_URL not in atual:
        arq.write_text(atual + linha)
    log('addon sintético injetado apenas na build de validação: ' + ADDON_URL)

def build_deploy(wt, outdir):
    log('build/deploy ARM iniciado; isso pode levar vários minutos')
    env = os.environ.copy()
    env['NUVIO_PROPERTIES'] = '/Volumes/ExternalSSD/nuvio-config/local.properties'
    env['NUVIO_TV_IP'] = TV_IP
    env['NUVIO_TV_PASS'] = TV_PASS
    env['NUVIO_SSH_OPTS'] = '-o ProxyJump=none'
    with open(outdir/'build-deploy.log','w') as f:
        p = subprocess.run(['bash','tools/arm.sh'], cwd=wt, env=env, stdout=f, stderr=subprocess.STDOUT, text=True, timeout=3600)
    if p.returncode != 0:
        raise RuntimeError('build/deploy falhou; veja build-deploy.log no pacote')
    log('build/deploy ARM PASS')

def configure_lab(outdir):
    log('backup/configuração do laboratório na C9')
    ssh('rm -f /tmp/nuvio-companion-backup.tgz; cd ' + shq(DATA) + ' 2>/dev/null && FILES=$(ls nuvio-backend.txt sessao.txt companion-convite-21.txt companion-tv*.txt companion-ativo*.txt companion-tv-trakt*.txt 2>/dev/null) && test -n "$FILES" && tar czf /tmp/nuvio-companion-backup.tgz $FILES 2>/dev/null || true', check=False)
    backup_local = Path('/tmp/nuvio-c9-backup-config-' + time.strftime('%Y%m%d-%H%M%S') + '.tgz')
    scp_from('/tmp/nuvio-companion-backup.tgz', backup_local, check=False)
    log('backup local da configuração original: ' + str(backup_local) + ' (não entra no ZIP)')
    kill_app()
    write_tv(f'{DATA}/nuvio-backend.txt', BACKEND + '\n')
    write_tv(f'{DATA}/sessao.txt', SESSION_TXT)
    ssh('test -f ' + shq(APPDIR) + '/art/nuvem.txt && cp ' + shq(APPDIR) + '/art/nuvem.txt /tmp/nuvio-nuvem-before.txt || rm -f /tmp/nuvio-nuvem-before.txt', check=False)
    write_tv(f'{APPDIR}/art/nuvem.txt', BACKEND + '\nlab-anon\n' + BACKEND + '\n')
    ssh('rm -f ' + shq(DATA) + '/companion-convite-21.txt ' + shq(DATA) + '/companion-tv*.txt ' + shq(DATA) + '/companion-ativo*.txt ' + shq(DATA) + '/companion-tv-trakt*.txt /tmp/nuvio-key /tmp/nuvio-shot-req /tmp/nuvio-shot.bmp; touch /tmp/nuvio-key /tmp/nuvio-shot-req; chmod 666 /tmp/nuvio-key /tmp/nuvio-shot-req')
    # Limpa vínculos antigos do laboratório.
    req_json('/lab/reset', method='POST', body={}, auth=True)
    launch()
    time.sleep(6)

def restore_original():
    log('restaurando configuração original da TV')
    kill_app()
    ssh('cd /tmp 2>/dev/null; test -s /tmp/nuvio-companion-backup.tgz && tar xzf /tmp/nuvio-companion-backup.tgz -C ' + shq(DATA) + ' 2>/dev/null || true; test -f /tmp/nuvio-nuvem-before.txt && cp /tmp/nuvio-nuvem-before.txt ' + shq(APPDIR) + '/art/nuvem.txt || rm -f ' + shq(APPDIR) + '/art/nuvem.txt', check=False)
    launch()

def lab_mode(modo):
    st, js = req_json('/lab/' + modo, method='POST', body={}, auth=True)
    log('modo laboratório ' + modo + ': HTTP ' + str(st))
    return st

def pergunta_sim(texto):
    try:
        r = input(texto + ' [s/N] ').strip().lower()
    except EOFError:
        return False
    return r.startswith('s')

def validate_player_translation(outdir, step):
    if os.environ.get('NUVIO_C9_MEDIA', '1') in ('0', 'nao', 'não', 'no'):
        step('validação player/tradução', True, 'pulada por NUVIO_C9_MEDIA=0')
        return
    print('\n=== Player/tradução IA no laboratório ===', flush=True)
    print('O addon C9 Lab já vai nesta build. Vou abrir a ficha tt99000909 diretamente.', flush=True)
    inject('abrir:tt99000909', wait=4.0)
    shot(outdir, '20-ficha-c9-lab')
    print('Na TV: escolha a fonte "C9 Lab 720p", reproduza e escolha a legenda externa eng.', flush=True)
    print('Deixe a legenda original inglesa aparecendo; ainda NÃO ative a tradução.', flush=True)
    input('Pressione Enter quando a legenda inglesa estiver visível...')
    shot(outdir, '21-legenda-ingles')
    lab_mode('ok')
    print('Agora abra Legendas → Traduzir para português e confirme os consentimentos.', flush=True)
    input('Pressione Enter cerca de 15 s depois de confirmar a tradução...')
    shot(outdir, '22-traducao-ok')
    oktrad = pergunta_sim('Apareceu a segunda faixa em português sem remover a original?')
    step('tradução IA em modo ok', oktrad, 'captura 22; resposta do operador')

    print('\nTeste 503: volte ao início do vídeo/feche e reabra a reprodução.', flush=True)
    input('Pressione Enter imediatamente ANTES de ativar a tradução nesta nova reprodução...')
    lab_mode('503')
    print('Ative a tradução agora.', flush=True)
    input('Pressione Enter depois de esperar a resposta/indicação...')
    shot(outdir, '23-traducao-503')
    ok503 = pergunta_sim('O erro 503 apareceu como indisponível e a legenda original continuou?')
    step('503 preserva legenda original', ok503, 'captura 23; resposta do operador')

    print('\nTeste 429: repita em nova reprodução; este modo fica por último por causa do Retry-After.', flush=True)
    input('Pressione Enter imediatamente ANTES de ativar a tradução nesta nova reprodução...')
    lab_mode('429')
    print('Ative a tradução agora.', flush=True)
    input('Pressione Enter depois de esperar a resposta/indicação...')
    shot(outdir, '24-traducao-429')
    ok429 = pergunta_sim('O erro 429 apareceu como limite e a legenda original continuou?')
    step('429 preserva legenda original', ok429, 'captura 24; resposta do operador')
    lab_mode('ok')


def validate_deeplink(outdir, step):
    if os.environ.get('NUVIO_C9_DEEPLINK', '1') in ('0', 'nao', 'não', 'no'):
        step('deep link webOS assíncrono na C9', True, 'pulado por NUVIO_C9_DEEPLINK=0')
        return
    print('\n=== Deep link webOS assíncrono (#1554/#1552) ===', flush=True)
    if not pergunta_sim('Quer validar agora o deep link de série nesta mesma build?'):
        step('deep link webOS assíncrono na C9', True, 'pulado pelo operador')
        return
    print('Vou relançar o app frio com Breaking Bad T2E5. Como não há fonte real desse episódio no laboratório,', flush=True)
    print('o esperado é abrir a página certa e tentar/focar a reprodução de T2E5, mesmo que falte fonte no fim.', flush=True)
    input('Pressione Enter para relançar pelo deep link...')
    kill_app()
    launch_deeplink('nuvio-legacy://play/series/tt0903747/2/5')
    time.sleep(10)
    shot(outdir, '14-deeplink-inicial')
    time.sleep(10)
    shot(outdir, '15-deeplink-descoberto')
    okpag = pergunta_sim('O app abriu Breaking Bad pelo deep link, em vez de cair na Home?')
    okep = pergunta_sim('Ele chegou a T2E5 ou a uma tentativa de reproduzir esse episódio?')
    step('deep link webOS abre série fria', okpag, 'capturas 14/15; resposta do operador')
    step('deep link preserva temporada/episódio após descoberta', okep, 'capturas 14/15; resposta do operador')
    kill_app(); launch(); time.sleep(6)


def validate_pagina_corrida(outdir, step):
    if os.environ.get('NUVIO_C9_CORRIDA', '1') in ('0', 'nao', 'não', 'no'):
        step('Página corrida na C9', True, 'pulada por NUVIO_C9_CORRIDA=0')
        return
    print('\n=== Página corrida (#1547) ===', flush=True)
    if not pergunta_sim('Quer validar agora a Página corrida nesta mesma build?'):
        step('Página corrida na C9', True, 'pulada pelo operador')
        return
    print('Na TV: abra Ajustes, encontre "Estilo de página" e selecione "Página corrida".', flush=True)
    print('Depois abra um título de filme com bastante metadado. Se preferir série, também vale.', flush=True)
    input('Pressione Enter quando a primeira tela da Página corrida estiver aberta...')
    shot(outdir, '40-corrida-hero')
    print('Use Baixo/Cima para percorrer várias telas, inclusive Avaliações e uma tela com muitas imagens se aparecer.', flush=True)
    input('Pressione Enter numa tela intermediária...')
    shot(outdir, '41-corrida-meio')
    print('Continue até uma tela inferior e depois use Voltar até retornar sem prender foco.', flush=True)
    input('Pressione Enter depois de voltar...')
    shot(outdir, '42-corrida-voltar')
    ok = pergunta_sim('A navegação ficou fluida, sem foco preso, erro visual grave ou lentidão clara?')
    step('Página corrida navega e volta na C9', ok, 'capturas 40–42; resposta do operador')


def validate_avatar_studio(outdir, step):
    if os.environ.get('NUVIO_C9_AVATAR', '1') in ('0', 'nao', 'não', 'no'):
        step('Avatar Studio paginado na C9', True, 'pulado por NUVIO_C9_AVATAR=0')
        return
    print('\n=== Avatar Studio paginado (#1543) ===', flush=True)
    if not pergunta_sim('Quer validar agora o Avatar Studio nesta mesma build?'):
        step('Avatar Studio paginado na C9', True, 'pulado pelo operador')
        return
    print('Abra Perfil/Avatar Studio na TV.', flush=True)
    input('Pressione Enter quando estiver dentro do Studio...')
    shot(outdir, '30-avatar-studio')
    print('Vá para a aba Rosto e confira a grade paginada.', flush=True)
    input('Pressione Enter na aba Rosto...')
    shot(outdir, '31-avatar-rosto-pagina')
    print('Use a navegação horizontal na borda para trocar de página.', flush=True)
    input('Pressione Enter depois de ir e voltar de página...')
    shot(outdir, '32-avatar-rosto-outra-pagina')
    print('Repita rapidamente em Óculos se possível.', flush=True)
    input('Pressione Enter na aba Óculos...')
    shot(outdir, '33-avatar-oculos')
    ok = pergunta_sim('A paginação apareceu e a navegação ficou fluida/sem travamento?')
    step('Avatar Studio paginado na C9', ok, 'capturas 30–33; resposta do operador')

def validate(outdir):
    result = {'backend': BACKEND, 'etapas': []}
    def step(nome, ok, extra=None):
        result['etapas'].append({'nome':nome,'ok':bool(ok),'extra':extra})
        log(('PASS ' if ok else 'FAIL ') + nome + ((' — ' + str(extra)) if extra else ''))

    shot(outdir, '01-inicio')
    # Abre o convite/pareamento sem assumir se antes havia seletor de perfil.
    info = latest()
    for tentativa in range(3):
        if info.get('codigo') and info.get('estado') == 'disponivel': break
        inject('ok', wait=1.8)
        info = latest()
    if not (info.get('codigo') and info.get('estado') == 'disponivel'):
        shot(outdir, '02-sem-codigo')
        raise RuntimeError('QR/código Companion não apareceu depois de abrir o convite')
    shot(outdir, '02-qrcode')
    step('QR/código inicial apareceu', True, {'codigo':info.get('codigo'),'estado':info.get('estado')})

    # Recusa: resgata o primeiro código e usa o botão padrão (coluna 0).
    cred1 = resgatar(info['codigo'], 'C9-Teste-Recusa')
    time.sleep(2.2)
    pend = latest()
    shot(outdir, '03-pedido-recusa')
    inject('ok', wait=1.5)  # coluna 0 = recusar
    shot(outdir, '04-recusado')
    st, sess = cel_sessao(cred1)
    step('recusa impede sessão do celular', st == 403, {'http':st,'resposta':sess})

    # Reemite um código novo a partir do estado recusado.
    info2 = None
    for tentativa in range(3):
        inject('ok', wait=1.8)
        try:
            info2 = wait_code(timeout=5, not_code=info.get('codigo'))
            break
        except Exception:
            pass
    if not info2:
        info2 = wait_code(timeout=15, not_code=info.get('codigo'))
    shot(outdir, '05-qrcode-reemitido')
    step('reemissão gera código novo', info2.get('codigo') != info.get('codigo'), {'codigo':info2.get('codigo')})

    # Aceite: move para a coluna 1 e confirma na TV.
    cred2 = resgatar(info2['codigo'], 'C9-Teste-Aceite')
    time.sleep(2.2)
    shot(outdir, '06-pedido-aceite')
    inject('right', wait=0.7)
    inject('ok', wait=2.5)
    shot(outdir, '07-apos-aceite')
    st, sess2 = cel_sessao(cred2)
    step('aceite ativa sessão do celular', st == 200 and sess2.get('estado') == 'ativo', {'http':st,'estado':sess2.get('estado')})

    # Reinício da TV/app: vínculo continua ativo e a sessão do celular reconecta.
    inject('ok', wait=1.0)  # fecha a confirmação quando o foco já estiver em Fechar
    kill_app(); launch(); time.sleep(7)
    shot(outdir, '08-reinicio-home')
    st, sess3 = cel_sessao(cred2)
    step('reconexão após reiniciar app', st == 200 and sess3.get('estado') == 'ativo', {'http':st,'estado':sess3.get('estado')})

    # Revogação pelo celular.
    st, disc = cel_desconectar(cred2)
    step('revogação pelo celular aceita', st == 200 and disc.get('ok') == 1, {'http':st,'resposta':disc})
    time.sleep(2)
    st, sess4 = cel_sessao(cred2)
    step('revogação invalida nova sessão', st == 403, {'http':st,'resposta':sess4})
    shot(outdir, '09-apos-revogacao')

    # Smoke físico da Dock incluída na mesma build candidata (#1540): abre pela
    # tecla azul, captura o painel e volta. O log completo vai junto para FPS.
    kill_app(); launch(); time.sleep(6)
    shot(outdir, '10-home-antes-dock')
    inject('azul', wait=0.35)
    shot(outdir, '11-dock-abrindo')
    time.sleep(4)
    shot(outdir, '12-dock-aberta')
    inject('back', wait=0.8)
    shot(outdir, '13-depois-dock')
    plog = ssh('tail -160 /tmp/nuvio.log 2>/dev/null || true', check=False)
    (outdir/'nuvio-log-final.txt').write_text(plog.stdout)
    okdock = pergunta_sim('A Dock abriu, ficou fluida e voltou sem erro visual/travamento?')
    step('Dock abre e volta na C9', okdock, 'capturas 11/12/13; resposta do operador; ver nuvio-log-final.txt')

    validate_deeplink(outdir, step)
    validate_pagina_corrida(outdir, step)
    validate_avatar_studio(outdir, step)
    validate_player_translation(outdir, step)
    plog = ssh('tail -240 /tmp/nuvio.log 2>/dev/null || true', check=False)
    (outdir/'nuvio-log-final.txt').write_text(plog.stdout)

    ok = all(x['ok'] for x in result['etapas'])
    result['veredito'] = 'PASS' if ok else 'FAIL'
    (outdir/'resultado.json').write_text(json.dumps(result, indent=2, ensure_ascii=False))
    return result

def package(outdir):
    zip_path = Path(str(outdir) + '.zip')
    with zipfile.ZipFile(zip_path, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        for p in sorted(outdir.iterdir()):
            if p.is_file(): z.write(p, p.name)
    return zip_path

def main():
    global LOG
    LOG = []
    ap = argparse.ArgumentParser()
    ap.add_argument('--repo', default='/tmp/nuvio-1429-latest')
    ap.add_argument('--skip-build', action='store_true')
    args = ap.parse_args()
    ts = time.strftime('%Y%m%d-%H%M%S')
    outdir = Path(f'/tmp/nuvio-c9-companion-{ts}')
    outdir.mkdir(parents=True, exist_ok=True)
    try:
        for exe in ['sshpass','git','python3','nc']:
            if not shutil.which(exe): raise RuntimeError('falta executável: ' + exe)
        ssh('true', timeout=8)
        wt = prepare_repo(args.repo, outdir)
        inject_lab_addon(wt)
        if not args.skip_build: build_deploy(wt, outdir)
        configure_lab(outdir)
        result = validate(outdir)
    except Exception as e:
        result = {'veredito':'FAIL','erro':str(e)}
        (outdir/'resultado.json').write_text(json.dumps(result, indent=2, ensure_ascii=False))
        log('ERRO: ' + str(e))
    finally:
        try: restore_original()
        except Exception as e: log('AVISO: restauração original falhou: ' + str(e))
        (outdir/'validacao.log').write_text('\n'.join(LOG) + '\n')
        zp = package(outdir)
        print('\nPACOTE_DE_EVIDENCIA=' + str(zp), flush=True)
        print('ANEXE ESTE ZIP AQUI NA CONVERSA.', flush=True)
        sys.exit(0 if result.get('veredito') == 'PASS' else 1)

if __name__ == '__main__': main()
