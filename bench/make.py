#!/usr/bin/env python3
"""Builds every benchmark problem from fixed seeds. python3 make.py  (needs ./gen, see README)
planted: racks filled completely by a hidden solution, then pipes dropped at random to 100/90/80 % of it, so every problem is solvable
random : nozzle pairs and sizes drawn at random up to a rack load; solvability unknown
mix    : random, load 80, share of thick pipes 0, 15 or 50 % (the random group uses 30 %)
narrow : random, racks closer together and straights of twice the size, thick pipes have little room to leave the rack"""
import os,random,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
from itertools import product
import check
def plant(seed,wide):
    r=random.Random(f'plant-{seed}'); z1,z2=(8,19) if wide else (5,12); L=[f'grid 48 40 {28 if wide else 18}','minrun 10']
    L+=[f'box {x} {y} 0 {x} {y} {z2+1}' for x in range(6,46,9) for y in(16,23)]; eq=[]
    for side,i in product((0,1),range(7)):
        w,l,h=r.randint(4,5),r.randint(3,5),r.randint(4,10); x=1+i*6+r.randint(0,1); y=r.randint(29,33) if side else r.randint(4,8)
        eq.append((x,y,0,x+w-1,min(39,y+l-1),h-1))
    return L+['box '+' '.join(map(str,b)) for b in eq]+[f'rack 2 17 {z} 45 22 {z+1}' for z in(z1,z2)],eq
def rnd(name,seed,load,share,wide=True):
    env,eq=plant(seed,wide); r=random.Random(name); used=set(); solid={c for b in eq for c in product(*(range(b[k],b[k+3]+1) for k in range(3)))}; out=[]; area=0
    def nozzle(w):
        while True:
            b=r.choice(eq); side=b[1]>20; x=r.randint(b[0],b[3]-w+1); z=r.randint(0,b[5]-w+1); y=b[1]-w if side else b[4]+1
            body=set(product(range(x,x+w),range(y,y+w),range(z,z+w)))
            if not body&used and not body&solid: used.update(body); return x,y,z,3 if side else 2
    while True:
        w=2 if r.random()<share else 1
        if area+w*(10+w)>528*load/100: break
        area+=w*(10+w); out.append(f'pipe {len(out)} {w} {(3 if wide else 2)*w} '+' '.join(map(str,nozzle(w)+nozzle(w))))
    open(f'instances/{name}.txt','w').write('\n'.join(env+out)+'\n')
def planted(seed):
    f,g=f'instances/full{seed}.tmp',f'witness/full{seed}.tmp'
    try: subprocess.run(['./gen','gen',str(seed),f,g],env=dict(os.environ,WIDE='1'),timeout=300,capture_output=True)
    except subprocess.TimeoutExpired: pass
    if not os.path.exists(f) or not os.path.exists(g): return seed,False
    L=open(f).read().split('\n'); env=[l for l in L if l and l[:4]!='pipe']; P=[l.split() for l in L if l[:4]=='pipe']; W=[l.split() for l in open(g) if l.strip()]
    full=sum(int(p[2])*(10+int(p[2])) for p in P); o=list(range(len(P))); random.Random(f'drop-{seed}').shuffle(o)
    for load in(100,90,80):
        keep=list(o)
        while sum(int(P[i][2])*(10+int(P[i][2])) for i in keep)>full*load/100: keep.pop()
        n=f'planted-{seed}-{load}'; keep.sort(); w={int(a[1]):a[2:] for a in W}
        open(f'instances/{n}.txt','w').write('\n'.join(env+[' '.join(['pipe',str(k)]+P[i][2:]) for k,i in enumerate(keep)])+'\n')
        open(f'witness/{n}.txt','w').write('\n'.join(' '.join(['path',str(k)]+w[i]) for k,i in enumerate(keep))+'\n')
        assert check.check(f'instances/{n}.txt',f'witness/{n}.txt')['solved'],n
    os.remove(f); os.remove(g); return seed,True
if __name__=='__main__':
    for s in range(500,524):
        for load in(60,70,80,90): rnd(f'random-{s}-{load}',s,load,.3)
    for s in range(524,536):
        for m in(0,15,50): rnd(f'mix{m}-{s}-80',s,80,m/100)
        for load in(70,80): rnd(f'narrow-{s}-{load}',s,load,.3,False)
    n=0; seed=600; made=[]
    while n<24 and seed<680:
        with ThreadPoolExecutor(12) as p: R=list(p.map(planted,range(seed,seed+12)))
        n+=sum(k for _,k in R); made+=[s for s,k in R if k]; print('planted seeds',seed,'to',seed+11,'made',[s for s,k in R if k],flush=True); seed+=12
    for s in made[24:]: # exactly 24 plants, lowest seeds first
        for load in(100,90,80): os.remove(f'instances/planted-{s}-{load}.txt'); os.remove(f'witness/planted-{s}-{load}.txt')
