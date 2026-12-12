# SPDX-License-Identifier: GPL-3.0-only
"""Create an independent build tree with selected data replacements."""
import argparse
from pathlib import Path
import shutil
import struct
from install import RUNTIME

BASE=Path(__file__).resolve().parent.parent
ALLOWED={Path(n).name for n in RUNTIME if n.startswith('content/') and n.endswith(('.tbl','.png','.map','.beat'))}

def dimensions(path):
    with path.open('rb') as f:
        header=f.read(24)
    if len(header)!=24 or header[:8]!=b'\x89PNG\r\n\x1a\n' or header[12:16]!=b'IHDR':
        raise ValueError('Expected PNG '+path.name)
    return struct.unpack('>II',header[16:])

def expand(folder,dest):
    folder=Path(folder).resolve(strict=True)
    dest=Path(dest).resolve()
    if dest.exists() or dest.is_relative_to(BASE) or dest.is_relative_to(folder):
        raise ValueError('Choose a new directory outside the source and pack')
    changes=list(folder.iterdir())
    if not changes: raise ValueError('Empty pack')
    for f in changes:
        if f.is_symlink() or f.name not in ALLOWED or not f.is_file():
            raise ValueError('Unrecognized pack entry '+f.name)
        if f.stat().st_size>=16*1024*1024: raise ValueError('Oversize entry '+f.name)
        if f.suffix=='.png':
            if dimensions(f)!=dimensions(BASE/'content'/f.name):
                raise ValueError('Wrong PNG size '+f.name)
        elif not f.read_text(encoding='ascii').strip(): raise ValueError('Empty table '+f.name)
    dest.mkdir(parents=True)
    for name in ('README.md','CONTRIBUTING.md','ASSETS.md','VERSION','LICENSE','Makefile'):
        shutil.copyfile(BASE/name,dest/name)
    for name in ('src','tests','tools','docs','platform','content'):
        (dest/name).mkdir()
        for f in (BASE/name).iterdir():
            if f.is_file() and not f.is_symlink() and not f.name.startswith('.') and f.suffix!='.pyc':
                if name!='content' or 'content/'+f.name in RUNTIME:
                    shutil.copyfile(f,dest/name/f.name)
    for f in changes: shutil.copyfile(f,dest/'content'/f.name)
    print('Prepared',len(changes),'replacements in',dest)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('pack',type=Path)
    parser.add_argument('destination',type=Path)
    args=parser.parse_args()
    expand(args.pack,args.destination)
