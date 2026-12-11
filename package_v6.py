"""Recreate the XL V6 3.14.1-8237 release using the installed catalog ABI."""
from pathlib import Path
import sys,struct,hashlib,subprocess,json
from elftools.elf.elffile import ELFFile
sys.path.insert(0,'lang')
from lib.io import load_map
base=Path(__file__).resolve().parent
out=Path(sys.argv[1]).resolve()
fw=out/'build_gen/VERTEX_XL'
legacy=json.loads((base/'VERTEX_XL_legacy_ids.json').read_text())
symbols=load_map(fw/'lang/VERTEX_XL_lang.map')
m=out/'v6.map'
sig=0x92f1aec9
with m.open('w') as f:
 print('OFFSET\tSIZE\tNAME\tID\tSTRING',file=f)
 for text,i in sorted(legacy.items(),key=lambda x:x[1]):
  print('0000\t0000\tmsg_{}\t{}\t{}'.format(i,i,bytes.fromhex(text)),file=f)
 print('0000\t0004\t_PRI_LANG_SIGNATURE\t\t{}'.format(sig),file=f)
catalog=b''
for code in ['es','cs','pl']:
 dest=out/(code+'.bin')
 subprocess.run([sys.executable,'lang/lang-build.py',m,'lang/po/Firmware_'+code+'.po',dest],check=True)
 catalog+=dest.read_bytes()
print('catalog',len(catalog),hashlib.sha256(catalog).hexdigest())
(out/'catalog.bin').write_bytes(catalog)
data=bytearray((fw/'VERTEX_XL_bilingual.bin').read_bytes())
for s in symbols:
 if s['name']=='_PRI_LANG_SIGNATURE':
  struct.pack_into('<I',data,s['offset'],sig)
 else:
  struct.pack_into('<H',data,s['offset'],legacy[s['data'].hex()])
with (fw/'VERTEX_XL_lang_base').open('rb') as f:
 sec=ELFFile(f).get_section_by_name('.symtab').get_symbol_by_name('_SEC_LANG')[0]
 size=struct.unpack_from('<H',catalog,4)[0]
 assert size<=sec['st_size']
 data[sec['st_value']:sec['st_value']+size]=catalog[:size]
(out/'application.bin').write_bytes(data)
full=b''
for part in ['application','catalog']:
 dest=out/(part+'.hex')
 subprocess.run(['avr-objcopy','-I','binary','-O','ihex',out/(part+'.bin'),dest],check=True)
 full+=dest.read_bytes()
 print(part,hashlib.sha256(dest.read_bytes()).hexdigest())
print('full',hashlib.sha256(full).hexdigest())
if hashlib.sha256(full).hexdigest()!='9ee0d0199556bd152ec58d71f4ae0d1208cd056a4cfefbc559bdf6d922f4c181':
 raise SystemExit('Release checksum mismatch')
(out/'VERTEX_XL_E3D_V6_3.14.1-8237_EN_ES_CS_PL.hex').write_bytes(full)
