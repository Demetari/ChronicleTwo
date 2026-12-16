# 0.0.0.26 standalone patcher (PS2 ISO mod). usage: python mk25_standalone.py SRC_25.iso DST.iso
# ELF-only patch (L3 7-step minimap rotation + dimming). Writes DST.partial, verifies, renames. Never touches SRC.
import sys,struct,hashlib,json,os,zlib,base64,ctypes,shutil
try: k=ctypes.windll.kernel32;k.SetPriorityClass(k.GetCurrentProcess(),0x40)
except Exception: pass
D=json.loads(zlib.decompress(base64.b64decode('eJyNVsGOI0cI/RXL5zlQQAGVe+6RkttqD7Zn5idW+fc86K5qz7gj7c4erIIq4PEe9K/r39c/LtePxyOEg9yE34Xa7fZ4yMfHXe/Gcuv9+na5/pOO7VM/5fP9EfzxuL3f75/3dG9yv7l+9tstHf+C448f0nrnt0sj8tadQ98uZpYBhH++XcpubxcWMyVEgS8PjY7nxnQwwiVu4qNTwE5MQyJomvNNUpPeOjzXcdRxDGfPCM7Gw2M+6lxRQ6l30iND0+lQaQ0VTnMmyORDpzkQSno+3gieo8eI4BjTjDuUtZCQR3Sb51GH2vGPsy4Kifnm4Cy0m3MbbUuJI0Tm5WEZ03o0sbG5ivs0GxVOoirD10vSeJoTJyEyaSRZkRNAWjBbYusGK2viyJksUdutrTrTbYRq4eE2uLeIabe94Nbgs3CyLLLA8w3nzIpAgXmP88yDWtXmQsw2C+Kou0mhthpryRExxZ97tbi56cTQxArgYcAhNmawosh5W2nl0HF9oZNFOSBkoG6vz2pk0NQGjzhenbeT4/T0WnGaetsTbBS6M8Nsp0VDBVk03oH/4MlnS+JSycSGI6U8DqeWdS/t4Cc4gvzosNuzdpAugyfTqNWGGOjtyGRFw9oy6leFshICQ0+2PLIT+DHKETkobdCkMd+DUWiE9I3SRiho2a30q6BVoQwK6wZHWkvdpI5nA47IXseKa/pMVDgGpMEr8e8aJ96Jl8ZSOKyIu24uPNJdTKCUxvz9Zmob/1NHFCvRRCakAUQbo/Qhg6zFakBqGzwPYOtjTRzr015N6QG2l/TXvWGHLGhDH50fMQFk2ikD0EsvUBgk7Ic9UQJXRq/5ItCmNh0zMLdt1uF14WLqMmRkaAkRktUr8kSCeUZ2rV5g7jAEILIcMnSWJsWcJEcMEGfF5o3NSS8agH22tjj8ZS2AyqzWD4dNyawYKTUqG4P6fbWJi9NLPcUEDFsMi+WQz3YsJq86khKmvgIkqZfKlqB4vT8XF3MqKckUKl2PvuybKzD0RhJq4ZrPNQxmpwTtOK7eKfEZUPZ/QPk2W17wyYgd5bOcYBN05M5n2MS21EIgnVN0alNhkCMdagsdXcWMLa0dlIOMw54efqpetvXUIZAvYEmyN3LB5Go6IaHQxukRTwRcxlajEFMPE9ZPcJVtsaCtcgKuZOmAMBgDKB+CwrDPV26ltjKbv7ZAuBTfsWp6Bv/eBUmOR8NnAbZfe22CJMXzA8TitQFSm6qlSlv01YAjeLIbO8hr1mxdOKpObjcR4OpPo0aK0nVsp2BtoxqsQtQ4wyuZDUKhYEzHE8CS4upSO+EFrhrXKAOfPH5CWkmm5/5q/QSr5EyD+ij8hK5ShC9zdWoDy9bTNZxEOyZ+yUFAGDBxFR6b+hzLRDDf17OjANPA9tJam20QPpDGstsUp+sxGrgWHecmMc589p+t7uXy3z5k61D8aYSmHfFE94SxSrxYto+xn3C4/vlbH+v//gfme29O')))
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
  f.seek(base); h=hashlib.md5(f.read(esz)).hexdigest(); print('src elf',h); assert h==D['E'],'source is not the 25 ISO (ELF differs)'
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
