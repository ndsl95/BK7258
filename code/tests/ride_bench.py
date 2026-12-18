"""Replay or collect CPU0 bench windows. Bench firmware, unbound board only."""
import argparse
import re
import time
from pathlib import Path

KEEP = re.compile(rb'(?:SKY_PREF |SKY_TIME |INTERNAL |OPTIONS |PART_BG |PART_FG |TIMING |BUS cfg=|SPRITES |RIDE_(?:CPU|TX|POWER|STATS) |BG_RATE |TAP_STATUS |TAP_RESULT |TAP_DONE |DUAL cpu=|CADENCE |LATENCY |INPUT_IRQ |TRACE matched=|CACHE direct=|KF_PSRAM )[\w= ./,\-]+')
BAD = re.compile(rb'FIRST_HOME_FRAME|TAP_ABORT|Assert at:|heartbeat timeout|data abort|overflow(?!s=0\b)', re.I)


def collect(port, log, hz, masks=None, modes=(1,2,0), tap=None, offset=0):
    import serial
    with log.open('xb') as dest, serial.Serial(port,115200,timeout=.03) as board:
        def cmd(command, expected, limit=2):
            board.write((command+'\r').encode('ascii'))
            data = bytearray()
            end = time.monotonic()+limit
            while time.monotonic()<end:
                data.extend(board.read(board.in_waiting or 1))
                if BAD.search(data):
                    raise RuntimeError('invalid window, check board state')
                if re.search(expected,data):
                    for line in KEEP.findall(data):
                        dest.write(line+b'\n')
                    dest.flush()
                    return bytes(data)
            raise RuntimeError('no confirmation for '+command)
        status = cmd('ap_cmd tap',rb'TAP_STATUS ready=1 stage=\d+ live=1 test=0')
        if tap is None:
            policy = re.search(rb'COPY_DEFAULT tap=(\d+)',status)
            tap = int(policy[1]) if policy else 2
            if tap not in (2,9,25,78):
                raise RuntimeError('unknown default copy policy')
        state = cmd('ap_cmd bg_hz',rb'BG_RATE target=\d+\r')
        old = int(re.search(rb'BG_RATE target=(\d+)',state)[1])
        flags = re.search(rb'OPTIONS value=(\d+)',state)
        if masks and not flags:
            raise RuntimeError('no profiling switches on this firmware')
        restore = ' '+flags[1].decode() if flags else ''
        try:
            for mask,mode in [(m,k) for m in masks or [None] for k in modes]:
                suffix = '' if mask is None else f' {mask}'
                state = cmd(f'ap_cmd bg_hz {hz}{suffix}',f'BG_RATE target={hz}'.encode())
                if mask is not None and not re.search(f'OPTIONS value={mask}\\r'.encode(),state):
                    raise RuntimeError('options rejected')
                cmd(f'ride {mode}',f'RIDE_CPU core=0 mode={mode} hz=50'.encode())
                if offset:
                    time.sleep(offset)
                data = cmd(f'ap_cmd tap {tap}',fr'TAP_DONE mode={tap}\r'.encode(),16)
                if not re.search(f'RIDE_STATS mode={mode} '.encode(),data):
                    raise RuntimeError('simulation not applied; check bindings or page')
        finally:
            board.write(b'ride 0\r')
            time.sleep(.3)
            board.write(f'ap_cmd bg_hz {old}{restore}\r'.encode())


