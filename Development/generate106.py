#!/usr/bin/env python3
"""Selective migration of original Plus modules. Requires exact old companion and new vanilla image.
No old trainer executable bytes are embedded except expected patch signatures from 1.0.6.
"""
import sys, pathlib as P, struct as S, re, hashlib, subprocess as SP, json
ROOT=P.Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT.parent))
from rebase_scan import PE
old=PE(sys.argv[1]);new=PE(sys.argv[2])
assert hashlib.sha256(old.b).hexdigest()=='e2d35a273d23095d2e1f060836c834b281e81230d01f6007e6fc1ade1236b966'
assert hashlib.sha256(new.b).hexdigest()=='d783c524e23d2a2e47be58b54e0463ddc371026839c6f43e09e202280d8ce5a7'
OX=0x1c8c000; NX=new.size; E=0x52000
source=bytes(old.mem[0x183f0:0x183f0+E]); payload=bytearray(E)
def off(r):return r-OX
def take(lo,hi):payload[off(lo):off(hi)]=source[off(lo):off(hi)]
def put(r,b):payload[off(r):off(r)+len(b)]=b
def u32(x):return S.pack('<I',x)
def i32(x):return S.pack('<i',x)
# Only the previous standalone MapBlips bridge and ESP/siren modules are retained.
# Remove chains into layout, tuning, bounce, search and indoor-sprint code.
ranges=[(0x1c8c000,0x1c8e0df),(0x1cd4013,0x1cd4699),(0x1cd4913,0x1cd4a16),(0x1cd4a29,0x1cd50d2)]
for lo,hi in ranges:take(lo,hi)
for lo,hi in [(0x1c8e0df,0x1c8fab0),(0x1c96000,0x1c960a4),(0x1cd4699,0x1cd4840),(0x1cd50d2,0x1cd5555),(0x1cdda00,0x1cdda08)]:take(lo,hi)
# Remove wrapper calls whose work is now scheduled explicitly by new hooks.
skip={0x1c8c004,0x1c8d26e,0x1c8d520,0x1c8e0d4,0x1cd432a,0x1cd4391,0x1cd49b5,0x1cd49ca}
for r in skip:assert source[off(r)]==0xe8;put(r,b'\x90'*5)
# Row descriptor: 1.0.6 kept the 0x50 registration input size but changed the
# runtime option record stride. Native map page is 4 rather than Plus page 20.
pat=b'\x48\xc7\x44\x24\x28\x14\x00\x00\x00'
count=payload[:0x126a].count(pat);assert count==37,count
payload[:0x126a]=payload[:0x126a].replace(pat,pat[:5]+b'\x04'+pat[6:])
# Correct the stride in the two regular-color return hooks. 1.0.6 uses 9*32.
assert payload[off(0x1cd45bf):off(0x1cd45c6)]==bytes.fromhex('4d69d208010000')
put(0x1cd45bf,bytes.fromhex('4d69d220010000'))
# MapBlips and lights retain their prior defaults.
# Balance the backend module reference on every valid bridge update, using
# the now-retired bounce call site. Incompatible modules already release it.
skip.remove(0x1c8e0d4)
# Verify APIs by their PE imports rather than addresses only.
# Explicit mapping derived from exact normalized functions + aligned refs + direct disassembly.
M={
0x21d900:0x263760,0x26c5d0:0x2cc290,0x278f70:0x2d86d0,0x270a10:0x2d09d0,0x27a4e0:0x2da1c0,
0x24f710:0x2aa5c0,0x605308:0x6ba378,0x605378:0x6ba3f0,0x605208:0x6ba240,
0x646920:0x7019d0,0x669fb0:0x72b680,0x669fa0:0x72b670,0x66a418:0x72bae8,0x684860:0x746f80,
0x57eb90:0x62e950,0x1a230:0x1cd50,0x2a4780:0x309550,0x28db40:0x2ee660,0x28bd50:0x2ec8a0,
0x18723ec:0x229f2ac,0x187229c:0x229f15c,0x18721aa:0x229f06a,0x18721ac:0x229f06c,
0x1d28f0:0x20b070,0x46e3a0:0x503a40,0x16ea70:0x19c9b0,0x16fcc0:0x19dcb0,0x46cee0:0x502580,
0x16ee00:0x19cdf0,0x16f010:0x19d000,0x16ef80:0x19cf70,0x16ef30:0x19cf20,0x4f17c0:0x5989c0,
0x16cda0:0x19ac10,0x40f6a0:0x49c710,0x149f0:0x16e50,0x477020:0x50c740}
# new link address remains symbolic: runtime loader relocates each external disp32 by -delta.
af=[];nf=[]; patches=[]; mapped=[]
patline=re.compile(r'^\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s+(.*)')
# Exact isolated disassembly, never interpret embedded constants as code.
tmp=ROOT/'original-addon.bin';tmp.write_bytes(source)
for lo,hi in ranges:
 out=SP.check_output(['objdump','-D','-b','binary','-m','i386:x86-64','-Mintel','--insn-width=16','--adjust-vma='+hex(OX),'--start-address='+hex(lo),'--stop-address='+hex(hi),str(tmp)],text=True)
 for l in out.splitlines():
  if not (x:=patline.match(l)):continue
  r=int(x[1],16);raw=bytes.fromhex(x[2]);ins=x[3]
  if r in skip or r==0x1c8e0d4:continue
  if '[rip' in ins and (q:=re.search(r'# 0x([0-9a-f]+)',ins)):
   t=int(q[1],16);at=raw.find(i32(t-r-len(raw)));assert at>=0
  elif (q:=re.match(r'(?:call|jmp|j\w+)\s+0x([0-9a-f]+)',ins)):
   t=int(q[1],16)
   if OX<=t<OX+E:
    assert any(lo<=t<hi for lo,hi in ranges),(hex(r),hex(t))
    continue
   at=len(raw)-4;assert raw[at:]==i32(t-r-len(raw))
  else:continue
  if OX<=t<OX+E:continue
  assert t in M,(hex(r),hex(t),ins)
  n=M[t];at_r=off(r)+at
  payload[at_r:at_r+4]=i32(n-(NX+off(r)+len(raw)))
  af.append((at_r,-1));mapped.append((hex(r),hex(t),hex(n)))
