// Independent reconstruction for Claim 7 in n9gn5a.
// Input consists of link masks. No precomputed packings or payments are read.
#include "cert.hpp"
#include <fstream>
#include <numeric>
#include <sstream>
#include "../seven/pair_cover.hpp"

using namespace localproof;
using Labels = vector<int>;
using Options = map<int,set<unsigned>>;
using Group = tuple<unsigned,unsigned,unsigned>;
using Board = map<Group,Options>;
constexpr unsigned six = (1u<<15)-1;
constexpr unsigned sevenMask = (1u<<21)-1;

unsigned edge(int a,int b) {
    if (a>b) swap(a,b);
    if (a<0 || a==b || b>6) throw runtime_error("invalid position pair");
    return 1u<<(b*(b-1)/2+a);
}
unsigned permute(unsigned g,const Labels& v) {
    unsigned out=0;
    for(int j=1;j<int(v.size());++j) for(int i=0;i<j;++i)
        if(g&edge(i,j)) out|=edge(v[i],v[j]);
    return out;
}
unsigned neigh(unsigned g,int v) {
    unsigned r=0;
    for(int i=0;i<=6;++i) if(i!=v && (g&edge(i,v))) r|=bit(i);
    return r;
}
Labels seq(unsigned r) {
    Labels v;
    for(;r;r&=r-1) v.push_back(countr_zero(r));
    return v;
}
Labels ordered(unsigned R,unsigned S) {
    ensure((R&~S)==0,"missing tip");
    Labels a=seq(R), b=seq(S^R);
    a.insert(a.end(),b.begin(),b.end());
    return a;
}
string digits(const Labels& v) {
    string s;
    for(int i:v) s+=char('0'+i);
    return s;
}
Family star(int centre,unsigned g,const Labels& v) {
    Family f;
    for(int j=1;j<int(v.size());++j) for(int i=0;i<j;++i)
        if(g&edge(i,j)) f.push_back(bit(centre)|bit(v[i])|bit(v[j]));
    return f;
}
Family canonical(Family h, Labels centres) {
    Row all=0;
    for(Row e:h) all|=e;
    array<Row,16> key{};
    int c=0;
    for(int i:centres) {
        ensure(all&bit(i),"missing centre");
        key[i]=bit(c++);all^=bit(i);
    }
    for(int i:seq(all)) key[i]=bit(c++);
    for(Row& t:h) {
        Row r=0;
        for(Row w=t;w;w&=w-1) r|=key[countr_zero(w)];
        t=r;
    }
    normalize(h);
    return h;
}

Board read_board(istream& in) {
    Board board;
    Group cur{};
    string line,tag;
    while(getline(in,line)) {
        istringstream row(line);
        ensure(bool(row>>tag),"empty record");
        if(tag=="group") {
            unsigned l=0,x=0,h=0;
            ensure(bool(row>>l>>x>>h) && !(l&~x) && x<=sevenMask &&
                   h<128 && popcount(h)==3,"group header");
            cur={l,x,h};
            ensure(board.emplace(cur,Options{}).second,"duplicate group");
        } else {
            auto [l,x,h]=cur;
            int y=-1;string shared;unsigned b=0;
            ensure(tag=="link" && bool(row>>y>>shared>>b) && y>=0 && y<7 &&
                   !(h&bit(y)) && b<=six && board.count(cur),"link header");
            ensure(shared==digits(ordered(neigh(l,y),neigh(x,y))),"shared labels");
            ensure(board.at(cur)[y].insert(b).second,"duplicate option");
        }
        row>>ws;
        ensure(row.eof(),"trailing data");
    }
    for(auto& [key,sets]:board) ensure(sets.size()==4,"incomplete lists");
    ensure(!board.empty(),"empty board");
    return board;
}

