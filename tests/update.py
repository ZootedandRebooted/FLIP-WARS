# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
from zipfile import ZipFile
from tempfile import TemporaryDirectory
import json,sys
import xml.etree.ElementTree as ET
sys.path.insert(0,str(Path(__file__).resolve().parent.parent/'tools'))
import install
with TemporaryDirectory() as scratch:
    root=Path(scratch).resolve()
    ports=root/'roms/ports'
    ports.mkdir(parents=True)
    slot=root/'saves/flip-wars/position.fw'
    slot.parent.mkdir(parents=True)
    slot.write_bytes(b'keep')
    other=ports/'unrelated.sh'
    other.write_bytes(b'leave')
    current=Path(sys.argv[1])
    previous=root/'stub.zip'
    with ZipFile(current) as z,ZipFile(previous,'w') as out:
        m={}
        for name in (*install.RUNTIME,install.LAUNCH):
            b=b'rollback-test' if name=='VERSION' else z.read(name)
            m[name]=install.sha(b)
            out.writestr(name,b)
        out.writestr('manifest.json',json.dumps(m))
    before=install.install(root,previous)
    launcher=ports/install.LAUNCH
    assert launcher.exists()
    other_entry=b'<game><path>./unrelated.sh</path><name>A &amp; B</name></game>'
    game_entry=b'<game><path>./FLIP WARS.sh</path><playcount>28</playcount><favorite>true</favorite></game>'
    original=b'<gameList>\n'+game_entry+b'\n'+other_entry+b'\n</gameList>'
    (ports/'gamelist.xml').write_bytes(original)
    recovery=root/'system/configs/emulationstation/recovery/ports/FLIP WARS.xml'
    recovery.parent.mkdir(parents=True)
    recovery.write_text(f'<gameList parentHash="{len(original)}"><game><path>./FLIP WARS.sh</path>'
                        '<playcount>32</playcount><gametime>5103</gametime><lastplayed>20261212T185939</lastplayed></game></gameList>')
    hyper=root/'themes/Hypermax-Plus-PixN'
    hyper.mkdir(parents=True)
    (hyper/'theme.xml').write_bytes(b'unchanged')
    own=root/'roms/flipwars'
    own.mkdir()
    (own/install.LAUNCH).write_bytes(b'custom')
    try: install.install(root,current)
    except ValueError: pass
    else: raise AssertionError('occupied launcher accepted')
    assert (own/install.LAUNCH).read_bytes()==b'custom' and launcher.is_file()
    (own/install.LAUNCH).unlink()
    now=install.install(root,current)
    assert before!=now and now==install.install(root,current)
    assert before==install.install(root) and now==install.install(root)
    assert not launcher.exists() and (own/install.LAUNCH).is_file()
    assert (ports/'gamelist.xml').read_bytes()==original.replace(game_entry,b' '*len(game_entry))
    assert (hyper/'theme.xml').read_bytes()==b'unchanged'
    backup=root/'system/flip-wars/menu-backups'
    assert (backup/('ports-'+install.sha(original)+'.xml.bak')).read_bytes()==original
    assert (hyper/'_inc/videos/flipwars.mp4').read_bytes()==(own/'videos/flipwars.mp4').read_bytes()
    assert (hyper/'flipwars/_inc/system.png').read_bytes()==(own/'images/flipwars-wheel.png').read_bytes()
    cfg=ET.parse(root/'system/configs/emulationstation'/install.CFG)
    assert cfg.findtext('system/path')=='/userdata/roms/flipwars'
    game=ET.parse(own/'gamelist.xml').find('game')
    assert game.findtext('playcount')=='32' and game.findtext('favorite')=='true'
    assert game.findtext('gametime')=='5103' and game.findtext('lastplayed')=='20261212T185939'
    for size in (0,len(original)):
        history=ET.fromstring(game_entry)
        install.recover_history(root,'ports',size,history)
        assert history.findtext('playcount')==('28' if size==0 else '32')
    print('PASS launcher recovery, stale record rejection and unrelated list compatibility')
    for key in ['path','image','thumbnail','marquee','fanart','video']:
        assert (own/game.findtext(key)).is_file()
    theme=ET.parse(own/'theme.xml').getroot()
    assert theme.get('defaultView')=='gamecarousel'
    assert theme.find("view[@name='gamecarousel']/gamecarousel") is not None
    for path in theme.iter('path'): assert (own/path.text).is_file()
    for name in ('system','gamecarousel','basic','video','detailed'):
        views=[v for v in theme.findall('view') if name in v.get('name').split(',')]
        movies=[m for v in views for m in v.findall("video[@extra='true']")]
        assert len(movies)==1 and movies[0].findtext('path')==game.findtext('video')
        assert movies[0].findtext('rotation','0')=='0'
        w,h=map(float,movies[0].findtext('size').split())
        x,y=map(float,movies[0].findtext('pos').split())
        assert abs((w*1024)/(h*768)-640/540)<.001
        assert 0<y-h/2<y+h/2<1 and 0<x-w/2<x+w/2<(.74 if name=='system' else 1)
        if name!='system':
            assert any(v.find("image[@name='fw-launch']") is not None for v in views)
    with ZipFile(current) as z:
        for name in install.PAGE_ART:
            assert (own/'images'/Path(name).name).read_bytes()==z.read(name)
    print('PASS wheel clearance, upright video, frame proportions and Play prompt')
    with TemporaryDirectory(dir=scratch) as blank:
        fresh=Path(blank)
        (fresh/'roms/ports').mkdir(parents=True)
        assert install.install(fresh,current)==now
        assert (fresh/'roms/flipwars'/install.LAUNCH).is_file() and not (fresh/'roms/ports'/install.LAUNCH).exists()
    print('PASS standalone system, metadata migration, artwork, video, clean install and launcher conflict')
    active=ports/'flip-wars/active'
    damaged=root/'bad.zip'
    with ZipFile(current) as z,ZipFile(damaged,'w') as out:
        for name in [*install.RUNTIME,install.LAUNCH,*install.MEDIA,'manifest.json']:
            out.writestr(name,b'broken' if name=='flipwars' else z.read(name))
    try: install.install(root,damaged)
    except ValueError: pass
    else: raise AssertionError('corrupt package passed')
    assert active.read_text().split()==[now,before]
    assert slot.read_bytes()==b'keep' and other.read_bytes()==b'leave'
    print('PASS first install, update twice, rollback, restore, damaged package, unrelated files and saves')
