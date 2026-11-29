from pathlib import Path
import hashlib,json,sys
p=Path(__file__).resolve().parents[1];m=json.loads((p/'EXPORT_MANIFEST.json').read_text())['files']
bad=[n for n,h in m.items() if not (p/n).is_file() or hashlib.sha256((p/n).read_bytes()).hexdigest().upper()!=h]
print('SNAPSHOT_OK' if not bad else 'SNAPSHOT_DIFFERENCES',len(m),'files')
for n in bad:print(n)
sys.exit(bool(bad))
