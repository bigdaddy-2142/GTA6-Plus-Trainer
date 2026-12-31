#!/usr/bin/env python3
"""Merge the guarded MapBlips stability backend (exact input) and Plus's PIC loader.
Native Windows PE loading: no extraction, no manual mapping, no DLL sidecar.
All original backend virtual addresses, import descriptors, IAT, TLS, relocations,
and load configuration retain their original positions."""
import pathlib as P, struct as S, hashlib, subprocess as SP, sys
from rebase_scan import PE
ROOT=P.Path(__file__).resolve().parent
from argparse import ArgumentParser
ap=ArgumentParser();ap.add_argument("backend",type=P.Path);ap.add_argument("loader",type=P.Path);ap.add_argument("output",type=P.Path);args=ap.parse_args()
def pack(fmt,*v):return S.pack('<'+fmt,*v)
def align(v,a):return (v+a-1)&~(a-1)
def u32(b,o):return S.unpack_from('<I',b,o)[0]
def u64(b,o):return S.unpack_from('<Q',b,o)[0]
def header_sections(pe):
 return [(name,vs,va,rs,raw,u32(pe.b,pe.opt+240+40*i+36)) for i,(name,vs,va,rs,raw) in enumerate(pe.secs)]
def dir_imports(pe):
 table,sz=pe.dir(1);d={}
 i=table
 while True:
  ilt,stamp,chain,name,iat=S.unpack_from('<IIIII',pe.mem,i);i+=20
  if not any((ilt,stamp,chain,name,iat)):break
  assert ilt and name and iat and not stamp
  lib=pe.cstr(name).lower()
  j=0
  while (hint:=u64(pe.mem,ilt+8*j)):
   assert hint<=0xffffffff, "Ordinal import not expected"
   key=(lib,pe.cstr(hint+2))
   assert key not in d
   d[key]=iat+8*j;j+=1
  assert not u64(pe.mem,iat+8*j)
 return d
back=PE(args.backend);plus=PE(args.loader)
assert hashlib.sha256(back.b).hexdigest()=="a39c58b38f7ee7ff72af77feb324efe8163dfc6e54690e095a830d108f86e94d"
assert back.base==0x180000000 and back.size==0x49e000 and back.pe==0x110
assert plus.base==0x187000000 and plus.pe==0x80 and plus.dir(9)==(0,0)
assert plus.dir(5)[1]==12 and plus.read(plus.dir(5)[0],12)==pack('IIHH',0x1000,12,0,0)
assert not back.dir(4)[0] and not back.dir(13)[0] and not u32(back.b,back.pe+12)
oldsects=header_sections(back);psects=header_sections(plus);B=back.size
# Each generated PIC thunk is redirected to the backend's already OS-resolved
# import slot for the exact same DLL/symbol. No new IAT or import table needed.
native=dir_imports(back);added=dir_imports(plus)
assert not set(added)-set(native),set(added)-set(native)
symbols={l.split()[-1]:int(l.split()[0],16) for l in SP.check_output(['nm','-n',str(ROOT/'loader.elf')],text=True).splitlines() if len(l.split())==3}
assert symbols['DllMain']==plus.ep
ptext=next(x for x in psects if x[0]=='.text')
_,vs,va,rs,raw,flags=ptext
text=bytearray(plus.read(va,vs))
for key,iat in added.items():
 sym=key[1];at=symbols[sym]-va
 assert text[at:at+6]==b'\xff\x25'+pack('i',iat-(va+at+6)),(sym,hex(at))
 text[at+2:at+6]=pack('i',native[key]-(B+va+at+6))
# New PE entrypoint is a normal MS-ABI wrapper around the original complete CRT entry.
entry=B+va+align(len(text),16)
text+=b'\x90'*(entry-(B+va+len(text)))
(ROOT/'combined_entry.ld').write_text(f'''backend_entry = 0x{back.ep:x};
plus_entry = 0x{B+plus.ep:x};
SECTIONS {{ . = 0x{entry:x}; .text : {{ *(.text) }} /DISCARD/ : {{ *(*) }} }}\n''')
for command in [('as','--64','-o','combined_entry.o','combined_entry.s'),
                ('ld','-T','combined_entry.ld','-o','combined_entry.elf','combined_entry.o'),
                ('objcopy','-O','binary','-j','.text','combined_entry.elf','combined_entry.bin')]:
 SP.run(command,cwd=ROOT,check=True)
wrapper=(ROOT/'combined_entry.bin').read_bytes()
assert wrapper[:4]==bytes.fromhex('4883ec48') and wrapper[-5:]==bytes.fromhex('4883c448c3')
text.extend(wrapper)
assert B+va+align(len(text),4096)<=B+next(x[2] for x in psects if x[0]=='.rdata')
# Preserve loader RIP-relative layout: skip its now-unused import and relocation sections.
appended=[('.pxt',B+va,bytes(text),flags)]
for name,vs,va,rs,raw,flags in psects:
 if name in ('.rdata','.data','.xdata'):
  dest={'.rdata':'.pxr','.data':'.pxd','.xdata':'.pxu'}[name]
  appended.append((dest,B+va,bytes(plus.read(va,vs)),flags))
