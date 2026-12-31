#!/usr/bin/env python3
"""Add v1.0.6-specific UI and bounce code to the guarded Preview payload."""
import pathlib as P, struct as S, json, re, subprocess as SP, sys, os
ROOT=P.Path(__file__).resolve().parent
os.chdir(ROOT)
sys.path.insert(0,str(ROOT))
sys.path.insert(0,str(ROOT.parent))
from rebase_scan import PE
new=PE(sys.argv[1]);import hashlib;assert hashlib.sha256(new.b).hexdigest()=='d783c524e23d2a2e47be58b54e0463ddc371026839c6f43e09e202280d8ce5a7'
# Exact key manifest for the Plus-only option mark: verify no vanilla key string.
emblem_keys=re.findall(r'^ "([^"]+)\\0"$', P.Path('plus_emblem.c').read_text(), re.M)
assert len(emblem_keys)==66 and len(set(emblem_keys))==66
assert all((k.encode()+b'\x00') not in new.mem for k in emblem_keys)
# Verify each named melee weapon spec against the native catalog record, not ammo.
knife_rows={0x1155f80:"fillet",0x11560e0:"switchblade",0x1156140:"combat",0x1156230:"default",
 0x1156320:"vegetable_01a",0x1156330:"fixed",0x1156370:"chef_01a",0x11563f0:"survival",
 0x11564d0:"edc",0x1156650:"diver",0x11565d0:"cleaver_01a"}
knife_hashes=[]
for r,name in knife_rows.items():
 h,ptr=S.unpack_from('<I4xQ',new.mem,r)
 assert new.cstr(ptr-new.base)=="weaponspec_melee_"+(name if name.startswith("cleaver") else "knife_"+name)
 knife_hashes.append(h)
# The stock trainer's own hash-to-display-name entry identifies unarmed.
unarmed,unarmed_name=S.unpack_from('<I4xQ',new.mem,0x1263660)
assert unarmed==0x5595784f and new.cstr(unarmed_name-new.base)=='Unarmed'
source=P.Path('item_refill.c').read_text()
basketball,basketball_name=S.unpack_from('<I4xQ',new.mem,0x1156220)
assert basketball==0x665a20b5 and new.cstr(basketball_name-new.base)=='weaponspec_sports_basketball_default'
assert int(re.search(r'#define BASKETBALL_SPEC 0x([0-9a-f]+)u',source)[1],16)==basketball
assert int(re.search(r'#define UNARMED_SPEC 0x([0-9a-f]+)u',source)[1],16)==unarmed
assert {int(x,16) for x in re.findall(r'0x([0-9a-f]+)u',source.split('knife_specs[]={')[1].split('};')[0])}==set(knife_hashes)
assert bytes(new.read(0x52c8dc,5))==bytes.fromhex('b9e74c8702')
assert bytes(new.read(0x52c8fc,5))==bytes.fromhex('b9e74c8702')
deny=S.unpack_from('<389I',new.mem,0x6bebe0)
assert not set(knife_hashes).intersection(deny) and 0x02874ce7 not in deny
assert bytes(new.read(0x5f6ad6,5))==bytes.fromhex('e8e5d5c2ff') # exact spec count
assert bytes(new.read(0x5f5adf,5))==bytes.fromhex('e81ccabaff') # held spec
assert bytes(new.read(0x1012a8,5))==bytes.fromhex('e8a3524e00') # melee grant zero ammo equip=3
# Confirm the exact stock garage binding table and card target.
assert new.cstr(0x7415c0)=='Saved vehicle garage'
for i,k in enumerate(('gar.save.slot','gar.save.now','gar.save.spawn','gar.save.delete')):
 ptr=S.unpack_from('<Q',new.mem,0x743c30+i*8)[0]
 assert new.cstr(ptr-new.base)==k
# Actual native slot IDs (distinct from individual mod/part hash aliases).
for r,h,label in (
 (0x128ab30,0x0c11ae5a,"Front bumper paint"),(0x128ac30,0x18ec47fb,"Rear bumper paint"),
 (0x128ab40,0x0d18aab9,"Mirrors paint"),(0x128b550,0xad04b881,"Bonnet paint"),
 (0x128ac50,0x1b5879f1,"Spoiler body paint"),(0x128ade0,0x315ddfc7,"Bedliner paint"),
 (0x128b010,0x58ebcb76,"Chassis frame paint"),(0x128b4c0,0xa4148d12,"Engine exhaust tips paint"),
 (0x128aba0,0x138dff3f,"Roof paint"),(0x128ada0,0x2d2757fb,"Trim 1 paint")):
 actual,ptr=S.unpack_from('<I4xQ',new.mem,r)
 assert actual==h and new.cstr(ptr-new.base)==label
