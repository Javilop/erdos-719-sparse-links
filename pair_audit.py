"""Sections 3 and 5, direct checks of adjacent centres. Python 3.10+, standard library."""
from itertools import combinations
from functools import lru_cache

def bit(i):
    return 1 << i

def edges(V):
    return [(u, v) for u, v in combinations(V, 2)]

# Label the centres by 8 and 9. Use 7 only on the private side.
pairs = edges(range(10))
pair = {p:bit(i) for i,p in enumerate(pairs)}
def edge(u,v):
    return pair[min(u,v),max(u,v)]

def clique(V):
    return sum(edge(u,v) for u,v in edges(V))

def bits(m):
    while m:
        yield m & -m
        m &= m-1

def pts(m):
    return (b.bit_length()-1 for b in bits(m))

I = [sum(edge(i,j) for j in range(10) if j!=i) for i in range(10)]
span = {bit(i):bit(u)|bit(v) for i,(u,v) in enumerate(pairs)}
def matchings(G):
    out=[(0,0)]
    for e in bits(G):
        out.extend([(m|e,v|span[e]) for m,v in out if v&span[e]==0])
    return out

@lru_cache(None)
def vc(G):
    if not G:
        return 0
    x,y = pts(span[G&-G])
    return min(
        (bit(z)|vc(G&~I[z]) for z in [x,y]),key=int.bit_count)

def plans(A,V,B0,c):
    R=bit(c)-1
    opts=[]
    for N,U in matchings(B0):
        for M,W in matchings(A):
            if N&M:
                continue
            tip=R&~(U|W)
            tip &= -tip
            F=M|N
            k=F.bit_count()+2*int(bool(tip))
            if not k:
                continue
            offers=[]
            for n in range(len(V)+1):
                for T in combinations(V,n):
                    X=sum(bit(t) for t in T)
                    E=(A&~F)&clique(set(V)-set(T))
                    spare=k-n-E.bit_count()
                    if spare>=0:
                        offers.append((spare,E,X,R&~X))
            if offers:opts.append((N,M,tip,sorted(offers,reverse=True)))
    opts.sort(key=lambda t:(-t[3][0][0],t[0].bit_count()))
    return opts

def witness(A,B,c,opts):
    for N,M,t,offers in opts:
        if N&~B: continue
        H=B&~(M|N)
        for spare,E,X,Y in offers:
            G=H&~E
            if vc(G).bit_count()+1<=spare:
                Z,uv=vc(G),True
            else:
                if Y.bit_count()>spare:continue
                for y in pts(Y):G &= ~I[y]
                Z,uv=Y|vc(G),False
                if Z.bit_count()>spare:continue
            P=[(8,*pts(span[e])) for e in bits(M)]
            P.extend((9,*pts(span[e])) for e in bits(N))
            if t:P.append((8,9,t.bit_length()-1))
            C=M|N|E|sum(edge(8,i) for i in pts(X))|sum(edge(9,i) for i in pts(Z))
            if uv:C|=edge(8,9)
            rows={(8,*pts(span[e])) for e in bits(A)}
            rows.update((9,*pts(span[e])) for e in bits(B))
            rows.update((8,9,i) for i in range(c))
            used=set(e for f in P for e in bits(clique(f)))
            if not P or not set(P)<=rows or len(used)!=3*len(P):
                raise ValueError('packing')
            if C.bit_count()>2*len(P) or any(not (C&clique(f)) for f in rows):
                raise ValueError('payments')
            if any(e&clique(range(8)) and not (e&C) for e in used):
                raise ValueError('base')
            return N
    return None

