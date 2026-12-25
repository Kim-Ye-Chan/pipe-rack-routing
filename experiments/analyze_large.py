#!/usr/bin/env python3
"""python3 analyze_large.py results/larger.csv : larger set, test rule fixed before the run. Plant = kind-seed, sign test on runs solved."""
import csv,sys,collections
from math import comb
R={}
for r in csv.reader(open(sys.argv[1])):
    if len(r)>8:
        k=(r[0],r[1],int(r[2])); assert k not in R,k
        R[k]=dict(ok=int(r[3]),n=int(r[4]),s=int(r[5]),len=int(r[6]),t=float(r[7]))
M=['repack','hybrid','edge','negotiate','cbs','pbs','lns']
P=sorted({k[0] for k in R}); full=[(p,s) for p in P for s in(1,2) if all((p,m,s) in R for m in M)]
plant=lambda p:p.rsplit('-',1)[0]
print('rows',len(R),'problems',len(P),'runs per method',len(full),'plants',len({plant(p) for p in P}))
def sign(a,b): n=a+b; return 1. if n==0 else min(1.,2*sum(comb(n,i) for i in range(min(a,b)+1))/2**n)
def test(val):
    res=[]
    for m in M[1:]:
        d=collections.Counter()
        for p,s in full: d[plant(p)]+=val(p,'repack',s)-val(p,m,s)
        a=sum(v>1e-12 for v in d.values());b=sum(v<-1e-12 for v in d.values()); res.append((sign(a,b),m,a,b,len(d)-a-b))
    res.sort();h=0
    for i,(p,m,a,b,t) in enumerate(res): h=max(h,min(1,p*(len(res)-i))); print(f'repack vs {m}: plants better {a} worse {b} tie {t} p={p:.2g} Holm={h:.2g}')
for T in(100,300):
    S=lambda p,m,s:int(R[p,m,s]['s'] and R[p,m,s]['t']<=T)
    print(f'\n== solved within {T} s'); print('group load runs',*M)
    G=sorted({(p.split('-')[0],p.split('-')[-1]) for p in P})
    for g in G+[None]:
        Q=[(p,s) for p,s in full if g is None or (p.split('-')[0],p.split('-')[-1])==g]; print(*(g or('all','')),len(Q),*[sum(S(p,m,s) for p,s in Q) for m in M])
    test(S)
print('\n== share of correct pipes (300 s)')
print(*[f"{m} {sum(R[p,m,s]['ok'] for p,s in full)/sum(R[p,m,s]['n'] for p,s in full):.3f}" for m in M]); print('runs with zero correct pipes',*[f"{m} {sum(R[p,m,s]['ok']==0 for p,s in full)}" for m in M])
test(lambda p,m,s:R[p,m,s]['ok']/R[p,m,s]['n'])
print('\n== any seed solved',*[f"{m} {sum(any(R[p,m,s]['s'] for s in(1,2) if (p,m,s) in R) for p in P)}" for m in M])
print('\n== length ratio repack / other, both solved')
for m in M[1:]:
    Q=[(p,s) for p,s in full if R[p,'repack',s]['s'] and R[p,m,s]['s']]
    if Q: print(m,len(Q),'%.3f'%(sum(R[p,'repack',s]['len'] for p,s in Q)/sum(R[p,m,s]['len'] for p,s in Q)))
print('\nno method ever solved:',[p for p in P if not any(R[k]['s'] for k in R if k[0]==p)])