assert new.cstr(0x10e7da0)=='pl.cleanblood' and new.cstr(0x743928)=='veh.ejectnear'
assert new.cstr(0x6f4b60)=='player_jason' and new.cstr(0x6f4b70)=='player_lucia'
roles=S.unpack_from('<28Q',new.mem,0x1125d10)
assert roles==(0,32,16,260,48,64,80,372,96,112,292,308,324,128,356,420,340,436,452,144,160,388,488,404,176,276,192,208)
NX=new.size
assert NX==0x2797000
p=bytearray(P.Path('payload.bin').read_bytes())
GARRAY=0x52000
EXT100=0x7c000
p.extend(bytes(EXT100-len(p)))
j=json.loads(P.Path('migration.json').read_text())
assert j['version']=='1.0.6' and 'plus2' not in j
patch=[(int(r,16),bytes.fromhex(e),bytes.fromhex(d)) for r,e,d in j['patches']]
nf=[tuple(x) for x in j['native_fix']]
af=[tuple(x) for x in j['addon_fix']]
uw=[tuple(x) for x in j['unwind']]
def run(*args):SP.run(args,check=True)
def out(*args):return SP.check_output(args,text=True)
def i32(x):return S.pack('<i',x)
def put(o,data):p[o:o+len(data)]=data
def empty(o,data):
 assert not any(p[o:o+len(data)]),hex(o)
 put(o,data)
run('gcc','-O1','-mabi=ms','-mno-avx','-ffreestanding','-fno-builtin','-fpie','-fno-stack-protector','-fno-stack-clash-protection','-fno-ident','-fno-inline','-fno-shrink-wrap','-fno-shrink-wrap-separate','-fomit-frame-pointer','-fno-schedule-insns','-fno-schedule-insns2','-S','plus_ui.c','-o','plus_ui.s')
# Record straight-line Windows x64 prologue operations, including saved XMM registers.
src=P.Path('plus_ui.s').read_text().splitlines()
asm=[];funcs=[];f=None;events=[];active=False;pro=False
reg={'rbx':3,'rbp':5,'rsi':6,'rdi':7,'r12':12,'r13':13,'r14':14,'r15':15}
for l in src:
 t=l.strip()
 if t.startswith('.type') and '@function' in t:f=t.split()[1].rstrip(',');events=[]
 if t=='.cfi_startproc':active=True;pro=True
 if t=='.cfi_endproc':
  end=f'uw_{f}_end';asm.append(end+':');funcs.append((f,end,events));active=False
 if active and pro:
  event=None
  if t.startswith('pushq'):
   r=t.split('%')[1];assert r in reg;event=(0,reg[r])
  elif (t.startswith('subq') or t.startswith('addq	$-')) and '%rsp' in t:
   n=int(t.split('$')[1].split(',')[0]);n=-n if t.startswith('addq') else n;assert 0<n<4096 and n%8==0;event=(1,n)
  elif (m:=re.fullmatch(r'movaps\s+%xmm(\d+),\s*(\d+)\(%rsp\)',t)):
   r,off=map(int,m.groups());assert 6<=r<=15 and off%16==0;event=(8,r,off)
  if event:
   asm.append(l);lab=f'uw_{f}_{len(events)}';asm.append(lab+':');events.append((lab,*event));continue
  if t and not t.startswith('.') and not t.endswith(':'):pro=False
 # Assert later CFI save instructions are already represented in the prologue.
 if active and t.startswith('.cfi_offset'):
  d=int(t.split()[1].rstrip(','))
  assert (d>=23 and any(e[1]==8 and e[2]==d-17 for e in events)) or (d<16 and any(e[1]==0 and e[2]=={4:6,5:7,6:5}.get(d,d) for e in events)),(f,t,events)
 asm.append(l)
