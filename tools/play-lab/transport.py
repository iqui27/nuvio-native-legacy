#!/usr/bin/env python3
"""Compare cold TLS GETs of the same synthetic byte range on a local Caddy."""
import json
import os
from pathlib import Path
import shutil
import socket
import statistics
import subprocess
import tempfile
import time


def sample(folder, port, version):
    root = folder / "data/caddy/pki/authorities/local/root.crt"
    output = folder / "received"
    option = {"1.1": "--http1.1", "2": "--http2", "3": "--http3-only"}[version]
    response = subprocess.run(
        ["curl", "-q", "--silent", "--show-error", "--noproxy", "*", "--max-time", "3",
         "--cacert", str(root), option, "--range", "65536-131071", "--output", str(output),
         "--write-out", "%{http_version} %{http_code} %{time_starttransfer} %{time_total}",
         f"https://127.0.0.1:{port}/chunk.bin"], capture_output=True, text=True, timeout=5,
    )
    if response.returncode:
        raise RuntimeError(response.stderr.strip())
    negotiated, status, ttfb, total = response.stdout.split()
    if negotiated != version or status != "206" or output.read_bytes() != b"B" * 65536:
        raise RuntimeError(f"expected HTTP/{version} 206 with exact range, got {response.stdout}")
    return {"ttfb_ms": round(float(ttfb) * 1000, 3), "total_ms": round(float(total) * 1000, 3)}


def run(folder, protocols):
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        port = sock.getsockname()[1]
    site = folder / "site"
    site.mkdir()
    (site / "chunk.bin").write_bytes(b"A" * 65536 + b"B" * 65536 + b"C" * 65536)
    config = folder / "Caddyfile"
    config.write_text(f"""{{
    admin off
    skip_install_trust
    auto_https disable_redirects
    servers {{
        protocols {' '.join('h1' if v == '1.1' else 'h' + v for v in protocols)}
    }}
}}
https://127.0.0.1:{port} {{
    bind 127.0.0.1
    tls internal
    file_server
}}
""")
    env = {"PATH": os.environ["PATH"], "HOME": str(folder),
           "XDG_DATA_HOME": str(folder / "data"), "XDG_CONFIG_HOME": str(folder / "config")}
    with subprocess.Popen(["caddy", "run", "--config", str(config)], env=env, cwd=site,
                          stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL) as server:
        try:
            until = time.monotonic() + 6
            while True:
                if server.poll() is not None:
                    raise RuntimeError("Caddy failed to start. Check version and loopback access.")
                try:
                    sample(folder, port, "1.1")
                    break
                except RuntimeError:
                    if time.monotonic() >= until:
                        raise
                    time.sleep(0.1)
            results = {v: [] for v in protocols}
            for i in range(6):
                for v in (reversed(protocols) if i % 2 else protocols):
                    results[v].append(sample(folder, port, v))
            return {v: {"median_ttfb_ms": round(statistics.median(s["ttfb_ms"] for s in samples), 3),
                        "samples": samples} for v, samples in results.items()}
        finally:
            server.terminate()
            try:
                server.wait(timeout=3)
            except subprocess.TimeoutExpired:
                server.kill()


def main():
    if not all(shutil.which(tool) for tool in ("caddy", "curl")):
        print(json.dumps({"skipped": "requires curl and caddy"}))
        return
    features = subprocess.check_output(["curl", "-q", "--version"], text=True).split()
    versions = ["1.1"] + [v for v in ["2", "3"] if "HTTP" + v in features]
    if len(versions) == 1:
        print(json.dumps({"skipped": "curl lacks HTTP/2 and HTTP/3"}))
        return
    with tempfile.TemporaryDirectory(prefix="nuvio-transport-") as temp:
        print(json.dumps({"unsupported_by_curl": [v for v in ["2", "3"] if v not in versions],
                          "protocols": run(Path(temp), versions)}, indent=2))


if __name__ == "__main__":
    main()
