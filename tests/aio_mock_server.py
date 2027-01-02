#!/usr/bin/env python3
"""Full AIOStreams v2.38.1 stdlib mock HTTP/HTTPS server for offline tests and dev slots.

Never logs passwords, cookies, Authorization headers, API keys, or private URLs.
"""
import argparse
import base64
import copy
import hmac
import http.server
import json
import os
import secrets
import signal
import ssl
import subprocess
import sys
import tempfile
import threading
import urllib.parse


DEFAULT_STATUS_SERVICES = [
    {
        "id": "torbox",
        "name": "TorBox",
        "credentials": [{"id": "apiKey", "name": "API Key", "type": "password", "secret": True}],
    },
    {
        "id": "realdebrid",
        "name": "Real-Debrid",
        "credentials": [{"id": "apiKey", "name": "API Key", "type": "password", "secret": True}],
    },
    {
        "id": "alldebrid",
        "name": "AllDebrid",
        "credentials": [{"id": "apiKey", "name": "API Key", "type": "password", "secret": True}],
    },
    {
        "id": "easynews",
        "name": "Easynews",
        "credentials": [
            {"id": "username", "name": "Username", "type": "string", "secret": False},
            {"id": "password", "name": "Password", "type": "password", "secret": True},
        ],
    },
]

DEFAULT_MARKETPLACE_PRESETS = [
    {
        "type": "torrentio",
        "name": "Torrentio",
        "description": "Public torrent scraper preset",
        "category": "Debrid",
        "builtin": True,
        "supportedServices": ["realdebrid", "torbox", "alldebrid"],
        "supportedResources": ["stream"],
        "options": [
            {"id": "showStatistics", "name": "Show Stats", "description": "Emit stats", "type": "boolean", "default": "false"},
            {"id": "qualityMode", "name": "Quality Mode", "description": "Filter mode", "type": "select", "default": "balanced", "options": ["balanced", "strict", "relaxed"]},
            {"id": "maxPerRes", "name": "Max per Resolution", "description": "Limit per res", "type": "number", "default": "5", "min": 1, "max": 50},
            {"id": "apiKey", "name": "Addon Key", "description": "Secret key", "type": "password", "secret": True},
        ],
    },
    {
        "type": "comet",
        "name": "Comet",
        "description": "Fast Stremio torrent/debrid addon",
        "category": "Debrid",
        "builtin": True,
        "supportedServices": ["realdebrid", "torbox"],
        "supportedResources": ["stream"],
        "options": [],
    },
    {
        "type": "mediafusion",
        "name": "MediaFusion",
        "description": "Catalogs and multi-debrid streams",
        "category": "Catalogs",
        "builtin": True,
        "supportedServices": ["realdebrid", "torbox"],
        "supportedResources": ["stream", "catalog"],
        "options": [],
    },
]


