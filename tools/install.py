# SPDX-License-Identifier: GPL-3.0-only
"""Install an offline build on a mounted userdata volume, or switch to the previous build."""
import argparse, hashlib, json, os, re, tempfile
from pathlib import Path
from zipfile import ZipFile
from contextlib import contextmanager
import fcntl
import xml.etree.ElementTree as ET

DISTRICT=('flipwars','content/brick.cfg','content/street.map','content/traffic.png','content/crowd.png','content/avenue.png','content/inside.png','content/people.tbl','content/producer.png','content/street.png','content/FlipWarz.png','content/check.beat','LICENSE','VERSION')
CAMPAIGN=tuple(path for path in DISTRICT if path!='content/FlipWarz.png')+('content/alternate.png','content/home.png','content/records.png','content/machines.tbl','content/opening.tbl','content/club.png','content/perform.png','content/party.png','content/tracks.tbl','content/types.tbl','content/phrases.tbl','content/cast.png','content/fade.png','content/bob.png','content/rider.png','content/shops.tbl','content/items.tbl','content/missions.tbl','content/equipment.tbl','content/districts.png','content/venues1.png','content/block.png','content/floor.png','content/tour.tbl','content/finals.tbl')
TRAFFIC=CAMPAIGN+('content/turns.png',)
CITY=TRAFFIC+('content/shop.png','content/cities.png','content/objects.png')
SOLO=CITY+('content/title.wav',)
RUNTIME=SOLO+('content/online.py','content/websockets-15.0.1-py3-none-any.whl','content/relay.txt')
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
    require(set(manifest) in (set(base_files),set(DISTRICT),set(CAMPAIGN),set(TRAFFIC),set(CITY),set(SOLO),set(RUNTIME)),'Unexpected file set')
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

CFG='es_systems_flipwars.cfg'
WHEEL='source/platform/flipwars-wheel.png'
VIDEO='source/platform/flipwars-preview.mp4'
THEME='source/platform/flipwars-theme.xml'
OLD_MEDIA=(WHEEL,VIDEO,THEME,'source/platform/'+CFG,'source/docs/title.png')
PAGE_ART=tuple('source/platform/flipwars-'+part for part in
               ('city.png','title.png','ace.png','frame.svg','play.svg'))
MEDIA=OLD_MEDIA+PAGE_ART

def recover_history(root,system,size,game):
    # Knulli can defer play statistics until a later write of gamelist.xml.
    record=root/'system/configs/emulationstation/recovery'/system/'FLIP WARS.xml'
    if record.resolve()!=record or not record.is_file(): return
    try:
        recovery=ET.fromstring(record.read_bytes())
    except ET.ParseError:
        return
    entry=recovery.find('game')
    if recovery.get('parentHash')!=str(size) or entry is None: return
    if entry.findtext('path') not in ('./'+LAUNCH,LAUNCH,'/userdata/roms/'+system+'/'+LAUNCH): return
    for key in ('playcount','gametime','lastplayed'):
        value=entry.findtext(key,'')
        previous=game.findtext(key,'')
        if key=='lastplayed':
            if not re.fullmatch(r'[0-9]{8}T[0-9]{6}',value) or value<=previous: continue
        elif not value.isdigit() or (previous.isdigit() and int(value)<=int(previous)):
            continue
        node=game.find(key)
        if node is None: node=ET.SubElement(game,key)
        node.text=value

