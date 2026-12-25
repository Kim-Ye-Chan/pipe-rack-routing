// Mixed-size pipes through a mandatory pipe rack: all compared methods. C++17, no dependencies. The generator is ../bench/gen.cpp.
// METHOD pbs = priority-based search (depth first, restarts when exhausted); cbs = conflict-based search (greedy: fewest conflicting pairs first)
// METHOD hybrid = repack, then full negotiation started from its result (slots may move again)
// METHOD repack = joint rack places (assign rack slots first, then negotiate only the two legs) and env FULL=1 (reroute every pipe each round)
// rack8 solve METHOD SECONDS SEED instance.txt out.txt; METHOD = order, negotiate, pbs, cbs, lns, edge, hybrid, repack, or a variant: nopen, loose, near, rand; solo = one pipe at a time, prints pipes proved impossible
// A pipe of size w is a w*w*w cube swept along a path; a path cell is the cube's lowest corner.
// Rules: >= K straight x-moves with the cube resting on a rack floor; >= L moves between bends; first/last segment
// leaves the nozzle along its normal for >= min(w,L) moves; no overlap with boxes, other pipes, or itself.
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <memory>
#include <queue>
#include <random>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std; typedef vector<int> Path;
int X=48,Y=40,Z=18,NC,K=10; const int D[6][3]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
vector<char> blk,floor_; vector<int> own; vector<int> occ; vector<float> hist_;
struct Pipe{int s,t,ds,dt,w,L;}; vector<Pipe> ps; struct Box{int a[6];}; vector<Box> boxes,racks;
int id(int x,int y,int z){return (z*Y+y)*X+x;} int cx(int c){return c%X;} int cy(int c){return c/X%Y;} int cz(int c){return c/(X*Y);}
bool in(int x,int y,int z,int w){return x>=0&&y>=0&&z>=0&&x+w<=X&&y+w<=Y&&z+w<=Z;}
void init(){NC=X*Y*Z;blk.assign(NC,0);floor_.assign(NC,0);own.assign(NC,-1);occ.assign(NC,0);hist_.assign(NC,0);}
void addbox(Box b){boxes.push_back(b);for(int x=b.a[0];x<=b.a[3];x++)for(int y=b.a[1];y<=b.a[4];y++)for(int z=b.a[2];z<=b.a[5];z++)blk[id(x,y,z)]=1;}
void addrack(Box b){racks.push_back(b);for(int x=b.a[0];x<=b.a[3];x++)for(int y=b.a[1];y<=b.a[4];y++)floor_[id(x,y,b.a[2])]=1;}
template<class F> void cube(int c,int w,F f){for(int k=0;k<w;k++)for(int j=0;j<w;j++)for(int i=0;i<w;i++)f(c+(k*Y+j)*X+i);}
int step(int c,int d,int w){int x=cx(c)+D[d][0],y=cy(c)+D[d][1],z=cz(c)+D[d][2];return in(x,y,z,w)?id(x,y,z):-1;}
bool fits(int c,int w,int p){bool ok=true;cube(c,w,[&](int q){if(blk[q]||(own[q]>=0&&own[q]!=p))ok=false;});return ok;}
bool onrack(int c,int w){for(int j=0;j<w;j++)for(int i=0;i<w;i++)if(!floor_[c+j*X+i])return false;return true;}
// Static per-net tables: where the cube fits, rack contact, and lower bounds on the remaining length.
struct Net{int s,t,ds,dt,w,L,p;bool rule,leg;vector<char> ok,rk;vector<int> h1,h0;};
const int INF=1e8;
void prep(Net&n){n.ok.assign(NC,0);n.rk.assign(NC,0);for(int z=0;z<Z;z++)for(int y=0;y<Y;y++)for(int x=0;x<X;x++)if(in(x,y,z,n.w)){int c=id(x,y,z);n.ok[c]=fits(c,n.w,n.p);n.rk[c]=n.ok[c]&&onrack(c,n.w);}
 n.h1.assign(NC,INF);queue<int> q;q.push(n.t);n.h1[n.t]=0;while(!q.empty()){int c=q.front();q.pop();for(int d=0;d<6;d++){int e=step(c,d,n.w);if(e>=0&&n.ok[e]&&n.h1[e]==INF){n.h1[e]=n.h1[c]+1;q.push(e);}}}
 if(!n.rule)return; n.h0.assign(NC,INF);priority_queue<pair<int,int>,vector<pair<int,int>>,greater<pair<int,int>>> pq;
 for(int c=0;c<NC;c++)if(n.rk[c])for(int d=0;d<2;d++){int e=c,i=0;for(;i<K;i++){e=step(e,d,n.w);if(e<0||!n.rk[e])break;}if(i==K&&n.h1[e]<INF&&K+n.h1[e]<n.h0[c])n.h0[c]=K+n.h1[e];}
 for(int c=0;c<NC;c++)if(n.h0[c]<INF)pq.push({n.h0[c],c});
 while(!pq.empty()){auto [v,c]=pq.top();pq.pop();if(v>n.h0[c])continue;for(int d=0;d<6;d++){int e=step(c,d,n.w);if(e>=0&&n.ok[e]&&v+1<n.h0[e]){n.h0[e]=v+1;pq.push({v+1,e});}}}}
