# Build ThinOS GUI inside nspawn/chroot with matching GTK3.
CC       ?= gcc
CFLAGS   ?= -O2 -g -Wall -Wextra -D_GNU_SOURCE -DHAVE_X11
# xscrnsaver.pc from libxss-dev; fall back to -lXss if pkg-config name differs
CFLAGS   += $(shell pkg-config --cflags gtk+-3.0 x11 2>/dev/null)
CFLAGS   += $(shell pkg-config --cflags xscrnsaver 2>/dev/null || true)
LIBS     := $(shell pkg-config --libs gtk+-3.0 x11 2>/dev/null)
LIBS     += $(shell pkg-config --libs xscrnsaver 2>/dev/null || echo -lXss)
LIBS     += -lcrypt -lcairo

SRCS := main.c util.c screens.c connect.c session.c admin.c ring.c
OBJS := $(SRCS:.c=.o)

PREFIX ?= /usr/local/thinos
OUT    ?= thinos-gui

.PHONY: all clean install

all: $(OUT)

$(OUT): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

%.o: %.c app.h
	$(CC) $(CFLAGS) -c -o $@ $<

admin.o: admin_nav.h
ring.o: ring.h
screens.o: ring.h admin_nav.h

install: $(OUT)
	install -d $(DESTDIR)$(PREFIX)/bin
	install -d $(DESTDIR)$(PREFIX)/share/gui
	install -d $(DESTDIR)$(PREFIX)/share/icons/hicolor/scalable/actions
	install -m 755 $(OUT) $(DESTDIR)$(PREFIX)/bin/thinos-gui
	install -m 644 data/manifest.json data/gtk.css data/strings.ui \
		$(DESTDIR)$(PREFIX)/share/gui/
	if [ -d "$(CURDIR)/../../design/icons/adwaita" ]; then \
	  install -m 644 $(CURDIR)/../../design/icons/adwaita/*.svg \
	    $(DESTDIR)$(PREFIX)/share/icons/hicolor/scalable/actions/ || true; \
	fi
	gtk-update-icon-cache -f $(DESTDIR)$(PREFIX)/share/icons/hicolor 2>/dev/null || true

clean:
	rm -f $(OBJS) $(OUT)
