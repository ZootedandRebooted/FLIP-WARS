# Development log · 12 December 2026

## Target confirmed live

The existing device reported board trimui-brick-pro, Knulli build date 20261016, Batocera.linux 42, Buildroot 2024.11, Linux 4.9.191 on AArch64 and glibc 2.40. The stock display mode is 1024 × 768 at 60 Hz. The working music environment was inspected read-only. It uses Python 3.12.8, pygame 2.5.2, SDL 2.32.8, SDL2_image, SDL2_mixer, SDL2_ttf, EGL and GLESv2. FLIP WARS is native C using the system SDL2 mali driver, OpenGL ES 2 renderer and SDL2_image. The tested audio path is SDL ALSA into PipeWire 1.4.6 and the SUNXI-CODEC, signed 16-bit stereo at 48 kHz. The program requests 512 audio frames per callback.

The integrated controller is reported as TRIMUI Brick Pro Controller, 045e:028e, four axes, one hat and 18 buttons. It exposes evdev event3 and js0 on this boot. The Knulli device entry reports A 6, B 5, X 7, Y 8, Start 14. The game opens SDL joystick devices without depending on fixed event node numbers.

## Work and evidence

* A separate Git repository, native executable, tile collision system, camera, synthesizer, per-game configuration, save slot and version selector were created. No firmware changes were made. The SHA-256 checks of the Pocket Rocket port directory contents, BrickLab launcher, board marker and Knulli configuration matched before and after the initial tests.
* The first test stopped because this Knulli SDL build omits virtual joysticks. The final replay uses application-local SDL events and a shared decoder. It cannot stand in for fingers on the buttons.
* The initial rooftop fixture was retired at the developer's request. The active build and its rollback both use the supplied street. The checked-in player and environmental art are separate. The current street is intentionally empty of the live residents, vehicles and train due in Phase 2.
* Version 0.1.0-dev4 installed on the device. Its separate audio monitor captured about 3.75 seconds from the game stream, with a peak of −9.8 dBFS. No microphone or volume setting was used. This confirms digital playback. The initial simultaneous menu and game test measured 30.20 FPS. During a separate test with a temporary menu pause, the frontend process ID changed. The frontend was running again when checked. Subsequent runs used the normal menu launcher.
* Version 0.1.0-dev5 installed with dev4 retained. Host tests and offline update, restore and corruption tests passed. The Knulli menu indexed FLIP WARS and launched the actual port. The 675-frame foreground run took 11.249 seconds, averaging 60.01 FPS. The last 600 frames averaged 60.07 FPS. A separate diagnostic run including two synchronous 1024 × 768 readbacks and save I/O averaged 47.94 FPS. That run reported 356,799 nonzero PCM frames. No frame-rate guarantee is made for capture mode.
* The automated street run started at (776, 840), hit a blocking edge at y=582, panned 179 by 29 artwork pixels and saved (1172, 682). It then moved to (968, 794), restored the save and exited. A separate launch reloaded (1172, 682) facing down. The normal slot started independently at the crosswalk.
* The QA and benchmark sessions polled the physical controller while the scripted state exercised all directions and actions. Their physical input masks remained zero. Hardware sign-off is pending a complete physical control pass and audible speaker confirmation. No Phase 2 gameplay, public upload or release was performed.
* A fresh normal launch through Ports reached 3,600 frames. The live log reported 60.02 FPS after warm-up with the player stationary. Independent read-only Linux js0 initialization returned 13 button and six axis events, including hat axes. This kernel interface uses different indexing from SDL's 18 buttons, four axes and hat. The game uses the SDL indices. No button press was observed in that minute.

## Phase 1 passed on the installed dev5 street build

The player subsequently used the controller during the normal session. The full exit log supersedes the initial no-input snapshot. All directions and all five actions registered with zero scripted input. The developer reported audible playback, and the separate current-version stream and persistence tests passed. See [the dated acceptance record](PHASE-1.md). The original dev5 package is retained unchanged.

## Phase 2 in progress · 0.2.0-dev1

The first Crossroads build keeps the approved street composition and the original map checksum. Twenty-one scheduled residents and an extra crossing pedestrian use separate sprites. Vehicles spawn, yield, turn or leave along authored routes. The street has rider groups, wheelies, traffic signals, a train, rain and a day cycle. Positional sound mixes traffic, a passing train, crowd noise and bass from the recording studio. The bodega and the studio have walkable interiors.

