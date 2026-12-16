# 0.0.0.35 (b) patcher. usage: python mk35b.py SRC_floor3fix.iso DST.iso
# = mk35 (stage heap -> EE 0x02000000..0x04000000) PLUS movie memory relocation:
# Load__6CMovieFPcP9mgCMemoryiibbb (0x298b30, only caller LoadMovie) rewritten so every FMV allocates its
# buffers from a private mgCMemory at 0x04000000 (pool 0x04000100, 16MB, reset on every load) instead of the
# caller's event/stage memory, which overflowed on floor 3 (Alloc -> NULL -> FMV wrote low RAM -> TLB miss).
# Needs PCSX2 ExtraMemory = true. 40-monster cap and friendly fire untouched.
import sys,struct,hashlib,os,shutil,ctypes
try: k=ctypes.windll.kernel32;k.SetPriorityClass(k.GetCurrentProcess(),0x40)
except Exception: pass
S=2048
SRC,DST=sys.argv[1],sys.argv[2]; HI=0x0200
assert not os.path.exists(DST) and not os.path.exists(DST+'.partial') and os.path.abspath(SRC)!=os.path.abspath(DST)
SRCMD5='77ba79eb14b5ca1e39fabd834d56b6a8'
V35A='87af47262f39e725d49624ee937d6237'
P=[(0x1cde3c,0x8c430028,0x3c050000|HI),(0x1cde40,0x8c450024,0x3c060020),(0x1cde44,0x8c420020,0),
   (0x1cde48,0x00653023,0),(0x1cde4c,0x00051900,0),(0x1cde50,0x0c04e79c,0x0c04e79c),(0x1cde54,0x00432821,0)]
OLD=[0x27bdffd0,0x3c0201f0,0xffbf0000,0x24425d20,0x78430000,0x27ac0010,0xdc420010,0x7d830000,0xfd820010,0xafa60010,
     0xafa60014,0xafa60018,0xafa6001c,0xafa60020,0xafa60024,0x0c0a6194,0x0180302d,0xdfbf0000,0x03e00008,0x27bd0030]
NEW=[0x27bdffd0,0xffbf0000,0x3c0d0400,0xfda00018,0x25ae0100,0xfdae0020,0x3c0e0010,0xfdae0028,0x000d783c,0x01ed7825,
     0xffaf0010,0xffaf0018,0xffaf0020,0x0c0a6194,0x27a60010,0xdfbf0000,0x03e00008,0x27bd0030,0,0]
P+=[(0x298b30+4*i,o,n) for i,(o,n) in enumerate(zip(OLD,NEW))]
def isofile(f,name):
  f.seek(16*S+156); r=f.read(34); lba,sz=struct.unpack_from('<I',r,2)[0],struct.unpack_from('<I',r,10)[0]
  f.seek(lba*S); d=f.read(sz); i=0
  while i<len(d):
    l=d[i]
    if l==0: i=(i//S+1)*S; continue
    if d[i+33:i+33+d[i+32]].decode('latin1').split(';')[0]==name: return struct.unpack_from('<I',d,i+2)[0]*S,struct.unpack_from('<I',d,i+10)[0]
    i+=l
  raise SystemExit('not found '+name)
def patch(el):
  for a,o,n in P:
    off=a-0xfff80
    if h==V35A and a<0x298b30: assert struct.unpack_from('<I',el,off)[0]==n,hex(a); continue
    assert struct.unpack_from('<I',el,off)[0]==o,hex(a); struct.pack_into('<I',el,off,n)
if SRC.endswith('.elf'):
  h=None; el=bytearray(open(SRC,'rb').read()); patch(el); open(DST,'wb').write(el); print('elf',hashlib.md5(el).hexdigest()); sys.exit()
with open(SRC,'rb') as f:
  base,esz=isofile(f,'SCUS_972.13'); f.seek(base); el=bytearray(f.read(esz))
h=hashlib.md5(el).hexdigest(); print('src elf',h); assert h in (SRCMD5,V35A),'source is not floor3fix/v35a ISO'
patch(el); T=hashlib.md5(el).hexdigest(); print('elf ->',T)
tmp=DST+'.partial'; shutil.copyfile(SRC,tmp)
with open(tmp,'r+b') as f:
  f.seek(base); f.write(el); f.flush(); os.fsync(f.fileno()); f.seek(base); assert hashlib.md5(f.read(esz)).hexdigest()==T
assert os.path.getsize(tmp)==os.path.getsize(SRC)
os.replace(tmp,DST); print('wrote',DST)
