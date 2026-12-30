#!/usr/bin/env python3
"""Mede o APK de laboratório já aberto e autorizado, com um OK por tentativa."""
import argparse
import json
from pathlib import Path
import queue
import re
import shlex
import subprocess
import sys
import threading
import time

# Dentro do repositório fica em tv/. No conjunto preparado fica junto ao servidor.
if Path(__file__).resolve().parent.name == 'tv':
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

OFFLINE = ('avc_mkv', 'hevc_mkv', 'avc_mp4', 'avc_nob_mkv',
           'avc_nob_mkv', 'avc_mp4', 'hevc_mkv', 'avc_mkv')
LOOPBACK = ('default_loop', 'before_loop', 'fixed_loop',
            'fixed_loop', 'before_loop', 'default_loop')
PACKAGE = 'space.nuvio.playlab.ab301226'
PORT = 'tcp:48572'
CASES = ['before_clip_start', 'fixed_clip_start', 'before_echo_start', 'fixed_echo_start',
         'fixed_echo_direct', 'before_echo_direct', 'fixed_clip_start', 'before_clip_start',
         'fixed_echo_start', 'before_echo_start', 'before_echo_direct', 'fixed_echo_direct']


def check(cond, msg):
    if not cond:
        raise RuntimeError(msg)


def event(**data):
    print(json.dumps(data, separators=(',', ':')), flush=True)


def state(line):
    if re.fullmatch(
        r'n=[0-9]+ case=(?:(?:before|fixed)_(?:clip|echo)_(?:start|direct)|'
        r'avc_mkv|hevc_mkv|avc_mp4|avc_nob_mkv|(?:default|before|fixed)_loop) (?:ms=\d+ )?'
        r'event=(?:ok|idle|frame|finish|size|state|error|window)'
        r'(?: (?:[a-z_]+|range206|full200)=[-a-zA-Z0-9./]+)*', line
    ):
        return dict(i.split('=', 1) for i in line.split())


