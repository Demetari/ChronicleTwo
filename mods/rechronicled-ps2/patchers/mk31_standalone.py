# 0.0.0.31 standalone patcher (PS2 ISO mod). usage: python mk31_standalone.py SRC_30.iso DST.iso
# On top of 0.0.0.30: Underground Water Channel back floors (fall ~200 units over 20+ frames -> same floor re-entered one level deeper via the dungeon exit path, no heal; +10%/depth monster HP/ATK (non-boss); chests from deeper floor table; exit returns to chain start; cap 99). ELF only, DATA.DAT unchanged.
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
  f.seek(base); h=hashlib.md5(f.read(esz)).hexdigest(); print('src elf',h); assert h==D['E'],'source is not the 30 ISO (ELF differs)'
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
