#include <gtk/gtk.h>
#include <stdlib.h>
#include "ui.h"

typedef struct {
    MusicPlayer *player;
    Playlist *playlist;
    Favorites *favorites;
    PlaylistManager *playlist_manager;
    GtkWidget *now_playing_label;
    GtkWidget *list_box;
    GtkWidget *loop_button;
    GtkWidget *fav_button;
} AppWidgets;

static void update_selection(AppWidgets *app, int index) {
    if (!app || !app->playlist || !app->list_box) return;
    if (index < 0 || index >= app->playlist->track_count) return;
    GtkListBoxRow *row = gtk_list_box_get_row_at_index(GTK_LIST_BOX(app->list_box), index);
    if (row) {
        gtk_list_box_select_row(GTK_LIST_BOX(app->list_box), row);
    }
}

static void update_now_playing(AppWidgets *app) {
    if (!app || !app->now_playing_label || !app->playlist) return;
    const char *track = NULL;
    if (app->player && app->player->current_track_index >= 0 && app->player->current_track_index < app->playlist->track_count) {
        track = app->playlist->tracks[app->player->current_track_index];
    }
    const char *text = track ? track : "No track selected";
    gtk_label_set_text(GTK_LABEL(app->now_playing_label), text);
}

static void update_loop_button(AppWidgets *app) {
    if (!app || !app->loop_button || !app->player) return;
    const char *label = "Loop: None";
    switch (get_loop_mode(app->player)) {
        case LOOP_ONE: label = "Loop: One"; break;
        case LOOP_ALL: label = "Loop: All"; break;
        default: label = "Loop: None"; break;
    }
    gtk_button_set_label(GTK_BUTTON(app->loop_button), label);
}

static void update_fav_button(AppWidgets *app) {
    if (!app || !app->fav_button || !app->player || !app->playlist) return;
    if (app->player->current_track_index < 0 || app->player->current_track_index >= app->playlist->track_count) {
        return;
    }
    const char *track = app->playlist->tracks[app->player->current_track_index];
    int is_fav = app->favorites ? is_favorite(app->favorites, track) : 0;
    const char *label = is_fav ? "♥ Favorite" : "♡ Add to Favorites";
    gtk_button_set_label(GTK_BUTTON(app->fav_button), label);
}

static void on_row_selected(GtkListBox *box, GtkListBoxRow *row, gpointer user_data) {
    (void)box;
    AppWidgets *app = (AppWidgets *)user_data;
    if (!app || !row || !app->player || !app->playlist) return;
    int index = gtk_list_box_row_get_index(row);
    app->player->current_track_index = index;
    app->player->playlist = app->playlist;
    app->playlist->current_track = index;
    update_fav_button(app);
}

static void on_play_clicked(GtkButton *button, gpointer user_data) {
    (void)button;
    AppWidgets *app = (AppWidgets *)user_data;
    if (!app || !app->player || !app->playlist) return;
    play_track(app->player, app->playlist);
    update_now_playing(app);
    update_selection(app, app->player->current_track_index);
}

static void on_next_clicked(GtkButton *button, gpointer user_data) {
    (void)button;
    AppWidgets *app = (AppWidgets *)user_data;
    if (!app || !app->player || !app->playlist) return;
    next_track(app->player, app->playlist);
    update_now_playing(app);
    update_selection(app, app->player->current_track_index);
}

static void on_prev_clicked(GtkButton *button, gpointer user_data) {
    (void)button;
    AppWidgets *app = (AppWidgets *)user_data;
    if (!app || !app->player || !app->playlist) return;
    previous_track(app->player, app->playlist);
    update_now_playing(app);
    update_selection(app, app->player->current_track_index);
}

static void on_loop_clicked(GtkButton *button, gpointer user_data) {
    (void)button;
    AppWidgets *app = (AppWidgets *)user_data;
    if (!app || !app->player) return;
    LoopMode mode = get_loop_mode(app->player);
    mode = (mode + 1) % 3; // Cycle: NONE -> ONE -> ALL -> NONE
    set_loop_mode(app->player, mode);
    update_loop_button(app);
}

static void on_fav_clicked(GtkButton *button, gpointer user_data) {
    (void)button;
    AppWidgets *app = (AppWidgets *)user_data;
    if (!app || !app->player || !app->playlist || !app->favorites) return;
    if (app->player->current_track_index < 0 || app->player->current_track_index >= app->playlist->track_count) {
        return;
    }
    const char *track = app->playlist->tracks[app->player->current_track_index];
    if (is_favorite(app->favorites, track) == 1) {
        remove_from_favorites(app->favorites, track);
    } else {
        add_to_favorites(app->favorites, track);
    }
    update_fav_button(app);
}

