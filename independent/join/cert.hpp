#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

// The terminal search sees only explicit local triples. A row is a
// 16-bit vertex set. The centres occupy the first two or three bits.
namespace localproof {
using namespace std;
using Row = unsigned;
using Mask = uint64_t;
using Family = vector<Row>;
inline void ensure(bool b, const string& msg) {
    if (!b) throw runtime_error(msg);
}
inline Row bit(int i) {
    if (i<0 || i>=16) throw runtime_error("point out of range");
    return 1u<<i;
}
inline Row lowbit(Row x) { return x & (0u-x); }
inline void normalize(Family& v) {
    sort(v.begin(),v.end());
    v.erase(unique(v.begin(),v.end()),v.end());
}
struct Witness {
    Family pack, pay;
};
// Independent check. No use of the incidence masks or search recursion.
inline bool valid(const Family& h, int k, const Witness& w) {
    if (w.pack.empty() || w.pay.size()>2*w.pack.size()) return false;
    Row centre=bit(k)-1;
    for (Row e:w.pay) if (popcount(e)!=2 || e>=bit(15)*2) return false;
    for (size_t i=0;i<w.pack.size();++i) {
        Row a=w.pack[i];
        if (!(a&centre) || find(h.begin(),h.end(),a)==h.end()) return false;
        for (size_t j=0;j<i;++j) if (popcount(a&w.pack[j])>1) return false;
        Row b=a&~centre;
        if (popcount(b)==2 && find(w.pay.begin(),w.pay.end(),b)==w.pay.end()) return false;
    }
    for (Row a:h) {
        if (a>65535 || popcount(a)!=3 || !(a&centre)) return false;
        bool paid=false;
        for (Row e:w.pay) if ((e&a)==e) { paid=true; break; }
        if (!paid) return false;
    }
    return true;
}

struct Search {
    const Family& h;
    int k;
    Mask full;
    vector<Mask> compat;
    vector<array<Row,3>> choices;
    array<Mask,256> hit{};
    Witness answer;
    uint64_t leaves=0;
    static int idx(Row e) {return 16*countr_zero(e)+countr_zero(e^lowbit(e));}
    explicit Search(const Family& rows,int centres):h(rows),k(centres),compat(h.size()),choices(h.size()) {
        ensure(h.size()>0 && h.size()<=63 && k>=2 && k<=3,"invalid instance");
        full=(Mask(1)<<h.size())-1;
        for (unsigned i=0;i<h.size();++i) {
            Row t=h[i];
            ensure(t<65536 && popcount(t)==3 && (t&(bit(k)-1)),"invalid row");
            int j=0;
            for (Row r=t;r;r&=r-1) {
                Row e=t^lowbit(r);
                choices[i][j++]=e;
                hit[idx(e)]|=Mask(1)<<i;
            }
            for(unsigned a=0;a<h.size();++a)
                if (popcount(t&h[a])<2) compat[i]|=Mask(1)<<a;
        }
    }
    // A lower bound from greedily picking disjoint sets of possible payments.
    int lower(Mask rest) const {
        int count=0;
        while(rest) {
            ++count;
            int i=countr_zero(rest);
            rest&=compat[i];
        }
        return count;
    }
    bool cover(Mask rest,int funds) {
        if (!rest) return true;
        if (funds<=0 || lower(rest)>funds) return false;
        int pivot=-1,small=1000;
        for (Mask t=rest;t;t&=t-1) {
            int i=countr_zero(t),score=0;
            for (auto e:choices[i]) score+=popcount(rest&hit[idx(e)]);
            if (score<small) {small=score;pivot=i;}
        }
        auto es=choices[pivot];
        sort(es.begin(),es.end(),[&](Row a,Row b){
            int x=popcount(rest&hit[idx(a)]), y=popcount(rest&hit[idx(b)]);
            return x>y || (x==y && a<b);
        });
        Mask tried=0;
        for (Row e:es) {
            Mask take=hit[idx(e)]&rest;
            // Each pair hits the pivot. Other hits of two such pairs cannot overlap.
            if (!(take&~tried)) continue;
            tried|=take;
            answer.pay.push_back(e);
            if (cover(rest^take,funds-1)) return true;
            answer.pay.pop_back();
        }
        return false;
    }
    bool pack(Mask cand,Mask rest,int funds,int need) {
        if (!need) {
            ++leaves;
            return cover(rest,funds);
        }
        if (popcount(cand)<need) return false;
        // Each selected row uses two different incident pairs per centre it contains.
        array<Row,3> adj{};
        for (Mask a=cand;a;a&=a-1) {
            Row r=h[countr_zero(a)];
            for (int j=0;j<k;++j) if (r&bit(j)) adj[j]|=r^bit(j);
        }
        int upper=0;
        for (int j=0;j<k;j++) upper+=popcount(adj[j])/2;
        if (upper<need) return false;
        for (;popcount(cand)>=need;) {
            int i=countr_zero(cand);
            cand&=cand-1;
            Row outside=h[i]&~(bit(k)-1);
            bool pay=popcount(outside)==2;
            answer.pack.push_back(h[i]);
            if (pay) answer.pay.push_back(outside);
            Mask remains=pay ? rest&~hit[idx(outside)] : rest;
            if (pack(cand&compat[i],remains,funds+2-int(pay),need-1)) return true;
            if (pay) answer.pay.pop_back();
            answer.pack.pop_back();
        }
        return false;
    }
    bool find_one() {
        for(int p=k*3;p>=1;--p)
            if (pack(full,full,0,p)) {
                ensure(valid(h,k,answer),"bad independently checked witness");
                return true;
            }
        return false;
    }
};
// Reuse one successful certificate whenever the full verification passes again.
struct Book {
    vector<Witness> proofs;
    uint64_t attempts=0,leaves=0;
    bool solve(const Family& h,int k) {
        ++attempts;
        for(auto it=proofs.rbegin();it!=proofs.rend();++it) {
            if (valid(h,k,*it)) return true;
        }
        Search s(h,k);
        bool found=s.find_one();
        leaves+=s.leaves;
        if(found) proofs.push_back(s.answer);
        return found;
    }
};
} // namespace localproof
