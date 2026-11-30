# SERVIDOR FALSO do login (tests/sessao_email.sh e tests/login_corrida.sh):
# 127.0.0.1, porta livre, sem conta e sem credencial reais. Uso:
#   python3 tests/sessao_falso.py <ctl>/modo <pedidos.log> <arquivo-da-porta>
import http.server, json, sys, os, time, base64
modo_arq, log_arq, porta_arq = sys.argv[1], sys.argv[2], sys.argv[3]
ctl = os.path.dirname(modo_arq)
def jwt(carga):
    b = base64.urlsafe_b64encode(json.dumps(carga).encode()).decode().rstrip("=")
    return "x." + b + ".y"
JWT = "x.eyJzdWIiOiJ1MSIsImV4cCI6NDEwMjQ0NDgwMH0.y"
def tokens(conta):
    return {"access_token": jwt({"sub": conta, "exp": 4102444800}), "refresh_token": "refresh-" + conta,
            "token_type": "bearer"}
def portao(path):
    # PORTAO: o primeiro pedido cujo caminho contem o texto de ctl/portao
    # avisa (ctl/recebido) e so responde quando o teste cria ctl/libera.
    try: alvo = open(os.path.join(ctl, "portao")).read().strip()
    except OSError: return
    if not alvo or alvo not in path: return
    os.remove(os.path.join(ctl, "portao"))
    open(os.path.join(ctl, "recebido"), "w").write(path)
    for _ in range(3000):
        if os.path.exists(os.path.join(ctl, "libera")): return
        time.sleep(0.01)
def conta(nome):
    # Contador em ctl/<nome>; devolve o numero deste pedido (1, 2, ...).
    n = 0
    try: n = int(open(os.path.join(ctl, nome)).read() or 0)
    except (OSError, ValueError): pass
    open(os.path.join(ctl, nome), "w").write(str(n + 1))
    return n + 1
class H(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def do_POST(self):
        n = int(self.headers.get("Content-Length") or 0)
        corpo = self.rfile.read(n).decode("utf-8")
        modo = open(modo_arq).read().strip()
        if modo == "lento": time.sleep(1.0)
        with open(log_arq, "a") as f:
            f.write(json.dumps({"path": self.path, "apikey": self.headers.get("apikey"),
                                "auth": self.headers.get("Authorization"),
                                "ctype": self.headers.get("Content-Type"),
                                "corpo": json.loads(corpo)}) + "\n")
        portao(self.path)
        st, r = 200, {"access_token": JWT, "refresh_token": "refresh-falso", "token_type": "bearer",
                      "user": {"id": "u1", "email": "pessoa@exemplo.test"}}
        c = json.loads(corpo) if corpo else {}
        if self.path.startswith("/auth/v1/signup"):
            # qr_signup503: todo signup 503 (transitorio: o loginPost repetiria).
            # ctl/signups conta quantos o servidor viu.
            conta("signups")
            if modo == "qr_signup503": st, r = 503, None
            else: r = {"access_token": jwt({"exp": 4102444800, "is_anonymous": True}), "refresh_token": "refresh-anon"}
        elif "start_tv_login_session" in self.path:
            # Um codigo NOVO por tentativa (c0de1, c0de2...): prova a geracao nova.
            # qr_codigo503: todo pedido do codigo 503 (conta igual em ctl/codigos).
            k = conta("codigos")
            if modo == "qr_codigo503": st, r = 503, None
            else: r = {"code": "c0de%d" % k, "web_url": "http://127.0.0.1/tv?code=c0de%d" % k,
                       "poll_interval_seconds": 1}
        elif self.path.startswith("/v1/parear"):
            # PAREAR (parearrede.c real): 6 digitos por pedido, 111111, 222222...
            k = conta("parear")
            r = {"codigo": str(k % 10 or 9) * 6, "pagina": "http://127.0.0.1/c/", "validade": 600}
        elif "poll_tv_login_session" in self.path:
            # qr_poll_fora: todo poll 503 (rede persistente com codigo emitido);
            # qr_poll_transitorio: os 2 primeiros 503, depois "pending".
            n = 0
            try: n = int(open(os.path.join(ctl, "polls")).read() or 0)
            except (OSError, ValueError): pass
            open(os.path.join(ctl, "polls"), "w").write(str(n + 1))
            if modo == "qr_poll_fora" or (modo == "qr_poll_transitorio" and n < 2): st, r = 503, None
            else: r = {"status": "expired" if modo == "qr_expirado" else "pending" if modo in ("qr_pendente", "qr_poll_transitorio") else "approved"}
        elif "tv-logins-exchange" in self.path:
            # qr_troca_fora: toda troca 503; qr_troca_transitoria: os 3 primeiros
            # HTTP (uma troca inteira, com as repeticoes do loginPost) 503, depois 200.
            k = conta("trocas")
            if modo == "qr_troca_fora" or (modo == "qr_troca_transitoria" and k <= 3): st, r = 503, None
            else: r = tokens("uQ")
        elif c.get("email", "").startswith("a@"):
            r = tokens("uA")
        elif c.get("email", "").startswith("b@"):
            r = tokens("uB")
        if modo == "errado": st, r = 400, {"code": 400, "error_code": "invalid_credentials", "msg": "Invalid login credentials"}
        if modo == "errado_antigo": st, r = 400, {"error": "invalid_grant", "error_description": "Invalid login credentials"}
        if modo == "naoconfirmado": st, r = 400, {"code": 400, "error_code": "email_not_confirmed", "msg": "Email not confirmed"}
        if modo == "limite": st, r = 429, {"code": 429, "error_code": "over_request_rate_limit", "msg": "Request rate limit reached"}
        if modo == "fora503": st, r = 503, None
        b = (json.dumps(r) if r is not None else "error code: 503").encode()
        self.send_response(st)
        self.send_header("Content-Type", "application/json" if r is not None else "text/plain")
        self.send_header("Content-Length", str(len(b)))
        self.end_headers(); self.wfile.write(b)
s = http.server.ThreadingHTTPServer(("127.0.0.1", 0), H)
open(porta_arq, "w").write(str(s.server_address[1]))
s.serve_forever()