void fresh_maps(int first,int used,int remaining,Labels& v,vector<Labels>& out) {
    if(remaining==0) {out.push_back(v);return;}
    v.push_back(first);
    fresh_maps(first+1,used,remaining-1,v,out);
    for(int i:seq(used)) {
        v.back()=i;
        fresh_maps(first,used^bit(i),remaining-1,v,out);
    }
    v.pop_back();
}
vector<Labels> images(int a,int b) {
    // All partial injections of the b positions into the a positions.
    // Unidentified points are new and ordered by first occurrence.
    vector<Labels> result;Labels v;
    fresh_maps(8+a,((1<<a)-1)<<8,b,v,result);
    int expected=1,term=1;
    for(int j=1;j<=min(a,b);++j) {
        term=term*(a-j+1)*(b-j+1)/j;expected+=term;
    }
    ensure(int(result.size())==expected && set<Labels>(result.begin(),result.end()).size()==result.size(),"fresh injections");
    return result;
}
struct Extension {
    Family h;
    array<Row,7> adj{};
    Row joint=0;
};
vector<Extension> extend(int y,int z,Labels v,const set<unsigned>& masks,bool reduce) {
    ensure(v.size()==6,"six noncentral labels");
    vector<Extension> out;
    for(unsigned b:masks) {
        if(reduce) {
            unsigned b2=permute(b,{0,1,2,3,5,4});
            ensure(masks.count(b2),"missing mate for the swap");
            if(b2<b) continue;
        }
        Extension a;
        a.h=star(y,b,v);
        for(Row t:a.h) {
            if(t&bit(z)) a.joint|=t^(bit(y)|bit(z));
            for(Row r=t&127;r;r&=r-1) a.adj[countr_zero(r)]|=t^lowbit(r);
        }
        out.push_back(a);
    }
    return out;
}
void describe(const Family& h) {
    for(auto t:h) {
        for(int i:seq(t)) cerr<<char('A'+i);
        cerr<<' ';
    }
    cerr<<'\n';
}

struct Counts { size_t tried=0,survive=0,distinct=0,groups=0; };
constexpr Group special={507852,2097100,112};
struct Trial {
    Counts normal,exceptional;
    Book book;
    void check(const Family& h) {
        if (!book.solve(h,3)) {
            describe(h);
            throw runtime_error("uncovered three-centre family");
        }
    }
    void glue(Group key,const Options& options,bool quotient=true) {
        auto [l,x,h]=key;
        auto& ledger=key==special ? exceptional : normal;
        ++ledger.groups;
        Labels unmarked=seq(127^h);
        array<Labels,7> common;
        for(int i:unmarked) common[i]=ordered(neigh(l,i),neigh(x,i));
        tuple<size_t,int,int> best{size_t(-1),-1,-1};
        for(int y:unmarked) for(int z:unmarked) if(y<z) {
            size_t n=images(6-common[y].size(),6-common[z].size()).size();
            best=min(best,make_tuple(n*options.at(y).size()*options.at(z).size(),y,z));
        }
        auto [count,y,z]=best;
        if(key==special) {y=0;z=3;}
        ensure(y>=0&&z>=0,"choose unmarked pair");
        bool reduce=key==special && quotient;
        auto side=common[y];
        int a=6-int(side.size()),b=6-int(common[z].size());
        if (reduce) ensure(a==2 && b==2,"swap domains");
        for(int j=0;j<a;++j) side.push_back(8+j);
        auto left=extend(y,z,side,options.at(y),reduce);
        Family centre=star(7,l,{0,1,2,3,4,5,6});
        set<Family> atlas;
        for(auto extra:images(a,b)) {
            Labels v=common[z];v.insert(v.end(),extra.begin(),extra.end());
            auto right=extend(z,y,v,options.at(z),reduce);
            // Join on the common-star signature rather than comparing completed systems.
            map<Row,vector<const Extension*>> compat;
            for(auto& r:right) compat[r.joint].push_back(&r);
            ledger.tried+=left.size()*right.size();
            for(auto& p:left) for(auto r:compat[p.joint]) {
                bool bad=false;
                for(int i:unmarked)
                    if(popcount(neigh(x,i)|bit(7)|p.adj[i]|r->adj[i])>7) {bad=true;break;}
                if(bad) continue;
                ++ledger.survive;
                Family f=centre;
                f.insert(f.end(),p.h.begin(),p.h.end());
                f.insert(f.end(),r->h.begin(),r->h.end());
                atlas.insert(canonical(f,{7,y,z}));
            }
        }
        for(const Family& f:atlas) check(f);
        ledger.distinct+=atlas.size();
    }
};

// Claim 7b starts from the three-tip case of Claim 5. Derive
// the eighteen pairs again using nothing except full-support seven links
// and direct packing and covering on the two stars.
using Low = tuple<unsigned,int,unsigned>;
using LowFinal = tuple<unsigned,int,unsigned,int,string,unsigned,int>;
using Families = array<vector<unsigned>,7>;

