// Full enumeration of one pipe's legal paths, depth first, cell by cell. ./enumerate FILE PIPE CAP -> 1 path exists, 0 none, -1 gave up. Shares no code with rack8.cpp.
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
using namespace std; struct C{int x,y,z;}; const C D[6]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
int X,Y,Z,K; vector<char> bad,deck; int at(int x,int y,int z){return (z*Y+y)*X+x;} struct P{int w,L;C s;int ds;C t;int dt;}; vector<P> ps; P p; vector<C> path; long nodes=0,CAP; bool gave=false; int need;
bool rest(C c){for(int a=0;a<p.w;a++)for(int b=0;b<p.w;b++)if(!deck[at(c.x+a,c.y+b,c.z)])return false;return true;}
bool fits(C c){if(c.x<0||c.y<0||c.z<0||c.x+p.w>X||c.y+p.w>Y||c.z+p.w>Z)return false;for(int a=0;a<p.w;a++)for(int b=0;b<p.w;b++)for(int h=0;h<p.w;h++)if(bad[at(c.x+a,c.y+b,c.z+h)])return false;
 int m=(int)path.size()-2*(p.w-1);for(int j=0;j<m;j++)if(abs(path[j].x-c.x)<p.w&&abs(path[j].y-c.y)<p.w&&abs(path[j].z-c.z)<p.w)return false;return true;}
bool go(int d,int n,bool first,int run,bool ok){if(++nodes>CAP){gave=true;return false;}C u=path.back();
 for(int e=0;e<6;e++){if(e!=d&&((e^1)==d||n<(first?need:p.L)))continue;C c{u.x+D[e].x,u.y+D[e].y,u.z+D[e].z};if(!fits(c))continue;int r=(e<2&&rest(u)&&rest(c))?(e==d?run+1:1):0,m=e==d?n+1:1;bool o=ok||r>=K;
  if(c.x==p.t.x&&c.y==p.t.y&&c.z==p.t.z&&e==(p.dt^1)&&m>=need&&o)return true;path.push_back(c);bool g=go(e,m,first&&e==d,r,o);path.pop_back();if(g)return true;if(gave)return false;}return false;}
int main(int c,char**v){ifstream f(v[1]);string l;vector<vector<int>> B,R;while(getline(f,l)){istringstream s(l);string k;s>>k;vector<int>a;int q;while(s>>q)a.push_back(q);if(k=="grid")X=a[0],Y=a[1],Z=a[2];else if(k=="minrun")K=a[0];else if(k=="box")B.push_back(a);else if(k=="rack")R.push_back(a);else if(k=="pipe")ps.push_back({a[1],a[2],{a[3],a[4],a[5]},a[6],{a[7],a[8],a[9]},a[10]});}
 bad.assign(X*Y*Z,0);deck=bad;auto fill=[&](vector<char>&m,int x0,int y0,int z0,int x1,int y1,int z1){for(int x=x0;x<=x1;x++)for(int y=y0;y<=y1;y++)for(int z=z0;z<=z1;z++)m[at(x,y,z)]=1;};for(auto&b:B)fill(bad,b[0],b[1],b[2],b[3],b[4],b[5]);for(auto&r:R)fill(deck,r[0],r[1],r[2],r[3],r[4],r[2]);
 int i=atoi(v[2]);CAP=atol(v[3]);for(int j=0;j<(int)ps.size();j++)if(j!=i)for(C e:{ps[j].s,ps[j].t})fill(bad,e.x,e.y,e.z,e.x+ps[j].w-1,e.y+ps[j].w-1,e.z+ps[j].w-1);
 p=ps[i];need=min(p.w,p.L);path={p.s};int d=p.ds;C s=p.s,n{s.x+D[d].x,s.y+D[d].y,s.z+D[d].z};bool r=false;if(fits(n)){int q=d<2&&rest(s)&&rest(n);bool o=q>=K;if(n.x==p.t.x&&n.y==p.t.y&&n.z==p.t.z&&d==(p.dt^1)&&1>=need&&o)r=true;else{path.push_back(n);r=go(d,1,true,q,o);}}
 printf("%d\n",r?1:gave?-1:0);}
