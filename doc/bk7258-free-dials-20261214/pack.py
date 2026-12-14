from pathlib import Path
import json, zipfile, struct
root=Path(__file__).resolve().parent
names=json.loads((root/'names.js').read_text(encoding='utf8').split('=',1)[1])
assert set(map(int,names))==set(range(1,43))-{32,40}
files={'01':'行车仪表','02':'电芯电压','03':'保护板连接','04':'控制器连接','05':'温度与故障','05a':'驻车姿态','06':'显示设置'}
archive=root/'BK7258-40x7-PNG.zip'
assert len(list((root/'pages').glob('*/*.png')))==280
with zipfile.ZipFile(archive,'w',compression=zipfile.ZIP_STORED) as z:
 for key,name in names.items():
  d=key.zfill(2)
  for page,label in files.items():
   p=root/'pages'/d/(page+'.png')
   data=p.read_bytes()
   assert data[:8]==b'\x89PNG\r\n\x1a\n' and struct.unpack('>II',data[16:24])==(360,360)
   z.writestr(f'{d}-{name}/{page}-{label}.png',data)
with zipfile.ZipFile(archive) as z:
 assert len(set(z.namelist()))==280 and z.testzip() is None
 print(archive.name,archive.stat().st_size,'bytes, 280 PNGs, all OK')
