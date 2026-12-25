#!/usr/bin/env python3
"""'impossible' verdicts of ./rack8 solve solo against full enumeration, with thick pipes, the rack rule and minimum straights.
Pass condition, fixed before running: no pipe called impossible has a legal path. Enumeration (enumerate.cpp) goes cell by cell and shares no code with the solver."""
import os,random,subprocess,sys,time
from itertools import product
from multiprocessing import Pool
import check2
D=check2.DIR; CAP=20_000_000; N=int(sys.argv[1]); MODE=sys.argv[2] # thin: small grids, size 1 only; mixed: larger grids, sizes 1 and 2; thick: size 2 only, few boxes; straights are always 2 or 3 times the size, as in the shipped problems; stops starting new problems after 35 s
def make(k):
    r=random.Random(f'proof2-{MODE}-{k}'); g=(r.randint(6,8),r.randint(5,6),5) if MODE=='thin' else (r.randint(9,12),r.randint(7,9),r.randint(7,8)) if MODE=='thick' else (r.randint(10,13),r.randint(8,10),r.randint(6,7)); K=r.choice((2,3,4)); f=f'new/proof/{MODE}{k}.txt'
    rack=(1,2,3,g[0]-2,r.randint(3,5),4); used=set(); box=[]
    for _ in range(r.randint(1,4 if MODE=='thick' else 9)):
        a=[r.randrange(q) for q in g]; b=[min(g[i]-1,a[i]+r.randint(0,2)) for i in range(3)]; box.append((*a,*b)); used|=set(product(*(range(a[i],b[i]+1) for i in range(3))))
    P=[]; tries=0
    while len(P)<(2 if MODE=='thick' else 3) and tries<400:
        tries+=1; w=1 if MODE=='thin' else 2 if MODE=='thick' or r.random()<.8 else 1; L=r.choice((2,3))*w; e=[]; new=set()
        for _ in range(2):
            c=tuple(r.randint(0,q-w) for q in g); d=r.randrange(6); b=check2.body(c,w)
            if b&(used|new): break
            m=tuple(x+y for x,y in zip(c,D[d]))
            if not all(0<=m[i]<=g[i]-w for i in range(3)) or check2.body(m,w)&(used-set()): break
            new|=b; e+=[*c,d]
        else: used|=new; P.append((w,L,*e))
    open(f,'w').write('\n'.join(['grid %d %d %d'%g,f'minrun {K}']+['box '+' '.join(map(str,b)) for b in box]+['rack '+' '.join(map(str,rack))]+[f'pipe {i} '+' '.join(map(str,p)) for i,p in enumerate(P)])+'\n'); return f
def exists(f,i,cap): return {'1':True,'0':False,'-1':None}[subprocess.run(['./enumerate',f,str(i),str(cap)],capture_output=True,text=True).stdout.strip()]
os.makedirs("new/proof",exist_ok=True); T0=time.time()
def one(k):
    if time.time()-T0>35: return []
    f=make(k);
    g,K,box,rack,pipe=check2.read(f)
    try: out=subprocess.run(['./rack8','solve','solo','1','1',f,'x'],capture_output=True,text=True,timeout=20).stdout.split('\n')
    except subprocess.TimeoutExpired: return [(k,0,0,'timeout',None)]
    imp={int(l.split()[2]) for l in out if l.startswith('impossible')}; unk={int(l.split()[2]) for l in out if l.startswith('unknown')}; R=[]
    for i,p in pipe.items(): R.append((k,i,p['w'],'imp' if i in imp else 'unk' if i in unk else 'ok',exists(f,i,CAP if i in imp else 300_000)))
    return R
if __name__=='__main__':
    T=time.time(); from collections import Counter
    with Pool(20) as p: R=[x for r in p.imap_unordered(one,range(N)) for x in r]
    print('seconds',round(time.time()-T)); C=Counter((w,v,t) for _,_,w,v,t in R)
    for k in sorted(C,key=str): print('size',k[0],'solver',k[1],'enumeration finds a path:',{None:'gave up'}.get(k[2],k[2]),C[k])
    print('problems',len({r[0] for r in R}),'of',N)
    print('WRONG impossible:',[r[:2] for r in R if r[3]=='imp' and r[4]]); print('solver ok but none exists:',[r[:2] for r in R if r[3]=='ok' and r[4] is False][:20])
