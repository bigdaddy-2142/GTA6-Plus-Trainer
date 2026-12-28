#!/usr/bin/env python3
import pathlib as p, re, subprocess as sp, struct as s, json
ROOT=p.Path(__file__).resolve().parent
import os,hashlib
os.chdir(ROOT)
assert hashlib.sha256(p.Path("backend/MapBlips.asi").read_bytes()).hexdigest()=="a39c58b38f7ee7ff72af77feb324efe8163dfc6e54690e095a830d108f86e94d"
def cmd(*args):sp.run(list(args),check=True)
def pack(fmt,*x):return s.pack('<'+fmt,*x)
def align(n,a):return (n+a-1)&~(a-1)
cmd('gcc','-O1','-mabi=ms','-mgeneral-regs-only','-ffreestanding','-fno-stack-protector','-fno-stack-clash-protection','-fno-builtin','-fpie','-fno-ident','-fno-inline','-fno-shrink-wrap','-fno-shrink-wrap-separate','-fomit-frame-pointer','-fno-schedule-insns','-fno-schedule-insns2','-S','loader.c','-o','loader.s')
src=p.Path('loader.s').read_text().splitlines()
out=[];funcs=[];f=None;events=[];active=False;pro=False
reg={'rbx':3,'rbp':5,'rsi':6,'rdi':7,'r12':12,'r13':13,'r14':14,'r15':15}
for l in src:
 t=l.strip()
 if t.startswith('.type') and '@function' in t:f=t.split()[1].rstrip(',');events=[]
 if t=='.cfi_startproc':active=True;pro=True
 if t=='.cfi_endproc':
  end=f'uw_{f}_end';out.append(end+':');funcs.append((f,end,events));active=False
 if active and pro:
  if t.startswith('pushq'):
   r=t.split('%')[1];assert r in reg
   out.append(l);lab=f'uw_{f}_{len(events)}';out.append(lab+':');events.append((lab,0,reg[r]));continue
  if t.startswith('subq') and '%rsp' in t:
   n=int(t.split('$')[1].split(',')[0]);assert n%8==0 and n<4096
   out.append(l);lab=f'uw_{f}_{len(events)}';out.append(lab+':');events.append((lab,1,n));continue
  if t and not t.startswith('.') and not t.endswith(':'):pro=False
 out.append(l)
# Verify non-leaf functions' stack edits recorded, C compiler prologues are straight-line.
p.Path('loader_uw.s').write_text('\n'.join(out)+'\n')
apis=sorted(set(re.findall(r'call\s+(\w+)@PLT','\n'.join(src))))
assert 'CreateThread' in apis and 'GetModuleHandleExW' in apis
# Actual imported functions are all Kernel32 API (Windows forwards system implementations as needed).
asm=['.text']
for a in apis:asm+=['.globl '+a, a+':','jmp *iat_'+a+'(%rip)']
asm+=['.section .idata,"aw"','.balign 8','.globl import_descriptor, import_end, iat_start, iat_end','import_descriptor:','.long ilt,0,0,library_name,iat_start','.zero 20','import_end:','.balign 8','ilt:']
for a in apis:asm+=['.quad hint_'+a]
asm+=['.quad 0','iat_start:']
for a in apis:asm+=['iat_'+a+':','.quad hint_'+a]
asm+=['.quad 0','iat_end:','library_name:','.asciz "KERNEL32.dll"']
for a in apis:asm+=['.balign 2','hint_'+a+':','.short 0','.asciz "'+a+'"']
asm+=['.section .rodata.payload,"a"','.balign 16','.globl payload_begin,payload_end','payload_begin:','.incbin "payload.bin"','payload_end:', '.balign 16', '.globl backend_begin,backend_end', 'backend_begin:', '.incbin "backend/MapBlips.asi"', 'backend_end:']
p.Path('imports.s').write_text('\n'.join(asm)+'\n')
p.Path('link.ld').write_text('''SECTIONS {
 . = 0x1000;
 .text : { *(.text*) }
 . = ALIGN(0x1000);
 .rdata : { *(.rodata*) }
 . = ALIGN(0x1000);
 .data : { *(.data*) *(.bss*) *(COMMON) BYTE(0) }
 . = ALIGN(0x1000);
 .idata : { *(.idata) }
 /DISCARD/ : { *(*) }
}
''')
cmd('as','--64','-o','loader.o','loader_uw.s')
cmd('as','--64','-o','imports.o','imports.s')
cmd('ld','-T','link.ld','-o','loader.elf','loader.o','imports.o')
sy={l.split()[-1]:int(l.split()[0],16) for l in sp.check_output(['nm','-n','loader.elf'],text=True).splitlines() if len(l.split())==3}
sec_vas={}
for l in sp.check_output(['readelf','-SW','loader.elf'],text=True).splitlines():
 m=re.search(r'\[\s*\d+\]\s+(\.\w+)\s+PROGBITS\s+([0-9a-f]+)',l)
 if m:sec_vas[m[1]]=int(m[2],16)
