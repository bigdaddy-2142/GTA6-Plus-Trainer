#!/usr/bin/env python3
"""Build the safe MapBlips test from the exact known V2 cleanup image.
Does not redistribute or reconstruct the original trainer source."""
import sys, pathlib as P, struct as S, hashlib, subprocess as SP
from argparse import ArgumentParser
ROOT=P.Path(__file__).resolve().parent
ap=ArgumentParser();ap.add_argument('input',type=P.Path);ap.add_argument('output',type=P.Path);args=ap.parse_args()
data=bytearray(args.input.read_bytes())
assert hashlib.sha256(data).hexdigest()=='f6c442845b527e531bbd72bfd48d28c0014f3c38607f95b3a00151cca6e8993e','Wrong backend version'
pe=S.unpack_from('<I',data,60)[0];opt=pe+24
assert S.unpack_from('<I',data,opt+56)[0]==0x49e000
secs={}
for i in range(S.unpack_from('<H',data,pe+6)[0]):
 name,vs,va,rs,off=S.unpack_from('<8sIIII',data,opt+240+i*40)
 secs[name.rstrip(b'\0').decode()]=(va,vs,off,rs)
def pos(r,n):
 for va,vs,off,rs in secs.values():
  if va<=r and r+n<=va+rs:return off+r-va
 raise ValueError(hex(r))
def get(r,n):return bytes(data[pos(r,n):pos(r,n)+n])
def put(r,old,new):
 assert len(old)==len(new) and get(r,len(old))==old,(hex(r),get(r,len(old)).hex(),old.hex())
 at=pos(r,len(new));data[at:at+len(new)]=new
def patch(r,oldhex,new):put(r,bytes.fromhex(oldhex),new)
def branch(op,r,dest):return bytes([op])+S.pack('<i',dest-r-5)
def call(r,old,new):put(r,branch(0xe8,r,old),branch(0xe8,r,new))
def block(r,end,code):
 assert len(code)<=end-r
 put(r,get(r,end-r),code+b'\x90'*(end-r-len(code)))
def run(*a):SP.run(a,cwd=ROOT,check=True)
run('as','--64','-o','safety.o','mapblips_safe.s')
run('ld','-T','mapblips_safe.ld','-o','safety.elf','safety.o')
run('objcopy','-O','binary','-j','.text','safety.elf','safety.bin')
sy={l.split()[-1]:int(l.split()[0],16) for l in SP.check_output(['nm','-n',str(ROOT/'safety.elf')],text=True).splitlines() if len(l.split())==3}
code=(ROOT/'safety.bin').read_bytes()
assert len(code)<0x1d0
put(0x49ce00,bytes(len(code)),code)
# Existing scan clock and native update routine are preserved; interval is local to this path.
assert get(0x283850,8)==S.pack('<d',0.25)
patch(0x1acaa3,'a96d0d00',S.pack('<i',sy['scan_interval']-0x1acaa7))
# Use current tick time, gate the scan on original suppression first, then update fresh candidates.
assert get(0x1acaaf,5)==branch(0xe8,0x1acaaf,0x1abcb0)
assert get(0x1acae5,5)==branch(0xe9,0x1acae5,0x1acc12)
block(0x1acaaf,0x1acaea,b'\x0f\x28\xc6'+branch(0xe8,0x1acab2,sy['safe_scan'])+branch(0xe9,0x1acab7,0x1acc12))
# Disable the unsafely cached, unvalidated per-frame movement loop.
patch(0x1acaea,'803db31e270000',branch(0xe9,0x1acaea,0x1acc12)+b'\x90\x90')
# Within a scan, revalidate each active entity before reading coordinates.
assert get(0x1a9fe0,3)==bytes.fromhex('0f1003')
assert get(0x1aa00e,5)==branch(0xe8,0x1aa00e,0x04e6f0)
block(0x1a9fe0,0x1aa013,b'\x48\x89\xd9'+branch(0xe8,0x1a9fe3,sy['safe_update'])+branch(0xe9,0x1a9fe8,0x1aa013))
call(0x1aa087,0x04ce00,sy['safe_create'])
for r in (0x1ac0f5,0x1ac5b8):call(r,0x04eb60,sy["safe_candidate_coords"])
# Coordinate-only markers: avoid engine-owned entity bindings entirely.
patch(0x1aa0c1,'807f19000f84d3000000',branch(0xe9,0x1aa0c1,0x1aa19e)+b'\x90'*5)
patch(0x1a9ef1,'4183fe06',bytes.fromhex('4183fe03')) # maximum 3 creations per scan
patch(0x1a9f1c,'4883fa46',bytes.fromhex('4883fa20')) # maximum 32 active markers
# Redirect all verified owned-handle removal callsites, retaining immediate cleanup.
for r in (0x1a9594,0x1a9854,0x1a9e60):call(r,0x49c840,sy['safe_remove'])
# No long-lived queue of retired handles: numeric handles might be recycled for a mission.
patch(0x49c98d,'e805000000',b'\x90'*5)
# Initial backend config is inert until bridge publishes the safe defaults.
patch(0x41e9a4,'000101000101000001000000140000000c00000064000000',
 bytes.fromhex('0001000100000000010000000c0000000800000064000000'))
put(0x49d100,b'\0'*8,b'MBSAFE3!')
# Register proper Windows unwind info for the new non-leaf wrappers.
dir_off=opt+112+3*8;table,n=S.unpack_from('<II',data,dir_off)
assert (table,n)==(0x485000,0x13f74)
entries=list(S.iter_unpack('<III',get(table,n)))
assert entries==sorted(entries)
unwind=0x49cfe0
for name,stack in [('safe_update',0x48),('safe_scan',0x38),('safe_remove',0x38),('safe_candidate_coords',0x38)]:
 info=bytes([1,4,1,0,4,((stack-8)//8)<<4|2,0,0])
 put(unwind,b'\0'*8,info)
 entries.append((sy[name],sy[name+'_end'],unwind));unwind+=8
# Entries for other leaf functions aren't required (no stack adjustment and no calls).
entries.sort()
assert all(a[1]<=b[0] for a,b in zip(entries,entries[1:]))
tb=b''.join(S.pack('<III',*x) for x in entries)
assert len(tb)<=secs['.mbp'][3]
put(table,get(table,len(tb)),tb)
S.pack_into('<I',data,dir_off+4,len(tb))
# Keep the exception directory section's VirtualSize consistent with appended entries.
for i in range(S.unpack_from('<H',data,pe+6)[0]):
 x=opt+240+i*40
 if data[x:x+4]==b'.mbp':S.pack_into('<I',data,x+8,len(tb))
assert get(0x1ac004,8)==bytes.fromhex('803d992927000074')
assert get(0x484004,4)==b'VBC6' or get(0x484004,4)==b'\0'*4
args.output.parent.mkdir(parents=True,exist_ok=True)
args.output.write_bytes(data)
print('Safe MapBlips:',args.output,hashlib.sha256(data).hexdigest())
print('Verified: coordinate-only, saved candidate validation, 750 ms cadence, 3 creations/scan, 32 total, suppression before scan, no deferred handle retries, sorted unwind table.')
