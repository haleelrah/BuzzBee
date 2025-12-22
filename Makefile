CC = gcc
PKG_CONFIG = pkg-config
GTK_CFLAGS = $(shell $(PKG_CONFIG) --cflags gtk+-3.0)
GTK_LIBS = $(shell $(PKG_CONFIG) --libs gtk+-3.0)
AUDIO_CFLAGS = $(shell $(PKG_CONFIG) --cflags libmpg123)
AUDIO_LIBS = -lmpg123 -lao

CFLAGS = -Iinclude -Wall -Wextra -std=c99 $(GTK_CFLAGS) $(AUDIO_CFLAGS)
LDFLAGS = $(GTK_LIBS) $(AUDIO_LIBS)
SRC = src/main.c src/player.c src/playlist.c src/ui.c
OBJ = $(SRC:.c=.o)
TARGET = music_player_widget

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)

.PHONY: all clean