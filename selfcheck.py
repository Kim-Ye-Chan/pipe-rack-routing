#!/usr/bin/env python3
"""Checks the package from scratch. Exit code 0 = everything passed."""
import csv,filecmp,glob,os,subprocess,sys,tempfile
from multiprocessing import Pool
H=os.path.dirname(os.path.abspath(__file__)); B=H+'/bench'; X=H+'/experiments'; sys.path.insert(0,B); import check
bad=0
def say(ok,text):
    global bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
def sol(a): return check.check(*a)['solved']
def solve(a):
    f,m,s=a; o=tempfile.mktemp(); subprocess.run([X+'/rack8','solve',m,'25',str(s),f,o],capture_output=True); r=check.check(f,o); os.remove(o); return os.path.basename(f),m,r['solved'],r['ok'],r['pipes']
if __name__=='__main__':
    for d,s,o in((B,'gen.cpp','gen'),(X,'rack8.cpp','rack8'),(X,'enumerate.cpp','enumerate')): say(subprocess.run(['g++','-std=c++17','-O3',s,'-o',o],cwd=d).returncode==0,'compile '+s)
    S=[(f'{B}/instances/{os.path.basename(f)}',f) for k in('solutions','witness') for f in sorted(glob.glob(f'{B}/{k}/*.txt'))]
    with Pool(8) as p:
        r=p.map(sol,S,8); say(all(r) and len(r)==272,f'shipped solutions correct: {sum(r)} of {len(r)}')
        T=tempfile.mkdtemp(); os.makedirs(T+'/instances'); os.makedirs(T+'/large'); os.chdir(T); import make,large
        for s in range(500,524):
            for l in(60,70,80,90): make.rnd(f'random-{s}-{l}',s,l,.3)
        for s in range(524,536):
            for m in(0,15,50): make.rnd(f'mix{m}-{s}-80',s,80,m/100)
            for l in(70,80): make.rnd(f'narrow-{s}-{l}',s,l,.3,False)
        for i in range(700,716):
            for l in(70,80,90): large.make('large','long2',i,l)
            for l in(60,70,80): large.make('large','long3',i,l)
        G=glob.glob('instances/*')+glob.glob('large/*'); same=sum(filecmp.cmp(g,f'{B}/{g}',False) for g in G); say(same==len(G)==252,f'random problems rebuilt identically: {same} of {len(G)}')
        I={l.split()[0] for l in open(B+'/impossible_packing.txt')}; n={}
        for r in csv.reader(open(X+'/results/main.csv')):
            if r[0] not in I: n[r[1]]=n.get(r[1],0)+int(r[5])
        say(n==dict(hybrid=577,edge=535,negotiate=487,cbs=438,pbs=364,lns=335,order=60),f'main totals {n}')
        J=[(f'{B}/instances/{q}.txt',m,1) for q in('random-500-60','planted-600-80','mix50-524-80') for m in('hybrid','edge','negotiate') if os.path.exists(f'{B}/instances/{q}.txt')]
        for r in p.imap(solve,J): print('    fresh run, 25 s:',*r)
    print('FAILED' if bad else 'ALL PASSED'); sys.exit(bool(bad))