P.Path('plus_ui_uw.s').write_text('\n'.join(asm)+'\n')
symnative={
 'register_rows':0x263760,'lookup':0x2cc290,'set_avail':0x2d86d0,'get_value':0x2da1c0,'get_bool':0x2d09d0,
 'native_theme_combo':0x3056f0,'native_menu':0x2c1200,'native_tabs':0x318080,'native_text_body':0x2ee18d,
 'native_position':0x2e86c0,'native_size':0x2e86f0,'gui_context':0x1b9f890,
 'game_loading':0x229f2ac,'game_status':0x229f15c,'game_ready_a':0x229f06a,'game_ready_b':0x229f06c,
 'game_blocked':0x20b070,'game_player':0x19c9b0,'game_state':0x4211c0,
 'tick_count':0x6ba2f0,'thread_id':0x6ba238,'free_library':0x6ba3f0,'bridge_status':NX+0xa008,
 'page_available':0x2d0cc0,'category_title':0x2d3db0,'translate':0x2d9bb0,
 'page_overrides':0x1b98f60,'page_meta':0x11798f8,
 'search_focus':0x1499e4c,'native_group_visible':0x2bb700,'current_page':0x1b98f5c,'search_index':0x149a210,'search_length':0x1b9f5c4,
 'search_active':0x1b97618,'search_previous':0x1b97619,'search_reset':0x1b9f5e0,
 'nav_height':0x1b992fc,'native_width':0x2e52c0,'native_cursor':0x2e52e0,'measure_text':0x2fa060,
 'push_id':0x2e7b80,'push_string_id':0x2e7c20,'pop_id':0x2e7a50,'spacing':0x2e8780,
 'native_columns':0x2e1020,'native_columns_end':0x2e3ce0,'native_style':0x2e5560,'native_card_hidden':0x2cd2c0,'native_cards_begin':0x1b91970,'native_cards_end':0x1b91978,'native_disabled':0x2e12a0,'native_disabled_end':0x2e3ec0,
 'native_heading':0x3127c0,'native_page':0x2c22d0,'native_keybinds':0x2c4090,'native_row':0x2c73d0,
 'build_cards':0x2cb610,'build_groups':0x2cbae0,'end_group':0x309b10,'begin_group':0x2b7190,
 'registry_begin':0x1b919d0,'registry_end':0x1b919d8,'registry_values':0x1b97490,
 'registry_generation':0x1499e28,'native_groups':0x1b919f0,
 'native_title':0x712454,'native_begin':0x2deee0,'native_avail_height':0x2e54a0,'native_finish_layout':0x30a170,
   'native_behavior':0x2e1880,'native_rect':0x2e60a0,'native_rect_visible':0x2e6040,
 'world_marker_factor':NX+0x51a00,'world_text_factor':NX+0x51a04,
 'native_world_first':0x62e950,'native_world_inventory':0x62cd10,
 'native_world_target':0x62b690,'native_world_label':0x62ef80,
 'native_world_objective':0x2c6660,'native_world_text':0x30e140,
 'native_world_grouped':0x62c0b0,'native_poly':0x2f0940,
 'native_circle':0x2ebe30,'native_line':0x2ec8a0,
 'catalog_generation':0x23762e8,'catalog_snapshot':0x14ba4c0,'catalog_state':0x23762d8,
 'has_vehicle':0x2374d14,'worker_busy':0x2376400,'manual_pending':0x14baa68,
 'misc_pending':0x2376b84,'catalog_target':0x23763b0,'native_category':0x576880,
 'paint_raw_begin':0x23727e0,'paint_raw_end':0x23727e8,'paint_catalog_guard':0x23762e0,
 'paint_lock_exclusive':0x6ba218,'paint_unlock_exclusive':0x6ba208,'native_catalog_rebuild':0x56f330,
 'native_worker':0x57c410,'native_consume':0x2cc410,'category_vectors':0x2374900,'native_combo':0x2bc210,'readmem':0x16e50,'valid_vehicle':0x594140,
 'component':0x19ac10,'owner':0x49c710,'game_pending':0x57c900,
 'definition':0x58d7f0,'fit':0x56aee0,'remove_part':0x58fa40,'logmsg':0x2aa5c0,
   'native_held_melee':0x5fe2d0,'native_weapon_owner':0x5ee140,'native_weapon_lookup':0x5e0890,
 'native_weapon_snapshot':0x5f3010,'native_weapon_roots':0x5d8860,
 'native_weapon_enqueue':0x5e0320,'native_weapon_picker_tick':0x5e5b30,
 'weapon_catalog':0x23bc150,'weapon_catalog_count':0x23bf450,'weapon_catalog_ready':0x23bf454,
 'native_weapon_toast':0x5ee610,'weapon_pending_index':0x23c0550,'weapon_queue_head':0x23bf528,
 'weapon_picker_ready':0x23b3cc0,'weapon_queue_count':0x23bf52c,'weapon_give_pending':0x23c0558,
 'native_extended_text':0x2ee220,'native_inventory_tick':0x224540,'native_inventory_context':0x22cc30,'native_item_counts':0x2240d0,'native_item_grant':0x226900,
 'inventory_ready':0x19d07c8,'inventory_fault':0x19d07cc,
 'favorites_read':NX+0x20000,'favorites_write':NX+0x20008,'favorite_store':NX+0x20100,
 'body_read':NX+0x20010,'body_write':NX+0x20018,
 'native_scroll_begin':0x2e0a70,'native_scroll_end':0x2e33e0,'native_clip':0x2ef020,
 'native_garage_card':0x1aeee0,'native_record_visible':0x2a8980,'native_garage_ids':0x1983d40,
 'native_garage_write':0x1b9820,'native_garage_read':0x1b02a0,
 'native_garage_slots':NX+GARRAY,
 'feature_pool':0x19d000,'feature_pool_valid':0x19cf70,'feature_pool_at':0x19cf20,'feature_position':0x19dcb0,'feature_entity_kind':0x19bbc0,
 'native_garage_save':0x1ad480,'native_garage_lock':0x1983ac8,
  'garage_json_sync':NX+0x20028,'screenshot_poll':NX+0x20030,'mouse_sink_sync':NX+0x20038,
 'garage_generation':0x1983b30,'garage_dirty':0x1983b50,'garage_ready':0x1983b58,
 'garage_save_request':0x1983a40,'garage_spawn_request':0x1983a44,'garage_delete_request':0x1983a48,
 'garage_request_write':0x1ad1a0,'native_garage_name_input':0x30f260,
 'garage_edit_name':0x1983ad0,'garage_submit_name':0x1983b00,
 'garage_get_slot':0x2cd3e0,'native_garage_tick':0x1b7d30,'native_garage_spawn':0x1adf10,
 'native_menu_open':0x1997ad0,'native_input_teardown':0x1997bbc,'native_raw_capture':0x1997eeb,'native_raw_input_data':0x6ba618,'native_window_filter':0x212be0,'native_game_context_ready':0x2a1380,'garage_ctx_result_handle':0x2a16a0,
 'garage_slot_names':NX+0x6f000,'garage_slot_choices':NX+0x70900,
 'garage_number_names':NX+0x70d00,'garage_number_choices':NX+0x71100,
 'garage_spawn_state':0x1983b5c,'garage_spawn_tag':0x1983b60,'garage_spawn_guid':0x1983b64,'garage_spawn_target':0x1983b68,'garage_notice':0x1b9530,
 'garage_native_handle':0x57add0,'garage_ctx_init':0x2a13a0,'garage_ctx_handle':0x2a1120,'garage_ctx_u32':0x2a1150,'garage_ctx_invoke':0x2a0aa0,'garage_native_repair_prep':0x568f20,
 'garage_native_snapshot':0x578390,'garage_native_slot':0x5810e0,'garage_native_filter':0x1b01d0,'garage_native_fit':0x56aea0,
 'native_garage_pending_record':0x146be00,'garage_native_started':0x1983b80,'garage_native_cursor':0x1983b88,'garage_native_attempted':0x1983b8c,'garage_native_confirmed':0x1983b90,
 'native_body_sync':0x61070,'native_set_value':0x2d8a40,'native_body_ids':0x15fea00,
 'native_body_values':0x15fd5a0,'native_body_cache':0x15feac0,'native_body_status':0x1459210,
 'native_body_character':0x1457fd8,'native_body_tracked':0x14576cc,'native_body_ready':0x15fd65a,'native_body_busy':0x15fd659,
 'body_desired_resume':0x62267,
 'native_pack':0x1cd50,'native_fill':0x2ed230,
 'resize_hitbox_resume':0x2df948,'resize_mode_resume':0x2df97a,
 'resize_width_resume':0x2df9af,'resize_width_skip':0x2df9d3,'resize_height_resume':0x2df9e0}
