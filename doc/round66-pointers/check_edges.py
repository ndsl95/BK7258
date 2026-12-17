"""Check every whole km/h against the visible circle, including faint outlines."""
from pathlib import Path
import json
import math

assets = Path(__file__).resolve().parents[1] / 'round66/assets'


def centers(theme, dial):
    limit = dial.get('max_kmh') or 160
    points = [(round(x), round(y)) for x, y in dial['points']]
    for speed in range(limit + 1):
        if theme == 66:
            x = round(41 + 54 * speed / limit)
            y = round(159 - 89 * speed / limit)
            yield speed, x, y
            yield speed, 360 - x, y
            continue
        k, rem = divmod(speed * (len(points) - 1), limit)
        x, y = points[k]
        if rem:
            x, y = [(a * (limit - rem) + b * rem + limit // 2) // limit
                    for a, b in zip(points[k], points[k + 1])]
        yield speed, x, y


def check(theme):
    folder = assets / str(theme)
    dial = json.loads((folder / 'theme.json').read_text(encoding='utf8'))
    data = (folder / 'pointer.rgb').read_bytes()
    assert len(data) == 7745 and data[0] == theme and data[1] in (0, 1)
    for speed, x, y in centers(theme, dial):
        cs, sn = 256, 0
        if data[1]:
            mag = math.hypot(x - 180, y - 180)
            cs, sn = round((180 - y) * 256 / mag), round((x - 180) * 256 / mag)
        for j in range(-12, 13):
            for i in range(-12, 13):
                px = x - i if theme == 66 and x > 180 else x + i
                if (px - 179.5)**2 + (y + j - 179.5)**2 < 179.5**2:
                    continue
                # Same Q8 inverse rotation and four opacity samples as pointer_head.
                u = 24 + ((i * cs + j * sn + 64) >> 7)
                v = 24 + ((j * cs - i * sn + 64) >> 7)
                if 0 <= u < 49 and 0 <= v < 49:
                    alpha = sum(data[4 + 3 * (v * 50 + u + w)] for w in (0, 1, 50, 51))
                    assert not alpha, (theme, speed, px, y + j, alpha)


if __name__ == '__main__':
    for theme in [*range(43, 61), *range(62, 67), *range(79, 109)]:
        check(theme)
    print('PASS 53 pointer silhouettes at all whole speeds')
