"""Read-only TAP1 cache sizing and Scene21 ANIM_RATE window summary."""
import argparse
from collections import defaultdict
from pathlib import Path
import math
import re


def budget(args):
    counts, anchors = args.counts, args.anchors
    if len(counts) != len(anchors) or any(not 1 <= n <= 256 or not 0 <= a <= n
                                             for n, a in zip(counts, anchors)):
        raise ValueError("provide a valid anchor count for each tier")
    if not 1 <= args.tiles <= 32400 or min(args.current, *args.slots) < 0:
        raise ValueError("invalid tile or slot count")
    if args.free is not None and args.free < 0:
        raise ValueError("free bytes must be nonnegative")
    if args.period is not None and (not math.isfinite(args.period) or args.period <= 0):
        raise ValueError("period must be positive seconds")
    header = 259224 + 34 * args.tiles
    stride = 2 * args.tiles
    need = [n-a for n, a in zip(counts, anchors)]
    print(f"header_B={header} stride_B={stride} package_B={header+stride*sum(counts)}")
    print(f"dynamic={need} single_tier_slots={max(need)} all_tier_slots={sum(need)}")
    if args.period is not None:
        print(f"last_tier_reread_Bps={need[-1]*stride/args.period:.1f}")
    print("slots pool_B delta_B spare_after_largest_tier estimated_free_B")
    for slots in args.slots:
        delta = (slots - args.current) * stride
        free = "-" if args.free is None else args.free - delta
        print(slots, header + (sum(anchors)+slots)*stride, delta, slots-max(need), free)


def report(path):
    data = path.read_text(encoding="utf-8-sig")
    if re.search(r"TAP_ABORT|DASH_PAGE |FIRST_HOME_FRAME|overflows=[1-9]|LATENCY invalid=", data):
        raise ValueError("split interrupted or invalid runs before comparing")
    fields = {
        "ANIM_RATE": "mode x slots", "TAP_RESULT": "mode us sent ready",
        "DUAL": "bg unique blended", "RIDE_STATS": "mode",
        "CACHE": "misses errors check", "LATENCY": "over25 max",
        "RIDE_POWER": "gaps", "TAP_DONE": "mode",
    }
    groups = defaultdict(lambda: defaultdict(int))
    window = {}
    for line_no, raw in enumerate(data.splitlines(), 1):
        line = raw.strip()
        label = line.split(" ", 1)[0]
        if label not in fields:
            continue
        if label in window or (not window and label != "ANIM_RATE"):
            raise ValueError(f"line {line_no}: duplicate or misplaced {label}")
        v = dict(re.findall(r"\b(\w+)=(\d+)(?=\s|$)", line))
        if label == "ANIM_RATE":
            rate = re.search(r"\bx=(1|1\.5|2)(?=\s|$)", line)
            if not rate:
                raise ValueError(f"line {line_no}: expected x=1, x=1.5 or x=2")
            v["x"] = rate[1]
        window[label] = {k: v[k] if k == "x" else int(v[k]) for k in fields[label].split()}
        if label != "TAP_DONE":
            continue
        a, t, d, c = (window[k] for k in ("ANIM_RATE", "TAP_RESULT", "DUAL", "CACHE"))
        if not (a["mode"] == t["mode"] == window[label]["mode"] and t["us"] > 0
                and t["ready"] == c["check"] == 1 and c["errors"] == 0):
            raise ValueError(f"line {line_no}: inconsistent or failed measurement")
        key = (window["RIDE_STATS"]["mode"], a["x"], a["slots"], t["mode"])
        g = groups[key]
        g["windows"] += 1
        g["us"] += t["us"]
        g["sent"] += t["sent"]
        g["bg"] += d["bg"]
        g["sky"] += d["unique"] + d["blended"]
        g["misses"] += c["misses"]
        g["over25"] += window["LATENCY"]["over25"]
        g["max"] = max(g["max"], window["LATENCY"]["max"])
        g["gaps"] += window["RIDE_POWER"]["gaps"]
        window = {}
    if window or not groups:
        raise ValueError("incomplete input or no ANIM_RATE windows")
    print("ride x slots tap windows seconds sent_Hz bg_Hz sky_est_Hz misses misses_s over25 max_ms gaps")
    for key, g in sorted(groups.items()):
        s = g["us"] / 1e6
        print(*key, g["windows"], f"{s:.3f}", *(f"{g[k]/s:.2f}" for k in ("sent","bg","sky")),
              g["misses"], f"{g['misses']/s:.2f}", g["over25"], f"{g['max']/1000:.3f}", g["gaps"])


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    sub = cli.add_subparsers(dest="command", required=True)
    b = sub.add_parser("budget", help="360x360 TAP1 only, sizes in bytes")
    for flag in ("counts", "anchors", "slots"):
        b.add_argument("--"+flag, nargs="+", type=int, required=True)
    b.add_argument("--tiles", type=int, required=True)
    b.add_argument("--current", type=int, required=True)
    b.add_argument("--free", type=int, help="display pool free bytes with current cache allocated")
    b.add_argument("--period", type=float, help="seconds per loop in final tier")
    sub.add_parser("report", help="normalized Scene21 cache trial log").add_argument("path", type=Path)
    args = cli.parse_args()
    try:
        if args.command == "budget":
            budget(args)
        else:
            report(args.path)
    except (OSError, ValueError, KeyError) as exc:
        cli.error(f"cannot evaluate input: {exc}")
