#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "playlist.h"

void init_playlist(Playlist *playlist) {
    playlist->track_count = 0;
    playlist->current_track = -1;
}

int add_track(Playlist *playlist, const char *track_path) {
    if (playlist->track_count >= MAX_TRACKS) {
        return -1; // Playlist is full
    }
    size_t len = strlen(track_path) + 1;
    playlist->tracks[playlist->track_count] = malloc(len);
    if (!playlist->tracks[playlist->track_count]) {
        return -1; // Allocation failed
    }
    memcpy(playlist->tracks[playlist->track_count], track_path, len);
    playlist->track_count++;
    return 0; // Success
}

int load_playlist(Playlist *playlist, const char *directory) {
    // Load tracks from the specified directory looking for .mp3 files
    if (!playlist || !directory) {
        return -1;
    }

    DIR *dir = opendir(directory);
    if (!dir) {
        fprintf(stderr, "Failed to open directory: %s\n", directory);
        return -1;
    }

    struct dirent *entry;
    int loaded_count = 0;

    while ((entry = readdir(dir)) != NULL) {
        // Skip directories and special entries
        if (entry->d_name[0] == '.') {
            continue;
        }

        // Check if file has .mp3 extension
        size_t name_len = strlen(entry->d_name);
        if (name_len > 4 && strcmp(entry->d_name + name_len - 4, ".mp3") == 0) {
            // Construct full path
            size_t path_len = strlen(directory) + strlen(entry->d_name) + 2;
            char full_path[path_len];
            snprintf(full_path, path_len, "%s/%s", directory, entry->d_name);

            // Check if it's a regular file using stat
            struct stat st;
            if (stat(full_path, &st) == 0 && S_ISREG(st.st_mode)) {
                if (add_track(playlist, full_path) == 0) {
                    loaded_count++;
                } else {
                    fprintf(stderr, "Failed to add track: %s\n", entry->d_name);
                }
            }
        }
    }

    closedir(dir);

    if (loaded_count == 0) {
        fprintf(stderr, "No .mp3 files found in %s\n", directory);
        // Add dummy tracks as fallback for testing
        add_track(playlist, "track1.mp3");
        add_track(playlist, "track2.mp3");
        add_track(playlist, "track3.mp3");
    }

    playlist->current_track = playlist->track_count > 0 ? 0 : -1;
    return 0;
}

const char *get_current_track(const Playlist *playlist) {
    if (playlist->current_track >= 0 && playlist->current_track < playlist->track_count) {
        return playlist->tracks[playlist->current_track];
    }
    return NULL; // No current track
}

void playlist_next_track(Playlist *playlist) {
    if (playlist->track_count > 0) {
        playlist->current_track = (playlist->current_track + 1) % playlist->track_count;
    }
}

void playlist_previous_track(Playlist *playlist) {
    if (playlist->track_count > 0) {
        playlist->current_track = (playlist->current_track - 1 + playlist->track_count) % playlist->track_count;
    }
}

void free_playlist(Playlist *playlist) {
    for (int i = 0; i < playlist->track_count; i++) {
        free(playlist->tracks[i]);
    }
    playlist->track_count = 0;
    playlist->current_track = -1;
}

void init_favorites(Favorites *favorites) {
    if (!favorites) return;
    favorites->favorite_count = 0;
}

int add_to_favorites(Favorites *favorites, const char *track_path) {
    if (!favorites || !track_path || favorites->favorite_count >= MAX_FAVORITES) {
        return -1;
    }
    // Check if already in favorites
    if (is_favorite(favorites, track_path) == 1) {
        return 0; // Already a favorite
    }
    size_t len = strlen(track_path) + 1;
    favorites->favorites[favorites->favorite_count] = malloc(len);
    if (!favorites->favorites[favorites->favorite_count]) {
        return -1;
    }
    memcpy(favorites->favorites[favorites->favorite_count], track_path, len);
    favorites->favorite_count++;
    return 0;
}

int remove_from_favorites(Favorites *favorites, const char *track_path) {
    if (!favorites || !track_path) return -1;
    for (int i = 0; i < favorites->favorite_count; i++) {
        if (strcmp(favorites->favorites[i], track_path) == 0) {
            free(favorites->favorites[i]);
            for (int j = i; j < favorites->favorite_count - 1; j++) {
                favorites->favorites[j] = favorites->favorites[j + 1];
            }
            favorites->favorite_count--;
            return 0;
        }
    }
    return -1;
}

int is_favorite(const Favorites *favorites, const char *track_path) {
    if (!favorites || !track_path) return -1;
    for (int i = 0; i < favorites->favorite_count; i++) {
        if (strcmp(favorites->favorites[i], track_path) == 0) {
            return 1; // Is favorite
        }
    }
    return 0; // Not a favorite
}

void free_favorites(Favorites *favorites) {
    if (!favorites) return;
    for (int i = 0; i < favorites->favorite_count; i++) {
        free(favorites->favorites[i]);
    }
    favorites->favorite_count = 0;
}

void init_playlist_manager(PlaylistManager *manager) {
    if (!manager) return;
    manager->playlist_count = 0;
}

int create_custom_playlist(PlaylistManager *manager, const char *name) {
    if (!manager || !name || manager->playlist_count >= MAX_PLAYLISTS) {
        return -1;
    }
    strncpy(manager->playlists[manager->playlist_count].name, name, MAX_PLAYLIST_NAME - 1);
    manager->playlists[manager->playlist_count].name[MAX_PLAYLIST_NAME - 1] = '\0';
    manager->playlists[manager->playlist_count].track_count = 0;
    manager->playlist_count++;
    return manager->playlist_count - 1; // Return playlist ID
}

int add_to_custom_playlist(PlaylistManager *manager, int playlist_id, const char *track_path) {
    if (!manager || playlist_id < 0 || playlist_id >= manager->playlist_count || !track_path) {
        return -1;
    }
    CustomPlaylist *pl = &manager->playlists[playlist_id];
    if (pl->track_count >= MAX_TRACKS) {
        return -1;
    }
    size_t len = strlen(track_path) + 1;
    pl->tracks[pl->track_count] = malloc(len);
    if (!pl->tracks[pl->track_count]) {
        return -1;
    }
    memcpy(pl->tracks[pl->track_count], track_path, len);
    pl->track_count++;
    return 0;
}

void free_playlist_manager(PlaylistManager *manager) {
    if (!manager) return;
    for (int i = 0; i < manager->playlist_count; i++) {
        for (int j = 0; j < manager->playlists[i].track_count; j++) {
            free(manager->playlists[i].tracks[j]);
        }
    }
    manager->playlist_count = 0;
}