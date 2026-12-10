import sys
edges=[]
with open('P6113_4.in') as f:
    n,m = map(int, f.readline().split())
    for _ in range(m):
        a,b = map(int, f.readline().split()); edges.append((a-1,b-1))
def load(p):
    with open(p) as f:
        card = int(f.readline())
        mate = list(map(int, f.readline().split()))
    mate = [x-1 if x>0 else -1 for x in mate]
    return card, mate
for v in [0,1,2,3]:
    card, mate = load('deepseek_scratch/p6113_%d.out'%v)
    free = set(i for i in range(n) if mate[i]<0)
    # check maximality: is there an edge between two free vertices?
    bad = [ (a,b) for (a,b) in edges if a in free and b in free ]
    # validity
    ok = all(mate[mate[i]]==i for i in range(n) if mate[i]>=0)
    print("v=%d card=%d free=%d validity=%s freeEdge=%s"%(v,card,len(free),ok,bad[:5]))