// State = cell * S + k; k packs direction, straight moves so far (1..L), rack run (0..K-1) and "rule met".
struct Dec{int d,s,r;bool done;};
int enc(const Dec&a,int L){if(a.done)return a.d*L+a.s-1;if(!a.r)return 6*L+a.d*L+a.s-1;return 12*L+(a.d*(K-1)+a.r-1)*L+a.s-1;}
Dec dec(int k,int L){int s=k%L+1,q=k/L;if(q<6)return{q,s,0,true};if(q<12)return{q-6,s,0,false};q-=12;return{q/(K-1),s,q%(K-1)+1,false};}
vector<float> g;vector<int> par,st;vector<char> ban;int stampv=0;long long expanded=0;
chrono::steady_clock::time_point T0;double LIM=1e9;double el(){return chrono::duration<double>(chrono::steady_clock::now()-T0).count();}
vector<char> soft;float SOFT=0; // conflict-avoidance: extra cost for cells other pipes use (tree-search baselines only)
struct Route{Path c;vector<int> k;float cost=0;bool empty()const{return c.empty();}};
bool astar(const Net&n,float pres,Route&out){int L=n.L,S=12*L+2*(K-1)*L;if((int)g.size()<NC*S){g.resize(NC*S);par.resize(NC*S);st.resize(NC*S,0);ban.resize(NC*S,0);}stampv++;
 auto H=[&](int c,const Dec&a){if(a.done)return n.h1[c];int v=n.h0[c];if(a.r){int e=c+(a.d?-1:1)*(K-a.r);bool ok=true;int x=cx(c)+(a.d?-1:1)*(K-a.r);if(x<0||x+n.w>X)ok=false;if(ok&&n.h1[e]<INF)v=min(v,K-a.r+n.h1[e]);}return v;};
 int m=min(n.w,L);Dec a0{n.ds,n.leg?L:max(1,L-m),0,!n.rule};int k0=enc(a0,L),u0=n.s*S+k0;if(H(n.s,a0)>=INF)return false;
 priority_queue<pair<float,int>,vector<pair<float,int>>,greater<pair<float,int>>> q;g[u0]=0;st[u0]=stampv;par[u0]=-1;q.push({(float)H(n.s,a0),u0});int cnt=0;
 while(!q.empty()){auto [f,u]=q.top();q.pop();int c=u/S;Dec a=dec(u%S,L);if(f>g[u]+H(c,a)+1e-2)continue;expanded++;if(!(++cnt&4095)&&el()>LIM)return false;
  if(c==n.t&&a.done&&a.d==(n.dt^1)&&a.s>=m){out.c.clear();out.k.clear();out.cost=g[u];for(int v=u;v>=0;v=par[v]){out.c.push_back(v/S);out.k.push_back(v%S);}reverse(out.c.begin(),out.c.end());reverse(out.k.begin(),out.k.end());return true;}
  for(int d=0;d<6;d++){if(d==(a.d^1))continue;if(d!=a.d&&(a.s<L||(u==u0&&!n.leg)))continue;int e=step(c,d,n.w);if(e<0||!n.ok[e])continue;
   Dec b{d,d==a.d?min(L,a.s+1):1,0,a.done};if(!b.done&&d<2&&n.rk[c]&&n.rk[e]){b.r=(a.d==d?a.r:0)+1;if(b.r>=K){b.r=0;b.done=true;}}
   float w=1;{int o[3]={0,0,0};int ax=d/2;o[ax]=d%2?0:n.w-1;int A=(ax+1)%3,B=(ax+2)%3;float sum=0;bool hard=false;for(int i=0;i<n.w;i++)for(int j=0;j<n.w;j++){int v[3]={o[0],o[1],o[2]};v[A]=i;v[B]=j;int cc=e+(v[2]*Y+v[1])*X+v[0];if(pres<0){if(occ[cc]){hard=true;break;}if(SOFT>0&&soft[cc])sum+=SOFT;}else sum+=(1+hist_[cc])*(1+pres*occ[cc]);}if(hard)continue;if(pres>=0)w=sum/(n.w*n.w);else w=1+sum/(n.w*n.w);}
   int hv=H(e,b);if(hv>=INF)continue;int v=e*S+enc(b,L);if(ban[v])continue;float ng=g[u]+w;if(st[v]!=stampv||ng<g[v]-1e-4){st[v]=stampv;g[v]=ng;par[v]=u;q.push({ng+hv,v});}}}
 return false;}
// first self-overlap (i<j), allowing the unavoidable overlap near one corner
bool selfhit(const Path&r,int w,int&I,int&J){unordered_map<int,int> at;for(int j=0;j<(int)r.size();j++){int x=cx(r[j]),y=cy(r[j]),z=cz(r[j]);for(int a=-w+1;a<w;a++)for(int b=-w+1;b<w;b++)for(int e=-w+1;e<w;e++){int p=x+a,q=y+b,s=z+e;if(p<0||q<0||s<0||p>=X||q>=Y||s>=Z)continue;auto f=at.find(id(p,q,s));if(f!=at.end()&&j-f->second>2*(w-1)){I=f->second;J=j;return true;}}if(!at.count(r[j]))at[r[j]]=j;}return false;}
// A valid pipe cannot contain both overlapping states, so branch: forbid one or the other. Best first.
// Forbidding single states is complete but slow; when it runs out of tries, forbid whole cells (every state there), which is quicker but may miss tight corners.
bool PROVED=false; // the last search showed that no path exists
bool simple1(const Net&n,float pres,Route&out,int limit,bool cell){int L=n.L,S=12*L+2*(K-1)*L;struct Q{float cost;vector<int> b;Route r;};auto cmp=[](const Q&a,const Q&b){return a.cost>b.cost;};priority_queue<Q,vector<Q>,decltype(cmp)> q(cmp);int used=0;Route first;
 auto mark=[&](const vector<int>&b,char z){for(int v:b)if(cell)fill(ban.begin()+(long)v*S,ban.begin()+(long)(v+1)*S,z);else ban[v]=z;};PROVED=false;
 auto run=[&](const vector<int>&b){mark(b,1);Q x;x.b=b;bool ok=astar(n,pres,x.r);mark(b,0);used++;if(ok){x.cost=x.r.cost;if(first.empty())first=x.r;q.push(x);}};
 if(ban.empty()){ban.resize(NC*S,0);}else if((int)ban.size()<NC*S)ban.resize(NC*S,0);run({});
 while(!q.empty()){Q t=q.top();q.pop();int i,j;if(!selfhit(t.r.c,n.w,i,j)){out=t.r;return true;}if(used>=limit||el()>LIM){q.push(t);break;}for(int h:{i,j}){auto b=t.b;b.push_back(cell?t.r.c[h]:t.r.c[h]*S+t.r.k[h]);run(b);}}
 PROVED=!cell&&q.empty()&&el()<=LIM;if(!first.empty())out=first;return false;}