class AioMockState:
    def __init__(self, fixture_path=None, disable_sessions=False, force_429_once=False,
                 require_auth=True, state_file=None, force_proxy=False):
        self.lock = threading.Lock()
        self.disable_sessions = disable_sessions
        self.force_429_remaining = 1 if force_429_once else 0
        self.require_auth = require_auth
        self.state_file = state_file
        self.force_proxy = force_proxy
        self.next_uuid_num = 100
        self.users = {}
        self.sessions = {}  # cookie_token -> uuid
        self.request_counts = {}

        base_ud = {
            "presets": [
                {"type": "torrentio", "instanceId": "0", "enabled": True, "options": {"name": "Torrentio", "timeout": 15000, "resources": ["stream"]}},
            ],
            "services": [{"id": "torbox", "enabled": True, "credentials": {}}],
            "excludeUncached": False,
            "sortCriteria": {"global": [{"key": "cached", "direction": "desc"}, {"key": "resolution", "direction": "desc"}]},
            "formatter": {"id": "gdrive"},
            "catalogModifications": [],
            "mergedCatalogs": [],
        }
        if fixture_path and os.path.exists(fixture_path):
            with open(fixture_path, "r", encoding="utf-8") as fh:
                doc = json.load(fh)
            ud = doc.get("data", {}).get("userData", doc)
            if isinstance(ud, dict):
                base_ud = ud

        self.users["mock-uuid-1"] = {
            "password": "mock-password-1",
            "userData": copy.deepcopy(base_ud),
            "parentConfig": None,
            "variants": [{"name": "4K TV"}],
        }
        if self.state_file and os.path.exists(self.state_file):
            try:
                with open(self.state_file, "r", encoding="utf-8") as fh:
                    saved = json.load(fh)
                if isinstance(saved, dict) and "users" in saved:
                    self.users = saved["users"]
            except Exception:
                pass

    def _persist(self):
        if not self.state_file:
            return
        tmp = f"{self.state_file}.tmp"
        with open(tmp, "w", encoding="utf-8") as fh:
            json.dump({"users": self.users}, fh)
        os.replace(tmp, self.state_file)

    def authenticate(self, headers):
        if not self.require_auth:
            return "mock-uuid-1"
        cookie_hdr = headers.get("Cookie", "")
        for part in cookie_hdr.split(";"):
            part = part.strip()
            if part.startswith("aiostreams.config-session="):
                tok = part.split("=", 1)[1].strip()
                uid = self.sessions.get(tok)
                if uid and uid in self.users:
                    return uid
        auth_hdr = headers.get("Authorization", "")
        if auth_hdr.startswith("Basic "):
            try:
                raw = base64.b64decode(auth_hdr[6:].strip()).decode("utf-8", "strict")
                uid, pw = raw.split(":", 1)
                rec = self.users.get(uid)
                if rec and hmac.compare_digest(rec["password"], pw):
                    return uid
            except Exception:
                return None
        return None


