import re, struct as s, hashlib, pathlib as p, bisect, collections as c,json
R=p.Path(__file__).parent
class PE:
 def __init__(self,path):
  self.b=p.Path(path).read_bytes(); self.pe=s.unpack_from('<I',self.b,0x3c)[0];self.opt=self.pe+24
  self.base=s.unpack_from('<Q',self.b,self.opt+24)[0];self.size=s.unpack_from('<I',self.b,self.opt+56)[0];self.ep=s.unpack_from('<I',self.b,self.opt+16)[0];self.nsec=s.unpack_from('<H',self.b,self.pe+6)[0]
  self.secs=[]
  for i in range(self.nsec):
   name,vs,va,rs,off,*_=s.unpack_from('<8sIIIIIIHHI',self.b,self.opt+240+i*40);self.secs.append((name.rstrip(b'\0').decode(),vs,va,rs,off))
  self.mem=bytearray(self.size);self.mem[:0x400]=self.b[:0x400]
  for name,vs,va,rs,off in self.secs:self.mem[va:va+rs]=self.b[off:off+rs]
  v,n=self.dir(3); self.funcs=list(s.iter_unpack('<III',self.mem[v:v+n]));self.funcs.sort();self.starts=[r[0] for r in self.funcs]
 def dir(self,num):return s.unpack_from('<II',self.b,self.opt+112+num*8)
 def func(self,r):
  i=bisect.bisect_right(self.starts,r)-1
  if i>=0 and r<self.funcs[i][1]:return self.funcs[i]
 def read(self,r,n): return self.mem[r:r+n]
 def cstr(self,r,limit=300):
  x=self.mem[r:r+limit];k=x.find(0)
  if k<0:return ''
  try:return x[:k].decode()
  except UnicodeDecodeError:return ''
def readfuncs(pe,dis):
 d={f[0]:[] for f in pe.funcs};idx=0; funcs=pe.funcs;start,end,_=funcs[idx]
 pat=re.compile(r'^\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s+(.+)')
 rippat=re.compile(r'# 0x([0-9a-f]+)')
 branchpat=re.compile(r'^(?:call|j\w+|loop\w*)\s+0x([0-9a-f]+)')
 for l in open(dis):
  m=pat.match(l)
  if not m:continue
  r=int(m[1],16)-pe.base
  while r>=end:
   idx+=1
   if idx==len(funcs):return d
   start,end,_=funcs[idx]
  if r<start:continue
  raw=bytes.fromhex(m[2]);instr=m[3];target=-1;typ=''
  if '[rip' in instr and (a:=rippat.search(instr)):
   target=int(a[1],16)-pe.base;off=raw.find(s.pack('<i',target-r-len(raw)));typ='rip'
   if off<0:continue
   norm=raw[:off]+b'\x00'*4+raw[off+4:]
  elif a:=branchpat.match(instr):
   target=int(a[1],16)-pe.base;n=1 if len(raw)==2 else 4
   norm=raw[:-n]+b'\x00'*n
   typ='branch'
  else:norm=raw
  d[start].append((r,raw,norm,target,typ))
 return d
def main():
 a=PE('trainer-check/GTA6(1).asi');b=PE('upload/GTA6(3).dll')
 print('PE',hex(a.size),hex(b.size),'functions',len(a.funcs),len(b.funcs),flush=True)
 od=readfuncs(a,R/'old.dis');nd=readfuncs(b,R/'new.dis')
 def sig(ins):
  return hashlib.blake2b(b''.join(i[2] for i in ins),digest_size=16).digest()
 A=c.defaultdict(list);B=c.defaultdict(list)
 for k,v in od.items():A[sig(v)].append(k)
 for k,v in nd.items():B[sig(v)].append(k)
 M={v[0]:B[k][0] for k,v in A.items() if len(v)==1 and len(B.get(k,[]))==1 and len(od[v[0]])>=3}
 print('exact unique normalized function matches',len(M),flush=True)
 refs=c.defaultdict(c.Counter); loc={}
 for x,y in M.items():
  for o,n in zip(od[x],nd[y]):
   loc[o[0]]=n[0]
   if o[3]>=0 and n[3]>=0:refs[o[3]][n[3]]+=1
 # recover latest tables via known positions
 plus=PE('trainer-check/GTA6 Plus V1.0.5 V2.2.2 Indoor Sprint.asi'); ps=[]
 for i in range(237):
  at=0x36a0+i*360;r,n=s.unpack_from('<IH',plus.mem,at);o=bytes(plus.mem[at+6:at+6+n]);v=bytes(plus.mem[at+182:at+182+n]);assert a.read(r,n)==o,(i,hex(r),n)
  ps.append((r,o.hex(),v.hex()))
 af=list(s.iter_unpack('<Ii',plus.mem[0x2a3f0:0x2a3f0+0xea0]));nf=list(s.iter_unpack('<Ii',plus.mem[0x2c3f0:0x2c3f0+0x7f0]))
 print('patches',len(ps),'addon fixes',len(af),'native fixes',len(nf))
 # map apparently unchanged patch instructions (other differences manual)
 pcounts=c.Counter()
 for r,o,v in ps:
  f=a.func(r); status='exact function' if r in loc else 'not matched'
  pcounts[status]+=1
  if f:
   print(hex(r),len(bytes.fromhex(o)),hex(f[0]),hex(f[1]-f[0]),status,hex(loc[r]) if r in loc else '',str(v)[:24])
  else:print(hex(r),len(bytes.fromhex(o)),'data/leaf',status)
 print(pcounts)
 # unique mapped refs
 refmap={k:v.most_common(1)[0][0] for k,v in refs.items() if len(v)==1}
 print('reference mapping',len(refmap))
 payload=bytes(plus.mem[0x183f0:0x183f0+0x52000]);(R/'latest_payload.bin').write_bytes(payload)
 # recover absolute target in old trainer from disp in old payload (using instruction end issue: displacement offset end often followed by imm)
 (R/'scan.json').write_text(json.dumps({'funcmap':M,'refmap':refmap,'locmap':{r:loc[r] for r,o,v in ps if r in loc},'patches':ps,'af':af,'nf':nf}))
if __name__=='__main__':main()
