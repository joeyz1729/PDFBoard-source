# SPDX-License-Identifier: GPL-3.0-only
"""Build Windows multi-size icons from the original rectangle-only pixel SVG.
No third-party imaging dependencies; nearest-cell rendering preserves hard edges.
"""
from pathlib import Path
import struct, zlib, xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
rects=[]
for r in ET.parse(root/'resources/pdfboard/app.svg').getroot():
    if r.tag.endswith('rect'):
        rects.append((*[int(r.get(k)) for k in ('x','y','width','height')],r.get('fill')))
# Optical 16 px version: remove fine paper rules and preserve a two-pixel pencil.
small=[(2,1,12,14,'#A55936'),(1,2,14,12,'#A55936'),(3,2,6,10,'#FFF5DE'),(9,5,2,7,'#FFF5DE'),(9,3,1,2,'#E2C59F'),(10,4,1,1,'#E2C59F'),(4,5,3,1,'#CEB18D'),(4,7,3,1,'#CEB18D')]
for x,y in [(8,11),(9,10),(10,9),(11,8),(12,7)]:small.append((x,y,2,2,'#3D342C'))
for x,y in [(8,11),(9,10),(10,9),(11,8),(12,7)]:small.append((x,y,1,1,'#EDB966'))
small.extend([(12,6,2,1,'#E7B59B'),(7,12,1,1,'#3D342C')])
def chunk(kind,data):return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data)&0xffffffff)
def png(size):
    data=bytearray(size*size*4); source=small if size==16 else rects;grid=16 if size==16 else 32
    for x,y,w,h,color in source:
        rgba=bytes.fromhex(color[1:])+b'\xff'
        for py in range(size):
            for px in range(size):
                if x<=((px+.5)*grid/size)<x+w and y<=((py+.5)*grid/size)<y+h:
                    pos=(py*size+px)*4;data[pos:pos+4]=rgba
    rows=b''.join(b'\x00'+data[y*size*4:(y+1)*size*4] for y in range(size))
    return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',size,size,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(rows,9))+chunk(b'IEND',b'')
sizes=[16,24,32,48,64,128,256];images=[png(n) for n in sizes]
header=struct.pack('<HHH',0,1,len(sizes));offset=6+16*len(sizes);entries=b''
for n,data in zip(sizes,images):
    entries+=struct.pack('<BBBBHHII',n%256,n%256,0,0,1,32,len(data),offset);offset+=len(data)
(root/'resources/win/PDFBoard.ico').write_bytes(header+entries+b''.join(images))
preview=root.parent/'design-previews/pixel-icons'
for n,data in zip(sizes,images):(preview/f'a-{n}.png').write_bytes(data)
# nmake tracks the .rc timestamp, not its nested ICON file references.
(root/'resources/win/OpenBoard.rc').touch()
print('Generated PDFBoard.ico:',sizes)
