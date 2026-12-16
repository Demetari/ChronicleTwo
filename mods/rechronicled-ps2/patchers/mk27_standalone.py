# 0.0.0.27 standalone patcher (PS2 ISO mod). usage: python mk27_standalone.py SRC_26.iso DST.iso
# ELF-only patch (per-monster variant byte, class hue pulse, lock-on [Brute]/[Fury] label, Gilda pickup popup). Writes DST.partial, verifies, renames. Never touches SRC.
import sys,struct,hashlib,json,os,zlib,base64,ctypes,shutil
try: k=ctypes.windll.kernel32;k.SetPriorityClass(k.GetCurrentProcess(),0x40)
except Exception: pass
D=json.loads(zlib.decompress(base64.b64decode('eNqNlr1uZDcMhV9l4NoFRVIilT59gKRbbGF71y8R5N1zSF1yroMtMtNc6FAS9fFH+vvlz5ffHi/jUz/l88eH88+Ptx/v75/vP4TGkPc308/59vby+nj5/f8a/hWGPIkZhp9Mg97nevuwvcx+/nynN9vMYfgHDL99kzEXvT6WEC0ZJPjkIbYn+ffXR8r6+rAFkXWGJemSOSaV7K8PWexkvHfKvo1tXbLx6wOzWJYrzUla4wu2E84bp7xVuEWPIQiQaRvWn7HkoFrUNScv3ootyxP3OMf2PUXxyZt04selb073hGyN2J3nMh57lIwx23uQxoZr+pC1j7YoDj6MeCjH3iyqAp9K1lxZxc+5CmbJnjIOT2veYF7yOH7NtVeEgje+XFVLxooIozlOrH3axScWhq1sJODF9gS8ws/Jyu65vTmNVZIfvLZt8s65A5wuEEvgz1TBnzjgL8XfrFS4MxBM5wUEiXkv4PDaWOFYBC340lqzJuqBJCY0OSgQcFLFdKk3w9iiUurKwhVTQGFvWYG4KMz0RjkI0By1V3LUAX1L7AsnZeAYjSCyduG3zbmggp6nMQ2P3Do72hzM6YUL+1ylI8KxLtgx4pnr+kIWh4Ei6fbenPXgokxOZRB4sA4PXo5kmEiFqbNVvS8aoZlIfqzqbQHPgc0QWLm8MYTC2oOZ4SNfemoZJTS4xZgx5nDkNr4QR5nIoZKDmxhIjUjbi0sKegIq4E/pAMKATbQN4BZqY2M5VvrFuaMR4GSYMyUqVQI3UqH1BMdsKN4443/AeFYgeo+5juMACh0BboMgZzR9ktghN5GATu1B7jpZ3GhdENGHhBpONojK2l+x31+aVqQdD7TTS57RJdJNRg3NU8DYbGQ3cuy0UTT5Sbu0zOsYaBOZrSUSmRa9a2c0NbpIL3zaBUlEm7X7ga82yHQytPPsjiwAtHxcLoeBH5fvXTvGM1poKYtwkviO0kRqtZ5tDgQIHke1CtohCqV0L89M0wlq4RQYUpzj02WI77Wbh18OsSF/3Ho8YnNFLCfKdKTC1dzTYOWOSMExMjonkKsMmJ49gf0LuLbQL3dScWu5e4Y9ayPuhMs1Rp8YcufWFuvcgLzH/kKuDGK/YWhttPQOrnXNNkd8g9daFAvOxXLzSW4+Md3RtcXlkxhfxy12ZXE61VZCTo07uzbQE6sLWQ/7bWW9MSuDeeoMIU4aT3ZtgFGPi5FOl210ZZB9Cq+UyITi1lpsiZpDM49rKLG1li0AHerOKnId58ZFYPewpms5vKwIl+YnwXC3zNyjSbdB5PZwDOH+uINug+iXeBAtv0EuMRtRPjdG3BE9KXJcR+TlnfClSiT4EAE4oxvglrXkOE/jbdlzjg7s6kW3xEhxnA7HzTu/8bYejplkNzt8S8lSxCPL0XblybllOIW1MPMJu7Vo0hOd3+2Ou+RM8ZTPeS7YLUf4RCcaU/hwWJeo1akvxj2ejNTRZ5WLdYunNRXiGs72iNtlxrttPRm3vm7viBvj0vP5DXs8CiMZGnPr0REimDhMpOrh3Oq5ybAz5WOoWZeB8YkXqCeHhN3i8Q0P1iypol1ypjnK+3pFFe2WtS9i3JM33G3g5zbcYMPPPJZs5vFmtKyOJt76yn3xSHZ/lmSA6ddZXtDn8ziERSRfjogZ4R0hq2o8lYg4EhPvexP+IoTj8DneU2pflHyFOKbg1RnC93/+BZhC0PU=')))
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
  f.seek(base); h=hashlib.md5(f.read(esz)).hexdigest(); print('src elf',h); assert h==D['E'],'source is not the 26 ISO (ELF differs)'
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