bool simple(const Net&n,float pres,Route&out,int limit){if(simple1(n,pres,out,limit,false))return true;if(!PROVED&&el()<LIM){Route r;if(simple1(n,pres,r,limit,true)){out=r;return true;}PROVED=false;}return pres>=0&&!out.empty();}
vector<int> foot(const Path&r,int w){vector<int> f;for(int c:r)cube(c,w,[&](int q){f.push_back(q);});sort(f.begin(),f.end());f.erase(unique(f.begin(),f.end()),f.end());return f;}
static const bool FULL=getenv("FULL")!=nullptr;
// PathFinder-style negotiation. Returns number of legal pipes in best; R holds them (empty = missing).
int negotiate(vector<Net>&N,vector<Path>&best,mt19937&rng,double&bt,int maxit,int&iters,const vector<Path>*init=nullptr,double maxsec=1e9){double t00=el();int n=N.size(),bo=-1;vector<Route> R(n);vector<vector<int>> F(n);fill(occ.begin(),occ.end(),0);fill(hist_.begin(),hist_.end(),0.f);float pres=.5;vector<int> o(n);for(int i=0;i<n;i++)o[i]=i;shuffle(o.begin(),o.end(),rng);
 if(init)for(int i=0;i<n;i++)if(!(*init)[i].empty()){R[i].c=(*init)[i];F[i]=foot(R[i].c,N[i].w);for(int c:F[i])occ[c]++;}
 for(int it=init?1:0;it<maxit&&el()<LIM&&el()-t00<maxsec;it++){iters++;if(it)shuffle(o.begin(),o.end(),rng);for(int i:o){int a,b;if(it){bool hit=R[i].empty()||selfhit(R[i].c,N[i].w,a,b);for(int c:F[i])hit|=occ[c]>1;if(!hit&&!FULL)continue;}for(int c:F[i])occ[c]--;F[i].clear();R[i]=Route();Route r;if(simple(N[i],pres,r,40)){R[i]=r;F[i]=foot(r.c,N[i].w);for(int c:F[i])occ[c]++;}if(el()>LIM)break;}
  for(int c=0;c<NC;c++)if(occ[c]>1)hist_[c]+=.5f*(occ[c]-1);
  vector<char> u(NC,0);vector<Path> G(n);int ok=0;for(int i=0;i<n;i++){int a,b;if(R[i].empty()||selfhit(R[i].c,N[i].w,a,b))continue;bool f=true;for(int c:F[i])f&=!u[c];if(f){ok++;G[i]=R[i].c;for(int c:F[i])u[c]=1;}}
  if(ok>bo){bo=ok;best=G;bt=el();}if(ok==n)break;pres=min(pres*1.3f,50.f);}
 return bo;}
