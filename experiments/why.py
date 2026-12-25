#!/usr/bin/env python3
"""Exploratory: which problem properties go with success (python3 why.py). Uses results/main.csv and results/main_paths.tar.xz (unpack it first)."""
import csv,collections,glob,os
from multiprocessing import Pool
import check2
M='hybrid edge negotiate cbs pbs lns order'.split()
R={(r[0],r[1],int(r[2])):(int(r[5]),float(r[7])) for r in csv.reader(open('results/main.csv'))}
I={l.split()[0] for l in open('../bench/impossible_packing.txt')};R={k:v for k,v in R.items() if k[0] not in I}
P=sorted({k[0] for k in R})
def feat(p):
    g=lambda c:1; q=[l.split() for l in open(f'../bench/instances/{p}.txt') if l[:4]=='pipe']
    A=[(int(a[2])*(10+int(a[2])),int(a[2])) for a in q]; tot=sum(a for a,_ in A)
    span=sum(max(0,abs(int(a[4])-int(a[8]))-10)*int(a[2]) for a in q)/528 # extra rack length forced by x distance
    same=sum(a[7]==a[11] for a in q)/len(q) # both ends on the same side of the rack
    return dict(load=tot/528,thick=sum(a for a,w in A if w==2)/tot,pipes=len(q),span=span,true=tot/528+span,same=same)
F={p:feat(p) for p in P}
def rank(v):
    o=sorted(range(len(v)),key=lambda i:v[i]);r=[0]*len(v);i=0
    while i<len(o):
        j=i
        while j<len(o) and v[o[j]]==v[o[i]]:j+=1
        for k in range(i,j):r[o[k]]=(i+j-1)/2
        i=j
    return r
def rho(a,b):
    a,b=rank(a),rank(b);m=sum(a)/len(a);n=sum(b)/len(b);x=sum((i-m)*(j-n) for i,j in zip(a,b));y=(sum((i-m)**2 for i in a)*sum((j-n)**2 for j in b))**.5;return x/y if y else 0
print('Spearman correlation of solve rate (3 seeds, 120 s) with problem properties, 200 problems');K=list(F[P[0]]);print('method',*K)
for m in M: s=[sum(R[p,m,i][0] for i in(1,2,3)) for p in P];print(m,*['%.2f'%rho([F[p][k] for p in P],s) for k in K])
print('\nsolve rate at 120 s by load + forced extra length ("true load")')
for lo,hi in((0,.8),(.8,.9),(.9,1),(1,1.1),(1.1,1.2),(1.2,9)):
    Q=[p for p in P if lo<=F[p]['true']<hi]
    if Q:print(f'{lo}-{hi}',len(Q),*['%s %.2f'%(m,sum(R[p,m,i][0] for p in Q for i in(1,2,3))/3/len(Q)) for m in M])
def bad(a):
    p,m,i=a;r=check2.check(f'../bench/instances/{p}.txt',f'results/main_paths/{p}_{m}_{i}.out');w=[int(l.split()[2]) for l in open(f'../bench/instances/{p}.txt') if l[:4]=='pipe'];e=[w[k] for k in r['errors']];return m,sum(x==2 for x in e),len(e),sum(x==2 for x in w),len(w)
with Pool(12) as z:B=z.map(bad,[k for k in R if not R[k][0]],20)
print('\nunsolved runs: failed pipes, thick among failed, thick among all pipes')
for m in M:
    b=[x for x in B if x[0]==m];print(m,'runs',len(b),'failed',sum(x[2] for x in b),'one pipe only',sum(x[2]==1 for x in b),'thick %.2f of %.2f'%(sum(x[1] for x in b)/max(1,sum(x[2] for x in b)),sum(x[3] for x in b)/max(1,sum(x[4] for x in b))))
print('\ntime to solve, median over solved runs');print(*['%s %.1f'%(m,sorted(R[k][1] for k in R if k[1]==m and R[k][0])[sum(1 for k in R if k[1]==m and R[k][0])//2]) for m in M])
print('\nplants where hybrid solves fewer runs than edge (120 s):');d=collections.Counter()
for p in P: d[p]+=sum(R[p,'hybrid',i][0]-R[p,'edge',i][0] for i in(1,2,3))
print([(p,v) for p,v in d.items() if v<0]);print('never solved by hybrid:',[p for p in P if not any(R[p,'hybrid',i][0] for i in(1,2,3))])
print('unsolved by hybrid, solved by',{m:sorted({p for p in P if not any(R[p,'hybrid',i][0] for i in(1,2,3)) and any(R[p,m,i][0] for i in(1,2,3))}) for m in M[1:]})