P.Path('plus_ui.ld').write_text('\n'.join(f'{k} = 0x{v:x};' for k,v in symnative.items())+f'''
SECTIONS {{
 . = 0x{NX+0x11000:x};
 .text : {{ *(.text*) }}
 . = 0x{NX+0x4a000:x};
 .bodytext : {{ *(.bodytext*) }}
 . = 0x{NX+0x72000:x};
 .featuretext : {{ *(.featuretext*) *(.rodata) *(.rodata.cst*) *(.rodata.str*) }}
 . = 0x{NX+0xa200:x};
 .data : {{ *(.data*) *(.bss*) *(COMMON) BYTE(0) }}
 /DISCARD/ : {{ *(*) }}
}}
''')
run('as','--64','-o','plus_ui.o','plus_ui_uw.s')
run('as','--64','-o','text_impl.o','text_impl.s')
run('ld','--emit-relocs','-T','plus_ui.ld','-o','plus_ui.elf','plus_ui.o','text_impl.o')
sy={l.split()[-1]:int(l.split()[0],16) for l in out('nm','-n','plus_ui.elf').splitlines() if len(l.split())==3}
for name,lo,hi in [('text',0x11000,0x20000),('data',0xa200,0xc000),('bodytext',0x4a000,0x50000),('featuretext',0x72000,0x7c000)]:
 run('objcopy','-O','binary','-j','.'+name,'plus_ui.elf',name+'.add')
 b=P.Path(name+'.add').read_bytes();assert lo+len(b)<=hi
 empty(lo,b)
# PC-relative native references must be adjusted for the dynamically allocated addon.
for l in out('readelf','-rW','plus_ui.elf').splitlines():
 if (m:=re.match(r'^([0-9a-f]+)\s+\S+\s+(R_X86_64_\w+)\s+([0-9a-f]+)\s+',l)):
  at=int(m[1],16);typ=m[2];target=int(m[3],16)
  assert typ in ('R_X86_64_PC32','R_X86_64_PLT32'),l
  assert NX+0x11000<=at<NX+0x20000 or NX+0x4a000<=at<NX+0x50000 or NX+0x72000<=at<NX+0x7c000,l
  if target<NX:af.append((at-NX,-1))
# MapBlips safe default migration: replace only the legacy registration/binding calls.
# The native registry receives new keys so saved unrestricted settings cannot leak across.
def redirect_addon(at,fn):
 assert p[at]==0xe8 and (at+1,-1) in af,hex(at)
 af.remove((at+1,-1))
 put(at,b'\xe8'+i32(sy[fn]-(NX+at+5)))
for r,old,native in j['refs']:
 at=int(r,16)-0x1c8c000
 if int(old,16)==0x21d900 and 0<=at<0x126a:redirect_addon(at,'register_safe_blip_rows')
 if int(old,16)==0x26c5d0 and 0x126a<=at<0x151c:redirect_addon(at,'lookup_safe_blip')
redirect_addon(0x1abf,'safe_blip_people_enabled')
# UI now exposes All people (OFF); backend expects Only Hostile (ON).
assert p[0x1b04:0x1b07]==bytes.fromhex('0f95c0')
put(0x1b04,bytes.fromhex('0f94c0'))
# Require the new backend's stability marker (in addition to original ABI and PE checks).
assert p[0x15a2:0x15ac]==bytes.fromhex('48ba0e803d9129270000')
assert p[0x15ac:0x15b3]==bytes.fromhex('4839900cc01a00')
put(0x15a4,b'MBSAFE3!')
put(0x15af,S.pack('<I',0x49d100))
# Use the loader-owned reference to the embedded backend, never a separate installed ASI.
assert p[0x153c:0x153e]==b'\xff\x15' and (0x153e,-1) in af
af.remove((0x153e,-1))
put(0x153e,i32(0x20020-0x1542))
# Keep the exact original backend image size check (no PE merge).
assert p[0x1581:0x1583]==bytes.fromhex('753c')

