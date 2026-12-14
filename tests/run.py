# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import os, re, selectors, subprocess, sys, tempfile
build=Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory(dir=build) as scratch:
    root=Path(scratch)
    subprocess.run([build/'world-test',root],check=True)
    previous=(root/'position.fw').read_bytes()
    for mode in ['--verify','--reload']:
        r=subprocess.run([build/'flipwars-host','--data',root,mode],
                         env={**os.environ,"SDL_VIDEODRIVER":"dummy","SDL_AUDIODRIVER":"dummy"},
                         stdout=subprocess.PIPE,text=True,timeout=60)
        print(r.stdout,end='',flush=True)
        r.check_returncode()
        if mode=='--verify':
            assert 'PASS separate Story Mode and Multiplayer' in r.stdout
            assert 'PASS Story Mode defaults to Start New Game' in r.stdout
            assert 'PASS Last Train on title and automatic Corner Store at home' in r.stdout
            assert 'PASS automatic Top Bill' in r.stdout
            assert 'PASS Start menu save and load only' in r.stdout
            assert 'PASS apartment approach' in r.stdout
            assert re.search(r'music story_nonzero=[1-9]\d* battle_nonzero=[1-9]\d*',r.stdout)
            assert re.search(r'title_frames=1920000 title_nonzero=[1-9]\d*',r.stdout)
            assert 'PASS wardrobe / 4 playable looks' in r.stdout
            assert 'PASS polished wardrobe' in r.stdout
            for view in range(4):
                frames=[(root/'qa'/f'polish-fit-{variant}-{view}.bmp').read_bytes() for variant in (1,2,3)]
                assert len(set(frames))==3
            assert 'PASS online saved look, both seats, all six plaza positions' in r.stdout
            assert 'PASS eight leader badges' in r.stdout
            assert 'PASS home studio, loop edit' in r.stdout
            assert 'PASS marked Crossroads exits on foot and bike' in r.stdout
            assert (root/'qa/crossroads-signs.bmp').is_file()
            assert 'PASS 8 town loops' in r.stdout
            assert 'PASS town paths from west entrance' in r.stdout
            assert all((root/'qa'/(n+'.bmp')).is_file() for n in ['harbor','arcade','prism-hill','crown-ave','grand-ave'])
            assert 'PASS B-side sets' in r.stdout
            assert 'PASS eight Lost Lines' in r.stdout
            assert all((root/'qa'/(n+'.bmp')).is_file() for n in ['home-studio','sharing','battle-practice','beat-maker','mix-desk','compare','town-map','album'])
            assert 'PASS talk, decline, talk, loss, reload during fade' in r.stdout
            assert 'PASS four wheelies and release' in r.stdout
            assert 'PASS bulk buy and sell' in r.stdout
            assert 'PASS clothing purchase' in r.stdout
            assert 'PASS shop crew' in r.stdout
            assert 'PASS room scale / 36 walking frames' in r.stdout
            assert 'PASS room furniture' in r.stdout
            assert 'automated=PASS' in r.stdout
            assert 'scripted_stick_mask=15' in r.stdout
            assert 'PASS scripted left stick through walking' in r.stdout
            assert re.search(r"collision_count=[1-9]\d* blocked_y=\d+",r.stdout)
            assert all((root/'qa'/(n+'.bmp')).is_file() for n in ['street','pan','turn','walk','exchange','menu','tracks','studio','bodega','night','options','title','story-mode','multiplayer','title-saved','opening','opening-saved','name','new-menu','style','home','outside','mentor','escort','shop','call','desk','desk-ep','mpc','ep','records','studio-vee','june','needle-drop','clerk','aisle-fit','desk-fit','counter-fit','resident-fit','stage-fit','low-line-fit','second-spin-fit','afterimage-fit','wave-deck-fit','kiln-fit','grand-arc-fit','bodega-menu','threads','barber','home-rig','riding','bike-bag','challenge','battle','rear-mpc','track-choice','action','report','knockout','victory','battle-gear','clothes','fitted-front','fitted-back','fitted-stage','fitted-bike','badges','badge-info','blue-cap','badges-empty','badge-royal','badge-velvet','route','bank','rail-yard','lantern','park','quay','east','neon','circuit','crowd','court','porch','champion','wheelie-up','wheelie-down','wheelie-left','wheelie-right','offer','loss','counter','record-flip'])
            pos=re.search(r'save=1 (x=\d+ y=\d+)',r.stdout).group(1)
            assert 'scripted_hat_mask=15 scripted_actions=432' in r.stdout
            assert (root/'qa/street.bmp').read_bytes()!=(root/'qa/pan.bmp').read_bytes()
        else:
            assert 'loaded=1 '+pos in r.stdout
        assert (root/'position.fw').read_bytes()==previous
    # Exercise the normal executable with both an empty slot and a saved game.
    # Neither a legacy auto-start marker nor a saved position should bypass the title.
    for saved in [0,1]:
        player=root/('user'+str(saved))
        player.mkdir()
        if saved:
            for name in ('position.fw','story.fw'):
                (player/name).write_bytes((root/'qa'/name).read_bytes())
            (player/'new-game.once').touch()
        original={p.name:p.read_bytes() for p in player.glob('*.fw')}
        with subprocess.Popen([build/'flipwars-host','--data',player],
                              env={**os.environ,'SDL_VIDEODRIVER':'dummy','SDL_AUDIODRIVER':'dummy'},
                              stdout=subprocess.PIPE,bufsize=0) as proc, selectors.DefaultSelector() as sel:
            sel.register(proc.stdout,selectors.EVENT_READ)
            output=b''
            try:
                while b'startup screen=' not in output:
                    assert sel.select(timeout=10),'Timeout waiting for title'
                    data=os.read(proc.stdout.fileno(),8192)
                    assert data,output
                    output+=data
                assert f'startup screen=title selected=story_mode saved_story={saved}'.encode() in output,output
            finally:
                proc.terminate()
                try: proc.wait(timeout=5)
                except subprocess.TimeoutExpired: proc.kill()
        assert original=={p.name:p.read_bytes() for p in player.glob('*.fw')}
    print("PASS normal boot with empty and existing slots, including obsolete launch marker")
    print("PASS replay, captures, synthetic audio callback, second process reload and slot isolation")
