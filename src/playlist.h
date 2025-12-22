#ifndef PLAYLIST_H
#define PLAYLIST_H

#include <stddef.h>

#define MAX_TRACKS 100
#define MAX_FAVORITES 50
#define MAX_PLAYLISTS 10
#define MAX_PLAYLIST_NAME 64

typedef struct {
    char *tracks[MAX_TRACKS];
    int track_count;
    int current_track;
} Playlist;

typedef struct {
    char *favorites[MAX_FAVORITES];
    int favorite_count;
} Favorites;

typedef struct {
    char name[MAX_PLAYLIST_NAME];
    char *tracks[MAX_TRACKS];
    int track_count;
} CustomPlaylist;

typedef struct {
    CustomPlaylist playlists[MAX_PLAYLISTS];
    int playlist_count;
} PlaylistManager;

void init_playlist(Playlist *playlist);
int load_playlist(Playlist *playlist, const char *directory);
int add_track(Playlist *playlist, const char *track_path);
void playlist_next_track(Playlist *playlist);
void playlist_previous_track(Playlist *playlist);
const char *get_current_track(const Playlist *playlist);
void free_playlist(Playlist *playlist);

void init_favorites(Favorites *favorites);
int add_to_favorites(Favorites *favorites, const char *track_path);
int remove_from_favorites(Favorites *favorites, const char *track_path);
int is_favorite(const Favorites *favorites, const char *track_path);
void free_favorites(Favorites *favorites);

void init_playlist_manager(PlaylistManager *manager);
int create_custom_playlist(PlaylistManager *manager, const char *name);
int add_to_custom_playlist(PlaylistManager *manager, int playlist_id, const char *track_path);
void free_playlist_manager(PlaylistManager *manager);

#endif // PLAYLIST_H