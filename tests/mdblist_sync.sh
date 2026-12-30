#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-mdblist-sync.XXXXXX")
srv=
# O Bash 3.2 pode chamar EXIT com status zero após uma expansão inválida.
concluiu=0
finalizar_mdblist_sync() {
  if [ -n "$srv" ]; then
    kill "$srv" 2>/dev/null || true
    wait "$srv" 2>/dev/null || true
  fi
  rm -rf "$tmp"
  [[ $concluiu == 1 ]] || exit 1
}
trap finalizar_mdblist_sync EXIT
mkdir "$tmp/dados"
flags=(-O1 -g -std=gnu11 -Wall -Wextra -Werror -fsanitize=address,undefined
       -fno-sanitize-recover=all -fno-omit-frame-pointer -ffunction-sections -fdata-sections
       -DNV_MDBLIST_TESTE -Isrc -pthread)
link_flags=(-o "$tmp/teste")
case $(uname -s) in
  Darwin) link_flags+=(-Wl,-dead_strip) ;;
  Linux) link_flags+=(-Wl,--gc-sections -ldl -no-pie) ;;
esac
# GCC diagnostica um snprintf legado de dados.c fora do caminho exercitado.
dados_flags=("${flags[@]}")
macros=$("${CC:-cc}" -dM -E -x c /dev/null)
if [[ $macros == *'#define __GNUC__ '* && $macros != *'#define __clang__ '* ]]; then
  dados_flags+=(-Wno-format-truncation)
fi
"${CC:-cc}" "${dados_flags[@]}" -c src/dados.c -o "$tmp/dados.o"
"${CC:-cc}" "${flags[@]}" tests/mdblist_sync.c src/mdblist_sync.c src/mdbimport.c src/aiojson.c src/jsw.c \
  "$tmp/dados.o" src/rede.c src/redeurl.c "${link_flags[@]}"

python3 - "$tmp/port" "$tmp/in-flight" "$tmp/done" "$tmp/challenge" >"$tmp/server.log" 2>&1 <<'PY' &
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlsplit, parse_qs
import base64
import hashlib
import json
import sys
import time

port, in_flight, done, challenge = map(Path, sys.argv[1:])
when = '2026-11-01T12:34:56.123+00:00'
key = 'mock-key+&secret'
movie = {'imdb': 'tt0111161', 'tmdb': 278}
show = {'tvdb': 81189, 'kitsu': 440}
post_cases = iter([
    ('/sync/watched', {'movies': [{'ids': movie, 'watched_at': when}]}),
    ('/sync/watched', {'shows': [{'ids': show, 'watched_at': when}]}),
    ('/sync/watched', {'shows': [{'ids': show, 'seasons': [{'number': 0, 'watched_at': when}]}]}),
    ('/sync/watched', {'shows': [{'ids': show, 'seasons': [{'number': 0, 'episodes': [{'number': 3, 'watched_at': when}]}]}]}),
    ('/sync/watched', {'episodes': [{'ids': {'tmdb': 62085}, 'watched_at': when}]}),
    ('/sync/watched/remove', {'shows': [{'ids': show, 'seasons': [{'number': 0, 'episodes': [{'number': 3}]}]}]}),
    ('/sync/dropped', {'shows': [{'ids': show, 'dropped_at': when}]}),
    ('/sync/dropped/remove', {'shows': [{'ids': show}]}),
    ('/watchlist/items/add', {'movies': [{'ids': movie}]}),
    ('/watchlist/items/remove', {'movies': [{'ids': movie}]}),
    ('/scrobble/start', {'movie': {'ids': movie}, 'progress': 12.5, 'app_name': 'Nuvio'}),
    ('/scrobble/pause', {'show': {'ids': show, 'season': 2, 'episode': 4}, 'progress': 44.01, 'app_name': 'Nuvio'}),
    ('/scrobble/stop', {'show': {'ids': show, 'season': 2, 'episode': 4}, 'progress': 92, 'app_name': 'Nuvio'}),
])
access = ''
refresh = ''
renewals = 0
reauth = False
activities_auth = []
retry_body = None
retried = 0
slow = 0
revoked = []
inflight_events = []
playback_steps = iter(['full', 'error', 'retry', 'switch', 'reader'])
watch_pages = iter([
    (None, 'first'), ('page+/=', 'error'),
    (None, 'first'), ('page+/=', 'second'), ('end&=', 'last'),
    (None, 'changed'), ('page+/=', 'switch'),
])

