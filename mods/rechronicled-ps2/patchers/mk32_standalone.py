# 0.0.0.32 standalone patcher (PS2 ISO mod). usage: python mk32_standalone.py SRC_31.iso DST.iso
# On top of 0.0.0.31: back floors in every dungeon (non-boss), "Back Floor N" HUD plate, jester chest on even depths. ELF only.
import sys,struct,hashlib,json,os,zlib,base64,ctypes,shutil
try: k=ctypes.windll.kernel32;k.SetPriorityClass(k.GetCurrentProcess(),0x40)
except Exception: pass
D=json.loads(zlib.decompress(base64.b64decode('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')))
S=2048
SRC,DST=sys.argv[1],sys.argv[2]; assert not os.path.exists(DST) and not os.path.exists(DST+'.partial') and os.path.abspath(SRC)!=os.path.abspath(DST)
E=[]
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
  base,esz=isofile(f,'SCUS_972.13'); DAT,_=isofile(f,'DATA.DAT'); assert DAT==2828*S,DAT
  f.seek(base); h=hashlib.md5(f.read(esz)).hexdigest(); print('src elf',h); assert h==D['E'],'source is not the 31 ISO (ELF differs)'
  NW={}
  for n,o,s in E:
    f.seek(DAT+o); a=bytearray(f.read(s)); h=hashlib.md5(a).hexdigest(); tgt,srcs=D['M'][n]
    if h==tgt: print(n,'already target'); NW[n]=bytes(a); continue
    assert h in srcs,(n,h)
    for i,b in srcs[h]: a[i]=b
    assert hashlib.md5(a).hexdigest()==tgt,n; NW[n]=bytes(a); print(n,'ok ->',tgt)
  f.seek(base); el=bytearray(f.read(esz))
  for o,n,ol in D['P']: assert struct.unpack_from('<I',el,o)[0]==ol,hex(o); struct.pack_into('<I',el,o,n)
  assert hashlib.md5(el).hexdigest()==D['T']; el=bytes(el); print('elf ok ->',D['T'])
tmp=DST+'.partial'; shutil.copyfile(SRC,tmp)
with open(tmp,'r+b') as f:
  for n,o,s in E: f.seek(DAT+o); f.write(NW[n])
  f.seek(base); f.write(el)
  f.flush(); os.fsync(f.fileno())
  for n,o,s in E: f.seek(DAT+o); assert f.read(s)==NW[n],n
  f.seek(base); assert hashlib.md5(f.read(esz)).hexdigest()==D['T']
assert os.path.getsize(tmp)==os.path.getsize(SRC)
os.replace(tmp,DST)
h=hashlib.md5()
with open(DST,'rb') as f:
  for b in iter(lambda:f.read(1<<24),b''): h.update(b)
print('ISO MD5',h.hexdigest(),os.path.getsize(DST))