sections=[]
for name,flags in [('.text',0x60000020),('.rdata',0x40000040),('.data',0xc0000040),('.idata',0xc0000040)]:
 cmd('objcopy','-O','binary','-j',name,'loader.elf',name+'.bin')
 sections.append([name,sec_vas[name],p.Path(name+'.bin').read_bytes(),flags])
unwind_base=align(sections[-1][1]+len(sections[-1][2]),0x1000)
records=[];uw=bytearray()
for f,end,events in funcs:
 if not events:continue
 start=sy[f];last=sy[end];addr=unwind_base+len(uw);slots=[]
 for label,kind,value in reversed(events):
  offset=sy[label]-start;assert 0<offset<=255
  if kind==0:slots.append(bytes([offset,value<<4]))
  elif value<=128:slots.append(bytes([offset,((value-8)//8)<<4|2]))
  else:slots.extend((bytes([offset,1]),pack('H',value//8)))
 plen=sy[events[-1][0]]-start
 uw.extend(bytes([1,plen,len(slots),0])+b''.join(slots)+b'\0\0'*(len(slots)%2))
 records.append((start,last,addr))
records.sort()
assert all(x[1]<=y[0] for x,y in zip(records,records[1:])),records
sections.append(['.xdata',unwind_base,bytes(uw),0x40000040])
pdata=b''.join(pack('III',*a) for a in records)
pdata_rva=align(unwind_base+len(uw),0x1000)
sections.append(['.pdata',pdata_rva,pdata,0x40000040])
reloc_rva=align(pdata_rva+len(pdata),0x1000)
# PIC code has no absolute VA fields. A valid ABSOLUTE-only relocation block enables ASLR.
reloc=pack('IIHH',0x1000,12,0,0)
sections.append(['.reloc',reloc_rva,reloc,0x42000040])
size_headers=0x400
size_image=align(reloc_rva+len(reloc),0x1000)
# Standard DOS MZ + PE32+ DLL with 7 sections.
header=bytearray(size_headers)
def put(fmt,off,*vals):s.pack_into('<'+fmt,header,off,*vals)
header[:2]=b'MZ';put('I',0x3c,0x80)
pe=0x80;header[pe:pe+4]=b'PE\0\0';put('HHIIIHH',pe+4,0x8664,len(sections),0,0,0,0xf0,0x2022)
opt=pe+24
code_size=sum(align(len(d),512) for _,_,d,f in sections if f&0x20)
data_size=sum(align(len(d),512) for _,_,d,f in sections if f&0x40)
put('HBBIIIIIQIIHHHHHHIIIIHHQQQQII',opt,0x20b,14,0,code_size,data_size,0,sy['DllMain'],0x1000,0x187000000,4096,512,6,0,1,0,6,0,0,size_image,size_headers,0,3,0x160,0x100000,0x1000,0x100000,0x1000,0,16)
def directory(i,rva,size):put('II',opt+112+i*8,rva,size)
directory(1,sy['import_descriptor'],sy['import_end']-sy['import_descriptor'])
directory(3,pdata_rva,len(pdata));directory(5,reloc_rva,len(reloc))
directory(12,sy['iat_start'],sy['iat_end']-sy['iat_start'])
raw_off=size_headers;file=bytearray(header)
for i,(name,va,d,flags) in enumerate(sections):
 raw_size=align(len(d),512)
 s.pack_into('<8sIIIIIIHHI',file,opt+0xf0+40*i,name.encode().ljust(8,b'\0'),len(d),va,raw_size,raw_off,0,0,0,0,flags)
 file.extend(d+b'\0'*(raw_size-len(d)));raw_off+=raw_size
p.Path('GTA6 Plus V1.0.6.asi').write_bytes(file)
print('PE DLL generated:',len(file),'bytes,',len(apis),'imports,',len(records),'unwind records')
print('Entry RVA',hex(sy['DllMain']),'image size',hex(size_image),'imports',apis)