Families by_tips(istream& stream,set<unsigned>& good) {
    Families out;
    unsigned g;
    while(stream>>g) {
        ensure(g && g<=sevenMask && good.insert(g).second,"invalid link set");
        unsigned t=g>>15;
        if(t+1==bit(popcount(t))) out[popcount(t)].push_back(g&six);
    }
    ensure(stream.eof() && good.size()==160241,"link set size");
    for(auto& a:out) sort(a.begin(),a.end());
    return out;
}
set<Low> low_seeds(const Families& f) {
    set<Low> survivors;
    int types=0;
    Book book;
    for(unsigned b:f[3]) {
        Labels v={0,1,2,3,4,5};
        unsigned best=b;
        do {
            if(v[0]<3 && v[1]<3 && v[2]<3)
                best=min(best,permute(b,v));
        } while(next_permutation(v.begin(),v.end()));
        if(b!=best) continue;
        ++types;
        for(int t:{3,4,5,8}) for(unsigned missing:{0u,1u,2u,4u}) {
            unsigned base=permute(63^missing,{0,1,2,t==8 ? 6 : t});
            Family h=star(7,b|(7u<<15),{0,1,2,3,4,5,6});
            auto m=star(6,63^missing,{0,1,2,t});
            h.insert(h.end(),m.begin(),m.end());
            if(!book.solve(canonical(h,{7,6}),2))
                survivors.emplace(b,t==8 ? 6 : t,base);
        }
    }
    cout<<"Low link types "<<types<<" placements "<<book.attempts<<" retained "<<survivors.size()<<'\n';
    ensure(types==85 && book.attempts==1360 && survivors.size()==18,"Claim 5 count");
    return survivors;
}

unsigned restriction(unsigned g,const Labels& v) {
    unsigned out=0;
    for(int j=1;j<int(v.size());++j) for(int i=0;i<j;++i)
        if(g&edge(v[i],v[j])) out|=edge(i,j);
    return out;
}
set<LowFinal> one_low(Trial& t,const Families& f,const set<Low>& seeds) {
    set<LowFinal> result;
    size_t pairs=0;
    for(auto [b0,tag,base]:seeds) {
        int z=tag==3 ? 4 : 3;
        unsigned l=b0|(7u<<15);
        unsigned r=neigh(l,z);
        unsigned domain=63^bit(z);
        ensure(!(r&~domain),"low position cannot be a tip here");
        auto old=star(7,l,{0,1,2,3,4,5,6});
        auto low=star(6,base,{0,1,2,3,4,5,8});
        old.insert(old.end(),low.begin(),low.end());
        for(unsigned s=0;s<64;++s) if(!(r&~s) && !(s&~domain)) {
            Labels shared=ordered(r,s), left=ordered(s,127^bit(z));
            copy(shared.begin(),shared.end(),left.begin());
            unsigned a=restriction(l,left);
            for(unsigned b:f[popcount(r)]) {
                ++pairs;
                if(seven::reducible(a,b,popcount(r),popcount(s))) continue;
                // The old extra has label 8 only when it lies outside N[x].
                // Equality to a fresh label is then tried at every slot.
                // With an internal extra all fresh points are genuinely new.
                int m=int(shared.size());
                for(int match=m;match<=(tag==6 ? 6 : m);++match) {
                    Labels v=shared;
                    int next=9;
                    for(int i=m;i<6;++i) v.push_back(tag==6 && i==match ? 8 : next++);
                    auto h=old;
                    auto last=star(z,b,v);
                    h.insert(h.end(),last.begin(),last.end());
                    t.check(canonical(h,{7,6,z}));
                    result.emplace(b0,tag,base,z,digits(shared),b,match);
                }
            }
        }
    }
    cout<<"Low pair tests "<<pairs<<" systems "<<result.size()<<'\n';
    ensure(pairs==139196 && result.size()==116,"Claim 7b counts");
    return result;
}



