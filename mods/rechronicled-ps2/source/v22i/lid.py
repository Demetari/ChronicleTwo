import sys;sys.path.insert(0,'/workspace/x22i')
from geo import *
def pit(p,T):
  a,b,c=T[:,[0,2]]; v0,v1,v2=c-a,b-a,p-a
  d00,d01,d11,d20,d21=v0@v0,v0@v1,v1@v1,v2@v0,v2@v1; den=d00*d11-d01*d01
  if abs(den)<1e-9: return False
  u=(d11*d20-d01*d21)/den; v=(d00*d21-d01*d20)/den; return u>=-1e-3 and v>=-1e-3 and u+v<=1+1e-3
def analyze(f,verbose=False):
  P=polys(f); byn=collections.defaultdict(list)
  for i,p in enumerate(P): byn[p[0]].append((i,p))
  lids=[];nobed=0;tot=0
  for n,L in byn.items():
    W=[p for i,p in L if p[3][1] in(1,7)]
    if not W: continue
    wy=min(p[4][:,1].mean() for p in W)
    for i,p in L:
      c=p[4].mean(0)
      if p[3]==(0,5,0) and abs(p[5])>0.6 and wy< c[1]<=wy+12 and any(pit(c[[0,2]],w[4]) for w in W): lids.append((n,p[1],p[2],i,round(c[1],1)))
    for w in W:
      for s in [w[4].mean(0)]+[0.7*w[4][k]+0.3*w[4].mean(0) for k in range(3)]:
        tot+=1
        if not any(abs(q[5])>0.6 and q[3][1] not in(1,7) and q[4][:,1].mean()<wy-1 and pit(s[[0,2]],q[4]) for _,q in L): nobed+=1
  return lids,nobed,tot
if __name__=='__main__':
  for f in sys.argv[1:]:
    l,nb,t=analyze(f); print(f,'lid tris',len(l),'water sample pts without bed',nb,'/',t); print(collections.Counter(x[0] for x in l).most_common(8))
