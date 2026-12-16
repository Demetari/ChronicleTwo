import sys,struct,collections,numpy as np
sys.path.insert(0,'/workspace/x22f')
from mdt import *
def polys(path,suffix='-a.mds'):
  B,E=load(path); out=[]
  for n,e in E.items():
    if not n.endswith(suffix): continue
    for m in parse_mds(B,e[2],e[3]):
      h=struct.unpack_from('<16I',B,m['mdt']); mo=h[14]
      for gi,g in enumerate(m['groups']):
        r,gg,b,a=struct.unpack_from('<4f',B,m['mdt']+mo+0x60*g['mat'])
        key=(int(0.7*gg+0.01),int(0.7*b+0.01),int(1-a))
        for k in range(0,len(g['idx']),3):
          T=m['V'][g['idx'][k:k+3]]; nr=np.cross(T[1]-T[0],T[2]-T[0]); ny=nr[1]/max(np.linalg.norm(nr),1e-9)
          out.append((n,m['bone'],gi,key,T,ny,a))
  return out
