#!/usr/bin/env python3
"""Convert the user-supplied CHILL pack to Dreamcast PCM. No downloads."""
import argparse, io, pathlib, subprocess, tempfile, zipfile, shutil
ROOT=pathlib.Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser()
p.add_argument('archive',type=pathlib.Path)
p.add_argument('--fallback',action='store_true',help='also regenerate embedded 8-second debug excerpt')
args=p.parse_args()
out=ROOT/'disc_data/music'
tracks=['Americano','Apple Pie','Bagels','Café Frappé','Cappuccino','Caramel Macchiato','Carrot Cake','Champagne','Chantilly','Chocolate','Coffee Liqueur','Cookie','Creamer','Croissant','Decaffeinato','Donut','Latte Coco','Latte Macchiato','Metropolitan','Milkshake','Mocaccino','Sofa','Vanilla Shake']
if not shutil.which('ffmpeg'): raise SystemExit('Install ffmpeg first.')
with zipfile.ZipFile(args.archive) as z, tempfile.TemporaryDirectory() as tmp:
    tmp=pathlib.Path(tmp)
    members={pathlib.PurePosixPath(n).stem:n for n in z.namelist() if n.lower().endswith('.zip')}
    if set(tracks)!=set(members): raise SystemExit(f'Unexpected track list: {set(tracks)^set(members)}')
    total=0
    for i,name in enumerate(tracks,1):
        with zipfile.ZipFile(io.BytesIO(z.read(members[name]))) as inner:
            mp3s=[n for n in inner.namelist() if n.lower().endswith('.mp3')]
            if len(mp3s)!=1: raise SystemExit(f'{name}: expected one MP3')
            src=tmp/'input.mp3';src.write_bytes(inner.read(mp3s[0]))
            dest=tmp/f'{i:02}.pcm'
            base=['ffmpeg','-nostdin','-v','error','-y','-i',str(src),'-vn','-ac','2','-ar','22050']
            subprocess.run(base+['-f','s16le',str(dest)],check=True)
            size=dest.stat().st_size
            if size<4096 or size%4: raise SystemExit(f'Invalid PCM: {name}')
            total+=size
            print(f'{i:02} {name} {size/88200:.1f}s',flush=True)
            if args.fallback and i==1:
                fb=tmp/'fallback.pcm'
                subprocess.run(base+['-ss','15','-t','8','-af','afade=t=in:st=0:d=0.15,afade=t=out:st=7.65:d=0.35','-f','s16le',str(fb)],check=True)
                if fb.stat().st_size!=705600: raise SystemExit('Unexpected fallback length')
                shutil.copyfile(fb,ROOT/'assets/audio/fallback.pcm')
    if total>620*1024*1024: raise SystemExit('Music would exceed conservative CD capacity')
    out.mkdir(parents=True,exist_ok=True)
    for i in range(1,len(tracks)+1): shutil.copyfile(tmp/f'{i:02}.pcm',out/f'{i:02}.pcm')
    shutil.copyfile(ROOT/'MUSIC_LICENSE.txt',out/'license.txt')
    (out/'tracks.txt').write_text('\n'.join(f'{i:02} {name}' for i,name in enumerate(tracks,1))+'\n',encoding='utf-8')
    print(f'{len(tracks)} tracks, {total/1024**2:.1f} MiB')