void wpaths(const char*f,const vector<Path>&R){ofstream o(f);for(size_t i=0;i<R.size();i++){o<<"path "<<i;for(int c:R[i])o<<" "<<cx(c)<<","<<cy(c)<<","<<cz(c);o<<"\n";}}
int gen(int seed,const char*fi,const char*fw){int TH=getenv("THICK")?atoi(getenv("THICK")):-1; // THICK=0 all size 1, 1 all size 2, unset mixed
 mt19937 rng(seed);auto Rn=[&](int a,int b){return a+(int)(rng()%(unsigned)(b-a+1));};init();T0=chrono::steady_clock::now();
 for(int z:{5,12})addrack({{2,17,z,45,22,z+1}});for(int x=6;x<X-2;x+=9)for(int y:{16,23})addbox({{x,y,0,x,y,13}});
 struct Fc{int x,y,z,d;};vector<Fc> face;for(int side=0;side<2;side++)for(int i=0;i<7;i++){int w=Rn(4,5),l=Rn(3,5),h=Rn(4,10),x0=1+i*6+Rn(0,1),y0=side?Rn(29,33):Rn(4,8);addbox({{x0,y0,0,x0+w-1,min(Y-1,y0+l-1),h-1}});for(int x=x0;x<x0+w;x++)for(int z=0;z<h;z++)face.push_back({x,side?y0-1:y0+l,z,side?3:2});}
 // cut each 2-wide strip of rack floor into blocks: one size-2 pipe (12 cells) or two size-1 pipes (11 cells)
 struct Sl{Path q;int w,d;};vector<Sl> slot;for(int z:{5,12})for(int y=17;y<23;y+=2){vector<int> b;int left=44;while(left>=11){int t=left>=12&&(TH<0?Rn(0,1):TH);b.push_back(t);left-=11+t;}vector<int> gap(b.size()+1,0);for(int i=0;i<left;i++)gap[Rn(0,b.size())]++;int x=2;for(size_t i=0;i<b.size();i++){x+=gap[i];for(int j=0;j<(b[i]?1:2);j++){Sl s;s.w=b[i]?2:1;s.d=Rn(0,1);for(int m=0;m<=K;m++)s.q.push_back(id(x+m,y+j,z));if(s.d)reverse(s.q.begin(),s.q.end());slot.push_back(s);}x+=11+b[i];}}
 int n=slot.size();auto blk0=blk;for(int t=0;t<30;t++){T0=chrono::steady_clock::now();LIM=60;fill(own.begin(),own.end(),-1);for(int i=0;i<n;i++)for(int c:foot(slot[i].q,slot[i].w))own[c]=i;
  vector<Net> N(2*n);vector<int> o(2*n);for(int i=0;i<2*n;i++)o[i]=i;shuffle(o.begin(),o.end(),rng);stable_sort(o.begin(),o.end(),[&](int a,int b){return slot[a/2].w>slot[b/2].w;});bool ok=true;
  for(int e:o){Sl&s=slot[e/2];int c=e%2?s.q.back():s.q.front();vector<pair<int,pair<int,int>>> cand;for(auto&f:face){int y=f.d==3?f.y-s.w+1:f.y;if(!in(f.x,y,f.z,s.w))continue;int q=id(f.x,y,f.z);bool good=true;cube(q,s.w,[&](int a){good&=!blk[a]&&own[a]<0;});if(s.w==2){int back=f.d==3?y+2:y-1;good&=blk[id(f.x,back,f.z)]&&blk[id(f.x+1,back,f.z)]&&blk[id(f.x,back,f.z+1)]&&blk[id(f.x+1,back,f.z+1)];}if(good)cand.push_back({abs(cx(q)-cx(c))+abs(cy(q)-cy(c))+abs(cz(q)-cz(c)),{q,f.d}});}
   if(cand.empty()){ok=false;break;}sort(cand.begin(),cand.end());auto pick=cand[Rn(0,min((int)cand.size(),40)-1)].second;cube(pick.first,s.w,[&](int a){own[a]=e/2;});Net&m=N[e];m.s=c;m.t=pick.first;m.dt=pick.second;m.w=s.w;m.L=2*s.w;m.p=e/2;m.rule=false;m.leg=true;m.ds=e%2?s.d:s.d^1;}
  if(!ok)continue;for(auto&m:N)prep(m);vector<Path> P;double bt;int it=0;int got=negotiate(N,P,rng,bt,150,it);fprintf(stderr,"seed %d try %d legs %d/%d %.1fs\n",seed,t,got,2*n,el());if(got<2*n)continue;
  vector<Path> W;for(int i=0;i<n;i++){Path r(P[2*i].rbegin(),P[2*i].rend());r.insert(r.end(),slot[i].q.begin()+1,slot[i].q.end());r.insert(r.end(),P[2*i+1].begin()+1,P[2*i+1].end());int a,b;if(selfhit(r,slot[i].w,a,b))ok=false;W.push_back(r);}if(!ok)continue;
  vector<int> p(n);for(int i=0;i<n;i++)p[i]=i;shuffle(p.begin(),p.end(),rng);ofstream f(fi);f<<"grid "<<X<<" "<<Y<<" "<<Z<<"\nminrun "<<K<<"\n";for(auto&b:boxes){f<<"box";for(int v:b.a)f<<" "<<v;f<<"\n";}for(auto&b:racks){f<<"rack";for(int v:b.a)f<<" "<<v;f<<"\n";}
  vector<Path> W2;for(int i=0;i<n;i++){int j=p[i];int s=N[2*j].t,e=N[2*j+1].t;f<<"pipe "<<i<<" "<<slot[j].w<<" "<<2*slot[j].w;for(int c:{s,e})f<<" "<<cx(c)<<" "<<cy(c)<<" "<<cz(c)<<" "<<(c==s?N[2*j].dt:N[2*j+1].dt);f<<"\n";W2.push_back(W[j]);}wpaths(fw,W2);printf("ok %d\n",n);return 0;}
 puts("fail");return 1;}
bool NORACK=false; // "minrun 0" in a file switches the rack rule off (used only to test the tree searches)
void load(const char*f){ifstream i(f);string l;while(getline(i,l)){istringstream s(l);string k;s>>k;if(k=="grid"){s>>X>>Y>>Z;}else if(k=="minrun"){s>>K;if(K==0){K=1;NORACK=true;}init();}else if(k=="box"||k=="rack"){Box b;for(int&v:b.a)s>>v;if(k=="box")addbox(b);else addrack(b);}else if(k=="pipe"){int n,w,L,a[8];s>>n>>w>>L;for(int&v:a)s>>v;Pipe p{id(a[0],a[1],a[2]),id(a[4],a[5],a[6]),a[3],a[7],w,L};for(int c:{p.s,p.t})cube(c,w,[&](int q){own[q]=ps.size();});ps.push_back(p);}}}
// ---- repack: rack slots by simulated annealing over a skyline packing, legs by negotiation, failures fed back as slot penalties
struct Slot{int c,d;}; // lowest-corner start cell of the run in path order, direction 0/1
// Exact leg length from a nozzle to every cell, arriving in direction +x or -x, obeying nozzle and minimum-straight rules (other pipes ignored)
void legtable(const Net&n,int from,int dir,vector<int> out[2]){int L=n.L,m=min(n.w,L);for(int d=0;d<2;d++)out[d].assign(NC,INF);vector<int> dist(NC*6*L,-1),q;q.reserve(NC);int u0=(from*6+dir)*L+max(1,L-m)-1;dist[u0]=0;q.push_back(u0);
 for(size_t h=0;h<q.size();h++){int u=q[h],sr=u%L+1,d0=u/L%6,c=u/L/6;if(d0<2&&u!=u0)out[d0][c]=min(out[d0][c],dist[u]);
  for(int d=0;d<6;d++){if(d==(d0^1)||(d!=d0&&(sr<L||u==u0)))continue;int e=step(c,d,n.w);if(e<0||!n.ok[e])continue;int v=(e*6+d)*L+(d==d0?min(L,sr+1):1)-1;if(dist[v]<0){dist[v]=dist[u]+1;q.push_back(v);}}}}
