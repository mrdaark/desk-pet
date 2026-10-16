"""Package only tracked deliverables, never workspace secrets or caches."""
import argparse
from pathlib import Path
import subprocess
import zipfile

p=argparse.ArgumentParser(description=__doc__)
p.add_argument('output',type=Path)
a=p.parse_args()
root=Path(__file__).resolve().parents[1]
files=subprocess.check_output(['git','ls-files','-z'],cwd=root).decode().split('\0')
a.output.parent.mkdir(parents=True,exist_ok=True)
with zipfile.ZipFile(a.output,'w',zipfile.ZIP_DEFLATED) as z:
    for name in files:
        if not name or name.startswith(('.git','.superpowers/','.worktrees/')): continue
        if name in ('sdkconfig','sdkconfig.old') or '/__pycache__/' in name or (Path(name).name.startswith('.env') and Path(name).name!='.env.example'): raise ValueError(f'Forbidden packaged file: {name}')
        z.write(root/name,arcname='desk-pet/'+name)
print(a.output.resolve())
