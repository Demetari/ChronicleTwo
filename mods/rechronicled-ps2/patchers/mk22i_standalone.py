# 0.0.0.22i standalone patcher (PS2 ISO mod). usage: python mk22i_standalone.py SRC_22h.iso DST.iso
# Writes to DST.partial, reads back, then renames. Never touches SRC.
import sys,struct,hashlib,json,os,zlib,base64,ctypes,shutil
try: k=ctypes.windll.kernel32;k.SetPriorityClass(k.GetCurrentProcess(),0x40)
except Exception: pass
D=json.loads(zlib.decompress(base64.b64decode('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')))
S=2048
SRC,DST=sys.argv[1],sys.argv[2]; assert not os.path.exists(DST) and not os.path.exists(DST+'.partial') and os.path.abspath(SRC)!=os.path.abspath(DST)
E=[('d01f01', 316798976, 1902864), ('d01f09', 319682560, 1899312)]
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
  f.seek(base); h=hashlib.md5(f.read(esz)).hexdigest(); print('src elf',h); assert h==D['E'],'source is not the 22h ISO (ELF differs)'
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