class _Handler(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, fmt, *args):
        # Suppress default BaseHTTPRequestHandler stderr logging so private URLs/tokens are never echoed.
        pass

    def _clean_path(self):
        parsed = urllib.parse.urlsplit(self.path)
        p = parsed.path
        for prefix in ("/aio", "/proxy/aio"):
            if p.startswith(prefix + "/"):
                p = p[len(prefix):]
        parts = [seg for seg in p.split("/") if seg]
        if len(parts) >= 3 and parts[0] == "stremio":
            p = "/" + "/".join(parts[3:]) if len(parts) > 3 else "/"
        return p, urllib.parse.parse_qs(parsed.query)

    def _read_json(self):
        n = int(self.headers.get("Content-Length", "0") or "0")
        if n <= 0 or n > 4 * 1024 * 1024:
            return None
        raw = self.rfile.read(n)
        try:
            return json.loads(raw.decode("utf-8"))
        except Exception:
            return None

    def _send_json(self, status, obj, extra_headers=None):
        body = json.dumps(obj, ensure_ascii=False).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(body)))
        if extra_headers:
            for k, v in extra_headers:
                self.send_header(k, v)
        self.end_headers()
        self.wfile.write(body)

    def _maybe_429(self):
        st = self.server.mock_state
        with st.lock:
            if st.force_429_remaining > 0:
                st.force_429_remaining -= 1
                self._send_json(429, {"success": False, "error": "rate_limited"}, [("Retry-After", "5")])
                return True
        return False

    def do_GET(self):
        path, qs = self._clean_path()
        st = self.server.mock_state
        with st.lock:
            st.request_counts[f"GET {path}"] = st.request_counts.get(f"GET {path}", 0) + 1
        if self._maybe_429():
            return

        if path == "/manifest.json" or path.endswith("/manifest.json"):
            with st.lock:
                ud = st.users["mock-uuid-1"]["userData"]
                catalogs = [
                    {"id": "trending", "name": "Trending Movies", "type": "movie"},
                    {"id": "popular", "name": "Popular Series", "type": "series"},
                ]
                for mod in ud.get("catalogModifications", []):
                    if mod.get("enabled", True) and mod.get("id"):
                        catalogs.append({"id": mod["id"], "name": mod.get("name", mod["id"]), "type": mod.get("type", "movie")})
            self._send_json(200, {
                "id": "aiostreams.v238.mock",
                "name": "AIOStreams Mock",
                "version": "2.38.1",
                "resources": ["stream", "catalog", "subtitles", "meta"],
                "catalogs": catalogs,
            })
            return

        if path == "/api/v1/status":
            with st.lock:
                fp = bool(st.force_proxy)
            self._send_json(200, {
                "success": True,
                "data": {
                    "version": "2.38.1",
                    "channel": "stable",
                    "settings": {
                        "searchApiDisabled": False,
                        "allowP2P": True,
                        "proxy": {"enabled": True, "forced": fp, "id": "mediaflow"},
                    },
                    "limits": {
                        "maxAddons": 25,
                        "maxSize": 10485760,
                        "maxFilters": 120,
                        "maxCatalogs": 40,
                        "maxMergedCatalogs": 12,
                    },
                    "services": DEFAULT_STATUS_SERVICES,
                    "presets": DEFAULT_MARKETPLACE_PRESETS,
                },
            })
            return

        if path == "/api/v1/user":
            with st.lock:
                uid = st.authenticate(self.headers)
                if not uid:
                    self._send_json(401, {"success": False, "error": "unauthorized"})
                    return
                rec = st.users[uid]
                self._send_json(200, {
                    "success": True,
                    "data": {
                        "uuid": uid,
                        "userData": rec["userData"],
                    },
                })
            return

        if path == "/api/v1/search":
            qtype = qs.get("type", ["movie"])[0]
            qid = qs.get("id", ["tt0133093"])[0]
            self._send_json(200, {
                "success": True,
                "data": {
                    "results": [{"name": f"Mock Stream ({qtype} {qid})", "url": "https://cdn.example.invalid/stream.mp4"}],
                    "statistics": [
                        {
                            "title": "[Torrentio] Scrape Summary",
                            "description": "Status: SUCCESS\nStreams: 4\nTime: 42ms\nRD (4 torrents, ✅ 3 cached, ⏳ 1 uncached)",
                        }
                    ],
                    "errors": [],
                    "filtered": 1,
                },
            })
            return

        if path == "/api/v1/analytics":
            with st.lock:
                total = sum(st.request_counts.values())
            self._send_json(200, {"success": True, "data": {"enabled": True, "requests": total}})
            return

        if path.startswith("/api/v1/community/"):
            kind = path.split("/")[-1]
            self._send_json(200, {
                "success": True,
                "data": {
                    "kind": kind,
                    "items": [
                        {
                            "id": "comm-1",
                            "name": "Community 4K",
                            "version": "1.2",
                            "category": kind,
                            "description": "Balanced 4K preset with safe defaults",
                            "userData": {
                                "formatter": {"id": "prism"},
                                "preferredLanguages": ["Portuguese"],
                                "failover": {"enabled": True, "timeout": 12000},
                                "proxy": {"enabled": True, "credentials": "MUST_NOT_BE_IMPORTED"},
                                "services": [{"id": "realdebrid", "enabled": True, "credentials": {"apiKey": "LEAK"}}],
                            },
                        },
                        {
                            "id": "comm-2",
                            "name": "Mobile Compact",
                            "version": "1.0",
                            "category": kind,
                            "description": "Read-only metadata card without userData",
                        },
                    ],
                },
            })
            return

        self._send_json(404, {"success": False, "error": "not_found"})

    def do_POST(self):
        path, _ = self._clean_path()
        st = self.server.mock_state
        with st.lock:
            st.request_counts[f"POST {path}"] = st.request_counts.get(f"POST {path}", 0) + 1
        if self._maybe_429():
            return
        body = self._read_json()

        if path == "/api/v1/user":
            if not isinstance(body, dict) or not isinstance(body.get("password"), str) or not body["password"]:
                self._send_json(400, {"success": False, "error": "password_required"})
                return
            cfg = body.get("config") if isinstance(body.get("config"), dict) else {}
            with st.lock:
                st.next_uuid_num += 1
                uid = f"mock-uuid-{st.next_uuid_num}"
                st.users[uid] = {
                    "password": body["password"],
                    "userData": copy.deepcopy(cfg),
                    "parentConfig": None,
                    "variants": [],
                }
                st._persist()
            self._send_json(201, {"success": True, "data": {"uuid": uid, "encryptedPassword": "enc-mock-v1"}})
            return

        if path == "/api/v1/user/session":
            if st.disable_sessions:
                self._send_json(501, {"success": False, "error": "sessions_disabled"})
                return
            with st.lock:
                uid = st.authenticate(self.headers)
                if not uid:
                    self._send_json(401, {"success": False, "error": "unauthorized"})
                    return
                tok = secrets.token_hex(16)
                st.sessions[tok] = uid
            self._send_json(
                200,
                {"success": True, "data": {"uuid": uid}},
                [("Set-Cookie", f"aiostreams.config-session={tok}; Path=/; HttpOnly; SameSite=Strict")],
            )
            return

        if path == "/api/v1/catalogs":
            ud = body.get("userData") if isinstance(body, dict) else None
            if not isinstance(ud, dict):
                self._send_json(400, {"success": False, "error": "userData_required"})
                return
            cats = [
                {"id": "tmdb.top", "type": "movie", "name": "TMDB Top Movies", "addonName": "TMDB", "enabled": True, "hideable": True},
                {"id": "trakt.popular", "type": "series", "name": "Trakt Series", "addonName": "Trakt", "enabled": True, "hideable": False},
            ]
            for pr in ud.get("presets", []):
                if isinstance(pr, dict) and pr.get("type"):
                    cats.append({
                        "id": f"{pr['type']}.cat",
                        "type": "movie",
                        "name": f"{pr.get('options', {}).get('name', pr['type'])} Catalog",
                        "addonName": pr.get("options", {}).get("name", pr["type"]),
                        "enabled": bool(pr.get("enabled", True)),
                        "hideable": True,
                    })
            self._send_json(200, {"success": True, "data": cats})
            return

        if path == "/api/v1/format":
            ctx = body.get("context") if isinstance(body, dict) else None
            if not isinstance(ctx, dict) or not isinstance(ctx.get("userData"), dict):
                self._send_json(400, {"success": False, "error": "invalid_format_request"})
                return
            ud = ctx["userData"]
            stream = body.get("stream") if isinstance(body.get("stream"), dict) else {}
            pf = stream.get("parsedFile") if isinstance(stream.get("parsedFile"), dict) else {}
            fmt = ud.get("formatter") if isinstance(ud.get("formatter"), dict) else {}
            fmt_id = fmt.get("id", "gdrive")
            res = pf.get("resolution", "1080p")
            enc = pf.get("encode", "HEVC")
            s_name = stream.get("name", "Stream")
            if fmt_id == "custom":
                cdef = fmt.get("definitions", {}).get("custom", {})
                tpl_n = str(cdef.get("name", "{stream.name}"))
                tpl_d = str(cdef.get("description", "{stream.size}"))
                out_n = tpl_n.replace("{stream.name}", str(s_name)).replace("{stream.resolution}", str(res))
                out_d = tpl_d.replace("{stream.size}", "12.0 GB").replace("{stream.encode}", str(enc))
            else:
                out_n = f"[{fmt_id}] {res} {enc}"
                out_d = f"{s_name}\nTorBox Cached · 12.0 GB · NUVIO"
            self._send_json(200, {"success": True, "data": {"name": out_n, "description": out_d}})
            return

        if path in ("/api/v1/health-checks/test", "/api/v1/user/health-checks/test"):
            if not isinstance(body, dict) or not body.get("id") or not body.get("url"):
                self._send_json(400, {"success": False, "error": "health_check_required"})
                return
            results = []
            for idx, pr in enumerate((body.get("_presets") if isinstance(body.get("_presets"), list) else [])):
                if not isinstance(pr, dict):
                    continue
                nm = pr.get("options", {}).get("name") or pr.get("type") or f"addon-{idx}"
                ok = bool(pr.get("enabled", True))
                results.append({
                    "name": nm,
                    "ok": ok,
                    "status": "ok" if ok else "disabled",
                    "elapsedMs": 28.0 + idx * 9.0,
                    "message": "Manifest OK" if ok else "Disabled in draft",
                })
            if not results:
                results.append({"name": "Torrentio", "ok": True, "status": "ok", "elapsedMs": 31.5, "message": "Manifest OK"})
            passed = sum(1 for r in results if r["ok"])
            self._send_json(200, {
                "success": True,
                "data": {
                    "results": results,
                    "passed": passed,
                    "failed": len(results) - passed,
                    "totalMs": sum(r["elapsedMs"] for r in results),
                },
            })
            return

        if path == "/api/v1/search":
            self.do_GET()
            return

        if path == "/api/v1/sync/resolve":
            if not isinstance(body, dict) or (not body.get("regexUrls") and not body.get("selUrls")):
                self._send_json(400, {"success": False, "error": "regexUrls_or_selUrls_required"})
                return
            self._send_json(200, {
                "success": True,
                "data": {
                    "resolved": True,
                    "count": 2,
                    "items": [
                        {"name": "4K HDR", "pattern": "(?i)hdr"},
                        {"expression": "resolution >= 1080", "enabled": True},
                    ],
                },
            })
            return

        if path in ("/api/v1/variants/evaluate", "/api/v1/user/variants/evaluate"):
            vars_in = body.get("variants") if isinstance(body, dict) and isinstance(body.get("variants"), list) else []
            out_vars = []
            matched = ""
            for v in vars_in:
                if not isinstance(v, dict):
                    continue
                en = bool(v.get("enabled", True))
                m = bool(en and not matched)
                if m:
                    matched = str(v.get("name", "variant"))
                out_vars.append({"name": v.get("name", "variant"), "enabled": en, "matched": m, "reason": "condition"})
            if not out_vars:
                matched = "4K TV"
                out_vars.append({"name": "4K TV", "enabled": True, "matched": True, "reason": "default"})
            self._send_json(200, {"success": True, "data": {"matched": matched or "none", "variants": out_vars}})
            return

        self._send_json(404, {"success": False, "error": "not_found"})

    def do_PUT(self):
        path, _ = self._clean_path()
        st = self.server.mock_state
        with st.lock:
            st.request_counts[f"PUT {path}"] = st.request_counts.get(f"PUT {path}", 0) + 1
        if path != "/api/v1/user":
            self._send_json(404, {"success": False, "error": "not_found"})
            return
        body = self._read_json()
        with st.lock:
            uid = st.authenticate(self.headers)
            if not uid:
                self._send_json(401, {"success": False, "error": "unauthorized"})
                return
            cfg = body.get("config") if isinstance(body, dict) else None
            if not isinstance(cfg, dict):
                self._send_json(400, {"success": False, "error": "config_required"})
                return
            st.users[uid]["userData"] = copy.deepcopy(cfg)
            st._persist()
            self._send_json(200, {"success": True, "data": {"uuid": uid}})

    def do_DELETE(self):
        path, _ = self._clean_path()
        st = self.server.mock_state
        with st.lock:
            st.request_counts[f"DELETE {path}"] = st.request_counts.get(f"DELETE {path}", 0) + 1
        if path != "/api/v1/user/session":
            self._send_json(404, {"success": False, "error": "not_found"})
            return
        cookie_hdr = self.headers.get("Cookie", "")
        with st.lock:
            for part in cookie_hdr.split(";"):
                part = part.strip()
                if part.startswith("aiostreams.config-session="):
                    st.sessions.pop(part.split("=", 1)[1].strip(), None)
        self._send_json(
            200,
            {"success": True},
            [("Set-Cookie", "aiostreams.config-session=; Path=/; Max-Age=0; HttpOnly")],
        )