# All old unwind entries preserved and merge all PIC loader entries and the new entry.
table=align(B+plus.size,4096)
records=list(back.funcs)+[(a+B,b+B,c+B) for a,b,c in plus.funcs]
unwind=table+12*(len(records)+1)
records.append((entry,entry+len(wrapper),unwind));records.sort()
assert all(x[1]<=y[0] for x,y in zip(records,records[1:]))
pdata=b''.join(pack('III',*r) for r in records)
appended.append(('.pxp',table,pdata+bytes.fromhex('0104010004820000'),0x40000040))
appended.sort(key=lambda x:x[1]);assert all(a[1]+align(len(a[2]),4096)<=b[1] for a,b in zip(appended,appended[1:]))
# Expand the header without moving any original RVA. All existing raw offsets
# shift by a single 512-aligned delta. Debug raw pointers get the same fix.
old_header=u32(back.b,back.opt+60);sectoff=back.opt+240
new_header=align(sectoff+40*(len(oldsects)+len(appended)),512)
assert old_header<=new_header<=0x1000
shift=new_header-old_header
file=bytearray(back.b[:old_header]+bytes(shift)+back.b[old_header:])
def wr(off,fmt,*values):S.pack_into('<'+fmt,file,off,*values)
def raw_pos(r,n):
 for name,vs,va,rs,raw,flags in oldsects:
  if va<=r and r+n<=va+rs:return raw+shift+r-va
 raise ValueError(hex(r))
def expect_patch(r,old,new):
 assert len(old)==len(new)
 at=raw_pos(r,len(old));assert file[at:at+len(old)]==old
 file[at:at+len(new)]=new
for i,(_,_,_,rs,raw,_) in enumerate(oldsects):
 if rs:wr(sectoff+i*40+20,'I',raw+shift)
dbg,n=back.dir(6);assert n%28==0
for r in range(dbg,dbg+n,28):
 at=raw_pos(r,28);ptr=u32(file,at+24)
 if ptr:assert ptr>=old_header;wr(at+24,'I',ptr+shift)
expect_patch(0x49d100,b'MBSAFE3!',b'MBPLUS4!')
old=b'MapBlips: compatible cleanup fix v2 active\0'
new=b'GTA6 Plus: integrated MapBlips active\0'
expect_patch(0x4830cc,old,new.ljust(len(old),b'\0'))
assert len(file)%512==0
for i,(name,va,data,flags) in enumerate(appended,start=len(oldsects)):
 raw=len(file);rs=align(len(data),512)
 wr(sectoff+i*40,'8sIIIIIIHHI',name.encode().ljust(8,b'\0'),len(data),va,rs,raw,0,0,0,0,flags)
 file.extend(data+bytes(rs-len(data)))
wr(back.pe+6,'H',len(oldsects)+len(appended))
wr(back.opt+16,'I',entry)
wr(back.opt+56,'I',align(table+len(pdata)+8,4096))
wr(back.opt+60,'I',new_header)
wr(back.opt+64,'I',0)
wr(back.opt+4,'I',u32(back.b,back.opt+4)+sum(align(len(d),512) for _,_,d,f in appended if f&0x20))
wr(back.opt+8,'I',u32(back.b,back.opt+8)+sum(align(len(d),512) for _,_,d,f in appended if f&0x40))
wr(back.opt+112+3*8,'II',table,len(pdata))
args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_bytes(file)
final=PE(args.output)
assert final.ep==entry and final.nsec==len(oldsects)+len(appended)
assert final.size>=back.size and final.read(0x49d100,8)==b'MBPLUS4!'
assert dir_imports(final)==native and final.funcs==records
for i in (1,2,5,9,10,12):
 assert final.dir(i)==back.dir(i),i
 r,n=back.dir(i)
 assert final.read(r,n)==back.read(r,n),i
# Verify original sections' bytes changed only in two explicit marker/log patches
# and debug raw data offsets, no old game code or TLS/IAT/relocations modified.
for name,vs,va,rs,raw,flags in oldsects:
 before=bytearray(back.read(va,rs));after=bytearray(final.read(va,rs))
 for r,n in [(0x49d100,8),(0x4830cc,len(old))]+[(r+24,4) for r in range(dbg,dbg+back.dir(6)[1],28)]:
  if va<=r and r+n<=va+rs:after[r-va:r-va+n]=before[r-va:r-va+n]
 assert after==before,name
print("Integrated PE:",args.output,len(file),"bytes, image size",hex(final.size))
print("Reused",len(added),"native imports; preserved",len(back.funcs),"backend unwind entries; added",len(plus.funcs)+1,"unwind entries.")
print("SHA256",hashlib.sha256(file).hexdigest())
