#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <mpg123.h>
#include <ao/ao.h>
#include "player.h"

static pthread_t playback_thread;
static int playback_active = 0;

typedef struct {
    MusicPlayer *player;
    Playlist *playlist;
    char track_path[256];
} PlaybackArgs;

static void* playback_thread_func(void *arg) {
    PlaybackArgs *args = (PlaybackArgs *)arg;
    if (!args) return NULL;

    mpg123_handle *mh = mpg123_new(NULL, NULL);
    if (!mh) {
        fprintf(stderr, "Failed to create mpg123 handle\n");
        free(args);
        return NULL;
    }

    if (mpg123_open(mh, args->track_path) != MPG123_OK) {
        fprintf(stderr, "Failed to open track: %s\n", args->track_path);
        mpg123_delete(mh);
        free(args);
        return NULL;
    }

    int encoding = 0;
    long rate = 0;
    int channels = 0;

    if (mpg123_getformat(mh, &rate, &channels, &encoding) != MPG123_OK) {
        fprintf(stderr, "Failed to get format\n");
        mpg123_delete(mh);
        free(args);
        return NULL;
    }

    ao_initialize();
    ao_sample_format format = {0};
    format.bits = 16;
    format.rate = rate;
    format.channels = channels;
    format.byte_format = AO_FMT_NATIVE;
    format.matrix = NULL;

    int driver = ao_default_driver_id();
    ao_device *device = ao_open_live(driver, &format, NULL);
    if (!device) {
        fprintf(stderr, "Failed to open audio device\n");
        mpg123_delete(mh);
        ao_shutdown();
        free(args);
        return NULL;
    }

    unsigned char buffer[8192];
    size_t bytes_read = 0;

    printf("Playing: %s\n", args->track_path);
    while (playback_active && mpg123_read(mh, buffer, sizeof(buffer), &bytes_read) == MPG123_OK && bytes_read > 0) {
        ao_play(device, (char *)buffer, bytes_read);
    }

    ao_close(device);
    ao_shutdown();
    mpg123_delete(mh);
    playback_active = 0;

    free(args);
    return NULL;
}

bool init_player(MusicPlayer *player, Playlist *playlist) {
    if (!player || !playlist) {
        return false;
    }
    player->playlist = playlist;
    player->current_track_index = playlist->current_track >= 0 ? playlist->current_track : 0;
    player->is_playing = false;
    player->loop_mode = LOOP_NONE;
    return true;
}

void play_track(MusicPlayer *player, Playlist *playlist) {
    if (!player || !playlist || playlist->track_count == 0) {
        printf("No tracks available to play.\n");
        return;
    }
    if (player->current_track_index < 0 || player->current_track_index >= playlist->track_count) {
        player->current_track_index = 0;
    }
    const char *track = playlist->tracks[player->current_track_index];
    if (!track) {
        printf("Selected track is missing.\n");
        return;
    }
    
    // Stop any currently playing track
    if (playback_active) {
        playback_active = 0;
        pthread_join(playback_thread, NULL);
    }

    playlist->current_track = player->current_track_index;
    player->is_playing = true;

    // Start playback in a separate thread
    PlaybackArgs *args = (PlaybackArgs *)malloc(sizeof(PlaybackArgs));
    if (args) {
        args->player = player;
        args->playlist = playlist;
        strncpy(args->track_path, track, sizeof(args->track_path) - 1);
        args->track_path[sizeof(args->track_path) - 1] = '\0';

        playback_active = 1;
        if (pthread_create(&playback_thread, NULL, playback_thread_func, args) != 0) {
            fprintf(stderr, "Failed to create playback thread\n");
            free(args);
            playback_active = 0;
        }
    }
}

void next_track(MusicPlayer *player, Playlist *playlist) {
    if (!player || !playlist || playlist->track_count == 0) {
        printf("No tracks available.\n");
        return;
    }
    player->current_track_index = (player->current_track_index + 1) % playlist->track_count;
    play_track(player, playlist);
}

void previous_track(MusicPlayer *player, Playlist *playlist) {
    if (!player || !playlist || playlist->track_count == 0) {
        printf("No tracks available.\n");
        return;
    }
    player->current_track_index = (player->current_track_index - 1 + playlist->track_count) % playlist->track_count;
    play_track(player, playlist);
}

void cleanup_player(MusicPlayer *player) {
    if (!player) {
        return;
    }
    // Stop any playing track
    if (playback_active) {
        playback_active = 0;
        pthread_join(playback_thread, NULL);
    }
    player->playlist = NULL;
    player->current_track_index = -1;
    player->is_playing = false;
    player->loop_mode = LOOP_NONE;
}

void set_loop_mode(MusicPlayer *player, LoopMode mode) {
    if (player) {
        player->loop_mode = mode;
    }
}

LoopMode get_loop_mode(const MusicPlayer *player) {
    if (player) {
        return player->loop_mode;
    }
    return LOOP_NONE;
}