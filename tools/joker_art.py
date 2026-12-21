"""Offline pixel-art atlas for DreamLatro's original Signal Deck Jokers."""
from PIL import Image,ImageDraw,ImageFont
import math,re,random
def pack(root):
    base=Image.open(root/'assets/generated/jokers_atlas.png').convert('RGBA')
    entries=re.findall(r'^J\(([^,]+),"([^"]+)","([^"]+)",([^\n]+)\)',(root/'src/joker_extra.def').read_text(),re.M)
    assert len(entries)==33
    atlas=Image.new('RGBA',(1024,512))
    rect=[]
    orig=[0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16]
    for i in range(50):
        x=(i%14)*72+4;y=(i//14)*104+4
        if i<17:
            j=orig[i];im=base.crop((8+j%6*72,8+j//6*104,72+j%6*72,104+j//6*104))
        else:
            ident,name,effect,other=entries[i-17]
            k=i-17;rand=random.Random(0xDCE0+k)
            colors=[('#152b45','#5de3df','#cdf5cf'),('#322342','#f39edb','#ffe3b5'),('#263a27','#aee36a','#f7e1a0'),('#47292a','#ff9b69','#f9e4ac'),('#222c52','#9aacff','#d7ecff'),('#3e3524','#ffcb65','#ffefb9')]
            bg,fg,light=colors[k%len(colors)]
            im=Image.new('RGBA',(64,96),bg);d=ImageDraw.Draw(im)
            d.rounded_rectangle((1,1,62,94),radius=4,outline=fg,width=2)
            d.rectangle((5,6,58,89),outline='#101722')
            for _ in range(65):
                xx=rand.randrange(8,56);yy=rand.randrange(11,83);d.point((xx,yy),fill='#53616d')
            # Signal-specific central emblems, baked sprites (no runtime geometry).
            cx,cy=32,42
            if k%6==0:
                for r in (18,12,6):d.arc((cx-r,cy-r,cx+r,cy+r),20+k*7,290+k*7,fill=fg,width=2)
                d.line((32,42,45,24),fill=light,width=3)
            elif k%6==1:
                for j in range(3+(k%4)):
                    xx=12+j*9;h=rand.randrange(9,32);d.rectangle((xx,57-h,xx+5,57),fill=fg);d.point((xx+2,57-h),fill=light)
            elif k%6==2:
                for j in range(5):d.line((12+j*9,25,48-j*6,59),fill=fg,width=2)
                d.polygon([(32,19),(49,42),(32,64),(15,42)],outline=light,width=2)
            elif k%6==3:
                for j in range(4):
                    xx=13+(j%2)*23;yy=23+(j//2)*23;d.rounded_rectangle((xx,yy,xx+15,yy+15),radius=3,outline=fg,width=2);d.line((xx,yy+7,xx+15,yy+7),fill=light)
            elif k%6==4:
                for j in range(8):
                    a=j*math.pi/4+k*.21;xx=int(cx+18*math.cos(a));yy=int(cy+18*math.sin(a));d.line((cx,cy,xx,yy),fill=fg,width=2);d.rectangle((xx-2,yy-2,xx+2,yy+2),fill=light)
                d.ellipse((26,36,38,48),fill=bg,outline=light,width=2)
            else:
                d.polygon([(32,19),(52,38),(43,61),(21,61),(12,38)],outline=fg,width=3)
                for j in range(4):d.line((18+j*8,43-j*5,45-j*5,50+j*2),fill=light,width=2)
            d.rectangle((6,70,57,86),fill='#0c1520',outline=fg)
            code=''.join(v[0] for v in name.split()) if ' ' in name else name[:3]
            d.text((32,79),code,anchor='mm',fill=light,font=ImageFont.load_default())
            d.text((8,9),f'{i+1:02}',fill=light,font=ImageFont.load_default())
        atlas.paste(im,(x,y));rect.append((x,y,64,96))
    h=['#ifndef DREAMLATRO_JOKERS_ATLAS_H','#define DREAMLATRO_JOKERS_ATLAS_H','#define JOKER_ATLAS_W 1024','#define JOKER_ATLAS_H 512','#define JOKER_ATLAS_COUNT 50','typedef struct {float u0,v0,u1,v1;} JokerSpriteUV;','static const JokerSpriteUV g_joker_sprite_uv[50]={']
    h+=['    {%.8ff, %.8ff, %.8ff, %.8ff},'%((x+.5)/1024,(y+.5)/512,(x+w-.5)/1024,(y+h-.5)/512) for x,y,w,h in rect]
    h+=['};','#endif']
    return atlas, ('\n'.join(h)+'\n').encode()
