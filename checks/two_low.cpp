// Independent positive witness check for low points, 21 Dec 2026.
// C++17, standard library plus GCC/Clang integer intrinsics.
// Encode the actual pair sets on eleven points. Every positive
// result is verified against the actual rows, independently of the search.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <array>
#include <vector>
#include <utility>
#include <stdexcept>
using namespace std;
using B=uint64_t;
using U=unsigned;
static void check(bool b){ if(!b)throw runtime_error("invalid witness"); }
static int count(B a){return __builtin_popcountll(a);}
static int idx(B a){return __builtin_ctzll(a);}
static U one(int x){return 1u<<x;}
static B bit(int x){return B(1)<<x;}
static int ix(int i,int j){if(i>j)swap(i,j);return j*(j-1)/2+i;}
static B edge(int i,int j){if(i==j)throw runtime_error("loop");return bit(ix(i,j));}
static B tri(int a,int b,int c){return edge(a,b)|edge(a,c)|edge(b,c);}
static B around(int v,U mask){ B z=0;for(;mask;mask&=mask-1)z|=edge(v,idx(mask));return z;}
static B pairs[256];
static U pts[28];
static int lo[28],hi[28];
static vector<B> mats[256];
static U ends(B m){U a=0;for(;m;m&=m-1)a|=pts[idx(m)];return a;}
static void collect(int m,U free,B chosen){
    mats[m].push_back(chosen);
    for(U p=free;p;p&=p-1){
        int i=idx(p);
        for(U q=p&(p-1);q;q&=q-1)
            collect(m,(p&(p-1))^one(idx(q)),chosen|edge(i,idx(q)));
    }
}
static void setup(){
    for(int i=0;i<8;i++)for(int j=i+1;j<8;j++){
        int k=ix(i,j);lo[k]=i;hi[k]=j;pts[k]=one(i)|one(j);
        for(int s=0;s<256;s++)if((s&pts[k])==pts[k])pairs[s]|=edge(i,j);
    }
    for(int s=0;s<256;s++){
        collect(s,s,0);sort(mats[s].begin(),mats[s].end(),[](B a,B b){return count(a)>count(b);});
    }
}
struct Witness {
    B paid=0,used=0;
    int rows=0;
    void put(int a,int b,int c){
        B t=tri(a,b,c);
        check(!(used&t));used|=t;++rows;
    }
    void pay(B e){paid|=e;}
    void ok(int i,int j,int k)const{check(bool(paid&tri(i,j,k)));}
    void finish()const{
        check(rows>=1 && count(paid)<=2*rows);
        check(!((used&pairs[255])&~paid));
    }
};
// The two low links consist of L triples off the central point 10,
// R the set of third points in triples containing that point.
struct Link {
    U R,V;
    B L;
    vector<B> candidates;
    vector<U> spoke;
    Link(U r,U v,B l):R(r),V(v),L(l){
        for(B m:mats[V])if((m&~L)==0)candidates.push_back(m);
        for(U p=V;;p=(p-1)&V){spoke.push_back(p);if(!p)break;}
        sort(spoke.begin(),spoke.end(),[](U x,U y){return count(x)<count(y);});
    }
    void verify(const Witness &w,int y)const{
        for(U q=R;q;q&=q-1)w.ok(y,10,idx(q));
        for(B l=L;l;l&=l-1){int k=idx(l);w.ok(y,lo[k],hi[k]);}
    }
    // Brute force the 16 or 32 subsets, with or without the central pair.
    // Bit 8 in the answer records that central pair.
    U cover(B F,U Y)const{
        U best=V|256;
        for(U s:spoke) {
            if(count(s)>=count(best))break;
            if((L&~F)&pairs[V^s])continue;
            U t=s|((R&~(s|Y))?256u:0u);
            if(count(t)<count(best))best=t;
        }
        return best;
    }
};
static void packbase(Witness& w,int y,B M){
    for(;M;M&=M-1){int k=idx(M);w.put(y,lo[k],hi[k]);}
}
struct Plan{B X,Y;U tips;int i,j,allow;};
// Only a maximal tip set is needed once the three matchings are fixed.
// The cover conditions depend on the matchings but not on the tip choice.
static void tips(Plan& z,U p,U q){
    z.i=p?idx(p):-1; z.j=q?idx(q):-1;
    if(z.i>=0&&z.i==z.j){
        if(p&(p-1))z.i=idx(p&(p-1));
        else if(q&(q-1))z.j=idx(q&(q-1));
        else z.j=-1;
    }
    z.tips=(z.i>=0?one(z.i):0)|(z.j>=0?one(z.j):0);
}
static U Kindex[15];
static B full(U k){B z=0;for(;k;k&=k-1)z|=bit(Kindex[idx(k)]);return z;}
static U narrow(B g){U z=0;for(int i=0;i<15;++i)if(g&bit(Kindex[i]))z|=one(i);return z;}
struct Candidate{B M; U K,U0;vector<Plan> plans;};
static int total=0;
static long long runs=0,steps=0,ncovers=0;
static U seen[32768];
static vector<U> sortedY;
static void test(const Link& a,const Link& b){
    ++total;
    vector<Candidate> options;
    for(B m:mats[63]){
        Candidate c={m,narrow(m),ends(m),{}};
        for(B i:a.candidates)if(!(i&m))for(B j:b.candidates)if(!(j&(i|m))){
            Plan z={i,j,0,-1,-1,0};
            tips(z,a.R&~(ends(i)|c.U0),b.R&~(ends(j)|c.U0));
            z.allow=count(i|j|m)+2*count(z.tips);
            if(z.allow<5)continue; // a search shortcut only
            c.plans.push_back(z);
        }
        if(!c.plans.empty()){
            sort(c.plans.begin(),c.plans.end(),[](const Plan& p,const Plan& q){return p.allow>q.allow;});
            options.push_back(std::move(c));
        }
    }
    sort(options.begin(),options.end(),[](const Candidate& p,const Candidate& q){return count(p.M)<count(q.M);});
    for(U k=0;k<32768;++k)if(seen[k]!=(U)total){
        bool done=false;B L=full(k);++runs;
        for(auto& c:options){
            if(c.K&~k)continue;
            for(const auto& z:c.plans){
                B F=c.M|z.X|z.Y; ++steps;
                U p0=a.cover(F,63),q0=b.cover(F,63);
                if(count(p0)+count(q0)>z.allow)continue;
                for(U y:sortedY){
                    if(count(y)+count(p0)+count(q0)>z.allow)continue;
                    if((L&~F)&pairs[63^y])continue;
                    U p=a.cover(F,y),q=b.cover(F,y);
                    if(count(y)+count(p)+count(q)>z.allow)continue;
                    Witness w;
                    packbase(w,8,z.X);packbase(w,9,z.Y);packbase(w,10,c.M);
                    if(z.i>=0)w.put(8,10,z.i);
                    if(z.j>=0)w.put(9,10,z.j);
                    w.pay(F|around(10,y)|around(8,p&255)|around(9,q&255));
                    if(p&256)w.pay(edge(8,10));
                    if(q&256)w.pay(edge(9,10));
                    w.finish();a.verify(w,8);b.verify(w,9);
                    U deny=0;
                    for(int t=0;t<15;t++){
                        int e=Kindex[t];
                        if(!(w.paid&tri(10,lo[e],hi[e])))deny|=one(t);
                    }
                    // Verify that this instance belongs to the certified interval.
                    check(!(k&deny)&&!(c.K&~k)&&!(z.X&~a.L)&&!(z.Y&~b.L));
                    if(z.i>=0)check(a.R&one(z.i));
                    if(z.j>=0)check(b.R&one(z.j));
                    U free=32767^(deny|c.K);
                    for(U r=free;;r=(r-1)&free){seen[r|c.K]=total;if(r==0)break;}
                    ++ncovers;done=true;break;
                }
                if(done)break;
            }
            if(done)break;
        }
        if(!done){
            fprintf(stderr,"inconclusive %u %u %llu %u %u %llu K=%u shape=%d\n",a.R,a.V,(unsigned long long)a.L,b.R,b.V,(unsigned long long)b.L,k,total);
            throw runtime_error("no witness");
        }
    }
}
static void pairscheck(int d1,int d2){
    int start=total;int n=0;
    for(int i=0;i<6;++i)for(int j=i+1;j<6;++j)Kindex[n++]=ix(i,j);
    if(sortedY.empty()){
        for(U y=0;y<64;y++)sortedY.push_back(y);
        sort(sortedY.begin(),sortedY.end(),[](U x,U y){return count(x)>count(y);});
    }
    for(int r=d1-2;r<d1;r++)for(int s=d2-2;s<d2;s++)if(d1!=d2||r<=s)
    for(int cross=0;cross<=min(r,s);cross++)if(r+s-cross<=6){
        U A=one(r)-1,B1=(one(cross)-1)|((one(s-cross)-1)<<r);
        for(int x=-1;x<=6;x++){
            if((x<0)!=(r==d1-1) || (x>=0 && (A&one(x))))continue;
            U U1=A|(x<0?0:one(x));
            for(int y=-1;y<=(x==6?7:6);y++){
                if((y<0)!=(s==d2-1)||(y>=0&&(B1&one(y))))continue;
                U U2=B1|(y<0?0:one(y));
                for(B m:mats[A])for(B h:mats[B1])
                    test(Link(A,U1,pairs[U1]^m),Link(B1,U2,pairs[U2]^h));
            }
        }
        printf("d%d%d r%d s%d j%d done %d witness %lld\n",d1,d2,r,s,cross,total-start,ncovers);fflush(stdout);
    }
    printf("d%d%d placements %d graphs %lld\n",d1,d2,total-start,32768ll*(total-start));
}
int main(){
    setup();
    pairscheck(5,5);pairscheck(5,6);pairscheck(6,6);
    printf("all %d graphs %lld witnesses %lld step %lld\n",total,32768ll*total,ncovers,steps);
}