# Incompatible/initializing backend is pinned, so remove external FreeLibrary call.
assert p[0x15c4:0x15c6]==b'\xff\x15' and (0x15c6,-1) in af
af.remove((0x15c6,-1));put(0x15c4,b'\x90'*6)

# Limit range and category counts even if saved numbers exceed the displayed maximum.
for at,oldval,newval in [(0x1b6d,3,2),(0x1b9f,40,24),(0x1bd1,30,12)]:
 assert p[at:at+5]==b'\xb9'+S.pack('<I',oldval)
 put(at+1,S.pack('<I',newval))
# Add wrapper calls before existing restore/ret (unchanged prologues).
for n,fn in [(0,'register_plus2'),(1,'bind_plus2'),(2,'check_bounce_absence')]:
 at,end=j['wrappers'][n]
 ret=end-5
 assert p[ret:end]==bytes.fromhex('4883c428c3')
 put(ret,b'\xe8'+i32(sy[fn]-(NX+ret+5))+bytes.fromhex('4883c428c3'))
 uw=[(a,b+5 if a==at else b,u) for a,b,u in uw]
 j['wrappers'][n][1]+=5
# Replace the old release-only tail helper with the new checked bounce bridge.
at=0x20d4
assert p[at]==0xe8
put(at,b'\xe8'+i32(sy['bounce_tick']-(NX+at+5)))
# Native call-site guard.
def redirect(r,old,fn):
 e=bytes(new.read(r,5));assert e==b'\xe8'+i32(old-r-5),(hex(r),e.hex())
 patch.append((r,e,b'\xe8'+i32(sy[fn]-r-5)));nf.append((r+1,1))
# Replace the old broad alpha initialization with per-category scopes.
# Let native shared context colours remain unscaled; the scoped draw hooks below apply alpha once.
for r in (0x62adc6,0x63a39f,0x63a3b9,0x63a3d3,0x62f648):
 patch=[x for x in patch if x[0]!=r]
 nf=[x for x in nf if x[0]!=r+1]
redirect(0x62adc6,0x62e950,'world_first')
redirect(0x62ade3,0x62cd10,'world_inventory')
redirect(0x62adef,0x62b690,'world_target')
redirect(0x630625,0x62c0b0,'world_grouped')
redirect(0x63bc3a,0x2f0940,'world_poly')
redirect(0x62ee78,0x62ef80,'world_type_cached')
redirect(0x630a68,0x62ef80,'world_type_live')
for r in (0x62c172,0x62cacf,0x62cc88):redirect(r,0x62ef80,'world_label_items')
redirect(0x62dbda,0x62ef80,'world_label_objectives')
redirect(0x62b5d9,0x62ef80,'world_label_animals')
for r in (0x62e87b,0x63011b):redirect(r,0x2c6660,'world_objective')
for r in (0x62f275,0x62f350,0x62f47b,0x62f888,0x2c6b4b,0x2c6baa):
 redirect(r,0x30e140,'world_label_text')
for r in (0x62f3a9,0x62f7d6,0x62c9c3):redirect(r,0x2ebe30,'world_circle')
for r in (0x2c693d,0x2c6974,0x2c69b0,0x2c69e7,0x2c6a1c,0x2c6a57,0x2c6a91,0x2c6acc):
 redirect(r,0x2ec8a0,'world_line')
redirect(0x62f612,0x2ed230,'world_label_fill')
redirect(0x62f713,0x2ee180,'world_label_direct')
r=0x62f648;e=bytes(new.read(r,5));assert e==b'\xe8'+i32(0x1cd50-r-5)
patch.append((r,e,b'\xe8'+i32(NX+0x48551-r-5)));nf.append((r+1,1))
redirect(0x2c2415,0x2bb700,'group_visible_hook')
redirect(0x2c2556,0x2c73d0,'favorite_row')
redirect(0x2c74f8,0x2e52c0,'favorite_width_hook')
redirect(0x2c76e8,0x2d9bb0,'row_label_translate')
redirect(0x2bc256,0x2d9bb0,'row_label_translate')
# Actual text positions, including clipped labels from native widget renderers.
for r in (0x2e2a39,0x2fe7c5,0x2ff6fa,0x3012f6,0x302bb1,0x305c9b,0x3066d8,
 0x306fd2,0x307eb5,0x30926e,0x309a92,0x311d60,0x311df0,0x31292a,0x312ae7,
 0x314ac4,0x3152b7,0x315b20,0x315c03,0x316ba7,0x31898b,0x318b82):
 redirect(r,0x2ee220,'row_extended_text')
# Verified direct calls to native AllocateWidget; inert outside the scoped icon row.
for r in (0x2ddf4b,0x2e2c8f,0x2e8100,0x2e82e4,0x2e8870,0x2e8976,0x2e9483,
 0x2e9613,0x2fdbd4,0x2fddf9,0x2fe0b9,0x2ff1ca,0x2ffe1c,0x300823,
 0x300969,0x300ff2,0x3013b2,0x30274e,0x302cd9,0x30584c,0x30590a,
 0x306b80,0x306c40,0x30c1e8,0x30f2ce,0x310fd6,0x311c8c,0x31282f,
 0x3142dd,0x314829,0x314c7b,0x31567b,0x31645e,0x3166fc,0x317444,
 0x3174e5,0x3175bd,0x3176ea,0x318123,0x318fa9,0x319562,0x319c98):
 redirect(r,0x2e60a0,'row_rect_hook')
