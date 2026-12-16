# generic one-word ELF patch variant builder (idle priority). usage: mkvar.py SRC DST va:old:new ...  (full 32-bit words, hex)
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
P=[]
for a in sys.argv[3:]:
  va,old,new=[int(x,16) for x in a.split(':')]; o=va-0xFFF80; cur=struct.unpack_from('<I',el,o)[0]
  assert cur==old,(hex(va),hex(cur)); struct.pack_into('<I',el,o,new); P.append(o)
x=0
for w in struct.unpack('<%dI'%(len(el)//4),el): x^=w
print('new elf',hashlib.md5(el).hexdigest(),'CRC %08X'%x)
tmp=DST+'.partial'; shutil.copyfile(SRC,tmp)
with open(tmp,'r+b') as f:
  for o in P: f.seek(base+o); f.write(el[o:o+4])
  f.flush(); os.fsync(f.fileno()); f.seek(base); assert bytes(el)==f.read(esz)
os.replace(tmp,DST); print('done',os.path.getsize(DST))
