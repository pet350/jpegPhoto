# ====================================================================
# Makefile for jpegPhoto v1.7 (Multi-Module)
# Targets: LDAP, MagickWand (for --resize and --optimize)
# ====================================================================

CC      = gcc
INCLUDE = -I../include

# Auto-detect ImageMagick flags
MAGICK_CFLAGS = $(shell pkg-config --cflags MagickWand)
MAGICK_LIBS   = $(shell pkg-config --libs MagickWand)

# LDAP and System Libraries
LDAP_LIBS     = -lldap -llber

# Compiler Flags
CFLAGS  = -Wall -O2 $(INCLUDE) $(MAGICK_CFLAGS) -Wno-unused-variable -Wno-inline

# Linker Flags
LDFLAGS = $(LDAP_LIBS) $(MAGICK_LIBS)

# Object Files - help.o added here
OBJS = jpegPhoto.o ldap_util.o getjpeg.o postjpeg.o help.o

TARGET = jpegPhoto

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) -o $(TARGET) $(OBJS) $(LDFLAGS)

# Individual Module Compilation
jpegPhoto.o: jpegPhoto.c
	$(CC) $(CFLAGS) -c jpegPhoto.c

ldap_util.o: ldap_util.c
	$(CC) $(CFLAGS) -c ldap_util.c

getjpeg.o: getjpeg.c
	$(CC) $(CFLAGS) -c getjpeg.c

postjpeg.o: postjpeg.c
	$(CC) $(CFLAGS) -c postjpeg.c

help.o: help.c
	$(CC) $(CFLAGS) -c help.c

clean:
	rm -f $(OBJS) $(TARGET)

install: $(TARGET)
	cp $(TARGET) /usr/local/bin/

.PHONY: all clean install