def report(path, parts=False):
    log = path.read_bytes()
    if BAD.search(log):
        raise ValueError('aborted or unreliable measurement')
    chunks = re.split(rb'TAP_DONE mode=\d+',log)
    if len(chunks)<2 or b'TAP_RESULT' in chunks[-1]:
        raise ValueError('incomplete measurement')
    columns=None
    flags=-1
    if not parts: print('mode,seconds,foreground_hz,background_hz,local_sky_hz,detail_hz,gap_max_ms,rx,used,late')
    for block in chunks[:-1]:
        def read(tag):
            lines = [line for line in block.splitlines() if line.startswith(tag)]
            if len(lines)!=1:
                raise ValueError('missing or duplicated '+tag.decode())
            return {k:int(v) for k,v in re.findall(r'(\w+)=(\d+)',lines[0].decode())}
        r,t,d,q,c = map(read,[b'RIDE_STATS ',b'TAP_RESULT ',b'DUAL cpu=',b'LATENCY ',b'CACHE direct='])
        sec=t['us']/1e6
        if not (t['ready']==c['check']==1 and sec>0 and (not r['mode'] or r['used']>0)):
            raise ValueError('invalid measurement')
        # With a parked sky, unique keys still advance for the village.
        static_sky = b'SKY_TIME ' in block and read(b'SKY_TIME ')['parked']>0
        values = [r['mode'],sec,t['sent']/sec,d['bg']/sec,0 if static_sky else (d['unique']+d['blended'])/sec,
                  d['detail']/sec,q['max']/1000,r['rx'],r['used'],d['late']]
        if parts:
            bg,fg=read(b'PART_BG '),read(b'PART_FG ')
            opts=re.findall(rb'OPTIONS value=(\d+)',block)
            if opts: flags=int(opts[-1])
            latency=read(b'INPUT_IRQ ') if b'INPUT_IRQ ' in block else {}
            sprites=read(b'SPRITES ') if b'SPRITES ' in block else {}
            power=read(b'RIDE_POWER ') if b'RIDE_POWER ' in block else {}
            cadence=read(b'CADENCE ') if b'CADENCE ' in block else {}
            bus=read(b'BUS ') if b'BUS ' in block else {}
            row=dict(mode=r['mode'],tap=t['mode'],flags=flags,
                     foreground=round(values[2],3),background=round(values[3],3),
                     worker_us=d['worker_us'],**bg,**fg,late=d['late'],
                     p99_us=q['p99'],max_us=q['max'],over25=q['over25'],
                     rx=r['rx'],used=r['used'],misses=c['misses'],errors=c['errors'],
                     input_n=latency.get('n',''),input_p50_us=latency.get('p50',''),
                     input_p95_us=latency.get('p95',''),
                     sprite_frames=sprites.get('n',''),sprite_us=sprites.get('avg_us',''),
                     draw_us=t.get('draw',''),blend_hz=round(d['blended']/sec,3),
                     seq_gaps=power.get('gaps',''),hold_two=cadence.get('two',''),
                     hold_longer=cadence.get('longer',''),throttled=cadence.get('skip',''),
                     trial=bus.get('cfg',''),private_cache=bus.get('cache',''),
                     display_channel=bus.get('channel',''),
                     worker95=bus.get('worker95',''),draw95=bus.get('draw95',''))
            if columns is None:
                columns=list(row)
                print(','.join(columns))
            if list(row)!=columns:
                raise ValueError('inconsistent profile schema')
            print(','.join(map(str,row.values())))
        else:
            print(','.join(str(round(v,3)) for v in values))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log',type=Path)
    parser.add_argument('--port',help='run simulator on unbound bench board; omit for offline replay')
    parser.add_argument('--hz',type=int,choices=[30,36,40,45,60],default=60)
    parser.add_argument('--masks',nargs='+',type=int,choices=range(512))
    parser.add_argument('--modes',nargs='+',type=int,choices=[0,1,2],default=[1,2,0])
    parser.add_argument('--tap',type=int,choices=[2,5,7,8,9,10,11,12,15,17,18,19,20,21,*range(22,28),*range(32,37),*range(40,92)],help='copy trial, defaults to the firmware policy')
    parser.add_argument('--offset',type=float,default=0,help='seconds after ride starts before tap warmup')
    parser.add_argument('--parts',action='store_true',help='per-layer microseconds CSV')
    args=parser.parse_args()
    if not 0<=args.offset<=30:
        parser.error('--offset must be in [0,30]')
    if args.port:
        collect(args.port,args.log,args.hz,args.masks,args.modes,args.tap,args.offset)
    report(args.log,args.parts)
