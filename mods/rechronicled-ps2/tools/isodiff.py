import struct,sys
def files(p):
    f=open(p,'rb'); f.seek(16*2048); pvd=f.read(2048); rl,rs=struct.unpack('<I',pvd[158:162])[0],struct.unpack('<I',pvd[166:170])[0]
    out={}; st=[('',rl,rs)]
    while st:
        pth,l,s=st.pop(); f.seek(l*2048); d=f.read(s); i=0
        while i<len(d):
            n=d[i]
            if n==0: i=(i//2048+1)*2048; continue
            r=d[i:i+n]; L=struct.unpack('<I',r[2:6])[0]; S=struct.unpack('<I',r[10:14])[0]; nm=r[33:33+r[32]]
            if nm not in (b'\0',b'\1'):
                nm=nm.decode().split(';')[0]
                if r[25]&2: st.append((pth+'/'+nm,L,S))
                else: out[pth+'/'+nm]=(L,S)
            i+=n
    return f,out
fa,a=files(sys.argv[1]); fb,b=files(sys.argv[2])
for k in sorted(set(a)|set(b)):
    if k not in a or k not in b: print('ONLY',k); continue
    fa.seek(a[k][0]*2048); fb.seek(b[k][0]*2048)
    if a[k][1]!=b[k][1] or (a[k][1]<64<<20 and fa.read(a[k][1])!=fb.read(b[k][1])): print('DIFF',k,a[k][1],b[k][1])
