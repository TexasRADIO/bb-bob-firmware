.PHONY: package verify test

BASE_PACKAGE ?= release/BB-BOB-r52-app-base.fwsc
TIMBRES ?= release/timbres.bank
ART ?= release/art.bank
VOICE ?= release/voice.bank
LOADER ?= build/r52-saved-keeps/loader.bin
OUTPUT ?= release/BB-BOB-r52-full.fwsc
RELEASE_MANIFEST ?= release/R52-CANDIDATE.json

package:
	PYTHONDONTWRITEBYTECODE=1 python3 tools/embed_banks.py \
	  --base "$(BASE_PACKAGE)" --timbres "$(TIMBRES)" --art "$(ART)" --voice "$(VOICE)" \
	  --loader "$(LOADER)" --output "$(OUTPUT)"

verify:
	PYTHONDONTWRITEBYTECODE=1 python3 tools/verify_release.py \
	  --package "$(OUTPUT)" --manifest "$(RELEASE_MANIFEST)"

build/host/dance-hall-test: tests/dance_hall_test.c $(wildcard src/*.[ch]) build/classic_bank.h build/host/showbill_calls.h
	mkdir -p build/host
	$(CC) -std=c11 -O2 -ffp-contract=off -Wall -Wextra -Werror -Wno-unused-function -Wno-misleading-indentation -Wno-sign-compare -DSW_WITH_CUE=1 -DSW_WITH_ART=1 -DSW_TARGET_SCORE_SMALL=1 -Ibuild/host -Ibuild/target-base-machine -Isrc -Ibuild tests/dance_hall_test.c src/swing.c src/panel.c src/showbill.c src/display.c src/art_bank.c src/art2.c src/bank.c src/rodeo.c src/bob_identity.c -lm -o $@

build/host/ota-route-test: tests/ota_route_test.c src/bb_ota.inc src/bb_base.c src/bb_base.h
	mkdir -p build/host
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -Isrc tests/ota_route_test.c src/bb_base.c -o $@

build/host/sysex-queue-test: tests/sysex_queue_test.c src/bb_sysex_queue.h
	mkdir -p build/host
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Isrc tests/sysex_queue_test.c -o $@

test: verify build/host/art2-test build/host/dance-hall-test build/host/ota-route-test build/host/sysex-queue-test build/host/remote-play-protocol-test build/host/master-show-test build/host/flash-id-test build/host/animation-bank-test build/host/keep-store-test build/host/half-size-test
	build/host/dance-hall-test
	mkdir -p build/host
	$(CC) -std=c11 -Wall -Wextra -Werror -Wno-unused-function -O2 tests/loader_test.c -o build/host/loader-test
	build/host/loader-test "$(BASE_PACKAGE)" "$(OUTPUT)"
	build/host/ota-route-test
	build/host/sysex-queue-test
	build/host/remote-play-protocol-test
	build/host/master-show-test
	build/host/flash-id-test
	build/host/keep-store-test "$(VOICE)"
	build/host/half-size-test
	PYTHONDONTWRITEBYTECODE=1 python3 tests/lcd_setup_test.py
	PYTHONDONTWRITEBYTECODE=1 python3 tests/heavy_timing_test.py
	build/host/animation-bank-test "$(ART)" build/host/r39-show.ppm "$(VOICE)"
	mkdir -p build/host/r39-native
	build/host/art2-test "$(VOICE)" "$(ART)" build/host/r39-native

build/host/remote-play-protocol-test: tests/remote_play_protocol_test.c src/bb_base.c src/bb_base.h
	mkdir -p build/host
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror $< src/bb_base.c -o $@

# Exercise the real host adapter with the same 40 Hz MASTER polling as hardware.
build/host/master-show-test: tests/master_show_test.c $(wildcard src/*.[ch]) build/classic_bank.h build/host/showbill_calls.h
	mkdir -p build/host
	$(CC) -std=c11 -O2 -ffp-contract=off -Wall -Wextra -Werror -Wno-unused-function -Wno-misleading-indentation -Wno-sign-compare -DSW_WITH_CUE=1 -DSW_WITH_ART=1 -DSW_TARGET_SCORE_SMALL=1 -Ibuild/host -Ibuild/target-base-machine -Isrc -Ibuild tests/master_show_test.c src/swing.c src/panel.c src/showbill.c src/display.c src/art_bank.c src/art2.c src/bank.c src/rodeo.c src/bob_identity.c -lm -o $@


build/host/showbill_calls.h: build/call-index.json tools/call-figure-assignments.json tools/showbill_calls.py
	mkdir -p build/host
	python3 tools/showbill_calls.py build/call-index.json tools/call-figure-assignments.json $@

build/host/flash-id-test: tests/flash_id_test.c src/fm1_flash_id.h
	mkdir -p build/host
	$(CC) -std=c11 -Wall -Wextra -Werror -Isrc $< -o $@

# Keeps in flash against a simulated chip, with the real panel and engine.
build/host/keep-store-test: tests/keep_store_test.c $(wildcard src/*.[ch]) build/classic_bank.h
	mkdir -p build/host
	$(CC) -std=c11 -O2 -ffp-contract=off -Wall -Wextra -Werror -Wno-unused-function -Wno-misleading-indentation -Wno-sign-compare -DSW_WITH_CUE=1 -DSW_WITH_ART=1 -DSW_TARGET_SCORE_SMALL=1 -Isrc -Ibuild tests/keep_store_test.c src/keep_store.c src/voice_bank.c src/swing.c src/panel.c src/bank.c src/rodeo.c -lm -o $@

build/host/half-size-test: tests/half_size_test.c src/swing.c src/bank.c src/rodeo.c src/swing.h build/classic_bank.h
	mkdir -p build/host
	$(CC) -std=c11 -O2 -ffp-contract=off -Wall -Wextra -Werror -Wno-unused-function -Wno-misleading-indentation -Wno-sign-compare -DSW_WITH_CUE=1 -DSW_TARGET_SCORE_SMALL=1 -Isrc -Ibuild tests/half_size_test.c src/swing.c src/bank.c src/rodeo.c -lm -o $@

build/host/animation-bank-test: tests/animation_bank_test.c $(wildcard src/*.[ch]) build/classic_bank.h build/host/showbill_calls.h
	mkdir -p build/host
	$(CC) -std=c11 -O2 -ffp-contract=off -Wall -Wextra -Werror -Wno-unused-function -Wno-misleading-indentation -Wno-sign-compare -DSW_WITH_CUE=1 -DSW_WITH_ART=1 -DSW_TARGET_SCORE_SMALL=1 -Ibuild/host -Ibuild/target-base-machine -Isrc -Ibuild tests/animation_bank_test.c src/swing.c src/panel.c src/showbill.c src/display.c src/art_bank.c src/art2.c src/bank.c src/rodeo.c src/bob_identity.c -lm -o $@

# Registered art package and real renderer regression.
build/host/art2-test: tests/art2_test.c $(wildcard src/*.[ch]) build/host/showbill_calls.h
	mkdir -p build/host
	$(CC) -std=c11 -O2 -ffp-contract=off -Wall -Wextra -Werror -Wno-unused-function -Wno-misleading-indentation -Wno-sign-compare -DSW_WITH_CUE=1 -DSW_WITH_ART=1 -DSW_TARGET_SCORE_SMALL=1 -Ibuild/host -Isrc -Ibuild tests/art2_test.c src/swing.c src/panel.c src/showbill.c src/display.c src/art_bank.c src/art2.c src/bank.c src/rodeo.c src/bob_identity.c -lm -o $@

.PHONY: all sanitize
all: test
sanitize:
	$(CC) -std=c11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -ffp-contract=off -DSW_WITH_CUE=1 -DSW_WITH_ART=1 -DSW_TARGET_SCORE_SMALL=1 -Ibuild/host -Isrc -Ibuild tests/art2_test.c src/swing.c src/panel.c src/showbill.c src/display.c src/art_bank.c src/art2.c src/bank.c src/rodeo.c src/bob_identity.c -lm -o build/host/art2-sanitized
	mkdir -p build/host/r39-sanitized
	build/host/art2-sanitized "$(VOICE)" "$(ART)" build/host/r39-sanitized
