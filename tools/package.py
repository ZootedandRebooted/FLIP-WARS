# SPDX-License-Identifier: GPL-3.0-only
"""Create an offline, deterministic ZIP with executable, data and full corresponding source."""
from install import RUNTIME
import hashlib
import json
import sys
from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

def package(build):
    base=Path(__file__).resolve().parent.parent
    version=(base/'VERSION').read_text().strip()
    binary=(build/'flipwars').read_bytes()
    if binary[:6]!=b'\x7fELF\x02\x01' or binary[18:20]!=b'\xb7\0':
        raise ValueError("Expected a Linux AArch64 executable")
    files={'flipwars':binary,'FLIP WARS.sh':(base/'platform/FLIP WARS.sh').read_bytes(),
           'install.py':(base/'tools/install.py').read_bytes()}
    for name in RUNTIME[1:]:
        files[name]=(base/name).read_bytes()
    for folder in ('src','platform','content','tests','tools','docs','.'):
        for p in sorted((base/folder).glob('*')):
            if folder=='content' and 'content/'+p.name not in RUNTIME: continue
            if p.is_symlink(): continue
            if p.is_file() and not p.name.startswith('.') and not (folder=='.' and p.name not in ('VERSION','Makefile','README.md','CONTRIBUTING.md','LICENSE','ASSETS.md')) and p.suffix not in ('.pyc','.zip','.bmp'):
                files['source/'+str(p.relative_to(base))]=p.read_bytes()
    manifest={k:hashlib.sha256(v).hexdigest() for k,v in files.items()}
    files['manifest.json']=json.dumps(manifest,indent=2,sort_keys=True).encode()
    out=build/f'FLIP-WARS-{version}.zip'
    with ZipFile(out,'w') as z:
        for name,data in sorted(files.items()):
            info=ZipInfo(name)
            info.external_attr=(0o100755 if name in ('FLIP WARS.sh','flipwars') else 0o100644)<<16
            z.writestr(info,data,compress_type=ZIP_DEFLATED)
    print(hashlib.sha256(out.read_bytes()).hexdigest(),out.name)
    return out
if __name__=='__main__': package(Path(sys.argv[1]))