static void on_dir_chooser_response(GtkDialog *dialog, gint response_id, gpointer user_data) {
    AppWidgets *app = (AppWidgets *)user_data;
    if (response_id == GTK_RESPONSE_ACCEPT) {
        gchar *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        if (filename && app) {
            // Clear current playlist and reload from new directory
            free_playlist(app->playlist);
            init_playlist(app->playlist);
            load_playlist(app->playlist, filename);
            
            // Clear and repopulate listbox
            gtk_container_foreach(GTK_CONTAINER(app->list_box), (GtkCallback)gtk_widget_destroy, NULL);
            for (int i = 0; i < app->playlist->track_count; i++) {
                GtkWidget *row = gtk_list_box_row_new();
                GtkWidget *label = gtk_label_new(app->playlist->tracks[i]);
                gtk_widget_set_halign(label, GTK_ALIGN_START);
                gtk_container_add(GTK_CONTAINER(row), label);
                gtk_widget_show(label);
                gtk_list_box_insert(GTK_LIST_BOX(app->list_box), row, -1);
            }
            gtk_widget_show(app->list_box);
            if (app->playlist->track_count > 0) {
                app->player->current_track_index = 0;
                app->playlist->current_track = 0;
                update_selection(app, 0);
                update_now_playing(app);
            }
            g_free(filename);
        }
    }
    gtk_widget_destroy(GTK_WIDGET(dialog));
}

static void on_dir_button_clicked(GtkButton *button, gpointer user_data) {
    (void)button;
    AppWidgets *app = (AppWidgets *)user_data;
    GtkWidget *dialog = gtk_file_chooser_dialog_new(
        "Choose Music Directory",
        NULL,
        GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,
        "_Cancel", GTK_RESPONSE_CANCEL,
        "_Open", GTK_RESPONSE_ACCEPT,
        NULL
    );
    g_signal_connect(dialog, "response", G_CALLBACK(on_dir_chooser_response), app);
    gtk_widget_show(dialog);
}

static void on_playlist_response(GtkDialog *dialog, gint response_id, gpointer user_data) {
    (void)user_data;
    if (response_id == GTK_RESPONSE_OK) {
        GtkEntry *entry = GTK_ENTRY(g_object_get_data(G_OBJECT(dialog), "entry"));
        AppWidgets *app = (AppWidgets *)g_object_get_data(G_OBJECT(dialog), "app");
        if (entry && app && app->playlist_manager) {
            const char *name = gtk_entry_get_text(entry);
            if (name && strlen(name) > 0) {
                create_custom_playlist(app->playlist_manager, name);
                gtk_widget_destroy(GTK_WIDGET(dialog));
                return;
            }
        }
    }
    gtk_widget_destroy(GTK_WIDGET(dialog));
}

static void on_playlist_button_clicked(GtkButton *button, gpointer user_data) {
    (void)button;
    AppWidgets *app = (AppWidgets *)user_data;
    GtkWidget *dialog = gtk_dialog_new_with_buttons(
        "Create New Playlist",
        NULL,
        GTK_DIALOG_MODAL,
        "_Cancel", GTK_RESPONSE_CANCEL,
        "_Create", GTK_RESPONSE_OK,
        NULL
    );
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *label = gtk_label_new("Playlist Name:");
    GtkWidget *entry = gtk_entry_new();
    gtk_box_pack_start(GTK_BOX(content), label, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(content), entry, FALSE, FALSE, 5);
    gtk_widget_show(label);
    gtk_widget_show(entry);
    
    g_object_set_data(G_OBJECT(dialog), "entry", entry);
    g_object_set_data(G_OBJECT(dialog), "app", app);
    g_signal_connect(dialog, "response", G_CALLBACK(on_playlist_response), NULL);
    gtk_widget_show(dialog);
}

static void populate_playlist(AppWidgets *app) {
    if (!app || !app->playlist || !app->list_box) return;
    for (int i = 0; i < app->playlist->track_count; i++) {
        GtkWidget *row = gtk_list_box_row_new();
        GtkWidget *label = gtk_label_new(app->playlist->tracks[i]);
        gtk_widget_set_halign(label, GTK_ALIGN_START);
        gtk_container_add(GTK_CONTAINER(row), label);
        gtk_widget_show(label);
        gtk_list_box_insert(GTK_LIST_BOX(app->list_box), row, -1);
    }
    gtk_widget_show(app->list_box);
    if (app->playlist->track_count > 0) {
        app->player->current_track_index = 0;
        app->playlist->current_track = 0;
        update_selection(app, 0);
        update_now_playing(app);
    }
}

