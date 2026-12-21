"""Verify three-center certificates for every surviving gluing. Python 3.10+."""
from collections import defaultdict
from itertools import combinations as choose, permutations, product
from math import comb, factorial
from pathlib import Path
import sys


def require(cond, *detail):
    if not cond:
        raise ValueError(*detail)


def pair(i,j):
    return (i,j) if i<j else (j,i)


def edges(mask, order):
    """Expand a graph mask using actual vertex names."""
    require(len(order)==len(set(order)), "repeated label")
    require(0<=mask<(1<<comb(len(order),2)), "mask overflow")
    return {pair(order[i],order[j]) for j in range(len(order)) for i in range(j)
            if (mask>>(j*(j-1)//2+i))&1}


def star(point, mask, order):
    require(point not in order, "center in its own link")
    return {tuple(sorted((point,i,j))) for i,j in edges(mask,order)}


def pack(rows, centers):
    """ABC are the three private centers. Sort the remaining positions."""
    order=list(centers)+sorted(set().union(*rows)-set(centers))
    name={v:chr(65+i) for i,v in enumerate(order)}
    return frozenset(''.join(sorted(name[i] for i in r)) for r in rows)


def parse_groups(path):
    group=None
    with open(path) as src:
        for line in src:
            kind,a,b,c=line.split()
            if kind=="group":
                if group is not None:
                    yield group,links
                group=tuple(map(int,(a,b,c)))
                links=defaultdict(list)
            else:
                require(kind=="link" and group is not None, "file format")
                links[int(a)].append((tuple(map(int,b)),int(c)))
    if group is not None:
        yield group,links


def partial_identifications(n,m):
    """The first list uses 8,...,7+n. Give each second list new labels
    except on the domain of an arbitrary partial injection into the first.
    """
    for k in range(min(n,m)+1):
        for pos in choose(range(m),k):
            for vals in permutations(range(8,8+n),k):
                shared=dict(zip(pos,vals))
                fresh=iter(range(8+n,8+n+m))
                yield tuple(shared[i] if i in shared else next(fresh) for i in range(m))

def bound(left,right):
    n,m=6-len(left[0][0]),6-len(right[0][0])
    return len(left)*len(right)*sum(
        comb(n,k)*comb(m,k)*factorial(k) for k in range(min(n,m)+1))


def reduce_last(items):
    """Either ordering of two new positions gives the same set of gluings."""
    swap=[0,1,2,3,5,4]
    valid=set(items)
    for old,U in items:
        require(len(old)==4,"last group width")
        V=sum(1<<(j*(j-1)//2+i) for i,j in edges(U,swap))
        require((old,V) in valid,"missing symmetry mate")
        if U<=V:
            yield old,U


def join(group,links,raw):
    L,X,marks=group
    x=7
    require(not L&~X and marks.bit_count()==3,"invalid marked shadow")
    require(set(links)=={i for i in range(7) if not marks>>i&1},"neighbors")
    main=star(x,L,range(7))
    shadow=edges(X,range(7))|{(i,x) for i in range(7)}
    special=(group==(507852,2097100,112))
    if special:
        y,z=0,3
        first,second=(list(reduce_last(links[i])) for i in (y,z))
    else:
        _,y,z=min((bound(links[i],links[j]),i,j) for i,j in choose(sorted(links),2))
        first,second=links[y],links[z]
    seen=set()
    for (a,A),(b,B) in product(first,second):
        n,m=6-len(a),6-len(b)
        one=star(y,A,a+tuple(range(8,8+n)))
        common={r for r in one if z in r}
        for new in partial_identifications(n,m):
            two=star(z,B,b+new)
            if common!={r for r in two if y in r}:
                continue
            more={e for r in one|two for e in choose(r,2)}
            if any(sum(i in e for e in shadow|more)>7 for i in links):
                continue
            family=pack(main|one|two,(x,y,z))
            raw[int(special)] += 1
            if family in seen:
                continue
            seen.add(family)
            yield family

def with_five(path):
    with open(path) as src:
        for line in src:
            B,t,A,z,pos,D,which=line.split()
            B,t,A,z,D,which=map(int,(B,t,A,z,D,which))
            x,y=7,6
            # At y, position 6 means an extra point outside N[x].
            one=star(x,B,range(6))|{(i,y,x) for i in range(3)}
            two=star(y,A,(0,1,2,3,4,5,8))
            old=list(map(int,pos))
            s=len(old)
            require(s<=which<=6 and (t==6 or which==s), "fresh positions")
            fresh=iter(range(9,15))
            order=old+[8 if j==which and t==6 else next(fresh) for j in range(s,6)]
            yield pack(one|two|star(z,D,order),(x,y,z))


def entries(path):
    """Each line is P | C. Require pairwise disjoint pair shadows and paid bases."""
    with open(path) as src:
        for line in src:
            a,b=line.split('|')
            P,C=a.split(),b.split()
            for xs,n in ((P,3),(C,2)):
                require(len(set(xs))==len(xs), "duplicate token")
                for t in xs:
                    require(len(t)==n and ''.join(sorted(set(t)))==t,"token",t)
            require(P and len(C)<=2*len(P),"budget")
            used=[u+v for r in P for u,v in choose(r,2)]
            require(len(used)==len(set(used)),"packing collision")
            require(all(r[0]<='C' for r in P),"exterior packed row")
            require(all(e[0]<='C' or e in C for e in used),"missing exterior payment")
            yield frozenset(P),set(C)


def run(directory,proof):
    cert=list(entries(proof))
    # For each occurring triple, precompute the certificates hitting it.
    from functools import lru_cache
    @lru_cache(maxsize=None)
    def paid(t):
        return sum(1<<j for j,(_,C) in enumerate(cert)
                   if any(u+v in C for u,v in choose(t,2)))
    def check(family):
        idx=(1<<len(cert))-1
        for t in family:
            require(t[0]<='C',"missing center")
            idx &= paid(t)
        while idx:
            j=(idx&-idx).bit_length()-1
            if cert[j][0]<=family:
                return
            idx &= idx-1
        raise ValueError("uncovered instance",sorted(family))

    groups=set()
    raw=[0,0]
    counts=[0,0,0]
    for group,links in parse_groups(directory/'seven.txt'):
        require(group not in groups,"duplicate group")
        groups.add(group)
        bucket=int(group==(507852,2097100,112))
        for system in join(group,links,raw):
            check(system)
            counts[bucket]+=1
    for system in with_five(directory/'with_five.txt'):
        check(system)
        counts[2]+=1
    print("before coalescing identical labeled stars",raw)
    require(raw==[72098,12368],"incomplete raw terminal list")
    print("verified",len(groups),"groups,",counts,"terminal systems using",len(cert),"witnesses")
    require(len(groups)==106 and counts==[39832,11280,116], "incomplete terminal list")


if __name__=="__main__":
    run(Path(sys.argv[1]),Path(sys.argv[2]))
