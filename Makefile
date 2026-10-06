TARGET = dreamlatro.elf
OBJS = src/main.o

all: $(TARGET)

include $(KOS_BASE)/Makefile.rules

clean:
	rm -f $(TARGET) $(OBJS)

$(TARGET): $(OBJS)
	kos-cc -o $(TARGET) $(OBJS)

run: $(TARGET)
	@echo "Built: $(TARGET)"
	@ls -lh $(TARGET)