The requested control change replaces the help card with an eight-entry RPG menu. Start opens the menu. A interacts or confirms. B cancels or runs. The original beat is available through Tracks or the studio console. X and Y retain their immediate save and load behavior. A long Start press now opens Quit Game with No selected, preventing accidental exits. See the [controls and installation guide](../README.md).

### Checks on 12 December 2026

* The host tests exercised all menu rows, cancellation, both audio and weather options, studio playback selection, the two-room return trip, scheduled actors, two day cycles, stereo levels, collisions and dynamic traffic. A separate test used only movement inputs from the normal spawn, reached a conversation, the bodega and the studio without any blocked steps. The original world test still stops at y=582. The new replay encounters a vehicle earlier at y=692.
* The local installer test upgraded the actual dev5 archive in a temporary volume, rolled back to dev5, then restored dev1 and compared the saved bytes. A host process loaded an earlier dev5 position at (891,906). A deliberately damaged archive failed validation without changing the selected version.
* The Brick Pro offers only the mali video driver. An attempted isolated SDL dummy video check stopped at initialization. After the developer authorized a restart, the prior session closed cleanly. The measured runs below used the normal Ports launcher and the real OpenGL ES 2 display.
* The automated menu replay passed on the handheld. It pressed Start, selected Tracks, played Curbside, backed out, returned to the street, walked, ran, saved, moved, restored and confirmed the long-press quit prompt. It logged scripted masks 15 and 496. The timed 416-frame diagnostic, including four synchronous readbacks and save I/O, averaged 55.31 FPS. Four more readbacks covered both interiors, rainy night and Options after timing stopped.
* The QA save at (1109,778) loaded correctly in another process. The normal slot retained its exact checksum through installation, testing and the normal restart. The normal launch restored the developer's last save at (827,794), facing right. The first 3,600 frames of live play registered physical masks 15 and 496, including Start followed by navigation, A and B at a stationary position. Two manual saves and three loads succeeded. The final first-minute reading after warm-up was 59.64 FPS.
* The 675-frame benchmark averaged 59.95 FPS at 1024 × 768 with the sound stream active and no render captures. The final 600 frames averaged 60.18 FPS. An isolated PipeWire monitor captured 5.120 seconds of the game's 48 kHz stereo output at −10.03 dBFS peak. This measures digital audio. Listening confirmation for the earlier dev5 build is recorded separately.
* The installed ARM64 executable SHA-256 is 1fbd092d3015ef4717edb79206ed16549eae2685a341ec0783b8fcf6b59843e2. The previous build is 0.1.0-dev5. The earlier Pocket Rocket directory digest, BrickLab launcher, board file and Knulli configuration checksums all matched after the update. The installer writes only FLIP WARS content and its launcher.

### Open work

The street has two enterable buildings. The studio entrance uses the east gate on the lower sidewalk. Interior saves resume at the street entrance. Street audio and weather choices apply only to the current session. Producer values are fixed, the Bag is empty and Tracks has one original loop. The game clock and traffic restart each session.

Longer hardware play, listening to positional effects, crowded crossing behavior, more storefronts and neighborhood interactions remain to be checked or expanded. Phase 2 has not been signed off. The opening storyline, battles, progression, additional districts and public release remain gated.

## Phase 2 acceptance

The completed normal session on the Brick Pro ran for 8,513 frames over 142.662 seconds at 59.67 FPS with all physical controls and no scripted buttons. The original device captures, deterministic walk to both buildings and menu checks were supplemented with a 108,000-tick traffic test. Thirty simulated minutes produced 1,875 arrivals, 1,863 departures and 120 walk intervals with a passable crossing. Both riders shared the visible area in 22,877 ticks. The train gain rose near the bridge and fell as it left. The gameplay, environmental simulation, entry and playback checks for the first playable district passed. More venues and additional long-session tuning belong to later work. These measurements do not constitute a subjective listening review.

## Phase 3 opening acceptance

The host replay rendered the animated title, accepted a local appearance preset, typed a new rival name, walked through the redesigned apartment and reached the mentor's studio from the street. It browsed the three data-defined starters, canceled a choice, accepted the SP-404 and received Water. This earlier build mistakenly picked the weaker type. Phase 7 corrects it. The save round trip restored the room and matching machine on the desk. The handoff to the rival round passed. The ARM build and package regression passed. These checks cover the opening through machine selection. The intermediate package is for regression testing and was not installed.

## Phase 4 battle acceptance

