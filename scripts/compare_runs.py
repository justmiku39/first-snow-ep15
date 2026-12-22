"""Compare realized duel results for the same maps, seeds, opponents and seats."""
from __future__ import annotations
from pathlib import Path
import argparse
import csv
import json
from collections import Counter, defaultdict
from check_records import ROOT, lines, outcome, require


def table(version):
    folder = ROOT / 'results' / version
    meta = json.loads((folder / 'summary.json').read_text(encoding='utf-8'))
    name = meta['entry']
    result = {}
    for g in lines(folder / 'matches.jsonl.gz'):
        if g['group'] != 'duel':
            continue
        seat = g['names'].index(name)
        enemy = g['names'][1-seat]
        key = (enemy, g['map'], g['seed'], seat)
        require(key not in result, 'Duplicate game')
        p = g['players'][seat]
        result[key] = (outcome(g, p), p['hp'], any(x['faults_total'] for x in g['players']))
    return result


def compare(a, b, clean=False):
    before, after = table(a), table(b)
    by_name = defaultdict(list)
    for k in sorted(before.keys() & after.keys()):
        p, q = before[k], after[k]
        if clean and (p[2] or q[2]):
            continue
        by_name[k[0]].append((p[0], q[0]))
        by_name['TOTAL'].append((p[0], q[0]))
    rows = []
    for key, series in by_name.items():
        shifts = Counter((y > x) - (y < x) for x, y in series)
        p = sum(x for x, _ in series)/len(series)
        q = sum(y for _, y in series)/len(series)
        rows.append([key, len(series), shifts[1], shifts[0], shifts[-1], p, q, q-p])
    return sorted(rows, key=lambda r: (r[0] == 'TOTAL', -r[-1], r[0]))


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('before')
    cli.add_argument('after')
    cli.add_argument('--skip-faults', action='store_true')
    cli.add_argument('--csv', type=Path)
    args = cli.parse_args()
    out = compare(args.before, args.after, args.skip_faults)
    header = ['enemy', 'pairs', 'improved', 'same', 'worse', 'before', 'after', 'delta']
    print(' '.join(header))
    for name, n, up, same, down, p, q, delta in out:
        print(f'{name:14} {n:5} {up:5} {same:5} {down:5}  {p:6.2%} → {q:6.2%}  {100*delta:+.2f} pp')
    if args.csv:
        with args.csv.open('x', encoding='utf-8-sig', newline='') as file:
            writer = csv.writer(file)
            writer.writerow(header)
            writer.writerows(out)
