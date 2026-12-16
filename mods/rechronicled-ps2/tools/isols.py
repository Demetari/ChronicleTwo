import struct,sys
def walk(f,lba,size,path,out):
    f.seek(lba*2048); d=f.read(size); i=0
    while i<len(d):
        l=d[i]
        if l==0: i=((i//2048)+1)*2048; continue
        r=d[i:i+l]; e=struct.unpack('<I',r[2:6])[0]; s=struct.unpack('<I',r[10:14])[0]; fl=r[25]; nl=r[32]; n=r[33:33+nl]
        if n not in (b'\0',b'\1'):
            nm=path+'/'+n.decode('latin1')
            if fl&2: walk(f,e,s,nm,out)
            else: out.append((e,s,nm))
        i+=l
for iso in sys.argv[1:]:
    f=open(iso,'rb'); f.seek(16*2048+156); r=f.read(34); out=[]
    walk(f,struct.unpack('<I',r[2:6])[0],struct.unpack('<I',r[10:14])[0],'',out)
    print('==',iso.split('\\')[-1], len(out),'files')
    for e,s,n in sorted(out):
        if 'MOVIE' in n.upper() or e<=1227119<e+(s+2047)//2048 or e<=1226943<e+(s+2047)//2048: print(e,e+(s+2047)//2048,s,n)
