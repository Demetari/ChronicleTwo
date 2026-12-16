# 0.0.0.22h standalone patcher (PS2 ISO mod). usage: python mk22h_standalone.py SRC_22g.iso DST.iso
# Writes to DST.partial, reads back, then renames. Never touches SRC.
import sys,struct,hashlib,json,os,zlib,base64,ctypes,shutil
try: k=ctypes.windll.kernel32;k.SetPriorityClass(k.GetCurrentProcess(),0x40)
except Exception: pass
D=json.loads(zlib.decompress(base64.b64decode('eJx1VDmOG0EM/IowsQLeh3OHCzhwtthAWkmfWOzfze7p7pFsGFBAschi8ej52n5uP06b440z7nThy+1Kd8iEsM9H4P32wIfHdj5tv1vgNS9seIvUT7uwqxFenW8Eicr0uLfAXxX4/k4GFOeTmbkxSZkEqKnk9nE+NZipfCmhDOh2PpUCDwecsPUUo0yGIoIgNdGBSrnqh1VkuaQSBNE0ycpGYuaJVX0s5SlTB8PUoaUjII3RxStMOKYGLQ2mgOgEjRzSNcoesEFv0NJ9L64YGWzRcGQWH020vhG7mczENAOiFW8sxCKclgNQbJl/A62kvMzUSjdq7BUbHK8zJY8kpDU2p9ehCrhoyZywjamCp7CzDH90p3OqRVcANWcInWWjjZsLLHoWQ0PUWTJKUnWgIG3HNVukgST1rOrwn+Wnve7ShLIfwI6XwOfFWJUMIlyovOwFwRpL58a61GjZYysETwMZATS9/w0AauvOOp3+b9kRsjja7RBXA6j7KoYtOwsLatfBTmbKbYTTlpgs0VupFpajVe6SvB5cqMGBxELIGOAgYVoIZi3cDsQOhDFhyY/xwOaQD/9ev483JBcV76devbYTqA9C4IENMgLJ/WS4zqsfVT1ExzSqZBUUTzc6IvpZudehoWTZdSBaj0GfSGJ3h7FHvTBEWVi/L2x6P8q3vdV36ev7+w85hwVE')))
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
  f.seek(base); h=hashlib.md5(f.read(esz)).hexdigest(); print('src elf',h); assert h==D['E'],'source is not the 22g ISO (ELF differs)'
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
