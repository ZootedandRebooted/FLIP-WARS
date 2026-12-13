# Content formats

Edit source assets and rebuild a versioned package. Installed versions are immutable. Edit system/configs/flip-wars/brick.cfg separately to remap buttons on an existing installation.

* **street.map** uses 105 ASCII columns by 59 rows of 16-pixel tiles. A dot is walkable, a hash is solid, and a single @ marks the player's feet. Keep the border closed. The collision code samples the footprint at each pixel of motion. The map checksum prevents an old save from landing in a new obstruction. The authored shapes in tools/street.py can regenerate the text grid. Running it replaces manual edits to that grid.
* **street.png** is a 1671 × 941 clean street plate. A 1216 × 912 viewport follows the player within the artwork and renders with nearest-neighbor sampling at 1024 × 768. Do not bake people or traffic into a replacement.
* **producer.png** is a transparent 1254 × 1254 sheet. Rows are back, right and front. Columns are idle and two walk poses. Left uses a mirror of the right profile. For interiors, src/indoor.inc measures the visible pixels in each pose once at load time. Keep each pose in its own cell and keep the margin transparent. The three walking columns end at 460, 780 and 1254 pixels. The rows are 418 pixels high. The street camera still uses the rectangles in src/art.c.
* **brick.cfg** must keep the ordered fields sound, dash, save, load, exit and volume. The legacy save field is ignored. The load field maps to Y. They no longer save or load on the street. The five unique raw SDL joystick indices are 0 through 31. Volume is a game-only integer from 0 through 100. The D-pad uses hat 0. Left-stick X and Y use raw SDL axes 0 and 1 on the Brick Pro. The center and diagonal thresholds live in src/pad.h.
* **check.beat** holds the BPM (65–150), then 32 bass/kick and 32 key note values on sixteenth-note positions. Use 0 for rest or a MIDI note number from 1 through 96. Timbres use oscillators and seeded noise. The current menu labels this loop Curbside at 92 BPM. Update the display text in src/art.c when changing the score.
* **people.tbl** holds one schedule per line. Each of the 1–27 rows contains nine integers in this order — sprite index, starting x and y, ending x and y, round trip in ticks, first hour, end hour and animation offset. Coordinates are feet on the street plate. A zero period keeps the actor in place. Use a period of at least 2 for a walking route. Hours use a 24-hour clock with an exclusive end. The clock starts at 18 and advances one hour every 600 simulation ticks. The final actor slot is reserved for the signal-controlled pedestrian.
* **traffic.png**, **avenue.png** and **crowd.png** are 1254 × 1254 sheets with transparency. See src/art.c for individual crop rectangles. Residents 0 and 4 each have four walk frames. Indices 8 through 15 are individual poses. The vehicle paths and spawn times are in src/district.c.
* **inside.png** has two 1024 × 768 rooms stacked vertically, bodega above studio. The doorways and the studio console interaction zone are defined in src/district.c.
* The original config names stay compatible with dev5. The sound field maps A for interaction or confirmation, dash maps B, and exit maps Start.

No plug-ins, scripts or expansion packs execute from saved games.

## Campaign tables

Use ASCII text, one record per line. The pipe character separates fields. Most numerical groups use spaces. IDs are zero-based row positions. Keep existing IDs stable so careers can still find their gear. The active set has four tracks. Check line lengths on the handheld.

| Table | Fields in order |
|---|---|
| machines.tbl | Name, displayed type, short description, counter machine ID, six numbers for style / presence / creativity / composure / tempo / type ID, exchange price |
| types.tbl | Type name, then one multiplier per defending type in tenths. Row = attacking type. 20 doubles damage, 5 halves it, 0 is immunity. |
| tracks.tbl | Name, then type, power, accuracy, uses, critical chance, category, effect, effect chance, required level, animation, phrase ID, priority and field ability |
| phrases.tbl | BPM from 65 through 150, root note, eight semitone offsets. Use a unique tempo and root pair per track. |
| opening.tbl | Speaker, dialogue. Keep all 62 rows in order. See src/act.c, src/route.inc and src/venue.inc. The first 13 rows handle setup and ending. Residents, rivals, finalists and mentor calls follow, then local conversations and quests. |
| items.tbl | Item, price, description. Effects use fixed IDs. |
| shops.tbl | Counter name, four item IDs. Keep the order bodega, record store, clothing counter. |
| equipment.tbl | Tier name, cost. Keep six rows including stock. |
| missions.tbl | Name, task, reward. Keep the three job IDs. |
| tour.tbl | Area, venue, champion, genre, medallion, resident, five numbers for district / level / machine / track / prize, story line |
| finals.tbl | Name, portrait index, machine, level. Keep four rows. |

The first three machine IDs are the starters. The exchange reads up to 16 machines. Art cycles through the three hardware designs unless you add a drawing. Types support up to eight rows. Use attack category 0 for style, 1 for creativity and 2 for support. Effects 0 through 7 mean plain, recover, boost, slow, echo, stun, charge and drain. Field effect 0 disables outdoor use. Values 1 through 7 mean lighting, home travel, cache, street travel, cache, studio travel and cache. Each requires one fewer medallion than its ID. Use the corresponding track slot as the phrase ID for regression compatibility.

Track IDs 0–3 are starters, 4–9 unlock with levels, 10–17 belong to the venues, 18 and 19 are special encounters. Up to 32 tracks can be defined. Assign additional tracks to rewards if players should earn them. Venue IDs 0–7 are the eight medallions and 8 is the championship. Extending the number of venues or adding a new effect requires C changes.

The 1448 × 1086 cities.png sheet uses four columns and three rows. The 1247 × 1261 objects.png sheet uses four columns and four rows. The indigo background is keyed at load. The 1448 × 1086 shop.png backs the first meeting. Edit src/route.inc and src/city.inc together when relocating objects.

Player sheets use the dimensions checked by `game_art`. A pair of optional 1254 × 1254 PNGs called `owner.png` and `owner-perform.png` in the local save directory adds a fifth local look to the Hair selector. Match the walking and performance templates. Keep personal files out of shared builds. The bike uses a shared sheet. The four turn columns in `turns.png` follow the paths in `src/traffic.inc`. The renderer samples one of four orientations per model.

## Data packs

Place only the replacements in one folder, without a nested content folder. Names must match an existing campaign table, sprite sheet, map or score. Run the following from a clean source tree.

```sh
python3 -B tools/expand.py ../my-pack ../my-build
cd ../my-build
make test
make package SDK=/absolute/path/to/sdk ZIG=/absolute/path/to/zig
```

The helper refuses links, executable names, mismatched image sizes and existing destinations. It creates a separate build tree for the tests. It does not check every artwork crop or guarantee a balanced campaign. Use trusted content and test the affected saves, locations and encounters. The directory names and build identifiers keep the installer independent of the original build.
