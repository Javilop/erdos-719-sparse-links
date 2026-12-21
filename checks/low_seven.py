"""Independent direct pair-cover checks for adjoining a low point to a seven."""
from itertools import permutations,product
from functools import lru_cache
from collections import defaultdict, Counter
from stars import stars,units,ends,clique,support,matching

def transforms(c):
    for p,q in product(permutations(range(c)),permutations(range(c,6))):
        labels=p+q
        yield [(1<<i,clique[(1<<labels[x])|(1<<labels[y])])
               for i,(x,y) in enumerate([(a,b) for b in range(6) for a in range(b)])]

def orbits(c,stars):
    W={g&32767 for g in stars if g>>15==(1<<c)-1}
    maps=list(transforms(c))
    for g in sorted(W):
        if g in W:
            yield g
            for f in maps:
                W.discard(sum(h for j,h in f if g&j))

@lru_cache(maxsize=1024)
def packs(g):
    S=[(0,0)]
    for e in units(g):
        v=ends[e.bit_length()-1]
        S += [(m|e,t|v) for m,t in S if not t&v]
    return sorted(S,key=lambda t:-t[0].bit_count())

def covered(R,A,B):
    # Bits 0 to 20 mark outer bases. Spokes from the first and second
    # centers start at bits 21 and 28, respectively. Their common pair is 35.
    H=[(1<<35)|(e<<21)|(e<<28) for e in units(R)]
    H.extend(f|(ends[f.bit_length()-1]<<offset)
             for g,offset in ((A,21),(B,28)) for f in units(g))
    copies=defaultdict(int)
    for i,T in enumerate(H):
        for e in units(T):
            copies[e] |= 1<<i
    def search(rows,k):
        if not rows:return True
        if not k:return False
        T=H[(rows&-rows).bit_length()-1]
        return any(search(rows&~copies[e],k-1) for e in units(T))
    for (m,x),(n,y) in product(packs(A),packs(B)):
        if m&n:continue
        F=m|n
        budget=F.bit_count()+(2 if R&~(x|y) else 0)
        if not budget:continue
        unpaid=(1<<len(H))-1
        for e in units(F):
            unpaid &= ~copies[e]
        if search(unpaid,budget):return True
    return False

def run(full):
    expected={(5,3):(85,1360,18,8), (5,4):(169,1690,7,4),
              (6,4):(169,5070,7,7), (6,5):(128,3328,0,0)}
    remaining=[]
    for d,c in expected:
        r=(1<<c)-1
        roots=tests=bad=0
        bad_roots=set()
        for B in orbits(c,full):
            roots+=1
            for t in (range(c,7) if d==c+2 else [c]):
                for m,_ in packs(clique[r]):
                    A=clique[r|(1<<t if d==c+2 else 0)]^m
                    cross=clique[63]^clique[r]^clique[63^r]
                    tests+=1
                    if covered(r,A,B):
                        continue
                    bad+=1
                    bad_roots.add(B)
                    if B&cross!=cross:
                        raise ValueError("missing cross edge", d,c,t,A,B)
                    if d==6 and not (c==4 and t==6 and
                        (not m or (m.bit_count()==2 and (B&clique[r])==m))):
                        raise ValueError("unexpected six", d,c,t,A,B)
                    if (d,c)==(5,3):
                        remaining.append((B,t,A))
        result=roots,tests,bad,len(bad_roots)
        print("low-seven",d,c,result,flush=True)
        if result!=expected[d,c]:
            raise ValueError("counts",d,c)
    return sorted(remaining)

if __name__=="__main__":
    import sys
    with open(sys.argv[1]) as fp:
        valid=list(map(int,fp))
    with open(sys.argv[2],"w") as fp:
        for B,t,A in run(valid):
            print(B,t,A,file=fp)
