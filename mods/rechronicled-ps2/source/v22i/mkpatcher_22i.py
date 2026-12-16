import hashlib,json,zlib,base64
md5=lambda b:hashlib.md5(b).hexdigest()
def diff(a,b): assert len(a)==len(b); return [[i,b[i]] for i in range(len(a)) if a[i]!=b[i]]
E=[("d01f01",316798976,1902864),("d01f09",319682560,1899312)]
M={}
for n,_,sz in E:
  s=open('/workspace/x22f/%s_nowalls2.mpk'%n,'rb').read(); p=open('%s_wade.mpk'%n,'rb').read(); assert len(s)==sz
  M[n]=[md5(p),{md5(s):diff(s,p)}]
P=json.load(open('elf_patches_v22i_delta.json'))
D={'M':M,'E':'b9a361d895c6a375621b73d2091532fe','P':P,'T':md5(open('SCUS_22i.elf','rb').read())}
pay=base64.b64encode(zlib.compress(json.dumps(D,separators=(',',':')).encode(),9)).decode()
t=open('/workspace/x22f/patcher_tpl.py').read().replace('@PAYLOAD@',pay).replace('@E@',repr(E))
t=t.replace('0.0.0.22f standalone','0.0.0.22i standalone').replace('mk22f_standalone','mk22i_standalone').replace('SRC_22e','SRC_22h').replace('not the 22e ISO','not the 22h ISO')
open('mk22i_standalone.py','w').write(t); print(D['T'],{n:M[n][0] for n in M})
