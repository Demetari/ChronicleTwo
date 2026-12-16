# 0.0.0.22g standalone patcher (PS2 ISO mod). usage: python mk22f_standalone.py SRC_22f.iso DST.iso
# Writes to DST.partial, reads back, then renames. Never touches SRC.
import sys,struct,hashlib,json,os,zlib,base64,ctypes,shutil
try: k=ctypes.windll.kernel32;k.SetPriorityClass(k.GetCurrentProcess(),0x40)
except Exception: pass
D=json.loads(zlib.decompress(base64.b64decode('eJxtV7FyZTcI/RWPaxcIEELpU2YmRbpMit3Y+xM7++85INB7zu64eXNBCI4OB/z99ffX315eRb7+q/7+Vd7H3Px1vK8P8y8fzvuDvpja69vL61/huMa7bP/gL/Ll/St/0N7k9u83Hx/v38a35eH4Jxz//lt1+bS3F3p7YRo2htD+5+0lv7vjo/gin6TXgZe0w+a3l0G0mNkZDnQNiMib5iBT4TLwGIaIZrZMnn4idpkXxzH1KcQzQygcaIm1w/m4puJOXKi4BF/X5nJwOg6GNA2/jZR1bL52LftyoQpAk/mmEDW78tAhYfW93cy9rKfgyWTHvGnRMtM2R3rEtGUwLlJgM4+J47LBNrb3ScMtg9usCTW7Ix+vwlxEtR3OW/CeOtUrNQRoaPCXDkAOAcrB55zeEYaVgwOUcli4TToHTuwG3hpRy86qTm3XpsncAM/7s9/UlQ+8pjsuKQfhm/q2cjDegLUd7KY+Awgjx/NrQxfUGwMhkVzmqLTX9DU7ccUZER64QCMWYLft8Qjt4BFhgZlkySuZgjLGbPAm5xVDFZzNdBFKTS66xcZFKDeiZQ0bROgarIgH7CX7JlCaIGHbi3hjyj6ITRUnfwTw00uykBj/oohqjoU69TTPJDzEZciyfodgxs8ZZGsUg+JJkCiQ9yYvuz4IlHcBZmcQsRNwf2CQ5ciceNx133HzxUDjHR1tpmSrA2x7YBBvBoLxIORQDMuO7BIznXppuw7x0tPm6SJAAh758LYiQVlronVgdZZVhsATcI0NqcEVMnQuhqi12dLMM/CC2ffsk8E3mECuZGZj0oIgnHTVadtotKCxXfNhAqg+42LTpUKjmS3ZGWDcgmkQtO6+hgSPF0oKnj7oNuoxJXqCrq7K6QBF8wbLn4DrcMHZcMAPCWSRCF5BRpkP/5eiiMU7S4LWyi0z6B/HGeY4DvUezQsJ6ocRsrETDyYB1F1kUCVj28bjoKoFkQUK0vZKDSPE87hO6H8XGkzM4Ctk5bL6UiZYH9Gjb3g2O7gLc6rOpznJfgGMa0uDjBnAwBPqdM+XcuDEbGA38uuukl3ITUXrZiWg1j4zNMz2+fxG00cxVXzSMeCDVDv3rdk8oQUDIb3VBu3Ttyr5kcQVo4/+X7WWfsT5BAgTcC59mO0h5Bi2HZRPLqgQgHcFKelQymWMYWE/XcU3k72PhKGxyiaFDZp1+Ir5J9KFSwGzUdvoZIBrvYsqPTEy4gK4vjPZ7jEB9hoPpfN7th4N4onR/lPKl+xBSHsWCk2eIzLmT86EjAw6Vx+oUUcWE/1cbfM8mZg8RtmDrtkrNHaG2psgvnxHjB7NxY6Uop5ajMUD4nMdkr9YqWJn8hIjDHnu7FLh4YDeziHlWNcEK0cXfiR1YOisx4wSzP22x1SZsVAFFXDR5juFdaeGArOVXYooQcMnGmft21euCU9MOwzgp+9zP5a/nM21EnKbn/bAXPlq2aHSIzjY0VVBL9pZyTBWVlm9iFzLYU1IfL9thQ55WpHqCeDQZAboOSIlAJaydqv3FpELUiyIHX/bfcGc98N3zOrTSUY5AR7wQkKZ1mqjNrwp4LWXtsga1YOzw2762M6kHcaDPjnqz7JZpIf5zDjsQtvorq69HRrxp+Q+bWB26HySO4fPWlxLM96I7NJpf1qCr8PdSH7h4HZ09PRxbdH1uGEHOfJNo2WWUxZQv/3Uj0ZPsUHjOBrzbHCYMkDI227PH5/BDAcM3JWbbA3z+t9hBt2zSgj32fGwlmPq1L9Dm7GzpB3pzlFN9bMDPF7/wP9b33/8+A+dg9EL')))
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
  f.seek(base); h=hashlib.md5(f.read(esz)).hexdigest(); print('src elf',h); assert h==D['E'],'source is not the 22f ISO (ELF differs)'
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
