from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tools/theme_compiler'))
from audit_u2 import ROOT, START, END, OWNER, migrate

raw = bytearray(b'\xff'*0x1000000)
raw[0] = raw[-1] = 12
assert migrate(raw).startswith(OWNER, START)
package = (ROOT/'build/native/001.bktheme').read_bytes()
legacy = (ROOT/'firmware/round66/1/u2.bin').read_bytes()
raw[0x600000:0x600000+len(legacy)] = legacy
raw[0x800000:0x800000+6955944] = package[606864:606864+6955944]
new = migrate(raw, package)
assert new[:START] == raw[:START] and new[END:] == raw[END:]
assert new[0x101000:0x101040]+new[0x102000:0x102000+len(package)-64] == package
raw[0x690000] = 1
for data in (raw, raw[:-1], new):
    try:
        migrate(data)
    except ValueError as ex:
        print('Refused:', ex)
    else:
        raise AssertionError('Expected refusal')
