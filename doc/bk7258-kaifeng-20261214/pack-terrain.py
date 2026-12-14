"""Pack the 456px IMU landscape as a 256-entry RGB565 tile dictionary."""
from pathlib import Path
import cv2
import numpy as np

root = Path(__file__).resolve().parent
art = cv2.imread(str(root / "terrain.png"))
assert art.shape == (456, 456, 3)
# 152 x 228 indices, 6 pixels per tile. The AP expands once into PSRAM.
tiles = art[:, :, ::-1].reshape(228, 2, 152, 3, 3).transpose(0, 2, 1, 3, 4)
cv2.setNumThreads(1)
cv2.setRNGSeed(456)
_, indices, colors = cv2.kmeans(
    tiles.reshape(-1, 18).astype(np.float32), 256, None,
    (cv2.TERM_CRITERIA_EPS | cv2.TERM_CRITERIA_MAX_ITER, 35, 0.2),
    1, cv2.KMEANS_PP_CENTERS)
r, g, b = np.rint(colors.reshape(-1, 3)).astype(np.uint16).T
rgb565 = (r >> 3) << 11 | (g >> 2) << 5 | (b >> 3)
with (root / 'kaifeng_terrain.inc').open('w', newline='\n') as out:
    for kind, name, data in [('uint16_t', 'kf_tiles', rgb565), ('uint8_t', 'kf_map', indices.ravel())]:
        print(f'static const {kind} {name}[] = {{', file=out)
        for i in range(0, len(data), 24):
            print(','.join(map(str, data[i:i+24])) + ',', file=out)
        print('};', file=out)