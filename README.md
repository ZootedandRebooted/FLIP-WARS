# FLIP WARS

**The Sound Factory NJ** · TrimUI Brick Pro · 0.7.0-rc2 · GPL-3.0-only

Somebody cut the power at the block party. The next morning Glasshouse released a record made from the show. Nobody on the block got paid. Pick a sampler, find the eight producers who can prove it, and bring the master tape back to the porch for a live broadcast.

FLIP WARS is an offline, turn-based RPG for Knulli. The game runs natively on the handheld. It needs no account, extra music program or firmware change.

[Download the Brick Pro build](https://github.com/ZootedandRebooted/FLIP-WARS/releases/tag/v0.7.0-rc2) · [Install or update](#install-or-update) · [Controls](#controls) · [Create a data pack](docs/MODDING.md)

| Crossroads | First rival battle |
|---|---|
| ![The street at sunset](docs/title.png) | ![The MPC Sample and EP-133 face off](docs/mpc.png) |
| **Full Court** | **The Stoop** |
| ![The crowd on the basketball court](docs/court.png) | ![The championship on the porch](docs/porch.png) |

## First session

1. Choose **New Game**. Use the D-pad and A to enter your producer name. Press Start to accept. Choose your appearance, pick a rival look and name your rival.
2. Walk down to the apartment door and press A. Follow the lower sidewalk right to the east studio. Talk to Miss Vee. Browse the three machines and press A twice to choose.
3. Your rival chooses the type that beats yours. All three attack types are already in your first set. Choose **Tracks** and play the counter below. Watch the remaining plays and Hype meters.
4. After winning, leave the studio by the lower exit. Follow the avenue north under the train. Deliver the test pressing to June at the record counter.
5. Outside, open **Start → Bag → Dirt Bike**. Repeat to get off. Hold B while riding sideways for a wheelie. **Start → Map** opens the circuit. In each plaza walk north and press A. Take the center aisle through the crowd and challenge the resident, then the headliner.

| Your starter | Type | Rival | Try this move |
|---|---|---|---|
| MPC Sample | Fire | EP-133 K.O. II | Dust Cut |
| SP-404MKII | Earth | MPC Sample | High Tide |
| EP-133 K.O. II | Water | SP-404MKII | Hot Plate |

These affinities belong to the game. Fire beats Earth, Earth beats Water, and Water beats Fire. Each machine gives a bonus to tracks of its own type.

## Controls

| Brick Pro | Desktop | Action |
|---|---|---|
| D-pad | Arrows | Walk or move the cursor |
| Start | Escape | Accept a name or toggle the RPG menu |
| A | C | Talk, enter, select, confirm or advance dialogue |
| B | Z | Back out, hold to run or lift the bike's front wheel |
| X | S | Quick save while exploring or audition a track in Tracks |
| Y | L | Quick load while exploring or use an equipped field track in Tracks |

**Start → Tracks** holds your collection. A plays or stops Curbside on the first row. On another track A assigns it to one of four slots. Declined tracks remain in the collection. Some field effects require medallions. **Start → Bag → Missions** gives leads for side jobs. Buy samples at the bodega and use them at the apartment machine to sell beats. Trade rare vinyl at the bodega for a hidden recording.

**Start → Producer** shows your level, reputation and equipment. A opens the wardrobe. Visit the right side of Rail Yard to buy a second machine or switch among machines you own. Machine upgrades and learned tracks follow you. Lantern Row has a barber on the left and Thread House on the right. After eight medallions, return to The Stoop for four championship sets. Save after the broadcast for rematches and a secret encounter.

**Start → Save** writes one career slot with your room, position, outfit, gear and progress. Save before closing the game. New Game replaces the old story only when you save. Continue can also load a previous street-only position if there is no career. The old position file stays separate. **Quit Game** asks before returning to Ports. Title settings include battle speed. Settings apply to the current session.


## Install or update

The handheld build runs on a Knulli TrimUI Brick Pro. Exit FLIP WARS before updating. Unzip the trusted package on a Mac or Linux machine with Python 3.10+ and keep the original ZIP. From its extracted folder, supply the path to the card's mounted userdata volume and the original ZIP. The volume must already contain `roms/ports`.

```sh
python3 install.py /path/to/userdata --package /path/to/FLIP-WARS-0.7.0-rc2.zip
```

The same command on the handheld uses `/userdata` as the destination. Refresh the games list if the entry has not appeared, then open **Ports → FLIP WARS**. The installer preserves earlier versions and switches the active build after verifying file hashes. To return to the previous installed version, run the following on the same mounted volume.

```sh
python3 install.py /path/to/userdata --rollback
```

A rollback requires two installed builds. The active and previous identifiers swap, so a second rollback restores the newer build. The package contains source under `source/`. Local hashes check integrity. This release candidate has no remote update feed or signing key.

| On-card location relative to userdata | Purpose |
|---|---|
| `roms/ports/FLIP WARS.sh` | Knulli launcher |
| `roms/ports/flip-wars/` | Versioned code, assets and active build selector |
| `system/configs/flip-wars/brick.cfg` | User-owned button mapping and volume |
| `saves/flip-wars/story.fw` | Current story and gear |
| `saves/flip-wars/position.fw` | Older street save |
| `system/flip-wars/` | Log files, test requests and isolated QA slot |

## Build from source

Use GNU Make, a C11 compiler, Python 3.10+, SDL2 with sdl2-config, and libpng for the host. Run these commands in the directory containing the Makefile. On macOS the host build can use Homebrew sdl2-compat and libpng. Adjust `PNG_PREFIX` if their installation prefixes differ.

```sh
make test
./build/flipwars-host
```

Cross-compile using Zig 0.14.1 and the AArch64 Linux SDL2 headers and dynamic link library. The test build used the Debian arm64 development package for SDL 2.32.4. Put its `usr/include/SDL2` and `usr/include/aarch64-linux-gnu/SDL2` headers together under `$SDK/SDL2`. Place the matching ARM64 `libSDL2.so` at `$SDK/libSDL2.so`. This is only a build input. The executable links to the handheld's SDL2 and loads its SDL2_image library. No prior music app is needed.

```sh
make brick SDK=/absolute/path/to/sdk ZIG=/absolute/path/to/zig
make package SDK=/absolute/path/to/sdk ZIG=/absolute/path/to/zig
```

The executable is `build/flipwars`. The ZIP is written to `build/` after host tests, followed by an installation regression test. The host emulator uses a dummy display and audio sink during automated checks. Hardware validation is separate.

See [testing](docs/TESTING.md), [development log](docs/DEVELOPMENT.md), [content formats](docs/MODDING.md), [attribution](ASSETS.md) and [contributing](CONTRIBUTING.md).