struct Repack{vector<array<vector<int>,2>> A,B;bool exact=!getenv("LOOSE");int n,T;vector<Net>&N;mt19937&rng;vector<vector<int>> ds,dt;vector<vector<float>> pen;struct Gene{int tier,row,gap,dir;};vector<Gene> ge;vector<int> ord;vector<int> px;
 int len,wid;float PB=getenv("PB")?atof(getenv("PB")):8;int legruns=0,sa=0;
 Repack(vector<Net>&N,mt19937&r):n(N.size()),T(racks.size()),N(N),rng(r){len=racks[0].a[3]-racks[0].a[0]+1;wid=racks[0].a[4]-racks[0].a[1]+1;
  if(exact){A.resize(n);B.resize(n);for(int i=0;i<n;i++){legtable(N[i],N[i].s,N[i].ds,A[i].data());legtable(N[i],N[i].t,N[i].dt,B[i].data());}}
  for(int i=0;i<n;i++){dt.push_back(N[i].h1);Net m=N[i];m.t=m.s;m.rule=false;prep(m);ds.push_back(m.h1);pen.push_back(vector<float>(T*wid*len,0));ge.push_back({R(0,T-1),R(0,wid-N[i].w),0,R(0,1)});ord.push_back(i);}shuffle(ord.begin(),ord.end(),rng);px.assign(n,0);}
 int R(int a,int b){return a+(int)(rng()%(unsigned)(b-a+1));}
 Slot slot(int i){auto&g=ge[i];auto&b=racks[g.tier].a;int lo=id(b[0]+px[i],b[1]+g.row,b[2]);return g.dir?Slot{lo+K,1}:Slot{lo,0};}
 float cost(){vector<int> sky(T*wid,0);float c=0;for(int i:ord){auto&g=ge[i];int w=N[i].w,x=0;for(int j=0;j<w;j++)x=max(x,sky[g.tier*wid+g.row+j]);x+=g.gap;px[i]=x;for(int j=0;j<w;j++)sky[g.tier*wid+g.row+j]=x+K+w;int over=x+K+w-len;if(over>0){c+=200+40*over;continue;}
   Slot s=slot(i);int e=s.c+(s.d?-K:K);int a=exact?A[i][s.d][s.c]:ds[i][s.c],b=exact?B[i][s.d^1][e]:dt[i][e];if(!N[i].rk[s.c]||a>=INF||b>=INF){c+=300;continue;}c+=a+b+pen[i][(g.tier*wid+g.row)*len+x];}return c;}
 float anneal(double sec,float T0t){sa++;double t0=el();float cur=cost(),best=cur;auto bg=ge;auto bo=ord;float t=T0t;for(int it=0;;it++){if(!(it&255)){double f=(el()-t0)/sec;if(f>=1||el()>LIM)break;t=T0t*pow(.02f/T0t*10,(float)f);}
   int k=R(0,5),i=R(0,n-1),j=R(0,n-1);auto gi=ge[i],gj=ge[j];int a=-1,b=-1;
   if(k==0){ge[i].tier=R(0,T-1);ge[i].row=R(0,wid-N[i].w);}else if(k==1)ge[i].dir^=1;else if(k==2)ge[i].gap=R(0,2)?0:R(0,6);else if(k==3){a=R(0,n-1);b=R(0,n-1);swap(ord[a],ord[b]);}
   else if(N[i].w==N[j].w&&i!=j){swap(ge[i],ge[j]);if(k==4){a=find(ord.begin(),ord.end(),i)-ord.begin();b=find(ord.begin(),ord.end(),j)-ord.begin();swap(ord[a],ord[b]);if(R(0,1))ge[i].dir^=1;}}
   else{ge[i].tier=R(0,T-1);ge[i].row=R(0,wid-N[i].w);a=R(0,n-1);b=find(ord.begin(),ord.end(),i)-ord.begin();swap(ord[a],ord[b]);}
   float c=cost();if(c<=cur||exp((cur-c)/t)*4294967295.0>rng()){cur=c;if(c<best){best=c;bg=ge;bo=ord;}}else{if(a>=0)swap(ord[a],ord[b]);ge[j]=gj;ge[i]=gi;}}
  ge=bg;ord=bo;return cost();}
 // route both legs of every pipe with slots fixed; returns full paths of legal pipes
 int legs(vector<Path>&out,vector<char>&bad){legruns++;auto own0=own;vector<Slot> S;vector<char> has(n,1);for(int i=0;i<n;i++){S.push_back(slot(i));if(px[i]+K+N[i].w>len||!N[i].rk[S[i].c])has[i]=0;}
  for(int i=0;i<n;i++)if(has[i])for(int k=0;k<=K;k++)cube(S[i].c+(S[i].d?-k:k),N[i].w,[&](int q){if(own[q]>=0&&own[q]!=i)has[i]=0;else own[q]=i;});
  vector<Net> M;vector<int> who;for(int i=0;i<n;i++)if(has[i])for(int e=0;e<2;e++){Net m;m.p=i;m.w=N[i].w;m.L=N[i].L;m.rule=false;m.leg=true;m.s=e?S[i].c+(S[i].d?-K:K):S[i].c;m.ds=e?S[i].d:S[i].d^1;m.t=e?N[i].t:N[i].s;m.dt=e?N[i].dt:N[i].ds;prep(m);M.push_back(m);who.push_back(i);}
  vector<Path> P(M.size());double bt;int it=0;if(!M.empty())negotiate(M,P,rng,bt,LEGIT,it);own=own0;out.assign(n,Path());bad.assign(n,1);int ok=0;
  for(size_t a=0;a<M.size();a+=2){int i=who[a];if(P[a].empty()||P[a+1].empty())continue;Path r(P[a].rbegin(),P[a].rend());int d=S[i].d?-1:1;for(int k=1;k<=K;k++)r.push_back(S[i].c+d*k);r.insert(r.end(),P[a+1].begin()+1,P[a+1].end());int x,y;if(selfhit(r,N[i].w,x,y))continue;out[i]=r;bad[i]=0;ok++;}
  return ok;}
 // simple slot rules, same leg router: 1 edge = thick first, first free place from the rack edge; 2 near = thick first, free place with the shortest legs; 3 rand = random order, random free place
 float greedy(int mode){shuffle(ord.begin(),ord.end(),rng);if(mode<3)stable_sort(ord.begin(),ord.end(),[&](int a,int b){return N[a].w>N[b].w;});vector<char> oc(T*wid*len,0);int flip=R(0,1),t0=R(0,T-1);float c=0;
  for(int i:ord){int w=N[i].w;struct O{float v;int t,y,x,d;};O bst{1e18f,0,0,0,0};int seen=0;auto&g=ge[i];for(int tt=0;tt<T;tt++)for(int yy=0;yy+w<=wid;yy++)for(int x=0;x+K+w<=len;x++){int t=(t0+tt)%T,y=flip?wid-w-yy:yy;bool f=true;for(int a=0;a<w&&f;a++)for(int q=x;q<x+K+w;q++)if(oc[(t*wid+y+a)*len+q]){f=false;break;}if(!f)continue;
    float lg=1e18f;int ld=0;for(int d=0;d<2;d++){g.tier=t;g.row=y;g.dir=d;px[i]=x;Slot z=slot(i);int e=z.c+(z.d?-K:K),a=A[i][z.d][z.c],b=B[i][z.d^1][e];if(N[i].rk[z.c]&&a<INF&&b<INF&&a+b<lg){lg=a+b;ld=d;}}if(lg>1e17f)continue;
    float v=mode==1?(float)seen:mode==2?lg+pen[i][(t*wid+y)*len+x]:(float)(rng()>>8);seen++;if(v<bst.v)bst={v,t,y,x,ld};}
   if(bst.v>1e17f){g={0,0,0,0};px[i]=len;c+=300;continue;}g={bst.t,bst.y,0,bst.d};px[i]=bst.x;c+=bst.v;for(int a=0;a<w;a++)for(int q=bst.x;q<bst.x+K+w;q++)oc[(bst.t*wid+bst.y+a)*len+q]=1;}
  return c;}
 int LEGIT=getenv("LEGIT")?atoi(getenv("LEGIT")):30;
 void punish(const vector<char>&bad){for(int i=0;i<n;i++)if(bad[i]){auto&g=ge[i];for(int y=0;y<wid;y++)for(int x=0;x<len;x++){int d=abs(y-g.row)*2+abs(x-px[i]);if(d<8)pen[i][(g.tier*wid+y)*len+x]+=PB*(8-d)/8;}}}
};
// ---- length refinement, identical for every method: lift 1 pipe (one sweep), then 2-3 random pipes, reroute with the rest fixed, keep if not longer
int total(const vector<Path>&P){int s=0;for(auto&p:P)s+=max(0,(int)p.size()-1);return s;}
void refine(vector<Net>&N,vector<Path>&P,mt19937&rng,double sec){int n=N.size();SOFT=0;LIM=el()+sec;fill(occ.begin(),occ.end(),0);auto put=[&](int i,int v){for(int c:foot(P[i],N[i].w))occ[c]+=v;};vector<int> o;for(int i=0;i<n;i++)if(!P[i].empty()){put(i,1);o.push_back(i);}shuffle(o.begin(),o.end(),rng);size_t at=0;
 while(el()<LIM&&o.size()>2){vector<int> z;if(at<o.size())z={o[at++]};else{int k=2+rng()%2;while((int)z.size()<k){int i=o[rng()%o.size()];if(find(z.begin(),z.end(),i)==z.end())z.push_back(i);}}
  vector<Path> old;int a=0,b=0;for(int i:z){old.push_back(P[i]);a+=P[i].size();put(i,-1);P[i].clear();}bool ok=true;for(int i:z){Route r;if(!simple(N[i],-1,r,40)){ok=false;break;}P[i]=r.c;b+=r.c.size();put(i,1);}
  if(!ok||b>a){for(size_t j=0;j<z.size();j++){if(!P[z[j]].empty())put(z[j],-1);P[z[j]]=old[j];}for(int i:z)put(i,1);}}}
