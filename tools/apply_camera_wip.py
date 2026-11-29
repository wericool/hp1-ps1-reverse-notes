from pathlib import Path
import hashlib,json,shutil
p=Path(__file__).resolve().parents[1];w=p/'work-in-progress/mode-camera';m=json.loads((w/'manifest.json').read_text())['files'];dest=p/'engine/full-src'
sha=lambda f:hashlib.sha256(f.read_bytes()).hexdigest().upper()
for n,v in m.items():
 f=dest/n
 if v['base_sha256'] is None:assert not f.exists(),n
 else:assert f.is_file() and sha(f)==v['base_sha256'],n
 assert sha(w/n)==v['candidate_sha256'],n
backup=p/'build/before-camera-wip';backup.mkdir(parents=True,exist_ok=False)
for n,v in m.items():
 if (dest/n).exists():shutil.copy2(dest/n,backup/n)
 shutil.copy2(w/n,dest/n)
print('WIP applied;not an accepted stage. Default snapshot hashes now intentionally differ.')
