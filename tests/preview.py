#!/usr/bin/env python3
"""Composite actual host-captured sprite quads using decoded ARGB4444 pages.
Not an emulator; rotated quads are approximated as axis-aligned in this preview."""
import csv, struct, sys
from pathlib import Path
from PIL import Image, ImageChops
root=Path(__file__).resolve().parents[1]
names=['rework_ui','cards_atlas','jokers_atlas','rework_menu','backdrop']
pages=[]
for name in names:
    data=(root/f'assets/dreamcast/{name}.dt').read_bytes()
    w,h=struct.unpack_from('<HH',data,12)
    pixels=[((v>>8&15)*17,(v>>4&15)*17,(v&15)*17,(v>>12&15)*17) for (v,) in struct.iter_unpack('<H',data[32:])]
    im=Image.new('RGBA',(w,h));im.putdata(pixels);pages.append(im)
wanted={0:'menu',1:'options',3:'setup',4:'seed',5:'blind_select',7:'pause',31:'gameplay',69:'scoring',281:'cleared',283:'shop',286:'workshop',287:'inventory',288:'cache',289:'cache_open',291:'collection',292:'awards',293:'trace',294:'victory'}
out=Path(sys.argv[2]);out.mkdir(parents=True,exist_ok=True)
frames={i:Image.new('RGBA',(640,480),(0,0,0,255)) for i in wanted}
with open(sys.argv[1]) as f:
    for row in csv.reader(f):
        frame,page=map(int,row[:2])
        if frame not in frames:continue
        x,y,x1,y1,u,v,u1,v1=map(float,row[2:10])
        x,y,x1,y1=map(round,(x,y,x1,y1))
        if x1<=x or y1<=y:continue
        im=pages[page]
        crop=im.crop((int(u*im.width),int(v*im.height),min(im.width,int(u1*im.width)+1),min(im.height,int(v1*im.height)+1)))
        crop=crop.resize((x1-x,y1-y),Image.Resampling.NEAREST)
        a,r,g,b=bytes.fromhex(row[10])
        if (a,r,g,b)!=(255,255,255,255):crop=ImageChops.multiply(crop,Image.new('RGBA',crop.size,(r,g,b,a)))
        frames[frame].alpha_composite(crop,(x,y))
for i,im in frames.items():im.convert('RGB').save(out/(wanted[i]+'.png'))
