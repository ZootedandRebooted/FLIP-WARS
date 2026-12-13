# Credits and asset guide

The Sound Factory NJ created the FLIP WARS concept and provided the reference for the street and the first producer design. The game is distributed under GPL-3.0-only for the original code and project content to the extent the project holds rights. See [LICENSE](LICENSE). Product names identify the inspirations for the machines. The game has no manufacturer sponsorship or affiliation.

## Visuals

OpenAI image generation was used to produce the pixel-art scenery, vehicle sheets, residents and character poses for this game. The street is adapted from the supplied urban concept. The foreground, camera, people, traffic, trains, lighting, crowds, battle timing and interface are composed by the game at runtime.

| Files in content | Role |
|---|---|
| street.png, traffic.png, turns.png, avenue.png, crowd.png | Crossroads backdrop, vehicle directions, rail cars, parked car and residents |
| inside.png, records.png, home.png | Bodega, studio, record store and apartment |
| floor.png, club.png, districts.png, venues1.png, block.png | Performance spaces, district plazas, outdoor court and porch |
| producer.png, alternate.png, bob.png, fade.png, perform.png, rider.png | Player bases, performance poses and riding |
| shop.png, cities.png, objects.png | The Sound Factory, club and shop facades, trees, street furniture and props |
| party.png, cast.png | Crowd, rivals and local producers |

The machine images are programmatic pixel drawings in `src/rigs.inc`. Their inspiration comes from the supplied views of the [MPC Sample](https://support.akaipro.com/en/support/solutions/articles/69000876967-mpc-sample-frequently-asked-questions), [SP-404MKII](https://static.roland.com/assets/media/pdf/SP-404MK2_v4_reference_eng02_W.pdf#page=11) and [EP-133 K.O. II](https://teenage.engineering/products/ep-133). Rear-view details were checked against photographs of the [Akai](https://images.musicstore.de/langtextbilder/1280/jacks_SYN0009482-000.jpg), [Roland](https://static.univers-sons.com/img/library/zoom/80/US/80014_6.jpg) and [Teenage Engineering](https://kraftmusic.com/cdn/shop/files/TE-EP133KOII_rear.jpg?v=1718205115&width=2695) panels. The source photographs, raw street reference, personal recordings and local custom appearance files are excluded.

## Launcher

The original sampler badge is drawn in `platform/flipwars-wheel.svg`. Its 544 × 272 PNG works on launchers with limited SVG support. The silent preview is rendered with the game engine using temporary characters and no save data. The optional `make preview` target regenerates it with SDL2, FFmpeg and libx264. The build checks the frame count with ffprobe before replacing the video.

The FLIP WARS launcher uses an original sunset street and a transparent producer illustration made with OpenAI image generation. The producer carries a silver sampler based on the supplied hardware reference. The game title, sampler badge, frame and Play prompt are original SVG artwork in `platform/`. The title and badge ship with PNG versions. The title scene and game preview use the game’s own assets.

The MPC Sample in the battle is plotted in code. Its case proportions and port layout reference [Akai’s MPC Sample user guide](https://cdn.inmusicbrands.com/akai/sample/MPC%20Sample%20-%20User%20Guide%20-%20v1.4.0%20%28RevA%29.pdf). Product names identify the equipment depicted. The release includes no product photography or manufacturer's manual.

## Music and dependencies

Last Train is a 16-bar original composition for the FLIP WARS title screen. The game includes its stereo 48 kHz PCM master at `content/title.wav`. The score, drum synthesis, keyboard patches, bass, lead, scratches and mix are in `tools/title_song.py`. To render the track again, run `python3 tools/title_song.py` with NumPy and SciPy installed. These packages are only needed to render the music on a computer.

Corner Store and Top Bill are original eight-bar stereo loops generated at startup by `src/score.inc`. Curbside, the battle phrases and the ambient sounds are synthesized from the project's scores and code. No commercial samples, ROMs, extracted game assets or Pocket Rocket files are included.

The handheld supplies SDL2 and SDL2_image under the zlib license, and glibc and libm under LGPL terms. The host renderer uses libpng under the libpng license. The package does not distribute those shared libraries. Zig, Python, GNU Make and the SDL development files are build tools. Knulli supplies its own graphics drivers and audio stack.


## Friend Rooms

The unmodified pure Python wheel for websockets 15.0.1 is bundled in content. The upstream BSD license is inside the wheel under websockets-15.0.1.dist-info/LICENSE. Its SHA-256 is f7a866fbc1e97b5c617ee4116daaa09b722101d4a3c170c787450ba409f9736f.
