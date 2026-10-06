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
	src/texture.o

ASSET_OBJS = \
	jokers_atlas.o \
	cards_atlas.o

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

run: $(TARGET)
	@echo "Built: $(TARGET)"
	@ls -lh $(TARGET)
