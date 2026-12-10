"""Per-provider device authorization contract over loopback HTTP and TLS."""
import json
import ssl
import sys
import threading
from collections import Counter
from datetime import datetime, timedelta, timezone
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlsplit

FIXTURES = Path(__file__).parent / 'fixtures' / 'debrid-account'
COUNTS = Counter()
BARRIERS = {case: threading.Event() for case in ('inflightprofile', 'inflightcancel')}


class Server(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def respond(self, status, payload, headers=None):
        body = json.dumps(payload).encode()
        self.send_response(status)
        self.send_header('Content-Length', str(len(body)))
        self.send_header('Content-Type', 'application/json')
        for key, value in (headers or {}).items():
            self.send_header(key, value)
        self.end_headers()
        try:
            self.wfile.write(body)
        except (BrokenPipeError, ConnectionResetError):
            pass  # A concurrent cancellation might close the socket.

    def account(self, service, form):
        key = (form['apikey'][0] if service == 'pm' else
               self.headers['Authorization'].removeprefix('Bearer '))
        assert key in ('fixture-secret-account', 'fixture-secret-range', 'fixture-secret-invalid')
        COUNTS[('account', service, key)] += 1
        if key == 'fixture-secret-range':
            return self.respond(200, {'status': 'success', 'premium_until': 9223372036854774784})
        if key == 'fixture-secret-invalid':
            return self.respond(200, {'status': 'success', 'premium_until': 1e300})
        self.respond(200, json.loads((FIXTURES / f'{service}-active.json').read_text()))

    def start(self, service, case):
        if self.server.is_tls:
            COUNTS['tls-request'] += 1
        call = ('start', service, case)
        COUNTS[call] += 1
        if case == 'redirect':
            return self.respond(307, {}, {'Location': '/redirect-target'})
        if case == 'rate' and COUNTS[call] == 1:
            return self.respond(429, {}, {'Retry-After': '12'})
        timeout = 10 if case == 'timeout' else 60
        code = f'fixture-secret-device-{case}'
        url = {'ad': 'https://alldebrid.com/pin/?pin=ABCD',
               'rd': 'https://real-debrid.com/device', 'tb': 'https://torbox.app/oauth/device?app=Nuvio'}[service]
        if case == 'badurl':
            url = f'https://{urlsplit(url).hostname}@example.com/device'
        if service == 'rd':
            return self.respond(200, {'device_code': code, 'user_code': 'RD123', 'interval': 5,
                                      'expires_in': timeout, 'verification_url': url})
        if service == 'ad':
            return self.respond(200, {'status': 'success', 'data': {'check': code, 'pin': 'ABCD',
                                      'expires_in': timeout, 'user_url': url}})
        if case == 'longqr':
            url += 'A' * 140
        tb_data = {'device_code': code, 'code': '123456', 'interval': 0,
                   'verification_url': url, 'friendly_verification_url': 'https://tor.box/link'}
        if case == 'past_expiry':
            tb_data['expires_at'] = (datetime.now(timezone.utc) - timedelta(seconds=30)).strftime('%Y-%m-%dT%H:%M:%SZ')
        elif case == 'bad_expiry':
            tb_data['expires_at'] = 'not-a-timestamp'
        elif case != 'no_expiry':
            tb_data['expires_at'] = (datetime.now(timezone.utc) + timedelta(seconds=timeout)).isoformat()
        self.respond(200, {'success': True, 'error': None, 'data': tb_data})

    def poll(self, service, device):
        assert device.startswith('fixture-secret-device-')
        case = device.removeprefix('fixture-secret-device-')
        call = ('poll', service, case)
        COUNTS[call] += 1
        if case in BARRIERS:
            BARRIERS[case].set()
            threading.Event().wait(1)
        if case == 'rate' and COUNTS[call] == 1:
            return self.respond(429, {}, {'Retry-After': '12'})
        if case in ('expired', 'denied') or (case == 'success' and COUNTS[call] == 1):
            errors = {
                'rd': ('expired_token', 'access_denied', 'authorization_pending'),
                'ad': ('PIN_EXPIRED', 'PIN_INVALID', None),
                'tb': ('ITEM_NOT_FOUND', 'ACCESS_DENIED', 'DEVICE_CODE_NOT_USED'),
            }
            code = errors[service][{'expired': 0, 'denied': 1}.get(case, 2)]
            if service == 'ad':
                if code is None:
                    return self.respond(200, {'status': 'success', 'data': {'activated': False, 'expires_in': 54}})
                return self.respond(200, {'status': 'error', 'error': {'code': code, 'message': device}})
            return self.respond(404 if service == 'tb' and case == 'expired' else 403 if case == 'denied' else 400,
                                {'success': False, 'error': code, 'detail': device, 'data': None})
        if service == 'rd':
            return self.respond(200, {'client_id': 'fixture-secret&client', 'client_secret': 'fixture-secret+client-secret'})
        if service == 'ad':
            return self.respond(200, {'status': 'success', 'data': {'activated': True, 'apikey': 'fixture-secret-ad'}})
        self.respond(200, {'success': True, 'data': {'access_token': 'fixture-secret-tb', 'token_type': 'Bearer'}})

    def route(self):
        route = urlsplit(self.path)
        args = parse_qs(route.query)
        path = route.path
        form = {}
        if self.command == 'POST':
            data = self.rfile.read(int(self.headers['Content-Length'])).decode()
            form = json.loads(data) if self.headers['Content-Type'] == 'application/json' else parse_qs(data)
        accounts = {'/rest/1.0/user': 'rd', '/v1/api/user/me': 'tb', '/api/account/info': 'pm', '/v4/user': 'ad'}
        if path in accounts:
            assert self.command == ('POST' if accounts[path] == 'pm' else 'GET')
            return self.account(accounts[path], form)
        starts = {'/oauth/v2/device/code': ('rd', 'client_id'), '/v4.1/pin/get': ('ad', 'agent'),
                  '/v1/api/user/auth/device/start': ('tb', 'app')}
        if path in starts:
            assert self.command == 'GET'
            service, field = starts[path]
            if service == 'rd':
                assert args.pop('new_credentials') == ['yes']
            assert set(args) == {field}
            return self.start(service, args[field][0])
        if path == '/oauth/v2/device/credentials':
            assert self.command == 'GET' and args == {'client_id': args['client_id'], 'code': args['code']}
            device = args['code'][0]
            assert args['client_id'] == [device.removeprefix('fixture-secret-device-')]
            return self.poll('rd', device)
        if path == '/v4/pin/check':
            assert self.command == 'POST' and form == {'pin': ['ABCD'], 'check': form['check']}
            return self.poll('ad', form['check'][0])
        if path == '/v1/api/user/auth/device/token':
            assert self.command == 'POST' and set(form) == {'device_code'}
            return self.poll('tb', form['device_code'])
        if path == '/oauth/v2/token':
            assert self.command == 'POST'
            code = form.pop('code')[0]
            assert form == {'client_id': ['fixture-secret&client'], 'client_secret': ['fixture-secret+client-secret'],
                            'grant_type': ['http://oauth.net/grant_type/device/1.0']}
            assert code in ('fixture-secret-device-success', 'fixture-secret-rd-refresh')
            suffix = '-2' if code.endswith('refresh') else ''
            COUNTS[('token', code)] += 1
            return self.respond(200, {'access_token': 'fixture-secret-rd-access' + suffix,
                                      'refresh_token': 'fixture-secret-rd-refresh' + suffix,
                                      'expires_in': 3600, 'token_type': 'Bearer'})
        if path.startswith('/barrier/'):
            assert BARRIERS[path.split('/')[-1]].wait(4)
            return self.respond(200, {})
        if path == '/redirect-target':
            COUNTS['redirect-followed'] += 1
        if path == '/assert':
            assert not COUNTS['bad-request']
            for service in accounts.values():
                assert COUNTS[('account', service, 'fixture-secret-account')] == 1
            for service in ('rd', 'ad', 'tb'):
                assert COUNTS[('poll', service, 'success')] == 2
                for stopped in ('timeout', 'cancel', 'generation', 'badurl'):
                    assert COUNTS[('poll', service, stopped)] == 0
            assert COUNTS[('start', 'tb', 'rate')] == COUNTS[('poll', 'tb', 'rate')] == 2
            for edge in ('past_expiry', 'bad_expiry', 'no_expiry'):
                assert COUNTS[('start', 'tb', edge)] == 1 and COUNTS[('poll', 'tb', edge)] == 0
            assert COUNTS[('poll', 'tb', 'inflightcancel')] == COUNTS[('poll', 'tb', 'inflightprofile')] == 1
            assert COUNTS[('token', 'fixture-secret-device-success')] == 1
            assert COUNTS[('token', 'fixture-secret-rd-refresh')] == 1
            assert not COUNTS['redirect-followed'] and not COUNTS['tls-request']
            return self.respond(200, {})
        self.respond(404, {})

    def do_GET(self):
        try:
            self.route()
        except (AssertionError, KeyError, ValueError):
            COUNTS['bad-request'] += 1
            self.respond(500, {})

    do_POST = do_GET


http = ThreadingHTTPServer(('127.0.0.1', 0), Server)
http.is_tls = False
tls = ThreadingHTTPServer(('127.0.0.1', 0), Server)
tls.is_tls = True
ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
ctx.load_cert_chain(sys.argv[2], sys.argv[3])
tls.socket = ctx.wrap_socket(tls.socket, server_side=True)
threading.Thread(target=tls.serve_forever, daemon=True).start()
Path(sys.argv[1]).write_text(f'http://127.0.0.1:{http.server_port}\nhttps://127.0.0.1:{tls.server_port}\n')
http.serve_forever()