def _gen_ephemeral_tls():
    d = tempfile.mkdtemp(prefix="aio-mock-tls-")
    cert = os.path.join(d, "cert.pem")
    key = os.path.join(d, "key.pem")
    subprocess.run(
        [
            "openssl", "req", "-x509", "-newkey", "rsa:2048",
            "-keyout", key, "-out", cert, "-days", "2", "-nodes",
            "-subj", "/CN=127.0.0.1",
            "-addext", "subjectAltName=DNS:localhost,IP:127.0.0.1",
        ],
        check=True,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )
    return cert, key, d


class AioMockServer:
    def __init__(self, host="127.0.0.1", port=0, tls=False, cert=None, key=None, **state_kwargs):
        self.state = AioMockState(**state_kwargs)
        self.httpd = http.server.ThreadingHTTPServer((host, port), _Handler)
        self.httpd.mock_state = self.state
        self.tls = tls or bool(cert and key)
        self.cert = cert
        self.key = key
        self._tmp_dir = None
        if self.tls:
            if not (self.cert and self.key):
                self.cert, self.key, self._tmp_dir = _gen_ephemeral_tls()
            ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
            ctx.load_cert_chain(self.cert, self.key)
            self.httpd.socket = ctx.wrap_socket(self.httpd.socket, server_side=True)
        self.port = self.httpd.server_address[1]
        self.scheme = "https" if self.tls else "http"
        self.base_url = f"{self.scheme}://{host}:{self.port}"
        self._thread = None

    def start(self):
        self._thread = threading.Thread(target=self.httpd.serve_forever, daemon=True)
        self._thread.start()

    def stop(self):
        self.httpd.shutdown()
        self.httpd.server_close()
        if self._tmp_dir and os.path.isdir(self._tmp_dir):
            for f in os.listdir(self._tmp_dir):
                os.unlink(os.path.join(self._tmp_dir, f))
            os.rmdir(self._tmp_dir)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=0)
    ap.add_argument("--tls", action="store_true")
    ap.add_argument("--cert")
    ap.add_argument("--key")
    ap.add_argument("--fixture", default="tests/fixtures/aiostreams-full.json")
    ap.add_argument("--disable-sessions", action="store_true")
    ap.add_argument("--force-429-once", action="store_true")
    ap.add_argument("--force-proxy", action="store_true")
    ap.add_argument("--no-auth", action="store_true")
    ap.add_argument("--state-file")
    ap.add_argument("--ready-file")
    args = ap.parse_args()

    srv = AioMockServer(
        host=args.host,
        port=args.port,
        tls=args.tls,
        cert=args.cert,
        key=args.key,
        fixture_path=args.fixture,
        disable_sessions=args.disable_sessions,
        force_429_once=args.force_429_once,
        force_proxy=args.force_proxy,
        require_auth=not args.no_auth,
        state_file=args.state_file,
    )
    info = f"MOCK_PORT={srv.port}\nMOCK_URL={srv.base_url}\n"
    if srv.cert:
        info += f"MOCK_CERT={srv.cert}\n"
    if args.ready_file:
        with open(args.ready_file, "w", encoding="utf-8") as fh:
            fh.write(info)
    sys.stdout.write(info)
    sys.stdout.flush()

    stop = threading.Event()
    signal.signal(signal.SIGTERM, lambda *_: stop.set())
    signal.signal(signal.SIGINT, lambda *_: stop.set())
    srv.start()
    try:
        while not stop.is_set():
            stop.wait(0.25)
    finally:
        srv.stop()


if __name__ == "__main__":
    main()