The first scripted player chose an unfavorable Fire attack against Water and lost. With an Earth track the same player won in two turns, earned XP and reached level 2. The phrase rendered a peak sample of 7,684. Direct tests covered the three-way type chart, immunity, minimum damage behavior, variance, misses, critical hits, knockouts, charging, timed conditions and distinct music data. A priority tie correctly went to the faster opponent. A higher priority play then moved first against that opponent. The championship retreat check, full regression and ARM packaging passed.

The title has no named performer. Personal art was removed from the distributable files. Public character creation begins with a blank player name. The club background and performers use separate layers.

## Phase 5 system acceptance

The host test delivered the pressing to June, obtained the bike, bought a machine upgrade, rode at 12 pixels per tick, rendered the wheelie, saved, reloaded and dismounted through the Bag. It declined a fifth track then equipped it, used its field lighting effect and changed hairstyle and skin separately. The tests passed alongside the previous movement and rival checks. Upgrades, outfit parts, credits, tracks, gear, delivery progress and the bike live in the separate story save. The position-only save stays available for the former build. The configurable advanced travel and collectible effects need further playtesting alongside the new medallions.

## Phase 6 circuit acceptance

A host control replay reached all eight distinct venues via four additional outdoor maps, including the requested Full Court and The Stoop. It won eight resident sets, three rival returns, eight headliners, and the four final matches. The test checked the gate before the first medallion, saved and resumed after each stop, finished the broadcast and accessed the hidden postgame opponent after restoring the championship. Each venue awards its own signing bonus, track and medallion. This was an accelerated simulated playthrough with an automatically chosen counterattack. It measures reachability and state transitions, not human difficulty.

## Phase 7 release candidate 2

The hardware path was retested using the Knulli Ports launcher. The gameplay binary SHA-256 is `52e43bab20cc853e5372c7a0e06c1b1e15b48d622819cc33f7edabb4d525d32c`. The previous campaign build remains available for rollback. The original position-only save had the same checksum before and after the automated tests and was detected by a normal launch.

- **Traffic.** Westbound riders now use the westbound lane. A four-angle atlas keeps the same model and color during a turn. Drivers look ahead, slow into queues, wait for a gap and accelerate from rest. Blocked lanes stop accepting new traffic. The game keeps queued cars until they drive off-screen. A pedestrian crossing opens only when the stripes are clear. The first clearance test exposed an edge of a turning SUV near the parked car. After moving that parking space, 108,000 ordinary ticks and eight obstruction scenarios passed 3,906,641 pair checks with no projected overlaps. The regular simulation had 1,207 arrivals, 1,201 departures and 362 completed turns.
- **Campaign.** Corrected the weaker rival counterpick on all three routes. The MPC uses silver, cool pad LEDs and blue selection. The EP uses orange controls. Added the machine exchange, barber and clothing counter. The new tests retain machine ownership, experience and gear when re-equipping. A sample replacement data pack built in isolation and passed the host suite.
- **Device verification.** The scripted replay saved 31 successful 1024 × 768 renderer captures. It exercised three counterpicks, the rival win, delivery, bike, track equipment, clothing, eight medallions, the four finals, the secret encounter and 3,300 additional traffic ticks. A separate process reloaded the test position. The script measured 54.92 FPS during its timed diagnostic portion with synchronous readbacks. Its audio callback reported 352,193 nonzero frames.
- **Performance.** A separate street benchmark drew 675 frames in 11.331 seconds at 59.57 FPS overall. The last 600 frames averaged 60.00 FPS. The integrated controller was attached and polled. The benchmark emitted 537,506 nonzero PCM frames. This short street run cannot establish sustained performance for every scene.
- **Installation.** Offline tests covered a fresh install, repeated install, rejected corruption and switching back and forth. The real 0.2.0-dev1 archive also passed a local upgrade and restore test. The game is independent of other ports and their configuration.

### Scope and remaining checks

The campaign uses a route menu between four compact plazas. The barber and clothing counter share a plaza. The bike uses one rider design. Some accessories and poses use simplified overlays. Story events, venue count and item effects have fixed engine hooks. Source-level packs replace data and images. Extended human playtesting of difficulty, appearance combinations, traffic timing and audio on this candidate remains open. Automated movement and battle choices do not demonstrate a full manual playthrough.

## New journey update · 0.7.0-rc3

