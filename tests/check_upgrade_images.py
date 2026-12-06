"""Verify compiled boot/app partition boundaries and Cortex-M vector words."""
from pathlib import Path
import struct
root=Path(__file__).resolve().parents[1]
def verify(path,low,high):
    image={};base=0
    for line in path.read_text().splitlines():
        if not line.startswith(':'): continue
        b=bytes.fromhex(line[1:]);assert sum(b)%256==0, 'HEX checksum'
        addr=int.from_bytes(b[1:3],'big');kind=b[3];data=b[4:-1]
        if kind==4:base=int.from_bytes(data,'big')<<16
        elif kind==0:image.update({base+addr+i:x for i,x in enumerate(data)})
    assert image and low==min(image) and max(image)<high, (path,'partition overlap')
    sp,pc=struct.unpack('<II',bytes(image[low+i] for i in range(8)))
    assert 0x20000000<sp<=0x20010000 and pc&1 and low<=(pc&~1)<high
    print(path,hex(min(image)),hex(max(image)),'PASS')
verify(root/'app/MDK-ARM/SSF/SSF.hex',0x08020000,0x08050000)
verify(root/'boot/project/Objects/rt-thread.hex',0x08000000,0x08020000)
prototype=root.parent/'prototype/firmware/app/MDK-ARM/SSF/SSF.hex'
if prototype.is_file():
    verify(prototype,0x08020000,0x08050000)