class Handler(BaseHTTPRequestHandler):
    def log_message(self, *_):
        pass

    def reply(self, status, data=None, headers=None, raw=None):
        body = raw if raw is not None else (json.dumps(data).encode() if data is not None else b'')
        self.send_response(status)
        self.send_header('Content-Type', 'application/json')
        self.send_header('Content-Length', str(len(body)))
        for k, v in (headers or {}).items():
            self.send_header(k, v)
        self.end_headers()
        try:
            self.wfile.write(body)
        except (BrokenPipeError, ConnectionResetError):
            pass  # The profile-generation test cancels the request.

    def provider_auth(self, query):
        auth = self.headers.get('Authorization')
        if access:
            assert auth == 'Bearer ' + access and 'apikey' not in query
        else:
            assert auth is None and query.get('apikey') == [key]
        return auth

    def switch_profile(self):
        in_flight.touch()
        for _ in range(500):
            if not in_flight.exists():
                break
            time.sleep(0.01)
        assert not in_flight.exists()

    def do_GET(self):
        path = urlsplit(self.path)
        q = parse_qs(path.query)
        auth = self.provider_auth(q)
        cursor = q.get('cursor', [None])[0]
        if path.path == '/sync/last_activities':
            activities_auth.append(auth)
            self.reply(200, {name: when for name in ('watchlisted_at', 'watched_at',
                       'season_watched_at', 'episode_watched_at', 'server_time')} | {'rated_at': None})
        elif path.path == '/sync/watched':
            assert q['limit'] == ['2']
            if cursor in (None, 'next+/='):
                assert q['since'] == [when]
                assert '%2B00%3A00' in self.path
                if cursor is None:
                    self.reply(200, {'movies': [{'last_watched_at': when, 'movie': {'ids': movie}}],
                                     'pagination': {'next_cursor': 'next+/='}})
                else:
                    self.reply(200, {'episodes': [], 'pagination': {'next_cursor': None}})
            elif cursor == 'malformed':
                self.reply(200, raw=b'{"movies": [], "movies": []}')
            elif cursor == 'missing':
                self.reply(200, {'pagination': {'next_cursor': None}})
            elif cursor == 'bad-id':
                self.reply(200, {'movies': [{'movie': {'title': 'Missing IDs'}, 'watched_at': when}]})
            elif cursor == 'loop':
                self.reply(200, {'movies': [], 'pagination': {'next_cursor': 'loop'}})
            elif cursor == 'big':
                self.reply(200, raw=b' ' * (1024 * 1024 + 1))
            elif cursor == 'redirect':
                self.reply(302, headers={'Location': '/unexpected-redirect?apikey=' + key})
            elif cursor == 'echo':
                self.reply(403, {'error': key, 'access_token': 'mock-access-secret'})
            else:
                raise AssertionError(cursor)
        elif path.path == '/sync/dropped':
            assert q['since'] == [when] and q['limit'] == ['2']
            self.reply(200, {'shows': [{'show': {'ids': show}, 'dropped_at': when}]})
        elif path.path == '/watchlist/items' and q['limit'] == ['100']:
            expected, step = next(watch_pages)
            assert q.get('cursor') == ([expected] if expected else None)
            if step in ('first', 'changed'):
                ids = movie if step == 'first' else {'imdb': 'tt0000099'}
                self.reply(200, {'movies': [{'movie': {'ids': ids}}]},
                           {'X-Has-More': 'true', 'X-Next-Cursor': 'page+/='})
            elif step == 'error':
                self.reply(503)
            elif step == 'second':
                self.reply(200, {'movies': [{'imdb_id': movie['imdb']}],
                                 'shows': [{'show': {'ids': {'imdb': 'tt0903747'}}}]},
                           {'X-Has-More': 'true', 'X-Next-Cursor': 'end&='})
            else:
                if step == 'switch':
                    self.switch_profile()
                self.reply(200, {'movies': [{'imdb': 'tt0133093'}]}, {'X-Has-More': 'false'})
        elif path.path == '/watchlist/items':
            assert q['limit'] == ['2'] and cursor in (None, 'watch+/=')
            headers = {'X-Has-More': 'true', 'X-Next-Cursor': 'watch+/='} if cursor is None else {}
            self.reply(200, {'movies': [], 'shows': []}, headers)
        elif path.path == '/sync/playback':
            assert parse_qs(path.query, keep_blank_values=True) == {'apikey': [key]}
            step = next(playback_steps)
            if step == 'error':
                return self.reply(503)
            if step == 'switch':
                self.switch_profile()
            film = {'type': 'movie', 'movie': {'ids': movie}, 'progress': 13.5, 'paused_at': when}
            episode = {'type': 'episode', 'show': {'ids': {'imdb': 'tt0903747'}},
                       'episode': {'season': 2, 'number': 4}, 'progress': 44.01}
            other = dict(episode, episode={'season': 2, 'number': 5})
            self.reply(200, [film, episode, episode, other, dict(other, progress=55)])
        else:
            raise AssertionError(path.path)

    def oauth(self, path, body):
        global access, refresh, renewals
        assert self.headers.get('Authorization') is None
        assert self.headers['Content-Type'] == 'application/x-www-form-urlencoded'
        form = {k: v[0] for k, v in parse_qs(body.decode(), strict_parsing=True).items()}
        assert form.pop('client_id') == 'mock-client'
        if path == '/oauth/token/':
            grant = form.pop('grant_type')
            if grant == 'authorization_code':
                assert form.pop('redirect_uri') == 'http://127.0.0.1:9898/callback'
                verifier = form.pop('code_verifier')
                assert len(verifier) == 43 and all(c.isalnum() or c in '-_' for c in verifier)
                digest = hashlib.sha256(verifier.encode()).digest()
                assert base64.urlsafe_b64encode(digest).decode().rstrip('=') == challenge.read_text()
                code = form.pop('code')
                assert not form
                if code == 'bad-token':
                    self.reply(200, {'access_token': 'mock-access-secret\r\nX-Injected: yes'})
                    return
                assert code == 'mock-code+&secret'
                access, refresh = 'mock-access-secret', 'mock-refresh+&secret'
            else:
                assert grant == 'refresh_token' and form == {'refresh_token': refresh}
                renewals += 1
                access = f'mock-access-secret-{renewals}'
                if renewals == 1:
                    self.reply(200, {'access_token': access, 'token_type': 'Bearer',
                                     'scope': 'read write', 'expires_in': 2592000})
                    return
                refresh = f'mock-refresh+&secret-{renewals}'
            self.reply(200, {'access_token': access, 'refresh_token': refresh, 'token_type': 'Bearer',
                             'scope': 'write', 'expires_in': 2592000})
        elif path == '/oauth/introspect/':
            assert form == {'token': access, 'token_type_hint': 'access_token'}
            self.reply(200, {'active': True})
        elif path == '/oauth/revoke_token/':
            hint = form.pop('token_type_hint')
            assert form == {'token': refresh if hint == 'refresh_token' else access}
            revoked.append(hint)
            if hint == 'access_token':
                assert revoked == ['refresh_token', 'access_token'] and renewals == 2
                assert activities_auth[-3:] == ['Bearer mock-access-secret', 'Bearer mock-access-secret-1',
                                                'Bearer mock-access-secret-1']
                access = refresh = ''
                done.touch()
            self.reply(200)
        else:
            raise AssertionError(path)

    def do_POST(self):
        global retry_body, retried, slow, reauth
        url = urlsplit(self.path)
        wire = self.rfile.read(int(self.headers['Content-Length']))
        if url.path.startswith('/oauth/'):
            assert not url.query
            return self.oauth(url.path, wire)
        auth = self.provider_auth(parse_qs(url.query))
        assert self.headers['Content-Type'] == 'application/json'
        payload = json.loads(wire)
        title = payload.get('movies', [{}])[0].get('ids', {}).get('tmdb')
        movie_scrobble = payload.get('movie', {}).get('ids', {}).get('tmdb')
        if auth and title == 44:
            if not reauth:
                reauth = True
                return self.reply(401, {'error': 'expired'})
            assert renewals == 2 and auth == 'Bearer mock-access-secret-2'
            return self.reply(200, {'added': 1, 'existing': 0, 'not_found': 0})
        if url.path == '/scrobble/stop' and payload.get('show', {}).get('ids', {}).get('tmdb') == 45:
            return self.reply(200, {'action': 'stop', 'progress': payload['progress']})
        if movie_scrobble == 777:
            action = url.path.rsplit('/', 1)[1]
            inflight_events.append(f'{action}:777')
            if action == 'start':
                in_flight.touch()
                time.sleep(1.5)
            return self.reply(200, {'action': action, 'progress': payload['progress']})
        if title == 778 and url.path == '/watchlist/items/add':
            inflight_events.append('watchlist:778')
            return self.reply(200, {'added': 1, 'existing': 0, 'not_found': 0})
        if title == 410:
            return self.reply(410, {'error': 'gone'})
        if title == 42900:
            assert inflight_events == ['start:777', 'watchlist:778', 'stop:777']
            return self.reply(429, {'error': key}, {'Retry-After': '99999999'})
        if title in (42, 43, 44):
            assert url.path == '/watchlist/items/add'
            if title == 42:
                retried += 1
                if retried == 1:
                    retry_body = wire
                    return self.reply(429, {'error': key}, {'Retry-After': '2'})
                assert retried == 2 and wire == retry_body
            elif title == 43:
                assert retried == 2
            else:
                slow += 1
                if slow == 1:
                    in_flight.touch()
                    time.sleep(2)
                assert slow <= 2
            return self.reply(200, {'added': 1, 'existing': 0, 'not_found': 0})
        assert (url.path, payload) == next(post_cases)
        if url.path.startswith('/scrobble/'):
            return self.reply(200, {'action': url.path.rsplit('/', 1)[1], 'progress': payload['progress']})
        if url.path.startswith('/watchlist/'):
            return self.reply(200, {'added': 1, 'existing': 0, 'not_found': 0})
        self.reply(200, {'deleted' if url.path.endswith('/remove') else 'updated': {}})

with ThreadingHTTPServer(('127.0.0.1', 0), Handler) as server:
    port.write_text(str(server.server_port))
    server.serve_forever()
PY
srv=$!
for _ in $(seq 50); do [ -s "$tmp/port" ] && break; sleep 0.1; done
if [ ! -s "$tmp/port" ]; then cat "$tmp/server.log"; exit 1; fi
export no_proxy=127.0.0.1 NO_PROXY=127.0.0.1
if ! "$tmp/teste" "http://127.0.0.1:$(cat "$tmp/port")" "$tmp/dados" "$tmp/in-flight" "$tmp/challenge" >"$tmp/test.log" 2>&1; then
  cat "$tmp/test.log" "$tmp/server.log"; exit 1
fi
test -e "$tmp/done"
test ! -s "$tmp/server.log"
if grep -Eqi 'mock-(key|access|refresh|code|new-key)|apikey=|Authorization: Bearer' "$tmp/test.log" "$tmp/server.log"; then
  echo 'mdblist_sync: credencial apareceu no log' >&2; exit 1
else
  [[ $? == 1 ]] || exit 1
fi
grep -Fxq 'mdblist_sync: ok' "$tmp/test.log"
cat "$tmp/test.log"
concluiu=1