The title now explicitly says Start New Game. During exploration the Start menu includes a New Game action with No highlighted first. Confirming begins at producer naming with level 1 and no equipment, medallions or inherited wins. A host replay canceled a restart, then started over from the championship, entered the apartment and restored the untouched champion save. A one-time new-game.once request in the local save folder opens the name screen directly on a normal launch. The request leaves both manual save files intact. A later manual save in the fresh story replaces the story slot.

## The trip home · 0.7.0-rc4

New Game starts with a controllable player in the apartment. Miss Vee meets the player outdoors, guides them to the shop, checks in between local shows and appears at the final broadcast. The shop handles naming, appearance, machine selection and the rival. The earlier one-shot launch now opens at home. Manual saves and the previous version stay separate from the test slot.

The circuit connects eight scrolling cities with walkable bridges, two-bank maps and optional fast travel to places already visited. Route-specific obstacles include the night crew's barricades, the ferry singer's missing recording, Soot's mix and a letter from Vee. The story resolves on the original block. The first resident, leader, three rival returns and four finalists have distinct encounters. Four core battle commands, track details, turn reports, in-set machine changes, knockout and reward animations use the same combat rules in the replay. The far booth shows the rear of the machine.

The desktop replay passed the apartment, street escort, shop, each starter, rival battle, delivery, locked and unlocked crossings, bike save and reload, eight city wins, route objectives, four finals, rematches and old-save preservation. The replay uses controller commands and deterministic choices. Some checks jump directly to rooms or inventory states to isolate specific features. City layouts share building and ground art, the bike uses one rider design and battle balance still needs long-form player feedback.

### Brick Pro verification

The initial device readbacks exposed opaque boxes behind street props. The new sprites now explicitly enable SDL alpha blending. The corrected device readback showed pavement in all 110 sampled pixels of the hydrant's transparent corner. The automated playthrough captured 51 frames at 1024 × 768, completed the championship, restored the saved champion and started a fresh game without replacing the previous slot. A second process restored the test coordinates. The street benchmark recorded 675 frames in 11.344 seconds, 59.50 FPS overall and 59.95 FPS over the final 600 frames. The attached controller was polled. ALSA ran at 48 kHz stereo with 538,530 nonzero frames in the benchmark. These are scripted tests and digital output measurements. The normal session then launched in the apartment at level one.

## Left stick · 0.7.0-rc5

The Brick Pro reports four stick axes. The game reads axes 0 and 1 for the left stick. The D-pad retains priority. A threshold of 11,000 starts a direction, 7,500 releases it and a 3,000-unit margin stabilizes changes near diagonals. Both inputs pass through the same held and pressed action rules. The right stick has no movement binding.

The desktop controller test passed direction and button comparisons, centering, reversal, disconnect and SDL virtual-device polling. Device verification compares the scripted stick and hat frame by frame. Physical movement is logged separately from scripted input. The save format, mappings file, launcher and installation layout are unchanged.

### Shop scenes

`src/shops.inc` shares character poses between walkable rooms and close-ups. Draw shoppers in foot-position order around the player. `customer()` in `src/systems.c` is the source of their room coordinates for drawing, conversations and collision. `src/route.inc` marks the barbershop on entry. The marker is transient so using the wardrobe from Start at a shop address still opens the regular wardrobe. All shop state uses the existing save format.

## Room scale · 0.7.0-rc6

The walkable interiors share a 168-pixel character height. The wider venue view uses a 108-pixel player with a 102-pixel crowd. Hair, stride and the padding around each pose no longer change a character's apparent scale. Transparent bounds are measured at load time and the feet anchor each pose. Customers face the player when close. Stage counters, the porch fence and the central walking lane each have designated clearances. The opening pair and the barbershop previews share a baseline in each scene.

The movement checks reserve furniture and shopper space. When an old save places the player in a newly occupied part of a room, the loader finds nearby open floor in memory. Loading alone leaves the file intact. Desktop verification passed all 36 standard walking poses, a separate run with nine additional private poses, travel in all eight cities and all 23 campaign bouts. The street and combat cameras retain their own scales.

## 0.7.0-rc7 · Standalone launcher and opening

* New sessions wait for a fresh button press on Start New Game. Miss Vee's message opens before the apartment. B goes back. Continue and manual saves are separate choices. A previous one-shot start request is ignored.
* EmulationStation gets a dedicated FLIP WARS system with an original record badge and an eight-second video. The four clips use the same artwork, combat system and renderer as the game. The former Ports shortcut and its list entry move out of the shared menu. The existing build selector stays in place for rollback.
* Desktop replay covered the opening, cancellation, saved champion, 24 battles and reload. Separate normal launches tested empty and occupied saves with a legacy start request. The installer tests cover the old shortcut, a conflicting launcher, unrelated list entries, a blank volume and both rollback directions.
* Video display depends on the active theme. Check the main wheel on the handheld in addition to checking its registered media.

