"""Build the exact VERTEX XL E3D V6 firmware from the exported Windows source."""
from pathlib import Path
import os,subprocess,sys
root=Path(__file__).resolve().parent
os.chdir(root)
deps=root/'.dependencies'
out=root/'build-v6'
os.environ['PATH']=os.pathsep.join([str(deps/p) for p in ('avr-gcc-7.3.0/bin','cmake-3.22.5/bin','ninja-1.12.1')]+[os.environ['PATH']])
# Keep the original upstream base build identifiers used by the tested image.
subprocess.run(['cmake','-S','.','-B',out,'-G','Ninja','-DCMAKE_BUILD_TYPE=Release',
 '-DCMAKE_TOOLCHAIN_FILE=cmake/AvrGcc.cmake','-DPython3_EXECUTABLE='+sys.executable,
 '-DFW_VARIANTS=VERTEX_XL','-DMAIN_LANGUAGES=es;cs;pl','-DCOMMUNITY_LANGUAGES=',
 '-DFW_COMMIT_DSC=v3.14.1-8237','-DFW_COMMIT_HASH=74a577bc0','-DPROJECT_VERSION_TIMESTAMP=1727189687'],check=True)
subprocess.run(['cmake','--build',out,'--target','VERTEX_XL_MULTILANG','-j','6'],check=True)
subprocess.run([sys.executable,'package_v6.py',out],check=True)
