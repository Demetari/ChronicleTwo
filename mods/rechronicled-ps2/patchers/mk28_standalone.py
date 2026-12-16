# 0.0.0.28 standalone patcher (PS2 ISO mod). usage: python mk28_standalone.py SRC_27.iso DST.iso
# ELF-only patch (class hue restored after status tints, top-right Gilda HUD popup w/ running total replacing message-line popup, debug Edit mode slots -> Title to free code space). Writes DST.partial, verifies, renames. Never touches SRC.
import sys,struct,hashlib,json,os,zlib,base64,ctypes,shutil
try: k=ctypes.windll.kernel32;k.SetPriorityClass(k.GetCurrentProcess(),0x40)
except Exception: pass
D=json.loads(zlib.decompress(base64.b64decode('eNptVruuYzcM/BXDtQuKFF/pUwYIkHSLLXzt659Y7L9nKB3p+Ga3OxZH0pAcjvzj+s/1j8v1bq/W2/2l8njwXfX5DM3Hy7zF58fzztfb5fpnAVmJ+fV8vJgafajdH57m/vn5QXdPHsB/Cygve9zvbGyP1+c9WvvgoP4kjo+7PNMK+DeA3745SajdLtyVKTM5bxczc2vJ9P12GQAjLDI4smi7XYLFd6jfLq5u1izjdumc5ITdtgFY5XChDFF8ti5No58AZ6wis6QmjQaCLdN6bAT4dZwrou4HQDrlPiKKn2SkSo8JUAvtfQPA0qjLYHYAiJHtBmCbiqUdBLp47zv/BEVrTiMyAYLmxGaYNs7vqKUf5wuZyGKYRAOg1MlmFZg7efQNmAwVFIoDGCFdET9PqMSoeZgWFp+mnptCNh4HOBF0gwM4muwYOImrhNjkh6stXXnv5sqbXFt615FMCGnTfcTIuwDSBlfODmCcRUoGQXBrzcdhv1whPJSFRR/1BB/oINqO49pG5E2dHTWq5HvrvkvU61gxY0YTZ7kaU2ydgFEJsCm2h/yOYonDoGFKpQIweuSNTo5aWkyCWEvExSEdEmbfgJJihAmo5aTQQCFXvHpH++q37Iswg4xoj7rEuzCOOLmNOUmCLp2HiA9yp4acj9EUKjH8wm10FjmqgJX9hlxMZjiBRimKZQnddoljKgsDpaPhi+VOo+bE0GVFu966bDuNau3XLhZL102iRqW6iPHTKvexs1ONCHbWDNpwJIjdzvwBqJ43lK8PhZ0b52SgLDxG57hRV3xMxsl57xs1+ppLMMZrX8i0XEOPwmQoarPjh6s4fKvisKeasTwPiG0LdQNMQaDdFa2BYFxiwUNrhNtbt9xxW57R8r1QNQe/6cHyEgBAJqpXUQ0AZ8zJrkaPRRoWVJ+YBrjNvlUXK0i2qsnJWpXZ1+vpdRPbLBz2s+IHJ7gxjRSkHEu79M1vzAK0aZrDy6rr8G783ohYXjEkicI1XnYGMqUxwYChqgVsDDmlbYZVTZrM4HfLIpEyz/WjYDIoY1yE6JBbtzjEBPv3GYdo9X+iHlOW5dUbYW/edJymjef8F6AW0UaGqcoaYxRuh/ub8cwHkdEhPTlYrAfC9cukLMBRFUOx7H1Sdty+etsemQWI6V2HtGa7xnof60eXNM9AzA2of6Icm2rOOoNMD0cZ9rqtCxosbioKb+tIrZirRsnhfKkWYDVuP1AVgCb6eCvhUjGev1ZNo76CPowBT9BwQ/QDb/IZHB2bazOIcnxH9PoX/hf9+PnzPzx7+0k=')))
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
  f.seek(base); h=hashlib.md5(f.read(esz)).hexdigest(); print('src elf',h); assert h==D['E'],'source is not the 27 ISO (ELF differs)'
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
