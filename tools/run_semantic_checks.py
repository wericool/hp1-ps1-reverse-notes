from pathlib import Path
import argparse,subprocess,sys
p=Path(__file__).resolve().parents[1];a=argparse.ArgumentParser();a.add_argument('--compiler',default='g++');a.add_argument('--gam',type=Path,required=True);x=a.parse_args()
if not x.gam.is_file():a.error('Supply your own PAL EURO1.GAM')
out=p/'build/semantic';out.mkdir(parents=True,exist_ok=True)
for name in ['mode-pad-edges','pause-release','modal-primary']:
 source=p/'tests/research'/('check-'+name+'-original.cpp');exe=out/(name+'.exe')
 cmd=[x.compiler,'-std=c++17','-O2','-static',str(source),'-I'+str(p/'engine/full-src'),'-I'+str(p/'engine'),'-I'+str(p/'tests/research'),'-o',str(exe)]
 if name=='modal-primary':cmd += [str(p/'engine/full-src/front_end_heap.cpp'),str(p/'engine/full-src/native_random.cpp')]
 subprocess.run(cmd,check=True);subprocess.run([str(exe),str(x.gam.resolve())],check=True)
print('SEMANTIC_CHECKS_OK;not full gameplay acceptance')