### Brick Pro verification and installer follow-up

The handheld registered one visible FLIP WARS game in the new system and none in Ports. Its logo and video matched the packaged hashes, and the device decoded all 240 frames. The 24-battle replay passed. A second process restored the test save. The normal launch waited at Start New Game for the first 3,600 logged frames. Both manual save hashes stayed unchanged. Physical wheel playback is still a visual check.

Knulli had deferred recent play statistics to its recovery file. The original installer read the older game list. The live record was reconciled with the recovery file and verified. The updated standalone installer also checks the recovery file during a move and preserves the shared list's byte length for other games' recovery records. It uses the same rc7 package.

## 0.7.0-rc8 · Clothing and club badges

* All four public looks and the optional private character use the same wardrobe. Outfits use pose-relative layers and recoloring. Heads, hands, fabric, shoes and backpacks have separate regions. Curls and Bob now play the sampler with animated hands. The helmet covers the rider's hair.
* The fitting screen previews five views. The barber shows three directions. Cancel returns the entire outfit to the previous choices, including the rival at character creation. Threads and the backpack are separate unlocks. A backpack works without a second purchase.
* Each club's first leader victory gives a distinct enamel pin before the next story clue. Start opens Badges. The case and the map read the original ordered career count. No save conversion or separate badge inventory is necessary.
* Host tests check distinct rendered choices in isolation, an outfit save round trip, all leader awards, the locked case, the completed case and rematch protection. All four standard looks passed. A separate run with the two local sheets covered the fifth character. Private art stays off the public repository.

## 0.7.0-rc9 · Title screen

Removed the lower-right publisher and year strip. The title menu still opens on Start New Game and includes Credits. Updated the launcher's still image. Compared the saved and empty title frames to rc8. All changed pixels were inside the former 363 × 42 strip.

### rc9 preview update · Walking pace

The old Crossroads shot held Run for its entire two seconds. The preview renderer now advances the player and the walking poses together at 80 world pixels per second, one full left/right cycle. In the Crown Room the producer takes three steps and waits at the challenge prompt. Traffic, music bars, the dirt bike and battle keep the original clock. The loop remains eight seconds at 30 fps. No gameplay or save code changed.

Measured 15 frames between steps in both shots. The Brick Pro decoded all 240 frames from each menu path. The host replay and installation tests passed. The rc9 executable and game data are unchanged. A launcher already playing the old file may keep it open until the next selection.

### rc9 preview 2 · Four home-menu scenes

The silent 14-second reel uses the normal game assets and a temporary career. The street camera follows a five-step walk with slower traffic. The Rail Yard rider lifts around the rear axle, lands and brakes at the Crown Room. The club crowd moves in time with the lights as the producer walks up the aisle. The game plays both sides of a championship turn against Nia North. The first three scenes omit controls and status panels so the action stays visible in the small launcher window.

Each transition overlaps twelve live frames. The last one plays the street lead-in so the next loop continues the same movement. The renderer checks vehicle separation, route positions, the opponent and both Hype changes. The encoded video has 420 distinct scene frames at 30 fps. The optional preview build checks that the encode finished before replacing the existing MP4.

Both Brick Pro launcher paths decoded the full 420 frames. The previous video was backed up before replacement. The rc9 gameplay executable, saves and active build selection stay in place. The host gameplay replay, installation and rollback tests passed.

## 0.7.0-rc10 · Launcher and MPC Sample

The FLIP WARS system wheel and the game list each have their own upright video window. The game list defines a default carousel and a shared layout for basic, detailed and video views. An 8-bit producer holds an MPC Sample beside the scene. The red model name sits above the speaker. The dark label sits on the right of the silver front lip, below the wrist rest. The smaller wheel icon uses a matching sampler. The 14-second preview fits the original 4:3 game above a short scene label in a 640 × 540 frame. The Crown Room has a clear path to Nia, a staggered crowd and lights that follow the beat.

The far MPC uses the same control map as the player’s deck. Its pad rows recede toward the opponent. The back edge faces the player. The battle replay captures this view in `rear-mpc.bmp`. The installer checks every theme asset before changing the menu and accepts earlier packages. The installer tests check both video windows, the Play prompt, artwork, history migration and rollback. The manual save format is unchanged.

