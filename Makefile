TARGET = dreamlatro.elf

OBJS = \
	src/main.o \
	src/game.o \
	src/deck.o \
	src/poker.o \
	src/joker.o \
	src/shop.o \
	src/scoring.o \
	src/renderer.o

all: $(TARGET)

include $(KOS_BASE)/Makefile.rules

clean:
	rm -f $(TARGET) $(OBJS)

$(TARGET): $(OBJS)
	kos-cc -o $(TARGET) $(OBJS)

run: $(TARGET)
	@echo "Built: $(TARGET)"
	@ls -lh $(TARGET)