static void on_activate(GtkApplication *gapp, gpointer user_data) {
    AppWidgets *app = (AppWidgets *)user_data;
    
    // Show directory chooser first if playlist is empty
    if (app->playlist->track_count == 0) {
        GtkWidget *dir_dialog = gtk_file_chooser_dialog_new(
            "Select Music Directory to Get Started",
            NULL,
            GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,
            "_Cancel", GTK_RESPONSE_CANCEL,
            "_Open", GTK_RESPONSE_ACCEPT,
            NULL
        );
        gtk_window_set_modal(GTK_WINDOW(dir_dialog), TRUE);
        
        int response = gtk_dialog_run(GTK_DIALOG(dir_dialog));
        if (response == GTK_RESPONSE_ACCEPT) {
            gchar *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dir_dialog));
            if (filename) {
                load_playlist(app->playlist, filename);
                g_free(filename);
            }
        }
        gtk_widget_destroy(dir_dialog);
        
        // If user cancelled and playlist is still empty, quit
        if (app->playlist->track_count == 0) {
            g_application_quit(G_APPLICATION(gapp));
            return;
        }
    }
    
    GtkWidget *window = gtk_application_window_new(gapp);
    gtk_window_set_title(GTK_WINDOW(window), "Music Player");
    gtk_window_set_default_size(GTK_WINDOW(window), 500, 400);

    GtkWidget *main_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(main_vbox), 10);
    gtk_container_add(GTK_CONTAINER(window), main_vbox);

    // Now playing label
    app->now_playing_label = gtk_label_new("No track selected");
    gtk_label_set_line_wrap(GTK_LABEL(app->now_playing_label), TRUE);
    gtk_box_pack_start(GTK_BOX(main_vbox), app->now_playing_label, FALSE, FALSE, 4);

    // Playlist listbox in scrolled window
    app->list_box = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(app->list_box), GTK_SELECTION_SINGLE);
    g_signal_connect(app->list_box, "row-selected", G_CALLBACK(on_row_selected), app);
    GtkWidget *scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(scrolled), app->list_box);
    gtk_widget_set_vexpand(scrolled, TRUE);
    gtk_box_pack_start(GTK_BOX(main_vbox), scrolled, TRUE, TRUE, 4);

    // Playback controls
    GtkWidget *controls = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *prev_button = gtk_button_new_with_label("Previous");
    GtkWidget *play_button = gtk_button_new_with_label("Play");
    GtkWidget *next_button = gtk_button_new_with_label("Next");
    g_signal_connect(prev_button, "clicked", G_CALLBACK(on_prev_clicked), app);
    g_signal_connect(play_button, "clicked", G_CALLBACK(on_play_clicked), app);
    g_signal_connect(next_button, "clicked", G_CALLBACK(on_next_clicked), app);
    gtk_box_pack_start(GTK_BOX(controls), prev_button, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(controls), play_button, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(controls), next_button, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(main_vbox), controls, FALSE, FALSE, 4);

    // Feature buttons
    GtkWidget *feature_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *dir_button = gtk_button_new_with_label("📁 Choose Directory");
    app->fav_button = gtk_button_new_with_label("♡ Add to Favorites");
    GtkWidget *playlist_button = gtk_button_new_with_label("📋 New Playlist");
    app->loop_button = gtk_button_new_with_label("Loop: None");
    
    g_signal_connect(dir_button, "clicked", G_CALLBACK(on_dir_button_clicked), app);
    g_signal_connect(app->fav_button, "clicked", G_CALLBACK(on_fav_clicked), app);
    g_signal_connect(playlist_button, "clicked", G_CALLBACK(on_playlist_button_clicked), app);
    g_signal_connect(app->loop_button, "clicked", G_CALLBACK(on_loop_clicked), app);
    
    gtk_box_pack_start(GTK_BOX(feature_box), dir_button, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(feature_box), app->fav_button, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(feature_box), playlist_button, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(feature_box), app->loop_button, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(main_vbox), feature_box, FALSE, FALSE, 4);

    populate_playlist(app);
    gtk_widget_show_all(window);
}

int run_ui(MusicPlayer *player, Playlist *playlist) {
    if (!player || !playlist) {
        return 1;
    }
    
    Favorites favorites;
    PlaylistManager playlist_manager;
    init_favorites(&favorites);
    init_playlist_manager(&playlist_manager);
    
    AppWidgets app = {
        .player = player,
        .playlist = playlist,
        .favorites = &favorites,
        .playlist_manager = &playlist_manager,
        .now_playing_label = NULL,
        .list_box = NULL,
        .loop_button = NULL,
        .fav_button = NULL
    };
    
    GtkApplication *gapp = gtk_application_new("com.example.musicplayer", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(gapp, "activate", G_CALLBACK(on_activate), &app);
    int status = g_application_run(G_APPLICATION(gapp), 0, NULL);
    
    free_favorites(&favorites);
    free_playlist_manager(&playlist_manager);
    g_object_unref(gapp);
    return status;
}