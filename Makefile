# SPDX-License-Identifier: GPL-3.0-only
BUILD ?= build
ZIG ?= zig
VERSION := $(shell cat VERSION)
COMMON = -std=c11 -Wall -Wextra -Wpedantic -Werror -Isrc -D_POSIX_C_SOURCE=200809L -DFW_VERSION='"$(VERSION)"'
SOURCES = src/main.c src/link.c src/world.c src/art.c src/sound.c src/district.c src/menu.c src/act.c src/walkthrough.c src/duel.c src/round.c src/systems.c src/tour.c
HEADERS = src/streets.inc src/avenues.inc src/corridors.inc src/lab.inc src/lab_view.inc src/practice_view.inc src/studio_sound.inc src/blocks.inc src/blocks_art.inc src/lines.inc src/line_art.inc src/track_view.inc src/sets.inc src/line_test.inc src/encounters.inc src/side_roads.inc src/score.inc src/pixels.inc src/hub.inc src/hub_view.inc src/link_view.inc src/link.h src/fitting.inc src/wear.inc src/badges.inc src/indoor.inc src/pad.h src/route.inc src/city.inc src/traffic.inc src/venue.inc  src/skin.inc  src/panels.inc src/shops.inc  src/duel.h src/match.inc  src/act.h src/paint.inc src/rigs.inc  src/world.h src/art.h src/sound.h src/district.h src/menu.h
PNG_PREFIX ?= $(shell sdl2-config --prefix)
HOSTFLAGS = -DHOST_PNG -I$(PNG_PREFIX)/include $(shell sdl2-config --cflags)
HOSTLIBS = -L$(PNG_PREFIX)/lib -lpng $(shell sdl2-config --libs)
.PHONY: host brick test package
host: $(BUILD)/flipwars-host
brick: $(BUILD)/flipwars
$(BUILD):
	mkdir -p "$@"
$(BUILD)/flipwars-host: $(SOURCES) $(HEADERS) VERSION Makefile | $(BUILD)
	$(CC) $(COMMON) -O2 $(HOSTFLAGS) $(SOURCES) $(HOSTLIBS) -lm -o "$@"
$(BUILD)/flipwars: $(SOURCES) $(HEADERS) VERSION Makefile | $(BUILD)
	test -f "$(SDK)/SDL2/SDL.h" && test -f "$(SDK)/libSDL2.so"
	"$(ZIG)" cc -target aarch64-linux-gnu.2.31 -mcpu=cortex_a53 -O2 -s $(COMMON) -I"$(SDK)/SDL2" -I"$(SDK)" $(SOURCES) "$(SDK)/libSDL2.so" -lm -o "$@"
$(BUILD)/world-test: tests/world_test.c src/world.c src/world.h | $(BUILD)
	$(CC) $(COMMON) -O2 tests/world_test.c src/world.c -o "$@"
$(BUILD)/district-test: tests/district_test.c src/district.c src/menu.c src/world.c $(HEADERS) | $(BUILD)
	$(CC) $(COMMON) -O2 tests/district_test.c src/district.c src/menu.c src/world.c -o "$@"
$(BUILD)/block-test: tests/block_test.c src/district.c src/world.c $(HEADERS) | $(BUILD)
	$(CC) $(COMMON) -O2 tests/block_test.c src/district.c src/world.c -o "$@"
$(BUILD)/duel-test: tests/duel_test.c src/duel.c $(HEADERS) | $(BUILD)
	$(CC) $(COMMON) -O2 tests/duel_test.c src/duel.c $(HOSTFLAGS) -o "$@"
$(BUILD)/traffic-test: tests/traffic_test.c src/district.c src/world.c $(HEADERS) | $(BUILD)
	$(CC) $(COMMON) -O2 tests/traffic_test.c src/district.c src/world.c -o "$@"
$(BUILD)/pad-test: tests/pad_test.c src/pad.h src/world.h | $(BUILD)
	$(CC) $(COMMON) -O2 $(HOSTFLAGS) tests/pad_test.c $(HOSTLIBS) -o "$@"
$(BUILD)/title-test: tests/title_test.c src/sound.c $(HEADERS) | $(BUILD)
	$(CC) $(COMMON) -O2 $(HOSTFLAGS) tests/title_test.c $(HOSTLIBS) -lm -o "$@"
test: host $(BUILD)/title-test $(BUILD)/pad-test $(BUILD)/traffic-test $(BUILD)/duel-test $(BUILD)/world-test $(BUILD)/district-test $(BUILD)/block-test
	SDL_AUDIODRIVER=dummy "$(BUILD)/title-test"
	"$(BUILD)/pad-test"
	"$(BUILD)/duel-test"
	"$(BUILD)/traffic-test"
	"$(BUILD)/block-test"
	"$(BUILD)/district-test"
	python3 tests/run.py "$(BUILD)"
package: test brick
	python3 tools/package.py "$(BUILD)"
	python3 -B tests/update.py "$(BUILD)/FLIP-WARS-$(VERSION).zip"

# Optional. Keep the shipped preview intact if a render or encode ends early.
.PHONY: preview
preview: $(BUILD)/preview
	@set -e; out=platform/.flipwars-preview-$$$$.mp4; trap 'rm -f "$$out"' EXIT; \
	SDL_VIDEODRIVER=dummy "$(BUILD)/preview" | ffmpeg -hide_banner -loglevel error -y \
	  -f rawvideo -pix_fmt bgra -s 1024x864 -r 30 -i - -vf 'scale=640:540:flags=lanczos,setsar=1' \
	  -an -c:v libx264 -profile:v baseline -level:v 3.0 -pix_fmt yuv420p -g 60 \
	  -crf 21 -preset fast -movflags +faststart "$$out"; \
	test "$$(ffprobe -v error -count_frames -show_entries stream=nb_read_frames -of csv=p=0 "$$out")" = 420; \
	mv "$$out" platform/flipwars-preview.mp4
$(BUILD)/preview: tools/preview.c $(SOURCES) $(HEADERS) Makefile | $(BUILD)
	$(CC) $(COMMON) -O2 $(HOSTFLAGS) tools/preview.c $(filter-out src/art.c src/main.c src/walkthrough.c,$(SOURCES)) $(HOSTLIBS) -lm -o "$@"

LINK_SRC = tests/link_test.c $(filter-out src/main.c src/walkthrough.c,$(SOURCES))
$(BUILD)/link-test: $(LINK_SRC) $(HEADERS) Makefile VERSION | $(BUILD)
	$(CC) $(COMMON) -O2 $(HOSTFLAGS) $(LINK_SRC) $(HOSTLIBS) -lm -o "$@"
PEER_SRC = tests/peer.c $(filter-out tests/link_test.c,$(LINK_SRC))
$(BUILD)/peer: $(PEER_SRC) $(HEADERS) Makefile VERSION | $(BUILD)
	$(CC) $(COMMON) -O2 $(HOSTFLAGS) $(PEER_SRC) $(HOSTLIBS) -lm -o "$@"
$(BUILD)/peer-brick: $(PEER_SRC) $(HEADERS) Makefile VERSION | $(BUILD)
	"$(ZIG)" cc -target aarch64-linux-gnu.2.31 -mcpu=cortex_a53 -O2 -s $(COMMON) -I"$(SDK)/SDL2" -I"$(SDK)" $(PEER_SRC) "$(SDK)/libSDL2.so" -lm -o "$@"
