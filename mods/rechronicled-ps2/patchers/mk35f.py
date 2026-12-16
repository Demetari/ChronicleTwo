# v35f: v35e + stock c01fuku3/3t/4/4t.chr written back IN PLACE at stock offsets (stock sizes fit the slots; no room to append - only 80KB after DAT). Diagnostic only.
import sys,struct,os,shutil,ctypes
try: k=ctypes.windll.kernel32;k.SetPriorityClass(k.GetCurrentProcess(),0x40)
except Exception: pass
exec(open(r'C:\Users\rickf\dcqa\isodiff.py').read().split('fa,a=')[0])
STK=r'K:\Self Actus Studios\REA\Modding (DC1 work + DC2 source)\Dark Cloud 2 (USA) (v2.00).iso'
SRC,DST=sys.argv[1],sys.argv[2]; assert not os.path.exists(DST)
fs,ls=files(STK); fm,lm=files(SRC)
hs=ls['/DATA.HD2'][0]*2048; hm=lm['/DATA.HD2'][0]*2048; ds=ls['/DATA.DAT'][0]*2048
dL,dS=lm['/DATA.DAT']; dm=dL*2048
nxt=min(L for k,(L,S) in lm.items() if L>dL); room=nxt*2048-(dm+dS); print('DAT size',hex(dS),'room after',room)
blobs=[];end=(dS+2047)//2048*2048
for i in (3437,3438,3439,3440):
    fs.seek(hs+i*32); rs=bytearray(fs.read(32)); off,sz=struct.unpack_from('<II',rs,16)
    fs.seek(ds+off); data=fs.read(sz); blobs.append((i,bytes(rs),off,data))

fs.close(); fm.close()
# locate DAT dir record (root dir)
g0=open(SRC,'rb'); g0.seek(16*2048); pvd=g0.read(2048); rl=struct.unpack('<I',pvd[158:162])[0]; g0.seek(rl*2048); d=g0.read(8192); g0.close()
p=d.find(b'DATA.DAT'); rec=p-33; assert struct.unpack_from('<I',d,rec+2)[0]==dL
shutil.copyfile(SRC,DST+'.partial'); os.rename(DST+'.partial',DST)
g=open(DST,'r+b')
for i,rs,o,data in blobs: g.seek(hm+i*32); g.write(rs); g.seek(dm+o); g.write(data); print(i,hex(o),len(data))
g.close(); print('patched',DST,'new DAT size',hex(end))

