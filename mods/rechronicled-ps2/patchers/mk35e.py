# v35e: v35d + DATA.HD2 records 3435/3436 (mainchr c01fuku2/2t.chr) pointed back at stock data (still intact at stock offset). Diagnostic only.
import sys,struct,os,shutil,ctypes,hashlib
try: k=ctypes.windll.kernel32;k.SetPriorityClass(k.GetCurrentProcess(),0x40)
except Exception: pass
exec(open(r'C:\Users\rickf\dcqa\isodiff.py').read().split('fa,a=')[0])
STK=r'K:\Self Actus Studios\REA\Modding (DC1 work + DC2 source)\Dark Cloud 2 (USA) (v2.00).iso'
SRC,DST=sys.argv[1],sys.argv[2]; assert not os.path.exists(DST)
fs,ls=files(STK); fm,lm=files(SRC)
hs=ls['/DATA.HD2'][0]*2048; hm=lm['/DATA.HD2'][0]*2048; ds=ls['/DATA.DAT'][0]*2048; dm=lm['/DATA.DAT'][0]*2048
P=[]
for i in (3435,3436):
    fs.seek(hs+i*32); rs=fs.read(32); off,sz=struct.unpack_from('<II',rs,16)
    fs.seek(ds+off); a=fs.read(sz); fm.seek(dm+off); b=fm.read(sz); assert a==b, 'stock data overwritten for rec %d'%i
    P.append((hm+i*32,rs)); print(i,hex(off),hex(sz),'stock data intact')
fs.close(); fm.close()
shutil.copyfile(SRC,DST+'.partial'); os.rename(DST+'.partial',DST)
g=open(DST,'r+b')
for o,r in P: g.seek(o); g.write(r)
g.close(); print('patched',DST)
