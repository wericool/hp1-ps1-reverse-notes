"""Audit actual Git index blobs or a source-only checkout without printing secrets."""
from pathlib import Path
import argparse,hashlib,json,re,subprocess,sys
DENIED={'.sav','.gam','.wad','.dat','.dir','.bin','.cue','.iso','.asm','.exe','.dll','.obj','.o','.pdb','.png','.jpg','.jpeg','.bmp','.tim','.tpsx','.wav','.vag','.xa','.str','.mp3','.mp4','.zip','.7z','.bundle','.pem','.key','.env','.log','.out'}
BAD=[('secret',re.compile(rb'(?:gh[pousr]_[A-Za-z0-9_]{25,}|github_pat_[A-Za-z0-9_]{30,}|sk-[A-Za-z0-9_-]{25,}|-----BEGIN [A-Z ]*PRIVATE KEY-----)')),
     ('personal_path',re.compile(rb'(?:[A-Za-z]:[\\/]+Users[\\/]|/ho'+rb'me/[^/\s]+/|/Use'+rb'rs/[^/\s]+/)')),
     ('credential_assignment',re.compile(rb'(?im)^\s*(?:api[_-]?key|access[_-]?token|password)\s*[:=]\s*[\x22\x27][^\x22\x27\r\n]{12,}[\x22\x27]'))]
def scan(name,data):
    issues=[];p=Path(name)
    if p.suffix.lower() in DENIED or any(x in {'.git','claude-memory','user-data','extracted','Bios','RUS'} for x in p.parts):issues.append('excluded_kind')
    if data.startswith((b'MZ',b'PS-X EXE',b'PK\x03\x04',b'\x89PNG',b'RIFF',b'\x7fELF')) or b'\x00' in data:issues.append('binary_payload')
    for kind,pattern in BAD:
        if pattern.search(data):issues.append(kind)
    try:data.decode('utf-8-sig')
    except UnicodeDecodeError:issues.append('not_utf8_text')
    if re.search(rb'[A-Za-z0-9+/]{500,}={0,2}',data):issues.append('embedded_blob_candidate')
    return issues
def main():
    ap=argparse.ArgumentParser();ap.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1]);ap.add_argument('--index',action='store_true');ap.add_argument('--all-history',action='store_true');ap.add_argument('--output',type=Path);a=ap.parse_args();root=a.root.resolve()
    def git(*args):return subprocess.check_output(['git','-C',str(root),*args])
    entries=[]
    if a.all_history:
        seen=set()
        for commit in git('rev-list','--all').decode().splitlines():
            for row in git('ls-tree','-rz',commit).split(b'\0'):
                if not row:continue
                meta,name=row.split(b'\t',1);_,kind,oid=meta.split()
                if kind!=b'blob':continue
                key=(name,oid)
                if key in seen:continue
                seen.add(key);entries.append((name.decode(),git('cat-file','blob',oid.decode())))
    elif a.index:
        for row in git('ls-files','--stage','-z').split(b'\0'):
            if not row:continue
            meta,name=row.split(b'\t',1);_,oid,stage=meta.split()
            if stage!=b'0':raise RuntimeError('Unmerged index')
            entries.append((name.decode(),git('cat-file','blob',oid.decode())))
    else:
        allow=json.loads((root/'EXPORT_MANIFEST.json').read_text())['files']
        entries=[(n,(root/n).read_bytes()) for n in allow]+[('EXPORT_MANIFEST.json',(root/'EXPORT_MANIFEST.json').read_bytes())]
    problems=[{'path':n,'issues':bad} for n,b in entries if (bad:=scan(n,b))]
    report=dict(scope='reachable_git_history' if a.all_history else 'git_index' if a.index else 'manifest_files',files=len(entries),bytes=sum(len(b) for _,b in entries),issues=problems)
    if a.output:a.output.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(report,indent=2));return bool(problems)
if __name__=='__main__':sys.exit(main())