r=0x117883;e=bytes(new.read(r,7));assert e==bytes.fromhex('488d15b6cc1000')
patch.append((r,e,e[:3]+i32(sy['inventory_tick_hook']-r-7)));nf.append((r+3,1))
redirect(0x5dfff6,0x5e5b30,'knife_picker_hook')
redirect(0x2a82e3,0x61070,'body_sync_hook')
r=0x6225f;e=bytes.fromhex('428b9411a0d55f01');assert new.read(r,len(e))==e
patch.append((r,e,b'\xe9'+i32(sy['body_desired_read']-r-5)+b'\x90'*3));nf.append((r+1,1))
# Only stock Give success callsites; error and unrelated toast paths untouched.
redirect(0x5e4384,0x5ee610,'silent_give_toast5')
redirect(0x5e43ab,0x5ee610,'silent_give_toast5')
redirect(0x5e4112,0x5ee610,'silent_give_toast4')
redirect(0x5e403b,0x5ee610,'silent_give_toast4')
assert bytes(new.read(0x5e4121,5))==bytes.fromhex('e8aaa10100') # stock confirmation held reader
assert bytes(new.read(0x5e5e78,5))==bytes.fromhex('e8a3a4ffff') # stock give enqueue
redirect(0xc36da,0x263760,'register_cheats_default')
redirect(0x31837c,0x2e1880,'nav_behavior')
redirect(0x3184be,0x2ee180,'nav_text')
redirect(0x31866a,0x2ee180,'nav_text')
# Expand only validated garage accesses. Native INI read/write retain their
# 16-record stack buffers and bounds. The expanded array is separate RW memory.
for r in (0x1ad2b7,0x1ae055,0x1ae3b3,0x1af481,0x1b17cd,0x1b9930):
 e=bytes(new.read(r,7))
 assert e[1]==0x8d and r+7+S.unpack_from('<i',e,3)[0]==0x1467470
 patch.append((r,e,e[:3]+i32(NX+GARRAY-r-7)));nf.append((r+3,1))
r=0x1b2b66;e=bytes.fromhex('0fb6b43270744601');assert new.read(r,8)==e
patch.append((r,e,e[:4]+i32(NX+GARRAY)));nf.append((r+4,1))
for r,e in ((0x1ad249,'83ff0f'),(0x1ad4ac,'4183ff0f'),(0x1adf3b,'83ff0f'),(0x1b2379,'83f80f')):
 e=bytes.fromhex(e);assert new.read(r,len(e))==e
 patch.append((r,e,e[:-1]+bytes([100 if r in (0x1ad4ac,0x1adf3b) else 99])))
r=0x1b2353;e=bytes.fromhex('c74424280f000000');assert new.read(r,8)==e
patch.append((r,e,e[:4]+bytes([99,0,0,0])))
# Slot 100 is transient; not exposed by the slot selector, list, JSON or native INI.
assert GARRAY+101*0x498<=0x6f000
r=0x1addd0;e=bytes.fromhex('488d0df15c7d01ff153bc45000488d058c962b0141b809000000')
assert new.read(r,len(e))==e
d=bytes.fromhex('488d4c2460')+b'\xe8'+i32(sy['feature_commit_record']-r-10)+bytes.fromhex('4885c0')
d+=b'\x0f\x84'+i32(0x1ad5ca-(r+len(d)+6))+bytes.fromhex('41b809000000')
assert len(d)<=len(e)
patch.append((r,e,d+b'\x90'*(len(e)-len(d))));nf.append((r+6,1))
# Protect occupants before the native all-occupants exit call.
redirect(0x2bab4e,0x3056f0,'feature_theme_combo')
redirect(0x1b4d29,0x263760,'garage_register_rows')
redirect(0x1acf4a,0x1adf10,'garage_spawn_hook')
redirect(0x1acf60,0x1b7d30,'garage_tick_hook')
# Background native garage load/flush invokes the expanded storage mirror.
redirect(0x1aef0f,0x2a8980,'saved_card_gate')
# Capture all native installed hashes before native 256-part selection; no other caller changed.
redirect(0x1ad866,0x578390,'garage_capture')
redirect(0x1ad891,0x1b01d0,'garage_capture_filter')
# Failed/unstable captures must not overwrite a valid saved record. The
# native caller had previously saved even when its snapshot returned -1.
r=0x1ad86b
e=bytes.fromhex('418bcc8bf0894dc885c07e45418bdc')
assert new.read(r,len(e))==e
d=bytes.fromhex('85c0')+b'\x0f\x8e'+i32(0x1ad5ca-(r+8))+bytes.fromhex('8bf031c931db')
patch.append((r,e,d+b'\x90'*(len(e)-len(d))))
# Only the garage stage-3 worker is replaced. At this site the original
# has validated the target/GUID, populated r15=vehicle, r12=elapsed,
# r14d=count and rdi=record. Existing pending and finalization epilogues
# preserve all registers and non-mod fields.
r=0x1b8031
e=bytes.fromhex('4981fc701700000f83e7000000413bf60f8dc30000004533c033d2498bcfe8ac483c0084c07570')
assert new.read(r,len(e))==e
d=bytes.fromhex('498bcf498bd4458bc6') # mov rcx,r15 / mov rdx,r12 / mov r8d,r14d
d+=b'\xe8'+i32(sy['garage_restore_step']-(r+len(d)+5))
d+=b'\x84\xc0'
d+=b'\x0f\x85'+i32(0x1b814d-(r+len(d)+6))
d+=b'\xe9'+i32(0x1b80c8-(r+len(d)+5))
assert len(d)<=len(e)
patch.append((r,e,d+b'\x90'*(len(e)-len(d))));nf.append((r+10,1))
for call in (0x1af855,0x1af8fe):redirect(call,0x1b02a0,'garage_read_hook')
for call in (0x1af89d,0x1af94a):redirect(call,0x1b9820,'garage_write_hook')
redirect(0x58b896,0x56f330,'paint_catalog_rebuild')
redirect(0x5760ad,0x57c410,'tuning_tick')
redirect(0x58b94a,0x2cc410,'auto_consume_entry')
r=0x576ab2;e=bytes.fromhex('89941fa00000004863442430418b0c80894c1f38')
assert new.read(r,len(e))==e
patch.append((r,e,b'\xe8'+i32(sy['auto_mark']-r-5)+b'\x90'*(len(e)-5)));nf.append((r+1,1))
for r in (0x562562,0x562585):
 e=bytes(new.read(r,5));assert e==b'\xe9'+i32(0x576880-r-5)
 patch.append((r,e,b'\xe9'+i32(sy['tuning_draw']-r-5)));nf.append((r+1,1))
