# 0.0.0.33 standalone patcher (PS2 ISO mod). usage: python mk33_standalone.py SRC_32.iso DST.iso
# On top of 0.0.0.32: back-floor depth saved in CSaveData unk_1D298 (8 spare bytes after save_dungeon). ELF only.
import sys,struct,hashlib,json,os,zlib,base64,ctypes,shutil
try: k=ctypes.windll.kernel32;k.SetPriorityClass(k.GetCurrentProcess(),0x40)
except Exception: pass
D=json.loads(zlib.decompress(base64.b64decode('eNptV8uOHDcM/JXFnvcg8a3ccwyQQ25GDo69+xOG/z1FSc3u6Rk/gEGTLZLFYlH96/3P9z/e3lmkf8nXz8/v/KN7/+6f/7X22aJ/cmui398/3t7/Sccv4a/mX/7zh4Wo9a4cP+Krt6+hn/5J6fg3HL9900Gk9vHWWUwlRv1Utn8/3r7ZCA/5eGt43ppbt0Zehvh4I2keFJaHGJsYhcThMGi+Zvgtw+HsFnhhUDngrcwQSSDGfhoN0YiVVLwLgtNAtRwqUh4yI1O4i8TFI8oDT5UE5c3A265H5Og0iyIOpEMR9WK3eXQ0UrIzuJzBaYFhDp8JQQxpMNTZhNcMDWkCLC91Uczn7Ny8XU4uB068ugzpndN5Zhch3crD1hHNNSswcrfBoodd2rSTUPOBA9B/BoyVmqzUuhuHrRRCB4KVw0SztRjO2T44e9Za1SutpttwTWaAlAZ6MZeDTUiATdMJ4FMR1rZH15YlC6lTD/NykMcYxIaMSLjqsIV7A1i66BK9h/aTAE7LowWP9GZwF/w7GeD2yN55RB9S7ASJ8LTl35E9H+hcDznNkuSljn+XJicjAEfzDgRk5uCtgyKVWcJ6OfagwVlcTgUzpgKDszpghn5u88h6mQYz4Jtn7SbWAWOOR0bobZxdFj0d4hoBLA38pzL3W49ncaABJbNPHViD0lVbp/KIiw7gZ8d5nVqdkP1eMtAVsHUB6mWzOZMo2Fi7xfFc2lUDsrRunGJVDleRSGaAUFzGuM5/sg30yboqp0npEoKLR2WgdhWCAxzD88Njc3oJwccbPC189Wyat4aKK1VmFlcRyMLBG4VYHw5O1/G5v54ELgE4c7Kqa/J3KsAUi3tOIVcByNOHejUj4jH2U3JJPQxLUl35/vawIm7fuwP1Eh+58SSxQOAxVflTTQFcL7McVOBkG9XztXIGIBtJpc2vfvSBs1DuGG4Hro/84gnhsY7imWic4wjVxtMcizvNeOq6Ai2sgPbIsi3XA394KuBzxZP5Q2fwc0FQBeelR60hQML3xFNecwAtxFvtBWhrDLZdCr2zvhyFkYJuhRzJYVQ6kiLVG3JZEUcucTEp4LTakuzHCmgoPiAL3TwLLXDyHZmdFpUbcDkEFlBxmVGeQM8ZQGOwE2bzn2aTcwxA69HlFWY5AxAb9xSqV2153C+vAsTaHqBsSwbdUZ8SvA5YqygvD1ACL3Smnq/1M160RfKt9kJMJZs4oKWj8dkxPs2xReXslPS9EDB4Ti/EdM4yHLCcsRHaM+BC7bw3+GOzhLZkOMY+kcXO8N69zHEMNZvPFQSCjfNopkes102l0+lg11W+NM0hacXSqZO1ymuctcZoyXOt8useK484d/lag8i4atB1MYQEQC9GPbXrJk8QUiWg9gePxB5W+Yo7FIGruD05a5lP4BGWT3SOdbB2+VRcYGm1O8XpustflbbvNKc8zqueSlEmm7blkcaCD7OH88pBbhqJ7ozMvRzirpE49Mxx3hkvGrlvYDUMsi4kp4jtYCMOHNYQbQLaixy13XQO3wodJB5+HhHPOHTAefRTL2sib2+rSq3J0/uqeM7ytisiP2awiFvZH5fFiwNuCzaroNTBqnNmjq06dH6uPB/BU5YdV3XMGXxBWdGqUbas4FwEkdIN3R8B+Om5I5lTscq40ur5vlt1uAZs3qECATVLhgRIy3Eta6oxPjipXW/Xh9XWVR0zbeNVQbbvl5iF/WmFr0zcpmv+1eJ2Qso5/hz2fWWq8X+O4ZuAjo07v3dRW6Ufe8Vi3bjP+wVGXvfn4XSQy315ogP1AbXKvjT5SBwXE1je/8LH9q/fv/8H20Y6Xw==')))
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
  f.seek(base); h=hashlib.md5(f.read(esz)).hexdigest(); print('src elf',h); assert h==D['E'],'source is not the 32 ISO (ELF differs)'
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
