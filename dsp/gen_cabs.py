#!/usr/bin/env python3
"""Packs the Darwin's Cat impulse responses (CC BY 4.0) into dsp/Cabs.h: 48 kHz mono, first 2048 samples with a
short fade, 16-bit with a scale each, leveled to equal loudness. Usage: gen_cabs.py <guitar dir> <bass dir>"""
import sys,glob,os,re,wave,numpy as np
def rd(f):
    w=wave.open(f); n=w.getnframes(); assert w.getnchannels()==1 and w.getsampwidth()==3 and w.getframerate()==48000,f
    b=np.frombuffer(w.readframes(n),np.uint8).reshape(-1,3).astype(np.int32); return ((b[:,0]|b[:,1]<<8|b[:,2]<<16)<<8>>8)/2**23
N=2048; F=np.fft.rfftfreq(8192,1/48000)
# pink-ish guitar weighting so level matching follows what is heard
W=np.where((F>80)&(F<6000),1/np.sqrt(np.maximum(F,80)),0); W/=np.sqrt((W**2).sum())
out=[];tail=[]
order={'typical':0,'top-12':1,'rock':2,'blues':3,'punk':4,'metal':5,'modern':6}; cat={'typical':'Standard','top-12':'Top 12','rock':'Rock','blues':'Blues','punk':'Punk','metal':'Metal','modern':'Modern'}
for kind,d in(('g',sys.argv[1]),('b',sys.argv[2])):
    fs=[(order.get(os.path.basename(f).split('-')[0],order[f.split('/')[-3]]),os.path.basename(f)[:-4],f) for f in glob.glob(d+'/**/48k/*.wav',recursive=True)]; key=lambda t:(t[0],t[1])
    for o,b,f in sorted(fs,key=key):
        size=re.search(r'\d+x\d+',b)[0]; pre=b.split('-')[0]; c=cat[pre if pre in cat else f.split('/')[-3]]
        nm=b.split(size,1)[1].strip('-').replace('-',' ').title().replace('Diy','DIY')
        if c=='Standard': nm=nm.replace('Vertical','Tall'); 
        x=rd(f); e=np.cumsum(x**2); tail.append(10*np.log10(1-e[N-1]/e[-1]+1e-12)); x=x[:N].copy(); x[-256:]*=np.cos(np.linspace(0,np.pi/2,256))**2
        g=1/np.sqrt((np.abs(np.fft.rfft(x,8192))**2*W**2).sum()); x*=g; s=np.abs(x).max(); out.append((f'{size} {nm}',('Bass ' if kind=='b' else '')+c,s/32767,np.round(x/s*32767).astype(int)))
with open(os.path.dirname(os.path.abspath(__file__))+'/Cabs.h','w') as f:
    f.write("// Impulse responses by Darwin's Cat, darwinscat.com, CC BY 4.0. Shortened to 43 ms and leveled by gen_cabs.py.\n#pragma once\n#include <cstdint>\nenum{kNumCabs=%d,kCabLen=%d,kUserCab=kNumCabs};\nstruct CabInfo{const char*name,*group;float scale;};\nstatic const CabInfo kCabs[kNumCabs]={\n"%(len(out),N)+',\n'.join('{"%s","%s",%.8ef}'%o[:3] for o in out)+'};\n')
    f.write('extern const int16_t kCabData[kNumCabs][kCabLen];\n#ifdef TEAL_CAB_DATA\nextern const int16_t kCabData[kNumCabs][kCabLen]={\n'+',\n'.join('{'+','.join(map(str,o[3]))+'}' for o in out)+'};\n#endif\n')
print(len(out),'energy past cut, worst dB',max(tail)); print([o[0]+'|'+o[1] for o in out])