void compare_original(string dir,const Board& regenerated,const set<unsigned>& links7,
                      const set<Low>& seeds,const set<LowFinal>& ends) {
    ifstream links(dir+"/seven.txt"), good(dir+"/stars.txt");
    ifstream low(dir+"/low.txt"), high(dir+"/with_five.txt");
    ensure(links && good && low && high,"cannot open comparison data");
    ensure(regenerated==read_board(links),"different link lists");
    set<unsigned> old_links;
    by_tips(good,old_links);
    ensure(old_links==links7,"different seven-point links");
    set<Low> old;
    string line;
    while(getline(low,line)) {
        istringstream row(line);
        unsigned a=0,c=0;int tag=0;
        ensure(bool(row>>a>>tag>>c) && old.emplace(a,tag,c).second,"low comparison data");
        row>>ws;
        ensure(row.eof(),"extra low data");
    }
    ensure(old==seeds,"different low seeds");
    set<LowFinal> final;
    while(getline(high,line)) {
        istringstream row(line);
        unsigned a=0,c=0,g=0; int tag=0,z=0,m=0; string common;
        ensure(bool(row>>a>>tag>>c>>z>>common>>g>>m) &&
               final.emplace(a,tag,c,z,common,g,m).second,"comparison record");
        row>>ws;
        ensure(row.eof(),"extra comparison data");
    }
    ensure(final==ends,"different low systems");
    cout<<"PASS comparison of regenerated lists and both low tables\n";
}

void controls() {
    // Paid spokes alone can hit every row while still missing a mandatory exterior base.
    Row a=bit(0),b=bit(1),d=bit(3),e=bit(4),f=bit(5);
    Family h{a|d|e,b|d|f};
    Witness good{h,{d|e,d|f}};
    ensure(valid(h,3,good),"control witness");
    ensure(!valid(h,3,{h,{a|d,b|f}}),"accepted uncovered exterior bases");
    ensure(!valid(h,3,{{h[0]},{d|e}}),"accepted unpaid star row");
    ensure(!valid(h,3,{{h[0]},{d|e,d|f,a|b}}),"accepted excess cost");
    ensure(!valid(h,3,{{h[0],a|e|f},{d|e,d|f,e|f}}),"accepted absent packing row");
    Family collision{a|d|e,b|d|e};
    ensure(!valid(collision,3,{collision,{d|e}}),"accepted repeated pair");
    ensure(!valid(h,3,{}),"accepted empty packing");
    ensure(!valid(h,3,{h,{d|e,d|f,a}}),"accepted malformed payment");
    cout<<"PASS seven altered witnesses rejected\n";
}
int main(int argc,char** argv) try {
    ensure(argc==3 || (argc==5 && string(argv[3])=="--compare"),
           "usage: reassemble good.txt lists.txt [--compare original_build_dir]");
    controls();
    ifstream a(argv[1]),b(argv[2]);
    ensure(a && b,"missing input");
    set<unsigned> links7;
    Families f=by_tips(a,links7);
    Board lists=read_board(b);
    size_t entries=0;
    for(const auto& [key,sets]:lists)
        for(const auto& [y,options]:sets) entries+=options.size();
    ensure(lists.size()==106 && entries==39293,"list size");
    Trial t;
    for(const auto& [key,sets]:lists) t.glue(key,sets);
    auto n=t.normal;
    auto e=t.exceptional;
    ensure(n.groups==105 && n.tried==142363 && n.survive==72098 && n.distinct==39832,"ordinary gluing");
    ensure(e.groups==1 && e.survive==12368 && e.distinct==11280,"exceptional gluing");
    cout<<"Ordinary "<<n.survive<<" gluings, "<<n.distinct<<" families\n";
    cout<<"Exceptional "<<e.survive<<" gluings, "<<e.distinct<<" families\n";
    set<Low> seeds=low_seeds(f);
    set<LowFinal> ends=one_low(t,f,seeds);
    ensure(t.book.attempts==51228,"terminal total");
    cout<<"PASS "<<t.book.attempts<<" terminal checks with "<<t.book.proofs.size()
        <<" newly constructed packing and payment certificates\n";
    // No quotient by private permutations in this second run.
    Trial unfiltered;
    unfiltered.glue(special,lists.at(special),false);
    auto all=unfiltered.exceptional;
    ensure(all.tried==2195200 && all.survive==41792 && all.distinct==20896
        && unfiltered.book.attempts==all.distinct,"unquotiented check");
    cout<<"PASS without the swap reduction, "<<all.tried<<" trials, "
        <<all.survive<<" gluings, "<<all.distinct<<" families\n";
    if(argc==5) compare_original(argv[4],lists,links7,seeds,ends);
    return 0;
} catch(const exception& e) {
    cerr<<"FAIL "<<e.what()<<'\n';
    return 1;
}
