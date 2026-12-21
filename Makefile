TARGET = dreamlatro.elf

OBJS = \
	src/main.o \
	src/deluxe.o \
	src/content.o \
	src/profile.o \
	src/rng.o \
	src/save.o \
	src/save_vmu.o \
	src/lcd.o \
	src/audio.o \
	src/juice.o \
	src/game.o \
	src/deck.o \
	src/poker.o \
	src/joker.o \
	src/shop.o \
	src/scoring.o \
	src/renderer.o \
	src/texture.o \
	src/vmu.o

ASSET_OBJS = \
	jokers_atlas.o \
	cards_atlas.o \
	rework_menu.o \
	rework_ui.o \
	juice_sfx.o \
	juice_music.o \
	backdrop.o

all: $(TARGET)

include $(KOS_BASE)/Makefile.rules

clean:
	rm -f $(TARGET) dreamlatro-lite.elf $(OBJS) $(ASSET_OBJS)

$(TARGET): $(OBJS) $(ASSET_OBJS)
	kos-cc -o $(TARGET) $(OBJS) $(ASSET_OBJS) -lm

jokers_atlas.o: assets/dreamcast/jokers_atlas.dt
	$(KOS_BASE)/utils/bin2o/bin2o $< jokers_atlas_dt $@

cards_atlas.o: assets/dreamcast/cards_atlas.dt
	$(KOS_BASE)/utils/bin2o/bin2o $< cards_atlas_dt $@

rework_menu.o: assets/dreamcast/rework_menu.dt
	$(KOS_BASE)/utils/bin2o/bin2o $< rework_menu_dt $@

rework_ui.o: assets/dreamcast/rework_ui.dt
	$(KOS_BASE)/utils/bin2o/bin2o $< rework_ui_dt $@

run: $(TARGET)
	@echo "Built: $(TARGET)"
	@ls -lh $(TARGET)


.PHONY: assets verify-assets
assets:
	python3 tools/build_assets.py

verify-assets:
	python3 tools/build_assets.py --check

src/texture.o: src/texture.h src/generated/rework_ui.h src/generated/cards_atlas.h src/generated/jokers_atlas.h src/generated/menu_atlas_v2.h src/generated/rework_menu.h
src/renderer.o: src/texture.h src/generated/rework_ui.h

juice_sfx.o: assets/audio/sfx.pcm
	$(KOS_BASE)/utils/bin2o/bin2o $< juice_sfx_pcm $@

juice_music.o: assets/audio/fallback.pcm
	$(KOS_BASE)/utils/bin2o/bin2o $< juice_music_pcm $@

src/audio.o: src/audio.h src/generated/audio_bank.h
src/juice.o: src/juice.h src/audio.h src/generated/audio_bank.h src/generated/rework_ui.h
src/renderer.o: src/juice.h src/audio.h
src/main.o: src/audio.h
.PHONY: audio-assets
audio-assets:
	python3 tools/build_audio.py

backdrop.o: assets/dreamcast/backdrop.dt
	$(KOS_BASE)/utils/bin2o/bin2o $< backdrop_dt $@

# Rebuild modules whenever any public header or catalog changes.
$(OBJS): $(wildcard src/*.h) src/joker_extra.def

.PHONY: cdi
cdi: $(TARGET)
	@for n in $$(seq -w 1 23); do test -s disc_data/music/$$n.pcm || { echo "Run tools/build_chill.py first."; exit 1; }; done
	@command -v mkdcdisc >/dev/null || { echo "Install mkdcdisc and add it to PATH first."; exit 1; }
	mkdcdisc -e $(TARGET) -D disc_data -o dreamlatro.cdi -n DreamLatro
