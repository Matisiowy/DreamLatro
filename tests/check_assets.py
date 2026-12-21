#!/usr/bin/env python3
from pathlib import Path
import struct,json,re,itertools
from PIL import Image
root=Path(__file__).resolve().parents[1]
a=root/'assets'
names={'cards_atlas':(1024,512),'jokers_atlas':(1024,512),'rework_menu':(1024,512),'rework_ui':(512,512),'backdrop':(512,256)}
for name,(w,h) in names.items():
    data=(a/f'dreamcast/{name}.dt').read_bytes()
    fourcc,size,version,hs,_,_,width,height,mode,*_=struct.unpack_from('<4sIBBBBHHIIII',data)
    assert (fourcc,size,version,hs,width,height)==(b'DcTx',len(data),0,0,w,h)
    assert len(data)==32+w*h*2
    assert mode>>26 == 5 # ARGB4444 + linear (not twiddled)
    assert 8<<(mode>>3&7)==w and 8<<(mode&7)==h
    im=Image.open(a/('rework/ui_atlas.png' if name=='rework_ui' else 'rework/menu_atlas.png' if name=='rework_menu' else 'rework/backdrop.png' if name=='backdrop' else 'rework/jokers_v10.png' if name=='jokers_atlas' else f'generated/{name}.png')).convert('RGBA')
    px=im.get_flattened_data() if hasattr(im,'get_flattened_data') else im.getdata()
    for (r,g,b,alpha),(word,) in zip(px,struct.iter_unpack('<H',data[32:])):
        assert word==((alpha>>4)<<12|(r>>4)<<8|(g>>4)<<4|b>>4)
manifest=json.loads((a/'rework/ui_atlas.json').read_text())
sprites=manifest['sprites'];ww,hh=manifest['size']
for x,y,w,h in sprites.values():assert x>=0 and y>=0 and w>0 and h>0 and x+w<=ww and y+h<=hh
for (x,y,w,h),(u,v,a,b) in itertools.combinations(sprites.values(),2):
    assert x+w<=u or u+a<=x or y+h<=v or v+b<=y
for c in 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+-/$?<>=':assert f'GLYPH_{ord(c)}' in sprites
menu=[tuple(map(int,m)) for m in re.findall(r'\{(\d+),(\d+),(\d+),(\d+)\}',(root/'src/generated/rework_menu.h').read_text())]
assert len(menu)==30
for x,y,w,h in menu:assert x>=0 and y>=0 and w>0 and h>0 and x+w<=1024 and y+h<=512
for (x,y,w,h),(u,v,a,b) in itertools.combinations(menu,2):assert x+w<=u or u+a<=x or y+h<=v or v+b<=y
for name,n in [('cards_atlas.h',52),('jokers_atlas.h',50),('menu_atlas_v2.h',30)]:
    txt=(root/'src/generated'/name).read_text()
    uv=re.findall(r'([0-9.]+)f,\s*([0-9.]+)f,\s*([0-9.]+)f,\s*([0-9.]+)f',txt)
    assert len(uv)>=n,(name,len(uv))
    for u0,v0,u1,v1 in uv[:n]:
        u0,v0,u1,v1=map(float,(u0,v0,u1,v1));assert 0<=u0<u1<=1 and 0<=v0<v1<=1
print(f'PASS: 5 native pages, exact ARGB4444 pixels, {len(sprites)} non-overlapping UI regions, 30 menu regions, existing UV ranges')
