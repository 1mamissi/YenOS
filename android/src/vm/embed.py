"""Embed the unmodified YenOS reset ROM in the touch simulator."""
from pathlib import Path
folder = Path(__file__).resolve().parents[2]/'build'
data = (folder/'YenOS.rom').read_bytes()
assert len(data)==65536 and data[-16]==0xea
with (folder/'image.h').open('w') as f:
    f.write('static const B image[]={\n')
    for i in range(0,len(data),32):
        f.write(','.join(str(b) for b in data[i:i+32])+',\n')
    f.write('};\n')
