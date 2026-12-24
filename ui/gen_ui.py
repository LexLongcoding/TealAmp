#!/usr/bin/env python3
"""Draws the static panel (assets/panel.png) and writes ui/Layout.h, so artwork and hit areas share one source.
   Colors: teal #04c4c7 and purple #a12db2 are the two main colors."""
import subprocess,pathlib,math,sys
ROOT=pathlib.Path(__file__).resolve().parent.parent
W,H=1280,960; TEAL,PUR,INK,PAPER,DEEP='#04c4c7','#a12db2','#241a4d','#ffffff','#3a2685'
o=[]; a=o.append; K=[]; B=[]
def R(x,y,w,h,f,r=0,e=''): a(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{f}" {e}/>')
def T(x,y,s,sz=12,f=PAPER,an='middle',ls=1,fam='Fira',e=''): a(f'<text x="{x}" y="{y}" font-size="{sz}" fill="{f}" text-anchor="{an}" letter-spacing="{ls}" font-family="{fam}" {e}>{s}</text>')
def knob(pid,x,y,r,label,c=PAPER):
    K.append((pid,x,y,r))
    for i in range(11):
        t=math.radians(-225+27*i); a(f'<line x1="{x+math.cos(t)*(r+5):.1f}" y1="{y+math.sin(t)*(r+5):.1f}" x2="{x+math.cos(t)*(r+(10 if r>20 else 8)):.1f}" y2="{y+math.sin(t)*(r+(10 if r>20 else 8)):.1f}" stroke="{c}" stroke-width="2" stroke-opacity=".8"/>')
    a(f'<circle cx="{x}" cy="{y+r*.12:.1f}" r="{r+1}" fill="#120a2c" fill-opacity=".45"/><circle cx="{x}" cy="{y}" r="{r}" fill="url(#kn)" stroke="#120a2c" stroke-width="1.5"/>')
    T(x,y+r+(25 if r>20 else 21),label,11.5 if r>20 else 10.5,c)
def btn(bid,x,y,w,h): B.append((bid,x,y,w,h))
a(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" font-weight="700">')
a(f'''<defs><pattern id="tx" width="6" height="6" patternUnits="userSpaceOnUse"><rect width="6" height="6" fill="{TEAL}"/><path d="M0 6L6 0M-1.5 1.5L1.5-1.5M4.5 7.5L7.5 4.5" stroke="#03b0b3" stroke-width="1.5"/><circle cx="1.5" cy="1.5" r=".8" fill="#4fd9db"/></pattern>
<pattern id="gr" width="8" height="8" patternUnits="userSpaceOnUse"><rect width="8" height="8" fill="#2b1f5c"/><path d="M0 2H8M0 6H8" stroke="#3a2b75" stroke-width="2"/><path d="M2 0V8M6 0V8" stroke="#211748" stroke-width="1.4"/></pattern>
<radialGradient id="kn" cx=".38" cy=".3" r=".8"><stop offset="0" stop-color="#5a4d86"/><stop offset=".55" stop-color="#2a2050"/><stop offset="1" stop-color="#150d30"/></radialGradient>
<linearGradient id="sh" x2="0" y2="1"><stop offset="0" stop-color="#000" stop-opacity=".45"/><stop offset="1" stop-color="#000" stop-opacity="0"/></linearGradient></defs>''')
R(0,0,W,H,'#0e0820')
def cabinet(x,y,w,h):
    R(x,y,w,h,'url(#tx)',20); R(x+3,y+3,w-6,h-6,'none',18,'stroke="#8feaeb" stroke-opacity=".7" stroke-width="2"')
    for cx,cy in((x,y),(x+w-44,y),(x,y+h-44),(x+w-44,y+h-44)): R(cx-3,cy-3,50,50,INK,14); a(f'<circle cx="{cx+22}" cy="{cy+22}" r="5" fill="#6a5b9c"/>')
# ------------------------------------------------ head
hx,hy,hw,hh=60,20,1160,352
for x in(200,960): R(x,hy+hh-4,120,22,INK,8)
cabinet(hx,hy,hw,hh); R(hx+44,hy+32,hw-88,hh-64,INK,8)
R(hx+50,hy+38,hw-100,116,'#08040f',5)
for d,c in((6,PUR),(3,PUR),(0,TEAL)): a(f'<text x="{hx+72+d}" y="{hy+134+d*.7}" font-size="112" font-family="Shrik" font-weight="400" fill="{c}">Teal</text>')
T(hx+372,hy+92,'FULL RANGE',19,'#d58be3','start',4); T(hx+372,hy+116,'GUITAR AMPLIFIER',12.5,PAPER,'start',3)
R(hx+606,hy+50,490,92,INK,8,f'stroke="{DEEP}" stroke-width="2"'); btn('PRESET',hx+660,hy+54,250,84); btn('PREV',hx+612,hy+54,46,84); btn('NEXT',hx+912,hy+54,46,84)
a(f'<path d="M{hx+642} {hy+82}l-18 14l18 14zM{hx+928} {hy+82}l18 14l-18 14z" fill="{TEAL}"/>')
for i,(b,l) in enumerate((('SAVE','SAVE'),('SETUP','SETUP'))): R(hx+972,hy+60+i*38,112,32,PUR if i==0 else DEEP,6); T(hx+1028,hy+81+i*38,l,13); btn(b,hx+972,hy+60+i*38,112,32)
py=hy+162
R(hx+50,py,232,150,INK,4); T(hx+64,py+23,'VOICE',12,TEAL,'start',3)
for i in range(6): btn(f'VOICE{i}',hx+64+(i%2)*106,py+34+(i//2)*37,99,31)
R(hx+290,py,562,150,PUR,4)
for i,(p,l) in enumerate((('Gain','GAIN'),('Bass','BASS'),('Mid','MIDDLE'),('Treble','TREBLE'),('Presence','PRESENCE'),('Depth','DEPTH'))): knob(p,hx+341+i*92,py+66,32 if i==0 else 28,l)
R(hx+860,py,hw-910,150,INK,4); knob('Gate',hx+914,py+66,28,'GATE'); knob('Master',hx+1004,py+66,32,'MASTER'); btn('POWER',hx+1052,py+36,54,90); T(hx+1080,py+123,'POWER',11.5)
# ------------------------------------------------ cab
cx,cy,cw,ch=30,390,1220,552
cabinet(cx,cy,cw,ch); R(cx+46,cy+44,cw-92,ch-88,'url(#gr)',6); R(cx+46,cy+44,cw-92,34,'url(#sh)')
def panel(x,y,w,h,t,c=TEAL,tc=None): R(x,y,w,h,INK,10,f'stroke="{c}" stroke-width="3"'); T(x+16,y+25,t,13,tc or c,'start',2.5)
Lx=cx+62; panel(Lx,cy+62,172,428,'PEDAL',PUR,'#d58be3')
btn('PEDALSW',Lx+13,cy+98,146,31)
for i in range(3): btn(f'PEDAL{i}',Lx+13+i*49.5,cy+135,47,31)
knob('Drive',Lx+86,cy+221,30,'DRIVE')
a(f'<line x1="{Lx+16}" x2="{Lx+156}" y1="{cy+300}" y2="{cy+300}" stroke="{DEEP}" stroke-width="2"/>'); T(Lx+16,cy+326,'LEVELS',13,'#d58be3','start',2.5)
knob('InTrim',Lx+48,cy+366,19,'INPUT'); knob('OutTrim',Lx+124,cy+366,19,'OUTPUT')
def slot(x,n,s):
    panel(x,cy+62,290,196,f'CAB {n}'); T(x+274,cy+87,'LOAD WAV',11.5,TEAL,'end'); btn(f'LOAD{n}',x+184,cy+66,100,30)
    R(x+14,cy+101,262,34,DEEP,6); btn(f'CAB{n}',x+14,cy+101,262,34)
    for i,(p,l) in enumerate((('LowCut','LOW CUT'),('HighCut','HIGH CUT'),('Dist','DISTANCE'),('Pan','PAN'))): knob(p+n,x+47+i*66,cy+183,18,l)
slot(cx+246,'A',0); slot(cx+cw-536,'B',0)
knob('Blend',cx+cw//2,cy+120,30,'BLEND'); T(cx+cw/2-46,cy+124,'A',14,TEAL); T(cx+cw/2+46,cy+124,'B',14,TEAL); btn('ALIGN',cx+cw//2-54,cy+204,108,30)
G=(cx+246,cy+272,cw-492,218); R(*G,'#170f35',10,f'stroke="{TEAL}" stroke-width="3"'); T(G[0]+16,G[1]+25,'CAB RESPONSE',12,TEAL,'start',2.5)
Rx=cx+cw-234; panel(Rx,cy+62,172,428,'EFFECTS',PUR,'#d58be3')
for i,(p,l) in enumerate((('Trem','TREM'),('Rate','RATE'),('Chorus','CHORUS'),('Repeats','REPEATS'),('Delay','DELAY'),('Time','TIME'),('Reverb','REVERB'),('Size','SIZE'))): knob(p,Rx+48+(i%2)*76,cy+126+(i//2)*95,19,l)
a('</svg>')
css=f"@font-face{{font-family:Fira;src:url(file://{ROOT}/assets/FiraSans-Bold.ttf)}}@font-face{{font-family:Shrik;src:url(file://{ROOT}/assets/Shrikhand-Regular.ttf)}}body{{margin:0}}"
h=ROOT/'assets/panel.html'; h.write_text(f'<!doctype html><meta charset=utf-8><style>{css}</style>'+''.join(o))
subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--window-size=1280,960','--force-device-scale-factor=1.5',f'--screenshot={ROOT}/assets/panel.png',f'file://{h}'],check=True,capture_output=True); h.unlink()
with open(ROOT/'ui/Layout.h','w') as f:
    f.write('// generated by ui/gen_ui.py\n#pragma once\n#include "../dsp/Params.h"\nstruct KnobPos{int id;float x,y,r;};\nstatic const KnobPos kKnobs[]={'+','.join('{p%s,%g,%g,%g}'%k for k in K)+'};\nenum{bNone=-1,'+','.join('b'+b[0] for b in B)+',bCount};\nstruct BtnPos{float x,y,w,h;};\nstatic const BtnPos kBtns[bCount]={'+','.join('{%g,%g,%g,%g}'%b[1:] for b in B)+'};\n')
    f.write('static const float kGraph[4]={%g,%g,%g,%g};\n'%G)