class Session:
    def __init__(self, args):
        self.args = args
        self.queue = queue.Queue()
        self.trial = 0
        self.local = ('loopback' if getattr(args, 'loopback', False) else
                      'offline' if getattr(args, 'offline', False) else None)

    def job(self, *more):
        return subprocess.check_output(
            self.adb + list(more), timeout=12, stderr=subprocess.DEVNULL, text=True
        ).strip()

    @property
    def adb(self):
        return ['adb', '-s', self.args.serial]

    def shell(self, cmd):
        return self.job('shell', '-T', cmd)

    def guard(self):
        return (f'test "$(pidof {PACKAGE})" = {self.pid} && '
                f'dumpsys window | grep mCurrentFocus= | grep -F "{PACKAGE}/" >/dev/null && '
                'dumpsys power | grep mWakefulness=Awake >/dev/null')

    def prepare(self):
        path = self.shell(f'pm path {PACKAGE}')
        check(re.fullmatch(r'package:/data/app/[^ \n]+/base\.apk', path), 'apk_invalido')
        digest = self.shell('sha256sum ' + shlex.quote(path[8:])).split()
        check(digest and digest[0] == self.args.hash, 'hash')
        self.pid = self.shell('pidof ' + PACKAGE)
        check(self.pid.isdecimal(), 'pid')
        if not self.local:
            check(PORT not in self.job('reverse', '--list'), 'porta_em_uso')
        check(self.shell(self.guard() + ' && echo sim') == 'sim', 'foco')
        tail = self.shell(f'logcat -d -b main -v raw --pid={self.pid} -s PlayLab4K:I | tail -6')
        current = state(tail.splitlines()[-1]) if tail else None
        check(current and current['event'] == 'idle' and int(current['n']) == self.args.first, 'ordem')
        event(ready=current)
        return current

    def watch(self, tail):
        for line in tail.stdout:
            row = state(line.strip())
            if row:
                self.queue.put(row)

    def frames(self):
        values = self.shell(
            "dumpsys SurfaceFlinger --list | grep -F 'SurfaceView[' | "
            f"grep -F '{PACKAGE}/' | grep -F '(BLAST)' | while read -r capa; do "
            "echo capa; dumpsys SurfaceFlinger --latency \"$capa\" | "
            "awk 'NF==3&&$1>0&&$2>0&&$3>0&&$2<9e18{print $2}'; done"
        )
        check(values.count('capa') <= 1, 'camadas')
        return [int(x) for x in values.splitlines() if x.isdecimal()]

    def request(self, data):
        # Um GET concluído após o encerramento pode pertencer à sessão anterior.
        # A etiqueta é de observação, não de cobrança de bytes por tentativa.
        data.pop('at_ms')
        event(http=data, observed_during=self.trial)

    def measure(self, n, current):
        cases = {'offline': OFFLINE, 'loopback': LOOPBACK}.get(self.local, CASES)
        case = cases[(n-1) % len(cases)]
        long_sample = bool(self.local) or n % 12 == 0
        check(current['event'] == 'idle' and current['case'] == case and
              int(current['n']) == n, 'ordem')
        entries = []
        window = []
        seen = set()
        started = time.monotonic()
        check(self.shell(self.guard() + ' && input keyevent KEYCODE_DPAD_CENTER && echo ok')
              == 'ok', 'foco')
        until = started + (72 if long_sample else 45)
        next_check = started + .7
        while time.monotonic() < until:
            if time.monotonic() >= next_check and not (self.args.no_poll_long and long_sample):
                values = self.frames()
                if values:
                    if not window:
                        window = values
                    seen.update(values)
                next_check = time.monotonic() + (.58 if not values else 1.25)
            try:
                row = self.queue.get(timeout=.12)
            except queue.Empty:
                continue
            if int(row['n']) < n:
                continue
            if row['event'] == 'idle' and int(row['n']) == n+1:
                check(entries and entries[-1]['event'] == 'finish', 'sem_fim')
                ok = [x for x in entries if x['event'] == 'ok']
                check(len(ok) == 1, 'cliques')
                start = int(ok[0]['event_uptime']) * 1_000_000
                check(all(t >= start for t in seen), 'quadro_anterior')
                times = sorted(seen)
                gaps = [round((b-a)/1e6, 2) for a, b in zip(times, times[1:])]
                first = [round((t-start)/1e6, 2) for t in times[:14]] if len(window) < 120 else []
                event(n=n, case=case, samples=len(times), first_count=len(window),
                      first_ms=first, largest_gap_ms=max(gaps, default=None))
                return row
            check(int(row['n']) == n and row['case'] == case, 'mistura')
            if row['event'] != 'idle':
                entries.append(row)
                event(log={k: v for k, v in row.items() if k != 'event_uptime'})
        raise RuntimeError('tempo_esgotado')

    def collect(self, current):
        cmd = self.adb + ['logcat', '-b', 'main', '-v', 'raw', '-T', '1',
                          '--pid=' + self.pid, '-s', 'PlayLab4K:I']
        with subprocess.Popen(cmd, stdout=subprocess.PIPE, text=True) as tail:
            try:
                threading.Thread(target=self.watch, args=(tail,), daemon=True).start()
                time.sleep(1.7)
                for n in range(self.args.first, self.args.last+1):
                    self.trial = n
                    current = self.measure(n, current)
                    time.sleep(.65)
                event(done=current)
            finally:
                tail.terminate()
                try:
                    tail.wait(timeout=4)
                except subprocess.TimeoutExpired:
                    tail.kill()

    def run(self):
        current = self.prepare()
        if self.local:
            event(fixture=self.local, poll=not self.args.no_poll_long)
            self.collect(current)
            return
        from fixture import Fixture, Original
        from server import make_server
        fixture = Original() if self.args.original else Fixture()
        event(fixture='source' if self.args.original else 'virtual', total=fixture.total)
        with make_server(48572, fixture, self.request) as server:
            threading.Thread(target=server.serve_forever, daemon=True).start()
            try:
                self.job('reverse', '--no-rebind', PORT, PORT)
                try:
                    check(self.bound(), 'reverse')
                    self.collect(current)
                finally:
                    if self.bound():
                        self.job('reverse', '--remove', PORT)
                    removed = PORT not in self.job('reverse', '--list')
                    event(reverse_removed=removed)
                    check(removed, 'confira_o_encaminhamento')
            finally:
                server.shutdown()

    def bound(self):
        return any(line.split()[-2:] == [PORT, PORT]
                   for line in self.job('reverse', '--list').splitlines())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--serial', required=True)
    parser.add_argument('--hash', required=True)
    parser.add_argument('--first', type=int, default=1)
    parser.add_argument('--last', type=int)
    parser.add_argument('--no-poll-long', action='store_true', help='Não ler o compositor nas longas')
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--original', action='store_true', help='Usar o arquivo real e respostas corretas')
    mode.add_argument('--offline', action='store_true', help='APK com mídia local, sem servidor nem reverse')
    mode.add_argument('--loopback', action='store_true', help='APK com servidor local interno, sem reverse')
    args = parser.parse_args()
    if args.last is None:
        args.last = len(LOOPBACK if args.loopback else OFFLINE if args.offline else CASES)
    if not 1 <= args.first <= args.last <= args.first + 23:
        parser.error('Use de 1 a 24 tentativas consecutivas.')
    if not re.fullmatch('[a-f0-9]{64}', args.hash):
        parser.error('Confira o SHA-256 do APK autorizado.')
    Session(args).run()


if __name__ == '__main__':
    main()
