"""Parse complete Scene2 or Scene5 TAP windows. No device access or raw log echo."""
import argparse
import re
from pathlib import Path


def fields(line):
    return {k: int(v) for k, v in re.findall(r'\b(\w+)=(\d+)', line)}


def parse(lines):
    row = None
    pending = {}
    rate = None
    for number, line in enumerate(lines, 1):
        if re.search(r'ANIM requested=\d+x', line):
            rate = fields(line)['requested']
        if re.search(r'overflows=[1-9]|DASH_PAGE |FIRST_HOME_FRAME', line):
            raise ValueError(f'line {number}: split out overflow, navigation or reboot')
        if re.search(r'TAP_ABORT|LATENCY invalid=|assert at:|heartbeat timeout', line, re.I):
            raise ValueError(f'line {number}: aborted or invalid timing')
        for prefix, label in [('LATENCY irq_gap_us ', 'gap'), ('TRACE matched=', 'trace')]:
            if prefix not in line:
                continue
            if row is not None or label in pending:
                raise ValueError(f'line {number}: duplicate or misplaced {label}')
            values = fields(line)
            quantiles = [values[k] for k in ('p50','p95','p99','max')]
            if quantiles != sorted(quantiles):
                raise ValueError(f'line {number}: invalid percentiles')
            if label == 'trace':
                pair = re.search(r'matched=(\d+)/(\d+)', line)
                if not pair or not 0 < int(pair[1]) <= int(pair[2]):
                    raise ValueError(f'line {number}: invalid trace length')
                values['frames'] = int(pair[2])
            elif not 0 <= values['streak'] <= values['over25'] <= values['n']:
                raise ValueError(f'line {number}: invalid slow count')
            pending[label] = values
        if 'TAP_RESULT mode=' in line:
            if row is not None:
                raise ValueError(f'line {number}: missing TAP_DONE')
            row = fields(line)
            row['rate'] = rate
            row.update(pending)
            pending = {}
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
    if row is not None or pending:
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
    cli.add_argument('--timings', action='store_true', help='per-window Scene5 quantiles, in microseconds')
    args = cli.parse_args()
    try:
        rows = list(parse(args.log.read_text(encoding='utf-8', errors='replace').splitlines()))
        summary = report(rows)
    except (KeyError, ValueError, OSError) as e:
        cli.error(str(e))
    if args.timings:
        columns = [('gap', k) for k in 'n p50 p95 p99 max over25 streak'.split()]
        columns += [('trace', k) for k in 'matched frames p50 p95 p99 max changes delayed_changes input_max reusable'.split()]
        if any(k not in r.get(group, {}) for r in rows for group,k in columns):
            cli.error('incomplete Scene5 gap or trace fields')
        print('run,rate,mode,draw_us,' + ','.join(g+'_'+k for g,k in columns))
        for i,r in enumerate(rows,1):
            print(','.join(map(str,[i,r['rate'] or '?',r['mode'],r.get('draw','?'),
                                    *(r[g][k] for g,k in columns)])))
        return
    print('run,rate,mode,seconds,sent_hz,bg_hz,unique_hz,blend_hz,worker_ms,late,hit_pct')
    for i,r in enumerate(rows,1):
        print(','.join([str(i),str(r['rate'] or '?'),str(r['mode']),*report([r])]))
    print(','.join(['total','mixed','mixed',*summary]))


if __name__ == '__main__':
    main()
