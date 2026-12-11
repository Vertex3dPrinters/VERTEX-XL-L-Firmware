"""Run the production AVR menu lookup instructions in avr-gdb for all four languages."""
from pathlib import Path
import json,re,struct,subprocess,sys,hashlib,os
from elftools.elf.elffile import ELFFile
sys.path.insert(0,'lang')
from lib.io import load_map
from lib.charset import source_to_unicode
out=Path(sys.argv[1]).resolve()
fw=out/'build_gen/VERTEX_XL'
elfpath=fw/'VERTEX_XL_lang_base'
os.environ['PATH']=str(Path('.dependencies/avr-gcc-7.3.0/bin').resolve())+os.pathsep+os.environ['PATH']
app=(out/'application.bin').read_bytes()
cat=(out/'catalog.bin').read_bytes()
assert hashlib.sha256(app).hexdigest()=='60c6fd0780139c148a1f3e1ba87700cb2ae80f50633f38c82e75801de6e16bd8'
assert hashlib.sha256(cat).hexdigest()=='26fd43ac82bd708e0225f662cdf2ecdac677085dd0cc968633aa3625ab387f35'
with elfpath.open('rb') as f:
 elf=ELFFile(f)
 text=elf.get_section_by_name('.text')
 assert text['sh_addr']==0
 pos=text['sh_offset']
 nbytes=text['sh_size']
 sym=elf.get_section_by_name('.symtab')
 addr=lambda n:sym.get_symbol_by_name(n)[0]['st_value']
 sec,pri,sel,table,name,trans=[addr(n) for n in ('_SEC_LANG','_PRI_LANG_SIGNATURE','lang_selected','lang_table','lang_get_name_by_code','lang_get_translation')]
 assert (name,trans)==(0xeade,0xed3e)
 assert elfpath.read_bytes()[pos+name:pos+trans+72]==app[name:trans+72]
slots=load_map(fw/'lang/VERTEX_XL_lang.map')
slots=[s for s in slots if s['name']!='_PRI_LANG_SIGNATURE']
assert len(slots)==426
main=['Settings','Main','Preheat','Calibration','Load filament','Unload filament','Print from SD','Back','Support']
report={}
offset=0
for lang,label in [('en','English'),('es','Espanol'),('cs','Cestina'),('pl','Polski')]:
 image=bytearray(app)
 code=0x656e
 if lang!='en':
  magic,size,count,checksum,code,sig=struct.unpack_from('<IHHHHI',cat,offset)
  assert magic==0x4bb45aa5 and count==431 and int.from_bytes(app[pri:pri+4],'little')==sig
  block=cat[offset:offset+size]
  assert (sum(block[:8:2]+block[10::2])*256+sum(block[1:8:2]+block[11::2]))%65536==checksum
  assert code==int.from_bytes(lang.encode(),'big')
  image[sec:sec+size]=block
  offset+=size
 simulator=bytearray(elfpath.read_bytes())
 simulator[pos:pos+nbytes]=image[:nbytes]
 (out/'sim.elf').write_bytes(simulator)
 commands=['set pagination off','target sim','load','break *0','run','set $r1=0',
 'set {unsigned char}%d=%d'%(sel,int(lang!='en')),'set {unsigned short}%d=%d'%(table,sec),
 'break *(lang_get_translation+14)']
 for delta in [20,40,46,52,58]:
  assert image[name+delta:name+delta+2]==b'\x08\x95'
  commands.append('break *(lang_get_name_by_code+%d)'%delta)
 for pc,val in [(name,code)]+[(trans,s['offset']) for s in slots]:
  commands+=['set $pc=0x%x'%pc,'set $r24=%d'%(val%256),'set $r25=%d'%(val//256),'continue',r'printf "RESULT %u\n", (unsigned int)$r24 + ((unsigned int)$r25 << 8)']
 (out/'sim.gdb').write_text('\n'.join(commands)+'\n')
 p=subprocess.run(['avr-gdb','-nx','-batch','sim.elf','-x','sim.gdb'],cwd=out,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=100)
 (out/(lang+'.log')).write_bytes(p.stdout)
 results=[int(a) for a in re.findall(rb'RESULT (\d+)',p.stdout)]
 assert p.returncode==0 and len(results)==427,(p.returncode,len(results),p.stdout[-500:])
 string=lambda i:bytes(image[i:image.index(0,i)])
 assert string(results[0])==label.encode(),(lang,results[0],string(results[0]))
 menu={}
 for s,ptr in zip(slots,results[1:]):
  i=s['offset']
  expected=i+2
  if lang!='en':
   k=int.from_bytes(image[i:i+2],'little')
   assert k<count
   j=struct.unpack_from('<H',block,16+2*k)[0]
   assert 16+count*2<=j<size
   if block[j]:expected=sec+j
  assert ptr==expected,(lang,i,ptr,expected)
  val=string(ptr)
  assert b'???' not in val
  en=s['data'].decode('latin1')
  if en in main:
   assert val and (lang=='en' or val!=s['data'])
   menu[en]=source_to_unicode(val.decode('latin1'))
 assert len(menu)==len(main)
 report[lang]=dict(name=label,lookups=len(slots),menu=menu)
 print(json.dumps(report[lang]),flush=True)
assert offset==len(cat)
(out/'menus.json').write_text(json.dumps(report,indent=2,ensure_ascii=False),encoding='utf8')
