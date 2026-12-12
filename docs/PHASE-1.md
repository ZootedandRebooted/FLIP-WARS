# Phase 1 hardware acceptance

**Passed · 12 December 2026 · TrimUI Brick Pro · 0.1.0-dev5**

The final normal-play log covers 28,606 frames over 476.766 seconds at 60.00 FPS. The initial no-input observation was from the first minute of that same session. The exit summary includes the physical activity that followed.

| Check | Result |
|---|---|
| Native target | Linux 4.9.191 on ARM64, Knulli build 20261016, SDL 2.32.8, mali display and OpenGL ES 2 at 1024 × 768 |
| Presentation | Two distinct device renderer captures. The Knulli menu benchmark measured 60.01 FPS initially and 60.00 on repetition. The separate diagnostic run with capture and save I/O measured 47.94 FPS. |
| Controls | Physical hat mask 15 and action mask 496. All four directions and the five configured actions registered in normal play. Both scripted masks were zero. |
| Navigation | Camera displacement reached 179 × 29 artwork pixels. The automated collision check blocked movement at y=582 and detected 28 attempts against the boundary. |
| Audio | Normal play produced 8,808,992 nonzero PCM frames. The developer confirmed hearing the beat through the speakers. An isolated 48 kHz stereo monitor captured 5.120 seconds at −9.84 dBFS peak on the same build. |
| Persistence | Five successful manual saves. Two loads from different positions returned to (891,906). Two earlier load attempts occurred before the first save. A fresh host process loaded the copied manual slot at (891,906) facing down. A second on-device process restored the isolated QA position (1172,682). The repeat benchmark preserved the manual slot. |
| Rebuild and rollback | Clean source checkout reproduced the original package and ARM64 executable byte for byte. The device retained 0.1.0-dev4 as rollback. Host integrity, fresh installation, update and rollback regression tests passed. |

The dev5 binary SHA-256 is 87c0e226d99cca8a2c1dff054195e7ccbbc087466bb818829b66e40d2df773cb. Its original ZIP SHA-256 is 53a5e0776f9c2be7e3d04cc05cee3b72f1cee4e6f295d01b0045dfba27bc00fe. Neither firmware nor Pocket Rocket was changed.

The manual controller mask establishes which controls registered. It does not distinguish tapping Start from holding Start. This result covers the street foundation only.