# Free valid backend reference before returning; use existing five-byte call to a helper
# in the spare RX page. The helper tail-jumps through verified vanilla FreeLibrary IAT.
# At original tick return rcx=backend. On failure the previous code bypasses this call.
wrapper_base=0x50000
def extcall(at,to,kind=0xe8):
 p=bytes([kind])+i32(to-(NX+at+5));payload[at:at+5]=p;af.append((at+1,-1))
def intcall(at,to):
 payload[at:at+5]=b'\xe8'+i32(to-at-5)
def wrap(at,original,extra):
 # Input RCX/RDX/R8/R9 preserved to original call, original returns void at these sites.
 payload[at:at+4]=bytes.fromhex('4883ec28');z=at+4
 extcall(z,original);z+=5
 for target in extra:intcall(z,off(target));z+=5
 payload[z:z+5]=bytes.fromhex('4883c428c3');return z+5
# If MapBlips is absent, old bridge exits earlier. FreeLibrary called through IAT tail stub.
release=0x50100
payload[release:release+6]=b'\xff\x25'+i32(M[0x605378]-(NX+release+6));af.append((release+2,-1))
intcall(off(0x1c8e0d4),release)
# Register rows before native bindings & profile load.
wr=[]
for loc,orig,fnlist,at in [
 (0x2a3ebb,0x3ef270,[0x1c8c000,0x1cd4013,0x1cd4913],0x50000),
 (0x2a446f,0x2d7ea0,[0x1c8d26a,0x1cd4326,0x1cd49b1],0x50040),
 (0x2a81e5,0x4f92c0,[0x1c8d51c],0x50080),
 (0x11804e,0x4ffb00,[0x1cd4a29],0x500c0)]:
 end=wrap(at,orig,fnlist);wr.append((at,end))
 if loc==0x11804e:
  exp=bytes(new.read(loc,7));assert exp[:3]==b'\x48\x8d\x15' and loc+7+S.unpack_from('<i',exp,3)[0]==orig
  b=exp[:3]+i32(NX+at-loc-7);nf.append((loc+3,1))
 else:
  exp=bytes(new.read(loc,5));assert exp[0]==0xe8 and loc+5+S.unpack_from('<i',exp,1)[0]==orig
  b=b'\xe8'+i32(NX+at-loc-5);nf.append((loc+1,1))
 patches.append((loc,exp,b))
