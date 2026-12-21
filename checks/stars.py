"""Independent star test by a union of binary intervals. Python 3.10+."""
from itertools import combinations as choose
from collections import Counter
import sys
pts = range(7)
edge = [(i,j) for j in pts for i in range(j)]
ends = [(1<<i)|(1<<j) for i,j in edge]
def units(word):
    while word:
        yield word & -word
        word &= word-1
def support(g):
    v=0
    for b in units(g):
        v |= ends[b.bit_length()-1]
    return v
clique = [sum(1<<k for k,t in enumerate(ends) if not t&~s) for s in range(128)]
def matching(g):
    return support(g).bit_count()==2*g.bit_count()
def tests():
    for nz in range(1,4):
        for B in choose(range(21),nz):
            m=sum(1<<j for j in B)
            if not matching(m):
                continue
            for z in choose(pts,nz):
                s=sum(1<<i for i in z)
                yield m,(clique[127^support(m)]|(~clique[127^s]&clique[127]))&~m
def stars():
    # The bit for graph G has position G. Every union of M and a subset
    # of the optional edges is reducible with matching M and paid spokes Z.
    reducible=1
    for m,optional in tests():
        bits=1
        for b in units(optional):
            bits |= bits<<b
        reducible |= bits<<m
    out=[]
    counts=Counter()
    for j,x in enumerate(reducible.to_bytes(1<<18,'little')):
        for b in units(255-x):
            g=(j<<3)+(b.bit_length()-1)
            v=support(g)
            counts[v.bit_count()]+=1
            if v==127:
                out.append(g)
            elif v.bit_count()<5 or not matching(clique[v]^g):
                raise ValueError(g)
    print("Nonempty unreduced stars by support",sorted(counts.items()))
    return out
if __name__=="__main__":
    valid=stars()
    if len(sys.argv)>1:
        with open(sys.argv[1]) as inp:
            assert valid==[g for g in map(int,inp) if support(g)==127]
        print('identical full masks')