redirect(0x20af71,0x2c1200,'menu_hook')
redirect(0x2c2038,0x318080,'tabs_hook')
redirect(0x2c925a,0x318080,'tabs_hook')
redirect(0x2c1834,0x2e86f0,'size_hook')
redirect(0x2c1841,0x2e86c0,'position_hook')
# Preserve the native search renderer and native page IDs; replace only navigation presentation.
def inline_call(r,expected,fn,jump=None):
 e=bytes.fromhex(expected);assert new.read(r,len(e))==e,(hex(r),new.read(r,len(e)).hex())
 d=b'\xe8'+i32(sy[fn]-r-5)
 if jump is not None:d+=b'\xe9'+i32(jump-r-10)
 assert len(d)<=len(e)
 patch.append((r,e,d+b'\x90'*(len(e)-len(d))));nf.append((r+1,1))
inline_call(0x2c1a11,'833d3c841d0101750af30f100d4a3de600','toolbar_render',0x2c1e55)
inline_call(0x2c1f20,'486344243485c00f882e010000','render_header',0x2c205b)
inline_call(0x2c2072,'83f9107507e814200000eb05e84d020000','render_selected_page')
# Viewport-clamped 1200px default height, with no sidebar-driven auto-inflation.
r=0x2c1680;e=bytes.fromhex('f30f10050041e600');assert new.read(r,len(e))==e
patch.append((r,e,e[:4]+i32(sy['preferred_menu_height']-r-8)));nf.append((r+4,1))
r=0x2c1694;e=bytes.fromhex('803d0f5e8d0100');assert new.read(r,len(e))==e
patch.append((r,e,b'\xe9'+i32(0x2c16d6-r-5)+b'\x90'*2))
# Root-specific mouse resize behavior; native child windows retain their own corner handling.
redirect(0x2c185c,0x2deee0,'root_begin_hook')
# Branding: leave the native Begin title and original author metadata intact.
# Only replace the root's credit pointer at its native hover setter and
# the native title-bar draw call (scope-guarded for non-root windows).
assert new.cstr(0x712454)=='GTA VI' and new.cstr(0x10f7fa8)=='Made by Travers'
r=0x2c1846;e=bytes.fromhex('488b0deb851d01')
assert bytes(new.read(r,len(e)))==e
assert r+7+S.unpack_from('<i',e,3)[0]==0x1499e38
patch.append((r,e,b'\x48\x8d\x0d'+i32(sy['enhanced_credit']-r-7)));nf.append((r+3,1))
redirect(0x2e0439,0x2ee180,'root_title_draw')
# Native WndProc has already given GUI its message at this call site.
# Extend its own capture filter, without replacing a window proc or keyboard hook.
redirect(0x20be11,0x212be0,'capture_window_filter')
for r,e in ((0x202354,'0fb60d905b7901'),(0x202406,'0fb60dde5a7901')):
 e=bytes.fromhex(e);assert new.read(r,len(e))==e
 patch.append((r,e,b'\xe8'+i32(sy['raw_capture_gate']-r-5)+b'\x90'*2))
 nf.append((r+1,1))
redirect(0x2c1eb1,0x2e54a0,'content_height_hook')
redirect(0x2c208d,0x30a170,'finish_layout_hook')
for r,e,fn in [
 (0x2df940,'0f28c3f3410f5cc2','resize_hitbox'),
 (0x2df973,'4489be3cfc0100','resize_mode'),
 (0x2df9a3,'f30f1006f30f5c86a8fc0100','resize_width'),
 (0x2df9d3,'f30f104604f30f5c86acfc0100','resize_height')]:
 e=bytes.fromhex(e);assert new.read(r,len(e))==e
 patch.append((r,e,b'\xe9'+i32(sy[fn]-r-5)+b'\x90'*(len(e)-5)));nf.append((r+1,1))
