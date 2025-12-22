#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>
#include "playlist.h"

typedef enum {
    LOOP_NONE = 0,
    LOOP_ONE = 1,
    LOOP_ALL = 2
} LoopMode;

typedef struct {
    Playlist *playlist;
    int current_track_index;
    bool is_playing;
    LoopMode loop_mode;
} MusicPlayer;

bool init_player(MusicPlayer *player, Playlist *playlist);
void play_track(MusicPlayer *player, Playlist *playlist);
void next_track(MusicPlayer *player, Playlist *playlist);
void previous_track(MusicPlayer *player, Playlist *playlist);
void cleanup_player(MusicPlayer *player);
void set_loop_mode(MusicPlayer *player, LoopMode mode);
LoopMode get_loop_mode(const MusicPlayer *player);

#endif // PLAYER_H