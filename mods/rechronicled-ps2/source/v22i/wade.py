# 22i: lower the sewer channel/pool "lid" floors (surface type 5, y=-2 over water zones) to the bed (y=-20)
# and make them stone floor (type 6) so the player wades in the water zone (type 1, y=-10) like the spring water.
import sys,struct,hashlib,collections,numpy as np
sys.path.insert(0,'/workspace/x22f');sys.path.insert(0,'/workspace/x22i')
from mdt import *; from lid import analyze
BED=-20.0
for base in ['d01f01','d01f09']:
  src='/workspace/x22f/%s_nowalls2.mpk'%base
  l,_,_=analyze(src); B,E=load(src); orig=bytes(B)
  key=collections.defaultdict(set)
  for n,b,g,i,y in l: key[(n,b)].add(g)
  nv=0
  for (n,b),gs in key.items():
    e=E[n]; d=e[2]; nb,boff=struct.unpack_from('<2I',B,d+8)
    for m in parse_mds(B,e[2],e[3]):
      if m['bone']!=b: continue
      assert len(m['groups'])==1 and gs=={0}
      h=struct.unpack_from('<16I',B,m['mdt']); vo=h[4]; mo=h[14]
      # bone world matrix: need y scale 1, no rotation affecting y
      Vraw=np.array(struct.unpack_from('<%df'%(4*m['nv']),B,m['mdt']+vo)).reshape(-1,4)
      for vi in set(m['groups'][0]['idx']):
        wy=m['V'][vi][1]; o=m['mdt']+vo+16*vi+4
        struct.pack_into('<f',B,o,Vraw[vi][1]+(BED-wy)); nv+=1
      # material -> stone floor (G0,B6 like the bed): set blue so int(0.7*b+0.01)==6
      mat=m['groups'][0]['mat']; mo_=m['mdt']+mo+0x60*mat
      r,gg,bb,a=struct.unpack_from('<4f',B,mo_); assert int(0.7*bb+0.01)==5,(n,bb)
      struct.pack_into('<f',B,mo_+8,9.0)   # int(0.7*9+0.01)=6
  B2,E2=bytes(B),None
  open('%s_wade.mpk'%base,'wb').write(B)
  # verify
  Bv,Ev=load('%s_wade.mpk'%base)
  l2,_,_=analyze('%s_wade.mpk'%base)
  print(base,'lid tris',len(l),'verts moved',nv,'lids left',len(l2),'md5',hashlib.md5(B).hexdigest(),'bytes changed',sum(1 for x,y in zip(orig,B) if x!=y))
