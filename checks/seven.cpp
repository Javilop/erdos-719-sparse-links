// Joint link (L) and induced shadow (X) at a seven with no low neighbor.
#include "pairs.hpp"

struct Seven {
    Graphs g;
    struct Side {
        int c,s;
        Mask A,X;
        Order order;
    };
    using Key = std::tuple<int,int,Mask,Mask>;
    // This cache stores only necessary conditions. Even if one request
    // succeeds, all candidate links are regenerated in the final pass.
    std::map<Key,List> requirements;
    std::ofstream out;
    int orbits=0,supported=0,assignments=0;
    explicit Seven(const char* stars,const char* result):g(stars),out(result){}

    Side side(Mask L,Mask X,int y) const {
        int c=sizeOf(L&g.incident[y]),s=sizeOf(X&g.incident[y]);
        int i=0,j=c,k=s;
        Order o{},p{};
        for(int w=0;w<7;w++) {
            if(w==y) o[6]=w;
            else if(L&edge(w,y)) o[i++]=w;
            else if(X&edge(w,y)) o[j++]=w;
            else o[k++]=w;
        }
        for(int t=0;t<7;t++) p[o[t]]=t;
        Mask a=g.permute(L,p),h=g.permute(X,p);
        require((a>>15)==bit(c)-1&&(h>>15)==bit(s)-1,"root normalization");
        return {c,s,a&all6,h&all6,o};
    }

    // Labels i<s have two center neighbors. Any edge in the other link B
    // from i to a fresh position consumes one further degree there.
    Mask necessary(const Side& z,Mask B) const {
        Mask shared=g.clique[bit(z.s)-1];
        if(B&shared&~z.X) return 127; // contradicts the induced shadow
        Mask marks=0;
        for(int i=0;i<z.s;i++) {
            int d=2+sizeOf(z.X&g.incident[i])+sizeOf(B&~shared&g.incident[i]);
            if(d>7||(z.s==6&&d==7)) marks|=bit(i);
        }
        return marks;
    }
    const List& needs(const Side& z) {
        Key key={z.c,z.s,z.A,z.X};
        auto [found,fresh]=requirements.try_emplace(key);
        List& mins=found->second;
        if(!fresh) return mins;
        for(Mask B:g.links[z.c]) {
            Mask marks=necessary(z,B);
            if(sizeOf(marks)>3) continue;
            bool known=false;
            for(Mask a:mins) if(!(a&~marks)) { known=true; break; }
            if(known||g.reduce(z.A,B,z.c,z.s)) continue;
            mins.push_back(marks);
            if(!marks) break;
        }
        return mins;
    }

    Mask local(const Side& z,Mask marked) const {
        Mask h=0;
        for(int i=0;i<z.s;i++) if(bit(z.order[i])&marked) h|=bit(i);
        return h;
    }
    void inspect(Mask L,Mask X) {
        ++orbits;
        std::array<Side,7> sides{};
        for(int i=0;i<7;i++) sides[i]=side(L,X,i);
        int n=0;
        // List all triples of marks, including positions marked only as padding.
        for(Mask H=1;H<128;H++) if(sizeOf(H)==3) {
            bool ok=true;
            for(int i=0;i<7;i++) if(!(H&bit(i))) {
                auto& z=sides[i];
                auto& a=needs(z);
                Mask h=local(z,H);
                if(std::none_of(a.begin(),a.end(),[&](Mask v){return !(v&~h);})) {
                    ok=false;break;
                }
            }
            if(!ok) continue;
            ++assignments; ++n;
            out<<"group "<<L<<" "<<X<<" "<<H<<"\n";
            for(int i=0;i<7;i++) if(!(H&bit(i))) {
                auto& z=sides[i];
                int live=0;
                for(Mask B:g.links[z.c]) {
                    if(necessary(z,B)&~local(z,H)) continue;
                    if(g.reduce(z.A,B,z.c,z.s)) continue;
                    ++live;
                    out<<"link "<<i<<" ";
                    for(int t=0;t<z.s;t++) out<<z.order[t];
                    out<<" "<<B<<"\n";
                }
                require(live>0,"empty marked group");
            }
        }
        if(n) ++supported;
    }
    bool tooManyTwins(Mask X) const {
        int n=0;
        for(int i=0;i<7;i++) n+=(sizeOf(X&g.incident[i])==6);
        // Two unmarked universal points together with x give three full twins.
        return n>=5;
    }

    void run() {
        std::vector<bool> seen(all7+1);
        for(Mask L:g.full) {
            if(seen[L]||tooManyTwins(L)) continue;
            Order p{0,1,2,3,4,5,6};
            std::vector<Order> stabilizer;
            do {
                Mask B=g.permute(L,p);
                seen[B]=true;
                if(B==L) stabilizer.push_back(p);
            } while(std::next_permutation(p.begin(),p.end()));
            Mask missing=all7^L;
            for(Mask added=missing;;added=(added-1)&missing) {
                Mask X=L|added;
                if(!tooManyTwins(X)) {
                    bool canonical=true;
                    for(auto& q:stabilizer) if(g.permute(X,q)<X){canonical=false;break;}
                    if(canonical) inspect(L,X);
                }
                if(!added) break;
            }
        }
        out.close();
        require(out.good(),"output error");
        std::cout<<"orbits "<<orbits<<" with marks "<<supported
                 <<" assignments "<<assignments<<"\n";
        require(orbits==6237&&supported==70&&assignments==106,"orbit counts");
    }
};
int main(int argc,char** argv){
    require(argc==3,"usage: seven stars.txt result.txt");
    Seven check(argv[1],argv[2]);
    check.run();
}
