# 0.0.0.34_floor3fix: 34_ffguard + guest-species preload disabled (max guests word 0x20AC44: 6 -> 0). Floor-3 heap NULL alloc fix. Monster cap untouched.
import sys,struct,hashlib,os,shutil,ctypes
try: k=ctypes.windll.kernel32;k.SetPriorityClass(k.GetCurrentProcess(),0x40)
except Exception: pass
S=2048;SRC,DST=sys.argv[1],sys.argv[2];assert not os.path.exists(DST)
def isofile(f,name):
  f.seek(16*S+156); r=f.read(34); lba,sz=struct.unpack_from('<I',r,2)[0],struct.unpack_from('<I',r,10)[0]
  f.seek(lba*S); d=f.read(sz); i=0
  while i<len(d):
    l=d[i]
    if l==0: i=(i//S+1)*S; continue
    if d[i+33:i+33+d[i+32]].decode('latin1').split(';')[0]==name: return struct.unpack_from('<I',d,i+2)[0]*S,struct.unpack_from('<I',d,i+10)[0]
    i+=l
with open(SRC,'rb') as f:
  base,esz=isofile(f,'SCUS_972.13'); f.seek(base); el=bytearray(f.read(esz))
print('src elf',hashlib.md5(el).hexdigest())
o=0x20AC44-0xFFF80; old=struct.unpack_from('<I',el,o)[0]; print('old',old); assert old==6
assert struct.unpack_from('<I',el,0x28FEF8-0xFFF80)[0]==0x080829F0
struct.pack_into('<I',el,o,0)
x=0
for w in struct.unpack('<%dI'%(len(el)//4),el): x^=w
print('new elf',hashlib.md5(el).hexdigest(),'CRC %08X'%x)
tmp=DST+'.partial'; shutil.copyfile(SRC,tmp)
with open(tmp,'r+b') as f:
  f.seek(base+o); f.write(struct.pack('<I',0)); f.flush(); os.fsync(f.fileno())
  f.seek(base); assert bytes(el)==f.read(esz)
os.replace(tmp,DST); print('done',os.path.getsize(DST))
