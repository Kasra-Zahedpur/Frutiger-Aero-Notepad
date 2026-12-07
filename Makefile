CC      ?= gcc
CFLAGS  ?= -O2 -Wall -Wextra
PKGCONF  = $(shell pkg-config --cflags --libs gtk+-3.0)

aeropad: aeropad.c
	$(CC) $(CFLAGS) $< -o $@ $(PKGCONF)

clean:
	rm -rf aeropad aeropad.exe dist

.PHONY: clean
