#!/usr/bin/env python3
"""Original procedural audio for DreamLatro. Requires numpy, no samples from other games."""
from pathlib import Path
import numpy as np
import wave, json
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'assets/audio';OUT.mkdir(exist_ok=True)
RATE=22050; rng=np.random.default_rng(20261221)
def time(d):return np.arange(round(d*RATE))/RATE
def osc(f,t):return np.sin(2*np.pi*f*t)
def env(t,attack,decay):return np.minimum(t/attack,1)*np.exp(-t/decay)
def chirp(t,f0,f1):return np.sin(2*np.pi*(f0*t+(f1-f0)*t*t/(2*max(t[-1],1e-5))))
def noise(t):
    n=rng.normal(0,1,len(t));return n-np.r_[0,n[:-1]]*.6
def tone(f,d=.2):
    t=time(d);return (.65*osc(f,t)+.25*osc(f*2.01,t)+.1*osc(f*3,t))*env(t,.004,d*.24)
def sweep(d,f0,f1):t=time(d);return chirp(t,f0,f1)*env(t,.004,d*.33)
def paper(d):
    t=time(d);return (.7*noise(t)+.3*chirp(t,540,95))*env(t,.009,d*.23)
def chord(notes,d):
    t=time(d);return sum((.72*osc(f,t)+.28*osc(f*2.01,t))*env(t,.012,d*.3) for f in notes)/len(notes)
def seq(notes,spacing=.09,d=.22):
    a=np.zeros(round((len(notes)*spacing+d)*RATE))
    for i,f in enumerate(notes):
        v=tone(f,d); k=round(i*spacing*RATE);a[k:k+len(v)]+=v
    return a