## 0.7.0-rc11 · Last Train

The title, Settings, Credits and opening conversation share a 40-second original theme. Eleven frequency bands follow the playhead. The audio callback reads a preloaded stereo WAV, with a 20 ms ramp at each switch. Entering the room or loading a saved career closes the title mix. The studio ambience, Curbside, track previews and battle phrases retain their own sources.

The desktop test plays all 1,920,000 sample frames through the callback, checks the transition from the last frame to the first, mutes and resumes, then switches back to Curbside. The handheld replay reports the number of nonzero title frames. The installer accepts the previous file list when checking a rollback.

## 0.8.1-hub1 • Online Hub

Replaced the room-code menu with a public producer name, accepted friends, direct invites, an automatic queue, public sessions, a shared Crossroads plaza and a top-25 table. The private server handles legacy pairs separately. PostgreSQL retains producer records, accepted friendships and wins. The game keeps a random key per relay outside the package. Offscreen test users connect to a separate in-memory group.

Local TLS tests covered profile creation, returning with the same device key, refusing a second key, friendship and ranking persistence after reopening storage, three-person plaza snapshots, private moves, version checks, invite privacy, a changed lobby, and canceled searches. Two native clients completed a set, visited all eight cities, played beats and returned to the hub through the live service. Old code-based clients are supported on the legacy protocol. The server checks that turn reports agree. Independent arbitration and profile recovery are still open work.

A repeat sign-in test exposed a delay during the threaded client's TLS upgrade. The transport now handles network reads and writes in a single event loop. Three consecutive cycles of new device, returning device and rejected second-device sign-in passed after that change. Cold starts still use bounded retries before login.

The Brick Pro reported a 548.466-second clock resolution. Python treated pending timeouts as due on unrelated socket events. The game now limits unusually large scheduling windows to one millisecond inside the transport process. Both isolated handheld trials reached the live relay, started searching and quit within five seconds of starting the helper. No system clock, firmware or library was changed.

## 0.8.2-modes • Title screen

Story Mode holds Start New Game, Continue and Back. Multiplayer opens sampler selection directly. Neither mode waits for the other. The title keeps its music, animated street, Settings, Credits and Exit. The solo and Online Hub file formats have not changed.

## 0.8.3-style · 2026-12-13

* Story Mode adds West Market and Uptown, walking and bike exits, contextual conversations and optional challenges. The original eight-city gates, opening sets, rival appearances, championship and badge rewards remain in place. Opening acts have lower stats. A knockout returns the producer home at full Hype with completed wins and items intact.
* The look editor switches complete pixel-art character sets. Each look retains its own draft until the fitting ends. Full counter fronts, contact shadows and anchored poses keep the opponent and sampler together on stage. The home-menu reel uses the updated battle renderer.
* Corner Store and Top Bill start automatically in exploration and battle. Street Audio and Music can be switched separately. X and Y no longer affect the save slot during exploration.
* The desktop replay completed all 23 circuit and finals bouts. Separate tests exercised both new streets on foot and by bike, save and reload, passing or accepting a street challenge, recovery, conversation direction, all eight cities, exposed doorways and the music switch. The full campaign replay suppresses unscheduled encounters to keep its input sequence deterministic.
* The traffic simulation exercised all three densities and eight additional seeds. The wardrobe test passed on the four included character sets and a fifth local set. A two-client loopback test checked level 10 parity, a four-turn battle, travel together in Crossroads and eight cities, and isolation of solo careers.
* These are host results. The handheld check uses a separate QA slot. Nonzero PCM in the logs tests the audio stream, and an audible speaker check still needs a listener. Before downgrading to 0.8.2, save outside West Market or Uptown.

## 0.8.4-look · 2026-12-13

Multiplayer reads a validated snapshot of the saved outfit at entry. It uses the normal Story Mode rendering paths for the local character in the plaza, battles and city walks. The sampler menu previews the look. Switching samplers and changing seats preserve the snapshot. Name registration, save formats and level 10 stats are unchanged.

The relay advertises support for appearance sharing during the WebSocket upgrade. The game then sends the 12 public wardrobe indices in the session greeting. A private model uses Twists on the wire. Only other compatible clients in the same match or plaza receive the indices. Previous builds keep the original greeting and fallback sprites.

The automated replay checks both seats, all six plaza positions and sampler reset. A separate two-client run checks Puffs as the host and Twists as the guest with distinct clothing, plus entry without a career and changes to the saved look.
