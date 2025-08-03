<![CDATA[
#include <gtk/gtk.h>
#include <gst/gst.h>

// Global variables
static GtkWidget *play_button, *pause_button, *stop_button;
static GtkWidget *file_label;
static GstElement *pipeline = NULL;

static void play_cb(GtkWidget *widget, gpointer data) {
    if (pipeline) {
        gst_element_set_state(pipeline, GST_STATE_PLAYING);
    }
}

static void pause_cb(GtkWidget *widget, gpointer data) {
    if (pipeline) {
        gst_element_set_state(pipeline, GST_STATE_PAUSED);
    }
}

static void stop_cb(GtkWidget *widget, gpointer data) {
    if (pipeline) {
        gst_element_set_state(pipeline, GST_STATE_READY);
    }
}

static void file_open_cb(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog;
    GtkFileChooserAction action = GTK_FILE_CHOOSER_ACTION_OPEN;
    gint res;

    dialog = gtk_file_chooser_dialog_new("Open Audio File",
                                        GTK_WINDOW(data),
                                        action,
                                        "_Cancel",
                                        GTK_RESPONSE_CANCEL,
                                        "_Open",
                                        GTK_RESPONSE_ACCEPT,
                                        NULL);

    res = gtk_dialog_run(GTK_DIALOG(dialog));
    if (res == GTK_RESPONSE_ACCEPT) {
        GtkFileChooser *chooser = GTK_FILE_CHOOSER(dialog);
        gchar *filename = gtk_file_chooser_get_filename(chooser);
        gtk_label_set_text(GTK_LABEL(file_label), filename);

        // Clean up previous pipeline
        if (pipeline) {
            gst_element_set_state(pipeline, GST_STATE_NULL);
            gst_object_unref(pipeline);
        }

        // Create new pipeline
        pipeline = gst_element_factory_make("playbin", "player");
        g_object_set(pipeline, "uri", g_filename_to_uri(filename, NULL, NULL), NULL);
        g_free(filename);
    }

    gtk_widget_destroy(dialog);
}

static void activate(GtkApplication *app, gpointer user_data) {
    GtkWidget *window;
    GtkWidget *grid;
    GtkWidget *open_button;

    window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "Linux Music Player");
    gtk_window_set_default_size(GTK_WINDOW(window), 400, 200);

    grid = gtk_grid_new();
    gtk_container_add(GTK_CONTAINER(window), grid);

    open_button = gtk_button_new_with_label("Open File");
    g_signal_connect(open_button, "clicked", G_CALLBACK(file_open_cb), window);

    file_label = gtk_label_new("No file selected");
    play_button = gtk_button_new_with_label("Play");
    g_signal_connect(play_button, "clicked", G_CALLBACK(play_cb), NULL);

    pause_button = gtk_button_new_with_label("Pause");
    g_signal_connect(pause_button, "clicked", G_CALLBACK(pause_cb), NULL);

    stop_button = gtk_button_new_with_label("Stop");
    g_signal_connect(stop_button, "clicked", G_CALLBACK(stop_cb), NULL);

    gtk_grid_attach(GTK_GRID(grid), open_button, 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), file_label, 0, 1, 3, 1);
    gtk_grid_attach(GTK_GRID(grid), play_button, 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), pause_button, 1, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), stop_button, 2, 2, 1, 1);

    gtk_widget_show_all(window);
}

int main(int argc, char **argv) {
    GtkApplication *app;
    int status;

    // Initialize GStreamer
    gst_init(&argc, &argv);

    app = gtk_application_new("org.example.musicplayer", G_APPLICATION_FLAGS_NONE);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    status = g_application_run(G_APPLICATION(app), argc, argv);

    // Clean up
    if (pipeline) {
        gst_element_set_state(pipeline, GST_STATE_NULL);
        gst_object_unref(pipeline);
    }
    g_object_unref(app);

    return status;
}
]]>
