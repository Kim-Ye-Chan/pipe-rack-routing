#!/usr/bin/env python3
"""python3 analyze_abl.py results/ablation.csv : all main tables. Plant = unit of the sign test, seeds averaged."""
import csv,sys,collections
from math import comb
R={};
for r in csv.reader(open(sys.argv[1])):
    if len(r)>8: R[r[0],r[1],int(r[2])]=dict(ok=int(r[3]),n=int(r[4]),s=int(r[5]),len=int(r[6]),t=float(r[7]))
I={l.split()[0] for l in open('../bench/impossible_packing.txt')}; R={k:v for k,v in R.items() if k[0] not in I} # proved impossible, see bench/packbound.py
M=['hybrid','nopen','loose','repack','near','rand'];M=[m for m in M if any(k[1]==m for k in R)]
grp=lambda p:p.split('-')[0]; plant=lambda p:'-'.join(p.split('-')[:2]) if grp(p)[:3]!='mix' else 'mix-'+p.split('-')[1]
P=sorted({k[0] for k in R}); full=[(p,s) for p in P for s in(1,2,3) if all((p,m,s) in R for m in M)]
print('rows',len(R),'problem-seed pairs with every method',len(full))
def sign(a,b): n=a+b; return 1. if n==0 else min(1.,2*sum(comb(n,i) for i in range(min(a,b)+1))/2**n)
for T in(25,120):
    S=lambda p,m,s:R[p,m,s]['s'] and R[p,m,s]['t']<=T
    print(f'\n== solved within {T} s'); G=sorted({(grp(p),p.split('-')[-1]) for p,_ in full})
    print('group load runs',*M)
    for g in G+[None]:
        Q=[(p,s) for p,s in full if g is None or (grp(p),p.split('-')[-1])==g]; print(*(g or('all','')),len(Q),*[sum(S(p,m,s) for p,s in Q) for m in M])
    res=[]
    for m in M[1:]:
        d=collections.Counter()
        for p,s in full: d[plant(p)]+=S(p,'hybrid',s)-S(p,m,s)
        a=sum(v>0 for v in d.values());b=sum(v<0 for v in d.values()); res.append((sign(a,b),m,a,b,len(d)-a-b))
    res.sort();h=0
    for i,(p,m,a,b,t) in enumerate(res): h=max(h,min(1,p*(len(res)-i))); print(f'hybrid vs {m}: plants better {a} worse {b} tie {t} p={p:.2g} Holm={h:.2g}')
print('\n== length ratio hybrid / other where both solved (120 s, no refinement)')
for m in M[1:]:
    Q=[(p,s) for p,s in full if R[p,'hybrid',s]['s'] and R[p,m,s]['s']]
    if Q:print(m,len(Q),'%.3f'%(sum(R[p,'hybrid',s]['len'] for p,s in Q)/sum(R[p,m,s]['len'] for p,s in Q)))
print('\n== correct pipes, all runs'); print(*[f"{m} {sum(R[p,m,s]['ok'] for p,s in full)}/{sum(R[p,m,s]['n'] for p,s in full)}" for m in M])
print('\nproblems no method ever solved:',[p for p in P if not any(R[k]['s'] for k in R if k[0]==p)])
