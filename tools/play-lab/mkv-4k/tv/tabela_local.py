#!/usr/bin/env python3
"""Extrai só as grandezas numéricas e rótulos conhecidos dos controles 4K locais."""
import argparse
import csv
import json
import math
from pathlib import Path
import sys

from coletar import LOOPBACK, OFFLINE

COUNTERS = ('ms first_ms ready_ms media_ms buffer_ms queued drop_input drop_key dropped '
            'rendered offset_us offset_n stalls stalled_ms pauses paused_ms width height').split()
FIELDS = ['n', 'case', 'poll', 'outcome', 'sec', 'decoder', 'video', 'audio', 'channels', 'hz',
          'first_present_ms', 'second_present_ms', 'samples', 'first_count'] + COUNTERS
HTTP = 'bytes read_bytes requests errors rejected aborted range206 full200'.split()
PROXY = 'proxy_root proxy_file proxy_denied'.split()


def require(value, reason):
    if not value:
        raise ValueError(reason)


def export_trial(events, end, poll, loopback=False):
    n = int(end['n'])
    case = end['case']
    cases = LOOPBACK if loopback else OFFLINE
    require(n >= 1 and case == cases[(n-1) % len(cases)], 'ordem de mídia')
    require(events and all(int(e['n']) == n and e['case'] == case for e in events),
            'mistura de sessões')
    names = [e['event'] for e in events]
    require(names[0] == 'ok' and names[-1] == 'finish' and names.count('ok') == 1
            and names.count('finish') == 1 and names.count('frame') <= 1, 'sessão incompleta')
    outcome = events[-1]['why']
    require(outcome in ('sample', 'timeout', 'error', 'background'), 'causa inválida')
    frame = next((e for e in events if e['event'] == 'frame'), {})
    windows = [e for e in events if e['event'] == 'window']
    seconds = [int(e['sec']) for e in windows]
    expected = [5, 10, 15, 20, 25, 30]
    require(seconds == expected[:len(seconds)], 'janelas fora de ordem')
    require(outcome != 'sample' or (frame and seconds == expected), 'amostra truncada')
    require(frame.get('video', '') in ('', 'video/avc', 'video/hevc', 'unknown'), 'vídeo')
    require(frame.get('audio', '') in ('', 'audio/mp4a-latm', 'unknown'), 'áudio')
    times = [float(t) for t in end['first_ms']]
    count, first_count = int(end['samples']), int(end['first_count'])
    require(0 <= first_count <= count and len(times) <= count and
            all(math.isfinite(t) and t >= 0 for t in times) and times == sorted(set(times)),
            'marcas da camada')
    require(poll or (count == 0 and not times), 'leituras não autorizadas pelo protocolo')
    if first_count >= 120:
        times = []
    for e in windows + [events[-1]]:
        require(e['decoder'] in ('mtk', 'software', 'vendor', 'unknown'), 'decoder')
        row = {k: int(e[k]) for k in COUNTERS}
        if loopback:
            row.update({k: int(e[k]) for k in HTTP})
            if any(k in e for k in PROXY):
                require(all(k in e for k in PROXY), 'medição incompleta de proxy')
                row.update({k: int(e[k]) for k in PROXY})
        row.update(n=n, case=case, poll=int(poll), outcome=outcome,
                   sec=int(e['sec']) if e['event'] == 'window' else 'fim',
                   decoder=e['decoder'], video=frame.get('video', ''), audio=frame.get('audio', ''),
                   channels=int(frame['channels']) if frame else '', hz=int(frame['hz']) if frame else '',
                   samples=count, first_count=first_count,
                   first_present_ms=times[0] if times else '',
                   second_present_ms=times[1] if len(times) > 1 else '')
        yield row


def read_file(lines, loopback=False):
    fixture = 'loopback' if loopback else 'offline'
    first = poll = None
    events = []
    done = False
    for line in lines:
        item = json.loads(line)
        require(not done, 'dados após o fim')
        if 'ready' in item:
            require(first is None and item['ready']['event'] == 'idle', 'início duplicado')
            first = int(item['ready']['n'])
        elif 'fixture' in item:
            require(first is not None and poll is None and item['fixture'] == fixture
                    and isinstance(item['poll'], bool), 'controle diferente')
            poll = item['poll']
        elif 'log' in item:
            require(poll is not None, 'sem controle')
            events.append(item['log'])
        elif 'n' in item:
            require(first == int(item['n']), 'ordem')
            yield from export_trial(events, item, poll, loopback)
            first += 1
            events.clear()
        elif 'done' in item:
            require(not events and item['done']['event'] == 'idle'
                    and int(item['done']['n']) == first, 'fim inválido')
            done = True
        else:
            raise ValueError('formato de registro')
    require(done and poll is not None, 'coleta interrompida')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--loopback', action='store_true', help='Incluir os contadores do HTTP local')
    parser.add_argument('files', type=Path, nargs='+')
    args = parser.parse_args()
    rows = []
    used = set()
    for f in args.files:
        with f.open(encoding='utf-8') as source:
            batch = list(read_file(source, args.loopback))
        ids = {r['n'] for r in batch}
        require(ids and not ids.intersection(used), 'sessão vazia ou repetida')
        used.update(ids)
        rows.extend(batch)
    fields = FIELDS + HTTP + PROXY if args.loopback else FIELDS
    writer = csv.DictWriter(sys.stdout, fieldnames=fields, lineterminator='\n')
    writer.writeheader()
    writer.writerows(sorted(rows, key=lambda r: r['n']))


if __name__ == '__main__':
    main()