# First 13 bytes of native text draw are leaf instructions; reproduce their
# alpha gate in the add-on trampoline and resume at the unmodified prologue.
r=0x2ee180;e=bytes.fromhex('4181f9000000010f8283000000')
assert new.read(r,len(e))==e
patch.append((r,e,b'\xe9'+i32(sy['text_dispatch']-r-5)+b'\x90'*8));nf.append((r+1,1))
# Extra unwind information uses a previously empty part of the read-only region.
u=0x10200
for f,end,events in funcs:
 if not events:continue
 start=sy[f];last=sy[end];slots=[]
 for label,kind,value,*rest in reversed(events):
  offset=sy[label]-start;assert 0<offset<=255
  if kind==0:slots.append(bytes([offset,value<<4]))
  elif kind==1 and value<=128:slots.append(bytes([offset,((value-8)//8)<<4|2]))
  elif kind==1:slots.extend((bytes([offset,1]),S.pack('<H',value//8)))
  else:slots.extend((bytes([offset,value<<4|8]),S.pack('<H',rest[0]//16)))
 plen=sy[events[-1][0]]-start
 b=bytes([1,plen,len(slots),0])+b''.join(slots)+b'\0\0'*(len(slots)%2)
 empty(u,b);uw.append((start-NX,last-NX,u));u+=len(b)
assert u<0x11000
# Clear and rebuild the original table without changing the original unwind blobs.
p[0xc000:0xc000+12*len(j['unwind'])]=b'\0'*(12*len(j['unwind']))
uw.sort();assert all(x[1]<=y[0] for x,y in zip(uw,uw[1:]))
for i,row in enumerate(uw):empty(0xc000+12*i,S.pack('<III',*row))
assert 0xc000+12*len(uw)<0xd000
patch.sort();assert all(r+len(e)<=n for (r,e,d),(n,a,b) in zip(patch,patch[1:]))
header=P.Path('patches.h').read_text().split('typedef struct { unsigned rva;')[0]
header=re.sub(r'#define EXT_SIZE 0x[0-9a-f]+u',f'#define EXT_SIZE 0x{EXT100:x}u',header)
header=re.sub(r'#define UNWIND_COUNT \d+u',f'#define UNWIND_COUNT {len(uw)}u',header)
header+='typedef struct { unsigned rva; unsigned short size; unsigned char expected[176],newbytes[176]; } patch_t;\nstatic const patch_t patches[]={\n'
for r,e,d in patch:header+='{0x%x,%d,{%s},{%s}},\n'%(r,len(e),','.join(map(str,e)),','.join(map(str,d)))
header+='};\ntypedef struct { unsigned off; int sign; } fixup_t;\n'
for name,items in [('native_fix',nf),('addon_fix',af)]:header+='static const fixup_t '+name+'[]={'+','.join('{0x%x,%d}'%x for x in sorted(set(items)))+'};\n'
P.Path('patches.h').write_text(header)
P.Path('payload.bin').write_bytes(p)
j.update(plus2=True,plus3=True,patches=[[hex(r),e.hex(),d.hex()] for r,e,d in patch],native_fix=nf,addon_fix=af,unwind=uw,plus2_symbols={k:hex(v-NX) for k,v in sy.items() if NX<=v<NX+EXT100})
P.Path('migration.json').write_text(json.dumps(j,indent=2))
P.Path('plus2_symbols.h').write_text('\n'.join('#define ADD_'+k+' '+hex(sy[k]-NX) for k in ('menu_hook','tabs_hook','text_hook','position_hook','size_hook','text_impl','toolbar_render','render_header','render_selected_page','preferred_menu_height','root_begin_hook','root_resize_scope','vertical_drag','resize_hitbox','resize_mode','resize_width','resize_height','content_height_hook','finish_layout_hook','tuning_draw','tuning_tick','nav_behavior','world_first','world_label_dynamic','world_pending_type','world_section','world_objective','category_for_group','group_visible_hook','auto_mark','auto_consume','auto_consume_cat','auto_consume_busy','auto_mask','auto_generation','world_label_text','world_grouped','world_inventory','world_poly','register_cheats_default','favorite_row','favorite_width_hook','row_rect_hook','row_label_translate','row_extended_text','inventory_tick_hook','knife_picker_hook','silent_give_toast5','silent_give_toast4','favorite_store','favorites_loaded','favorite_toggle','favorite_contains','record_destination','plus_emblem_key','plus_emblem_draw','plus_combo','body_sync_hook','body_profiles','body_profiles_ready','body_desired_read','body_selected','garage_write_hook','garage_read_hook','garage_capture','garage_restore_step','saved_card_gate','paint_catalog_rebuild','garage_card100','garage_register_rows','garage_tick_hook','garage_spawn_hook','garage_move_tick','garage_seat','garage_bind_inside','garage_list_draw','garage_list_cancel','screenshot_tick','screenshot_bind','capture_setting','capture_refresh','capture_window_filter','raw_capture_gate','garage_list_text','feature_nearest','garage_rename_selected','feature_commit_record','feature_garage_tick','theme_begin','theme_end','feature_theme_combo','vice_theme_apply','stay_clean_tick'))+'\n')
print('Extended:',len(patch),'patches,',len(af)+len(nf),'fixups,',len(uw),'unwind records')
