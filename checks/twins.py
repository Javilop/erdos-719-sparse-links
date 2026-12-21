"""Three points have the same closed eight-point neighborhood. Python 3.10+."""
from itertools import permutations, combinations_with_replacement, product
from collections import defaultdict
from stars import stars,units,clique

def shapes():
    # Coordinates stand for pairs XY, XZ, YZ. Every permutation of these
    # coordinates is induced by a permutation of the private points.
    for S in combinations_with_replacement(range(8),5):
        if any(tuple(sorted(sum(((x>>p[i])&1)<<i for i in range(3)) for x in S)) < S
               for p in permutations(range(3))):
            continue
        yield [sum(((x>>i)&1)<<j for j,x in enumerate(S)) for i in range(3)]

def minimal(H):
    return [g for g in H if all(h&g!=h for h in H if h!=g)]

def verify(R,A,B,C):
    # For each choice of three different cross tips the eligible bases
    # must avoid the two tips of their own private point.
    choices=[(clique[31^x^y],clique[31^x^z],clique[31^y^z])
             for x in units(R[0]) for y in units(R[1]&~x)
             for z in units(R[2]&~(x|y))]
    # A third graph avoids G iff it admits none of the bases in G.
    avoids=[any(not (g&h) for h in C) for g in range(1024)]
    for a,b in product(A,B):
        ok=0
        for i,j,k in choices:
            # Enumerate the first two assigned bases directly.
            for e in units(a&i):
                for f in units(b&j&~e):
                    ok |= k&~(e|f)
            if not avoids[ok]:
                break
        else:
            raise ValueError(R,a,b,next(h for h in C if not h&ok))

def twins(valid):
    graphs=defaultdict(list)
    for g in valid:
        graphs[g>>10].append(g&1023)
    groups=0
    count=0
    for x,y,z in shapes():
        for h in (0,1):
            A,B,C=[graphs[s|(t<<5)|(h<<10)] for s,t in [(x,y),(x,z),(y,z)]]
            if not A or not B or not C:
                continue
            groups+=1
            X,Y,Z=map(minimal,(A,B,C))
            count+=len(X)*len(Y)*len(Z)
            verify((x,y,z),X,Y,Z)
    print("verified shape groups and minimal triples",groups,count)
if __name__=="__main__":
    twins(stars())
