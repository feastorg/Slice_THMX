"""Cold-junction gradient of the board: each pair's sensor against its four terminal pins.

A steady 2-D heat balance on 0.25 mm cells. Conduction: copper from the board's filled zones and pads
(35 um a layer) plus 1.6 mm FR4. Loss: h on both faces to still air. Tracks and parts' bodies are left out.
usage: uv run --with numpy --with scipy --with shapely python3 cold_junction.py [board.kicad_pcb]
"""
import math, re, sys
from pathlib import Path as File
import numpy as np, shapely
from scipy.sparse import coo_matrix
from scipy.sparse.linalg import spsolve
L, B = 57.574466, 181.003932  # the board's left and bottom edge on KiCad's page
def blk(s,i):
    d=0;j=i;q=False
    while True:
        c=s[j]
        if q:
            if c=='\\': j+=1
            elif c=='"': q=False
        elif c=='"': q=True
        elif c=='(': d+=1
        elif c==')':
            d-=1
            if d==0: return s[i:j+1]
        j+=1
def fps(s):
    o={}
    for m in re.finditer(r'\n\t\(footprint "',s):
        b=blk(s,m.start()+2); o[re.search(r'"Reference" "([^"]*)"',b).group(1)]=b
    return o
def pads(b):
    a=re.search(r'\n\t\t\(at ([\d.-]+) ([\d.-]+)(?: ([\d.-]+))?\)',b); x,y,t=float(a[1]),float(a[2]),math.radians(float(a[3] or 0)); o=[]
    for m in re.finditer(r'\n\t\t\(pad "([^"]*)" (\S+) (\S+)',b):
        p=blk(b,m.start()+3); q=re.search(r'\(at ([\d.-]+) ([\d.-]+)(?: ([\d.-]+))?\)',p); px,py=float(q[1]),float(q[2]); sz=re.search(r'\(size ([\d.]+) ([\d.]+)\)',p); n=re.search(r'\(net "([^"]*)"',p)
        X=x+px*math.cos(t)+py*math.sin(t); Y=y-px*math.sin(t)+py*math.cos(t)
        o.append(dict(n=m[1],kind=m[2],x=X-L,y=B-Y,w=float(sz[1]),h=float(sz[2]),rot=float(q[3] or 0),net=n[1] if n else '',layers=re.search(r'\(layers ([^)]*)\)',p)[1]))
    return o
s=open(sys.argv[1] if len(sys.argv)>1 else File(__file__).parents[1]/'BREAD_Slice.kicad_pcb').read(); d=0.25; NX,NY=400,580; f=fps(s)
KC,KF,TC=390.,0.3,35e-6; g=np.full((NX,NY),KF*1.6e-3); xs=(np.arange(NX)+.5)*d; ys=(np.arange(NY)+.5)*d; P=np.array([(x,y) for x in xs for y in ys])
for m in re.finditer(r'\n\t\(zone\n',s):
    b=blk(s,m.start()+2)
    for q in re.finditer(r'\n\t\t\(filled_polygon',b):
        t=blk(b,q.start()+3); pts=[(float(x)-L,B-float(y)) for x,y in re.findall(r'\(xy ([\d.]+) ([\d.]+)\)',t)]; g+=shapely.contains_xy(shapely.Polygon(pts).buffer(0),P[:,0],P[:,1]).reshape(NX,NY)*KC*TC
cu=np.zeros((NX,NY)); XX,YY=np.meshgrid(xs,ys,indexing='ij')
for b in f.values():
    for z in pads(b):
        if '.Cu' in z['layers']:
            a=math.radians(z['rot']); u=(XX-z['x'])*math.cos(a)+(YY-z['y'])*math.sin(a); v=-(XX-z['x'])*math.sin(a)+(YY-z['y'])*math.cos(a)
            cu+=((abs(u)<=z['w']/2)&(abs(v)<=z['h']/2))*(4 if '*.Cu' in z['layers'] else 1)
g+=cu*KC*TC
def run(h,src,wire,name):
    N=NX*NY; R=[];C=[];V=[];rhs=np.zeros(N); D=np.full(N,2*h*(d*1e-3)**2); ix=lambda i,j:i*NY+j
    a,b=g[:-1],g[1:]; w=2*a*b/(a+b); i,j=np.meshgrid(np.arange(NX-1),np.arange(NY),indexing='ij'); p,q=ix(i,j).ravel(),ix(i+1,j).ravel(); w=w.ravel()
    a2,b2=g[:,:-1],g[:,1:]; w2=(2*a2*b2/(a2+b2)).ravel(); i,j=np.meshgrid(np.arange(NX),np.arange(NY-1),indexing='ij'); p2,q2=ix(i,j).ravel(),ix(i,j+1).ravel()
    p=np.r_[p,p2];q=np.r_[q,q2];w=np.r_[w,w2]
    for (x,y,r),W in src:
        k=[ix(i,j) for i in range(int((x-r)/d),int((x+r)/d)) for j in range(max(0,int((y-r)/d)),int((y+r)/d))]; rhs[k]+=W/len(k)
    for (x,y),G,T in wire: k=[ix(int(x/d)+a,int(y/d)+b) for a in(-1,0,1) for b in(-1,0,1)]; D[k]+=G/9; rhs[k]+=G*T/9
    np.add.at(D,p,w); np.add.at(D,q,w); A=coo_matrix((np.r_[-w,-w,D],(np.r_[p,q,np.arange(N)],np.r_[q,p,np.arange(N)])),shape=(N,N)).tocsr(); T=spsolve(A,rhs).reshape(NX,NY); at=lambda x,y:T[int(x/d),int(y/d)]
    print('==',name,'board max +%.1f K'%T.max())
    for k in range(1,7):
        q={z['n']:z for z in pads(f['Q%d'%k])}; tq=np.mean([at(z['x'],z['y']) for z in q.values()]); a,b=[(3,9),(4,10),(5,11),(6,12),(7,13),(8,14)][k-1]
        tp=[at(z['x'],z['y']) for j in(a,b) for z in pads(f['J%d'%j])]; print('Q%d +%.2f K; pins minus sensor'%(k,tq),' '.join('%+.3f'%(t-tq) for t in tp),'| channel means %+.3f %+.3f'%((tp[0]+tp[1])/2-tq,(tp[2]+tp[3])/2-tq))
# worst-case dissipation: LDO (12.6-4.84) V x 25 mA, LTC2983 5 V x 20 mA, buck 0.15 W, Nano 0.25 W, LED 0.1 W
S=[((16.9,59.2,1.5),.194),((38.2,80.6,3.5),.10),((9,17,5),.15),((27.6,24,8),.25),((50.5,1.5,1.5),.1),((38,58.7,3),.01)]
run(5,S,[],'h=5 W/m2K each side'); run(10,S,[],'h=10')
pin=[(z['x'],z['y'],j) for j in range(3,15) for z in pads(f['J%d'%j])]
# a 24 AWG insulated K wire in air: sqrt(h P k A), h=15, k=25 W/mK
G=math.sqrt(15*math.pi*0.9e-3*25*0.205e-6); print('wire end conductance %.2e W/K'%G)
run(5,S,[((x,y),G,10.0) for x,y,j in pin if j<=8],'h=5, wires of TC 1,3,5,7,9,11 leave through air 10 K hotter')
