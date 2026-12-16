# 0.0.0.35 patcher (PS2 ISO mod). usage: python mk35.py SRC_floor3fix.iso DST.iso [basehi_hex]
# On top of 0.0.0.34_floor3fix: dungeon stage heap (BuffStageMain, InitDungeonMain 0x1cde3c) moved out of the
# 26MB main_buffer remainder into EE RAM 0x02000000..0x04000000 (32MB). Needs PCSX2 [EmuCore] ExtraMemory = true
# (128MB EE RAM) in the per-game ini. 40-monster cap and friendly fire untouched.
import sys,struct,hashlib,os,shutil,ctypes
try: k=ctypes.windll.kernel32;k.SetPriorityClass(k.GetCurrentProcess(),0x40)
except Exception: pass
S=2048
SRC,DST=sys.argv[1],sys.argv[2]; HI=int(sys.argv[3],16) if len(sys.argv)>3 else 0x0200
assert not os.path.exists(DST) and not os.path.exists(DST+'.partial') and os.path.abspath(SRC)!=os.path.abspath(DST)
SRCMD5='77ba79eb14b5ca1e39fabd834d56b6a8'
P=[(0x1cde3c,0x8c430028,0x3c050000|HI),(0x1cde40,0x8c450024,0x3c060020),(0x1cde44,0x8c420020,0),
   (0x1cde48,0x00653023,0),(0x1cde4c,0x00051900,0),(0x1cde50,0x0c04e79c,0x0c04e79c),(0x1cde54,0x00432821,0)]
def isofile(f,name):
  f.seek(16*S+156); r=f.read(34); lba,sz=struct.unpack_from('<I',r,2)[0],struct.unpack_from('<I',r,10)[0]
  f.seek(lba*S); d=f.read(sz); i=0
  while i<len(d):
    l=d[i]
    if l==0: i=(i//S+1)*S; continue
    if d[i+33:i+33+d[i+32]].decode('latin1').split(';')[0]==name: return struct.unpack_from('<I',d,i+2)[0]*S,struct.unpack_from('<I',d,i+10)[0]
    i+=l
  raise SystemExit('not found '+name)
with open(SRC,'rb') as f:
  base,esz=isofile(f,'SCUS_972.13'); f.seek(base); el=bytearray(f.read(esz))
h=hashlib.md5(el).hexdigest(); print('src elf',h); assert h==SRCMD5,'source is not floor3fix ISO'
for a,o,n in P:
  off=a-0xfff80; assert struct.unpack_from('<I',el,off)[0]==o,hex(a); struct.pack_into('<I',el,off,n)
T=hashlib.md5(el).hexdigest(); print('elf ->',T)
tmp=DST+'.partial'; shutil.copyfile(SRC,tmp)
with open(tmp,'r+b') as f:
  f.seek(base); f.write(el); f.flush(); os.fsync(f.fileno()); f.seek(base); assert hashlib.md5(f.read(esz)).hexdigest()==T
assert os.path.getsize(tmp)==os.path.getsize(SRC)
os.replace(tmp,DST); print('wrote',DST)