// ---- MAPF-style baselines: same low-level search as every other method, other pipes as hard obstacles
typedef shared_ptr<const Path> PP;
struct Conf{int i,j,c;};
struct Tree{int n;vector<Net>&N;mt19937&rng;vector<Path> best;int bo=-1;double bt=0;long nodes=0;vector<int> mark;vector<int> who;int stampc=0;
 Tree(vector<Net>&N,mt19937&r):n(N.size()),N(N),rng(r),best(N.size()),mark(NC,0),who(NC,0){}
 vector<Conf> conflicts(const vector<PP>&P){vector<Conf> v;vector<char> seen(n*n,0);stampc++;for(int i=0;i<n;i++)if(P[i])for(int c:foot(*P[i],N[i].w)){if(mark[c]==stampc&&who[c]!=i){int j=who[c];if(!seen[j*n+i]){seen[j*n+i]=1;v.push_back({j,i,c});}}else{mark[c]=stampc;who[c]=i;}}return v;}
 void keep(const vector<PP>&P){vector<char> u(NC,0);vector<Path> Q(n);int ok=0;for(int i=0;i<n;i++)if(P[i]){auto f=foot(*P[i],N[i].w);bool g=true;for(int c:f)g&=!u[c];if(g){ok++;Q[i]=*P[i];for(int c:f)u[c]=1;}}if(ok>bo){bo=ok;best=Q;bt=el();}}
 PP route(int i,const vector<PP>*o=nullptr){Route r;soft.assign(NC,0);if(o)for(int j=0;j<n;j++)if(j!=i&&(*o)[j])for(int c:foot(*(*o)[j],N[j].w))soft[c]=1;if(simple(N[i],-1,r,40))return make_shared<const Path>(r.c);if(SOFT<=0||!o||el()>LIM)return nullptr;float k=SOFT;SOFT=0;bool ok=simple(N[i],-1,r,40)||simple(N[i],-1,r,2000);SOFT=k;return ok?make_shared<const Path>(r.c):nullptr;}
 bool root(vector<PP>&P){float sf=SOFT;SOFT=min(SOFT,1.f);P.assign(n,nullptr);fill(occ.begin(),occ.end(),0);bool ok=true;for(int i=0;i<n&&ok;i++)ok=(P[i]=route(i,&P))!=nullptr;SOFT=sf;return ok;}
 static float len(const vector<PP>&P){float s=0;for(auto&p:P)if(p)s+=p->size();return s;}
 // PBS
 struct A{vector<PP> P;vector<char> hi;/* hi[a*n+b]: a before b, transitively closed */vector<Conf> cf;};
 bool extend(A&x,int a,int b){auto&h=x.hi;if(h[b*n+a]||a==b)return false;for(int p=0;p<n;p++)if(p==a||h[p*n+a])for(int q=0;q<n;q++)if(q==b||h[b*n+q])h[p*n+q]=1;
  vector<int> todo;for(int q=0;q<n;q++)if(q==b||h[b*n+q])todo.push_back(q);auto up=[&](int q){int k=0;for(int p=0;p<n;p++)k+=h[p*n+q];return k;};stable_sort(todo.begin(),todo.end(),[&](int p,int q){return up(p)<up(q);});
  for(int q:todo){if(el()>LIM)return false;fill(occ.begin(),occ.end(),0);for(int p=0;p<n;p++)if(h[p*n+q])for(int c:foot(*x.P[p],N[p].w))occ[c]=1;bool hit=false;for(int c:foot(*x.P[q],N[q].w))hit|=occ[c]>0;if(!hit)continue;PP z=route(q,&x.P);if(!z)return false;x.P[q]=z;}
  x.cf=conflicts(x.P);return true;}
 void pbs(){vector<PP> P;if(!root(P))return;keep(P);while(el()<LIM&&bo<n){vector<A> st;A a{P,vector<char>(n*n,0),conflicts(P)};st.push_back(a);long quota=nodes+2000;
   while(!st.empty()&&el()<LIM&&nodes<quota){A x=move(st.back());st.pop_back();nodes++;keep(x.P);if(x.cf.empty()){keep(x.P);return;}Conf c=x.cf[rng()%x.cf.size()];vector<A> ch;for(int k=0;k<2;k++){A y=x;if(extend(y,k?c.j:c.i,k?c.i:c.j))ch.push_back(move(y));}
    if(ch.size()==2&&make_pair(ch[0].cf.size(),len(ch[0].P))<make_pair(ch[1].cf.size(),len(ch[1].P)))swap(ch[0],ch[1]);for(auto&y:ch)st.push_back(move(y));}}}
 // LNS2-style repair (after Li et al. 2022): keep a complete plan with overlaps, lift a group, reroute it in random order avoiding overlaps softly, accept if the number of overlapping pairs does not grow
 void lns(){int k=getenv("NB")?atoi(getenv("NB")):4;vector<PP> P(n);fill(occ.begin(),occ.end(),0);vector<int> o(n);for(int i=0;i<n;i++)o[i]=i;shuffle(o.begin(),o.end(),rng);float sf=SOFT;SOFT=1;for(int i:o)if(!(P[i]=route(i,&P)))return;SOFT=sf;keep(P);auto cf=pairs(P);float wt[3]={1,1,1};
  vector<vector<int>> solo(n);
  while(el()<LIM&&!cf.empty()){nodes++;float u=(rng()%10000)/1e4f*(wt[0]+wt[1]+wt[2]);int h=u<wt[0]?0:u<wt[0]+wt[1]?1:2;vector<char> in(n,0);vector<int> z;auto add=[&](int i){if(!in[i]&&(int)z.size()<k){in[i]=1;z.push_back(i);}};auto&c0=cf[rng()%cf.size()];
   if(h==0){add(c0.i);add(c0.j);for(int t=0;t<50&&(int)z.size()<k;t++){int a=z[rng()%z.size()];vector<int> nb;for(auto&c:cf){if(c.i==a)nb.push_back(c.j);if(c.j==a)nb.push_back(c.i);}if(nb.empty())break;add(nb[rng()%nb.size()]);}}
   else if(h==1){int a=rng()&1?c0.i:c0.j;add(a);if(solo[a].empty()){Route r;fill(occ.begin(),occ.end(),0);float q=SOFT;SOFT=0;if(simple(N[a],-1,r,40))solo[a]=foot(r.c,N[a].w);SOFT=q;}vector<char> b(NC,0);for(int c:solo[a])b[c]=1;vector<int> bl;for(int j=0;j<n;j++)if(j!=a)for(int c:foot(*P[j],N[j].w))if(b[c]){bl.push_back(j);break;}shuffle(bl.begin(),bl.end(),rng);for(int j:bl)add(j);}
   while((int)z.size()<min(k,n))add(rng()%n);shuffle(z.begin(),z.end(),rng);auto Q=P;for(int i:z)Q[i]=nullptr;fill(occ.begin(),occ.end(),0);bool ok=true;for(int i:z)if(!(Q[i]=route(i,&Q))){ok=false;break;}if(!ok)continue;
   auto c2=pairs(Q);float gain=max(0.f,(float)cf.size()-(float)c2.size());wt[h]=max(.05f,.9f*wt[h]+.1f*gain);if(c2.size()<=cf.size()){P=Q;cf=c2;keep(P);}}}
 vector<Conf> pairs(const vector<PP>&P){vector<vector<int>> at(NC);vector<char> seen(n*n,0);vector<Conf> v;for(int i=0;i<n;i++)if(P[i])for(int c:foot(*P[i],N[i].w)){for(int j:at[c])if(!seen[j*n+i]){seen[j*n+i]=1;v.push_back({j,i,c});}at[c].push_back(i);}return v;}
 // CBS: a conflict at cell c forbids c to one pipe or the other
 struct Ban{int i,c;shared_ptr<Ban> up;};struct B{vector<PP> P;shared_ptr<Ban> b;vector<Conf> cf;float len;};
 void cbs(){vector<PP> P;if(!root(P))return;keep(P);auto worse=[](const B&a,const B&b){return make_pair((float)a.cf.size(),a.len)>make_pair((float)b.cf.size(),b.len);};vector<B> q;q.push_back({P,nullptr,conflicts(P),len(P)});
  while(!q.empty()&&el()<LIM){pop_heap(q.begin(),q.end(),worse);B x=move(q.back());q.pop_back();nodes++;keep(x.P);if(x.cf.empty())return;Conf c=x.cf[rng()%x.cf.size()];for(int i:{c.i,c.j}){B y=x;y.b=make_shared<Ban>(Ban{i,c.c,x.b});fill(occ.begin(),occ.end(),0);for(auto p=y.b;p;p=p->up)if(p->i==i)occ[p->c]=1;PP z=route(i,&x.P);if(!z)continue;y.P[i]=z;y.cf=conflicts(y.P);y.len=len(y.P);q.push_back(move(y));push_heap(q.begin(),q.end(),worse);}}}
};
int main(int c,char**v){if(c==5&&string(v[1])=="gen")return gen(atoi(v[2]),v[3],v[4]);if(c<7){puts("see the first lines of rack2.cpp");return 2;}
 string m=v[2];int G=m=="edge"?1:m=="near"?2:m=="rand"?3:0;if(G)m="hybrid";if(m=="nopen"){setenv("PB","0",1);m="hybrid";}if(m=="loose"){setenv("LOOSE","1",1);m="hybrid";}LIM=atof(v[3]);mt19937 rng(atoi(v[4]));load(v[5]);T0=chrono::steady_clock::now();int n=ps.size();vector<Net> N(n);for(int i=0;i<n;i++){Net&a=N[i];auto&p=ps[i];a.s=p.s;a.t=p.t;a.ds=p.ds;a.dt=p.dt;a.w=p.w;a.L=p.L;a.p=i;a.rule=!NORACK;a.leg=false;prep(a);}
 if(m=="solo"){int ok=0;LIM=1e9;for(int i=0;i<n;i++){Route r;if(simple(N[i],-1,r,40))ok++;else{r=Route();if(simple(N[i],-1,r,2000))ok++;else printf("%s pipe %d\n",PROVED?"impossible":"unknown",i);}}printf("%d %d\n",ok,n);return 0;}
 vector<Path> best(n),P;int bo=-1,rounds=0,iters=0;double bt=0;vector<int> o(n);for(int i=0;i<n;i++)o[i]=i;stable_sort(o.begin(),o.end(),[&](int a,int b){return N[a].w!=N[b].w?N[a].w>N[b].w:(NORACK?N[a].h1:N[a].h0)[N[a].s]<(NORACK?N[b].h1:N[b].h0)[N[b].s];});
 while(el()<LIM&&bo<n){rounds++;if(m=="pbs"||m=="cbs"||m=="lns"){SOFT=getenv("SOFT")?atof(getenv("SOFT")):m=="cbs"?20:5;Tree Q(N,rng);m=="pbs"?Q.pbs():m=="cbs"?Q.cbs():Q.lns();bo=max(0,Q.bo);best=Q.best;bt=Q.bt;iters=Q.nodes;break;}
  else if(m=="repack"||m=="hybrid"){double hs=getenv("HS")?atof(getenv("HS")):3;Repack Q(N,rng);double sec=getenv("SA")?atof(getenv("SA")):.5;float c=G?Q.greedy(G):Q.anneal(3*sec,30);while(el()<LIM&&bo<n){vector<char> bad;int k=Q.legs(P,bad);iters++;if(getenv("V"))fprintf(stderr,"%.1fs slots cost %.0f legal %d/%d\n",el(),c,k,n);if(k>bo){bo=k;best=P;bt=el();}if(k==n)break;if(m=="hybrid"){vector<Path> P2;double t;int h=negotiate(N,P2,rng,t,60,iters,&P,hs);if(getenv("V"))fprintf(stderr,"   polish %d/%d\n",h,n);if(h>bo){bo=h;best=P2;bt=el();}if(h==n)break;}Q.punish(bad);c=G?Q.greedy(G):Q.anneal(sec,8);}}
  else if(m=="negotiate"){double t;int k=negotiate(N,P,rng,t,getenv("MAXIT")?atoi(getenv("MAXIT")):200,iters);if(k>bo){bo=k;best=P;bt=t;}}
  else{if(rounds>1)shuffle(o.begin(),o.end(),rng);fill(occ.begin(),occ.end(),0);P.assign(n,Path());int k=0;for(int i:o){if(el()>LIM)break;Route r;if(simple(N[i],-1,r,40)){k++;P[i]=r.c;for(int q:foot(r.c,N[i].w))occ[q]=1;}}if(k>bo){bo=k;best=P;bt=el();}}}
 int l0=total(best),lb=0,l5=l0;double rs=getenv("REF")?atof(getenv("REF")):0;if(rs>0){int LB=0;LIM=1e9;SOFT=0;fill(occ.begin(),occ.end(),0);for(int i=0;i<n;i++){Route r;if(!best[i].empty()&&simple(N[i],-1,r,40))LB+=r.c.size()-1;}lb=LB;refine(N,best,rng,rs/4);l5=total(best);refine(N,best,rng,rs*3/4);}
 wpaths(v[6],best);printf("%d %d %.2f %d %d %lld %d %d %d %d\n",bo,n,bt,rounds,iters,expanded,lb,l0,l5,total(best));}
