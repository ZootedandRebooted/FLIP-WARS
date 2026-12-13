# FLIP WARS checks

## Desktop

Run `make test`. The pad test checks all four directions with every button combination, center drift, diagonal jitter and release. It also polls a process-local virtual controller on desktop SDL builds that support one. The C tests cover map and configuration validation, world bounds, obstruction handling, camera clamps, round-trip persistence, bad saves, invalid map IDs and an unwritable save target. The district test covers all ten menu pages, confirmation choices, the studio console, both entrances, interior bounds, two simulated days, movement around vehicles, the crossing signal, NPC schedules, stereo panning and train proximity. The Python runner uses a temporary directory. It also verifies a scripted SDL event sequence, rendering, callback output, save-slot isolation and a second-process load. The dummy audio sink cannot establish whether the speakers work.

Use `make package SDK=/path/to/sdk` for the ARM64 package. The installer test stages a synthetic earlier version, updates twice, swaps the two versions twice, rejects a damaged executable and checks that unrelated files and a mock save survive. Do not publish a failed package.

## Handheld

Launch through the FLIP WARS system. Running an extra renderer over the Knulli menu distorts frame timings. The menu's own launch route lets the game have the display. There is no need to stop a process or edit system settings. The local device tests used EmulationStation's [game launcher](https://wiki.batocera.org/es-webserver) with `/userdata/roms/flipwars/FLIP WARS.sh`.

To request a one-shot check, run the following command on the handheld and then open FLIP WARS from its own wheel entry. Each request is consumed before game startup and exits to the menu when done. Use one request at a time.

```sh
mkdir -p /userdata/system/flip-wars/qa
touch /userdata/system/flip-wars/qa/verify.once
```

1. **verify** replays the raw controller values through the decoder inside FLIP WARS. Each scripted frame compares the left-stick result against the D-pad action. The campaign also passes simulated stick deflections through the direction decoder. The real controller is opened and polled independently. Inspect menu-verify.log for the rendered dimensions, collision event, panning, nonzero PCM frames, stored coordinates and automated result. Inspect the BMP readbacks in qa including the turn, crosswalk, three starter choices, rival, bike and championship scenes. The street, menu, Tracks and pan captures are from the replay. A separate check after the replay captures the bodega, studio, rainy night and Options. They are renderer readbacks before the display swap.
2. **reload** reads qa/position.fw on another launch. Compare the coordinates in menu-reload.log to the verify log. The normal player slot must be unaffected.
3. **benchmark** runs 675 scripted frames with audio, without saving or capturing screenshots. Use menu-benchmark.log for the full run and the last 600 frames. A short test does not establish long-session stability.
4. **Physical controls** require an unscripted run. Check all four directions with both the left stick and D-pad. Hold B to run. Check release to center and single menu steps. The physical_stick_mask is separate from the physical_hat_mask. A mask of 15 means all four directions registered. Press Start and browse all rows. A opens Tracks, a second A plays Curbside, and B backs out. Cancel a load and a quit. Talk to a pedestrian, enter both venues, try the console and walk back to the doors. Check that X and Y have no effect while walking. Test the Start menu save and load dialogs, holding Start for the quit prompt, exiting with confirmation and a fresh launch. Check the physical masks in play.log and confirm the sound at the speakers. In the first minute the game logs action masks and positions periodically. No system input is injected or recorded outside this game.

## Campaign and traffic regression

The host script and device verification share the campaign driver in `src/walkthrough.c`. It feeds game actions, tries each starter, checks counter types, tests a complete first set and verifies progress through the championship. It places the player directly in several locations, selects favorable tracks and uses accelerated timing. The replay checks reachability, persistence and rendering. It cannot measure human difficulty, subjective audio quality or every possible outfit.

The shop checks cover June's delivery and upgrade, browsing and buying from Len, a failed purchase with no cash, the one-time vinyl trade, speaking to Dez and Tam, blocking a walk through a shopper, Kit's purchases and repeat swaps, Sol's clothing and Dre's shop at two different addresses. The wardrobe in the Start menu remains separate. Compare the records, june, needle-drop, clerk, bodega-menu, studio-vee, exchange, threads and barber readbacks to check staff position and outfit previews.

Run `make test` for the traffic suite. It checks on-screen extents, direction, clearances, maximum per-tick movement, turning paths, acceleration after a stop, sidewalks and the pedestrian signal. It holds an obstacle in eight parts of the road for 80 seconds apiece and verifies queues move again. Handheld verification repeats 3,300 ticks and saves the turning and walk scenes. Benchmark timing covers just the street loop.

The raw hat mask for all four directions is 15. The four decoded action bits are 16 for run or back, 32 for interaction or confirmation, 128 for Y and 256 for Start. The automated mask is separate. An automated pass alone does not sign off the hardware phase.

## Room scale

During verification the renderer draws each walking pose onto a temporary solid background and measures the first and last visible rows. At 1024 × 768 the feet and crown of each pose must land within two pixels of the expected rows. The private sprite sheet, when present in a local test directory, adds nine poses to the standard 36. The test plate is discarded after the readback. The headless and handheld campaign also test entry, running up to the furniture, returning to the door, loading a legacy position and moving down the center aisle to each stage. The saved room captures show the player at the doorway, next to a customer, in front of the counter and opposite an opponent.

## Launcher and opening

Check that only the dedicated system lists the game. Confirm its badge, motion in the preview window, and that selecting the game opens the title. Even with an existing save the highlighted row should read **Start New Game**. Press A to open Miss Vee's message, then B to go back. Confirm that Continue still opens the previous save. The automated replay also checks the prologue before and after saving. For a normal launch the first line containing `startup screen` in `play.log` should include `screen=title selected=start_new_game`.

## Wardrobe and badges

The verification pass compares rendered pixels for each accessory or clothing value with all the other options at their defaults. The figures are drawn without labels. The private look runs the same checks when both local sheets are present in the isolated test folder. Only the four public characters are used in the saved screenshots. Verify that a backpack alone changes color, a canceled fitting restores all choices, and a saved fitting persists. Check the five views on the wardrobe page and the barber's mirror.

The campaign awards pins only for eight first victories over club leaders. Check the first and last ceremonies, case navigation, locked and filled slots, duplicate reward prevention, a saved championship and an empty new career.

## Launcher and sampler

On the wheel, check that the rightmost edge of the frame clears the selected icon. Press **A** once. Look for the producer holding the sampler, four different scenes and the gold Play prompt. Check that **B** returns to the wheel. The preview should take 14 seconds to return to the street. Neither launcher screen uses the player’s saved character.

The replay captures the MPC Sample in both directions. Check the four rows of pads and the blank wrist rest on the near machine. The silver front edge carries the model name on the right. On the far machine, the pads are closer to the producer and the jacks face the camera.

| Player | Opponent |
|---|---|
| ![Player using an MPC Sample](mpc.png) | ![MPC Sample from behind](rear-mpc.png) |

## Title music

Listen for Last Train when the game opens. Enter Settings and turn Title Beat off. The bars should drop to their baseline. Turn it on and back out with B. Wait through a 40-second repeat, start a game and cancel at the opening conversation. The song continues. Advance into the apartment or choose Continue to fade it out. The first row of Start → Tracks still plays Curbside.

The desktop callback test runs against the dummy SDL driver. The device log should include `title_frames=1920000` and a positive `title_nonzero` count for a verify run at nonzero volume. The story and battle counters in the music line should both be positive in verify mode. Reload mode bypasses the title and story.

## Story regression

The campaign replay checks A while facing away, a held button after text completion, a declined set, an odd cash balance, another attempt after reloading mid-fade, a recorded win, and a practice rematch. It exercises all four wheelies, quiet steps, the safe lane, shopping, supplies and both outcomes of a rare recording. Use an isolated data directory for verification.
