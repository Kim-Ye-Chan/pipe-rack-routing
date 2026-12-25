#!/usr/bin/env python3
"""Figure 1: runs solved against time. Writes figures/solved_vs_time.svg from the raw rows."""
import csv,math
I={l.split()[0] for l in open('../bench/impossible_packing.txt')}
R=[r for r in csv.reader(open('results/main.csv')) if r[0] not in I]
S=[('hybrid','#257de0'),('edge','#f47230'),('negotiate','#00b894'),('cbs','#f2a600')];G=[('pbs','#8a8984'),('lns','#8a8984'),('order','#8a8984')]
W,H,L,T,X1,Y1=720,430,62,20,590,372
x=lambda t:L+(X1-L)*(math.log(t)-math.log(1))/(math.log(120));y=lambda v:Y1-(Y1-T)*v/600
o=[f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="{W}" height="{H}" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="{W}" height="{H}" fill="#fff"/>']
for v in range(0,601,100):o.append(f'<line x1="{L}" x2="{X1}" y1="{y(v):.1f}" y2="{y(v):.1f}" stroke="#e4e3df"/><text x="{L-8}" y="{y(v)+4:.1f}" text-anchor="end" fill="#52514e">{v}</text>')
for t in(1,3,10,25,60,120):o.append(f'<text x="{x(t):.1f}" y="{Y1+19}" text-anchor="middle" fill="#52514e">{t}</text>')
o.append(f'<text x="{(L+X1)/2}" y="{Y1+44}" text-anchor="middle" fill="#0b0b0b">Time (s, log scale)</text><text transform="translate(16 {(T+Y1)/2}) rotate(-90)" text-anchor="middle" fill="#0b0b0b">Runs solved (of 600)</text>')
for m,c in G+S[::-1]:
    t=sorted(max(1,float(r[7])) for r in R if r[1]==m and r[5]=='1');p=[(x(1),y(0))];k=0
    for a in t:p.append((x(a),p[-1][1]));k+=1;p.append((x(a),y(k)))
    p.append((X1,y(k)));o.append('<path fill="none" stroke="%s" stroke-width="%s" stroke-linejoin="round" d="M%s"/>'%(c,2 if c!='#8a8984' else 1.5,'L'.join('%.1f %.1f'%q for q in p)))
    n={'cbs':'CBS','pbs':'PBS','lns':'LNS'}.get(m,m);yy=y(k)+4+{'pbs':-3,'lns':5}.get(m,0);o.append(f'<line x1="{X1+6}" x2="{X1+20}" y1="{yy-4:.1f}" y2="{yy-4:.1f}" stroke="{c}" stroke-width="2"/><text x="{X1+26}" y="{yy:.1f}" fill="#0b0b0b">{n} {k}</text>')
o.append('</svg>');open('solved_vs_time.svg','w').write('\n'.join(o))
