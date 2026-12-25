#!/usr/bin/env python3
"""Larger random problems: python3 large.py [OUTDIR]. long2 = racks twice as long, two tiers; long3 = the same with a third tier."""
import os,random,sys
from itertools import product
def make(out,kind,seed,load):
    tiers=(8,19) if kind=='long2' else (8,19,30); X=92; top=tiers[-1]; r=random.Random(f'plant-{kind}-{seed}')
    L=[f'grid {X} 40 {top+9}','minrun 10']+[f'box {x} {y} 0 {x} {y} {top+1}' for x in range(6,X-2,9) for y in(16,23)]; eq=[]
    for side,i in product((0,1),range(14)):
        w,l,h=r.randint(4,5),r.randint(3,5),r.randint(4,10) if kind=='long2' else r.randint(6,16); x=1+i*6+r.randint(0,1); y=r.randint(29,33) if side else r.randint(4,8)
        eq.append((x,y,0,x+w-1,min(39,y+l-1),h-1))
    L+=['box '+' '.join(map(str,b)) for b in eq]+[f'rack 2 17 {z} 89 22 {z+1}' for z in tiers]
    name=f'{kind}-{seed}-{load}'; r=random.Random(name); used=set(); solid={c for b in eq for c in product(*(range(b[k],b[k+3]+1) for k in range(3)))}; out_=[]; area=0; cap=88*6*len(tiers)
    def nozzle(w):
        while True:
            b=r.choice(eq); side=b[1]>20; x=r.randint(b[0],b[3]-w+1); z=r.randint(0,b[5]-w+1); y=b[1]-w if side else b[4]+1; body=set(product(range(x,x+w),range(y,y+w),range(z,z+w)))
            if not body&used and not body&solid: used.update(body); return x,y,z,3 if side else 2
    while True:
        w=2 if r.random()<.3 else 1
        if area+w*(10+w)>cap*load/100: break
        area+=w*(10+w); out_.append(f'pipe {len(out_)} {w} {3*w} '+' '.join(map(str,nozzle(w)+nozzle(w))))
    open(f'{out}/{name}.txt','w').write('\n'.join(L+out_)+'\n')
if __name__=='__main__': # the shipped set: 16 plants, long2 at 70/80/90 %, long3 at 60/70/80 %
    out=sys.argv[1] if len(sys.argv)>1 else 'large'; os.makedirs(out,exist_ok=True)
    for i in range(700,716):
        for l in(70,80,90): make(out,'long2',i,l)
        for l in(60,70,80): make(out,'long3',i,l)
