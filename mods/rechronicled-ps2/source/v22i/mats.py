import sys,struct,collections
sys.path.insert(0,'/workspace/x22f')
from mdt import *
def mats(path,suffix='-a.mds'):
  B,E=load(path); C=collections.Counter()
  for n,e in E.items():
    if not n.endswith(suffix): continue
    for m in parse_mds(B,e[2],e[3]):
      h=struct.unpack_from('<16I',B,m['mdt']); mo,mc=h[14],h[13]
      for g in m['groups']:
        r,gg,b,a=struct.unpack_from('<4f',B,m['mdt']+mo+0x60*g['mat'])
        key=(int(0.7*r+0.01),int(0.7*gg+0.01),int(0.7*b+0.01),int(1-a))
        C[key]+=len(g['idx'])//3
  return C
if __name__=='__main__':
  for p in sys.argv[1:]: print(p,mats(p).most_common())