# Default Home only: native startup descriptor sets the default; saved binding remains native.
r=0x2a39dd;exp=bytes(new.read(r,7));assert exp==bytes.fromhex('c745072d000000')
patches.append((r,exp,bytes.fromhex('c7450724000000')))
# World ESP exact matched render sites. One changed function reidentified via surrounding call sequence.
# Assert every native target and original opcode, not just location.
world=[(0x62adc6,0x62e950,0x1cd44bf),(0x62bab1,0x1cd50,0x1cd4551),(0x62bacc,0x1cd50,0x1cd4551),
(0x62bb4b,0x1cd50,0x1cd4524),(0x62bbec,0x1cd50,0x1cd4524),(0x62bc42,0x2ec8a0,0x1cd4671),
(0x62bcb1,0x2ec8a0,0x1cd4671),(0x62bcf6,0x2ec8a0,0x1cd4671),(0x62bd3b,0x2ec8a0,0x1cd4671),
(0x62bd7a,0x2ec8a0,0x1cd4671),(0x62bf1e,0x1cd50,0x1cd4551),(0x62bfb2,0x2ee660,0x1cd4649),(0x62c023,0x2ee660,0x1cd4649),
(0x62c9cc,0x1cd50,0x1cd4524),(0x62f409,0x309550,0x1cd457e),(0x62f413,0x1cd50,0x1cd4524),
(0x62f648,0x1cd50,0x1cd4524),(0x62f6b6,0x309550,0x1cd457e),(0x62f7de,0x1cd50,0x1cd4524),
(0x63a39f,0x1cd50,0x1cd4524),(0x63a3b9,0x1cd50,0x1cd4524),(0x63a3d3,0x1cd50,0x1cd4524),(0x63bc42,0x1cd50,0x1cd4524)]
for r,t,d in world:
 exp=bytes(new.read(r,5));assert exp[0]==0xe8 and r+5+S.unpack_from('<i',exp,1)[0]==t,(hex(r),exp.hex())
 patches.append((r,exp,b'\xe8'+i32(NX+off(d)-r-5)));nf.append((r+1,1))
# Native regular ESP color lookup returns same r9/r10/r11, with updated stride 0x120.
for r,h,d in [(0x2bc16a,'410f1101c3',0x1cd45ae),(0x2bc1e7,'41c7410c0000803fc3',0x1cd45b4)]:
 exp=bytes.fromhex(h);assert new.read(r,len(exp))==exp
 patches.append((r,exp,b'\xe9'+i32(NX+off(d)-r-5)+b'\x90'*(len(exp)-5)));nf.append((r+1,1))
# Copy only unwind records belonging to retained functions and their exact unwind blocks.
uwrecs=[]
for i in range(77):
 a,b,u=S.unpack_from('<III',source,0xc000+12*i)
 if not any(off(lo)<=a<b<=off(hi) for lo,hi in ranges):continue
 # first header slot count, padded to even; flags none expected
 assert source[u]&0xf8==0,(hex(u),source[u])
 sz=4+2*((source[u+2]+1)&~1)
 payload[u:u+sz]=source[u:u+sz];uwrecs.append((a,b,u))
u=0x10100;payload[u:u+8]=bytes([1,4,1,0,4,0x42,0,0]) # sub rsp,40; UWOP_ALLOC_SMALL opinfo=4
for a,b in wr:uwrecs.append((a,b,u))
uwrecs.sort();assert all(x[1]<=y[0] for x,y in zip(uwrecs,uwrecs[1:]))
for i,row in enumerate(uwrecs):S.pack_into('<III',payload,0xc000+12*i,*row)
# No unused old code, including removed indoor sprint, old tuning etc.
assert b'plus.indoor.sprint' not in payload and b'veh.bounce' not in payload
patches.sort();assert len({r for r,o,d in patches})==len(patches)
assert all(r+len(o)<=s for (r,o,d),(s,p,q) in zip(patches,patches[1:]))
fnv=14695981039346656037
end=new.secs[1][2]
for byte in new.mem[0x1000:end]:fnv=((fnv^byte)*1099511628211)&0xffffffffffffffff
header=[f'#define IMAGE_SIZE 0x{NX:x}u',f'#define EXT_START 0x{NX:x}u',f'#define EXT_SIZE 0x{E:x}u',f'#define TEXT_END 0x{end:x}u',f'#define ENTRY_RVA 0x{new.ep:x}u',f'#define TEXT_FNV 0x{fnv:016x}ULL','#define UNWIND_OFFSET 0xc000u',f'#define UNWIND_COUNT {len(uwrecs)}u',
'typedef struct { unsigned rva; unsigned short size; unsigned char expected[176],newbytes[176]; } patch_t;','static const patch_t patches[]={']
for r,o,d in patches:header.append('{0x%x,%d,{%s},{%s}},'%(r,len(o),','.join(map(str,o)),','.join(map(str,d))))
header+=['};','typedef struct { unsigned off; int sign; } fixup_t;']
for name,items in [('native_fix',nf),('addon_fix',af)]:header.append('static const fixup_t '+name+'[]={'+','.join('{0x%x,%d}'%x for x in sorted(set(items)))+'};')
(ROOT/'payload.bin').write_bytes(payload);(ROOT/'patches.h').write_text('\n'.join(header)+'\n')
(ROOT/'migration.json').write_text(json.dumps({'version':'1.0.6','patches':[[hex(r),o.hex(),d.hex()] for r,o,d in patches],'refs':mapped,'wrappers':wr,'unwind':uwrecs,'native_fix':nf,'addon_fix':af},indent=2))
print('Selective port:',len(patches),'patch groups',len(af),'external references',len(uwrecs),'unwind records; original file unchanged')
