# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
from zipfile import ZipFile
from tempfile import TemporaryDirectory
import json,sys
sys.path.insert(0,str(Path(__file__).resolve().parent.parent/'tools'))
import install
with TemporaryDirectory() as scratch:
    root=Path(scratch)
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
    now=install.install(root,current)
    assert before!=now and now==install.install(root,current)
    assert before==install.install(root) and now==install.install(root)
    active=ports/'flip-wars/active'
    damaged=root/'bad.zip'
    with ZipFile(current) as z,ZipFile(damaged,'w') as out:
        for name in [*install.RUNTIME,install.LAUNCH,'manifest.json']:
            out.writestr(name,b'broken' if name=='flipwars' else z.read(name))
    try: install.install(root,damaged)
    except ValueError: pass
    else: raise AssertionError('corrupt package passed')
    assert active.read_text().split()==[now,before]
    assert slot.read_bytes()==b'keep' and other.read_bytes()==b'leave'
    print('PASS first install, update twice, rollback, restore, damaged package, unrelated files and saves')