def solve(c,s,deleted,expected):
    V = (0,1,2,3 if s==4 else 7)
    R = bit(c)-1
    A = clique(V)
    for x,y in deleted:
        A ^= edge(x,y)
    B0=clique(range(7))
    tops=set()
    for i in range(c):
        missing=1+(I[i]&A&~B0).bit_count()
        for E in combinations(bits(I[i]&B0&~A),missing):
            tops.add(B0^sum(E))
    if len(tops)!=expected:
        raise ValueError('maximal count')
    opts=plans(A,V,B0,c)
    seen=set()
    def descend(B):
        if B in seen:return
        seen.add(B)
        if any((B&I[i]).bit_count()+(i<c)<2 for i in range(7)):
            return
        N=witness(A,B,c,opts)
        if N is not None:
            for e in bits(N):descend(B^e)
            return
        raise ValueError('unresolved',c,s,deleted,B)
    for B in sorted(tops):descend(B)
    print(c,s,len(deleted),len(tops),len(seen),flush=True)

def representatives(c):
    # Act on labelled six-point graphs before doing any tests on the link.
    from itertools import permutations
    positions=[(i,j) for j in range(6) for i in range(j)]
    order={e:bit(i) for i,e in enumerate(positions)}
    maps=[]
    for p in permutations(range(c)):
        for q in permutations(range(c,6)):
            h=p+q
            maps.append([order[tuple(sorted((h[i],h[j])))] for i,j in positions])
    seen=set()
    for b in range(bit(15)):
        if b in seen:continue
        ones=list(pts(b))
        seen.update(sum(g[j] for j in ones) for g in maps)
        B=sum(edge(*positions[j]) for j in ones)
        G=B|sum(edge(8,i) for i in range(c))
        if any((G&I[i]).bit_count()<2 for i in range(6)):continue
        for M,T in matchings(G):
            if not M: continue
            incident=0
            for i in pts(T):incident|=I[i]
            if vc((G^M)&incident).bit_count()<=M.bit_count():
                break
        else:
            yield b,B
    if len(seen)!=bit(15):raise ValueError('incomplete orbits')

def low_seven(degree,c,roots,expected):
    R=clique(range(c))
    all6=clique(range(6))
    cross=all6^R^clique(range(c,6))
    bad=[];tests=0
    extras=range(c,7) if degree==c+2 else [None]
    for t in extras:
        V=list(range(c))+([] if t is None else [t])
        for holes,_ in matchings(R):
            A=clique(V)^holes
            opts=plans(A,V,all6,c)
            for code,B in roots:
                tests+=1
                if witness(A,B,c,opts) is not None:continue
                if cross&~B:raise ValueError('missing cross edge')
                if degree==6 and not (c==4 and t==6 and
                        (not holes or (holes.bit_count()==2 and B&R==holes))):
                    raise ValueError('six')
                bad.append((code,t,A))
    stat=len(roots),tests,len(bad),len(set(k for k,_,_ in bad))
    if stat!=expected:raise ValueError('residual counts',stat,expected)
    print('low and seven',degree,c,*stat,flush=True)
    if degree==5 and c==3:
        # Encode these survivors using the triangular indexing of paper.tex.
        def encode(A):
            return sum(bit(j*(j-1)//2+i) for j in range(7) for i in range(j)
                       if A&edge(i,j))
        from hashlib import sha256
        data=''.join(f'{k} {t} {h}\n' for k,t,h in sorted(
                     (k,t,encode(A)) for k,t,A in bad))
        if sha256(data.encode()).hexdigest()!='d174edde16c06dcca93ac4be3b51c5e89a454fff1e8e805a330809a4cbd236b9':
            raise ValueError('changed list of eighteen')
        print('The eighteen inputs to Section 4 agree.',flush=True)

if __name__=='__main__':
    roots={c:list(representatives(c)) for c in (3,4,5)}
    for d,c,expected in [(5,3,(85,1360,18,8)),(5,4,(169,1690,7,4)),
                         (6,4,(169,5070,7,7)),(6,5,(128,3328,0,0))]:
        low_seven(d,c,roots[c],expected)
    print('five and eight: tips, shared labels, deleted edges, maxima, visits',flush=True)
    for args in ((3,3,[],18),(3,3,[(0,1)],26),(3,4,[(0,1)],10),
                 (4,4,[(0,1)],13),(4,4,[(0,1),(2,3)],14)):
        solve(*args)
