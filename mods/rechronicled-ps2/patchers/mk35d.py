# v35d: v35b + mod hook at 0x190900 (j 0x1aaec0, depthsave/return path) reverted to stock 'addiu sp,sp,-0x50'. Diagnostic only.
import sys,struct,os,shutil,ctypes
try: k=ctypes.windll.kernel32;k.SetPriorityClass(k.GetCurrentProcess(),0x40)
except Exception: pass
exec(open(r'C:\Users\rickf\dcqa\isodiff.py').read().split('fa,a=')[0])
SRC,DST=sys.argv[1],sys.argv[2]; assert not os.path.exists(DST)
shutil.copyfile(SRC,DST+'.partial'); os.rename(DST+'.partial',DST)
f,fl=files(DST); L,S=fl['/SCUS_972.13']; f.close()
o=L*2048+0x190900-0x100000+0x80
g=open(DST,'r+b'); g.seek(o); cur=struct.unpack('<I',g.read(4))[0]; print('cur',hex(cur)); assert cur==0x0806abb0
g.seek(o); g.write(struct.pack('<I',0x27bdffb0)); g.close(); print('patched',DST)
