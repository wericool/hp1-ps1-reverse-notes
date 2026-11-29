"""Build the source-only recovery checkout on Windows using MinGW-w64."""
from pathlib import Path
import argparse,concurrent.futures,json,os,re,shutil,subprocess,sys
ROOT=Path(__file__).resolve().parents[1]
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--compiler',default=os.environ.get('CXX','g++'))
    ap.add_argument('--build-dir',type=Path,default=ROOT/'build')
    ap.add_argument('--jobs',type=int,default=4);ap.add_argument('--clean',action='store_true',help='Recompile every source;does not delete files')
    args=ap.parse_args();compiler=shutil.which(args.compiler) or args.compiler
    if not Path(compiler).is_file():ap.error('MinGW-w64 g++ was not found;pass --compiler PATH or set CXX')
    source=ROOT/'engine/full-src';build=args.build_dir.resolve();build.mkdir(parents=True,exist_ok=True)
    sources=json.loads((ROOT/'engine/sources.json').read_text())
    def deps(name,seen=None):
        seen=set() if seen is None else seen;p=source/name
        if p in seen:return seen
        if not p.is_file():raise RuntimeError(f'Missing source/header:{name}')
        seen.add(p)
        for h in re.findall(r'^\s*#include\s*"([^"]+)"',p.read_text(encoding='utf-8-sig'),re.M):deps(h,seen)
        return seen
    def compile_one(name):
        obj=build/(name+'.obj');headers=deps(name)
        if not args.clean and obj.exists() and obj.stat().st_mtime_ns>=max(f.stat().st_mtime_ns for f in headers|{Path(__file__),ROOT/'engine/sources.json'}):return False
        cmd=[str(compiler),'-std=c++17','-Wall','-Wextra','-Werror','-Wpedantic','-O2','-DNDEBUG','-DUNICODE','-D_UNICODE','-DNOMINMAX','-I',str(source),'-c',str(source/name),'-o',str(obj)]
        if name=='native_cold_scene.cpp':cmd+=['-fno-ipa-icf']
        result=subprocess.run(cmd,capture_output=True)
        (build/(name+'.log')).write_bytes(result.stdout+result.stderr)
        if result.returncode:raise RuntimeError(f'Compile failed:{name};see build log')
        return True
    count=0
    with concurrent.futures.ThreadPoolExecutor(max_workers=max(1,min(8,args.jobs))) as pool:
        jobs={pool.submit(compile_one,n):n for n in sources}
        for done,f in enumerate(concurrent.futures.as_completed(jobs),1):
            count+=f.result()
            if done%10==0 or done==len(sources):print(f'Checked {done}/{len(sources)} translation units;compiled {count}',flush=True)
    rsp=build/'main.rsp';rsp.write_text('\n'.join('"'+str(build/(n+'.obj')).replace('\\','/')+'"' for n in sources)+'\n')
    exe=build/'native-pc-main.exe'
    cmd=[str(compiler),'-static','-static-libgcc','-static-libstdc++','@'+str(rsp),'-o',str(exe),'-lbcrypt','-ld3d11','-ldxgi','-ld3dcompiler','-ldwrite','-lwindowscodecs','-lole32','-luuid','-lshell32','-luser32','-lxaudio2_9']
    result=subprocess.run(cmd,capture_output=True);(build/'link.log').write_bytes(result.stdout+result.stderr)
    if result.returncode:raise RuntimeError('Link failed;see build/link.log')
    print(f'BUILD_OK sources={len(sources)} compiled={count} executable={exe}',flush=True)
if __name__=='__main__':
    try:main()
    except Exception as e:print(str(e),file=sys.stderr);sys.exit(1)
