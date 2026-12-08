CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -O2

TARGETS = uis uir brain mouth ear

all: $(TARGETS)

uis: uis.c concat.c concat.h
	$(CC) $(CFLAGS) uis.c concat.c -o uis
uir: uir.c concat.c concat.h
	$(CC) $(CFLAGS) uir.c concat.c -o uir
brain: brain.c concat.c concat.h
	$(CC) $(CFLAGS) brain.c concat.c -o brain
mouth: mouth.c concat.c concat.h
	$(CC) $(CFLAGS) mouth.c concat.c -o mouth
ear: ear.c concat.c concat.h
	$(CC) $(CFLAGS) ear.c concat.c -o ear

main: all

clean:
	rm -f $(TARGETS)

.PHONY: all main clean
