#!/usr/bin/env python3
"""Counting proof that a problem cannot be solved. python3 packbound.py [instances/*.txt]
Every pipe needs w parallel floor rows over K + w consecutive cells of a rack. With 12 rows of 44 cells, thin = 11 and thick = 12 cells:
a row holds 4 thin stretches, but at most 3 stretches once a thick pipe uses it (12 + 3*11 = 45 > 44). A thick pipe uses two neighbouring
rows. In r consecutive rows, pair the rows off: every thick pipe touches an even-numbered row, and each such row takes at most 3, so r rows
of a rack hold at most 3*floor(r/2) thick pipes and t of them need at least r = 2*ceil(t/3) rows. The other rows hold 4 thin pipes, these r
rows hold at most 3r - 2t. So at most 48 - r - 2t thin pipes fit. More than that: impossible, whatever happens off the rack."""
import glob,sys,os
def bound(f):
    """Racks 11q cells long (44 or 88): q thin stretches per row, q-1 once a thick pipe uses the row; r = 2 ceil(t/(q-1))."""
    L=[l.split() for l in open(f)];R=[list(map(int,l[1:])) for l in L if l and l[0]=='rack'];K=[int(l[1]) for l in L if l and l[0]=='minrun'][0]
    n=R[0][3]-R[0][0]+1;q=n//11;assert K==10 and n==11*q and q>1 and 12*(q-1)<=n and all(r[3]-r[0]+1==n and (r[4]-r[1]+1)%2==0 for r in R);rows=sum(r[4]-r[1]+1 for r in R)
    w=[int(l[2]) for l in L if l and l[0]=='pipe'];t=w.count(2);r=2*-(-t//(q-1))
    return w.count(1),t,q*rows-r-2*t
if __name__=='__main__':
    for f in sys.argv[1:] or sorted(glob.glob('instances/*.txt')):
        n,t,c=bound(f)
        if n>c: print(os.path.basename(f)[:-4],'impossible: thin',n,'thick',t,'room for thin',c)