def menu_files(root,ports,payload):
    """Preflight only. The existing Ports library may include other developers' games."""
    own=root/'roms/flipwars'
    config=root/'system/configs/emulationstation'/CFG
    files={
        own/'images/flipwars-wheel.png': payload[WHEEL],
        own/'images/title.png': payload['source/docs/title.png'],
        own/'images/crossroads.png': payload['content/street.png'],
        own/'videos/flipwars.mp4': payload[VIDEO],
        own/LAUNCH: payload[LAUNCH],
        config: payload['source/platform/'+CFG]
    }
    for asset in PAGE_ART:
        if asset in payload: files[own/'images'/Path(asset).name]=payload[asset]
    files[own/'theme.xml']=payload[THEME]
    for item in ET.fromstring(payload[THEME]).iter('path'):
        require(item.text and own/item.text in files,'Unknown FLIP WARS theme asset: '+str(item.text))
    # Hypermax looks up system media by slug, even in alternate menu layouts.
    hyper=root/'themes/Hypermax-Plus-PixN'
    if hyper.is_dir():
        files[hyper/'flipwars/_inc/system.png']=payload[WHEEL]
        files[hyper/'_inc/videos/flipwars.mp4']=payload[VIDEO]
    index=own/'gamelist.xml'
    old_index=ports/'gamelist.xml'
    for path in [*files,index,old_index]:
        require(path.resolve()==path and not path.is_symlink(),'Linked launcher path: '+str(path))
        require(not path.exists() or path.is_file(),'Invalid launcher path: '+str(path))
    if config.exists():
        require(config.read_bytes()==files[config],'Another FLIP WARS system is configured')
    if own.exists():
        require(own.is_dir() and all(f.name==LAUNCH for f in own.glob('*.sh')),'Occupied system directory')
        if not config.exists():
            require(all(p.is_dir() or (p in files and p.read_bytes()==files[p]) or p==index
                        for p in own.rglob('*')),'Unrecognized FLIP WARS files')
    if not config.exists():
        for f in files:
            require(not f.exists() or f.read_bytes()==files[f],'Occupied launcher file: '+str(f))
    legacy=ports/LAUNCH
    # Preserve all unrelated bytes, including formatting, in the shared list.
    old_bytes=old_index.read_bytes() if legacy.is_file() and old_index.exists() else b''
    cut=None
    if old_bytes:
        ET.fromstring(old_bytes)
        for match in re.finditer(rb'<game(?:\s[^>]*)?>.*?</game>',old_bytes,re.S):
            entry=ET.fromstring(match.group())
            if entry.findtext('path') in ('./'+LAUNCH,LAUNCH,'/userdata/roms/ports/'+LAUNCH):
                require(cut is None,'Duplicate FLIP WARS entries in Ports')
                cut=match
    if index.exists():
        tree=ET.fromstring(index.read_bytes())
        game=tree.find('game')
        require(tree.tag=='gameList' and len(tree.findall('game'))==1 and
                game.findtext('path') in ('./'+LAUNCH,LAUNCH,'/userdata/roms/flipwars/'+LAUNCH),
                'Existing FLIP WARS list differs')
        recover_history(root,'flipwars',index.stat().st_size,game)
    else:
        tree=ET.Element('gameList')
        game=ET.SubElement(tree,'game')
        if cut:
            source=ET.fromstring(cut.group())
            for key in ('playcount','lastplayed','gametime','favorite','rating'):
                if source.find(key) is not None: game.append(source.find(key))
        if legacy.is_file(): recover_history(root,'ports',len(old_bytes),game)
    for key,value in {
        'path':'./'+LAUNCH,'name':'FLIP WARS','developer':'The Sound Factory NJ',
        'players':'1','genre':'Role playing','desc':'Choose a sampler, ride across eight cities and battle for the airwaves.',
        'image':'./images/title.png','thumbnail':'./images/flipwars-wheel.png',
        'marquee':'./images/flipwars-wheel.png','fanart':'./images/crossroads.png',
        'video':'./videos/flipwars.mp4'
    }.items():
        node=game.find(key)
        if node is None: node=ET.SubElement(game,key)
        node.text=value
    ET.indent(tree)
    files[index]=ET.tostring(tree,encoding='utf-8',xml_declaration=True)+b'\n'
    return files,old_bytes,cut

def publish_menu(base,plan):
    files,old_bytes,cut=plan
    legacy=base.parent/LAUNCH
    for f,data in files.items():
        f.parent.mkdir(parents=True,exist_ok=True)
        if not f.exists() or f.read_bytes()!=data:
            atomic(f,data,0o755 if f.name==LAUNCH else 0o644)
    if legacy.exists():
        # Backups live outside the ROM directories, with no launchable extension.
        backup=base.parents[2]/'system/flip-wars/menu-backups'
        require(backup.resolve()==backup,'Linked backup directory')
        backup.mkdir(parents=True,exist_ok=True)
        if cut:
            old_index=legacy.parent/'gamelist.xml'
            require(old_index.read_bytes()==old_bytes,'Ports changed during installation. Exit EmulationStation and retry.')
            # Recovery records for unrelated games use the shared file size as a key.
            blank=re.sub(rb'[^\r\n]',b' ',cut.group())
            revised=old_bytes[:cut.start()]+blank+old_bytes[cut.end():]
            ET.fromstring(revised)
            atomic(backup/('ports-'+sha(old_bytes)+'.xml.bak'),old_bytes)
            atomic(old_index,revised)
        legacy.replace(backup/('launcher-'+sha(legacy.read_bytes())+'.bak'))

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
                media=OLD_MEDIA if any(m in manifest for m in OLD_MEDIA) else ()
                if any(m in manifest for m in PAGE_ART): media=MEDIA
                for name in (*RUNTIME,LAUNCH,*media):
                    require(name in manifest and name in z.namelist(),'Incomplete package: '+name)
                    require(z.getinfo(name).file_size<16*1024*1024,'Unexpected size')
                    payload[name]=z.read(name)
                    require(sha(payload[name])==manifest[name],'Package checksum mismatch: '+name)
            plan=menu_files(root,ports,payload) if media else None
            own=root/'roms/flipwars'/LAUNCH
            if own.exists():
                require(own.resolve()==own and own.read_bytes()==payload[LAUNCH],'Custom system launcher differs')
                require(plan is not None,'Use --rollback to restore an older game')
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
            if plan: publish_menu(base,plan)
        if target!=old:
            atomic(selection,f'{target} {old}\n'.encode())
        if archive is not None and not plan and (not launcher.exists() or launcher.read_bytes()!=payload[LAUNCH]):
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