sfx={}
sfx['MOVE']=tone(620,.075);sfx['SELECT']=paper(.14)+sweep(.14,250,560)*.25
sfx['UNSELECT']=sweep(.10,500,200);sfx['DISCARD']=paper(.30)
sfx['PLAY']=paper(.19)*.45+sweep(.19,160,50)*.65
sfx['DEAL']=paper(.16)*.8+sweep(.16,190,360)*.35
for i,f in enumerate([440,523.25,659.25,783.99,880]):sfx['CHIP'+str(i)]=tone(f,.18)
sfx['JOKER']=seq([554.37,830.61,1108.73],.065,.24)
sfx['TOTAL']=seq([329.63,493.88,659.25,987.77],.065,.25)
sfx['BUY']=seq([783.99,1046.5,1318.51],.05,.17)
sfx['WIN']=seq([392,493.88,587.33,783.99,987.77],.105,.38)
sfx['LOSE']=seq([392,311.13,246.94,196],.13,.37)
sfx['CONFIRM']=tone(740,.12);sfx['BACK']=sweep(.13,660,330)
sfx['REROLL']=paper(.24)*.4+sweep(.24,320,880)*.4
def fade(a):
    n=min(len(a)//2,round(RATE*.009));a=a.copy();a[:n]*=np.linspace(0,1,n);a[-n:]*=np.linspace(1,0,n);return a
blob=bytearray(); meta=[]
for name,a in sfx.items():
    a=fade(a);a*=.78/max(1e-6,np.max(np.abs(a)))
    pcm=np.rint(a*32767).astype('<i2').tobytes();pcm+=bytes((-len(pcm))%32)
    meta.append((name,len(blob),len(pcm)));blob.extend(pcm)
(OUT/'sfx.pcm').write_bytes(blob)
# 8-bar original FM-style electric piano / bass / drum lounge groove.
bpm=104; beat=60/bpm;n=round(32*beat*RATE);mix=np.zeros(n)
def add(a,start,gain):
    k=round(start*beat*RATE)%n
    idx=(np.arange(len(a))+k)%n
    np.add.at(mix,idx,a*gain)
def hz(m):return 440*2**((m-69)/12)
def ep(note,d):
    t=time(d);f=hz(note);e=env(t,.015,d*.48)
    return (np.sin(2*np.pi*f*t+1.6*np.exp(-t*5)*osc(f*2,t))*.78+osc(f*2,t)*.18)*e
def bass(note,d):
    t=time(d);f=hz(note);return (osc(f,t)+.24*osc(f*2,t)+.12*osc(f*3,t))*env(t,.009,d*.55)
def kick():
    t=time(.22);return np.sin(2*np.pi*(48*t+8*(1-np.exp(-t*20))))*env(t,.004,.065)
def snare():
    t=time(.19);return (.67*noise(t)+.25*osc(176,t))*env(t,.003,.055)
def hat(d):
    t=time(d);return noise(t)*env(t,.002,d*.25)
# Dm9, G13, Cmaj9, Fmaj7#11, Bm7b5, E7b9, Am9, A7sus
voicings=[(38,[53,57,60,64]),(43,[53,59,64,69]),(36,[52,55,59,62]),(41,[52,57,59,60]),(35,[50,53,57,62]),(40,[50,56,59,65]),(45,[55,59,60,64]),(45,[55,57,62,67])]
melody=[[(.75,76),(1.5,74),(2.75,72)],[(.5,71),(2.5,69)],[(0,67),(1.75,71),(2.5,74)],[(.75,76),(2.75,71)],[(.5,69),(1.75,65),(3,62)],[(.5,68),(2.5,71)],[(0,72),(1.75,76),(3,79)],[(.75,76),(2.5,74)]]
for bar,(root,notes) in enumerate(voicings):
    b=bar*4
    for at,d in [(0,1.30),(1.55,.72),(2.75,.95)]:
        for j,note in enumerate(notes):add(ep(note,d),b+at+j*.015,.052)
    for at,note,d in [(0,root,.47),(1.5,root+12,.28),(2,root+7,.48),(3.25,root+12,.26)]:add(bass(note,d),b+at,.18)
    for at in (0,2,2.75):add(kick(),b+at,.14)
    for at in (1,3):add(snare(),b+at,.066)
    for i in range(8):add(hat(.055 if i%2==0 else .11),b+i*.5+(0.055 if i%2 else 0),.026 if i%2 else .016)
    for at,note in melody[bar]:
        add(ep(note,.32),b+at,.07);add(ep(note,.25),b+at+.75,.022)
mix=np.tanh(mix*1.35);mix*=.88/max(.001,np.max(np.abs(mix)))
# AICA signed 8-bit PCM: byte count = sample count, no codec dependency.
dither=(rng.random(n)-rng.random(n))*.65
signed=np.clip(np.rint(mix*127+dither),-127,127).astype(np.int8)
(OUT/'music.pcm').write_bytes(signed.tobytes())
with wave.open(str(OUT/'Midnight-Shift-preview.wav'),'wb') as w:
    w.setnchannels(1);w.setsampwidth(1);w.setframerate(RATE);w.writeframes((signed.astype(np.int16)+128).astype(np.uint8).tobytes())
# Two additional original tracks, rendered offline and streamed as a playlist.
def extra_track(bpm_value,roots,bright):
    global bpm,beat,n,mix
    bpm=bpm_value;beat=60/bpm;n=round(32*beat*RATE);mix=np.zeros(n)
    for bar,root in enumerate(roots):
        b=bar*4
        chord_notes=[root+12,root+19,root+22,root+26] if not bright else [root+12,root+16,root+19,root+23]
        for j,note in enumerate(chord_notes):
            add(ep(note,1.5),b+j*.035,.055)
            add(ep(note,1.1),b+2+j*.02,.035)
        for t,note in [(0,root),(1.5,root+7),(2.5,root+12),(3.25,root+7)]:add(bass(note,.45),b+t,.15)
        for at in (0,2):add(kick(),b+at,.17)
        for at in (1,3):add(snare(),b+at,.06)
        for i in range(8):add(hat(.08),b+i*.5,.014)
        for j,offset in enumerate([24,26,31,29,26,24]):
            add(ep(root+offset,.25),b+.25+j*.5,.05 if bright else .035)
    mix=np.tanh(mix*1.3);mix*=.80/max(.001,np.max(np.abs(mix)));mix=fade(mix)
    return np.clip(np.rint(mix*127),-127,127).astype(np.int8)
tracks=[signed,extra_track(116,[36,39,41,43,36,39,34,41],False),extra_track(92,[41,45,38,43,41,45,36,43],True)]
names=['Midnight-Shift','Low-Orbit','Neon-Afterglow']
for name,track in zip(names,tracks):
    with wave.open(str(OUT/(name+'-preview.wav')),'wb') as w:
        w.setnchannels(1);w.setsampwidth(1);w.setframerate(RATE);w.writeframes((track.astype(np.int16)+128).astype(np.uint8).tobytes())
playlist=np.concatenate(tracks);n=len(playlist);(OUT/'music.pcm').write_bytes(playlist.tobytes())
lines=['/* Generated by tools/build_audio.py */','#ifndef DREAMLATRO_AUDIO_BANK_H','#define DREAMLATRO_AUDIO_BANK_H',f'#define AUDIO_RATE {RATE}',f'#define MUSIC_BYTES {n}',f'#define SFX_BYTES {len(blob)}','typedef enum {']
lines += ['    SFX_'+name+',' for name,_,_ in meta]+['    SFX_COUNT','} SoundEffect;','static const unsigned audio_regions[SFX_COUNT][2] = {']
lines += [f'    {{{offset},{length}}},' for _,offset,length in meta]+['};','#endif']
(ROOT/'src/generated/audio_bank.h').write_text('\n'.join(lines)+'\n')
print(f'{len(meta)} SFX, {len(blob)} bytes; three-track original playlist, {n/RATE:.2f} seconds, {n} bytes')
