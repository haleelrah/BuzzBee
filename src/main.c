#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "player.h"
#include "playlist.h"
#include "ui.h"

int main() {
    MusicPlayer player;
    Playlist playlist;

    init_playlist(&playlist);

    // Initialize the music player
    if (!init_player(&player, &playlist)) {
        fprintf(stderr, "Failed to initialize the music player.\n");
        return EXIT_FAILURE;
    }

    // Start with empty playlist; user will select directory in UI
    // Launch GTK UI event loop (directory selection happens first)
    int status = run_ui(&player, &playlist);

    free_playlist(&playlist);
    cleanup_player(&player);
    return status == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}