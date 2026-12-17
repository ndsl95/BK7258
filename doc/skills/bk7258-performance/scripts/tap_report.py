"""Parse complete Scene2 TAP windows. No device access or raw log echo."""
import argparse
import re
from pathlib import Path


def fields(line):
    return {k: int(v) for k, v in re.findall(r'\b(\w+)=(\d+)', line)}


def parse(lines):
    row = None
    rate = None
    for number, line in enumerate(lines, 1):
        if re.search(r'ANIM requested=\d+x', line):
            rate = fields(line)['requested']
        if re.search(r'overflows=[1-9]|DASH_PAGE |FIRST_HOME_FRAME', line):
            raise ValueError(f'line {number}: split out overflow, navigation or reboot')
        if 'TAP_RESULT mode=' in line:
            if row is not None:
                raise ValueError(f'line {number}: missing TAP_DONE')
            row = fields(line)
            row['rate'] = rate
            if 'bg' in row:
                row['background_us'] = row.pop('bg')
            continue
        if row is None:
            if 'TAP_DONE mode=' in line:
                raise ValueError(f'line {number}: missing TAP_RESULT')
            continue
        if 'DUAL cpu=' in line or 'CACHE direct=' in line:
            data = fields(line)
            if row.keys() & data.keys():
                raise ValueError(f'line {number}: duplicate fields')
            row.update(data)
        if 'TAP_DONE mode=' in line:
            if fields(line)['mode'] != row['mode']:
                raise ValueError(f'line {number}: mismatched mode')
            missing = set('us sent ready bg unique detail late worker_us hits misses check'.split()) - row.keys()
            if missing or row['us'] <= 0 or row['ready'] != 1 or row['check'] != 1:
                raise ValueError(f'line {number}: invalid window, missing {sorted(missing)}')
            if row.get('blended', 0) > row.get('reused', 0) or row.get('reused', 0) > row['bg']:
                raise ValueError(f'line {number}: inconsistent reuse counts')
            yield row
            row = None
    if row is not None:
        raise ValueError('incomplete final window')


def report(rows):
    if not rows:
        raise ValueError('no complete TAP windows')
    def total(key):
        return sum(r[key] for r in rows)
    seconds = total('us') / 1e6
    n = total('bg')
    lookups = total('hits') + total('misses')
    worker = sum(r['bg'] * r['worker_us'] for r in rows) / n / 1000 if n else None
    hit = 100 * total('hits') / lookups if lookups else None
    def fmt(x):
        return '-' if x is None else f'{x:.3f}'
    blend = total('blended') / seconds if all('blended' in r for r in rows) else None
    return [fmt(seconds), *(fmt(total(k) / seconds) for k in ('sent','bg','unique')),
            fmt(blend), fmt(worker), str(total('late')), fmt(hit)]


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('log', type=Path)
    args = cli.parse_args()
    try:
        rows = list(parse(args.log.read_text(encoding='utf-8', errors='replace').splitlines()))
        summary = report(rows)
    except (KeyError, ValueError, OSError) as e:
        cli.error(str(e))
    print('run,rate,mode,seconds,sent_hz,bg_hz,unique_hz,blend_hz,worker_ms,late,hit_pct')
    for i,r in enumerate(rows,1):
        print(','.join([str(i),str(r['rate'] or '?'),str(r['mode']),*report([r])]))
    print(','.join(['total','mixed','mixed',*summary]))


if __name__ == '__main__':
    main()
