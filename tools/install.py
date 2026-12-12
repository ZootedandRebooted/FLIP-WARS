# SPDX-License-Identifier: GPL-3.0-only
"""Install an offline build on a mounted userdata volume, or switch to the previous build."""
import argparse, hashlib, json, os, re, tempfile
from pathlib import Path
from zipfile import ZipFile
from contextlib import contextmanager
import fcntl

DISTRICT=('flipwars','content/brick.cfg','content/street.map','content/traffic.png','content/crowd.png','content/avenue.png','content/inside.png','content/people.tbl','content/producer.png','content/street.png','content/FlipWarz.png','content/check.beat','LICENSE','VERSION')
CAMPAIGN=tuple(path for path in DISTRICT if path!='content/FlipWarz.png')+('content/alternate.png','content/home.png','content/records.png','content/machines.tbl','content/opening.tbl','content/club.png','content/perform.png','content/party.png','content/tracks.tbl','content/types.tbl','content/phrases.tbl','content/cast.png','content/fade.png','content/bob.png','content/rider.png','content/shops.tbl','content/items.tbl','content/missions.tbl','content/equipment.tbl','content/districts.png','content/venues1.png','content/block.png','content/floor.png','content/tour.tbl','content/finals.tbl')
TRAFFIC=CAMPAIGN+('content/turns.png',)
RUNTIME=TRAFFIC+('content/shop.png','content/cities.png','content/objects.png')
LAUNCH='FLIP WARS.sh'

def sha(data): return hashlib.sha256(data).hexdigest()
def require(value,message):
    if not value: raise ValueError(message)

def validate_id(key):
    require(re.fullmatch('[0-9a-f]{64}',key),'Invalid FLIP WARS build identifier')
    return key

def verified(folder,key):
    validate_id(key)
    info=(folder/'checks.json').read_bytes()
    require(sha(info)==key,'Damaged build index')
    manifest=json.loads(info)
    # v0.1 street builds predate district assets. Verify the exact versioned file set.
    base_files=('flipwars','content/brick.cfg','content/street.map','content/producer.png','content/street.png','content/FlipWarz.png','content/check.beat','LICENSE','VERSION')
    require(set(manifest) in (set(base_files),set(DISTRICT),set(CAMPAIGN),set(TRAFFIC),set(RUNTIME)),'Unexpected file set')
    for name in manifest:
        require(sha((folder/name).read_bytes())==manifest[name],'Changed build file '+name)

def atomic(path,content,mode=0o644):
    with tempfile.NamedTemporaryFile(dir=path.parent,prefix='.fw-',delete=False) as f:
        tmp=Path(f.name)
        f.write(content)
        f.flush()
        os.fsync(f.fileno())
    try:
        tmp.chmod(mode)
        tmp.replace(path)
    finally:
        tmp.unlink(missing_ok=True)

@contextmanager
def lock(base):
    with (base/'install.lock').open('ab') as f:
        fcntl.flock(f.fileno(),fcntl.LOCK_EX)
        yield

def install(root,archive=None):
    root=Path(root).resolve(strict=True)
    ports=root/'roms/ports'
    require(ports.is_dir() and ports.resolve()==ports,'Expected a real Knulli userdata volume containing roms/ports')
    base=ports/'flip-wars'
    builds=base/'builds'
    launcher=ports/LAUNCH
    for path in (base,builds,launcher,base/'active',base/'install.lock'):
        require(not path.is_symlink(),'Refusing symlink: '+str(path))
    require(not base.exists() or (base/'install.lock').is_file(),'Unrecognized existing flip-wars directory')
    builds.mkdir(parents=True,exist_ok=True)
    with lock(base):
        selection=base/'active'
        old,previous=selection.read_text().split() if selection.exists() else ('-','-')
        if old!='-': validate_id(old)
        if archive is None:
            require(previous!='-','No previous FLIP WARS build')
            target=validate_id(previous)
            verified(builds/target,target)
        else:
            with ZipFile(archive) as z:
                manifest=json.loads(z.read('manifest.json'))
                payload={}
                for name in (*RUNTIME,LAUNCH):
                    require(z.getinfo(name).file_size<16*1024*1024,'Unexpected size')
                    payload[name]=z.read(name)
                    require(sha(payload[name])==manifest[name],'Package checksum mismatch: '+name)
            if launcher.exists():
                legacy=sha(launcher.read_bytes())=='d9328a0d6aec89d3b0926396276aa7d2c5bd730a398a443a9814d85619268893'
                require(legacy or launcher.read_bytes()==payload[LAUNCH],'Existing launcher differs. Nothing replaced.')
            info=json.dumps({k:manifest[k] for k in RUNTIME},sort_keys=True).encode()
            target=sha(info)
            folder=builds/target
            require(not folder.is_symlink(),'Refusing linked build directory')
            if not folder.exists():
                with tempfile.TemporaryDirectory(dir=builds,prefix='.staging-') as scratch:
                    stage=Path(scratch)/'build'
                    (stage/'content').mkdir(parents=True)
                    for k in RUNTIME:
                        atomic(stage/k,payload[k],0o755 if k=='flipwars' else 0o644)
                    atomic(stage/'checks.json',info)
                    verified(stage,target)
                    stage.rename(folder)
            verified(folder,target)
        if target!=old:
            atomic(selection,f'{target} {old}\n'.encode())
        if archive is not None and (not launcher.exists() or launcher.read_bytes()!=payload[LAUNCH]):
            atomic(launcher,payload[LAUNCH],0o755)
        print('Selected', (builds/target/'VERSION').read_text().strip(), target)
        print('Executable SHA256',sha((builds/target/'flipwars').read_bytes()))
        return target

if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('userdata',type=Path,help='The card root with roms/ports, usually /userdata')
    mode=cli.add_mutually_exclusive_group(required=True)
    mode.add_argument('--package',type=Path)
    mode.add_argument('--rollback',action='store_true')
    opts=cli.parse_args()
    install(opts.userdata,opts.package)
