// Two adjacent seven-valent points. Vertices 0..5 are local to each side.
// Only positions 0..s-1 are shared. 0..c-1 are tips of the common pair.
// Each successful test rechecks a packing and its cover on the input rows.
#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

using Mask = std::uint32_t;
using Order = std::array<int,7>;
using List = std::vector<Mask>;
constexpr Mask all6 = (1u<<15)-1, all7 = (1u<<21)-1;
inline void require(bool b, const char* message) {
    if (!b) throw std::runtime_error(message);
}
constexpr Mask bit(int j) { return 1u<<j; }
constexpr int sizeOf(Mask v) { return std::popcount(v); }
constexpr int low(Mask v) { return std::countr_zero(v); }
constexpr Mask edge(int i,int j) {
    return i<j ? bit(j*(j-1)/2+i) : bit(i*(i-1)/2+j);
}
struct Graphs {
    Mask clique[128]{}, incident[7]{}, ends[1u<<15]{}, cover[1u<<15]{};
    int left[21]{}, right[21]{};
    List match[1u<<15], links[7], full;

    explicit Graphs(const std::string& path) {
        for(int j=0;j<7;j++) for(int i=0;i<j;i++) {
            Mask e=edge(i,j);
            left[low(e)]=i; right[low(e)]=j;
            incident[i]|=e; incident[j]|=e;
            for(Mask V=0;V<128;V++)
                if((V&bit(i))&&(V&bit(j))) clique[V]|=e;
        }
        // Minimum vertex covers of all six-position graphs.
        List pool={0};
        for(Mask H=1;H<=all6;H++) {
            int k=low(H),i=left[k],j=right[k];
            ends[H]=ends[H&(H-1)]|bit(i)|bit(j);
            if(sizeOf(ends[H])==2*sizeOf(H)) pool.push_back(H);
            Mask a=cover[H&~incident[i]]|bit(i);
            Mask b=cover[H&~incident[j]]|bit(j);
            cover[H]=sizeOf(a)<=sizeOf(b)?a:b;
            require(!(H&clique[63^cover[H]]),"bad vertex cover");
        }

        for(Mask H=0;H<=all6;H++)
            for(auto it=pool.rbegin();it!=pool.rend();it++)
                if(!(*it&~H)) match[H].push_back(*it);
        std::ifstream in(path);
        for(Mask L;in>>L;) {
            require(L<=all7&&(full.empty()||L>full.back()),"star file order");
            full.push_back(L);
            int c=sizeOf(L>>15);
            if((L>>15)==bit(c)-1) links[c].push_back(L&all6);
        }
        require(in.eof()&&full.size()==160241,"star file incomplete");
    }
    Mask permute(Mask G,const Order& p) const {
        Mask H=0;
        for(;G;G&=G-1) {
            int k=low(G);
            H|=edge(p[left[k]],p[right[k]]);
        }
        return H;
    }
    // A, B are the two links without the other center. M, N are the
    // selected bases. "join" is zero or the tip of a third kind of row.
    // The pair of centers is bought precisely when uv is true.
    bool check(Mask A,Mask B,Mask R,Mask same,Mask M,Mask N,Mask join,
               Mask extra,Mask paidA,Mask paidB,bool uv) const {
        require(!(M&~A)&&!(N&~B)&&!(M&N&same),"packing bases");
        require(sizeOf(ends[M])==2*sizeOf(M)&&sizeOf(ends[N])==2*sizeOf(N),
                "not a matching");
        require(sizeOf(join)<=1&&!(join&~R)&&!(join&(ends[M]|ends[N])),
                "invalid common row");
        require(!(extra&~same)&&!(paidA&~63u)&&!(paidB&~63u),"label out of range");
        int paid=sizeOf(M)+sizeOf(N)+sizeOf(extra)+sizeOf(paidA)+sizeOf(paidB)+uv;
        int packed=sizeOf(M)+sizeOf(N)+sizeOf(join);
        require(packed>0&&paid<=2*packed,"cover budget");
        require(uv||!(R&~(paidA|paidB)),"unhit common row");
        require(!(A&clique[63^paidA]&~(M|(N&same)|extra)),"unhit A row");
        require(!(B&clique[63^paidB]&~(N|(M&same)|extra)),"unhit B row");
        return true;
    }

    bool reduce(Mask A,Mask B,int c,int s) const {
        require(0<c&&c<=s&&s<=6&&A<=all6&&B<=all6,"root labels");
        Mask R=bit(c)-1, same=clique[bit(s)-1];
        for(Mask M:match[A]) for(Mask N:match[B]) {
            if(M&N&same) continue;
            Mask free=R&~(ends[M]|ends[N]),join=free&-free;
            int k=sizeOf(M)+sizeOf(N)+2*(join!=0);
            if(!k) continue;
            Mask a=A&~(M|(N&same)),b=B&~(N|(M&same));
            int r=sizeOf(cover[a]),q=sizeOf(cover[b]);
            if(k>=r+q+1) return check(A,B,R,same,M,N,join,0,cover[a],cover[b],true);
            if(k<r||k<q||k<r+q-sizeOf(a&b&same)) continue;
            for(Mask X=0;X<64;X++) {
                Mask extra=a&clique[X];
                if(extra&~(b&same)) continue;
                Mask f=b&~extra,Y=R&X;
                int left=k-sizeOf(63^X)-sizeOf(extra);
                if(left>=1+sizeOf(cover[f]))
                    return check(A,B,R,same,M,N,join,extra,63^X,cover[f],true);
                Mask rest=cover[f&clique[63^Y]]|Y;
                if(left>=sizeOf(rest))
                    return check(A,B,R,same,M,N,join,extra,63^X,rest,false);
            }
        }
        // No inference of nonexistence. A miss goes on to a larger test.
        return false;
    }
};
