# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import os, re, subprocess, sys, tempfile
build=Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory(dir=build) as scratch:
    root=Path(scratch)
    subprocess.run([build/'world-test',root],check=True)
    previous=(root/'position.fw').read_bytes()
    for mode in ['--verify','--reload']:
        r=subprocess.run([build/'flipwars-host','--data',root,mode],
                         env={**os.environ,"SDL_VIDEODRIVER":"dummy","SDL_AUDIODRIVER":"dummy"},
                         stdout=subprocess.PIPE,text=True,timeout=35)
        print(r.stdout,end='',flush=True)
        r.check_returncode()
        if mode=='--verify':
            assert 'PASS shop crew' in r.stdout
            assert 'PASS room scale / 36 walking frames' in r.stdout
            assert 'PASS room furniture' in r.stdout
            assert 'automated=PASS' in r.stdout
            assert 'scripted_stick_mask=15' in r.stdout
            assert 'PASS scripted left stick through walking' in r.stdout
            assert re.search(r"collision_count=[1-9]\d* blocked_y=\d+",r.stdout)
            assert all((root/'qa'/(n+'.bmp')).is_file() for n in ['street','pan','turn','walk','exchange','menu','tracks','studio','bodega','night','options','title','name','new-menu','style','home','outside','mentor','escort','shop','call','desk','desk-ep','mpc','ep','records','studio-vee','june','needle-drop','clerk','aisle-fit','desk-fit','counter-fit','resident-fit','stage-fit','low-line-fit','second-spin-fit','afterimage-fit','wave-deck-fit','kiln-fit','grand-arc-fit','bodega-menu','threads','barber','home-rig','riding','bike-bag','challenge','battle','track-choice','action','report','knockout','victory','battle-gear','clothes','route','bank','rail-yard','lantern','park','quay','east','neon','circuit','crowd','court','porch','champion'])
            pos=re.search(r'save=1 (x=\d+ y=\d+)',r.stdout).group(1)
            assert 'scripted_hat_mask=15 scripted_actions=496' in r.stdout
            assert (root/'qa/street.bmp').read_bytes()!=(root/'qa/pan.bmp').read_bytes()
        else:
            assert 'loaded=1 '+pos in r.stdout
        assert (root/'position.fw').read_bytes()==previous
    print("PASS replay, captures, synthetic audio callback, second process reload and slot isolation")
