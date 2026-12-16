import hashlib,json,zlib,base64
md5=lambda b:hashlib.md5(b).hexdigest()
def diff(a,b): assert len(a)==len(b); return [[i,b[i]] for i in range(len(a)) if a[i]!=b[i]]
E=[("title1",11280384,511376)]
s=open('title1_22i.img','rb').read(); p=open('edited_title_title1.img','rb').read(); assert len(s)==511376==len(p)
M={'title1':[md5(p),{md5(s):diff(s,p)}]}
P=json.load(open('elf_patches_v23_delta.json'))
D={'M':M,'E':md5(open('SCUS_22i.elf','rb').read()),'P':P,'T':md5(open('SCUS_23.elf','rb').read())}
pay=base64.b64encode(zlib.compress(json.dumps(D,separators=(',',':')).encode(),9)).decode()
t=open('/workspace/x22f/patcher_tpl.py').read().replace('@PAYLOAD@',pay).replace('@E@',repr(E))
t=t.replace('0.0.0.22f standalone','0.0.0.23 standalone').replace('mk22f_standalone','mk23_standalone').replace('SRC_22e','SRC_22i').replace('not the 22e ISO','not the 22i ISO')
open('mk23_standalone.py','w').write(t); print(D['E'],D['T'],M['title1'][0],len(M['title1'][1][md5(s)]),len(t))
