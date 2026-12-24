# tone stack formula vs a direct nodal solution of the same parts
import numpy as np,subprocess
open('/tmp/ts.cpp','w').write('''#include "/home/claude/teal/plug/dsp/Amp.h"
#include <cstdio>
int main(){ double b[4],a[4]; const ToneStack::Parts*P[]={&kFender,&kMarshall,&kModern,&kVox}; for(auto p:P) for(double l:{.1,.7}) for(double m:{.2,.8}) for(double t:{.3,.9}){ ToneStack::analog(*p,l,m,t,b,a); printf("%g %g %g %g %g %g %g %g %g %g",p->R1,p->R2,p->R3,p->R4,p->C1,p->C2,p->C3,l,m,t); for(int i=0;i<4;i++) printf(" %.12g",b[i]); for(int i=0;i<4;i++) printf(" %.12g",a[i]); puts(""); } }''')
subprocess.run('g++ -O1 -std=c++17 -o /tmp/ts /tmp/ts.cpp',shell=True,check=True); w=0
for L in subprocess.run('/tmp/ts',capture_output=True,text=True).stdout.splitlines():
    R1,R2,R3,R4,C1,C2,C3,l,m,t,*c=map(float,L.split())
    for f in (60,300,1000,4000):
        s=2j*np.pi*f; H=sum(c[i]*s**i for i in range(4))/sum(c[4+i]*s**i for i in range(4))
        # nodes: 0 top of treble(C1) 1 wiper=out 2 bottom of treble=top of bass ; C2 from R4 node(3) to 2, C3 from 3 to mid wiper(4); bass R2*l between 2 and 5(top of mid); mid pot 5-4-(gnd)
        Y=np.zeros((6,6),complex); I=np.zeros(6,complex)
        def st(a,b,y):
            if a>=0:Y[a,a]+=y
            if b>=0:Y[b,b]+=y
            if a>=0 and b>=0:Y[a,b]-=y;Y[b,a]-=y
        Y[0,0]+=s*C1; I[0]+=s*C1; st(0,1,1/(R1*(1-t))); st(1,2,1/(R1*t)); Y[3,3]+=1/R4; I[3]+=1/R4; st(3,2,s*C2); st(3,4,s*C3); st(2,5,1/(R2*l)); st(5,4,1/(R3*(1-m))); st(4,-1,1/(R3*m))
        w=max(w,abs(20*np.log10(abs(np.linalg.solve(Y,I)[1])/abs(H))))
print('worst difference dB',w)
