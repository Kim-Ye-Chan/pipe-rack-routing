#!/usr/bin/env python3
"""Independent checker: python3 check2.py instance.txt paths.txt   (shares no code with rack8.cpp)"""
import sys
from itertools import product
DIR=[(1,0,0),(-1,0,0),(0,1,0),(0,-1,0),(0,0,1),(0,0,-1)]
def read(f):
    g=k=None;box=[];rack=[];pipe={}
    for l in open(f):
        a=l.split()
        if not a: continue
        v=list(map(int,a[1:]))
        if a[0]=='grid':g=v
        elif a[0]=='minrun':k=v[0]
        elif a[0]=='box':box.append(v)
        elif a[0]=='rack':rack.append(v)
        else:pipe[v[0]]=dict(w=v[1],L=v[2],s=tuple(v[3:6]),ds=DIR[v[6]],t=tuple(v[7:10]),dt=DIR[v[10]])
    return g,k,box,rack,pipe
def body(c,w): return {(c[0]+i,c[1]+j,c[2]+h) for i,j,h in product(range(w),repeat=3)}
def check(inst,paths):
    g,K,box,rack,pipe=read(inst); solid=set()
    for b in box: solid|=set(product(range(b[0],b[3]+1),range(b[1],b[4]+1),range(b[2],b[5]+1)))
    deck=set()
    for b in rack: deck|=set(product(range(b[0],b[3]+1),range(b[1],b[4]+1),[b[2]]))
    P={}
    for l in open(paths):
        a=l.split()
        if a: P[int(a[1])]=[tuple(map(int,q.split(','))) for q in a[2:]]
    err={i:set() for i in pipe}; owner={}; noz={}
    for i,p in pipe.items():
        for e in (p['s'],p['t']):
            for c in body(e,p['w']): noz[c]=i
    for i,p in pipe.items():
        r=P.get(i) or []; e=err[i]; w=p['w']
        if not r: e.add('missing'); continue
        if r[0]!=p['s'] or r[-1]!=p['t']: e.add('ends')
        mv=[tuple(b-a for a,b in zip(u,v)) for u,v in zip(r,r[1:])]
        if any(sum(map(abs,m))!=1 for m in mv): e.add('gap'); continue
        seg=[]
        for m in mv:
            if seg and seg[-1][0]==m: seg[-1][1]+=1
            else: seg.append([m,1])
        need=min(w,p['L'])
        if seg[0][0]!=p['ds'] or seg[0][1]<need: e.add('first segment')
        if seg[-1][0]!=tuple(-q for q in p['dt']) or seg[-1][1]<need: e.add('last segment')
        if any(s[1]<p['L'] for s in seg[1:-1]): e.add('short straight')
        if any(a[0]==tuple(-q for q in b[0]) for a,b in zip(seg,seg[1:])): e.add('reversal')
        rest=[all((c[0]+a,c[1]+b,c[2]) in deck for a in range(w) for b in range(w)) for c in r]
        run=top=0
        for j,m in enumerate(mv):
            run=(run+1 if j and mv[j-1]==m else 1) if m[0] and rest[j] and rest[j+1] else 0
            top=max(top,run)
        if top<K: e.add('rack rule')
        last={}
        for j,c in enumerate(r):
            for q in body(c,w):
                if not all(0<=q[a]<g[a] for a in range(3)): e.add('outside')
                if q in solid: e.add('box')
                if noz.get(q,i)!=i: e.add('covers nozzle')
                # overlap is unavoidable only within 2(w-1) steps
                if any(j-h>2*(w-1) for h in last.get(q,[])): e.add('self overlap')
                last.setdefault(q,[]).append(j)
        for q in last:
            if q in owner: e.add('overlap'); err[owner[q]].add('overlap')
            else: owner[q]=i
    bad={i:sorted(e) for i,e in err.items() if e}
    return dict(pipes=len(pipe),ok=len(pipe)-len(bad),solved=not bad,length=sum(max(0,len(r)-1) for r in P.values()),errors=bad)
if __name__=='__main__':
    r=check(sys.argv[1],sys.argv[2]); print(r); sys.exit(not r['solved'])
