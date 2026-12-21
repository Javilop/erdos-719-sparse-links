// An adjacent five and eight. Compile with c++ -std=c++20 -O2.
#include <algorithm>
#include <bit>
#include <cstdio>
#include <vector>
using namespace std;

using Mask=unsigned;
constexpr Mask all=(1u<<21)-1;
constexpr Mask initial(int n){return (1u<<n)-1;}
int size(Mask X){return popcount(X);}
Mask inside[128], incident[7];
unsigned char beta[all+1], visited[all+1];
struct Matching { Mask edges, vertices; };
vector<Matching> matchings{{0,0}};

void init(){
    Mask ends[21];
    int k=0;
    for(Mask V=1;V<128;V++)if(size(V)==2){
        Mask e=1u<<k;
        ends[k++]=V;
        for(int i=0;i<7;i++)if((V>>i)&1)incident[i]|=e;
        for(Mask S=0;S<128;S++)if(!(V&~S))inside[S]|=e;
        for(int i=int(matchings.size())-1;i>=0;i--){
            auto [F,W]=matchings[i];
            if(!(V&W))matchings.push_back({F|e,W|V});
        }
    }
    for(Mask B=1;B<=all;B++){
        Mask e=ends[countr_zero(B)];
        int i=countr_zero(e), j=countr_zero(e&(e-1));
        beta[B]=1+min(beta[B&~incident[i]],beta[B&~incident[j]]);
    }
}

Mask A, tips, common;
int cases, witnesses;
vector<Matching> leftSide;

bool prove(Mask B){
    if(visited[B])return true;
    visited[B]=1;
    // A vertex of link degree at most one also fails in all subgraphs.
    for(int i=0;i<7;i++)
        if(size(B&incident[i])+int((tips>>i)&1)<2)return true;
    cases++;
    for(auto [N,V]:matchings)if(!(N&~B))
    for(auto [M,W]:leftSide)if(!(M&N&common)){
        int budget=size(M)+size(N)+((tips&~(V|W))?2:0);
        if(!budget)continue;
        Mask a=A&~M&~(N&common), b=B&~N&~(M&common);
        for(Mask X=0;X<16;X++){
            Mask E=a&inside[X], K=b&~(E&common), Y=X&tips;
            int extra=min(1+beta[K],size(Y)+beta[K&inside[127^Y]]);
            if(4-size(X)+size(E)+extra>budget)continue;
            // All subgraphs retaining N inherit the same successful witness.
            witnesses++;
            for(Mask w=N;w;w&=w-1)if(!prove(B^(w&-w)))return false;
            return true;
        }
    }
    printf("No certificate at A=%u B=%u R=%u shared=%u\n",A,B,tips,common);
    return false;
}

int main(){
    init();
    if(matchings.size()!=232)return 1;
    for(int c=3;c<=4;c++)for(int s=c;s<=4;s++)for(Mask del:{0u,1u,33u}){
        if((c==3&&del==33)||(s==4&&!del))continue;
        tips=initial(c);
        common=inside[initial(s)];
        A=63^del;
        leftSide.clear();
        for(auto M:matchings)if(!(M.edges&~A))leftSide.push_back(M);
        auto legal=[&](Mask B){
            for(int i=0;i<c;i++){
                Mask I=incident[i];
                int d=2+size(A&I)+size(B&I)-size(A&B&I&common);
                if(d<=7)return true;
            }
            return false;
        };
        fill(visited,visited+all+1,0);
        int maximal=0;
        cases=witnesses=0;
        for(Mask B=0;B<=all;B++)if(legal(B)){
            Mask w=all^B;
            for(;w;w&=w-1)if(legal(B|(w&-w)))break;
            if(w)continue;
            maximal++;
            if(!prove(B))return 2;
        }
        printf("c=%d s=%d A=%u maximal=%d tests=%d passed=%d\n",
               c,s,A,maximal,cases,witnesses);
        if(!maximal||!cases||witnesses!=cases)return 3;
    }
}
