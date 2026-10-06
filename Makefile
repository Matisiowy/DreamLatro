TARGET = dreamlatro.elf

OBJS = \
	src/main.o \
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
	menu_atlas_a.o \
	menu_atlas_b.o

all: $(TARGET)

include $(KOS_BASE)/Makefile.rules

clean:
	rm -f $(TARGET) $(OBJS) $(ASSET_OBJS)

$(TARGET): $(OBJS) $(ASSET_OBJS)
	kos-cc -o $(TARGET) $(OBJS) $(ASSET_OBJS)

jokers_atlas.o: assets/dreamcast/jokers_atlas.dt
	$(KOS_BASE)/utils/bin2o/bin2o $< jokers_atlas_dt $@

cards_atlas.o: assets/dreamcast/cards_atlas.dt
	$(KOS_BASE)/utils/bin2o/bin2o $< cards_atlas_dt $@

menu_atlas_a.o: assets/dreamcast/menu_atlas_a.dt
	$(KOS_BASE)/utils/bin2o/bin2o $< menu_atlas_a_dt $@

menu_atlas_b.o: assets/dreamcast/menu_atlas_b.dt
	$(KOS_BASE)/utils/bin2o/bin2o $< menu_atlas_b_dt $@

run: $(TARGET)
	@echo "Built: $(TARGET)"
	@ls -lh $(TARGET)

